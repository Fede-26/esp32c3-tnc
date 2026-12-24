#pragma once
/* The connections to programs. A packet from the radio goes to all of them, and each of them can transmit. */
#include <kiss.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void links_start(void);
/** Takes a frame from the radio. */
void links_received(const uint8_t *frame, int size);
/** Takes bytes from a program. Only the USB port may change the settings: who holds the cable owns the device. */
void links_bytes(kiss_rx_t *kiss, const uint8_t *bytes, int size, bool owner);
bool links_connected(void);
unsigned links_sent(void);
/** "TNC-" and the end of the address of this chip. */
const char *links_name(void);

/** Of each connection: start, and send bytes without a long wait. */
void usb_start(void);
void usb_send(const uint8_t *bytes, int size);
void ble_start(void);
void ble_send(const uint8_t *bytes, int size);
bool ble_connected(void);
bool ble_visible(void);
void ble_forget(void);
void wifi_start(void);
void tcp_start(void);
void tcp_send(const uint8_t *bytes, int size);
bool tcp_connected(void);
