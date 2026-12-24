#include <driver/usb_serial_jtag.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "links.h"

void usb_send(const uint8_t *bytes, int size)
{
    // Without a program on the other side the memory fills up, and new packets are dropped whole.
    if (usb_serial_jtag_is_connected()) usb_serial_jtag_write_bytes(bytes, size, 0);
}

static void task(void *unused)
{
    static kiss_rx_t kiss;
    static uint8_t bytes[256];
    while (true) {
        int size = usb_serial_jtag_read_bytes(bytes, sizeof bytes, portMAX_DELAY);
        if (size > 0) links_bytes(&kiss, bytes, size, true);
    }
}

void usb_start(void)
{
    usb_serial_jtag_driver_config_t config = {.tx_buffer_size = 4096, .rx_buffer_size = 2048};
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&config));
    xTaskCreate(task, "usb", 4096, NULL, 6, NULL);
}
