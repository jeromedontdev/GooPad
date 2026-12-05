/**
 * @file hw_sdcard.c
 * @brief SD card via SDSPI (initialized in board.c)
 */

#include "board.h"
#include "app.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"

static const char *TAG = "hw_sdcard";

esp_err_t hw_sdcard_init(void)
{
    if (!g_app.sd.mounted) {
        ESP_LOGW(TAG, "SD card not mounted; backup unavailable");
        return ESP_ERR_NOT_FOUND;
    }

    ESP_LOGI(TAG, "SD card ready: %s (%llu MB)",
             g_app.sd.card_name, (unsigned long long)(g_app.sd.capacity_bytes / (1024 * 1024)));
    return ESP_OK;
}

esp_err_t hw_sdcard_remount(void)
{
    return ESP_OK;
}
