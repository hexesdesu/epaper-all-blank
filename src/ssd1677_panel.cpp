#include "ssd1677_panel.h"

#include <SPI.h>

#include "epd_board.h"

namespace {

constexpr uint8_t CMD_DRIVER_OUTPUT   = 0x01;
constexpr uint8_t CMD_DEEP_SLEEP      = 0x10;
constexpr uint8_t CMD_DATA_ENTRY      = 0x11;
constexpr uint8_t CMD_SW_RESET        = 0x12;
constexpr uint8_t CMD_TEMP_SENSOR     = 0x18;
constexpr uint8_t CMD_MASTER_ACTIVATE = 0x20;
constexpr uint8_t CMD_DISPLAY_UPDATE2 = 0x22;
constexpr uint8_t CMD_WRITE_RAM_BW    = 0x24;
constexpr uint8_t CMD_WRITE_RAM_RED   = 0x26;
constexpr uint8_t CMD_BORDER_WAVEFORM = 0x3C;
constexpr uint8_t CMD_SET_RAM_X       = 0x44;
constexpr uint8_t CMD_SET_RAM_Y       = 0x45;
constexpr uint8_t CMD_SET_RAM_X_CNT   = 0x4E;
constexpr uint8_t CMD_SET_RAM_Y_CNT   = 0x4F;
constexpr uint8_t CMD_BOOSTER          = 0x0C;

}  // namespace

void Ssd1677Panel::sendCommand(uint8_t cmd) {
  digitalWrite(_cfg.dc, LOW);
  delayMicroseconds(1);
  digitalWrite(_cfg.cs, LOW);
  SPI.transfer(cmd);
  digitalWrite(_cfg.cs, HIGH);
  delayMicroseconds(1);
}

void Ssd1677Panel::sendData(uint8_t data) {
  digitalWrite(_cfg.dc, HIGH);
  delayMicroseconds(1);
  digitalWrite(_cfg.cs, LOW);
  SPI.transfer(data);
  digitalWrite(_cfg.cs, HIGH);
  delayMicroseconds(1);
}

bool Ssd1677Panel::waitBusy(uint32_t timeout_ms) {
  const uint32_t start = millis();
  while (digitalRead(_cfg.busy) == HIGH) {
    if (millis() - start > timeout_ms) {
      return false;
    }
    delay(1);
  }
  return true;
}

bool Ssd1677Panel::begin(const Config& cfg) {
  if (cfg.width == 0 || cfg.height == 0 || (cfg.width % 8) != 0) {
    return false;
  }
  _cfg = cfg;

  if (_cfg.en >= 0) {
    pinMode(_cfg.en, OUTPUT);
    digitalWrite(_cfg.en, HIGH);
    delay(10);
  }
  if (_cfg.sd_cs >= 0) {
    pinMode(_cfg.sd_cs, OUTPUT);
    digitalWrite(_cfg.sd_cs, HIGH);
  }

  pinMode(_cfg.cs, OUTPUT);
  pinMode(_cfg.dc, OUTPUT);
  pinMode(_cfg.rst, OUTPUT);
  pinMode(_cfg.busy, INPUT_PULLUP);

  digitalWrite(_cfg.cs, HIGH);
  digitalWrite(_cfg.dc, LOW);
  digitalWrite(_cfg.rst, HIGH);

  SPI.begin(_cfg.sck, -1, _cfg.mosi, -1);
  SPI.beginTransaction(SPISettings(_cfg.spi_hz, MSBFIRST, SPI_MODE0));

  /* hardware reset */
  digitalWrite(_cfg.rst, HIGH);
  delay(20);
  digitalWrite(_cfg.rst, LOW);
  delay(2);
  digitalWrite(_cfg.rst, HIGH);
  delay(20);

  if (!waitBusy(5000)) {
    return false;
  }

  sendCommand(CMD_SW_RESET);
  if (!waitBusy(5000)) {
    return false;
  }

  sendCommand(CMD_TEMP_SENSOR);
  sendData(0x80);

  sendCommand(CMD_BOOSTER);
  sendData(0xAE);
  sendData(0xC7);
  sendData(0xC3);
  sendData(0xC0);
  sendData(0x80);

  sendCommand(CMD_DRIVER_OUTPUT);
  sendData((_cfg.height - 1) & 0xFF);
  sendData(((_cfg.height - 1) >> 8) & 0xFF);
  sendData(0x02);

  sendCommand(CMD_BORDER_WAVEFORM);
  sendData(0x01);

  sendCommand(CMD_DATA_ENTRY);
  sendData(0x01);  /* X increment, Y decrement */

  setWindow();

  if (!waitBusy(5000)) {
    return false;
  }

  _ready = true;
  return true;
}

