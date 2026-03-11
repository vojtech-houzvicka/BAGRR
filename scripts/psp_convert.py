#!/usr/bin/env python3
"""
psp_convert.py — Convert AI-generated images to PSP-ready PNGs.

Usage:
    python scripts/psp_convert.py assets/raw/scene.png --size 480x272 --name bg
    python scripts/psp_convert.py assets/raw/hero.png --size 32x32 --name hero --alpha --pot
"""

import argparse
import math
import os
import sys
from collections import deque
from PIL import Image, ImageFilter


GREEN_THRESHOLD = 60  # how far a pixel can deviate from pure #00FF00 and still be background


def parse_args():
    p = argparse.ArgumentParser(description="Convert AI image to PSP-ready PNG")
    p.add_argument("input", help="Path to raw input image")
    p.add_argument("--size", required=True, help="Target size as WxH, e.g. 480x272")
    p.add_argument("--name", required=True, help="Output name stem, e.g. 'bg' → bg_480x272.png")
    p.add_argument("--alpha", action="store_true", help="Keep alpha channel (for sprites)")
    p.add_argument("--pot", action="store_true", help="Pad canvas to next power-of-two")
    p.add_argument("--output-c", action="store_true",
                   help="Also write a C header with pixel data as ABGR uint32 array")
    p.add_argument("--defring", action="store_true",
                   help="Erode alpha by 1px after green removal to clean up edge fringing")
    return p.parse_args()


def parse_size(size_str):
    parts = size_str.lower().split("x")
    if len(parts) != 2:
        print(f"Error: --size must be WxH, got '{size_str}'")
        sys.exit(1)
    try:
        return int(parts[0]), int(parts[1])
    except ValueError:
        print(f"Error: --size values must be integers, got '{size_str}'")
        sys.exit(1)


def next_power_of_two(n):
    if n <= 0:
        return 1
    return 2 ** math.ceil(math.log2(n))


def output_path(name, width, height):
    os.makedirs("assets/processed", exist_ok=True)
    return f"assets/processed/{name}_{width}x{height}.png"


def _is_green(r, g, b):
    return g > 200 and r < g - GREEN_THRESHOLD and b < g - GREEN_THRESHOLD


def remove_green(img):
    """Flood-fill from image edges to remove the #00FF00 background.

    Only removes pixels that are connected to the outer border, so any
    green-ish content inside the sprite is preserved.
    """
    img = img.convert("RGBA")
    pixels = img.load()
    w, h = img.size
    visited = [[False] * h for _ in range(w)]
    queue = deque()

    # Seed from every edge pixel that looks green
    for x in range(w):
        for y in (0, h - 1):
            if not visited[x][y] and _is_green(*pixels[x, y][:3]):
                visited[x][y] = True
                queue.append((x, y))
    for y in range(h):
        for x in (0, w - 1):
            if not visited[x][y] and _is_green(*pixels[x, y][:3]):
                visited[x][y] = True
                queue.append((x, y))

    while queue:
        x, y = queue.popleft()
        pixels[x, y] = (0, 0, 0, 0)
        for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < w and 0 <= ny < h and not visited[nx][ny]:
                if _is_green(*pixels[nx, ny][:3]):
                    visited[nx][ny] = True
                    queue.append((nx, ny))

    return img


def defring(img):
    """Erode alpha channel by 1px to remove residual green fringing at edges."""
    r, g, b, a = img.split()
    # MinFilter shrinks bright (opaque) regions → eats 1px of fringe
    a = a.filter(ImageFilter.MinFilter(3))
    return Image.merge("RGBA", (r, g, b, a))


def crop_and_resize(img, target_w, target_h):
    """Center-crop to target aspect ratio, then nearest-neighbor resize."""
    src_w, src_h = img.size
    target_ratio = target_w / target_h
    src_ratio = src_w / src_h

    if src_ratio > target_ratio:
        # Source is wider — crop sides
        new_w = int(src_h * target_ratio)
        offset_x = (src_w - new_w) // 2
        img = img.crop((offset_x, 0, offset_x + new_w, src_h))
    elif src_ratio < target_ratio:
        # Source is taller — crop top/bottom
        new_h = int(src_w / target_ratio)
        offset_y = (src_h - new_h) // 2
        img = img.crop((0, offset_y, src_w, offset_y + new_h))

    return img.resize((target_w, target_h), resample=Image.NEAREST)


