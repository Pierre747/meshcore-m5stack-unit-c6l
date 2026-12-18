#!/usr/bin/env bash
# Render docs/assets/ux/*.png from the real OLED theme code (host build, no hardware).
# Needs g++, git and python3 with Pillow.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
git clone -q --depth 1 https://github.com/adafruit/Adafruit-GFX-Library.git "$WORK/gfx"
GFX="$WORK/gfx"; [ -d "$GFX/src" ] && GFX="$GFX/src"
mkdir -p "$WORK/stub"
cp "$HERE/Arduino.h" "$HERE/Print.h" "$WORK/stub/"
touch "$WORK/stub/Adafruit_I2CDevice.h" "$WORK/stub/Adafruit_SPIDevice.h" "$WORK/stub/SPI.h" "$WORK/stub/Wire.h"
g++ -O1 -std=gnu++17 -DARDUINO=100 -I"$WORK/stub" -I"$GFX" \
  -I"$ROOT/overlay/variants/m5stack_unit_c6l/companion/ui" \
  "$HERE/captures.cpp" "$GFX/Adafruit_GFX.cpp" -o "$WORK/captures"
cd "$WORK" && ./captures
python3 - "$WORK" "$ROOT/docs/assets/ux" <<'PY'
import glob, os, sys
from PIL import Image
src, dst = sys.argv[1], sys.argv[2]
ON, OFF, SCALE = (0x00, 0xE8, 0xE0), (0, 0, 0), 8
def load(p, scale):
    bits = open(p).read().split()[3:]
    im = Image.new("RGB", (64, 48), OFF)
    for i, b in enumerate(bits):
        if b == "1":
            im.putpixel((i % 64, i // 64), ON)
    return im.resize((64 * scale, 48 * scale), Image.NEAREST)

# Animations: anim-<name>-NNN.pbm frames, 40 ms apart -> anim-<name>.gif (4x)
anims = {}
for p in sorted(glob.glob(os.path.join(src, "anim-*.pbm"))):
    anims.setdefault(os.path.basename(p).rsplit("-", 1)[0], []).append(p)
for name, frames in anims.items():
    ims = [load(p, 4).convert("P", palette=Image.ADAPTIVE, colors=2) for p in frames]
    out = os.path.join(dst, name + ".gif")
    ims[0].save(out, save_all=True, append_images=ims[1:], duration=40, loop=0, optimize=False)
    print("wrote", out)

for p in sorted(glob.glob(os.path.join(src, "*.pbm"))):
    if os.path.basename(p).startswith("anim-"):
        continue
    bits = open(p).read().split()[3:]
    im = Image.new("RGB", (64, 48), OFF)
    for i, b in enumerate(bits):
        if b == "1":
            im.putpixel((i % 64, i // 64), ON)
    out = os.path.join(dst, os.path.basename(p)[:-4] + ".png")
    im.resize((64 * SCALE, 48 * SCALE), Image.NEAREST).save(out)
    print("wrote", out)
PY
