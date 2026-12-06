/*
 * Shared application state for the 4848S040 hardware test firmware.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "driver/i2c_master.h"
#include "lvgl.h"
#include "goopad_time.h"

typedef enum {
    TEST_UNKNOWN = 0,
    TEST_PASS,
    TEST_FAIL,
    TEST_SKIP,
} test_status_t;

typedef struct {
    bool present;
    bool charging;
    bool charge_full;
    int level_pct;      /* -1 when unknown */
    uint8_t reg70;
    uint8_t reg71;
    uint8_t reg72;
    uint8_t reg77;
    uint8_t reg78;

    /* Power history, kept even when the PMIC cannot be read. */
    int last_reset;         /* esp_reset_reason_t of the previous boot */
    uint32_t boot_count;
    uint32_t brownout_count;
} power_info_t;

typedef struct {
    bool mounted;
    char card_name[16];
    uint64_t capacity_bytes;
    uint32_t sector_size;
    int file_count;
    bool write_ok;
    char last_error[64];
} sd_info_t;

typedef struct {
    test_status_t display;
    test_status_t touch;
    test_status_t power;
    test_status_t sdcard;
    test_status_t audio;
    test_status_t i2c;
    test_status_t wifi;
    test_status_t ble;
} test_results_t;

/* WiFi scan results. */
#define HW_WIFI_MAX_APS 12

typedef struct {
    char ssid[33];
    int rssi;
    int channel;
    int auth;
} wifi_ap_t;

typedef struct {
    bool ready;
    volatile bool scanning;
    int ap_count;
    uint32_t scan_count;
    wifi_ap_t aps[HW_WIFI_MAX_APS];
} wifi_info_t;

/* BLE scan results. */
#define HW_BLE_MAX_DEVICES 12

typedef struct {
    char name[24];
    int rssi;
    int addr_type;
} ble_dev_t;

typedef struct {
    bool ready;
    volatile bool scanning;
    int device_count;
    uint32_t scan_count;
    ble_dev_t devices[HW_BLE_MAX_DEVICES];
} ble_info_t;

typedef struct {
    test_results_t results;
    power_info_t power;
    sd_info_t sd;
    wifi_info_t wifi;
    ble_info_t ble;

    /* Touch diagnostics, updated by the LVGL indev read callback. */
    bool touch_present;             /* controller answered on I2C */
    char touch_product_id[5];       /* "911" when a GT911 is fitted */
    volatile int touch_x;
    volatile int touch_y;
    volatile bool touch_pressed;
    volatile uint32_t touch_events;
    volatile uint32_t touch_polls;        /* read attempts, proves the path runs */
    volatile uint32_t touch_read_errors;  /* I2C failures from the controller */

    /* I2C scan results. */
    uint8_t i2c_found[16];
    int i2c_found_count;

    /* Audio diagnostics. */
    volatile uint32_t audio_bytes_written;
    volatile uint32_t audio_tones_played;
    volatile uint32_t audio_peak;
    volatile uint32_t rendered_tiles;
    volatile uint32_t rendered_pages;
    volatile uint32_t empty_tiles;
    volatile uint32_t symbol_fallbacks;
    volatile uint32_t widget_count;
    volatile uint32_t gif_count;
    volatile uint32_t gif_loops;

    i2c_master_bus_handle_t i2c_bus;
    lv_display_t *disp;
} app_state_t;

extern app_state_t g_app;

/* board.c */
esp_err_t board_init(void);
void board_backlight_set(int percent);
int board_backlight_get(void);
uint32_t board_backlight_duty(void);
void board_i2c_scan(void);
i2c_master_bus_handle_t board_get_i2c_bus(void);

/* settings.c */
void settings_load(void);
void settings_flush(void);

/* ui.c */
void ui_init(lv_display_t *disp);
bool ui_lock(uint32_t timeout_ms);
void ui_unlock(void);
void ui_refresh(void);

