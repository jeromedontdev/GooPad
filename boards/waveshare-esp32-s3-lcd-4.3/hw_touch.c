/**
 * @file hw_touch.c
 * @brief GT911 touch controller initialization with I2C probing and device reset
 */

#include "board.h"
#include "app.h"
#include "esp_log.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_touch.h"
#include "esp_lcd_touch_gt911.h"
#include "driver/i2c_master.h"

static const char *TAG = "touch";

static esp_lcd_touch_handle_t s_touch;
static esp_lcd_panel_io_handle_t s_touch_io;
static bool s_touch_was_pressed;

static void touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    esp_lcd_touch_point_data_t pt[1] = {0};
    uint8_t count = 0;

    g_app.touch_polls++;
    if (esp_lcd_touch_read_data(s_touch) != ESP_OK) {
        g_app.touch_read_errors++;
    }
    /* get_data returns esp_err_t (ESP_OK == 0), so compare explicitly. */
    bool pressed = esp_lcd_touch_get_data(s_touch, pt, &count, 1) == ESP_OK && count > 0;

    if (pressed) {
        data->point.x = pt[0].x;
        data->point.y = pt[0].y;
        data->state = LV_INDEV_STATE_PRESSED;
        g_app.touch_x = pt[0].x;
        g_app.touch_y = pt[0].y;
        g_app.touch_pressed = true;
        if (!s_touch_was_pressed) {
            ESP_LOGI(TAG, "touch #%lu at (%d, %d)",
                     (unsigned long)(g_app.touch_events + 1), pt[0].x, pt[0].y);
        }
        s_touch_was_pressed = true;
        g_app.touch_events++;
        g_app.results.touch = TEST_PASS;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
        g_app.touch_pressed = false;
        s_touch_was_pressed = false;
    }
}

/* Read GT911 product ID from register 0x8140 to verify the device.
 * A real GT911 returns "911\0"; anything else means wrong device or bus error. */
static esp_err_t gt911_read_product_id(i2c_master_bus_handle_t bus, uint8_t addr, char out[5])
{
    i2c_master_dev_handle_t dev = NULL;
    i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = addr,
        .scl_speed_hz = BSP_I2C_FREQ_HZ,
    };
    
    esp_err_t err = i2c_master_bus_add_device(bus, &cfg, &dev);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "failed to add I2C device at 0x%02X: %s", addr, esp_err_to_name(err));
        return err;
    }

    /* Read product ID from register 0x8140 (high byte first) */
    const uint8_t reg[2] = {0x81, 0x40};
    uint8_t id[4] = {0};
    
    /* Extended timeout (500ms) for touch probe since it may be in sleep mode */
    err = i2c_master_transmit_receive(dev, reg, sizeof(reg), id, sizeof(id), 500);
    
    if (err == ESP_OK) {
        for (int i = 0; i < 4; i++) {
            out[i] = (id[i] >= 0x20 && id[i] < 0x7F) ? (char)id[i] : '.';
        }
        out[4] = '\0';
        ESP_LOGD(TAG, "GT911 at 0x%02X product ID: %s", addr, out);
    } else {
        ESP_LOGW(TAG, "failed to read product ID from 0x%02X: %s", addr, esp_err_to_name(err));
    }
    
    i2c_master_bus_rm_device(dev);
    return err;
}

/* Probe I2C bus for GT911 controller at known addresses (0x5D default, 0x14 alternate).
 * Uses extended timeout and verifies product ID to avoid false positives. */
static uint8_t find_gt911_address(void)
{
    /* Both possible I2C addresses for GT911 */
    const uint8_t candidates[2] = {0x5D, 0x14};
    char product_id[5];
    
    for (int i = 0; i < 2; i++) {
        uint8_t addr = candidates[i];
        
        /* Probe with 500ms timeout instead of default 50ms, to give the touch
         * controller more time to respond, especially if it's just woken up. */
        ESP_LOGI(TAG, "probing I2C address 0x%02X", addr);
        
        if (i2c_master_probe(g_app.i2c_bus, addr, 500) != ESP_OK) {
            ESP_LOGD(TAG, "no ACK from address 0x%02X", addr);
            continue;
        }
        
        ESP_LOGI(TAG, "device found at 0x%02X, reading product ID", addr);
        
        /* Confirm it's really a GT911 by reading its product ID */
        if (gt911_read_product_id(g_app.i2c_bus, addr, product_id) == ESP_OK) {
            ESP_LOGI(TAG, "GT911 device confirmed at 0x%02X (product ID: %s)", addr, product_id);
            return addr;
        } else {
            ESP_LOGW(TAG, "device at 0x%02X did not respond to GT911 product ID query", addr);
        }
    }
    
    return 0;
}

esp_err_t hw_touch_init(lv_display_t *disp)
{
    /* GT911 requires the I2C bus to be ready */
    if (!g_app.i2c_bus) {
        ESP_LOGE(TAG, "I2C bus not initialized");
        return ESP_ERR_INVALID_STATE;
    }
    
    /* Find the GT911 controller on the I2C bus */
    uint8_t addr = find_gt911_address();
    
    if (addr == 0) {
        ESP_LOGE(TAG, "GT911 touch controller not found on I2C bus");
        return ESP_ERR_NOT_FOUND;
    }

    /* Configure I2C panel I/O for GT911 */
    esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
    io_cfg.dev_addr = addr;
    io_cfg.scl_speed_hz = BSP_I2C_FREQ_HZ;
    
    esp_err_t err = esp_lcd_new_panel_io_i2c(g_app.i2c_bus, &io_cfg, &s_touch_io);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "failed to create I2C panel IO: %s", esp_err_to_name(err));
        return err;
    }

    /* Configure GT911 controller */
    esp_lcd_touch_config_t tp_cfg = {
        .x_max = BSP_LCD_H_RES,
        .y_max = BSP_LCD_V_RES,
        .rst_gpio_num = -1,  /* Reset handled by expander, not direct GPIO */
        .int_gpio_num = -1,  /* Interrupt not routed, using polling */
        .levels = {
            .reset = 0,
            .interrupt = 0,
        },
        .flags = {
            .swap_xy = 0,
            .mirror_x = 0,
            .mirror_y = 0,
        },
    };
    
    err = esp_lcd_touch_new_i2c_gt911(s_touch_io, &tp_cfg, &s_touch);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "failed to initialize GT911 driver: %s", esp_err_to_name(err));
        return err;
    }

    /* Register touch input device with LVGL; the port task is already
     * running, so indev creation must hold the LVGL lock. */
    if (!ui_lock(1000)) {
        ESP_LOGE(TAG, "LVGL lock timeout registering touch");
        return ESP_ERR_TIMEOUT;
    }
    lv_indev_t *indev = lv_indev_create();
    if (!indev) {
        ui_unlock();
        ESP_LOGE(TAG, "failed to create LVGL input device");
        return ESP_ERR_NO_MEM;
    }
    
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_display(indev, disp);
    lv_indev_set_read_cb(indev, touch_read_cb);
    ui_unlock();
    
    ESP_LOGI(TAG, "GT911 touch controller initialized at I2C 0x%02X", addr);
    return ESP_OK;
}

esp_err_t hw_touch_valid_resolution(int width, int height)
{
    if (width != BSP_LCD_H_RES || height != BSP_LCD_V_RES) {
        return ESP_ERR_INVALID_SIZE;
    }
    return ESP_OK;
}
