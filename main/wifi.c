/* The Wi-Fi, and a page with the settings while the TNC makes its own network. */
#include <esp_event.h>
#include <esp_http_server.h>
#include <esp_netif.h>
#include <esp_system.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdlib.h>
#include <string.h>
#include "display.h"
#include "links.h"
#include "settings.h"
#include "transmitter.h"

extern const char page[] asm("_binary_settings_html_start");

static esp_err_t get_page(httpd_req_t *request) { return httpd_resp_sendstr(request, page); }

static esp_err_t get_settings(httpd_req_t *request)
{
    char text[400];
    settings_list(text, sizeof text);
    httpd_resp_set_type(request, "text/plain");
    return httpd_resp_sendstr(request, text);
}

/** Takes "name=value" lines. */
static esp_err_t post_settings(httpd_req_t *request)
{
    char text[600], own[8];
    // A page of another site cannot add this header without a permission that this server never gives.
    if (httpd_req_get_hdr_value_str(request, "X-TNC", own, sizeof own) != ESP_OK) return httpd_resp_send_err(request, HTTPD_403_FORBIDDEN, "No");
    if (request->content_len >= sizeof text) return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, "Too long");
    size_t have = 0;
    while (have < request->content_len) {
        int size = httpd_req_recv(request, text + have, request->content_len - have);
        if (size <= 0) return ESP_FAIL;
        have += size;
    }
    text[have] = 0;
    char *rest;
    for (char *line = strtok_r(text, "\n", &rest); line; line = strtok_r(NULL, "\n", &rest)) {
        char *value = strchr(line, '=');
        if (value) *value++ = 0;
        if (!value || !settings_set(line, value)) return httpd_resp_send_err(request, HTTPD_400_BAD_REQUEST, line);
    }
    httpd_resp_sendstr(request, "ok");
    vTaskDelay(pdMS_TO_TICKS(500)); // the answer leaves first
    transmitter_release();
    esp_restart();
}

static void event(void *unused, esp_event_base_t base, int32_t id, void *data)
{
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        char address[16];
        esp_ip4addr_ntoa(&((ip_event_got_ip_t *)data)->ip_info.ip, address, sizeof address);
        display_address(address);
    } else if (base == WIFI_EVENT && (id == WIFI_EVENT_STA_START || id == WIFI_EVENT_STA_DISCONNECTED)) {
        display_address("");
        if (settings.ssid[0]) esp_wifi_connect();
    }
}

void wifi_start(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, event, NULL));

    wifi_config_t config = {0};
    if (settings.mode == MODE_HOTSPOT) {
        esp_netif_create_default_wifi_ap();
        config.ap.ssid_len = strlen(links_name());
        memcpy(config.ap.ssid, links_name(), config.ap.ssid_len);
        strlcpy((char *)config.ap.password, settings.hotspot, sizeof config.ap.password);
        config.ap.channel = 1;
        config.ap.authmode = WIFI_AUTH_WPA2_PSK;
        config.ap.max_connection = 3;
        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &config));
        display_address("192.168.4.1");
    } else {
        esp_netif_t *net = esp_netif_create_default_wifi_sta();
        esp_netif_set_hostname(net, links_name());
        memcpy(config.sta.ssid, settings.ssid, strlen(settings.ssid));
        memcpy(config.sta.password, settings.password, strlen(settings.password));
        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &config));
    }
    ESP_ERROR_CHECK(esp_wifi_start());
    // The antenna of these small boards is close to the audio, and full power also disturbs their supply.
    esp_wifi_set_max_tx_power(44); // 11 dBm

    tcp_start();
    if (settings.mode == MODE_HOTSPOT) {
        httpd_handle_t http;
        httpd_config_t options = HTTPD_DEFAULT_CONFIG();
        options.lru_purge_enable = true;
        ESP_ERROR_CHECK(httpd_start(&http, &options));
        httpd_register_uri_handler(http, &(httpd_uri_t){.uri = "/", .method = HTTP_GET, .handler = get_page});
        httpd_register_uri_handler(http, &(httpd_uri_t){.uri = "/settings", .method = HTTP_GET, .handler = get_settings});
        httpd_register_uri_handler(http, &(httpd_uri_t){.uri = "/settings", .method = HTTP_POST, .handler = post_settings});
    }
}
