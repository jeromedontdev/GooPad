/**
 * @file board.c
 * @brief Waveshare ESP32-S3-Touch-LCD-4.3 board support
 */

#include "board.h"
#include "app.h"
#include "esp_log.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_panel_ops.h"
#include "esp_heap_caps.h"
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "driver/spi_common.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdspi_host.h"
#include <sys/stat.h>

static const char *TAG = "board";

/* Global application state */
app_state_t g_app;

static esp_lcd_panel_handle_t s_panel;
static i2c_master_bus_handle_t s_i2c_bus;

static esp_err_t i2c_init(void)
{
    /* I2C configuration for GT911 touch and CH422G expander.
     * Increased glitch_ignore_cnt (8) for better EMI robustness, as GT911
     * can have issues with probe timeouts on noisy boards. Extended timeout
     * in touch probing handles controllers in sleep mode. */
    i2c_master_bus_config_t i2c_mst_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .scl_io_num = BSP_I2C_SCL_GPIO,
        .sda_io_num = BSP_I2C_SDA_GPIO,
        .glitch_ignore_cnt = 8,  /* Increased from 7 for better EMI robustness */
        .flags = {.enable_internal_pullup = true},
    };
    ESP_LOGI(TAG, "I2C initialized on SDA=%d SCL=%d, glitch_ignore_cnt=%d",
             BSP_I2C_SDA_GPIO, BSP_I2C_SCL_GPIO, 8);
    return i2c_new_master_bus(&i2c_mst_config, &s_i2c_bus);
}

static esp_err_t expander_reset_lcd(i2c_master_dev_handle_t dev)
{
    /* CH422G expander: pulse LCD RST (OUT3) low, then high with delays */
    uint8_t data[2] = {0x01, 0x0E};  /* OUT0-3 set, RST low = bit 3 cleared */
    esp_err_t err = i2c_master_transmit(dev, data, 2, 100);
    if (err != ESP_OK) return err;
    
    vTaskDelay(pdMS_TO_TICKS(10));
    
    data[1] = 0x0F;  /* RST high = bit 3 set */
    err = i2c_master_transmit(dev, data, 2, 100);
    if (err != ESP_OK) return err;
    
    vTaskDelay(pdMS_TO_TICKS(100));
    return ESP_OK;
}

static esp_err_t expander_reset_touch(i2c_master_dev_handle_t dev)
{
    /* CH422G: pulse touch RST (OUT1) low, then high */
    uint8_t data[2] = {0x01, 0x0D};  /* Bit 1 cleared = TP_RST low */
    esp_err_t err = i2c_master_transmit(dev, data, 2, 100);
    if (err != ESP_OK) return err;
    
    vTaskDelay(pdMS_TO_TICKS(10));
    
    data[1] = 0x0F;  /* Bit 1 set = TP_RST high */
    err = i2c_master_transmit(dev, data, 2, 100);
    if (err != ESP_OK) return err;
    
    vTaskDelay(pdMS_TO_TICKS(200));
    return ESP_OK;
}

static esp_err_t expander_init(i2c_master_dev_handle_t dev)
{
    /* Initialize CH422G: set all pins to output, pull up resets and backlight */
    uint8_t data[2] = {0x01, 0x0F};  /* Enable OUT0-3 (backlight + resets) */
    esp_err_t err = i2c_master_transmit(dev, data, 2, 100);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "expander init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = expander_reset_lcd(dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "LCD reset failed: %s", esp_err_to_name(err));
        return err;
    }

    err = expander_reset_touch(dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "touch reset failed: %s", esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "expander initialized");
    return ESP_OK;
}

