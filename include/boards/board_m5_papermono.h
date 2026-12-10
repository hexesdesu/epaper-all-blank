#pragma once

/*
 * M5Stack PaperMono (with LoRa & NFC)
 *   MCU   : ESP32-S3R8
 *   Panel : SSD1677 3.97" 480x800, 4-level grayscale, SPI
 *   Touch : FT6336G
 *   PMIC  : M5PM1
 *   Docs  : https://docs.m5stack.com/en/core/PaperMono
 *
 * M5GFX owns the SSD1677 OTP waveform handling, so keep the M5Unified
 * backend for this board instead of poking the controller directly.
 */

#define EPD_BOARD_NAME  "M5Stack PaperMono"
#define EPD_PANEL_NAME  "SSD1677 3.97\" 480x800 4-gray SPI"
#define EPD_FAMILY      EPD_FAMILY_M5
#define EPD_M5_BOARD_ID 29
#define EPD_WIDTH       480
#define EPD_HEIGHT      800
#define EPD_COLOR_MODE  "gray4"

#ifndef BOARD_ID
  #define BOARD_ID EPD_M5_BOARD_ID
#endif
