#!/usr/bin/env bash
# ---------------------------------------------------------------------------
# 一键烧录（ST-Link + pyocd），烧完自动复位运行
# 用法： bash firmware/flash.sh
# 前置：build/watch.bin 已由 firmware/build.sh 生成
# ---------------------------------------------------------------------------
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="$ROOT/build/watch.bin"
TARGET="stm32f103c8"

[ -f "$BIN" ] || { echo "找不到 $BIN，请先运行 firmware/build.sh" >&2; exit 1; }

echo "== 检查调试器 =="
pyocd list || true

echo "== 烧录 $BIN =="
pyocd flash -t "$TARGET" --format bin "$BIN"

echo "== 复位运行 =="
pyocd reset -t "$TARGET"
echo "完成"
