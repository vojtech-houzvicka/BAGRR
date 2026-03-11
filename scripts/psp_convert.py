#!/usr/bin/env python3
"""
psp_convert.py — Convert AI-generated images to PSP-ready PNGs.

Usage:
    python scripts/psp_convert.py assets/raw/scene.png --size 480x272 --name bg
    python scripts/psp_convert.py assets/raw/hero.png --size 48x48 --name hero --alpha --pot
"""

import argparse
import math
import os
import sys
from collections import Counter, deque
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
    p.add_argument("--nearest", action="store_true",
                   help="Use old nearest-neighbor resize instead of smart downscale")
    p.add_argument("--palette", type=int, default=24,
                   help="Number of colors for quantization (default: 24)")
    p.add_argument("--padding", type=int, default=1,
                   help="Padding in pixels around sprite content (default: 1)")
    p.add_argument("--outline-threshold", type=int, default=70,
                   help="Luminance below this is treated as outline (0-255, default: 70)")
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


# ---------------------------------------------------------------------------
# Smart downscale pipeline: outline separation + mode-based fill downscale
# ---------------------------------------------------------------------------

def simplify_details(img, radius=5):
    """Median filter on RGB channels to smooth small details before downscale.

    Preserves edges and alpha — only smooths color noise within regions.
    """
    if img.mode != "RGBA":
        img = img.convert("RGBA")
    r, g, b, a = img.split()
    rgb = Image.merge("RGB", (r, g, b))
    rgb = rgb.filter(ImageFilter.MedianFilter(radius))
    r2, g2, b2 = rgb.split()
    return Image.merge("RGBA", (r2, g2, b2, a))


def quantize_colors(img, n_colors=24):
    """Reduce image to n_colors using median cut, preserving alpha channel."""
    if img.mode != "RGBA":
        img = img.convert("RGBA")
    r, g, b, a = img.split()
    rgb = Image.merge("RGB", (r, g, b))
    quantized = rgb.quantize(colors=n_colors)
    rgb_result = quantized.convert("RGB")
    return Image.merge("RGBA", (*rgb_result.split(), a))


def detect_outline_color(img, dark_threshold=70):
    """Find the most common dark color in the image (the outline color)."""
    pixels = img.load()
    w, h = img.size
    darks = Counter()
    for y in range(h):
        for x in range(w):
            p = pixels[x, y]
            if p[3] > 128:
                lum = int(p[0] * 0.299 + p[1] * 0.587 + p[2] * 0.114)
                if lum < dark_threshold:
                    darks[p[:3]] += 1
    if darks:
        return darks.most_common(1)[0][0]
    return (0, 0, 0)


def separate_outlines(img, dark_threshold=70):
    """Split image into fill regions and outline mask.

    Returns (fills, outline_mask):
    - fills: RGBA image with outline pixels made transparent
    - outline_mask: L image, 255 where outlines are
    """
    if img.mode != "RGBA":
        img = img.convert("RGBA")
    pixels = img.load()
    w, h = img.size

    outline_mask = Image.new("L", (w, h), 0)
    fills = img.copy()
    omask = outline_mask.load()
    fpix = fills.load()

    for y in range(h):
        for x in range(w):
            p = pixels[x, y]
            if p[3] > 128:
                lum = int(p[0] * 0.299 + p[1] * 0.587 + p[2] * 0.114)
                if lum < dark_threshold:
                    omask[x, y] = 255
                    fpix[x, y] = (0, 0, 0, 0)  # remove from fills

    return fills, outline_mask


