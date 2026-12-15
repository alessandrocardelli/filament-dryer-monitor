#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${1:-$ROOT/build/oled-preview}"
mkdir -p "$OUT"
OUT="$(cd "$OUT" && pwd)"
if [[ -n "$(ls -A "$OUT")" ]]; then
  echo "Output directory must be empty; choose a fresh directory: $OUT" >&2
  exit 2
fi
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
build_preview() {
  local name="$1"
  shift
  g++ -std=c++17 -O1 -ffunction-sections -fdata-sections "$@" \
    -I"$ROOT/tools/oled_preview" -I"$SRC/cppsrc" -I"$SRC/csrc" \
    "$ROOT/tools/oled_preview/preview.cpp" ./*.o -Wl,--gc-sections -o "$TMP/$name"
}
# First, the actual unmodified Ui.h type U8G2. Second, an audit build
# forwarding the same calls to upstream. A byte-for-byte comparison proves
# that the text/outline audit has no effect on the generated framebuffer.
build_preview oled-plain
build_preview oled-audit -DOLED_PREVIEW_AUDIT
"$TMP/oled-plain" "$TMP/plain" > "$TMP/plain.log"
"$TMP/oled-audit" "$OUT"
python3 - "$TMP/plain" "$OUT" <<'PY'
from pathlib import Path
import sys
a,b=map(Path,sys.argv[1:])
left={p.name for p in a.glob("*.bin")}
right={p.name for p in b.glob("*.bin")}
assert left==right and len(left)>=45,(len(left),len(right))
for name in sorted(left):
    assert (a/name).read_bytes()==(b/name).read_bytes(),name
line=f"PASS: {len(left)} audited frames byte-identical to uninstrumented Ui.h + U8g2"
print(line)
with (b/"layout-report.txt").open("a") as f: f.write(line+"\n")
PY
python3 "$ROOT/tools/oled_preview/gallery.py" "$OUT"
printf '%s\n' "$(git -C "$ROOT" rev-parse HEAD)" > "$OUT/source-commit.txt"
printf '%s\n' "$PIN" > "$OUT/u8g2-commit.txt"
