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
from PIL import Image


GREEN = (0, 255, 0)
GREEN_THRESHOLD = 30  # tolerance for near-green pixels


def parse_args():
    p = argparse.ArgumentParser(description="Convert AI image to PSP-ready PNG")
    p.add_argument("input", help="Path to raw input image")
    p.add_argument("--size", required=True, help="Target size as WxH, e.g. 480x272")
    p.add_argument("--name", required=True, help="Output name stem, e.g. 'bg' → bg_480x272.png")
    p.add_argument("--alpha", action="store_true", help="Keep alpha channel (for sprites)")
    p.add_argument("--pot", action="store_true", help="Pad canvas to next power-of-two")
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


def remove_green(img):
    """Replace #00FF00 (and near-green) pixels with transparency."""
    img = img.convert("RGBA")
    pixels = img.load()
    w, h = img.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = pixels[x, y]
            if (g > 200
                    and r < g - GREEN_THRESHOLD
                    and b < g - GREEN_THRESHOLD):
                pixels[x, y] = (0, 0, 0, 0)
    return img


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
