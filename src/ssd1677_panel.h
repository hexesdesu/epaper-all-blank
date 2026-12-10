#pragma once

#include <Arduino.h>

/*
 * Minimal SSD1677 full-refresh driver (monochrome, 800x480 class panels).
 *
 * Only what is needed to drive every pixel to solid black or solid white is
 * implemented.  No framebuffer, no fonts, no partial update logic: this keeps
 * the driver small enough to port to ESP32 / ESP8266 boards later.
 */
class Ssd1677Panel {
 public:
  struct Config {
    int16_t sck;
    int16_t mosi;
    int16_t cs;
    int16_t dc;
    int16_t rst;
    int16_t busy;
    int16_t en;      /* EPD power enable, -1 if not present */
    int16_t sd_cs;   /* shared-bus SD chip-select to park high, -1 if none */
    uint32_t spi_hz;
    uint16_t width;
    uint16_t height;
  };

  bool begin(const Config& cfg);

  /* value = 0x00 -> black, 0xFF -> white.  Blocks until the refresh is done. */
  bool fill(uint8_t value);

  void sleep();

  uint16_t width() const { return _cfg.width; }
  uint16_t height() const { return _cfg.height; }

 private:
  void sendCommand(uint8_t cmd);
  void sendData(uint8_t data);
  void setWindow();
  bool writePlane(uint8_t cmd, uint8_t value);
  bool waitBusy(uint32_t timeout_ms);

  Config _cfg{};
  bool _ready = false;
};
