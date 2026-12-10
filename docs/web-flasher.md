# 在线烧录（GitHub Pages + Web Serial）

站点入口：

**https://hexesdesu.github.io/epaper-all-blank/**

这是一个纯静态页面，使用浏览器的 [Web Serial API](https://developer.mozilla.org/en-US/docs/Web/API/Web_Serial_API)
和 [esptool-js](https://github.com/espressif/esptool-js) 在本地把固件写进开发板。
固件文件由 GitHub Pages 提供，但**不会上传到任何服务器**，串口数据只在浏览器和板子之间传输。

## 使用条件

- 桌面版 Chrome 或 Edge（89+）；Firefox / Safari 目前不支持 Web Serial。
- 通过 `https://` 访问（GitHub Pages 自带 HTTPS），或本地 `http://localhost`。
- 一条能传数据的 USB 线；开发板是 ESP32-S3 原生 USB-Serial/JTAG。
- 关闭串口监视器、Arduino IDE、PlatformIO Monitor 等占用串口的程序。

## 页面做了什么

1. 读取 `firmware/manifest.json`，列出 5 块板卡。
2. 用户选择板卡并点击“连接并烧录”，浏览器弹出串口选择框。
3. esptool-js 连接芯片，先检测是否为 ESP32-S3，不是则中止。
4. 按 manifest 中的地址写入 4 个镜像：
   - `bootloader.bin` @ `0x0`
   - `partitions.bin` @ `0x8000`
   - `boot_app0.bin` @ `0xE000`
   - `firmware.bin` @ `0x10000`
5. 复位开发板，固件执行：黑 5 秒 → 白 → 断电。

使用 `eraseAll: false`，只擦除上述镜像覆盖的扇区；NVS 等未覆盖区域不会被整片擦除。

## 更新固件

固件二进制提交在 `site/firmware/` 下，页面不需要在运行时编译：

```bash
# 1. 编译 5 个环境，并重新生成 site/firmware 与 manifest
python tools/build_site.py

# 2. 本地预览
python -m http.server 8000 --directory site
# 打开 http://localhost:8000

# 3. 提交并推送，GitHub Actions 会自动部署 Pages
git add site/firmware site/index.html site/app.js site/style.css
git commit -m "Update web flasher firmware"
git push
```

`tools/build_site.py` 会调用 PlatformIO 编译，并复制 `.pio/build/<env>/` 下的
`bootloader.bin`、`partitions.bin`、`firmware.bin`，再复制框架自带的
`boot_app0.bin`。如果不想重新编译，可以先用 `--no-build` 复用已有产物。

## 为什么把 .bin 提交进仓库

- GitHub Pages 是静态托管，不能运行 PlatformIO；
- 浏览器需要同源的固件文件，避免第三方 CDN 的 CORS/可用性问题；
- 5 块板子的镜像总共约 3 MB，对仓库来说可以接受；
- 代价是更新固件时要重新生成并提交 `site/firmware/`。

如果以后想改成 CI 构建，可以把 `tools/build_site.py` 放进 GitHub Actions，
在部署前生成 `site/firmware`，再把 Pages artifact 一起上传；当前版本为了简单和
可复现，选择提交二进制。

## 部署方式

`.github/workflows/pages.yml` 在 `main` 分支的 `site/**` 变化时：

1. checkout；
2. `actions/configure-pages`；
3. 上传 `site/` 为 Pages artifact；
4. `actions/deploy-pages` 发布。

仓库 Settings → Pages 的 Source 需要设为 **GitHub Actions**。

## 已知限制

- Web Serial 只能在桌面 Chrome / Edge 使用；移动端和 Firefox/Safari 不行。
- 如果板子没有自动进入下载模式：按住 **BOOT**，点一下 **RESET**，松开 BOOT，
  再点页面上的“连接并烧录”。
- 某些 USB Hub / 线材会导致连接不稳定；尽量直连电脑。
- 微雪 3.97 的“断电”依赖 AXP2101，插着 USB 时可能只是关屏 + 深睡。
- **浏览器烧录路径尚未在实物上做完整验证**：页面、固件和 esptool-js 已准备好，
  第一次使用建议先拿已经验证过的 Waveshare 3.97 或 PaperS3 试，并保留 USB 重新烧录手段。
