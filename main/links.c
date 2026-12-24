#include "links.h"
#include <esp_mac.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdio.h>
#include <string.h>
#include "display.h"
#include "receiver.h"
#include "settings.h"
#include "transmitter.h"

static unsigned sent;
/** The one in use. A new one in the settings waits for a restart. */
static int mode;

const char *links_name(void)
{
    static char name[13];
    if (!name[0]) {
        uint8_t mac[6];
        esp_efuse_mac_get_default(mac);
        snprintf(name, sizeof name, "TNC-%02X%02X", mac[4], mac[5]);
    }
    return name;
}

unsigned links_sent(void) { return sent; }

bool links_connected(void)
{
    return mode == MODE_BLE ? ble_connected() : mode == MODE_USB ? true : tcp_connected();
}

void links_received(const uint8_t *frame, int size)
{
    static uint8_t bytes[KISS_ROOM(HDLC_MOST)]; // only the task of the modem comes here
    int count = kiss_encode(bytes, KISS_DATA, frame, size);
    usb_send(bytes, count);
    if (mode == MODE_BLE) ble_send(bytes, count);
    else if (mode != MODE_USB) tcp_send(bytes, count);
    display_received(frame, size);
}

/** Answers a command from the USB port with text in a KISS frame of the same kind. */
static void command(char *text)
{
    static char answer[512];
    static uint8_t bytes[KISS_ROOM(sizeof answer)];
    char *value = strchr(text, '=');
    if (value) {
        *value++ = 0;
        snprintf(answer, sizeof answer, "%s\n", settings_set(text, value) ? "ok" : "error");
    } else if (!strcmp(text, "settings")) {
        settings_list(answer, sizeof answer);
    } else if (!strcmp(text, "status")) {
        int at = snprintf(answer, sizeof answer, "name=%s\ndisplay=%s\nvisible=%d\nconnected=%d\n", links_name(), display_found() ? "yes" : "no",
                          mode == MODE_BLE && ble_visible(), links_connected());
        receiver_status(answer + at, sizeof answer - at);
    } else if (!strcmp(text, "test")) {
        receiver_test(answer, sizeof answer);
    } else if (!strcmp(text, "sample")) {
        // A packet that did not come from the radio, to try the connections: N0CALL>APRS:>TNC sample
        static const uint8_t frame[] = {0x82, 0xA0, 0xA4, 0xA6, 0x40, 0x40, 0x60, 0x9C, 0x60, 0x86, 0x82, 0x98, 0x98, 0x61,
                                        0x03, 0xF0, '>', 'T', 'N', 'C', ' ', 's', 'a', 'm', 'p', 'l', 'e'};
        receiver_sample(frame, sizeof frame);
        strcpy(answer, "ok\n");
    } else if (!strcmp(text, "forget")) {
        if (mode == MODE_BLE) ble_forget();
        strcpy(answer, mode == MODE_BLE ? "ok\n" : "error\n");
    } else if (!strcmp(text, "restart")) {
        transmitter_release();
        esp_restart();
    } else {
        strcpy(answer, "error\n");
    }
    usb_send(bytes, kiss_encode(bytes, KISS_HARDWARE, (uint8_t *)answer, strlen(answer)));
}

void links_bytes(kiss_rx_t *kiss, const uint8_t *bytes, int size, bool owner)
{
    for (int i = 0; i < size; i++) {
        if (!kiss_rx(kiss, bytes[i])) continue;
        uint8_t type = kiss->data[0], *data = kiss->data + 1;
        int count = kiss->size - 1;
        // The high half is the number of a port. This TNC has one, port 0.
        if (type >> 4 || !count) continue;
        if (type == KISS_DATA) {
            if (transmitter_send(data, count)) sent++;
        } else if (type == KISS_DELAY) {
            kiss_delay = data[0];
        } else if (type == KISS_PERSISTENCE) {
            kiss_persistence = data[0];
        } else if (type == KISS_SLOT) {
            kiss_slot = data[0] ? data[0] : 1;
        } else if (type == KISS_DUPLEX) {
            kiss_duplex = data[0];
        } else if (type == KISS_HARDWARE && owner && count < HDLC_MOST) {
            data[count] = 0;
            command((char *)data);
        }
    }
}

void links_start(void)
{
    mode = settings.mode;
    usb_start();
    if (mode == MODE_BLE) ble_start();
    else if (mode != MODE_USB) wifi_start();
}
