#!/usr/bin/env python3
"""Build the five firmware images and refresh the static flashing site.

Usage:
    python tools/build_site.py                 # build all envs + site
    python tools/build_site.py --no-build      # reuse .pio/build/*
    python tools/build_site.py --pio C:\\path\\to\\pio.exe

The generated site is self-contained: site/index.html, app.js, style.css,
vendor/esptool-js.js, firmware/<board>/*.bin and firmware/manifest.json.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
from dataclasses import dataclass
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SITE = ROOT / "site"
BUILD = ROOT / ".pio" / "build"
FIRMWARE = SITE / "firmware"

VERSION = "0.1.0"

# Addresses from the Arduino ESP32 default_16MB.csv partition layout.
ADDR_BOOTLOADER = 0x0000
ADDR_PARTITIONS = 0x8000
ADDR_BOOT_APP0 = 0xE000
ADDR_APP = 0x10000


@dataclass(frozen=True)
class Board:
    env: str
    board_id: str
    name: str
    panel: str
    note: str
    # Optional: reuse another board's firmware directory (e.g. PaperMono Lite
    # runs the standard PaperMono image).
    image_id: str | None = None
    # "keep" is important: the Arduino ESP32-S3 bootloader is built with DIO
    # flash mode, while the app image is QIO.  Passing a concrete flashMode
    # makes esptool-js rewrite the bootloader header and the board can end up
    # in a bootloader watchdog loop.  Keep the headers exactly as built.
    flash_mode: str = "keep"
    flash_freq: str = "keep"
    flash_size: str = "keep"
    flash_label: str = "16MB"


BOARDS = [
    Board(
        env="m5-papers3",
        board_id="m5-papers3",
        name="M5Stack PaperS3",
        panel='ED047TC1 4.7" 960×540 16 阶灰度',
        note="并口屏；首次刷新需要数秒",
    ),
    Board(
        env="m5-paperdiy",
        board_id="m5-paperdiy",
        name="M5Stack PaperDIY",
        panel='4.7" 960×540 16 阶灰度',
        note="并口屏；无触摸",
    ),
    Board(
        env="m5-papercolor",
        board_id="m5-papercolor",
        name="M5Stack PaperColor",
        panel='ED2208 / Spectra 6 4.0" 400×600',
        note="全刷约 15–30 秒，白屏阶段请耐心等待",
    ),
    Board(
        env="m5-papermono",
        board_id="m5-papermono",
        name="M5Stack PaperMono",
        panel='SSD1677 3.97" 480×800 4 阶灰度',
        note="带 LoRa / NFC",
    ),
    Board(
        env="m5-papermono",
        board_id="m5-papermono-lite",
        image_id="m5-papermono",
        name="M5Stack PaperMono Lite",
        panel='SSD1677 3.97" 480×800 4 阶灰度',
        note="无 NFC / LoRa；使用 PaperMono 固件",
    ),
    Board(
        env="ws-397",
        board_id="ws-397",
        name="Waveshare ESP32-S3-ePaper-3.97",
        panel='SSD1677 3.97" 800×480 单色',
        note="AXP2101 / TG28 PMIC",
    ),
]


def find_pio(explicit: str | None) -> str:
    if explicit:
        return explicit
    found = shutil.which("pio") or shutil.which("platformio")
    if found:
        return found
    # PlatformIO's default Windows install location.
    win = Path.home() / ".platformio" / "penv" / "Scripts" / "pio.exe"
    if win.exists():
        return str(win)
    raise SystemExit("找不到 pio，请用 --pio 指定 PlatformIO 可执行文件")


def platformio_core_dir() -> Path:
    env = os.environ.get("PLATFORMIO_CORE_DIR")
    return Path(env) if env else Path.home() / ".platformio"


def find_boot_app0() -> Path:
    candidates = [
        platformio_core_dir()
        / "packages"
        / "framework-arduinoespressif32"
        / "tools"
        / "partitions"
        / "boot_app0.bin",
        ROOT / ".pio" / "packages" / "framework-arduinoespressif32" / "tools" / "partitions" / "boot_app0.bin",
    ]
    for path in candidates:
        if path.exists():
            return path
    raise SystemExit("找不到 boot_app0.bin，请先执行一次 PlatformIO 构建")


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as fh:
        for chunk in iter(lambda: fh.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def build_firmware(pio: str) -> None:
    cmd = [pio, "run"]
    seen = set()
    for board in BOARDS:
        if board.env in seen:
            continue
        seen.add(board.env)
        cmd += ["-e", board.env]
    print(f"building: {', '.join(seen)}")
    subprocess.run(cmd, cwd=ROOT, check=True)


def copy_images(board: Board, boot_app0: Path) -> list[dict]:
    src = BUILD / board.env
    target_id = board.image_id or board.board_id
    dst = FIRMWARE / target_id
    dst.mkdir(parents=True, exist_ok=True)

    files = [
        ("bootloader.bin", ADDR_BOOTLOADER, src / "bootloader.bin"),
        ("partitions.bin", ADDR_PARTITIONS, src / "partitions.bin"),
        ("boot_app0.bin", ADDR_BOOT_APP0, boot_app0),
        ("firmware.bin", ADDR_APP, src / "firmware.bin"),
    ]

    entries = []
    for name, address, source in files:
        if not source.exists():
            raise SystemExit(f"缺少构建产物：{source}")
        target = dst / name
        shutil.copy2(source, target)
        entries.append(
            {
                "path": f"firmware/{target_id}/{name}",
                "address": address,
                "size": target.stat().st_size,
                "sha256": sha256(target),
            }
        )
    return entries


def check_artifacts(boot_app0: Path) -> None:
    """Fail before deleting site/firmware if any build output is missing."""
    for board in BOARDS:
        src = BUILD / board.env
        for name, path in (
            ("bootloader.bin", src / "bootloader.bin"),
            ("partitions.bin", src / "partitions.bin"),
            ("firmware.bin", src / "firmware.bin"),
        ):
            if not path.exists():
                raise SystemExit(f"{board.name}: 缺少 {path}，请先完整编译")
    if not boot_app0.exists():
        raise SystemExit(f"缺少 boot_app0.bin: {boot_app0}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--no-build", action="store_true", help="reuse .pio/build/*")
    parser.add_argument("--pio", help="path to pio executable")
    args = parser.parse_args()

    if not args.no_build:
        build_firmware(find_pio(args.pio))

    boot_app0 = find_boot_app0()
    check_artifacts(boot_app0)

    if FIRMWARE.exists():
        shutil.rmtree(FIRMWARE)
    FIRMWARE.mkdir(parents=True)

    boards = []
    for board in BOARDS:
        entries = copy_images(board, boot_app0)
        boards.append(
            {
                "id": board.board_id,
                "name": board.name,
                "panel": board.panel,
                "note": board.note,
                "chip": "ESP32-S3",
                "flashMode": board.flash_mode,
                "flashFreq": board.flash_freq,
                "flashSize": board.flash_size,
                "flashLabel": board.flash_label,
                "files": entries,
            }
        )
        total = sum(e["size"] for e in entries)
        print(f"  {board.name}: {total:,} B")

    manifest = {
        "version": VERSION,
        "generated": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "note": "Merged from PlatformIO build artifacts; flashed at fixed offsets by esptool-js.",
        "boards": boards,
    }
    manifest_path = FIRMWARE / "manifest.json"
    manifest_path.write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
        newline="\n",
    )

    print(f"site: {SITE}")
    print(f"manifest: {manifest_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
