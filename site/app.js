import { ESPLoader, Transport } from "./vendor/esptool-js.js";

const $ = (sel) => document.querySelector(sel);
const boardsEl = $("#boards");
const selectedEl = $("#selected");
const flashBtn = $("#flash");
const clearBtn = $("#clear");
const statusEl = $("#status");
const logEl = $("#log");
const barEl = $("#bar");
const unsupportedEl = $("#unsupported");
const versionEl = $("#manifest-version");

const state = {
  manifest: null,
  selected: null,
  busy: false,
};

const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

// ESP32-S3 RTC_CNTL registers used by esptool's --after watchdog-reset.
const RTC_CNTL_OPTION1_REG = 0x6000812c;
const RTC_CNTL_FORCE_DOWNLOAD_BOOT = 0x1;
const RTC_CNTL_WDTWPROTECT_REG = 0x600080b0;
const RTC_CNTL_WDTCONFIG1_REG = 0x6000809c;
const RTC_CNTL_WDTCONFIG0_REG = 0x60008098;
const RTC_CNTL_WDT_WKEY = 0x50d83aa1;

const serialSupported =
  typeof navigator !== "undefined" &&
  "serial" in navigator &&
  typeof navigator.serial.requestPort === "function";

function formatBytes(n) {
  if (!Number.isFinite(n)) return "?";
  if (n < 1024) return `${n} B`;
  if (n < 1024 * 1024) return `${(n / 1024).toFixed(1)} KB`;
  return `${(n / (1024 * 1024)).toFixed(2)} MB`;
}

function log(text) {
  const stamp = new Date().toLocaleTimeString("zh-CN", { hour12: false });
  logEl.textContent += `[${stamp}] ${text}\n`;
  logEl.scrollTop = logEl.scrollHeight;
}

function clearLog() {
  logEl.textContent = "";
}

function setStatus(text) {
  statusEl.textContent = text;
}

function setProgress(percent) {
  barEl.style.width = `${Math.max(0, Math.min(100, percent))}%`;
}

function totalSize(board) {
  return board.files.reduce((sum, f) => sum + (f.size || 0), 0);
}

function updateUi() {
  const board = state.selected;
  flashBtn.disabled = !serialSupported || !board || state.busy;
  boardsEl.querySelectorAll("input").forEach((input) => {
    input.disabled = state.busy;
  });

  if (!board) {
    selectedEl.innerHTML =
      '<div class="selected-name">尚未选择板卡</div>' +
      '<div class="selected-meta">从上面选择一块板卡</div>';
    return;
  }

  selectedEl.innerHTML = `
    <div class="selected-name">${board.name}</div>
    <div class="selected-meta">${board.panel} · ${formatBytes(totalSize(board))} · ${board.flashLabel || "—"}</div>
    ${board.note ? `<div class="selected-meta">${board.note}</div>` : ""}
  `;
}

function renderBoards(manifest) {
  boardsEl.innerHTML = "";
  manifest.boards.forEach((board, index) => {
    const label = document.createElement("label");
    label.className = "board";
    label.innerHTML = `
      <input type="radio" name="board" value="${board.id}" ${index === 0 ? "checked" : ""}>
      <span class="board-name">${board.name}</span>
      <span class="board-panel">${board.panel}</span>
      <span class="board-meta">
        <span class="tag">${board.chip}</span>
        <span class="tag">${board.flashLabel || "—"}</span>
        <span class="tag">${formatBytes(totalSize(board))}</span>
      </span>
    `;
    const input = label.querySelector("input");
    input.addEventListener("change", () => {
      if (input.checked) {
        state.selected = board;
        updateUi();
        setStatus(`已选择 ${board.name}`);
      }
    });
    boardsEl.appendChild(label);
  });

  state.selected = manifest.boards[0] || null;
  updateUi();
}

async function loadManifest() {
  const res = await fetch("./firmware/manifest.json", { cache: "no-store" });
  if (!res.ok) {
    throw new Error(`无法读取固件清单（HTTP ${res.status}）`);
  }
  const manifest = await res.json();
  if (!manifest.boards || !manifest.boards.length) {
    throw new Error("固件清单为空");
  }
  state.manifest = manifest;
  versionEl.textContent = `固件 ${manifest.version} · ${manifest.boards.length} 块板卡`;
  renderBoards(manifest);
}

async function loadFirmware(board) {
  const files = [];
  for (const file of board.files) {
    const res = await fetch(`./${file.path}`, { cache: "no-store" });
    if (!res.ok) {
      throw new Error(`固件下载失败：${file.path}（HTTP ${res.status}）`);
    }
    const data = new Uint8Array(await res.arrayBuffer());

    if (file.sha256 && globalThis.crypto?.subtle) {
      const digest = await crypto.subtle.digest("SHA-256", data);
      const actual = [...new Uint8Array(digest)]
        .map((b) => b.toString(16).padStart(2, "0"))
        .join("");
      if (actual !== file.sha256.toLowerCase()) {
        throw new Error(`固件校验失败：${file.path}`);
      }
    }

    files.push({ data, address: file.address, size: data.length });
  }
  return files;
}

function makeTerminal() {
  return {
    clean() {
      clearLog();
    },
    writeLine(data) {
      log(String(data));
    },
    write(data) {
      // esptool-js 有时会写不带换行的进度文本，直接追加即可。
      logEl.textContent += String(data);
      logEl.scrollTop = logEl.scrollHeight;
    },
  };
}

