#pragma once

#include <Arduino.h>
#include <Wire.h>

/*
 * Tiny AXP2101 helper: only the EPD rail (ALDO3) and PMIC power-off.
 *
 * The Waveshare 3.97 board uses an AXP2101-compatible PMIC marked TG28 on
 * some batches.  Register layout is AXP2101 compatible.
 */
class Axp2101 {
 public:
  bool begin(TwoWire& wire, uint8_t addr, int sda, int scl, uint32_t hz);

  bool enableEpdRail();
  bool disableEpdRail();

  /* Software power-off.  May cut MCU power immediately; returns if it did
   * not.  Callers must have a deep-sleep fallback. */
  bool powerOff();

  bool present() const { return _present; }

 private:
  bool writeReg(uint8_t reg, uint8_t value);
  bool readReg(uint8_t reg, uint8_t* value);
  bool updateBits(uint8_t reg, uint8_t mask, uint8_t value);

  TwoWire* _wire = nullptr;
  uint8_t _addr = 0x34;
  bool _present = false;
};
