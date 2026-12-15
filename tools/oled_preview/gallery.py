#!/usr/bin/env python3
"""Lossless PNGs, nearest-neighbour gallery and deterministic evidence.
No external Python packages or alternate font rendering.
"""
import base64
import hashlib
import html
import json
from pathlib import Path
import struct
import sys
import zlib

W, H = 128, 64
out = Path(sys.argv[1])
def png(w, h, pixels):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff)
    assert len(pixels) == w*h
    scan = b"".join(b"\0" + pixels[i:i+w] for i in range(0, len(pixels), w))
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w,h,8,0,0,0,0)) + chunk(b"IDAT", zlib.compress(scan,9)) + chunk(b"IEND", b"")

frames = {}
for raw in sorted(out.glob("*.bin")):
    b = raw.read_bytes()
    assert len(b) == 1024, raw
    p = bytes(255 if b[(y//8)*W+x] & (1<<(y%8)) else 0 for y in range(H) for x in range(W))
    # Independently validate the C++ framebuffer -> pixel conversion.
    assert raw.with_suffix(".pgm").read_bytes() == b"P5\n128 64\n255\n"+p, raw
    image = png(W,H,p)
    raw.with_suffix(".png").write_bytes(image)
    frames[raw.stem] = {"pixels":p,"png":image,"sha256":hashlib.sha256(b).hexdigest(),"lit":sum(v>0 for v in p)}
assert len(frames)>=45
assert frames["boot-00"]["sha256"] != frames["boot-wordmark"]["sha256"]
assert frames["diagnostics-heating"]["sha256"] != frames["diagnostics-air-wait"]["sha256"]
assert frames["setup-profile"]["sha256"] != frames["setup-temp"]["sha256"]
assert frames["complete"]["sha256"] != frames["complete-error"]["sha256"]
assert frames["cooling-complete"]["sha256"] != frames["complete"]["sha256"]
manifest = {k:{x:y for x,y in v.items() if x not in ("pixels","png")} for k,v in frames.items()}
(out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
parts = []
for k,v in frames.items():
    data = base64.b64encode(v["png"]).decode()
    parts.append(f'<figure><figcaption>{html.escape(k)}</figcaption><img width="512" height="256" src="data:image/png;base64,{data}" alt="{html.escape(k)}"><small>128 × 64 · {v["lit"]} lit pixels</small></figure>')
report = html.escape((out/"layout-report.txt").read_text())
(out/"index.html").write_text("""<!doctype html><html lang="en"><meta charset="utf-8"><title>SLEWFORM OLED framebuffer preview</title>
<style>body{background:#eee;color:#222;font:15px system-ui;margin:24px}main{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:16px}figure{margin:0;padding:12px;background:white;border-radius:8px}img{width:100%;height:auto;max-width:512px;display:block;image-rendering:pixelated;background:black}figcaption{font-weight:bold;margin:0 0 8px}small{display:block;margin-top:8px}pre{white-space:pre-wrap}</style>
<h1>SLEWFORM OLED — actual U8g2 framebuffer</h1><p>Synthetic fixtures, no hardware. Images are 128×64 native pixels, enlarged without interpolation. Audited pixels are verified byte-identical to the uninstrumented U8g2 renderer. Layout audit is advisory; inspect readability visually.</p><main>"""+''.join(parts)+"</main><h2>Layout audit</h2><pre>"+report+"</pre></html>")
# Compact log evidence for direct inspection even without artifact download.
for name in ("standby","standby-locked","standby-invalid","standby-manual","standby-sensor-edge","setup-profile","setup-manual","settings-3","settings-6","settings-unset","drying","drying-12h","drying-0859","drying-1111","drying-air-wait","drying-ntc-wait","drying-rh-max","diagnostics","diagnostics-heating","cooling-complete","cooling-stop","complete","fault-6","fault-8","wifi-setup"):
    print("OLED_PNG",name,base64.b64encode(frames[name]["png"]).decode())
print("PASS: verified",len(frames),"native framebuffer / PGM / PNG conversions and distinct states")