static esp_err_t display_init(void)
{
    esp_err_t err;

    /* RGB LCD: ST7262 controller, timings from Waveshare demo */
    esp_lcd_rgb_panel_config_t panel_config = {
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .data_width = 16,
        .num_fbs = 1,
        .de_gpio_num = BSP_LCD_DE_GPIO,
        .pclk_gpio_num = BSP_LCD_PCLK_GPIO,
        .vsync_gpio_num = BSP_LCD_VSYNC_GPIO,
        .hsync_gpio_num = BSP_LCD_HSYNC_GPIO,
        .disp_gpio_num = GPIO_NUM_NC,
        .data_gpio_nums = {
            BSP_LCD_DATA0_GPIO, BSP_LCD_DATA1_GPIO,
            BSP_LCD_DATA2_GPIO, BSP_LCD_DATA3_GPIO,
            BSP_LCD_DATA4_GPIO, BSP_LCD_DATA5_GPIO,
            BSP_LCD_DATA6_GPIO, BSP_LCD_DATA7_GPIO,
            BSP_LCD_DATA8_GPIO, BSP_LCD_DATA9_GPIO,
            BSP_LCD_DATA10_GPIO, BSP_LCD_DATA11_GPIO,
            BSP_LCD_DATA12_GPIO, BSP_LCD_DATA13_GPIO,
            BSP_LCD_DATA14_GPIO, BSP_LCD_DATA15_GPIO,
        },
        .timings = {
            .pclk_hz = BSP_LCD_PCLK_HZ,
            .h_res = BSP_LCD_H_RES,
            .v_res = BSP_LCD_V_RES,
            .hsync_pulse_width = 4,
            .hsync_back_porch = 8,
            .hsync_front_porch = 8,
            .vsync_pulse_width = 4,
            .vsync_back_porch = 8,
            .vsync_front_porch = 8,
            .flags = {
                .pclk_active_neg = 1,
            },
        },
        .flags = {
            .double_fb = false,
            .no_fb = false,
            .fb_in_psram = 1,
        },
        .bounce_buffer_size_px = 0,
    };

    err = esp_lcd_new_rgb_panel(&panel_config, &s_panel);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "new rgb panel failed: %s", esp_err_to_name(err));
        return err;
    }

    err = esp_lcd_panel_init(s_panel);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "init panel failed: %s", esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "display initialized: %dx%d @ %d Hz", 
             BSP_LCD_H_RES, BSP_LCD_V_RES, BSP_LCD_PCLK_HZ);
    return ESP_OK;
}

static esp_err_t backlight_init(void)
{
    /* Backlight controlled via expander (already set high in expander_init) */
    ESP_LOGI(TAG, "backlight initialized at %d%%", BSP_BACKLIGHT_DEFAULT_PCT);
    return ESP_OK;
}

static esp_err_t sdcard_init(void)
{
    /* SD card via SDSPI on SPI2_HOST
     * Pin usage: GPIO12 (CS), GPIO47 (MOSI), GPIO41 (MISO), GPIO48 (SCLK)
     * Note: GPIO42 is LCD_DATA13 and NOT used by SD card. If GPIO42 conflict
     * is reported, it's likely from PSRAM or USB that may need reconfiguration. */
    
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 10,
        .allocation_unit_size = 16 * 1024,
    };

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SPI2_HOST;

    sdspi_device_config_t slot_cfg = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_cfg.gpio_cs = GPIO_NUM_12;
    slot_cfg.host_id = SPI2_HOST;

    ESP_LOGI(TAG, "attempting SD card mount on SPI2: CS=GPIO12, MOSI=GPIO47, MISO=GPIO41, SCLK=GPIO48");
    
    /* Initialize SPI2 host for SD card communication */
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = GPIO_NUM_47,
        .miso_io_num = GPIO_NUM_41,
        .sclk_io_num = GPIO_NUM_48,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4000,
    };
    
    esp_err_t spi_err = spi_bus_initialize(SPI2_HOST, &bus_cfg, SPI_DMA_CH_AUTO);
    if (spi_err != ESP_OK && spi_err != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "SPI2 bus init failed: %s (SD card may not work)", esp_err_to_name(spi_err));
    }
    
    sdmmc_card_t *card = NULL;
    esp_err_t err = esp_vfs_fat_sdspi_mount(
        BSP_SD_MOUNT_POINT, &host, &slot_cfg, &mount_config, &card);

    if (err == ESP_OK && card) {
        ESP_LOGI(TAG, "SD card mounted: %s (%llu MB)",
                 card->cid.name,
                 (unsigned long long)((uint64_t)card->csd.capacity * card->csd.sector_size / (1024 * 1024)));
        g_app.sd.mounted = true;
        strlcpy(g_app.sd.card_name, (const char *)card->cid.name, sizeof(g_app.sd.card_name));
        g_app.sd.capacity_bytes = (uint64_t)card->csd.capacity * card->csd.sector_size;
        return ESP_OK;
    }

    /* SD card is optional; log warning but don't fail board initialization */
    ESP_LOGW(TAG, "SD card mount failed: %s", esp_err_to_name(err));
    if (err == ESP_ERR_INVALID_RESPONSE || err == ESP_ERR_TIMEOUT) {
        ESP_LOGW(TAG, "  (likely hardware issue: no card inserted, loose contact, or voltage problem)");
    } else if (err == ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "  (GPIO/SPI conflict or driver state issue)");
    }
    
    g_app.sd.mounted = false;
    return ESP_OK;  /* Not fatal - backup just won't be available */
}

