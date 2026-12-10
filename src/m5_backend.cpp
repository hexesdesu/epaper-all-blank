#include "epd.h"

#if EPD_FAMILY == EPD_FAMILY_M5

#include <M5Unified.h>

namespace epd {
namespace {

bool s_ready = false;

void fillScreen(uint16_t color) {
  M5.Display.fillScreen(color);
  M5.Display.display();
  M5.Display.waitDisplay();
}

}  // namespace

const Info& info() {
  static const Info i = {
      EPD_BOARD_NAME, EPD_PANEL_NAME, EPD_COLOR_MODE, EPD_WIDTH, EPD_HEIGHT};
  return i;
}

void earlyInit() {
  /* M5Unified handles the PMIC/power hold in M5.begin(). */
}

bool begin() {
  auto cfg = M5.config();

  /* Do not paint a white frame while starting: the first visible image must
   * be the black test frame. */
  cfg.clear_display = false;
  cfg.output_power = true;

  /* This tool only needs the display and the power latch. */
  cfg.internal_imu = false;
  cfg.internal_rtc = false;
  cfg.internal_mic = false;
  cfg.internal_spk = false;
  cfg.led_brightness = 0;

  M5.begin(cfg);

  if (M5.Display.width() <= 0 || M5.Display.height() <= 0) {
    return false;
  }

  if (static_cast<int>(M5.getBoard()) != EPD_M5_BOARD_ID) {
    Serial.printf("[epd] warning: M5Unified reports board id %d, expected %d\n",
                  static_cast<int>(M5.getBoard()), EPD_M5_BOARD_ID);
  }

  Serial.printf("[epd] display %dx%d, rotation %u\n", M5.Display.width(),
                M5.Display.height(),
                static_cast<unsigned>(M5.Display.getRotation()));

  s_ready = true;
  return true;
}

void fillBlack() {
  if (!s_ready) return;
  fillScreen(TFT_BLACK);
}

void fillWhite() {
  if (!s_ready) return;
  fillScreen(TFT_WHITE);
}

void powerOff() {
  if (!s_ready) return;
  M5.Display.waitDisplay();
  delay(100);
  M5.Power.powerOff();
}

}  // namespace epd

#endif  // EPD_FAMILY == EPD_FAMILY_M5