def crop_to_content(img):
    """Crop image to its non-transparent content bounding box."""
    bbox = img.getbbox()
    if bbox is None:
        return img  # fully transparent — return as-is
    return img.crop(bbox)


def fit_to_canvas(img, target_w, target_h, padding=1):
    """Scale content to fit (target - 2*padding) then center on target canvas.

    1. Crop to content bounding box
    2. Scale to fill inner area (preserving aspect ratio, nearest-neighbor)
    3. Center on transparent canvas of target dimensions
    """
    img = crop_to_content(img)

    inner_w = target_w - 2 * padding
    inner_h = target_h - 2 * padding

    src_w, src_h = img.size
    scale = min(inner_w / src_w, inner_h / src_h)
    new_w = max(1, int(src_w * scale))
    new_h = max(1, int(src_h * scale))

    img = img.resize((new_w, new_h), resample=Image.NEAREST)

    canvas = Image.new("RGBA", (target_w, target_h), (0, 0, 0, 0))
    offset_x = (target_w - new_w) // 2
    offset_y = (target_h - new_h) // 2
    canvas.paste(img, (offset_x, offset_y))

    return canvas


def pad_to_pot(img):
    """Pad image canvas to next power-of-two dimensions (top-left origin)."""
    w, h = img.size
    pot_w = next_power_of_two(w)
    pot_h = next_power_of_two(h)
    if pot_w == w and pot_h == h:
        return img  # already PoT
    canvas = Image.new("RGBA", (pot_w, pot_h), (0, 0, 0, 0))
    canvas.paste(img, (0, 0))
    return canvas


def write_c_header(img, name, out_png_path):
    """Write a C header with sprite pixel data in PSP ABGR format."""
    img = img.convert("RGBA")
    w, h = img.size
    pixels = list(img.getdata())

    array_name = name + "_sprite"
    define_w = (name + "_sprite_w").upper()
    define_h = (name + "_sprite_h").upper()

    header_path = out_png_path.replace(".png", ".h")

    values = []
    for r, g, b, a in pixels:
        if a == 0:
            values.append("0x00000000")
        else:
            abgr = (a << 24) | (b << 16) | (g << 8) | r
            values.append(f"0x{abgr:08X}u")

    lines = [
        f"/* {header_path} — auto-generated by psp_convert.py, do not edit */",
        "#pragma once",
        f"#define {define_w} {w}",
        f"#define {define_h} {h}",
        f"static const unsigned int {array_name}[{w} * {h}] = {{",
    ]

    # 8 values per row for readability
    for i in range(0, len(values), 8):
        chunk = values[i:i+8]
        lines.append("    " + ", ".join(chunk) + ",")

    lines.append("};")

    with open(header_path, "w") as f:
        f.write("\n".join(lines) + "\n")

    print(f"C header: {header_path}  ({w}x{h}, {len(pixels)} pixels)")


if __name__ == "__main__":
    args = parse_args()
    width, height = parse_size(args.size)
    out = output_path(args.name, width, height)
    print(f"Input:  {args.input}")
    print(f"Target: {width}x{height}")
    print(f"Output: {out}")
    print(f"Alpha:  {args.alpha}  PoT: {args.pot}")

    img = Image.open(args.input)
    img = remove_green(img)
    if args.defring:
        img = defring(img)

    if args.alpha:
        # Sprites: crop to content, scale to fit with 1px padding, center on canvas
        img = fit_to_canvas(img, width, height)
    else:
        # Backgrounds: center-crop to aspect ratio and resize
        img = crop_and_resize(img, width, height)

    if args.pot:
        img = pad_to_pot(img)

    if not args.alpha:
        # Flatten alpha onto white background for non-sprite assets
        bg = Image.new("RGB", img.size, (255, 255, 255))
        bg.paste(img, mask=img.split()[3] if img.mode == "RGBA" else None)
        img = bg

    img.save(out)
    print(f"Saved: {out}  ({img.size[0]}x{img.size[1]})")

    if args.output_c:
        write_c_header(img, args.name, out)
