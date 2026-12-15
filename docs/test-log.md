# 硬件测试记录

记录真实的板卡、现象和修复，避免以后又把踩过的坑写回去。

## 2026-11-23  Waveshare ESP32-S3-ePaper-3.97

- 板卡：Waveshare 3.97（ESP32-S3R8，16 MB Flash / 8 MB PSRAM）
- 屏幕：SSD1677，800×480 单色
- 连接：USB-Serial/JTAG，COM46
- 固件：`ws-397` 环境

### 第一次现象

只有屏幕顶部一小条能正常刷黑/刷白，其余区域花屏。

### 原因

`0x44`（Set RAM X address）的结束地址写成了 `width / 8 - 1 = 99`。
SSD1677 的 X 地址按**像素**计数，而数据仍按 8 像素/字节打包：

- 窗口应写 `0 .. width-1`（800 → 799）；
- 每行仍然只发送 `width/8` 字节（100 字节）；
- Y 递减模式下，`0x45` 的起始地址和 `0x4F` 的 Y 计数器都从 `height-1`（479）开始。

写成 99 时，控制器写完第一行 100 字节后就超出了 X 窗口，后面的数据没有落到
正确的行，所以只有顶部一条正常。

### 修复

`src/ssd1677_panel.cpp`：

- `setWindow()` 的 X 结束地址改为 `width - 1`；
- Y 计数器改为 `height - 1`；
- 保留每行 1 ms 的行间延时，并在 DC/CS 边沿加 1 µs 建立时间。

### 结果

重新烧录后整屏先黑 5 秒、再全白，随后 AXP2101 软关机，USB 端口消失
（说明断电流程生效）。

## 2026-11-23  M5Stack PaperS3

- 板卡：M5Stack PaperS3（ESP32-S3，ED047TC1 4.7" 960×540 并口）
- 连接：USB CDC，COM38
- 固件：`m5-papers3` 环境，`BOARD_ID=19`

### 结果

整屏先黑 5 秒、再全白，随后电源保持脚断电，USB 端口消失。无需修改。

第二台同型号 PaperS3 复测（COM44，2026-11-23）同样整屏正常并断电，说明该批次
一致性正常。

## 2026-11-23  M5Stack PaperDIY

- 板卡：M5Stack PaperDIY（ESP32-S3R8，4.7" 960×540 并口，无触摸）
- 连接：USB CDC，COM67
- 固件：`m5-paperdiy` 环境，`BOARD_ID=34`

### 结果

整屏先黑 5 秒、再全白，随后 M5PM1 断电，USB 端口消失。PaperS3 和 PaperDIY
共用同一套并口 EPD 代码，PaperS3 的修复/验证结果同样适用。

## 2026-12-10  M5Stack PaperMono Lite

- 板卡：M5Stack PaperMono Lite（无 NFC / LoRa）
- 连接：USB CDC，COM8
- 固件：`m5-papermono` 环境，`BOARD_ID=29`（与标准 PaperMono 相同）

### 结果

整屏黑 5 秒 → 白正常。Lite 的屏幕、触摸和 PMIC 与标准 PaperMono 一致，
可以直接复用 PaperMono 固件；网页烧录页已合并为一个 “PaperMono / Lite” 选项。

## 2026-12-10  M5Stack PaperColor

- 板卡：M5Stack PaperColor（ED2208 / Spectra 6，400×600）
- 连接：USB CDC，COM9
- 固件：`m5-papercolor` 环境，`BOARD_ID=28`

### 结果

整屏黑 → 白正常，全刷耗时明显长于单色板（黑、白各需十几到几十秒）。

注意：PlatformIO `pio run -t upload` 的普通 hard reset 在 PaperColor 的原生
USB-Serial/JTAG 上可能停在下载模式，表现为“烧录成功但屏幕不刷新”。需要手动按
RESET，或使用网页烧录页的 watchdog reset。用 `esptool --after watchdog_reset`
复位后 app 正常启动并断电。

## 2026-12-10  Seeed reTerminal Sticky

- 板卡：Seeed reTerminal Sticky（ESP32-S3R8，32 MB Flash，800×480 单色）
- 连接：CH343 USB-UART，COM4
- 固件：`seeed-sticky` 环境
- 控制器：产线混用 SSD1677 / SSD2677，固件通过 0x70 + BUSY 极性自动识别。

### 结果

整屏黑 5 秒 → 白正常。早期版本用 SSD1677 单一路径时无显示，加入
SSD2677/SSD1677 自动识别后通过。

注意：Sticky 用 CH343 USB-UART，刷完后电脑上 COM4 仍然可见是正常的；USB 供电时
VBUS 不受电源锁存控制，只有拔掉 USB 才会消失。电池供电时固件会在流程结束时清
PWR_HOLD/PWR_LOCK 锁存，真正断电；下次按电源键重新上电。深睡唤醒源为 AI/电源键
（GPIO4）、上翻页（GPIO5）、下翻页（GPIO6）。

## 2026-12-15  Seeed Sticky 复测

- 电池供电：拔掉 USB，按电源键启动，流程结束后锁存断电，再按电源键可重新启动。
- 网页烧录：通过 CH343 在 Web Serial 页面烧录成功，应用正常启动并执行流程。
- SSD1677 控制器分支：手头单元未遇到，暂未单独上板验证。
- SD_EN（GPIO10）：当前固件不驱动；实测不影响显示和控制器探测。

## 待测

- 标准 M5Stack PaperMono（与 Lite 共用 `m5-papermono` 固件，尚未单独实测）
- Sticky 的 SSD1677 控制器分支（目前只验证到 SSD2677 路径）

测试时建议记录：

- 串口日志中的 `black done` / `white done` 耗时；
- 是否整屏均匀，有无残影、边框、局部不刷新；
- 断电后 USB 是否消失、电池供电时电流是否归零。
