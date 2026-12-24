/* KISS over Bluetooth Low Energy, as other TNCs and apps do it:
   https://github.com/hessu/aprs-specs/blob/master/BLE-KISS-API.md */
#include <esp_random.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <host/ble_hs.h>
#include <host/ble_store.h>
#include <host/util/util.h>
#include <nimble/nimble_port.h>
#include <nimble/nimble_port_freertos.h>
#include <services/gap/ble_svc_gap.h>
#include <services/gatt/ble_svc_gatt.h>
#include <string.h>
#include "display.h"
#include "links.h"
#include "settings.h"

void ble_store_config_init(void);

/** 0000000x-ba2a-46c9-ae49-01b0961f68bb, from the last byte to the first. */
#define UUID(x) BLE_UUID128_INIT(0xbb, 0x68, 0x1f, 0x96, 0xb0, 0x01, 0x49, 0xae, 0xc9, 0x46, 0x2a, 0xba, x, 0, 0, 0)
static const ble_uuid128_t service = UUID(1), from_app = UUID(2), to_app = UUID(3);

static uint16_t handle;
static volatile uint16_t connection = BLE_HS_CONN_HANDLE_NONE;
static volatile bool listening;
static uint8_t address;
static kiss_rx_t kiss;

static int access(uint16_t conn, uint16_t attribute, struct ble_gatt_access_ctxt *context, void *unused)
{
    if (context->op != BLE_GATT_ACCESS_OP_WRITE_CHR) return 0; // a read gives nothing: packets come as notifications
    for (struct os_mbuf *part = context->om; part; part = SLIST_NEXT(part, om_next)) links_bytes(&kiss, part->om_data, part->om_len, false);
    return 0;
}

static struct ble_gatt_chr_def characteristics[] = {
    {.uuid = &from_app.u, .access_cb = access, .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP},
    {.uuid = &to_app.u, .access_cb = access, .val_handle = &handle, .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY},
    {0},
};
static const struct ble_gatt_svc_def services[] = {
    {.type = BLE_GATT_SVC_TYPE_PRIMARY, .uuid = &service.u, .characteristics = characteristics},
    {0},
};

static void advertise(void);

static int event(struct ble_gap_event *e, void *unused)
{
    switch (e->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (e->connect.status) {
            advertise();
            break;
        }
        memset(&kiss, 0, sizeof kiss);
        connection = e->connect.conn_handle;
        // Ask now, or the first packet would be lost in the wait for the code.
        if (settings.pairing) ble_gap_security_initiate(connection);
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        connection = BLE_HS_CONN_HANDLE_NONE;
        listening = false;
        display_code(-1);
        advertise();
        break;
    case BLE_GAP_EVENT_ADV_COMPLETE:
        advertise();
        break;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (e->subscribe.attr_handle == handle) listening = e->subscribe.cur_notify;
        break;
    case BLE_GAP_EVENT_ENC_CHANGE:
        display_code(-1);
        break;
    case BLE_GAP_EVENT_PASSKEY_ACTION:
        if (e->passkey.params.action == BLE_SM_IOACT_DISP) {
            struct ble_sm_io code = {.action = BLE_SM_IOACT_DISP, .passkey = esp_random() % 1000000};
            display_code(code.passkey);
            ble_sm_inject_io(e->passkey.conn_handle, &code);
        }
        break;
    case BLE_GAP_EVENT_REPEAT_PAIRING: {
        // The phone lost its key. It must show that it can read the display again.
        struct ble_gap_conn_desc peer;
        if (ble_gap_conn_find(e->repeat_pairing.conn_handle, &peer) == 0) ble_store_util_delete_peer(&peer.peer_id_addr);
        return BLE_GAP_REPEAT_PAIRING_RETRY;
    }
    }
    return 0;
}

static void advertise(void)
{
    // The long UUID and the name do not fit together. The name goes in the answer to a scan.
    const struct ble_hs_adv_fields fields = {
        .flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP,
        .uuids128 = &service,
        .num_uuids128 = 1,
        .uuids128_is_complete = 1,
    };
    const char *name = links_name();
    const struct ble_hs_adv_fields answer = {.name = (const uint8_t *)name, .name_len = strlen(name), .name_is_complete = 1};
    const struct ble_gap_adv_params params = {.conn_mode = BLE_GAP_CONN_MODE_UND, .disc_mode = BLE_GAP_DISC_MODE_GEN};
    ble_gap_adv_set_fields(&fields);
    ble_gap_adv_rsp_set_fields(&answer);
    ble_gap_adv_start(address, NULL, BLE_HS_FOREVER, &params, event, NULL);
}

static void ready(void)
{
    ble_hs_util_ensure_addr(0);
    ble_hs_id_infer_auto(0, &address);
    advertise();
}

bool ble_connected(void) { return listening; }
bool ble_visible(void) { return ble_gap_adv_active(); }

void ble_forget(void) { ble_store_clear(); }

void ble_send(const uint8_t *bytes, int size)
{
    uint16_t to = connection;
    if (!listening || to == BLE_HS_CONN_HANDLE_NONE) return;
    int most = ble_att_mtu(to) - 3;
    for (int at = 0, tries = 0; at < size;) {
        int part = size - at < most ? size - at : most;
        struct os_mbuf *data = ble_hs_mbuf_from_flat(bytes + at, part);
        // The stack takes the buffer in any case. When it is full, the air needs some time.
        if (data && ble_gatts_notify_custom(to, handle, data) == 0) {
            at += part;
        } else {
            if (++tries > 20) return; // the end of a frame that is not whole is dropped by the next separator
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
}

static void task(void *unused)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

void ble_start(void)
{
    ESP_ERROR_CHECK(nimble_port_init());
    if (settings.pairing) {
        // Without the code anyone near could transmit with this radio.
        characteristics[0].flags |= BLE_GATT_CHR_F_WRITE_ENC | BLE_GATT_CHR_F_WRITE_AUTHEN;
        characteristics[1].flags |= BLE_GATT_CHR_F_READ_ENC | BLE_GATT_CHR_F_READ_AUTHEN | BLE_GATT_CHR_F_NOTIFY_INDICATE_ENC | BLE_GATT_CHR_F_NOTIFY_INDICATE_AUTHEN;
    }
    ble_hs_cfg.sync_cb = ready;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
    ble_hs_cfg.sm_io_cap = settings.pairing ? BLE_SM_IO_CAP_DISP_ONLY : BLE_SM_IO_CAP_NO_IO;
    ble_hs_cfg.sm_bonding = 1;
    ble_hs_cfg.sm_mitm = settings.pairing;
    ble_hs_cfg.sm_sc = 1;
    ble_hs_cfg.sm_our_key_dist = ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_svc_gap_init();
    ble_svc_gatt_init();
    ESP_ERROR_CHECK(ble_gatts_count_cfg(services));
    ESP_ERROR_CHECK(ble_gatts_add_svcs(services));
    ble_svc_gap_device_name_set(links_name());
    ble_store_config_init();
    nimble_port_freertos_init(task);
}
