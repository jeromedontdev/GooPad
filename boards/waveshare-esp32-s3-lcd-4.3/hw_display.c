/**
 * @file hw_display.c
 * @brief Display stub (main app handles LVGL setup)
 */

#include "board.h"
#include "app.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "hw_display";
static SemaphoreHandle_t s_lvgl_mutex = NULL;

esp_err_t hw_display_init(lv_display_t **out_disp)
{
    /* Create LVGL mutex for UI lock/unlock */
    s_lvgl_mutex = xSemaphoreCreateMutex();
    if (!s_lvgl_mutex) {
        ESP_LOGE(TAG, "Failed to create LVGL mutex");
        return ESP_ERR_NO_MEM;
    }
    
    /* Main app handles LVGL initialization; board.c provides RGB panel */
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