async function bootApplication(loader, transport) {
  // esptool-js 的 UsbJtagSerialReset 实际上是“进入下载模式”序列，
  // 不能用来启动 app。这里复刻 esptool 的 --after watchdog-reset：
  // 先清掉 force-download 位，再打开 RTC watchdog 触发复位。
  try {
    const value = await loader.readReg(RTC_CNTL_OPTION1_REG);
    await loader.writeReg(RTC_CNTL_OPTION1_REG, value & ~RTC_CNTL_FORCE_DOWNLOAD_BOOT);
  } catch (err) {
    log(`清除 force-download 位失败（继续）：${err.message || err}`);
  }

  try {
    await loader.writeReg(RTC_CNTL_WDTWPROTECT_REG, RTC_CNTL_WDT_WKEY);
    await loader.writeReg(RTC_CNTL_WDTCONFIG1_REG, 2000);
    await loader.writeReg(RTC_CNTL_WDTCONFIG0_REG, 0xd0000102);
    await loader.writeReg(RTC_CNTL_WDTWPROTECT_REG, 0);
    log("已触发看门狗复位，等待应用启动……");
    await sleep(900);
    return;
  } catch (err) {
    log(`看门狗复位失败（继续尝试 EN 脉冲）：${err.message || err}`);
  }

  // 兜底：拉低再释放 EN（RTS），并保持 GPIO0（DTR）为高。
  try {
    await transport.setDTR(false);
    await transport.setRTS(true);
    await sleep(200);
    await transport.setRTS(false);
    await sleep(300);
    log("已发送 EN 复位脉冲。");
  } catch (err) {
    log(`EN 复位也失败，请手动按 RESET：${err.message || err}`);
  }
}

async function flashSelected() {
  if (state.busy || !state.selected) return;
  if (!serialSupported) {
    setStatus("当前浏览器不支持 Web Serial");
    return;
  }

  const board = state.selected;
  state.busy = true;
  updateUi();
  clearLog();
  setProgress(0);

  let transport = null;

  try {
    log(`目标：${board.name}`);
    log("请求串口权限……");
    const port = await navigator.serial.requestPort();

    log("打开串口并连接芯片（会自动复位，可能需要 1–2 秒）……");
    transport = new Transport(port, true);
    const loader = new ESPLoader({
      transport,
      baudrate: 115200,
      terminal: makeTerminal(),
    });

    const chip = await loader.main();
    log(`检测到芯片：${chip}`);

    if (!/ESP32-S3/i.test(chip)) {
      throw new Error(`检测到 ${chip}，本页只提供 ESP32-S3 固件，已中止。`);
    }

    log("下载固件到浏览器……");
    const files = await loadFirmware(board);
    const total = files.reduce((sum, f) => sum + f.size, 0);
    log(`准备烧录 ${files.length} 个镜像，共 ${formatBytes(total)}`);

    setStatus("烧录中，请勿断开 USB");
    setProgress(0);

    const bases = [];
    let running = 0;
    for (const file of files) {
      bases.push(running);
      running += file.size;
    }

    await loader.writeFlash({
      fileArray: files.map((f) => ({ data: f.data, address: f.address })),
      flashMode: board.flashMode,
      flashFreq: board.flashFreq,
      flashSize: board.flashSize,
      eraseAll: false,
      compress: true,
      reportProgress: (fileIndex, written) => {
        const done = (bases[fileIndex] || 0) + written;
        const percent = total > 0 ? (done / total) * 100 : 0;
        setProgress(percent);
        setStatus(`烧录中 ${percent.toFixed(1)}%`);
      },
    });

    setProgress(100);
    log("烧录完成，启动应用……");
    await bootApplication(loader, transport);

    log("完成：设备会执行 黑 5 秒 → 白 → 断电。请等屏幕变白并断电后再拔线。");
    setStatus("烧录完成");
  } catch (err) {
    const message = err && err.message ? err.message : String(err);
    log(`错误：${message}`);
    if (/Failed to connect|Timeout|No serial/i.test(message)) {
      const hint =
        board.id === "seeed-sticky"
          ? "提示：先关闭串口监视器；确认 CH343 驱动后按底部 Reset 孔再试。Sticky 没有 BOOT 键。"
          : "提示：先关闭串口监视器；仍失败时按住 BOOT，点一下 RESET，松开 BOOT，再重试。";
      log(hint);
    }
    setStatus(`失败：${message}`);
  } finally {
    if (transport) {
      try {
        await transport.disconnect();
      } catch (err) {
        // 复位后 USB 可能已经重新枚举，断开失败可以忽略。
      }
    }
    state.busy = false;
    updateUi();
  }
}

function init() {
  if (!serialSupported) {
    unsupportedEl.hidden = false;
    setStatus("请使用桌面版 Chrome / Edge 打开");
  }

  clearBtn.addEventListener("click", () => {
    if (!state.busy) clearLog();
  });
  flashBtn.addEventListener("click", flashSelected);

  loadManifest().catch((err) => {
    setStatus(`加载固件清单失败：${err.message || err}`);
    log(`加载固件清单失败：${err.message || err}`);
  });
}

init();
