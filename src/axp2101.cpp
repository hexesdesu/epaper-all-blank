#include "axp2101.h"

namespace {
constexpr uint8_t REG_COMMON_CONFIG = 0x10;
constexpr uint8_t REG_LDO_ON        = 0x90;
constexpr uint8_t REG_ALDO3_VOLTAGE = 0x94;
constexpr uint8_t ALDO3_ENABLE_BIT  = 0x04;
constexpr uint8_t ALDO3_VOLTAGE_CODE = 28;  /* 0.5 V + 28 * 0.1 V = 3.3 V */
constexpr uint8_t POWER_OFF_BIT     = 0x01;
}  // namespace

bool Axp2101::begin(TwoWire& wire, uint8_t addr, int sda, int scl,
                    uint32_t hz) {
  _wire = &wire;
  _addr = addr;
#if defined(ESP8266)
  (void)hz;
  _wire->begin(sda, scl);
#else
  _wire->begin(sda, scl, hz);
#endif

  uint8_t id = 0;
  /* Chip-ID is informative only: some TG28 batches do not answer 0x03.
   * A successful register write is enough to use the chip. */
  _present = readReg(0x03, &id);
  if (_present) {
    Serial.printf("[axp] pmic id 0x%02X\n", id);
  } else {
    /* Probe with a harmless write to the ALDO3 voltage register. */
    _present = writeReg(REG_ALDO3_VOLTAGE, ALDO3_VOLTAGE_CODE);
    if (_present) {
      Serial.println("[axp] pmic id unreadable, register write works");
    }
  }
  if (!_present) {
    Serial.println("[axp] pmic not found, continuing without rail control");
  }
  return _present;
}

bool Axp2101::writeReg(uint8_t reg, uint8_t value) {
  if (!_wire) return false;
  _wire->beginTransmission(_addr);
  _wire->write(reg);
  _wire->write(value);
  return _wire->endTransmission() == 0;
}

bool Axp2101::readReg(uint8_t reg, uint8_t* value) {
  if (!_wire || !value) return false;
  _wire->beginTransmission(_addr);
  _wire->write(reg);
  if (_wire->endTransmission(false) != 0) return false;
  if (_wire->requestFrom(_addr, static_cast<uint8_t>(1)) != 1) return false;
  *value = _wire->read();
  return true;
}

bool Axp2101::updateBits(uint8_t reg, uint8_t mask, uint8_t value) {
  uint8_t current = 0;
  if (!readReg(reg, &current)) return false;
  current = static_cast<uint8_t>((current & ~mask) | (value & mask));
  return writeReg(reg, current);
}

bool Axp2101::enableEpdRail() {
  if (!_present) return false;

  /* ALDO3 = 0.5 V + code * 0.1 V -> code 28 = 3.3 V */
  bool ok = updateBits(REG_ALDO3_VOLTAGE, 0x1F, ALDO3_VOLTAGE_CODE);
  ok = updateBits(REG_LDO_ON, ALDO3_ENABLE_BIT, ALDO3_ENABLE_BIT) && ok;
  delay(50);
  Serial.printf("[axp] EPD rail (ALDO3) %s\n", ok ? "on" : "FAILED");
  return ok;
}

bool Axp2101::disableEpdRail() {
  if (!_present) return false;
  return updateBits(REG_LDO_ON, ALDO3_ENABLE_BIT, 0);
}

bool Axp2101::powerOff() {
  if (!_present) return false;
  Serial.println("[axp] PMIC power off");
  /* PMIC soft-off can be unreliable on battery; the caller falls back to
   * deep sleep if this returns. */
  return updateBits(REG_COMMON_CONFIG, POWER_OFF_BIT, POWER_OFF_BIT);
}
