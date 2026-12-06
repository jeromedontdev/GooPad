/**
 * @file hw_display.c
 * @brief Display initialization (LVGL setup) for Waveshare 4.3 board
 */

#include "board.h"
#include "app.h"
#include "esp_log.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "lvgl.h"

static const char *TAG = "display";
static SemaphoreHandle_t s_lvgl_mutex = NULL;
static lv_display_t *s_disp = NULL;

esp_err_t hw_display_init(lv_display_t **out_disp)
{
    /* Create LVGL mutex for UI lock/unlock */
    s_lvgl_mutex = xSemaphoreCreateMutex();
    if (!s_lvgl_mutex) {
        ESP_LOGE(TAG, "Failed to create LVGL mutex");
        return ESP_ERR_NO_MEM;
    }
    
    /* Get panel handle from board.c */
    esp_lcd_panel_handle_t panel = board_get_panel();
    if (!panel) {
        ESP_LOGE(TAG, "Failed to get panel handle");
        return ESP_ERR_INVALID_STATE;
    }

    /* Initialize LVGL port library */
    const lvgl_port_cfg_t lvgl_cfg = {
        .task_priority = 4,
        .task_stack = 6144,
        .task_affinity = -1,
        .task_max_sleep_ms = 500,
        .timer_period_ms = 5
    };
    esp_err_t err = lvgl_port_init(&lvgl_cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "LVGL port init failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Configure display using LVGL port library */
    const lvgl_port_display_cfg_t disp_cfg = {
        .panel_handle = panel,
        .buffer_size = BSP_LCD_H_RES * BSP_LCD_V_RES,
        .double_buffer = 0,  /* Single buffer due to PSRAM constraints */
        .hres = BSP_LCD_H_RES,
        .vres = BSP_LCD_V_RES,
        .monochrome = false,
        .color_format = LV_COLOR_FORMAT_RGB565,
        .rotation = {
            .swap_xy = false,
            .mirror_x = false,
            .mirror_y = false,
        },
        .flags = {
            .buff_dma = false,
            .buff_spiram = true,  /* Allocate LVGL buffer in PSRAM */
            .full_refresh = false,
            .direct_mode = false,  /* Use buffered mode to avoid synchronization issues */
        }
    };

    const lvgl_port_display_rgb_cfg_t rgb_cfg = {
        .flags = {
            .bb_mode = false,  /* Not using bounce buffer mode */
            .avoid_tearing = false,  /* Disable to avoid synchronization issues */
        }
    };

    /* Add RGB display - this sets up all flush callbacks and synchronization */
    s_disp = lvgl_port_add_disp_rgb(&disp_cfg, &rgb_cfg);
    if (!s_disp) {
        ESP_LOGE(TAG, "Failed to create LVGL RGB display");
        return ESP_ERR_NO_MEM;
    }

    *out_disp = s_disp;
    return ESP_OK;
}

esp_err_t hw_display_set_backlight(int percent)
{
    board_backlight_set(percent);
    return ESP_OK;
}

int hw_display_get_backlight(void)
{
    return board_backlight_get();
}

esp_err_t hw_display_valid_dims(int width, int height)
{
    if (width != BSP_LCD_H_RES || height != BSP_LCD_V_RES) {
        return ESP_ERR_INVALID_SIZE;
    }
    return ESP_OK;
}

bool ui_lock(uint32_t timeout_ms)
{
    if (!s_lvgl_mutex) {
        return false;
    }
    TickType_t ticks = (timeout_ms == 0) ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms);
    return xSemaphoreTake(s_lvgl_mutex, ticks) == pdTRUE;
}

void ui_unlock(void)
{
    if (s_lvgl_mutex) {
        xSemaphoreGive(s_lvgl_mutex);
    }
}
