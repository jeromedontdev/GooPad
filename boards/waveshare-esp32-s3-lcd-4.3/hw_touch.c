/**
 * @file hw_touch.c
 * @brief Touch stub (main app handles touch initialization)
 */

#include "board.h"
#include "app.h"

esp_err_t hw_touch_init(lv_display_t *disp)
{
    /* Main app handles GT911 initialization via managed component */
    return ESP_OK;
}

esp_err_t hw_touch_valid_resolution(int width, int height)
{
    if (width != BSP_LCD_H_RES || height != BSP_LCD_V_RES) {
        return ESP_ERR_INVALID_SIZE;
    }
    return ESP_OK;
}
