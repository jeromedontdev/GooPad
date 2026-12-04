#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <setjmp.h>
#include "cJSON.h"

#define CONFIG_MAX_BYTES 4096
#define MEDIA_TEXT_BYTES 1024
#define GOOPAD_PC_STAT_COUNT 11
#define MALLOC_CAP_SPIRAM 0
#define MALLOC_CAP_8BIT 0
#define ESP_OK 0
#define ESP_ERR_NO_MEM 1
#define ESP_ERR_NVS_NOT_ENOUGH_SPACE 2
#define HTTPD_500_INTERNAL_SERVER_ERROR 500
#define HTTPD_400_BAD_REQUEST 400
#define pdMS_TO_TICKS(x) (x)
#define NETWORK_PC 0
#define portMAX_DELAY 0
#define TAG "test"
#define portENTER_CRITICAL(x) ((void)(x))
#define portEXIT_CRITICAL(x) ((void)(x))
#define ESP_LOGE(...) ((void)0)
#define ESP_LOGW(...) ((void)0)

typedef int esp_err_t;
typedef struct { const char *body; } httpd_req_t;
typedef void *esp_http_client_handle_t;
typedef struct {
    const char *url;
    int timeout_ms;
    bool is_async, disable_auto_redirect;
} esp_http_client_config_t;
static int s_monitor_lock, s_live_lock, s_action_lock;
static char s_monitor_text[64];
static double s_monitor_values[GOOPAD_PC_STAT_COUNT];
static bool s_monitor_valid[GOOPAD_PC_STAT_COUNT], s_monitor_sampling;
static char *s_media_text;
static uint32_t s_media_mask, s_media_poll_ms, s_media_revision, s_media_age_ms;
static bool s_media_waiting, s_connected = true;
static const char *configs[] = {
    "{\"macros\":[{\"actionMode\":\"widget\",\"widget\":\"pc_monitor\",\"pcStat\":\"cpu\","
    "\"url\":\"https://old/monitor\",\"secret\":\"old\"},"
    "{\"actionMode\":\"widget\",\"widget\":\"now_playing\"}],\"companionCertificate\":\"old\"}",
    "{\"macros\":[{\"actionMode\":\"widget\",\"widget\":\"pc_monitor\",\"pcStat\":\"cpu\","
    "\"url\":\"https://new/monitor\",\"secret\":\"new\"},"
    "{\"actionMode\":\"widget\",\"widget\":\"now_playing\"}],\"companionCertificate\":\"new\"}"
};
static int requests, delays;
static uint32_t visible_mask = 1;
static int s_config_lock;
static char config_storage[CONFIG_MAX_BYTES + 1], *s_config = config_storage;
static uint32_t s_companion_config_epoch;
static unsigned s_config_revision;
static char request_text[32][192], (*s_request_text)[192] = request_text;
static int save_result;
static int64_t clock_us = 1000000;
static jmp_buf done;

static size_t strlcpy(char *dest, const char *src, size_t size)
{
    size_t n = strlen(src);
    if (size) { size_t copy = n < size - 1 ? n : size - 1; memcpy(dest, src, copy); dest[copy] = 0; }
    return n;
}
static void *heap_caps_malloc(size_t n, int caps) { (void)caps; return malloc(n); }
static void *heap_caps_calloc(size_t n, size_t size, int caps) { (void)caps; return calloc(n, size); }
static void goopad_get_config(char *out, size_t n) { strlcpy(out, s_config, n); }
static void xSemaphoreTake(int lock, int wait) { (void)lock; (void)wait; }
static void xSemaphoreGive(int lock) { (void)lock; }
static int auth_required(httpd_req_t *req) { (void)req; return ESP_OK; }
static int receive_body(httpd_req_t *req, char **body)
{
    size_t n = strlen(req->body) + 1;
    *body = malloc(n);
    if (!*body) return ESP_ERR_NO_MEM;
    memcpy(*body, req->body, n);
    return ESP_OK;
}
static bool validate_config(const char *body) { (void)body; return true; }
static int goopad_config_storage_save(const char *body) { (void)body; return save_result; }
static int httpd_resp_send_err(httpd_req_t *req, int status, const char *message)
{ (void)req; (void)message; return status; }
static void httpd_resp_set_type(httpd_req_t *req, const char *type) { (void)req; (void)type; }
static int httpd_resp_sendstr(httpd_req_t *req, const char *text)
{ (void)req; (void)text; return ESP_OK; }

#include "config_save.inc"

