/**
 * @file hw_display.c
 * @brief Display initialization (LVGL setup) for Waveshare 4.3 board
 */

#include "board.h"
#include "app.h"
#include "esp_log.h"
#include "esp_lcd_panel_ops.h"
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

    /* Enable display (RGB doesn't have DISP line, so NOT_SUPPORTED is OK) */
    esp_err_t disp_err = esp_lcd_panel_disp_on_off(panel, true);
    if (disp_err != ESP_OK && disp_err != ESP_ERR_NOT_SUPPORTED) {
        ESP_LOGE(TAG, "Failed to enable display: %s", esp_err_to_name(disp_err));
        return disp_err;
    }

    /* Initialize LVGL */
    lv_init();

    /* Create LVGL display */
    s_disp = lv_display_create(BSP_LCD_H_RES, BSP_LCD_V_RES);
    if (!s_disp) {
        ESP_LOGE(TAG, "Failed to create LVGL display");
        return ESP_ERR_NO_MEM;
    }

    lv_display_set_color_format(s_disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(s_disp, NULL, NULL, BSP_LCD_H_RES * BSP_LCD_V_RES * 2, LV_DISPLAY_RENDER_MODE_PARTIAL);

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
