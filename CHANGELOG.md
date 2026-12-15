# Changelog

## [0.1.0] - 2026-12-10

首个可提交版本。

### Added

- 上电自动流程：整屏黑 5 秒 → 整屏白 → 断电。
- 编译期单宏选板：`EPD_BOARD`。
- 6 个 PlatformIO 环境：
  - `m5-papers3`
  - `m5-paperdiy`
  - `m5-papercolor`
  - `m5-papermono`
  - `ws-397`
  - `seeed-sticky`
- 极简 SSD1677 整屏刷新驱动（硬件 SPI，无 framebuffer）。
- AXP2101 EPD 电源轨 / 软关机支持。
- GitHub Pages 在线烧录页面（Web Serial + esptool-js）。
- PaperMono Lite 支持（复用 PaperMono 固件，网页合并为一个 “PaperMono / Lite” 选项）。
- Seeed reTerminal Sticky 支持（SSD1677/SSD2677 自动识别）。
- `tools/build_site.py`：编译 6 个环境并生成 `site/firmware` 与 manifest。
- 文档：板卡资料、移植指南、设计说明、硬件测试记录、在线烧录说明。
- 构建基线：PlatformIO Core 6.1.19、`espressif32@6.13.0`、
  M5Unified/M5GFX 0.3.0（固定版本）。

### Fixed

- SSD1677 X 窗口错误地使用 `width / 8 - 1`，导致只有顶部一条能刷新；
  改为像素坐标 `width - 1`，Y 递减计数器改为 `height - 1`。

### Tested

- Waveshare ESP32-S3-ePaper-3.97：整屏黑/白 + 断电通过。
- M5Stack PaperS3：两台均通过。
- M5Stack PaperDIY：通过。
- M5Stack PaperMono Lite：通过（标准 PaperMono 共用固件，未单独实测）。
- M5Stack PaperColor：整屏黑/白通过。
- Seeed reTerminal Sticky：整屏黑/白通过（SSD1677/SSD2677 自动识别）。
- Seeed Sticky 深睡唤醒：AI/电源、上翻页、下翻页按键可重新启动。
- Seeed Sticky 电源锁存：启动时保持 PWR_HOLD/PWR_LOCK，流程结束清锁存（电池供电真正断电）。

## [0.1.1] - 2026-12-15

### Changed

- 抽取共享 `spi_epd_bus`，复用 SPI 命令/数据/复位/BUSY 逻辑。
- 清理已不用的 SSD1677 `en`/`sd_cs` 配置和 Sticky 未使用的数据重载。
- 修正文档/页面中的板卡数量、Sticky USB/CH343、BOOT 说明、Flash 擦除范围以及 32MB 标签。
- 网页 burn 期间禁用板卡切换，并显示板卡备注。
- `custom` 环境明确限定为 M5 / 微雪；Sticky 使用专用 `seeed-sticky`。

### Tested

- Seeed Sticky 电池锁存断电、电源键唤醒、CH343 网页烧录复测通过。
