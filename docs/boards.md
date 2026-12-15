# 板卡与屏幕资料

本文记录每块板子的屏幕、控制器、接口和断电方式，以及代码里对应的地方。
引脚以厂商文档 / 官方例程为准；M5Stack 的 4 块板子由 M5Unified 内部完成引脚映射，
本项目只固定 `BOARD_ID`，不重复维护一份容易过时的引脚表。

## 总览

| 板卡 | `BOARD_ID` | 屏幕 | 控制器 | 分辨率 | 刷新 | 断电方式 |
|---|---|---|---|---|---|---|
| M5Stack PaperS3 | 19 | ED047TC1 4.7" | 并口 EPD（无独立控制 IC） | 960×540 | 数秒 | 电源保持脚脉冲 + 深睡 |
| M5Stack PaperDIY | 34 | 4.7" 并口屏（AXE544127 / ET047TC1） | 并口 EPD | 960×540 | 数秒 | M5PM1 |
| M5Stack PaperColor | 28 | ED2208-DOA / EL040EF1 | ED2208（Spectra 6） | 400×600 | 15–30 s | M5PM1 |
| M5Stack PaperMono | 29 | 3.97" 单色 | SSD1677 | 480×800 | 数秒 | M5PM1 |
| Waveshare ESP32-S3-ePaper-3.97 | — | 3.97" 单色 | SSD1677 | 800×480 | 数秒 | AXP2101 软关机 |
| Seeed reTerminal Sticky | — | 3.97" 单色 | SSD1677 / SSD2677（自动识别） | 800×480 | 数秒 | 74AHC1G79 电源锁存 |

## M5Stack PaperS3

- 文档：<https://docs.m5stack.com/en/core/PaperS3>
- MCU：ESP32-S3，16 MB Flash，8 MB OPI PSRAM
- 屏幕：4.7 英寸，960×540，16 阶灰度，8-bit 并口
- 触摸：GT911
- 断电：M5Unified 的 `M5.Power.powerOff()` 会向电源保持脚发多个低脉冲，
  然后进入深度睡眠。PaperS3 不能只把保持脚拉低一次就断电。

代码位置：`include/boards/board_m5_papers3.h`，`src/m5_backend.cpp`。

## M5Stack PaperDIY

- 文档：<https://docs.m5stack.com/en/core/PaperDIY_Complete_Kit>
- MCU：ESP32-S3R8，16 MB Flash，8 MB OPI PSRAM
- 屏幕：4.7 英寸，960×540，16 阶灰度，8-bit 并口
  - 不同批次的屏可能标 `AXE544127` 或 `ET047TC1`
- 触摸：无
- 断电：M5PM1（GPIO2 控制 EPD_PWR，关机走 PM1）

代码位置：`include/boards/board_m5_paperdiy.h`。

PaperS3 和 PaperDIY 在 M5GFX 中复用同一套并口总线代码
（`epd_bus` / `Panel_EPD`），所以本项目也让它们共用 `m5_backend.cpp`。

## M5Stack PaperColor

- 文档：<https://docs.m5stack.com/en/core/PaperColor>
- MCU：ESP32-S3
- 屏幕：4.0 英寸，400×600，E Ink Spectra 6
  - 型号：ED2208-DOA（面板 EL040EF1）
  - 6 色：黑 / 白 / 红 / 黄 / 蓝 / 绿
- 全刷非常慢：M5GFX 的 `Panel_ED2208` 把超时设为 40 s，实际约 15–30 s。
- 断电：M5PM1。

代码位置：`include/boards/board_m5_papercolor.h`。

注意：Spectra 6 的“白”是 6 色中的白色，不是 LCD 背光白；黑→白两次全刷
可以把残影和杂色压到最低，但无法保证和出厂状态完全一致。

## M5Stack PaperMono / PaperMono Lite

