# 设计说明

本文记录项目的结构、关键决策和硬件研究结论。操作步骤见 [README](../README.md)，
每块板子的引脚/型号见 [boards.md](boards.md)，实测记录见 [test-log.md](test-log.md)。

## 1. 目标与非目标

**目标**

- 上电后自动执行：整屏黑 → 保持 5 秒 → 整屏白 → 尽量断电。
- 同一套源码，用一个宏切换板卡/屏幕。
- 先覆盖 6 块 ESP32-S3 板：M5 PaperS3、PaperDIY、PaperColor、PaperMono、Waveshare 3.97、Seeed reTerminal Sticky。
- 后续能扩展到 ESP32 / ESP8266 的 SPI 墨水屏。

**非目标**

- 不做通用图形库、字体、图片解码、局刷、WiFi、文件系统。
- 不做墨水屏灰度/彩色画质调优，只保证整屏黑白干净。
- 不基于 crossmux 或其他阅读器项目。

## 2. 分层

```
main.cpp                 板卡无关的时序
  └── epd.h              earlyInit / begin / fillBlack / fillWhite / powerOff / halt
        ├── m5_backend.cpp        M5Unified + M5GFX（4 块 M5 板）
        ├── ws397_backend.cpp     Arduino SPI + Wire（微雪 3.97）
        │     ├── spi_epd_bus     共享 SPI 命令/数据/复位/BUSY
        │     ├── ssd1677_panel   极简 SSD1677 整屏刷新
        │     └── axp2101         EPD 电源轨 + PMIC 软关机
        └── sticky_backend.cpp    Seeed Sticky（SSD1677/SSD2677 自动识别）
              └── spi_epd_bus     共享 SPI 命令/数据/复位/BUSY
```

`main.cpp`、`epd.h`、`platform.h` 不包含 M5 头文件。SPI 屏构建不会链接 M5 库。

## 3. 板卡选择

板卡选择发生在编译期，没有运行时板型探测；唯一的运行时探测是 Sticky 初始化时
识别屏幕控制器（SSD1677 / SSD2677），不影响板卡选择。

```
epd_board_config.h   EPD_BOARD = EPD_BOARD_*
        │
epd_board.h          选择对应 board header
        │
board_*.h            EPD_FAMILY / 分辨率 / 引脚 / BOARD_ID
```

M5 板通过 `BOARD_ID` 固定 M5Unified 的板型：

| 板卡 | `BOARD_ID` |
|---|---|
| PaperS3 | 19 |
| PaperColor | 28 |
| PaperMono | 29 |
| PaperDIY | 34 |

这样启动时不会去探测其他型号，也不会因为插着不同扩展而误判。代价是**一个固件只对应一块板**，
换板必须重新编译；对本工具来说这是可接受的，而且能让 M5Unified 只加载需要的面板驱动。

## 4. 显示后端

### 4.1 M5 后端

4 块 M5 板都交给 M5Unified/M5GFX，原因是硬件本身复杂度高：

- PaperS3 / PaperDIY：ED047TC1 并口屏，需要 8-bit 总线时序、电源时序和 16 阶波形 LUT；
- PaperColor：ED2208 / Spectra 6，6 色映射和 15–30 秒的全刷波形；
- PaperMono：SSD1677 4 阶灰度，依赖 OTP 波形；
- 断电：M5PM1、PaperS3 的电源保持脚脉冲，M5Unified 已经实现。

刷黑/刷白使用：

```cpp
M5.Display.fillScreen(TFT_BLACK);  // 或 TFT_WHITE
M5.Display.display();
M5.Display.waitDisplay();
```

`M5.begin()` 使用 `clear_display = false`，避免启动时先闪一帧白。

### 4.2 SSD1677 后端

微雪 3.97 的 SSD1677 只需要整屏刷新，所以没有引入 M5GFX/GxEPD2，而是实现了一个
约 200 行的驱动：

- 硬件 SPI，20 MHz，SPI mode 0；
- 只保留初始化、写两块 RAM、`0x22 = 0xF7` 全刷、deep sleep；
- 不做 framebuffer：每行填同一个字节，按行发送；
- 命令/数据切换在 DC/CS 边沿留 1 µs，行间留 1 ms，和厂商例程的时序余量一致。

AXP2101 只做三件事：打开 ALDO3（EPD 电源）、关闭 ALDO3、写软关机位。
如果 PMIC 不存在，驱动继续尝试直接初始化面板（有些板子的 EPD 电源是常开的）。

### 4.3 Seeed Sticky 后端

reTerminal Sticky 产线混用 SSD1677 和 SSD2677，且两者协议不同：

