#pragma once

/*
 * M5Stack PaperS3
 *   MCU   : ESP32-S3 (16 MB flash, 8 MB OPI PSRAM)
 *   Panel : ED047TC1 4.7" 960x540, 16-level grayscale, 8-bit parallel
 *   Touch : GT911
 *   Docs  : https://docs.m5stack.com/en/core/PaperS3
 *
 * The parallel panel is driven by M5GFX (through M5Unified).  Fixing
 * BOARD_ID makes the firmware target this board without runtime probing.
 */

#define EPD_BOARD_NAME  "M5Stack PaperS3"
#define EPD_PANEL_NAME  "ED047TC1 4.7\" 960x540 16-gray parallel"
#define EPD_FAMILY      EPD_FAMILY_M5
#define EPD_M5_BOARD_ID 19
#define EPD_WIDTH       960
#define EPD_HEIGHT      540
#define EPD_COLOR_MODE  "gray16"

#ifndef BOARD_ID
  #define BOARD_ID EPD_M5_BOARD_ID
#endif
