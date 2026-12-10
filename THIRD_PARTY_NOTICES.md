# 第三方代码与参考

本项目自己的代码使用 MIT License。下面列出参考/依赖的第三方内容。

## Waveshare ESP32-S3-ePaper-3.97 官方例程

- 仓库：<https://github.com/waveshareteam/ESP32-S3-ePaper-3.97>
- 文件：`Arduino/examples/02_E-Paper_Example/EPD_3in97.cpp`、`DEV_Config.cpp`
- 用途：SSD1677 初始化序列、`0x22 = 0xF7` 全刷流程、每行 1 ms 延时。
- License：MIT

```text
MIT License

Copyright (c) Waveshare

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## M5Unified / M5GFX

- 仓库：<https://github.com/m5stack/M5Unified>、<https://github.com/m5stack/M5GFX>
- 用途：M5Stack PaperS3 / PaperDIY / PaperColor / PaperMono 的屏幕驱动、
  板型固定和电源管理。
- License：MIT
- 以 PlatformIO `lib_deps` 依赖方式使用，未复制源码到本仓库。

## esptool-js

- 仓库：<https://github.com/espressif/esptool-js>
- 用途：在线烧录页面通过 Web Serial 连接 ESP32-S3、写入 Flash。
- 版本：0.7.1（`site/vendor/esptool-js.js` 为其浏览器 bundle，内含 pako）。
- License：Apache 2.0
- 页面没有修改 esptool-js 的源码，只按 Apache 2.0 允许的方式分发 bundle。

esptool-js 的完整许可证见
<https://github.com/espressif/esptool-js/blob/main/LICENSE>。
bundle 中还包含 pako（MIT AND Zlib），其许可证声明保留在 bundle 文件头部。

## Seeed_GFX2

- 仓库：<https://github.com/Seeed-Studio/Seeed_GFX2>
- 用途：reTerminal Sticky 的 SSD1677/SSD2677 初始化序列、波形选择、
  0x70 探测和 BUSY 极性判断参考。
- License：MIT
- 本项目没有把 Seeed_GFX2 作为构建依赖；`src/sticky_backend.cpp` 只实现了
  黑白全刷所需的精简路径。完整库对 Arduino-ESP32 2.x 的 SPI API 不兼容，
  所以没有直接引入。

## crossmux 硬件笔记

- 文档：<https://github.com/0x1abin/crossmux/blob/main/docs/engineering/waveshare-epaper-397.md>
- 用途：仅用于交叉验证 Waveshare 3.97 的 SPI/I2C 引脚、AXP2101 ALDO3 和
  TG28 PMIC 信息。
- 本项目没有使用 crossmux 的代码。
