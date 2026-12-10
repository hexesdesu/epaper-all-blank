#pragma once

/*
 * M5Stack PaperDIY (PaperDIY Complete Kit main board)
 *   MCU   : ESP32-S3R8 (16 MB flash, 8 MB OPI PSRAM)
 *   Panel : 4.7" 960x540, 16-level grayscale, 8-bit parallel
 *           (panel marked AXE544127 / ET047TC1 depending on batch)
 *   Touch : none
 *   Docs  : https://docs.m5stack.com/en/core/PaperDIY_Complete_Kit
 *
 * PaperS3 and PaperDIY share the same parallel EPD bus code in M5GFX.
 */

#define EPD_BOARD_NAME  "M5Stack PaperDIY"
#define EPD_PANEL_NAME  "4.7\" 960x540 16-gray parallel"
#define EPD_FAMILY      EPD_FAMILY_M5
#define EPD_M5_BOARD_ID 34
#define EPD_WIDTH       960
#define EPD_HEIGHT      540
#define EPD_COLOR_MODE  "gray16"

#ifndef BOARD_ID
  #define BOARD_ID EPD_M5_BOARD_ID
#endif
