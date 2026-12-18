#!/usr/bin/env python3
"""Create a baseline (non-progressive) 256x256 JPEG icon for Nintendo Switch elf2nro."""

import math
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC_CANDIDATES = [
    os.path.join(ROOT, "assets", "icon_source.jpg"),
    os.path.join(ROOT, "assets", "icon_source.jpeg"),
    os.path.join(ROOT, "assets", "icon_source.png"),
]
DST = os.path.join(ROOT, "icon.jpg")


def build_with_pillow():
    from PIL import Image, ImageDraw

    src = next((p for p in SRC_CANDIDATES if os.path.exists(p)), None)
    if src:
        img = Image.open(src).convert("RGB")
        # Center-crop to square
        w, h = img.size
        s = min(w, h)
        left = (w - s) // 2
        top = (h - s) // 2
        img = img.crop((left, top, left + s, top + s))
        img = img.resize((256, 256), Image.Resampling.LANCZOS)
    else:
        # Procedural Frutiger Aero fallback icon
        img = Image.new("RGB", (256, 256))
        px = img.load()
        for y in range(256):
            ny = y / 255.0
            for x in range(256):
                nx = x / 255.0
                # Sky blue to aqua to lush emerald bottom glow
                r = int(12 + 40 * (1 - ny) ** 2 + 25 * max(0.0, ny - 0.55))
                g = int(120 + 115 * (1 - abs(ny - 0.45)))
                b = int(215 + 35 * (1 - ny) - 95 * max(0.0, ny - 0.6))
                # Soft radial highlight
                dx, dy = nx - 0.5, ny - 0.32
                glow = math.exp(-(dx * dx + dy * dy) * 7.5)
                r = min(255, int(r + glow * 110))
                g = min(255, int(g + glow * 120))
                b = min(255, int(b + glow * 100))
                px[x, y] = (r, g, b)

        draw = ImageDraw.Draw(img, "RGBA")
        # Glossy top dome
        draw.ellipse([-60, -140, 316, 125], fill=(255, 255, 255, 92))
        # Open book silhouette
        draw.rounded_rectangle([42, 82, 126, 186], radius=12, fill=(245, 253, 255, 235), outline=(140, 230, 255, 255), width=3)
        draw.rounded_rectangle([130, 82, 214, 186], radius=12, fill=(232, 249, 255, 235), outline=(140, 230, 255, 255), width=3)
        draw.rectangle([123, 86, 133, 182], fill=(0, 170, 215, 220))
        # Tiny glossy bubbles
        for bx, by, br in [(62, 56, 14), (194, 52, 18), (206, 92, 9), (48, 198, 10), (202, 206, 13)]:
            draw.ellipse([bx - br, by - br, bx + br, by + br], fill=(220, 250, 255, 95), outline=(255, 255, 255, 190), width=2)
            draw.ellipse([bx - br // 2, by - br // 2, bx, by], fill=(255, 255, 255, 210))

    # Switch requires baseline (progressive=False), optimize=False, 4:2:0 or 4:4:4 JPEG
    img.save(DST, format="JPEG", quality=92, progressive=False, optimize=False)
    print(f"Generated baseline 256x256 icon: {DST}")


def main():
    try:
        build_with_pillow()
    except ImportError:
        if os.path.exists(DST):
            print(f"Pillow not installed; keeping existing {DST}")
            return 0
        print("Error: python3-pil (Pillow) is required to build icon.jpg", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
