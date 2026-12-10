#include "epd.h"

#if EPD_FAMILY == EPD_FAMILY_STICKY

#include <Arduino.h>
#include <SPI.h>
#include <esp_sleep.h>
#include <driver/rtc_io.h>

namespace epd {
namespace {

constexpr uint32_t kBusyTimeoutMs = 60000;
constexpr uint32_t kRowBytes = EPD_WIDTH / 8;

// 74AHC1G79 power latch: PWR_HOLD is D, PWR_LOCK is CP.
constexpr uint8_t kPwrHold = 45;
constexpr uint8_t kPwrLock = 46;

bool s_is2677 = false;

void csLow() { digitalWrite(EPD_STICKY_CS, LOW); }
void csHigh() { digitalWrite(EPD_STICKY_CS, HIGH); }

void sendCommand(uint8_t cmd) {
  digitalWrite(EPD_STICKY_DC, LOW);
  delayMicroseconds(1);
  csLow();
  SPI.transfer(cmd);
  csHigh();
  delayMicroseconds(1);
}

void sendData(uint8_t value) {
  digitalWrite(EPD_STICKY_DC, HIGH);
  delayMicroseconds(1);
  csLow();
  SPI.transfer(value);
  csHigh();
  delayMicroseconds(1);
}

void sendData(const uint8_t* data, size_t len) {
  digitalWrite(EPD_STICKY_DC, HIGH);
  delayMicroseconds(1);
  csLow();
  SPI.writeBytes(data, len);
  csHigh();
  delayMicroseconds(1);
}

uint8_t readData() {
  digitalWrite(EPD_STICKY_DC, HIGH);
  delayMicroseconds(1);
  csLow();
  const uint8_t value = SPI.transfer(0x00);
  csHigh();
  delayMicroseconds(1);
  return value;
}

bool waitReady(uint32_t timeout_ms) {
  const uint32_t start = millis();
  while (true) {
    const bool busy = s_is2677 ? (digitalRead(EPD_STICKY_BUSY) == LOW)
                               : (digitalRead(EPD_STICKY_BUSY) == HIGH);
    if (!busy) return true;
    if (millis() - start > timeout_ms) return false;
    delay(1);
  }
}

void hardwareReset() {
  digitalWrite(EPD_STICKY_RST, HIGH);
  delay(20);
  digitalWrite(EPD_STICKY_RST, LOW);
  delay(20);
  digitalWrite(EPD_STICKY_RST, HIGH);
  delay(10);
}

bool probeIs2677() {
  hardwareReset();
  delay(50);

  // Seeed firmware probe: command 0x70, 0x07 means SSD2677.  A value other
  // than 0x00/0xFF is an SSD1677 answering.  0x00/0xFF means the panel SDO is
  // not driving the shared MISO; fall back to BUSY polarity.
  sendCommand(0x70);
  const uint8_t chipId = readData();
  Serial.printf("[sticky] probe 0x70 => 0x%02X\n", chipId);
  if (chipId == 0x07) return true;
  if (chipId != 0x00 && chipId != 0xFF) return false;

  hardwareReset();
  bool level = digitalRead(EPD_STICKY_BUSY);
  const uint32_t start = millis();
  while (millis() - start < 1000) {
    delay(2);
    const bool now = digitalRead(EPD_STICKY_BUSY);
    if (now != level) {
      level = now;
      break;
    }
  }
  // SSD2677 ready = HIGH, SSD1677 ready = LOW.
  Serial.printf("[sticky] busy polarity => %s\n", level ? "SSD2677" : "SSD1677");
  return level;
}

void init2677() {
  sendCommand(0x00);  // PSR
  sendData(0x2F);
  sendData(0x0E);

  sendCommand(0x06);  // booster
  sendData(0x0F);
  sendData(0x8B);
  sendData(0x93);
  sendData(0xC1);

  sendCommand(0xE7);
  sendData(0xC1);

  sendCommand(0x30);  // PLL
  sendData(0x08);

  sendCommand(0x50);  // CDI
  sendData(0x77);

  sendCommand(0x62);  // timing
  sendData(0x76);
  sendData(0x76);
  sendData(0x76);
  sendData(0x5A);
  sendData(0x9D);
  sendData(0x8A);
  sendData(0x76);
  sendData(0x62);

  sendCommand(0x61);  // resolution: 800x680 gate lines
  sendData(0x03);
  sendData(0x20);
  sendData(0x02);
  sendData(0xA8);

  sendCommand(0xE0);
  sendData(0x10);

  sendCommand(0x65);  // GSST
  sendData(0x00);
  sendData(0x00);
  sendData(0x00);
  sendData(0x00);

  sendCommand(0xE9);
  sendData(0x01);
}

void init1677() {
  sendCommand(0x0C);  // booster
  sendData(0xAE);
  sendData(0xC7);
  sendData(0xC3);
  sendData(0xC0);
  sendData(0x80);

  sendCommand(0x3C);  // border
  sendData(0x05);

  sendCommand(0x01);  // driver output: 480 gates
  sendData((EPD_HEIGHT - 1) & 0xFF);
  sendData(((EPD_HEIGHT - 1) >> 8) & 0xFF);
  sendData(0x02);

  sendCommand(0x11);  // X increment, Y increment
  sendData(0x03);

  sendCommand(0x44);  // RAM X: 0..799
  sendData(0x00);
  sendData(0x00);
  sendData((EPD_WIDTH - 1) & 0xFF);
  sendData(((EPD_WIDTH - 1) >> 8) & 0xFF);

  sendCommand(0x45);  // RAM Y: 0..479
  sendData(0x00);
  sendData(0x00);
  sendData((EPD_HEIGHT - 1) & 0xFF);
  sendData(((EPD_HEIGHT - 1) >> 8) & 0xFF);

  sendCommand(0x18);
  sendData(0x80);

  sendCommand(0x4E);
  sendData(0x00);
  sendData(0x00);
  sendCommand(0x4F);
  sendData(0x00);
  sendData(0x00);
}

void writePlane1677(uint8_t cmd, uint8_t value) {
  sendCommand(cmd);
  uint8_t row[128];
  memset(row, value, kRowBytes);
  digitalWrite(EPD_STICKY_DC, HIGH);
  delayMicroseconds(1);
  csLow();
  for (uint16_t y = 0; y < EPD_HEIGHT; ++y) {
    SPI.writeBytes(row, kRowBytes);
    delay(1);
  }
  csHigh();
  delayMicroseconds(1);
}

void fill1677(bool white) {
  const uint8_t value = white ? 0xFF : 0x00;
  writePlane1677(0x24, value);
  writePlane1677(0x26, value);
  sendCommand(0x22);
  sendData(0xF7);
  sendCommand(0x20);
  if (!waitReady(kBusyTimeoutMs)) {
    Serial.println("[sticky] SSD1677 refresh timeout");
  }
}

void latchFullWaveform2677() {
  // Room-temperature bucket for this panel.  Seeed's driver picks
  // 0xE8/0xEB/0xEE/0xF1 from the panel temperature.
  sendCommand(0xE0);
  sendData(0x12);
  sendCommand(0xE6);
  sendData(0xEE);
  sendCommand(0xA5);
}

void fill2677(bool white) {
  if (!waitReady(5000)) {
    Serial.println("[sticky] busy timeout before power-on");
    return;
  }
  sendCommand(0x04);
  if (!waitReady(kBusyTimeoutMs)) {
    Serial.println("[sticky] power-on timeout");
    return;
  }

  latchFullWaveform2677();
  if (!waitReady(kBusyTimeoutMs)) {
    Serial.println("[sticky] waveform latch timeout");
    return;
  }
  delay(10);

  sendCommand(0x10);  // DTM1: 2 bits/pixel
  const uint32_t total =
      (static_cast<uint32_t>(EPD_WIDTH) * EPD_HEIGHT) / 4;
  uint8_t row[512];
  memset(row, white ? 0xFF : 0x00, sizeof(row));
  digitalWrite(EPD_STICKY_DC, HIGH);
  delayMicroseconds(1);
  csLow();
  uint32_t remaining = total;
  while (remaining > 0) {
    const size_t chunk = remaining > sizeof(row) ? sizeof(row) : remaining;
    SPI.writeBytes(row, chunk);
    remaining -= chunk;
  }
  csHigh();
  delayMicroseconds(1);

  sendCommand(0x12);
  sendData(0x00);
  if (!waitReady(kBusyTimeoutMs)) {
    Serial.println("[sticky] SSD2677 refresh timeout");
    return;
  }
  sendCommand(0x02);
  sendData(0x00);
  waitReady(5000);
}

}  // namespace

const Info& info() {
  static const Info i = {
      EPD_BOARD_NAME, EPD_PANEL_NAME, EPD_COLOR_MODE, EPD_WIDTH, EPD_HEIGHT};
  return i;
}

void earlyInit() {
  // Set D (PWR_HOLD) high first, then clock CP (PWR_LOCK) high.  Without this
  // the board switches off as soon as the power button is released on battery.
  pinMode(kPwrHold, OUTPUT);
  digitalWrite(kPwrHold, HIGH);
  pinMode(kPwrLock, OUTPUT);
  digitalWrite(kPwrLock, HIGH);
}

bool begin() {
  pinMode(EPD_STICKY_EN, OUTPUT);
  digitalWrite(EPD_STICKY_EN, HIGH);
  pinMode(EPD_STICKY_SDCS, OUTPUT);
  digitalWrite(EPD_STICKY_SDCS, HIGH);

  pinMode(EPD_STICKY_CS, OUTPUT);
  pinMode(EPD_STICKY_DC, OUTPUT);
  pinMode(EPD_STICKY_RST, OUTPUT);
  pinMode(EPD_STICKY_BUSY, INPUT);

  digitalWrite(EPD_STICKY_CS, HIGH);
  digitalWrite(EPD_STICKY_DC, LOW);
  digitalWrite(EPD_STICKY_RST, HIGH);

  SPI.begin(EPD_STICKY_SCK, EPD_STICKY_MISO, EPD_STICKY_MOSI, -1);
  SPI.beginTransaction(SPISettings(EPD_STICKY_HZ, MSBFIRST, SPI_MODE0));

  s_is2677 = probeIs2677();
  Serial.printf("[sticky] using %s\n", s_is2677 ? "SSD2677" : "SSD1677");

  hardwareReset();
  if (!waitReady(5000)) {
    Serial.println("[sticky] busy timeout after reset");
    return false;
  }

  if (s_is2677) {
    init2677();
  } else {
    init1677();
  }

  if (!waitReady(5000)) {
    Serial.println("[sticky] init timeout");
    return false;
  }
  return true;
}

void fillBlack() {
  if (s_is2677) {
    fill2677(false);
  } else {
    fill1677(false);
  }
}

void fillWhite() {
  if (s_is2677) {
    fill2677(true);
  } else {
    fill1677(true);
  }
}

void powerOff() {
  if (s_is2677) {
    sendCommand(0x07);
    sendData(0xA5);
  } else {
    sendCommand(0x10);
    sendData(0x01);
  }
  delay(100);
  digitalWrite(EPD_STICKY_EN, LOW);

  // The Sticky has no PMIC/power latch.  Keep the AI/power, Up and Down
  // buttons as deep-sleep wake sources so the board can be started again
  // without the reset pinhole.
  constexpr uint64_t kButtonMask = (1ULL << 4) | (1ULL << 5) | (1ULL << 6);
  rtc_gpio_pullup_en(GPIO_NUM_4);
  rtc_gpio_pullup_en(GPIO_NUM_5);
  rtc_gpio_pullup_en(GPIO_NUM_6);
  const esp_err_t err =
      esp_sleep_enable_ext1_wakeup(kButtonMask, ESP_EXT1_WAKEUP_ANY_LOW);
  if (err == ESP_OK) {
    Serial.println("[sticky] wake on GPIO4/5/6 (AI/Up/Down)");
  } else {
    Serial.printf("[sticky] wake config failed: %d\n", (int)err);
  }

  // Clear the power latch: D low, then a rising edge on CP.  On battery this
  // removes power immediately; on USB the board stays powered by VBUS and the
  // caller falls through to deep sleep.
  digitalWrite(kPwrHold, LOW);
  digitalWrite(kPwrLock, LOW);
  delay(2);
  digitalWrite(kPwrLock, HIGH);
  delay(50);
}

}  // namespace epd

#endif  // EPD_FAMILY == EPD_FAMILY_STICKY
