/*
 * Board descriptor dispatch.
 *
 * Every board header defines the same small set of macros:
 *
 *   EPD_BOARD_NAME     human readable board name
 *   EPD_PANEL_NAME     panel / controller description
 *   EPD_FAMILY         EPD_FAMILY_M5 or EPD_FAMILY_SSD1677
 *   EPD_WIDTH          native width  (panel coordinates before rotation)
 *   EPD_HEIGHT         native height
 *   EPD_COLOR_MODE     "mono", "gray4", "gray16" or "spectra6"
 *
 * M5Stack boards additionally define EPD_M5_BOARD_ID (the M5Unified
 * board_t value). The Waveshare board defines its SPI / I2C pins.
 */
#pragma once

#include "epd_board_config.h"

#define EPD_FAMILY_M5       1
#define EPD_FAMILY_SSD1677  2
#define EPD_FAMILY_STICKY   3

#if EPD_BOARD == EPD_BOARD_M5_PAPERS3
  #include "boards/board_m5_papers3.h"
#elif EPD_BOARD == EPD_BOARD_M5_PAPERDIY
  #include "boards/board_m5_paperdiy.h"
#elif EPD_BOARD == EPD_BOARD_M5_PAPERCOLOR
  #include "boards/board_m5_papercolor.h"
#elif EPD_BOARD == EPD_BOARD_M5_PAPERMONO
  #include "boards/board_m5_papermono.h"
#elif EPD_BOARD == EPD_BOARD_WS_397
  #include "boards/board_ws_397.h"
#elif EPD_BOARD == EPD_BOARD_SEEED_STICKY
  #include "boards/board_seeed_sticky.h"
#else
  #error "Unknown EPD_BOARD selection. See include/epd_board_config.h"
#endif

/* ---- timing defaults (override with -D... if a panel needs it) ---------- */
#ifndef EPD_BLACK_HOLD_MS
  #define EPD_BLACK_HOLD_MS 5000
#endif

#ifndef EPD_WHITE_SETTLE_MS
  #define EPD_WHITE_SETTLE_MS 500
#endif

/* Full refresh can take 30 s on a Spectra 6 panel. */
#ifndef EPD_REFRESH_TIMEOUT_MS
  #define EPD_REFRESH_TIMEOUT_MS 60000
#endif
