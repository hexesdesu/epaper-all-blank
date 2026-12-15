# 移植 / 新增板卡

## 设计边界

```
main.cpp                 纯 Arduino，无第三方依赖
  └── epd.h              板卡无关 API（earlyInit / begin / fill / powerOff）
        ├── m5_backend.cpp        M5Unified（仅 4 块 M5 板）
        ├── ws397_backend.cpp     Arduino SPI + Wire（可移植）
        │     ├── spi_epd_bus     共享 SPI 命令/数据/复位/BUSY
        │     ├── ssd1677_panel   只做整屏 black / white
        │     └── axp2101         只做 EPD 电源轨 + 软关机
        └── sticky_backend.cpp    Seeed Sticky（SSD1677/SSD2677 自动识别）
```

- `main.cpp`、`epd.h`、`platform.h` 不包含任何 M5 头文件。
- `ws397_backend.cpp` 和 SPI 驱动只使用 `Arduino.h`、`SPI.h`、`Wire.h`。
- `sticky_backend.cpp` 额外使用 ESP32 的 `esp_sleep` / `rtc_io` 和电源锁存逻辑，
  不能直接迁到 ESP8266。
- M5 的依赖只在 `#if EPD_FAMILY == EPD_FAMILY_M5` 成立时才会 `#include`，
  所以 SPI 屏环境不会把 M5Unified / M5GFX 链接进来。
- 如果新板子带电源锁存/保持脚，必须在 `earlyInit()` 里先保持供电，再在
  `powerOff()` 中释放；Sticky 的 GPIO45/46 锁存是参考实现。

## 新增一块 SSD1677 / SPI 单色屏

以一块 800×480、SSD1677 的 ESP32 板为例。

### 1. 新增 board header

`include/boards/board_my_epaper.h`：

```cpp
#pragma once

#define EPD_BOARD_NAME  "My ePaper 4.0"
#define EPD_PANEL_NAME  "SSD1677 4.0\" 800x480 mono SPI"
#define EPD_FAMILY      EPD_FAMILY_SSD1677
#define EPD_WIDTH       800
#define EPD_HEIGHT      480
#define EPD_COLOR_MODE  "mono"

#define EPD_PIN_SCK    18
#define EPD_PIN_MOSI   23
#define EPD_PIN_CS     5
#define EPD_PIN_DC     17
#define EPD_PIN_RST    16
#define EPD_PIN_BUSY   4
#define EPD_SPI_HZ     20000000UL

/* 没有 PMIC 时定义这个，后端会跳过 AXP2101。 */
#define EPD_HAS_PMIC 0

/* 只有 EPD_HAS_PMIC=1 时才需要下面这些。 */
/* #define EPD_I2C_SDA 21 */
/* #define EPD_I2C_SCL 22 */
/* #define EPD_AXP_ADDR 0x34 */
```

如果板子没有 AXP2101，加 `#define EPD_HAS_PMIC 0` 即可；不要定义
`EPD_I2C_*` / `EPD_AXP_ADDR`，这些代码会被预处理掉。

### 2. 注册板卡

`include/epd_board_config.h` 加一个编号：

```cpp
#define EPD_BOARD_MY_EPAPER 7
```

`include/epd_board.h` 加分支：

```cpp
#elif EPD_BOARD == EPD_BOARD_MY_EPAPER
  #include "boards/board_my_epaper.h"
```

### 3. 新建 PlatformIO 环境

```ini
[env:my-epaper]
board = esp32dev          ; 或 esp32-s3-devkitc-1 / nodemcuv2
framework = arduino
build_flags =
    ${common.build_flags}
    -DEPD_BOARD=EPD_BOARD_MY_EPAPER
lib_deps =
```

### 4. 确认 SSD1677 的窗口和方向

`src/ssd1677_panel.cpp` 目前按 800×480、X 递增 / Y 递减、`0x22 = 0xF7`
的全刷流程编写。如果新屏是 400×300 或扫描方向不同，需要改：

- `setWindow()` 里的 X 结束地址：SSD1677 的 X 是**像素坐标**，应为
  `width - 1`，不是 `width / 8 - 1`（后者会让屏幕只有顶部一条能刷新）；
