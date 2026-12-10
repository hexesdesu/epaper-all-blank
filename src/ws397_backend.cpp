#include "epd.h"

#if EPD_FAMILY == EPD_FAMILY_SSD1677

#include <SPI.h>
#include <Wire.h>

#include "axp2101.h"
#include "ssd1677_panel.h"

#ifndef EPD_HAS_PMIC
  #define EPD_HAS_PMIC 1
#endif

#ifndef EPD_PIN_EN
  #define EPD_PIN_EN -1
#endif

#ifndef EPD_PIN_SD_CS
  #define EPD_PIN_SD_CS -1
#endif

namespace epd {
namespace {

Ssd1677Panel s_panel;
#if EPD_HAS_PMIC
Axp2101 s_axp;
#endif
bool s_ready = false;

}  // namespace

const Info& info() {
  static const Info i = {
      EPD_BOARD_NAME, EPD_PANEL_NAME, EPD_COLOR_MODE, EPD_WIDTH, EPD_HEIGHT};
  return i;
}

void earlyInit() {
  /* AXP2101 rail setup happens in begin(). */
}

bool begin() {
#if EPD_HAS_PMIC
  Serial.println("[ws] init PMIC / EPD rail...");
  s_axp.begin(Wire, EPD_AXP_ADDR, EPD_I2C_SDA, EPD_I2C_SCL, EPD_I2C_HZ);
  if (s_axp.present()) {
    s_axp.enableEpdRail();
    delay(100);
  } else {
    /* Some board revisions power the panel unconditionally.  Try anyway. */
    Serial.println("[ws] no PMIC, assuming EPD is powered");
  }
#else
  Serial.println("[ws] EPD_HAS_PMIC=0, assuming EPD is powered");
#endif

  Ssd1677Panel::Config cfg{};
  cfg.sck = EPD_PIN_SCK;
  cfg.mosi = EPD_PIN_MOSI;
  cfg.cs = EPD_PIN_CS;
  cfg.dc = EPD_PIN_DC;
  cfg.rst = EPD_PIN_RST;
  cfg.busy = EPD_PIN_BUSY;
  cfg.en = EPD_PIN_EN;
  cfg.sd_cs = EPD_PIN_SD_CS;
  cfg.spi_hz = EPD_SPI_HZ;
  cfg.width = EPD_WIDTH;
  cfg.height = EPD_HEIGHT;

  if (!s_panel.begin(cfg)) {
    Serial.println("[ws] SSD1677 init failed (busy timeout)");
    return false;
  }

  s_ready = true;
  return true;
}

void fillBlack() {
  if (!s_ready) return;
  if (!s_panel.fill(0x00)) {
    Serial.println("[ws] black refresh timeout");
  }
}

void fillWhite() {
  if (!s_ready) return;
  if (!s_panel.fill(0xFF)) {
    Serial.println("[ws] white refresh timeout");
  }
}

void powerOff() {
  if (!s_ready) return;

  /* Put the panel in deep sleep first; Waveshare asks for >= 2 s before the
   * rail is removed. */
  s_panel.sleep();
  delay(2000);

#if EPD_HAS_PMIC
  if (s_axp.present()) {
    s_axp.disableEpdRail();
    delay(100);
    s_axp.powerOff();
  }
#endif
  s_ready = false;
}

}  // namespace epd

#endif  // EPD_FAMILY == EPD_FAMILY_SSD1677
