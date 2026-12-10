#include <Arduino.h>

#include "epd.h"
#include "platform.h"

namespace {

void printBanner() {
  const epd::Info& i = epd::info();
  Serial.println();
  Serial.println("==================================================");
  Serial.println(" ePaper panel tester / whitener");
  Serial.println("--------------------------------------------------");
  Serial.printf(" board      : %s\n", i.board);
  Serial.printf(" panel      : %s\n", i.panel);
  Serial.printf(" colors     : %s\n", i.color_mode);
  Serial.printf(" resolution : %ux%u (panel native)\n", i.width, i.height);
  Serial.printf(" sequence   : black %d ms -> white -> power off\n",
                EPD_BLACK_HOLD_MS);
  Serial.println("==================================================");
}

}  // namespace

void setup() {
  /* Must run before any long delay: the Sticky only stays powered on
   * battery after its PWR_HOLD/PWR_LOCK latch is set. */
  epd::earlyInit();

  Serial.begin(115200);
  delay(300);
  printBanner();

  Serial.println("[epd] init...");
  const uint32_t t_init = millis();
  if (!epd::begin()) {
    Serial.println("[epd] ERROR: panel init failed.");
    Serial.flush();
    epd::halt();
  }
  Serial.printf("[epd] init done in %lu ms\n",
                (unsigned long)(millis() - t_init));

  /* 1) full black, so every pixel is driven to a known state */
  Serial.println("[epd] refresh black...");
  const uint32_t t_black = millis();
  epd::fillBlack();
  Serial.printf("[epd] black done in %lu ms, holding %d ms\n",
                (unsigned long)(millis() - t_black), EPD_BLACK_HOLD_MS);
  delay(EPD_BLACK_HOLD_MS);

  /* 2) full white, the state the panel should be stored in */
  Serial.println("[epd] refresh white...");
  const uint32_t t_white = millis();
  epd::fillWhite();
  Serial.printf("[epd] white done in %lu ms\n",
                (unsigned long)(millis() - t_white));
  delay(EPD_WHITE_SETTLE_MS);

  /* 3) cut power */
  Serial.println("[epd] power off");
  Serial.flush();
  epd::powerOff();

  /* If the board cannot cut its own power, sleep instead. */
  Serial.println("[epd] power off returned, entering deep sleep");
  Serial.flush();
  epd::halt();
}

void loop() {
  /* never reached */
  delay(1000);
}
