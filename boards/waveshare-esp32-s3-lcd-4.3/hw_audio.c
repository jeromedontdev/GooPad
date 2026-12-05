/**
 * @file hw_audio.c
 * @brief Audio not supported on Waveshare board (GPIO1/2/40 allocated to RGB LCD)
 *
 * On this board, the GPIO pins GPIO1 (BCLK), GPIO2 (LRCLK), and GPIO40 (DOUT)
 * are shared between the I2S audio interface and the RGB LCD data lines R0/R1/R4.
 * Since the board uses a 16-bit RGB LCD that requires these pins for video output,
 * audio support cannot be enabled without disabling the display. The LCD takes
 * priority and audio remains unsupported.
 */

#include "board.h"
#include "app.h"
#include "esp_log.h"

static const char *TAG = "hw_audio";

esp_err_t hw_audio_init(void)
{
    ESP_LOGW(TAG, "audio not supported (GPIO1/2/40 allocated to RGB LCD)");
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t hw_audio_play_wav(const char *path, uint8_t volume_pct)
{
    (void)path;
    (void)volume_pct;
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t hw_audio_play_gif_sound(void)
{
    return ESP_ERR_NOT_SUPPORTED;
}

void hw_audio_set_volume(int percent)
{
    (void)percent;
}

int hw_audio_get_volume(void)
{
    return 0;
}

bool hw_audio_valid_wav(const uint8_t *header, size_t size)
{
    (void)header;
    (void)size;
    return false;
}

esp_err_t hw_audio_stop(void)
{
    return ESP_OK;
}

bool hw_audio_busy(void)
{
    return false;
}

esp_err_t hw_audio_play_sound(const char *sound, const char *file_key)
{
    (void)sound;
    (void)file_key;
    return ESP_ERR_NOT_SUPPORTED;
}

int hw_audio_get_bits(void)
{
    return 0;
}

int hw_audio_get_pending_bits(void)
{
    return 0;
}

esp_err_t hw_audio_set_bits(int bits)
{
    (void)bits;
    return ESP_OK;
}

void hw_audio_restore_pins(void)
{
}

void hw_audio_suspend(void)
{
}

void hw_audio_set_channel(int ch)
{
    (void)ch;
}

int hw_audio_get_channel(void)
{
    return 0;
}

void hw_audio_play_tone(int freq_hz, int duration_ms)
{
    (void)freq_hz;
    (void)duration_ms;
}

void hw_audio_play_square(int freq_hz, int duration_ms)
{
    (void)freq_hz;
    (void)duration_ms;
}

void hw_audio_play_sweep(void)
{
}

void hw_audio_selftest(void)
{
}
