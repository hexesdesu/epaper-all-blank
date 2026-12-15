/*
 * ============================================================================
 *  Target board selection
 * ----------------------------------------------------------------------------
 *  Board IDs are listed below.  The actual selection is the
 *  "#define EPD_BOARD ..." at the bottom of this file: change it to one of
 *  the EPD_BOARD_* names to choose a board.
 *
 *  It can also be overridden at build time without editing this file:
 *
 *      PLATFORMIO_BUILD_FLAGS="-DEPD_BOARD=EPD_BOARD_WS_397" pio run -e custom
 *
 *  "custom" carries native USB CDC flags and M5 libraries, so it is for
 *  M5 / Waveshare boards; Seeed Sticky uses its dedicated seeed-sticky env.
 *
 *  The dedicated PlatformIO environments in platformio.ini already pass
 *  -DEPD_BOARD=... and do not require editing this file.
 * ============================================================================
 */
#pragma once

#define EPD_BOARD_M5_PAPERS3    1
#define EPD_BOARD_M5_PAPERDIY   2
#define EPD_BOARD_M5_PAPERCOLOR 3
#define EPD_BOARD_M5_PAPERMONO  4
#define EPD_BOARD_WS_397        5
#define EPD_BOARD_SEEED_STICKY  6

#ifndef EPD_BOARD
  // 默认目标：M5Stack PaperS3
  #define EPD_BOARD EPD_BOARD_M5_PAPERS3
#endif