def mode_downscale(img, target_w, target_h):
    """Downscale by picking the most frequent color in each source block.

    Only considers opaque pixels. If <30% of a block is opaque, outputs
    transparent. This is used for fill regions (outlines already removed).
    """
    src_w, src_h = img.size
    src = img.load()

    result = Image.new("RGBA", (target_w, target_h), (0, 0, 0, 0))
    dst = result.load()

    for oy in range(target_h):
        for ox in range(target_w):
            sx0 = int(ox * src_w / target_w)
            sx1 = max(sx0 + 1, int((ox + 1) * src_w / target_w))
            sy0 = int(oy * src_h / target_h)
            sy1 = max(sy0 + 1, int((oy + 1) * src_h / target_h))
            sx1 = min(sx1, src_w)
            sy1 = min(sy1, src_h)

            colors = Counter()
            opaque_count = 0
            block_size = (sx1 - sx0) * (sy1 - sy0)

            for sy in range(sy0, sy1):
                for sx in range(sx0, sx1):
                    pixel = src[sx, sy]
                    if pixel[3] > 128:
                        opaque_count += 1
                        colors[pixel[:3]] += 1

            if opaque_count < block_size * 0.3:
                continue

            if colors:
                best_color = colors.most_common(1)[0][0]
                dst[ox, oy] = best_color + (255,)

    return result


def downscale_outline_mask(mask, target_w, target_h, threshold=0.12):
    """Downscale outline mask with aggressive preservation.

    A block becomes an outline pixel if >= threshold fraction of source
    pixels in that block are outline. Lower threshold = more outline
    preservation (thicker outlines in output).
    """
    src_w, src_h = mask.size
    src = mask.load()
    result = Image.new("L", (target_w, target_h), 0)
    dst = result.load()

    for oy in range(target_h):
        for ox in range(target_w):
            sx0 = int(ox * src_w / target_w)
            sx1 = max(sx0 + 1, int((ox + 1) * src_w / target_w))
            sy0 = int(oy * src_h / target_h)
            sy1 = max(sy0 + 1, int((oy + 1) * src_h / target_h))
            sx1 = min(sx1, src_w)
            sy1 = min(sy1, src_h)

            outline_px = 0
            total = (sx1 - sx0) * (sy1 - sy0)

            for sy in range(sy0, sy1):
                for sx in range(sx0, sx1):
                    if src[sx, sy] > 128:
                        outline_px += 1

            if total > 0 and outline_px / total >= threshold:
                dst[ox, oy] = 255

    return result


def composite_outlines(fills_small, outline_mask_small, outline_color):
    """Stamp outline pixels on top of downscaled fills."""
    result = fills_small.copy()
    rpix = result.load()
    omask = outline_mask_small.load()
    w, h = result.size
    oc = outline_color + (255,)

    for y in range(h):
        for x in range(w):
            if omask[x, y] > 128:
                rpix[x, y] = oc

    return result


def boost_contrast(img):
    """Stretch contrast of opaque pixels to help features survive downscale."""
    if img.mode != "RGBA":
        img = img.convert("RGBA")
    pixels = img.load()
    w, h = img.size

    lum_values = []
    for y in range(h):
        for x in range(w):
            p = pixels[x, y]
            if p[3] > 128:
                lum = int(p[0] * 0.299 + p[1] * 0.587 + p[2] * 0.114)
                lum_values.append(lum)

    if len(lum_values) < 10:
        return img

    lum_values.sort()
    lo = lum_values[int(len(lum_values) * 0.05)]
    hi = lum_values[int(len(lum_values) * 0.95)]
    if hi <= lo:
        return img

    img = img.copy()
    pixels = img.load()
    spread = hi - lo
    for y in range(h):
        for x in range(w):
            p = pixels[x, y]
            if p[3] > 128:
                r = max(0, min(255, int((p[0] - lo) * 255 / spread)))
                g = max(0, min(255, int((p[1] - lo) * 255 / spread)))
                b = max(0, min(255, int((p[2] - lo) * 255 / spread)))
                pixels[x, y] = (r, g, b, p[3])

    return img


# ---------------------------------------------------------------------------
# Layout helpers
# ---------------------------------------------------------------------------

def crop_and_resize(img, target_w, target_h):
    """Center-crop to target aspect ratio, then nearest-neighbor resize."""
    src_w, src_h = img.size
    target_ratio = target_w / target_h
    src_ratio = src_w / src_h

    if src_ratio > target_ratio:
        new_w = int(src_h * target_ratio)
        offset_x = (src_w - new_w) // 2
        img = img.crop((offset_x, 0, offset_x + new_w, src_h))
    elif src_ratio < target_ratio:
        new_h = int(src_w / target_ratio)
        offset_y = (src_h - new_h) // 2
        img = img.crop((0, offset_y, src_w, offset_y + new_h))

    return img.resize((target_w, target_h), resample=Image.NEAREST)


