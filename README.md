# ePaper Panel Tester / Whitener

一个极简的墨水屏测试 / 刷白工具：上电后先把整屏刷黑并保持 5 秒，再刷成白色，最后尽量切断整机电源。
适合出厂前检查、入库前归零、二手设备发货前清理残影。

支持通过**一个宏**切换板卡和屏幕定义，同一套代码覆盖 M5Stack、微雪（Waveshare）和 Seeed Studio 的 6 块 ESP32-S3 墨水屏开发板；其中 PaperMono 与 PaperMono Lite 共用一份固件。

- 设计说明与关键取舍：[docs/design.md](docs/design.md)
- 每块板子的硬件细节：[docs/boards.md](docs/boards.md)
- 实物测试记录（含 SSD1677 花屏根因）：[docs/test-log.md](docs/test-log.md)
- 新增板卡 / ESP32 / ESP8266 适配：[docs/porting.md](docs/porting.md)
- 在线烧录页面的实现与维护：[docs/web-flasher.md](docs/web-flasher.md)

## 在线烧录（GitHub Pages）

**https://hexesdesu.github.io/epaper-all-blank/**

不用装 PlatformIO：用桌面版 Chrome / Edge 打开页面，选择板卡，点“连接并烧录”。
页面通过 Web Serial + esptool-js 在浏览器本地写 Flash，固件由 GitHub Pages 同源提供，
不会上传到服务器。

- 只支持 ESP32-S3、桌面 Chrome / Edge；
- 页面会先检测芯片，不是 ESP32-S3 会中止；
- 连不上时按住 **BOOT**、点一下 **RESET**、松开 BOOT 再重试；Sticky 没有 BOOT 键，确认 CH343 驱动后按底部 **Reset 孔** 再试；
- 页面源码在 [`site/`](site/)，固件生成脚本是 [`tools/build_site.py`](tools/build_site.py)。

详细说明：[docs/web-flasher.md](docs/web-flasher.md)。

## 当前支持的板卡

| 宏 | 开发板 | 屏幕 / 控制器 | 分辨率 | 接口 | 备注 |
|---|---|---|---|---|---|
| `EPD_BOARD_M5_PAPERS3` | M5Stack PaperS3 | ED047TC1，16 阶灰度 | 960×540 | 8-bit 并口 | 触摸 GT911 |
| `EPD_BOARD_M5_PAPERDIY` | M5Stack PaperDIY | 4.7" 并口灰度屏 | 960×540 | 8-bit 并口 | 无触摸 |
| `EPD_BOARD_M5_PAPERCOLOR` | M5Stack PaperColor | ED2208 / Spectra 6，6 色 | 400×600 | SPI | 全刷约 15–30 s |
| `EPD_BOARD_M5_PAPERMONO` | M5Stack PaperMono / Lite | SSD1677，4 阶灰度 | 480×800 | SPI | 标准版带 LoRa/NFC；Lite 无 |
| `EPD_BOARD_WS_397` | Waveshare ESP32-S3-ePaper-3.97 | SSD1677，单色 | 800×480 | SPI | AXP2101 / TG28 PMIC |
| `EPD_BOARD_SEEED_STICKY` | Seeed reTerminal Sticky | SSD1677 / SSD2677，单色 | 800×480 | SPI | CH343 USB-UART；控制器自动识别 |

> **PaperMono Lite** 与 PaperMono 的屏幕、触摸、PMIC 相同，只是去掉 NFC / LoRa。
> 两者共用 `m5-papermono` 固件和 `BOARD_ID=29`，网页烧录页也只列一个
> “PaperMono / Lite”选项。

## 快速开始