void Ssd1677Panel::setWindow() {
  /* SSD1677 addresses X in pixels while the RAM is packed 8 pixels per byte.
   * (M5GFX's Panel_SSD1677 does the same: 0x44 = 0..width-1, row_bytes =
   * width/8.)  Using width/8 here leaves only the first row addressable. */
  const uint16_t x_end = _cfg.width - 1;
  const uint16_t y_end = _cfg.height - 1;

  sendCommand(CMD_SET_RAM_X);
  sendData(0x00);
  sendData(0x00);
  sendData(x_end & 0xFF);
  sendData((x_end >> 8) & 0xFF);

  sendCommand(CMD_SET_RAM_Y);
  sendData(y_end & 0xFF);
  sendData((y_end >> 8) & 0xFF);
  sendData(0x00);
  sendData(0x00);

  sendCommand(CMD_SET_RAM_X_CNT);
  sendData(0x00);
  sendData(0x00);

  sendCommand(CMD_SET_RAM_Y_CNT);
  sendData(y_end & 0xFF);
  sendData((y_end >> 8) & 0xFF);
}

bool Ssd1677Panel::writePlane(uint8_t cmd, uint8_t value) {
  if (!waitBusy(5000)) {
    return false;
  }

  setWindow();
  sendCommand(cmd);

  const uint16_t row_bytes = _cfg.width / 8;
  if (row_bytes > 256) {
    return false;
  }

  uint8_t row[256];
  memset(row, value, row_bytes);

  digitalWrite(_cfg.dc, HIGH);
  delayMicroseconds(1);
  digitalWrite(_cfg.cs, LOW);
  for (uint16_t y = 0; y < _cfg.height; ++y) {
    SPI.writeBytes(row, row_bytes);
    /* The vendor demo waits 1 ms per row; keep the RAM write comfortably
     * inside the controller's timing even at 20 MHz SPI. */
    delay(1);
  }
  digitalWrite(_cfg.cs, HIGH);
  delayMicroseconds(1);
  return true;
}

bool Ssd1677Panel::fill(uint8_t value) {
  if (!_ready) {
    return false;
  }

  /* Write both RAM banks.  The second bank is the "old" plane used by the
   * waveform, so keeping it equal to the new image avoids ghosting. */
  if (!writePlane(CMD_WRITE_RAM_BW, value)) {
    return false;
  }
  if (!writePlane(CMD_WRITE_RAM_RED, value)) {
    return false;
  }

  sendCommand(CMD_DISPLAY_UPDATE2);
  sendData(0xF7);  /* full update, load LUT from OTP */
  sendCommand(CMD_MASTER_ACTIVATE);

  return waitBusy(EPD_REFRESH_TIMEOUT_MS);
}

void Ssd1677Panel::sleep() {
  if (!_ready) {
    return;
  }
  sendCommand(CMD_DEEP_SLEEP);
  sendData(0x01);
  delay(100);
  if (_cfg.en >= 0) {
    digitalWrite(_cfg.en, LOW);
  }
  _ready = false;
}
