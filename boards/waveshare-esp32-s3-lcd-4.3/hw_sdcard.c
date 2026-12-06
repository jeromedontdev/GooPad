/**
 * @file hw_sdcard.c
 * @brief microSD on a dedicated SPI2 bus (MOSI 11, SCLK 12, MISO 13).
 *
 * The card's CS is CH422G EXIO4, which board_init() holds low, so the
 * SDSPI slot runs without a CS GPIO. Nothing else shares this bus.
 */

#include "board.h"
#include "app.h"

#include "driver/sdspi_host.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"

#include <dirent.h>
#include <stdio.h>

static const char *TAG = "sdcard";

#define SD_MAX_FREQ_KHZ 20000

static sdmmc_card_t *s_card;
static bool s_bus_ready;

static esp_err_t sd_bus_init(void)
{
    if (s_bus_ready) {
        return ESP_OK;
    }
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = BSP_SD_MOSI_GPIO,
        .miso_io_num = BSP_SD_MISO_GPIO,
        .sclk_io_num = BSP_SD_SCLK_GPIO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4000,
    };
    esp_err_t err = spi_bus_initialize(BSP_SD_SPI_HOST, &bus_cfg, SDSPI_DEFAULT_DMA);
    if (err == ESP_OK) {
        s_bus_ready = true;
    }
    return err;
}

static esp_err_t sd_mount(void)
{
    esp_err_t err = sd_bus_init();
    if (err != ESP_OK) {
        snprintf(g_app.sd.last_error, sizeof(g_app.sd.last_error), "SPI bus: %s",
                 esp_err_to_name(err));
        ESP_LOGE(TAG, "SPI bus init failed: %s", esp_err_to_name(err));
        g_app.sd.mounted = false;
        g_app.results.sdcard = TEST_FAIL;
        return err;
    }

    esp_vfs_fat_sdmmc_mount_config_t mount_cfg = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024,
    };

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = BSP_SD_SPI_HOST;
    host.max_freq_khz = SD_MAX_FREQ_KHZ;

    sdspi_device_config_t slot_cfg = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_cfg.gpio_cs = SDSPI_SLOT_NO_CS;
    slot_cfg.host_id = BSP_SD_SPI_HOST;

    err = esp_vfs_fat_sdspi_mount(BSP_SD_MOUNT_POINT, &host, &slot_cfg, &mount_cfg, &s_card);
    if (err != ESP_OK) {
        snprintf(g_app.sd.last_error, sizeof(g_app.sd.last_error), "%s",
                 err == ESP_ERR_TIMEOUT ? "no card inserted" : esp_err_to_name(err));
        ESP_LOGW(TAG, "no card (%s)", esp_err_to_name(err));
        s_card = NULL;
        g_app.sd.mounted = false;
        g_app.results.sdcard = (err == ESP_ERR_TIMEOUT) ? TEST_SKIP : TEST_FAIL;
        return err;
    }

    g_app.sd.mounted = true;
    g_app.sd.capacity_bytes = (uint64_t)s_card->csd.capacity * s_card->csd.sector_size;
    g_app.sd.sector_size = s_card->csd.sector_size;
    snprintf(g_app.sd.card_name, sizeof(g_app.sd.card_name), "%s", s_card->cid.name);
    ESP_LOGI(TAG, "card mounted: %s, %llu MB", g_app.sd.card_name,
             (unsigned long long)(g_app.sd.capacity_bytes / (1024 * 1024)));

    g_app.sd.file_count = 0;
    DIR *dir = opendir(BSP_SD_MOUNT_POINT);
    if (dir) {
        struct dirent *ent;
        while ((ent = readdir(dir)) != NULL) {
            if (ent->d_name[0] != '.') {
                g_app.sd.file_count++;
            }
        }
        closedir(dir);
    }
    g_app.results.sdcard = TEST_PASS;
    return ESP_OK;
}

esp_err_t hw_sdcard_init(void)
{
    return sd_mount();
}

esp_err_t hw_sdcard_remount(void)
{
    if (s_card) {
        esp_vfs_fat_sdcard_unmount(BSP_SD_MOUNT_POINT, s_card);
        s_card = NULL;
    }
    g_app.sd.mounted = false;
    g_app.sd.write_ok = false;
    g_app.sd.file_count = 0;
    g_app.sd.last_error[0] = '\0';
    return sd_mount();
}
