#pragma once

/*
 * Waveshare ESP32-S3-ePaper-3.97
 *   MCU   : ESP32-S3R8 (16 MB flash, 8 MB OPI PSRAM)
 *   Panel : SSD1677 3.97" 800x480 monotone, SPI
 *   PMIC  : AXP2101-compatible (marked TG28 on some batches), I2C 0x34
 *           ALDO3 supplies the EPD rail
 *   Other : PCF85063A RTC, ES8311 codec, 4-bit SDMMC
 *   Docs  : https://docs.waveshare.com/ESP32-S3-ePaper-3.97
 *
 * Pins come from the official Arduino demo (DEV_Config.h) and the
 * crossmux hardware notes.  The panel is write-only: no MISO.
 *
 * This backend uses only Arduino SPI / Wire and is the template for
 * future ESP32 / ESP8266 SPI e-paper boards.
 */

#define EPD_BOARD_NAME  "Waveshare ESP32-S3-ePaper-3.97"
#define EPD_PANEL_NAME  "SSD1677 3.97\" 800x480 mono SPI"
#define EPD_FAMILY      EPD_FAMILY_SSD1677
#define EPD_WIDTH       800
#define EPD_HEIGHT      480
#define EPD_COLOR_MODE  "mono"

#define EPD_HAS_PMIC    1

/* ---- EPD SPI ------------------------------------------------------------ */
#define EPD_PIN_SCK   11
#define EPD_PIN_MOSI  12
#define EPD_PIN_CS    10
#define EPD_PIN_DC     9
#define EPD_PIN_RST   46
#define EPD_PIN_BUSY   3
#define EPD_SPI_HZ    20000000UL

/* ---- I2C / AXP2101 ------------------------------------------------------ */
#define EPD_I2C_SDA   41
#define EPD_I2C_SCL   42
#define EPD_I2C_HZ    400000UL

#define EPD_AXP_ADDR          0x34
#define EPD_AXP_REG_LDO_ON    0x90
#define EPD_AXP_REG_ALDO3_V   0x94
#define EPD_AXP_ALDO3_BIT     0x04
#define EPD_AXP_ALDO3_CODE    28      /* 3.3 V (0.5 V + code * 0.1 V) */