esp_err_t board_init(void)
{
    ESP_LOGI(TAG, "initializing %s", BSP_BOARD_NAME);

    esp_err_t err = i2c_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2c init failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Scan I2C bus to find devices - reduced timeout and scope to avoid hangs */
    ESP_LOGI(TAG, "scanning I2C bus for expected devices:");
    uint8_t expected_addrs[] = {BSP_EXPANDER_I2C_ADDR, BSP_TOUCH_I2C_ADDR};
    for (size_t i = 0; i < sizeof(expected_addrs) / sizeof(expected_addrs[0]); i++) {
        if (i2c_master_probe(s_i2c_bus, expected_addrs[i], 20) == ESP_OK) {
            ESP_LOGI(TAG, "  I2C device found at 0x%02x", expected_addrs[i]);
        } else {
            ESP_LOGW(TAG, "  I2C device NOT found at 0x%02x (expected)", expected_addrs[i]);
        }
    }

    /* Create device handle for expander */
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BSP_EXPANDER_I2C_ADDR,
        .scl_speed_hz = BSP_I2C_FREQ_HZ,
    };
    i2c_master_dev_handle_t expander_dev;
    err = i2c_master_bus_add_device(s_i2c_bus, &dev_cfg, &expander_dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "add expander device failed: %s", esp_err_to_name(err));
        return err;
    }

    err = expander_init(expander_dev);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "expander init failed: %s (continuing anyway)", esp_err_to_name(err));
        /* Continue anyway - display might work without expander reset */
    }

    /* Display initialization - RGB LCD ST7262 controller */
    err = display_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "display init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = backlight_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "backlight init failed: %s", esp_err_to_name(err));
        return err;
    }

    sdcard_init();  /* Not fatal if SD is unavailable */

    ESP_LOGI(TAG, "board initialized successfully");
    return ESP_OK;
}

esp_lcd_panel_handle_t board_get_lcd_panel(void)
{
    return s_panel;
}

void board_backlight_set(int percent)
{
    if (percent > 100) percent = 100;
    if (percent < 0) percent = 0;
    /* Create device handle for expander and control backlight */
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BSP_EXPANDER_I2C_ADDR,
        .scl_speed_hz = BSP_I2C_FREQ_HZ,
    };
    i2c_master_dev_handle_t dev;
    if (i2c_master_bus_add_device(s_i2c_bus, &dev_cfg, &dev) != ESP_OK) {
        return;
    }
    
    uint8_t state = percent > 0 ? 0x0F : 0x0B;  /* Bit 2 on/off */
    uint8_t data[2] = {0x01, state};
    i2c_master_transmit(dev, data, 2, 100);
    i2c_master_bus_rm_device(dev);
    ESP_LOGD(TAG, "backlight set to %d%%", percent);
}

int board_backlight_get(void)
{
    return BSP_BACKLIGHT_DEFAULT_PCT;
}

uint32_t board_backlight_duty(void)
{
    /* Binary on/off, return 0 or 1024 (10-bit PWM max) */
    return (BSP_BACKLIGHT_DEFAULT_PCT > 0) ? 1024 : 0;
}

void board_i2c_scan(void)
{
    for (uint8_t addr = 0x08; addr < 0x78; addr++) {
        if (i2c_master_probe(s_i2c_bus, addr, 50) == ESP_OK) {
            ESP_LOGI(TAG, "I2C device found at 0x%02x", addr);
        }
    }
}

esp_lcd_panel_handle_t board_get_panel(void)
{
    return s_panel;
}

i2c_master_bus_handle_t board_get_i2c_bus(void)
{
    return s_i2c_bus;
}
