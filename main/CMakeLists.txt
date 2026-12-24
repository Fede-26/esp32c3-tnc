idf_component_register(
    SRCS main.c settings.c receiver.c transmitter.c links.c usb.c ble.c wifi.c tcp.c display.c screen.c menu.c font.c
    EMBED_TXTFILES settings.html
    PRIV_REQUIRES modem nvs_flash bt esp_wifi esp_netif esp_event esp_http_server esp_adc esp_timer
                  esp_driver_i2s esp_driver_i2c esp_driver_gpio esp_driver_usb_serial_jtag)