- SSD1677：1 bit/pixel，`0x44/0x45` 窗口，`0x24/0x26` 双平面；
- SSD2677：2 bit/pixel，无窗口寄存器，`0x10` DTM1 + 波形锁存。

`sticky_backend.cpp` 先复位、发 `0x70` 读 ID：`0x07` 为 SSD2677；读不到有效值
（0x00/0xFF）时用复位后的 BUSY 极性判断（2677 ready=HIGH，1677 ready=LOW），
然后走对应全刷路径。EPD 电源由 GPIO47 控制，microSD 共享 SPI 时把 SD CS 拉高。

## 5. 上电时序与断电

```
begin()
  ├─ M5: M5.begin(fixed board) / WS: AXP2101 + SSD1677 init
fillBlack()
  ├─ 画黑
  ├─ display() + waitDisplay()
  └─ 返回时刷新已经完成
delay(EPD_BLACK_HOLD_MS)       // 默认 5000 ms
fillWhite()
  ├─ 画白
  └─ display() + waitDisplay()
delay(EPD_WHITE_SETTLE_MS)     // 默认 500 ms
powerOff()
  ├─ M5: M5.Power.powerOff()
  └─ WS: 面板 deep sleep → 等 2 s → 关 ALDO3 → AXP2101 软关机
halt()                         // 断电失败时 deep sleep
```

“黑屏保持 5 秒”是在**刷新完成之后**计时，不是从发命令开始，所以慢屏（PaperColor）
不会把保持时间吃掉。

## 6. SSD1677 研究记录

这是项目里唯一一个实际踩坑并修改驱动的地方。

### 现象

Waveshare 3.97 只有顶部一小条能正常刷黑/刷白，其余区域花屏。

### 根因

`0x44`（Set RAM X address）的结束地址被写成了 `width / 8 - 1 = 99`。
SSD1677 的 X 地址按**像素**计数，数据仍然按 8 像素/字节打包：

- X 窗口必须是 `0 .. width-1`（800 → 799）；
- 每行数据仍然是 `width/8` 字节（100 字节）；
- Y 递减模式下，`0x45` 起始地址和 `0x4F` 计数器都从 `height-1`（479）开始。

窗口写成 99 时，第一行 100 字节发完就超出了 X 范围，后续数据没有落到正确的行。

### 修复

```cpp
const uint16_t x_end = _cfg.width - 1;   // 799，不是 99
const uint16_t y_end = _cfg.height - 1;  // 479
```

并把 `0x4F` 的 Y 计数器设为 `y_end`。重新烧录后整屏正常，断电后 USB 端口消失。

详细记录：[test-log.md](test-log.md)。

## 7. 可移植性

- `ssd1677_panel` 只依赖 `Arduino.h` / `SPI.h`，不依赖 PSRAM、FreeRTOS 或 ESP32 专有 API；
- `axp2101` 只依赖 `Wire.h`；
- `platform.h` 对 ESP8266 使用 `ESP.deepSleep(0)`，对 ESP32 使用 `esp_deep_sleep_start()`；
- 不建整屏 framebuffer，RAM 占用与分辨率无关。

新增 SPI 屏的步骤见 [porting.md](porting.md)。

## 8. 验证矩阵

| 目标 | 编译 | 实物 |
|---|---|---|
| Waveshare 3.97 | ✅ | ✅ 整屏黑/白 + 断电 |
| M5 PaperS3 | ✅ | ✅ 两台均正常 |
| M5 PaperDIY | ✅ | ✅ 整屏黑/白 + 断电 |
| M5 PaperColor | ✅ | ✅ 整屏黑/白 |
| M5 PaperMono | ✅ | ✅ Lite 实测（标准版同固件） |
| Seeed Sticky | ✅ | ✅ 整屏黑/白 |

## 9. 关键取舍

| 决策 | 选择 | 原因 |
|---|---|---|
| 板卡切换 | 编译期宏 | 固件小、启动快、不会误判板型 |
| M5 并口屏 | 用 M5GFX | 自己写波形 LUT 和维护成本过高 |
| 微雪 SSD1677 | 自己写 200 行驱动 | 只需要黑白全刷，避免引入大库 |
| Seeed Sticky | 自写 1677/2677 自动识别 | 两种控制器协议不同，Seeed_GFX2 对 core 2.x 不兼容 |
| 断电 | PMIC/电源脚优先，deep sleep 兜底 | 不同板子的电源设计不同 |
| 图形 | 无 framebuffer | 降低 RAM 和移植成本 |
| 依赖 | 无 crossmux / GUI / 文件系统 | 保持工具属性 |
