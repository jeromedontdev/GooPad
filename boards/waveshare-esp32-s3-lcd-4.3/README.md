# Waveshare ESP32-S3-Touch-LCD-4.3 Board Support

## Overview

This directory contains the board backend for the [Waveshare ESP32-S3-Touch-LCD-4.3](https://www.waveshare.com/esp32-s3-touch-lcd-4.3.htm) - an 800×480 RGB LCD touchscreen with integrated ESP32-S3, CH422G I2C expander, GT911 capacitive touch controller, and SDSPI SD card interface.

**Key Specifications:**
- Display: 800×480 IPS RGB LCD with 16-bit color
- Touch: GT911 capacitive (I2C at 0x5D)
- GPIO Expander: CH422G (I2C at 0x20) for LCD/touch resets and backlight
- SD Card: SDSPI on SPI2 (GPIO12 CS, GPIO47 MOSI, GPIO41 MISO, GPIO48 SCLK)
- Storage: 16 MB Flash + 8 MB PSRAM
- Connectors: **Dual USB-C** (USB/JTAG and UART)

## Critical GPIO Conflicts

**GPIO0, GPIO1, GPIO3 conflict with default UART0 console:**

The Waveshare board allocates these pins to LCD data/control:
- GPIO0: LCD DATA6 (G1) 
- GPIO1: LCD DATA11 (R0)
- GPIO3: LCD VSYNC

The default ESP32-S3 UART0 console uses:
- GPIO1 (TX) ← **Conflicts with LCD**
- GPIO3 (RX) ← **Conflicts with LCD**

**Solution:** Console is configured to use **USB SERIAL JTAG** instead (CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y in sdkconfig.defaults). This avoids physical pin conflicts and allows serial monitoring via the USB JTAG connector.

## Dual USB-C Connectors

The board has **two separate USB-C ports**:

| Connector | Function | Purpose | Windows COM Port |
|-----------|----------|---------|------------------|
| USB-C (Primary) | USB/JTAG | Programming, USB SERIAL JTAG console | Detected via USB JTAG driver (esptool) |
| USB-C (Secondary) | UART | Serial debug output via dedicated UART pins | Separate physical connector, may not appear as COM port |

**Usage:**
- **Flashing:** Use USB JTAG connector (esptool programs via USB)
- **Console Output:** Also via USB JTAG connector (CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG)
- **Alternative:** Secondary UART connector can be used if libusb drivers are unavailable, but requires separate UART-USB adapter

## Board Configuration

### Pinouts

**LCD Interface (16-bit RGB565):**
- HSYNC: GPIO46
- VSYNC: GPIO3
- DE: GPIO5
- PCLK: GPIO7 (16 MHz)
- DATA[0-15]: GPIO14, GPIO38, GPIO18, GPIO17, GPIO10, GPIO39, GPIO0, GPIO45, GPIO48, GPIO47, GPIO21, GPIO1, GPIO2, GPIO42, GPIO41, GPIO40

**I2C (GT911 Touch + CH422G Expander):**
- SDA: GPIO8
- SCL: GPIO9
- Frequency: 400 kHz
- Glitch filter: 8-clock ignore (for EMI robustness)

**SD Card (SDSPI on SPI2):**
- CS: GPIO12
- MOSI: GPIO47
- MISO: GPIO41
- SCLK: GPIO48

**CH422G Expander (I2C 0x20):**
- OUT0 (Bit 0): Backlight
- OUT1 (Bit 1): Touch Reset
- OUT3 (Bit 3): LCD Reset
- Output control: Register 0x01

### Display Timing

- **Resolution:** 800×480
- **Clock:** 16 MHz PCLK (falling edge active)
- **HSYNC:** 4 μs pulse + 8 μs back porch + 8 μs front porch
- **VSYNC:** 4 μs pulse + 8 μs back porch + 8 μs front porch
- **Controller:** ST7262 (RGB interface, no additional driver IC)

## Build Instructions

### Prerequisites
- ESP-IDF 6.1 installed at `C:\esp\v6.1\esp-idf` (Windows) or `~/esp/esp-idf` (macOS/Linux)
- esptool.py available via `python -m esptool`

### Configure and Build

```bash
cd C:\Users\Jerome\OneDrive\Documents\Projects\GooPad

# Activate ESP-IDF environment
C:\esp\v6.1\esp-idf\export.ps1  # Windows
source ~/esp/esp-idf/export.sh   # macOS/Linux

# Configure for Waveshare board
idf.py -B build-waveshare reconfigure

# Build firmware
idf.py -B build-waveshare build
```

### Flash to Device

```bash
# Connect USB JTAG port and identify COM port
# Windows: Check Device Manager or use esptool --port-to-detect
# macOS/Linux: Use ls /dev/tty.usb* or similar

# Erase and flash full image
python -m esptool --chip esp32s3 -p COM32 -b 460800 write-flash 0x0 build-waveshare/GooPad.bin

# Or use idf.py
idf.py -B build-waveshare -p COM32 flash
```

### Monitor Console Output

```bash
# Via USB SERIAL JTAG (primary console)
idf.py -B build-waveshare -p COM32 monitor

# Or manually via esptool
python -m esptool --chip esp32s3 -p COM32 --baud 115200 monitor
```

## Troubleshooting

### No Output on Serial Console

**Problem:** Firmware flashes but no boot messages appear.

**Cause:** GPIO conflicts with UART pins (GPIO1, GPIO3).

**Solution:** Ensure sdkconfig.defaults has USB SERIAL JTAG enabled:
```
CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y
# CONFIG_ESP_CONSOLE_UART_DEFAULT is not set
```

Then reconfigure and rebuild:
```bash
idf.py -B build-waveshare reconfigure build
```

### Display Remains Black

**RESOLVED:** Display initialization now works with PSRAM frame buffer allocation.

**Previous root cause:** ESP-IDF LCD driver's internal allocation check was rejecting PSRAM allocations for the frame buffer despite sufficient PSRAM being available.

**Solution applied:** 
- Set `fb_in_psram = 1` flag in LCD panel config to tell driver to allocate frame buffers from PSRAM
- Set `num_fbs = 2` for double buffering with LVGL's tearing avoidance mode
- Result: Display successfully initializes and renders GooPad UI

**Debugging for future issues:**
- Check USB SERIAL JTAG console for `board` and `display` log messages
- Look for frame buffer allocation failure: `E (XXX) lcd.rgb: lcd_rgb_panel_alloc_frame_buffers(...): no mem for frame buffer`
- Verify I2C devices are detected (should log CH422G at 0x20 and GT911 at 0x5D)
- Try pressing device reset button after flash to trigger re-initialization

### Display Image Not Centered

**Status:** Minor cosmetic issue - display is functional and UI renders correctly.

**Observed behavior:** UI image appears offset on the 800×480 display (not centered).

**Potential causes:** 
- ST7262 controller register settings not configured for centering
- Display timing porches might need adjustment for this specific panel revision
- Requires investigation of ST7262 initialization protocol

**Current workaround:** UI is fully functional despite offset; prioritize other features.

**Future investigation needed:** Review ST7262 datasheet for display window positioning registers if cosmetic fix becomes priority.

### I2C Timeout / Device Not Found

**Possible Solutions:**
1. Increase I2C glitch_ignore_cnt in board.c (default 8)
2. Reduce I2C bus scan timeout or only probe expected addresses
3. Verify I2C pull-up resistors on SDA/SCL lines
4. Try a different USB port or USB hub

## Related Files

- **board.h**: Pin definitions and macro overrides
- **board.c**: I2C initialization, CH422G expander control, RGB LCD setup, SDSPI init
- **hw_display.c**: LVGL + RGB LCD integration via esp_lvgl_port
- **hw_touch.c**: GT911 capacitive touch initialization stub
- **hw_sdcard.c**: SD card mount verification
- **hw_audio.c**: Audio stubs (not supported, allocates unused GPIO1/2 for LCD)
- **hw_gpio.c**: GPIO stub
- **sdkconfig.defaults**: Waveshare-specific build configuration
- **partitions.csv**: Custom OTA partition layout

## References

- [Waveshare ESP32-S3-Touch-LCD-4.3 Documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3/)
- [ST7262 RGB LCD Controller Datasheet](https://files.waveshare.com/wiki/common/ST7262.pdf)
- [GT911 Capacitive Touch Controller Datasheet](https://files.waveshare.com/wiki/common/GT911_EN_Datasheet.pdf)
- [CH422G I/O Expander Datasheet](https://files.waveshare.com/wiki/common/CH422DS1_EN.pdf)
- [ESP32-S3 Technical Reference Manual](https://documentation.espressif.com/esp32-s3_technical_reference_manual_en.pdf)
