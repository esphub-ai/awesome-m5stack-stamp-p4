// SPDX-License-Identifier: MIT
// Stamp-P4X has no user LED. G18 is available on its edge connector.
#include <inttypes.h>
#include <stdio.h>
#include "driver/gpio.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "lwip/sockets.h"
#include "eh_agent.h"
#include "output.h"

#define PIN GPIO_NUM_18
static output_t output;
static SemaphoreHandle_t lock;
extern const char page[] asm("_binary_index_html_start");

static void tick(void *arg)
{
    if (xSemaphoreTake(lock, 0) != pdTRUE) return;
    if (output_tick(&output, esp_timer_get_time() / 1000)) {
        ESP_ERROR_CHECK(gpio_set_level(PIN, output.high));
    }
    xSemaphoreGive(lock);
}

// Only accept the SDK tunnel's loopback connections. The device URL
// authenticates the owner, so a LAN client cannot toggle G18 directly.
static esp_err_t from_tunnel(httpd_handle_t server, int fd)
{
    struct sockaddr_in peer = {0};
    socklen_t len = sizeof(peer);
    if (getpeername(fd, (struct sockaddr *)&peer, &len) != 0) return ESP_FAIL;
    return peer.sin_family == AF_INET && peer.sin_addr.s_addr == htonl(INADDR_LOOPBACK)
        ? ESP_OK : ESP_FAIL;
}

static esp_err_t index_page(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, page);
}

static esp_err_t control(httpd_req_t *req)
{
    char mode[8];
    bool change = req->method == HTTP_POST;
    if (change && (req->content_len != 0 ||
                   httpd_req_get_hdr_value_str(req, "X-Stamp-Mode", mode, sizeof(mode)) != ESP_OK)) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Missing output mode");
    }

    xSemaphoreTake(lock, portMAX_DELAY);
    int64_t now = esp_timer_get_time() / 1000;
    if (change) {
        if (!output_select(&output, mode, now)) {
            xSemaphoreGive(lock);
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Use off, on or blink");
        }
        ESP_ERROR_CHECK(gpio_set_level(PIN, output.high));
    }
    output_t snapshot = output;
    int level = gpio_get_level(PIN);
    xSemaphoreGive(lock);

    char json[160];
    int len = snprintf(json, sizeof(json),
        "{\"mode\":\"%s\",\"level\":%d,\"pulses\":%" PRIu32 ",\"uptime\":%" PRId64 "}",
        output_name(&snapshot), level, snapshot.pulses, now / 1000);
    if (len < 0 || len >= (int)sizeof(json)) return ESP_FAIL;
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, json, len);
}

static void start_web(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.open_fn = from_tunnel;
    config.lru_purge_enable = true;
    httpd_handle_t server = NULL;
    ESP_ERROR_CHECK(httpd_start(&server, &config));
    const httpd_uri_t routes[] = {
        {.uri = "/", .method = HTTP_GET, .handler = index_page},
        {.uri = "/api/output", .method = HTTP_GET, .handler = control},
        {.uri = "/api/output", .method = HTTP_POST, .handler = control},
    };
    for (size_t i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i)
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &routes[i]));
    eh_tunnel_config_t tunnel = EH_TUNNEL_CONFIG_DEFAULT();
    tunnel.local_port = config.server_port;
    ESP_ERROR_CHECK(eh_tunnel_enable(&tunnel));
}

void app_main(void)
{
    lock = xSemaphoreCreateMutex();
    ESP_ERROR_CHECK(lock ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(gpio_set_level(PIN, 0));
    const gpio_config_t pin_config = {
        .pin_bit_mask = 1ULL << PIN,
        .mode = GPIO_MODE_INPUT_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&pin_config));
    const esp_timer_create_args_t args = {.callback = tick, .name = "blink", .skip_unhandled_events = true};
    esp_timer_handle_t timer;
    ESP_ERROR_CHECK(esp_timer_create(&args, &timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(timer, 25000));

    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
    start_web();
    ESP_LOGI("stamp", "Hello, Stamp-P4X! Open your device URL in EspHub to control G18.");
}
