#pragma once

/*
 * Seeed Studio reTerminal Sticky
 *   MCU   : ESP32-S3R8, 32 MB QSPI flash, 8 MB PSRAM
 *   Panel : 3.97" 800x480 monochrome e-paper
 *           SSD1677 or SSD2677 (mixed in production)
 *   Touch : GT911
 *   USB   : CH343 USB-UART bridge (not native USB-Serial/JTAG)
 *   Docs  : https://www.seeedstudio.com/sticky/docs/
 *
 * Panel wiring from the Seeed hardware overview:
 *   SCK 13 / MOSI 14 / CS 15 / DC 16 / RST 17 / BUSY 18 / EN 47
 * The microSD slot shares SCK/MOSI/MISO and uses CS 8; keep SD CS high.
 *
 * This target supports both the SSD1677 and SSD2677 full-refresh paths.
 * Production units mix the two controllers; the backend probes 0x70 and BUSY
 * polarity at startup.
 */

#define EPD_BOARD_NAME  "Seeed reTerminal Sticky"
#define EPD_PANEL_NAME  "SSD1677/SSD2677 3.97\" 800x480 mono"
#define EPD_FAMILY      EPD_FAMILY_STICKY
#define EPD_WIDTH       800
#define EPD_HEIGHT      480
#define EPD_COLOR_MODE  "mono"

#define EPD_STICKY_SCK   13
#define EPD_STICKY_MOSI  14
#define EPD_STICKY_MISO  12
#define EPD_STICKY_CS    15
#define EPD_STICKY_DC    16
#define EPD_STICKY_RST   17
#define EPD_STICKY_BUSY  18
#define EPD_STICKY_EN    47
#define EPD_STICKY_SDCS   8
#define EPD_STICKY_HZ    20000000UL