1. 安装 [PlatformIO Core](https://platformio.org/install/cli)（或使用 VS Code 的 PlatformIO 插件）。
2. 用 USB-C 连接开发板。
3. 按板卡选择环境编译并烧录：

```bash
pio run -e m5-papers3    -t upload
pio run -e m5-paperdiy   -t upload
pio run -e m5-papercolor -t upload
pio run -e m5-papermono  -t upload
pio run -e ws-397        -t upload
pio run -e seeed-sticky  -t upload
```

串口监视器（115200）：

```bash
pio device monitor -b 115200
```

> PaperColor 的整屏刷新需要 15–30 秒，白屏阶段看起来像“卡住”是正常的。
> PaperS3 / PaperDIY 使用并口屏，首次刷新也可能需要数秒。

## 用宏切换板卡

### 方式 A：直接改配置头（推荐给单板用户）

编辑 [`include/epd_board_config.h`](include/epd_board_config.h)，只改这一行：

```cpp
#define EPD_BOARD EPD_BOARD_M5_PAPERS3
```

可选值：

```cpp
EPD_BOARD_M5_PAPERS3
EPD_BOARD_M5_PAPERDIY
EPD_BOARD_M5_PAPERCOLOR
EPD_BOARD_M5_PAPERMONO
EPD_BOARD_WS_397

// Sticky 不用 custom 环境：见下方专用 seeed-sticky
EPD_BOARD_SEEED_STICKY
```

然后编译 `custom` 环境（M5 / 微雪）；Sticky 使用专用 `seeed-sticky` 环境：

```bash
pio run -e custom -t upload          # 先在头文件里选 M5 / 微雪板
pio run -e seeed-sticky -t upload    # Sticky 必须用这个环境
```

`custom` 带原生 USB CDC 配置，只适用于 M5 / 微雪；Sticky 的 CH343 必须用 `seeed-sticky` 环境，不能把 `EPD_BOARD` 改成 Sticky 后编译 `custom`。

### 方式 B：命令行覆盖（推荐 CI / 多板批量）

```bash
PLATFORMIO_BUILD_FLAGS="-DEPD_BOARD=EPD_BOARD_WS_397" pio run -e custom -t upload
```

Windows PowerShell：

```powershell
$env:PLATFORMIO_BUILD_FLAGS="-DEPD_BOARD=EPD_BOARD_WS_397"
pio run -e custom -t upload
```

`platformio.ini` 里的 6 个专用环境已经内置了对应的 `-DEPD_BOARD=...`，无需改头文件。

### 宏是怎么工作的

```
include/epd_board_config.h   选板（EPD_BOARD）
        │
        ▼
include/epd_board.h          展开对应 board header
        │
        ├── include/boards/board_m5_papers3.h      BOARD_ID=19, 960x540, M5 后端
        ├── include/boards/board_m5_paperdiy.h     BOARD_ID=34, 960x540, M5 后端
        ├── include/boards/board_m5_papercolor.h   BOARD_ID=28, 400x600, M5 后端
        ├── include/boards/board_m5_papermono.h    BOARD_ID=29, 480x800, M5 后端
        ├── include/boards/board_ws_397.h          SPI/I2C 引脚, SSD1677 后端
        └── include/boards/board_seeed_sticky.h    SPI 引脚, SSD1677/SSD2677 自动识别后端
```

M5Stack 板卡通过 `BOARD_ID` 固定 M5Unified 的板型，启动时不再自动探测其他型号；
微雪板卡直接使用 `SPI` + `Wire`，不依赖 M5 库；Sticky 只在初始化时探测屏幕控制器（SSD1677 / SSD2677），不探测板型。

## 上电后的动作

```
上电
 │
 ├─ 初始化屏幕（Panel reset / PMIC 上电）
 ├─ 整屏刷黑（full refresh），等待刷新完成
 ├─ 保持黑屏 5000 ms                 ← EPD_BLACK_HOLD_MS
 ├─ 整屏刷白（full refresh），等待刷新完成
 ├─ 稳定 500 ms                      ← EPD_WHITE_SETTLE_MS
 └─ 断电：PMIC / 电源保持脚 / 深度睡眠兜底
```

串口会输出每一步的耗时，例如：

```text
[epd] board      : M5Stack PaperS3
[epd] panel      : ED047TC1 4.7" 960x540 16-gray parallel
[epd] refresh black...
[epd] black done in 2140 ms, holding 5000 ms
[epd] refresh white...
[epd] white done in 2018 ms
[epd] power off
```

可以覆盖的编译宏：

| 宏 | 默认值 | 说明 |
|---|---|---|
| `EPD_BLACK_HOLD_MS` | `5000` | 黑屏保持时间 |
| `EPD_WHITE_SETTLE_MS` | `500` | 白屏后到断电前的稳定时间 |
| `EPD_REFRESH_TIMEOUT_MS` | `60000` | 单次整屏刷新超时（PaperColor 单独设为 90000） |

## 为什么说它是轻量的

- 核心只有 `epd` 接口 + 三个后端（M5、微雪、Sticky），没有 GUI、文件系统、WiFi、任务框架。
- 微雪 / 未来的 SPI 屏后端只依赖 Arduino `SPI` 和 `Wire`，可以迁到 ESP32、ESP8266。
- M5Stack 的 4 块板子使用 `M5Unified` / `M5GFX`，原因很实际：
  - PaperS3 / PaperDIY 是 **8-bit 并口 ED047TC1**，自己写波形驱动不现实；
  - PaperColor 是 Spectra 6，刷新时序和 6 色映射由 M5GFX 维护；
  - PaperMono 的 SSD1677 依赖 OTP 波形，M5GFX 已经处理好；
  - M5Unified 还负责 M5PM1 / 电源保持脚的断电时序。
- 这些依赖**只会在 4 个 M5 专用环境和 `custom` 中参与编译**；`ws-397`、`seeed-sticky` 不会链接 M5 库。
- 没有引入 crossmux、GxEPD2、LVGL 等任何应用层项目。

后续给 ESP32 / ESP8266 加新屏时，只需要：

1. 在 `include/boards/` 增加一个 board header（引脚、分辨率、控制器）；
2. 在 `include/epd_board_config.h` 和 `include/epd_board.h` 注册；
3. 如果控制器不是 SSD1677，再加一个只做整屏刷新的小驱动（参考 [`src/ssd1677_panel.cpp`](src/ssd1677_panel.cpp)）。

ESP8266 的注意事项见 [`docs/porting.md`](docs/porting.md)。

## 源码结构

```
platformio.ini                 多环境构建配置
include/
  epd_board_config.h           ★ 选板宏
  epd_board.h                  板卡头文件分发 + 时序默认值
  epd.h                        统一 API
  platform.h                   深度睡眠兜底
  spi_epd_bus.h                共享 SPI 命令/数据/复位/BUSY 传输
  boards/                      每块板子的引脚 / 分辨率 / 控制器
src/
  main.cpp                     上电时序：黑 5s → 白 → 断电
  m5_backend.cpp               M5Unified 后端（4 块 M5 板）
  ws397_backend.cpp            微雪 3.97 后端
  sticky_backend.cpp           Seeed Sticky 后端（SSD1677/SSD2677 自动识别）
  ssd1677_panel.cpp/.h         极简 SSD1677 整屏刷新驱动
  axp2101.cpp/.h               AXP2101 EPD 电源轨 / 软关机
docs/
  boards.md                    每块板子的硬件细节与出处
  porting.md                   新增板卡 / ESP32 / ESP8266 适配
  design.md                    架构、关键决策、SSD1677 研究记录
  test-log.md                  实物测试记录
  web-flasher.md               在线烧录页面说明
site/                          GitHub Pages 静态站点（含 firmware/*.bin）
tools/build_site.py            编译并生成 site/firmware + manifest
.github/workflows/pages.yml    Pages 部署
CHANGELOG.md                   版本记录
THIRD_PARTY_NOTICES.md         第三方代码/参考与 License
```

## 构建验证与实测状态

本仓库的环境都在以下组合下编译通过（2026-12-15 复验）：

- PlatformIO Core 6.1.19
- `platform = espressif32@6.13.0`（Arduino-ESP32 2.0.17 / ESP-IDF 4.4.7）
- M5Unified 0.3.0 + M5GFX 0.3.0（固定版本，只用于 M5 环境）

| 环境 | 编译 | Flash | RAM | 实物测试 |
|---|---|---|---|---|
| `ws-397` | SUCCESS | 296,757 B (4.5%) | 20,128 B (6.1%) | ✅ 整屏正常，黑 5 s → 白 → 断电 |
| `m5-papers3` | SUCCESS | 549,181 B (8.4%) | 23,644 B (7.2%) | ✅ 整屏正常并断电 |
| `m5-paperdiy` | SUCCESS | 549,181 B (8.4%) | 23,644 B (7.2%) | ✅ 整屏正常并断电 |
| `m5-papercolor` | SUCCESS | 549,197 B (8.4%) | 23,644 B (7.2%) | ✅ 整屏黑→白通过 |
| `m5-papermono` | SUCCESS | 549,181 B (8.4%) | 23,644 B (7.2%) | ✅ Lite 实测通过（同固件） |
| `seeed-sticky` | SUCCESS | 299,205 B (4.6%) | 20,304 B (6.2%) | ✅ 整屏/电池断电/网页烧录通过 |

> Waveshare 3.97 第一次实测时只有顶部一条能刷黑/刷白，原因是 SSD1677 的
> X 窗口必须用像素坐标 `0..width-1`，不能用 `width/8-1`；修复后整屏正常。
> 详细记录见 [docs/test-log.md](docs/test-log.md)。

## 已知限制与注意事项

1. **Waveshare 3.97、M5Stack PaperS3、PaperDIY、PaperMono Lite、PaperColor 和 Seeed reTerminal Sticky 已做过实物显示验证；Sticky 的电池锁存断电和 CH343 网页烧录也已复测；标准 PaperMono 与 Lite 共用同一固件但未单独实测。** 不同批次的屏、PMIC（AXP2101 / TG28）和 FPC 可能有差异；第一次上板请先看串口日志，并准备好手动断电。
2. PaperColor 全刷很慢（15–30 s），黑屏保持 5 秒是在**刷新完成之后**才开始计时。
3. 微雪 3.97 的“全局断电”依赖 AXP2101 软关机；USB 供电时 PMIC 不一定能切断 VBUS。若软关机返回，固件会进入深度睡眠兜底，此时仍有微安级待机电流。
4. PaperS3 的断电是向电源保持脚发脉冲，M5Unified 已经处理；如果反复上电，属于电源保持时序问题，请先确认使用的是支持 PaperS3 的 M5Unified ≥ 0.3.0。
5. PaperS3 / PaperDIY 的并口屏必须使用 ESP32-S3 + OPI PSRAM，不能直接搬到 ESP32 / ESP8266。
6. Seeed Sticky 使用 CH343 USB-UART。USB 供电时刷完后仍能看到 COM 口是正常的：CH343 和 USB 由 VBUS 供电，ESP32 深睡或清锁存都不会切断 USB；拔掉 USB 后端口才消失。
7. Sticky 没有 PMIC，但有 **74AHC1G79 电源锁存**（PWR_HOLD GPIO45 / PWR_LOCK GPIO46）。固件在 `earlyInit()` 里先拉高 GPIO45、再拉高 GPIO46 保持供电；流程结束时清锁存，**电池供电会真正断电**。电池锁存断电和 CH343 网页烧录已实测；SSD1677 控制器分支尚未单独验证。
8. Sticky 深睡时把 **AI/电源键、上翻页键、下翻页键** 配置为唤醒源；电池被锁存切断后，按电源键重新上电并重新跑一遍黑→白。按键无反应时用底部 **Reset 孔**，或拔掉 USB/电池再上电。
9. 刷白前会先刷黑，这是为了把每个像素驱动到确定状态、减少残影；如果只想快速刷白，可把 `EPD_BLACK_HOLD_MS` 设为 0，但仍会执行一次黑屏刷新。
10. Sticky 的 SSD2677 全刷波形目前固定为室温档 `0xEE`；低温仓储环境需要再补面板温度读取和波形分档。

## 参考资料

- M5Stack PaperS3: <https://docs.m5stack.com/en/core/PaperS3>
- M5Stack PaperColor: <https://docs.m5stack.com/en/core/PaperColor>
- M5Stack PaperMono: <https://docs.m5stack.com/en/core/PaperMono>
- M5Stack PaperMono Lite: <https://docs.m5stack.com/en/core/PaperMono-Lite>
- Seeed reTerminal Sticky: <https://www.seeedstudio.com/sticky/docs/>
- Seeed_GFX2（Sticky 初始化/波形参考）: <https://github.com/Seeed-Studio/Seeed_GFX2>
- M5Stack PaperDIY: <https://docs.m5stack.com/en/core/PaperDIY_Complete_Kit>
- Waveshare ESP32-S3-ePaper-3.97: <https://docs.waveshare.com/ESP32-S3-ePaper-3.97>
- M5Unified / M5GFX: <https://github.com/m5stack/M5Unified> / <https://github.com/m5stack/M5GFX>
- Waveshare 官方例程: <https://github.com/waveshareteam/ESP32-S3-ePaper-3.97>

## License

MIT。第三方驱动/时序的出处和 License 见 [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md)。
