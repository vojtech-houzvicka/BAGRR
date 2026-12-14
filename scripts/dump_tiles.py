#!/usr/bin/env python3
"""
dump_tiles.py — Dump the 8 procedural ground tiles as PNGs.

Uses the same xorshift32 PRNG and generation logic as tilemap.c
so the output matches exactly what the PSP renders.

Usage:
    python scripts/dump_tiles.py [--seed 0xBAD00DAD] [--scale 8]
"""

import argparse
import os
from PIL import Image


TILE_SIZE = 16
NUM_GROUND_TILES = 8

SAND_R = 0xC4
SAND_G = 0x94
SAND_B = 0x64


class Xorshift32:
    def __init__(self, seed):
        self.state = seed if seed else 0xDEADBEEF
        # Ensure unsigned 32-bit
        self.state &= 0xFFFFFFFF

    def next(self):
        s = self.state
        s ^= (s << 13) & 0xFFFFFFFF
        s ^= (s >> 17)
        s ^= (s << 5) & 0xFFFFFFFF
        self.state = s & 0xFFFFFFFF
        return self.state


def clamp(v, lo, hi):
    return max(lo, min(hi, v))


def signed_nibble(val):
    """Extract low nibble as signed -7..+8 (matches C: (int)(x & 0xF) - 7)"""
    return (val & 0xF) - 7


def generate_tiles(seed):
    rng = Xorshift32(seed)
    tiles = []

    for t in range(NUM_GROUND_TILES):
        img = Image.new("RGB", (TILE_SIZE, TILE_SIZE))
        pixels = img.load()

        # Per-tile color bias
        v = rng.next()
        bias_r = signed_nibble(v)
        v = rng.next()
        bias_g = signed_nibble(v)
        v = rng.next()
        bias_b = signed_nibble(v)
        v = rng.next()
        roughness = 8 + (v & 0xF)

        # Personality
        personality = rng.next()
        has_mud_patch = (personality & 0x3) == 0
        has_track_line = (personality & 0xC) == 0

        # Mud patch center
        mud_cx = (rng.next() % 12) + 2
        mud_cy = (rng.next() % 12) + 2
        mud_r = 3 + (rng.next() & 1)

        # Track line y
        track_y = (rng.next() % 14) + 1

        for y in range(TILE_SIZE):
            for x in range(TILE_SIZE):
                # Base noise
                v = rng.next()
                # int(/) truncates toward zero like C; // would floor
                noise = int((int(v & 0x3F) - 32) * roughness / 16)

                r = SAND_R + bias_r + noise
                g = SAND_G + bias_g + noise
                b = SAND_B + bias_b + noise

                # Pebble / light speck
                roll = rng.next()
                if (roll & 0xFF) < 12:
                    r -= 35; g -= 25; b -= 15
                elif (roll & 0xFF) < 20:
                    r += 25; g += 20; b += 15

                # Mud patch
                if has_mud_patch:
                    dx = x - mud_cx
                    dy = y - mud_cy
                    if dx * dx + dy * dy < mud_r * mud_r:
                        r -= 30; g -= 20; b -= 10
                        if (rng.next() & 0xFF) < 15:
                            r += 15; g += 10; b += 5

                # Track line
                if has_track_line and (y == track_y or y == track_y + 1):
                    r -= 15; g -= 10; b -= 8

                pixels[x, y] = (clamp(r, 0, 255), clamp(g, 0, 255), clamp(b, 0, 255))

        tiles.append(img)

    return tiles


def main():
    p = argparse.ArgumentParser(description="Dump procedural ground tiles as PNGs")
    p.add_argument("--seed", default="0xBAD00DAD", help="PRNG seed (default: 0xBAD00DAD)")
    p.add_argument("--scale", type=int, default=8, help="Upscale factor for preview (default: 8)")
    args = p.parse_args()

    seed = int(args.seed, 0)
    tiles = generate_tiles(seed)

    os.makedirs("assets/processed/tiles", exist_ok=True)

    for i, tile in enumerate(tiles):
        # Save at native 16x16
        native_path = f"assets/processed/tiles/ground_{i}.png"
        tile.save(native_path)

        # Save scaled preview
        scaled = tile.resize((TILE_SIZE * args.scale, TILE_SIZE * args.scale), Image.NEAREST)
        preview_path = f"assets/processed/tiles/ground_{i}_{args.scale}x.png"
        scaled.save(preview_path)

        print(f"Tile {i}: {native_path}  (preview: {preview_path})")

    # Also generate a grid showing all 8 tiles side by side
    gap = 2
    grid_w = NUM_GROUND_TILES * TILE_SIZE * args.scale + (NUM_GROUND_TILES - 1) * gap
    grid_h = TILE_SIZE * args.scale
    grid = Image.new("RGB", (grid_w, grid_h), (40, 40, 40))
    for i, tile in enumerate(tiles):
        scaled = tile.resize((TILE_SIZE * args.scale, TILE_SIZE * args.scale), Image.NEAREST)
        x = i * (TILE_SIZE * args.scale + gap)
        grid.paste(scaled, (x, 0))
    grid_path = "assets/processed/tiles/ground_all.png"
    grid.save(grid_path)
    print(f"Grid:   {grid_path}")


if __name__ == "__main__":
    main()
