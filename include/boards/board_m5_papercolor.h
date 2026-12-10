#pragma once

/*
 * M5Stack PaperColor
 *   MCU   : ESP32-S3
 *   Panel : ED2208-DOA (EL040EF1) 4.0" 400x600, E Ink Spectra 6
 *           6 colors: black / white / red / yellow / blue / green
 *   Docs  : https://docs.m5stack.com/en/core/PaperColor
 *
 * A full refresh on this panel takes roughly 15-30 seconds, so the white
 * pass can look "stuck" for half a minute.  That is normal.
 */

#define EPD_BOARD_NAME  "M5Stack PaperColor"
#define EPD_PANEL_NAME  "ED2208 Spectra 6 4.0\" 400x600"
#define EPD_FAMILY      EPD_FAMILY_M5
#define EPD_M5_BOARD_ID 28
#define EPD_WIDTH       400
#define EPD_HEIGHT      600
#define EPD_COLOR_MODE  "spectra6"

/* Spectra 6 needs a long time for a full waveform refresh. */
#ifndef EPD_REFRESH_TIMEOUT_MS
  #define EPD_REFRESH_TIMEOUT_MS 90000
#endif

#ifndef BOARD_ID
  #define BOARD_ID EPD_M5_BOARD_ID
#endif
