#!/usr/bin/env bash
# ---------------------------------------------------------------------------
# 智能手表固件编译脚本（arm-none-eabi-gcc / MSYS2）
#   - 源码目录保持原样：源码/ADC电池电压检测&长按关机/（Keil 工程可直接打开）
#   - 产物统一输出到 build/
# 用法： bash firmware/build.sh
# ---------------------------------------------------------------------------
set -euo pipefail

# VSCode 以非登录方式启动 C:\msys64\usr\bin\bash.exe 时 PATH 里没有 /usr/bin，
# 且 locale 可能不是 UTF-8，导致中文路径传给 gcc 时乱码
export PATH="/usr/bin:/bin:$PATH"
export LANG=en_US.UTF-8
export LC_ALL=C.UTF-8

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC_REL="源码/ADC电池电压检测&长按关机"
GCCDIR="/c/msys64/ucrt64/bin"
CC="$GCCDIR/arm-none-eabi-gcc.exe"
OBJCOPY="$GCCDIR/arm-none-eabi-objcopy.exe"
SIZE="$GCCDIR/arm-none-eabi-size.exe"

OUT="$ROOT/build"
OBJ="$OUT/obj"

cd "$ROOT"
rm -rf "$OBJ"
mkdir -p "$OBJ"

# 中文源码路径不能直接传给 native gcc（从 PowerShell 启动 MSYS bash 时会乱码），
# 先复制到 ASCII 路径 build/src 再编译
rm -rf "$OUT/src"
cp -a "$SRC_REL" "$OUT/src"
SRC="$OUT/src"

CFLAGS=(
  -mcpu=cortex-m3 -mthumb -mfloat-abi=soft
  -std=gnu11 -Os -g
  -ffunction-sections -fdata-sections -fno-unwind-tables
  -DSTM32F10X_MD -DUSE_STDPERIPH_DRIVER
  -I"$SRC/Start" -I"$SRC/Library" -I"$SRC/User" -I"$SRC/System" -I"$SRC/Hardware"
  -Wall -Wextra
  -Wno-unused-parameter -Wno-unused-function -Wno-sign-compare -Wno-missing-field-initializers
)

# 收集源文件
#   core_cm3.c 不参与编译：它的 __STREXB/__STREXH 内联汇编在 GCC 16 下非法，
#   而 CMSIS 已为 GCC 提供 static inline 版本。
SOURCES=(
  "firmware/startup.c"
  "firmware/vectors.s"
  "$SRC/Start/system_stm32f10x.c"
)
for d in Library System Hardware User; do
  while IFS= read -r f; do SOURCES+=("$f"); done < <(ls -1 "$SRC/$d"/*.c)
done

echo "== 编译 ${#SOURCES[@]} 个源文件 =="
OBJS=()
n=0
for f in "${SOURCES[@]}"; do
  n=$((n+1))
  o="$OBJ/$(printf '%03d' "$n").o"
  if ! "$CC" "${CFLAGS[@]}" -c "$f" -o "$o"; then
    echo "!! 编译失败: $f" >&2
    exit 1
  fi
  OBJS+=("$o")
done

echo "== 链接 =="
"$CC" -mcpu=cortex-m3 -mthumb -mfloat-abi=soft \
  -T "firmware/STM32F103C8.ld" \
  -Wl,--gc-sections -Wl,-Map="$OUT/watch.map" -Wl,--print-memory-usage \
  -specs=nano.specs -specs=nosys.specs -Wl,-u,_printf_i \
  "${OBJS[@]}" -lm -o "$OUT/watch.elf"

"$OBJCOPY" -O ihex   "$OUT/watch.elf" "$OUT/watch.hex"
"$OBJCOPY" -O binary "$OUT/watch.elf" "$OUT/watch.bin"

echo "== 产物 =="
"$SIZE" "$OUT/watch.elf"
ls -l "$OUT/watch.bin" "$OUT/watch.hex"