def crop_to_content(img):
    """Crop image to its non-transparent content bounding box."""
    bbox = img.getbbox()
    if bbox is None:
        return img
    return img.crop(bbox)


def fit_to_canvas(img, target_w, target_h, padding=1, use_nearest=False,
                  n_colors=24, outline_threshold=70):
    """Scale content to fit (target - 2*padding) then center on target canvas.

    Smart mode (default):
        1. Crop to content bounding box
        2. Median filter to smooth away noisy detail
        3. Boost contrast for better feature survival
        4. Separate outlines from fill regions
        5. Quantize fill colors aggressively
        6. Mode-based downscale of fills (most frequent color per block)
        7. Outline mask downscale with aggressive preservation
        8. Composite outlines back onto fills
        9. Final palette snap on the small result
        10. Center on transparent canvas

    Nearest mode (--nearest):
        Original behavior — crop, nearest-neighbor resize, center.
    """
    img = crop_to_content(img)

    inner_w = target_w - 2 * padding
    inner_h = target_h - 2 * padding

    src_w, src_h = img.size
    scale = min(inner_w / src_w, inner_h / src_h)
    new_w = max(1, int(src_w * scale))
    new_h = max(1, int(src_h * scale))

    if use_nearest:
        scaled = img.resize((new_w, new_h), resample=Image.NEAREST)
    else:
        print(f"  Smart downscale: {src_w}x{src_h} -> {new_w}x{new_h}")

        # 1. Median filter — smooth small details, preserve edges
        print(f"  Median simplify...")
        img = simplify_details(img, radius=5)

        # 2. Boost contrast
        print(f"  Contrast boost...")
        img = boost_contrast(img)

        # 3. Separate outlines from fills
        print(f"  Outline separation (threshold={outline_threshold})...")
        outline_color = detect_outline_color(img, outline_threshold)
        fills, outline_mask = separate_outlines(img, outline_threshold)

        # 4. Quantize fill colors
        print(f"  Quantize fills to {n_colors} colors...")
        fills = quantize_colors(fills, n_colors=n_colors)

        # 5. Mode-based downscale of fills
        print(f"  Mode downscale fills...")
        fills_small = mode_downscale(fills, new_w, new_h)

        # 6. Downscale outline mask with preservation
        print(f"  Downscale outlines (preserved)...")
        outline_small = downscale_outline_mask(outline_mask, new_w, new_h)

        # 7. Composite outlines onto fills
        print(f"  Composite (outline color: #{outline_color[0]:02x}{outline_color[1]:02x}{outline_color[2]:02x})...")
        scaled = composite_outlines(fills_small, outline_small, outline_color)

        # 8. Final tight palette
        final_colors = min(12, n_colors)
        print(f"  Final palette snap to {final_colors} colors...")
        scaled = quantize_colors(scaled, n_colors=final_colors)

    canvas = Image.new("RGBA", (target_w, target_h), (0, 0, 0, 0))
    offset_x = (target_w - new_w) // 2
    offset_y = (target_h - new_h) // 2
    canvas.paste(scaled, (offset_x, offset_y))

    return canvas


def pad_to_pot(img):
    """Pad image canvas to next power-of-two dimensions (top-left origin)."""
    w, h = img.size
    pot_w = next_power_of_two(w)
    pot_h = next_power_of_two(h)
    if pot_w == w and pot_h == h:
        return img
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
        img = fit_to_canvas(img, width, height,
                            padding=args.padding,
                            use_nearest=args.nearest,
                            n_colors=args.palette,
                            outline_threshold=args.outline_threshold)
    else:
        img = crop_and_resize(img, width, height)

    if args.pot:
        img = pad_to_pot(img)

    if not args.alpha:
        bg = Image.new("RGB", img.size, (255, 255, 255))
        bg.paste(img, mask=img.split()[3] if img.mode == "RGBA" else None)
        img = bg

    img.save(out)
    print(f"Saved: {out}  ({img.size[0]}x{img.size[1]})")

    if args.output_c:
        write_c_header(img, args.name, out)