static uint32_t goopad_live_visible(void) { return visible_mask; }
static int64_t esp_timer_get_time(void) { return clock_us; }
static bool valid_url(const char *url) { return url && !strncmp(url, "https://", 8); }
static bool valid_companion_certificate(cJSON *cert) { return cJSON_IsString(cert); }
static bool goopad_companion_resolve(cJSON *r, cJSON *i, char *u, size_t n, const char **s)
{ (void)r; (void)i; (void)u; (void)n; (void)s; return false; }
static bool network_priority_pending(void) { return false; }
static int network_begin(int wait, int source) { (void)wait; (void)source; return ESP_OK; }
static int network_begin_background(int source) { (void)source; return ESP_OK; }
static void network_end(void) {}
static void client_tls(esp_http_client_config_t *c, const char *cert) { (void)c; (void)cert; }
static esp_http_client_handle_t esp_http_client_init(esp_http_client_config_t *c) { (void)c; return (void *)1; }
static void esp_http_client_cleanup(esp_http_client_handle_t c) { (void)c; }
static void esp_http_client_set_header(esp_http_client_handle_t c, const char *k, const char *v)
{ (void)c; (void)k; (void)v; }
static void esp_http_client_get_and_clear_last_tls_error(esp_http_client_handle_t c, int *a, int *b)
{ (void)c; *a = *b = 0; }
static int esp_http_client_close(esp_http_client_handle_t c) { (void)c; return ESP_OK; }
static int goopad_network_background_get(esp_http_client_handle_t c, char *data, size_t n,
    int deadline, bool redirect, bool (*pending)(void), int *status, bool *preempted)
{
    (void)c; (void)deadline; (void)redirect; (void)pending; (void)preempted;
    requests++;
    if (requests == 6) {
        assert(!s_monitor_valid[1] && strcmp(s_media_text, "Old song\nArtist"));
    }
    *status = requests == 2 || requests == 6 ? 503 : 200;
    strlcpy(data, requests == 3 ?
                 "{\"memoryPercent\":31,\"cpuPercent\":null,\"mediaAgeMs\":5000,"
                 "\"mediaStatus\":\"Playing\",\"mediaTitle\":\"Stale song\",\"mediaArtist\":\"Artist\"}" :
                 requests == 4 ?
                 "{\"memoryPercent\":31,\"cpuPercent\":null,\"mediaStatus\":\"Media unavailable\"}" :
                 "{\"memoryPercent\":30,\"cpuPercent\":42,"
                 "\"mediaStatus\":\"Playing\",\"mediaTitle\":\"Old song\",\"mediaArtist\":\"Artist\"}", n);
    if (requests == 5) {
        httpd_req_t changed = {configs[1]}, reverted = {configs[0]};
        assert(config_post_handler(&changed) == ESP_OK);
        assert(!s_monitor_valid[1] && strcmp(s_media_text, "Old song\nArtist"));
        assert(config_post_handler(&reverted) == ESP_OK);
    }
    return ESP_OK;
}
static void vTaskDelete(void *task) { (void)task; abort(); }
static void vTaskDelay(int ticks)
{
    (void)ticks;
    delays++;
    if (delays == 1) {
        assert(requests == 1 && s_monitor_valid[1] && s_monitor_values[1] == 42);
        assert(!strcmp(s_media_text, "Old song\nArtist"));
        visible_mask = 0;
    } else if (delays == 2) {
        assert(requests == 1);
        visible_mask = 1;
    } else if (delays == 3) {
        assert(requests == 2 && s_monitor_valid[1] && s_monitor_values[1] == 42);
        assert(!s_monitor_text[0] && !strcmp(s_media_text, "Old song\nArtist"));
        visible_mask = 2;
    } else if (delays == 4) {
        assert(requests == 3 && s_monitor_valid[1] && s_monitor_values[1] == 42);
        assert(s_monitor_values[2] == 31 && !strcmp(s_media_text, "Old song\nArtist"));
    } else if (delays == 5) {
        assert(requests == 4 && s_monitor_valid[1] && s_monitor_values[1] == 42);
        assert(!strcmp(s_media_text, "Old song\nArtist"));
    } else if (delays == 6) {
        assert(requests == 6 && !strcmp(s_config, configs[0]));
        assert(!s_monitor_valid[1] && strcmp(s_media_text, "Old song\nArtist"));
        longjmp(done, 1);
    }
    clock_us += 2000000;
}

#include "companion_worker.inc"

int main(void)
{
    char initial_media[MEDIA_TEXT_BYTES] = "Old song\nArtist";
    s_media_text = initial_media;
    strlcpy(s_config, configs[0], sizeof(config_storage));
    s_monitor_valid[1] = true;
    s_monitor_values[1] = 42;
    s_media_mask = 2;
    s_media_revision = 7; s_media_poll_ms = 8; s_media_age_ms = 9;
    httpd_req_t changed = {configs[1]}, unchanged = {configs[0]};
    save_result = ESP_ERR_NVS_NOT_ENOUGH_SPACE;
    assert(config_post_handler(&changed) == HTTPD_500_INTERNAL_SERVER_ERROR);
    assert(!strcmp(s_config, configs[0]) && s_companion_config_epoch == 0);
    assert(s_monitor_valid[1] && s_monitor_values[1] == 42);
    assert(!strcmp(s_media_text, "Old song\nArtist") && s_media_mask == 2);
    assert(s_media_revision == 7 && s_media_poll_ms == 8 && s_media_age_ms == 9);
    save_result = ESP_OK;
    assert(config_post_handler(&unchanged) == ESP_OK);
    assert(s_monitor_valid[1] && !strcmp(s_media_text, "Old song\nArtist"));
    assert(s_companion_config_epoch == 0);
    assert(config_post_handler(&changed) == ESP_OK);
    assert(!strcmp(s_config, configs[1]) && s_companion_config_epoch == 1);
    assert(!s_monitor_valid[1] && s_monitor_values[1] == 0 && !s_monitor_sampling);
    assert(!strcmp(s_media_text, "PC unavailable") && !s_media_mask);
    assert(!s_media_revision && !s_media_poll_ms && !s_media_age_ms);
    assert(config_post_handler(&unchanged) == ESP_OK);
    assert(monitor_interval_ms(false, false, false, false) == 0);
    assert(monitor_interval_ms(true, true, true, true) == 500);
    assert(monitor_interval_ms(true, false, true, true) == 2000);
    assert(monitor_interval_ms(true, false, false, true) == 5000);
    assert(monitor_interval_ms(true, false, false, false) == 30000);
    assert(monitor_fast_stat("cpu") && monitor_fast_stat("net_up"));
    assert(!monitor_fast_stat("ram") && !monitor_fast_stat("fan"));
    if (!setjmp(done)) monitor_task(NULL);
    puts("Companion worker polling tests passed");
    return 0;
}
