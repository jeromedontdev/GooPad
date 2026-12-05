/**
 * @file hw_gpio.c
 * @brief GPIO utilities (NVS boot counter, system info)
 */

#include "board.h"
#include "app.h"
#include "esp_log.h"
#include "nvs_flash.h"

static const char *TAG = "hw_gpio";

esp_err_t hw_gpio_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        err = nvs_flash_init();
    }

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS init failed: %s", esp_err_to_name(err));
        return err;
    }

    nvs_handle_t handle;
    err = nvs_open("system", NVS_READWRITE, &handle);
    if (err == ESP_OK) {
        uint32_t boot_count = 0;
        nvs_get_u32(handle, "boot_count", &boot_count);
        boot_count++;
        nvs_set_u32(handle, "boot_count", boot_count);
        nvs_commit(handle);
        nvs_close(handle);
        ESP_LOGI(TAG, "boot count: %lu", boot_count);
    }

    return ESP_OK;
}

void hw_info_init(void)
{
    /* Board info initialization */
}