- `setWindow()` 里的 Y 起始/结束地址和 `0x4F` 计数器：Y 递减时从
  `height - 1` 开始；
- `sendCommand(0x11)` 的数据（0x01 / 0x03 等）；
- 必要时改 `0x22` 的刷新模式。

每行仍发送 `width / 8` 字节，并按厂商例程在行间留 1 ms。

## 移植到 ESP32（非 S3）

1. 用 `board = esp32dev`（或具体型号），去掉 `qio_opi` / `BOARD_HAS_PSRAM`。
2. 把 board header 的引脚改成实际接线。
3. `platform.h` 已经处理 ESP32 的 `esp_deep_sleep_start()`。
4. 如果没有 PMIC，断电只能靠深度睡眠或外部电源锁存；需要按板子实际情况改
   `powerOff()`。

## 移植到 ESP8266

ESP8266 没有 PSRAM，也没有并口 EPD 外设，所以只适合 SPI 屏。

已经处理的兼容点：

- `platform.h` 使用 `ESP.deepSleep(0)`；
- `axp2101.cpp` 在 ESP8266 上调用 `Wire.begin(sda, scl)`（不带频率参数）；
- 驱动不使用 ESP32 专有 API。

需要自己确认的点：

1. **RAM**：本项目不做整屏 framebuffer，`fill()` 每行只发送 `width / 8` 字节
   （800×480 时为 100 字节），所以 80 KB 的 ESP8266 RAM 足够。不要引入
   `Adafruit_GFX` 画布。
2. **SPI**：ESP8266 的 `SPI.writeBytes()` 在较新的 core 中存在；如果编译报错，
   把 `writePlane()` 里的 `SPI.writeBytes(row, row_bytes)` 改成
   `for` 循环 `SPI.transfer(row[i])`。
3. **引脚**：ESP8266 只有 GPIO0–15（部分板子有 GPIO16），注意 GPIO15 启动时必须
   为低、GPIO0/2 的启动电平。board header 里按实际接线填。
4. **深度睡眠**：`ESP.deepSleep(0)` 需要 GPIO16 接 RST 才能自动唤醒；本工具
   不需要唤醒，所以可以不接。
5. **PlatformIO 环境**：

```ini
[env:esp8266-epaper]
board = nodemcuv2
framework = arduino
build_flags =
    ${common.build_flags}
    -DEPD_BOARD=EPD_BOARD_MY_EPAPER
lib_deps =
```

6. **供电**：ESP8266 开发板通常没有 EPD 电源开关。墨水屏刷新时电流不大，
   但 deep sleep 时屏幕仍接着电；要真正“全局断电”，需要外加 MOS 管/负载开关，
   由 GPIO 控制，并在 `powerOff()` 里拉低。

## 为什么不给 M5 的并口屏做“纯手写驱动”

PaperS3 / PaperDIY 的 ED047TC1 没有控制 IC，需要：

- 8-bit 并口时序（LCD_CAM / I80）；
- 电源时序（PWR / SPV / CKV / SPH / OE / LE / CL）；
- 面板波形 LUT（16 阶灰度）；
- PSRAM framebuffer。

这套东西在 M5GFX 的 `Panel_EPD` 里已经成熟，自己重写既大又容易刷坏屏。
所以 M5 的 4 块板保留 M5Unified 后端；这不影响 SPI 屏的轻量路径。

## 调试建议

1. 先只跑 `epd::begin()`，看串口是否打印出正确的板卡和分辨率。
2. 第一次刷黑时用秒表记录时间；如果 60 s 还没完成，检查 BUSY 引脚和
   `EPD_REFRESH_TIMEOUT_MS`。
3. 白屏不白 / 有残影：
   - 确认 `0x24` 和 `0x26` 都写了；
   - 确认 `0x22` 用的是全刷模式（SSD1677 为 `0xF7`）；
   - 增加一次黑→白循环，或把 `EPD_BLACK_HOLD_MS` 设长一点。
4. 断电后电流仍大：检查 PMIC 的 EPD 电源轨是否关闭、面板是否进入 deep sleep。
