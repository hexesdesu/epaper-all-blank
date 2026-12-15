#pragma once

#include <Arduino.h>
#include <SPI.h>

namespace epd {

struct SpiEpdBusPins {
  int sck;
  int mosi;
  int miso;
  int cs;
  int dc;
  int rst;
  int busy;
  uint32_t hz;
};

/* Small shared transport for the byte-oriented e-paper controllers.
 * It owns CS/DC/RST setup and SPI.beginTransaction(); busy polarity and
 * pinMode(busy) stay with each panel driver. */
class SpiEpdBus {
 public:
  void begin(const SpiEpdBusPins& pins) {
    _pins = pins;
    pinMode(_pins.cs, OUTPUT);
    pinMode(_pins.dc, OUTPUT);
    pinMode(_pins.rst, OUTPUT);
    digitalWrite(_pins.cs, HIGH);
    digitalWrite(_pins.dc, LOW);
    digitalWrite(_pins.rst, HIGH);
    SPI.begin(_pins.sck, _pins.miso, _pins.mosi, -1);
    SPI.beginTransaction(SPISettings(_pins.hz, MSBFIRST, SPI_MODE0));
  }

  void reset(uint16_t low_ms, uint16_t high_ms) {
    digitalWrite(_pins.rst, HIGH);
    delay(20);
    digitalWrite(_pins.rst, LOW);
    delay(low_ms);
    digitalWrite(_pins.rst, HIGH);
    delay(high_ms);
  }

  void command(uint8_t cmd) {
    digitalWrite(_pins.dc, LOW);
    delayMicroseconds(1);
    csLow();
    SPI.transfer(cmd);
    csHigh();
    delayMicroseconds(1);
  }

  void data(uint8_t value) {
    digitalWrite(_pins.dc, HIGH);
    delayMicroseconds(1);
    csLow();
    SPI.transfer(value);
    csHigh();
    delayMicroseconds(1);
  }

  uint8_t readData() {
    digitalWrite(_pins.dc, HIGH);
    delayMicroseconds(1);
    csLow();
    const uint8_t value = SPI.transfer(0x00);
    csHigh();
    delayMicroseconds(1);
    return value;
  }

  void csLow() { digitalWrite(_pins.cs, LOW); }
  void csHigh() { digitalWrite(_pins.cs, HIGH); }
  void dcHigh() { digitalWrite(_pins.dc, HIGH); }
  void writeRaw(const uint8_t* data, size_t len) { SPI.writeBytes(data, len); }

  bool waitWhile(bool level, uint32_t timeout_ms) {
    const uint32_t start = millis();
    while (digitalRead(_pins.busy) == (level ? HIGH : LOW)) {
      if (millis() - start > timeout_ms) {
        return false;
      }
      delay(1);
    }
    return true;
  }

 private:
  SpiEpdBusPins _pins{};
};

}  // namespace epd
