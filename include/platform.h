#pragma once

#include <Arduino.h>

#if defined(ESP32)
  #include <esp_sleep.h>
#endif

namespace epd {

/* Last-resort low power state if the board cannot switch itself off. */
[[noreturn]] inline void halt() {
#if defined(ESP8266)
  ESP.deepSleep(0);
#elif defined(ESP32)
  esp_deep_sleep_start();
#endif
  for (;;) {
    delay(1000);
  }
}

}  // namespace epd