- 文档：<https://docs.m5stack.com/en/core/PaperMono>
- Lite 文档：<https://docs.m5stack.com/en/core/PaperMono-Lite>
- MCU：ESP32-S3R8
- 屏幕：3.97 英寸，480×800，4 阶灰度，SPI
  - 控制器：SSD1677
  - EPD 引脚：MOSI 14 / SCK 15 / CS 16 / DC 17 / BUSY 18
- 触摸：FT6336G
- PMIC：M5PM1
- 断电：M5PM1
- 差异：标准版带 LoRa / NFC；Lite 去掉这两项，屏幕、触摸、PMIC 完全相同。

两者共用 `include/boards/board_m5_papermono.h`、`m5-papermono` 固件和
`BOARD_ID=29`，不需要单独维护 Lite 的构建。网页烧录页也只列一个
“PaperMono / Lite”选项。

PaperMono 的 SSD1677 需要面板 OTP 波形与 4 阶灰度 LUT，M5GFX 的
`Panel_SSD1677_4Gray` 已经处理了这些细节（包括黑/白端点驱动），所以这里
没有用自己写的 SSD1677 驱动去驱动它。

实测：PaperMono Lite（COM8）整屏黑 5 秒 → 白正常；标准 PaperMono 共用同一
固件，未单独实测。

## Seeed Studio reTerminal Sticky

- 文档：<https://www.seeedstudio.com/sticky/docs/>
- MCU：ESP32-S3R8，32 MB QSPI Flash，8 MB PSRAM
- 屏幕：3.97 英寸，800×480，单色，SPI
  - 控制器：产线混用 **SSD1677** 和 **SSD2677**
  - 引脚：SCK 13 / MOSI 14 / CS 15 / DC 16 / RST 17 / BUSY 18 / EN 47
  - microSD 共用 SCK/MOSI/MISO，SD CS 8
  - 当前固件有意不驱动 SD_EN（GPIO10）；实测不影响显示和 MISO 回退探测
- 触摸：GT911
- USB：CH343 USB-UART（不是原生 USB-Serial/JTAG）
- 断电：没有 PMIC，但有 **74AHC1G79 电源锁存**。
  - 上电：`earlyInit()` 先把 PWR_HOLD（GPIO45，D）拉高，再把 PWR_LOCK
    （GPIO46，CP）拉高，锁存保持电池供电；
  - 关断：把 PWR_HOLD 拉低，再给 PWR_LOCK 一个上升沿，Q 清零，电池供电切断；
  - USB 供电时 VBUS 会继续供电，所以刷完后 COM 口仍然存在；拔掉 USB 才消失。
- 唤醒：清锁存前把 **AI/电源键（GPIO4）、上翻页（GPIO5）、下翻页（GPIO6）**
  配置为 ext1 低电平唤醒；USB 供电时按键可重新启动，电池供电时锁存已切断则按
  电源键重新上电。按键无反应时用底部 **Reset 孔**，或拔掉 USB/电池重新上电。
- 官方操作里“同时长按上、下翻页键 1 秒”也是关机；本工具流程结束会自动清锁存，
  不需要手动按。

`src/sticky_backend.cpp` 会在初始化前：

1. 复位，发送 `0x70` 读一个字节，`0x07` 判定为 SSD2677；
2. 读不到有效值（0x00/0xFF）时，用复位后的 BUSY 极性判断：
   SSD2677 ready=HIGH，SSD1677 ready=LOW；
3. 分别走 SSD2677（2 bit/pixel、DTM1、波形锁存）或 SSD1677
   （1 bit/pixel、0x24/0x26、0x22=0xF7）全刷路径。

实测：整屏黑 5 秒 → 白通过；电池供电下清锁存断电、再按电源键启动已复测；
CH343 网页烧录也已实测。当前单元和已测分支为自动识别后能正常刷新的控制器，
SSD1677 分支尚未单独上板验证。

已知限制：SSD2677 全刷波形当前固定为室温档 `0xEE`，低温环境需要补温度读取和
`0xE8/0xEB/0xEE/0xF1` 分档；SD_EN 有意未驱动。

代码位置：`include/boards/board_seeed_sticky.h`、`src/sticky_backend.cpp`。