/* GooPad product UI and macro service. */
void goopad_ui_boot(lv_display_t *disp);
void goopad_ui_init(lv_display_t *disp);
void goopad_ui_capture_frame(const uint8_t *frame, const lv_area_t *area, bool last);
/* Serial test hooks: direction 1 = next, -1 = previous, 0 = ping-pong. */
esp_err_t goopad_ui_test_swipe(int direction, unsigned count, unsigned gap_ms);
esp_err_t goopad_ui_test_swipe_stop(void);
esp_err_t goopad_ui_page_status(int *page, int *count, bool *scrolling);
void goopad_init(void);
void goopad_wifi_join(const char *ssid, const char *password);
bool goopad_wifi_connected(void);
bool goopad_wifi_connecting(void);
bool goopad_configured(void);
void goopad_get_config(char *out, size_t capacity);
bool goopad_alarm_ready(void);
esp_err_t goopad_install_ota_from_sd(void);
esp_err_t goopad_trigger(unsigned index);
esp_err_t goopad_media_skip(unsigned index);
esp_err_t goopad_navigation_sound(unsigned index);
const char *goopad_initial_password(void);
esp_err_t goopad_set_controls(int brightness, int volume);
void goopad_get_address(char *out, size_t capacity);
void goopad_monitor_text(char *out, size_t capacity);
#define GOOPAD_PC_STAT_COUNT 11
int goopad_pc_stat_index(const char *key);
const char *goopad_pc_stat_key(unsigned index);
void goopad_pc_stat_text(unsigned index, bool fahrenheit, char *out, size_t capacity);
void goopad_request_text(unsigned index, char *out, size_t capacity);
typedef struct {
    uint32_t background, gradient, text, accent;
} goopad_widget_style_t;
const goopad_widget_style_t *goopad_widget_style(const char *key);
bool goopad_widget_graphic_valid(const char *graphic, const char *widget, const char *stat);
bool goopad_pc_stat_value(unsigned index, double *out);
void goopad_live_widget_text(unsigned index, char *out, size_t capacity);
void goopad_live_set_visible(uint32_t mask);
uint32_t goopad_live_visible(void);
int goopad_weather_code(unsigned index);
bool goopad_prepare_gif(uint8_t *data, size_t *size, size_t capacity);
#ifdef GOOPAD_CAPACITY_TEST
esp_err_t goopad_capacity_set(const char *kind, unsigned count);
bool goopad_capacity_active(void);
#endif

/* hw_*.c */
esp_err_t hw_display_init(lv_display_t **out_disp);
esp_err_t hw_touch_init(lv_display_t *disp);
esp_err_t hw_power_init(void);
void hw_power_poll(void);
esp_err_t hw_sdcard_init(void);
esp_err_t hw_sdcard_remount(void);
esp_err_t hw_audio_init(void);
void hw_audio_play_tone(int freq_hz, int duration_ms);
void hw_audio_play_square(int freq_hz, int duration_ms);
void hw_audio_play_sweep(void);
void hw_audio_set_volume(int percent);
int hw_audio_get_volume(void);
esp_err_t hw_audio_set_bits(int bits);
int hw_audio_get_bits(void);
int hw_audio_get_pending_bits(void);
void hw_audio_set_channel(int ch);
int hw_audio_get_channel(void);
void hw_audio_suspend(void);
void hw_audio_restore_pins(void);
void hw_audio_selftest(void);
esp_err_t hw_audio_play_sound(const char *sound, const char *file_key);
bool hw_audio_busy(void);
bool hw_audio_valid_wav(const uint8_t *header, size_t size);
void hw_info_init(void);
void console_init(void);

/* hw_wifi.c */
esp_err_t hw_wifi_init(void);
esp_err_t hw_wifi_start(void);
esp_err_t hw_wifi_connect(const char *ssid, const char *password);
esp_err_t hw_wifi_scan(void);
void hw_wifi_stop(void);

/* hw_ble.c */
esp_err_t hw_ble_init(void);
esp_err_t hw_ble_scan(int duration_ms);
void hw_ble_stop(void);
