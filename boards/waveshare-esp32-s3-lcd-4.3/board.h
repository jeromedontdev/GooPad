/**
 * @file board.h
 * @brief Waveshare ESP32-S3-Touch-LCD-4.3 board support (800x480 RGB LCD)
 */

#pragma once

#include <esp_bit_defs.h>
#include <driver/gpio.h>

#define BSP_BOARD_NAME "Waveshare ESP32-S3-Touch-LCD-4.3"
#define BSP_TILE_MIN_PX 64

/* RGB LCD interface (16-bit data, RGB565 color) */
#define BSP_LCD_HSYNC_GPIO     GPIO_NUM_46
#define BSP_LCD_VSYNC_GPIO     GPIO_NUM_3
#define BSP_LCD_DE_GPIO        GPIO_NUM_5
#define BSP_LCD_PCLK_GPIO      GPIO_NUM_7
#define BSP_LCD_PCLK_HZ        (14 * 1000 * 1000)

#define BSP_LCD_DATA0_GPIO     GPIO_NUM_14   /* B0 */
#define BSP_LCD_DATA1_GPIO     GPIO_NUM_38   /* B1 */
#define BSP_LCD_DATA2_GPIO     GPIO_NUM_18   /* B2 */
#define BSP_LCD_DATA3_GPIO     GPIO_NUM_17   /* B3 */
#define BSP_LCD_DATA4_GPIO     GPIO_NUM_10   /* B4 */
#define BSP_LCD_DATA5_GPIO     GPIO_NUM_39   /* G0 */
#define BSP_LCD_DATA6_GPIO     GPIO_NUM_0    /* G1 */
#define BSP_LCD_DATA7_GPIO     GPIO_NUM_45   /* G2 */
#define BSP_LCD_DATA8_GPIO     GPIO_NUM_48   /* G3 */
#define BSP_LCD_DATA9_GPIO     GPIO_NUM_47   /* G4 */
#define BSP_LCD_DATA10_GPIO    GPIO_NUM_21   /* G5 */
#define BSP_LCD_DATA11_GPIO    GPIO_NUM_1    /* R0 */
#define BSP_LCD_DATA12_GPIO    GPIO_NUM_2    /* R1 */
#define BSP_LCD_DATA13_GPIO    GPIO_NUM_42   /* R2 */
#define BSP_LCD_DATA14_GPIO    GPIO_NUM_41   /* R3 */
#define BSP_LCD_DATA15_GPIO    GPIO_NUM_40   /* R4 */

#define BSP_LCD_H_RES  800
#define BSP_LCD_V_RES  480

/* Backlight: GPIO2 controlled via CH422G expander */
#define BSP_BACKLIGHT_DEFAULT_PCT 50
#define BSP_BACKLIGHT_MAX_PCT     100

/* I2C: touch, expander */
#define BSP_I2C_SDA_GPIO  GPIO_NUM_8
#define BSP_I2C_SCL_GPIO  GPIO_NUM_9
#define BSP_I2C_FREQ_HZ   400000

/* GT911 capacitive touch at I2C (0x5D default, 0x14 alternate) */
#define BSP_TOUCH_I2C_ADDR 0x5D

/* CH422G I/O expander (LCD/touch reset, backlight, SD CS). It answers on
 * per-command addresses; 0x24 is the mode-register address. */
#define BSP_EXPANDER_I2C_ADDR 0x24

/* Audio: not supported (GPIO1/2/40 allocated to RGB LCD data lines R0/R1/R4) */
#define BSP_AUDIO_MAX_PCT      0
#define BSP_I2S_SAMPLE_RATE    22050

/* SD card: dedicated SPI2 bus; CS is CH422G EXIO4, held low by board.c */
#define BSP_SD_SPI_HOST        SPI2_HOST
#define BSP_SD_MOSI_GPIO       GPIO_NUM_11
#define BSP_SD_SCLK_GPIO       GPIO_NUM_12
#define BSP_SD_MISO_GPIO       GPIO_NUM_13
#define BSP_SD_MOUNT_POINT "/sdcard"

/* Board API */
#include "esp_lcd_panel_io.h"
#include "driver/i2c_master.h"

esp_lcd_panel_handle_t board_get_panel(void);
i2c_master_bus_handle_t board_get_i2c_bus(void);
