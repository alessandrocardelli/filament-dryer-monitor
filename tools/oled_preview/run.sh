#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${1:-$ROOT/build/oled-preview}"
mkdir -p "$OUT"
OUT="$(cd "$OUT" && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
PIN=46b7f48bcb7bde787d214352873fba9baeccfb71
SRC="${U8G2_SOURCE_DIR:-$TMP/u8g2}"
if [[ ! -d "$SRC/.git" ]]; then
  git clone --quiet --depth 1 --branch 2.36.19 --filter=blob:none --sparse https://github.com/olikraus/u8g2.git "$SRC"
  git -C "$SRC" sparse-checkout set csrc cppsrc
fi
test "$(git -C "$SRC" rev-parse HEAD)" = "$PIN"
test -z "$(git -C "$SRC" status --porcelain -- csrc cppsrc)"
SRC="$(cd "$SRC" && pwd)"
mkdir "$TMP/obj"
cd "$TMP/obj"
# Same upstream font tables, rasterizer and SSD1309 driver as Arduino U8g2.
# Link only used sections; no hardware or alternate graphics renderer.
gcc -std=c99 -O1 -ffunction-sections -fdata-sections -I"$SRC/csrc" -c "$SRC"/csrc/*.c
g++ -std=c++17 -O1 -ffunction-sections -fdata-sections \
  -I"$ROOT/tools/oled_preview" -I"$SRC/cppsrc" -I"$SRC/csrc" \
  "$ROOT/tools/oled_preview/preview.cpp" ./*.o -Wl,--gc-sections -o "$TMP/oled-preview"
# Remove only previous generated preview data, never user files or repository sources.
"$TMP/oled-preview" "$OUT"
python3 "$ROOT/tools/oled_preview/gallery.py" "$OUT"
printf '%s\n' "$(git -C "$ROOT" rev-parse HEAD)" > "$OUT/source-commit.txt"
printf '%s\n' "$PIN" > "$OUT/u8g2-commit.txt"
