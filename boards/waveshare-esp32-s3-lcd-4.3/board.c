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
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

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

/* The CH422G is not a register-addressed device: each command is a single
 * byte written to its own I2C address. 0x24 sets the system mode and 0x38
 * drives EXIO0-7. Pin use follows the Waveshare reference samples. */
#define CH422G_ADDR_MODE   0x24
#define CH422G_ADDR_OUTPUT 0x38
#define CH422G_MODE_IO_OE  0x01
#define EXIO_TP_RST BIT(1)
#define EXIO_LCD_BL BIT(2)
#define EXIO_LCD_RST BIT(3)
#define EXIO_SD_CS BIT(4)   /* Active low; held low because SD is the only SPI device */
#define BSP_TOUCH_INT_GPIO GPIO_NUM_4

static i2c_master_dev_handle_t s_exio_mode;
static i2c_master_dev_handle_t s_exio_out;
/* Shadow of the output latch so backlight changes keep reset and SD CS. */
static uint8_t s_exio_state = EXIO_TP_RST | EXIO_LCD_BL | EXIO_LCD_RST;

static esp_err_t exio_add(uint16_t addr, i2c_master_dev_handle_t *dev)
{
    i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = addr,
        .scl_speed_hz = BSP_I2C_FREQ_HZ,
    };
    return i2c_master_bus_add_device(s_i2c_bus, &cfg, dev);
}

static esp_err_t exio_write(uint8_t state)
{
    if (!s_exio_out) {
        return ESP_ERR_INVALID_STATE;
    }
    esp_err_t err = i2c_master_transmit(s_exio_out, &state, 1, 100);
    if (err == ESP_OK) {
        s_exio_state = state;
    }
    return err;
}

static esp_err_t expander_init(void)
{
    esp_err_t err = exio_add(CH422G_ADDR_MODE, &s_exio_mode);
    if (err == ESP_OK) {
        err = exio_add(CH422G_ADDR_OUTPUT, &s_exio_out);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "add expander device failed: %s", esp_err_to_name(err));
        return err;
    }

    uint8_t mode = CH422G_MODE_IO_OE;
    err = i2c_master_transmit(s_exio_mode, &mode, 1, 100);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "expander mode write failed: %s", esp_err_to_name(err));
        return err;
    }

    /* GT911 latches its I2C address from INT during reset; INT low selects
     * 0x5D, which the touch driver probes first. */
    gpio_config_t int_cfg = {
        .pin_bit_mask = BIT64(BSP_TOUCH_INT_GPIO),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&int_cfg);
    gpio_set_level(BSP_TOUCH_INT_GPIO, 0);

    uint8_t base = EXIO_LCD_BL | EXIO_LCD_RST;  /* SD CS low */
    err = exio_write(base);
    if (err == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(100));
        err = exio_write(base | EXIO_TP_RST);
    }
    vTaskDelay(pdMS_TO_TICKS(200));
    gpio_set_direction(BSP_TOUCH_INT_GPIO, GPIO_MODE_INPUT);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "expander output write failed: %s", esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "expander initialized (EXIO=0x%02x)", s_exio_state);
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
        /* Refill DMA from 10-line internal bounce buffers (Waveshare
         * reference); scanning PSRAM directly underruns whenever LVGL
         * redraws, which shifts the image horizontally. */
        .bounce_buffer_size_px = BSP_LCD_H_RES * 10,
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

typedef struct {
    TaskHandle_t caller;
    esp_err_t result;
} display_init_job_t;

static void display_init_task(void *arg)
{
    display_init_job_t *job = arg;
    job->result = display_init();
    xTaskNotifyGive(job->caller);
    vTaskDelete(NULL);
}

/* The RGB driver allocates its interrupt on the calling core, and with
 * bounce buffers that ISR copies ~30 MB/s out of PSRAM. Creating the panel
 * on core 1 keeps that load off core 0, where Wi-Fi runs. */
static esp_err_t display_init_on_core1(void)
{
    display_init_job_t job = {
        .caller = xTaskGetCurrentTaskHandle(),
        .result = ESP_FAIL,
    };
    if (xTaskCreatePinnedToCore(display_init_task, "lcd_init", 4096, &job,
                                uxTaskPriorityGet(NULL), NULL, 1) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    return job.result;
}

static esp_err_t backlight_init(void)
{
    /* Backlight controlled via expander (already set high in expander_init) */
    ESP_LOGI(TAG, "backlight initialized at %d%%", BSP_BACKLIGHT_DEFAULT_PCT);
    return ESP_OK;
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

    err = expander_init();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "expander init failed: %s (continuing anyway)", esp_err_to_name(err));
        /* Continue anyway - display might work without expander reset */
    }

    /* Display initialization - RGB LCD ST7262 controller */
    err = display_init_on_core1();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "display init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = backlight_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "backlight init failed: %s", esp_err_to_name(err));
        return err;
    }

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
    /* The backlight is a plain on/off expander output. */
    uint8_t state = percent > 0 ? (s_exio_state | EXIO_LCD_BL)
                                : (s_exio_state & ~EXIO_LCD_BL);
    exio_write(state);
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