## Waveshare ESP32-S3-ePaper-3.97

- 文档：<https://docs.waveshare.com/ESP32-S3-ePaper-3.97>
- 官方仓库：<https://github.com/waveshareteam/ESP32-S3-ePaper-3.97>
- MCU：ESP32-S3R8，16 MB Flash，8 MB OPI PSRAM
- 屏幕：3.97 英寸，800×480，单色，SPI
  - 控制器：SSD1677
- PMIC：AXP2101 兼容（部分批次丝印 TG28），I2C 地址 `0x34`
  - ALDO3 给 EPD 供电
- 其他：PCF85063A RTC、ES8311 codec、4-bit SDMMC、QMI8658A、SHTC3

### 引脚

| 功能 | GPIO |
|---|---|
| EPD SCK | 11 |
| EPD MOSI | 12 |
| EPD CS | 10 |
| EPD DC | 9 |
| EPD RST | 46 |
| EPD BUSY | 3 |
| I2C SDA | 41 |
| I2C SCL | 42 |
| AXP2101 IRQ | 38 |

EPD 是只写总线，没有 MISO。SPI 时钟使用 20 MHz。

### 初始化与刷新

`src/ssd1677_panel.cpp` 的初始化序列来自 Waveshare 官方 Arduino 例程
`02_E-Paper_Example/EPD_3in97.cpp`（MIT）：

- `0x12` 软复位
- `0x18 = 0x80` 温度传感器
- `0x0C = AE C7 C3 C0 80` booster
- `0x01` 驱动输出：479 行，扫描方向 0x02
- `0x3C = 0x01` 边框波形
- `0x11 = 0x01` 数据进入模式：X 递增、Y 递减
- `0x44` 设置 RAM X 窗口：**0 .. 799（像素坐标）**
- `0x45` 设置 RAM Y 窗口：479 .. 0（Y 递减）
- `0x4E / 0x4F` 设置 X / Y 地址计数器：X=0，Y=479
- 刷新：写 `0x24`（新图）和 `0x26`（旧图），`0x22 = 0xF7`，`0x20` 激活

> **踩坑记录：** 一开始照着部分例程把 `0x44` 的结束地址写成
> `width / 8 - 1 = 99`，屏幕只有顶部一条能正常刷黑/刷白，其余花屏。
> 原因是 SSD1677 的 X 地址按**像素**计数，而数据仍按 8 像素/字节打包；
> 窗口必须写成 `0 .. width-1`，每行发送 `width/8` 字节。改成 799 后整屏正常。
> 同理，Y 递减模式下 Y 计数器要从 `height-1` 开始。

`0x24` / `0x26` 都写成同一个值，是为了让波形里的“旧图”等于“新图”，
减少全屏刷新后的残影。白 = `0xFF`，黑 = `0x00`。

### 断电

1. 面板 `0x10 = 0x01` 进入 deep sleep；
2. 等 2 秒（Waveshare 例程要求）；
3. 关闭 AXP2101 的 ALDO3；
4. 写 AXP2101 `0x10` bit0 触发软关机；
5. 如果软关机没有生效，进入 ESP32 深度睡眠。

AXP2101 的软关机在电池供电时最可靠；插着 USB 时 VBUS 可能仍然供电，
这时“全局断电”退化为“关屏 + 深睡”。

## 参考代码 / 时序来源

- Waveshare 官方 Arduino 例程：`EPD_3in97.cpp`、`DEV_Config.cpp`（MIT）
- M5Stack M5Unified：板型识别、`BOARD_ID` 固定、电源管理
- M5Stack M5GFX：`Panel_EPD`（ED047TC1）、`Panel_ED2208`（Spectra 6）、
  `Panel_SSD1677_4Gray`（PaperMono）
- crossmux 的 Waveshare 3.97 硬件笔记（仅作为 AXP2101 / ALDO3 / 引脚交叉验证，
  项目本身没有使用 crossmux 代码）：<https://github.com/0x1abin/crossmux/blob/main/docs/engineering/waveshare-epaper-397.md>
