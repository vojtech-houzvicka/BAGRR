# Art Pipeline Implementation Plan

> **For Claude:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Build a reusable pipeline: ChatGPT prompt template → downloaded raw image → `psp_convert.py` → PSP-ready PNG, wired together with a `/psp-convert` Claude slash command.

**Architecture:** Three pieces — a parameterized ChatGPT prompt template stored in `prompts/`, a Python script in `scripts/` that removes green background, center-crops, nearest-neighbor resizes, and optionally pads to power-of-two, and a Claude slash command in `.claude/commands/` that wraps the script.

**Tech Stack:** Python 3, Pillow

---

### Task 1: Directory scaffolding + .gitkeep files

**Files:**
- Create: `prompts/.gitkeep`
- Create: `assets/raw/.gitkeep`
- Create: `assets/processed/.gitkeep`

**Step 1: Create directories and gitkeep files**

```bash
mkdir -p prompts assets/raw assets/processed
touch prompts/.gitkeep assets/raw/.gitkeep assets/processed/.gitkeep
```

**Step 2: Add to .gitignore so raw/processed PNGs aren't ignored**

Open `.gitignore` (if it exists) and verify `assets/` is NOT listed. If it is, remove that line.

**Step 3: Commit**

```bash
git add prompts/.gitkeep assets/raw/.gitkeep assets/processed/.gitkeep
git commit -m "chore: scaffold prompts/ and assets/ directories"
```

---

### Task 2: ChatGPT prompt template

**Files:**
- Create: `prompts/psp-scene.md`

**Step 1: Write the prompt template**

Create `prompts/psp-scene.md` with this exact content:

```markdown
# PSP Scene Prompt — ChatGPT

Fill in the variables below, then paste the full prompt (everything under "PROMPT") into ChatGPT.
Set image output to **Landscape (1792×1024)** in ChatGPT settings before generating.

---

## Variables

DIMENSIONS: 480x272
DESCRIPTION: <what should be on the image>
VIEW: panoramic side-view  ← optional, delete line if not needed
PALETTE: muted earth tones, neon accents  ← optional, delete line if not needed

---

## PROMPT

Generate a pixel art image with these exact technical constraints:

- Output size: 1792×1024 pixels
- Style: retro pixel art, 16-bit arcade aesthetic
- Pixels: hard-edged, no anti-aliasing, no gradients, no blur, no smooth transitions
- Background: any area without subject content must be solid pure #00FF00 green (hex: 00FF00)
- The subject should fill the frame naturally

Scene description: [paste DESCRIPTION here]
View type: [paste VIEW here, or delete this line]
Color palette: [paste PALETTE here, or delete this line]

Do not add any watermarks, signatures, or text overlays.
Do not use soft lighting or lens effects.
Every pixel must be a deliberate solid color — no dithering unless explicitly part of the pixel art style.
```

**Step 2: Commit**

```bash
git add prompts/psp-scene.md
git commit -m "feat: add ChatGPT PSP scene prompt template"
```

---

### Task 3: Python script — argument parsing + output path logic

**Files:**
- Create: `scripts/psp_convert.py`

**Step 1: Write the script skeleton with argument parsing**

```python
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


if __name__ == "__main__":
    args = parse_args()
    width, height = parse_size(args.size)
    out = output_path(args.name, width, height)
    print(f"Input:  {args.input}")
    print(f"Target: {width}x{height}")
    print(f"Output: {out}")
    print(f"Alpha:  {args.alpha}  PoT: {args.pot}")
    print("(processing not yet implemented)")
```

**Step 2: Verify it runs without error**

```bash
python scripts/psp_convert.py assets/raw/.gitkeep --size 480x272 --name test
```

Expected output (last line):
```
(processing not yet implemented)
```

**Step 3: Commit**

```bash
git add scripts/psp_convert.py
git commit -m "feat: psp_convert.py skeleton with arg parsing"
```

---

### Task 4: Green background removal

**Files:**
- Modify: `scripts/psp_convert.py`

**Step 1: Add the green removal function after `next_power_of_two`**

```python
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
```

**Step 2: Wire it into `__main__`** — replace the `print("(processing not yet implemented)")` line:

```python
    img = Image.open(args.input)
    img = remove_green(img)
    img.save(out)
    print("Done.")
```

**Step 3: Test manually**

Download any green-background image to `assets/raw/test-green.png`, then run:

```bash
python scripts/psp_convert.py assets/raw/test-green.png --size 480x272 --name test --alpha
```

Open `assets/processed/test_480x272.png` in any image viewer and confirm green areas are transparent.

**Step 4: Commit**

```bash
git add scripts/psp_convert.py
git commit -m "feat: psp_convert — green screen removal"
```

---

### Task 5: Center-crop to aspect ratio + nearest-neighbor resize

**Files:**
- Modify: `scripts/psp_convert.py`

**Step 1: Add crop + resize function after `remove_green`**

```python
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
```

**Step 2: Wire it into `__main__`** — update the processing block:

```python
    img = Image.open(args.input)
    img = remove_green(img)
    img = crop_and_resize(img, width, height)
    img.save(out)
    print("Done.")
```

**Step 3: Test manually**

Run with a real image and confirm the output dimensions:

```bash
python scripts/psp_convert.py assets/raw/test-green.png --size 480x272 --name test
python -c "from PIL import Image; img=Image.open('assets/processed/test_480x272.png'); print(img.size)"
```

Expected: `(480, 272)`

**Step 4: Commit**

```bash
git add scripts/psp_convert.py
git commit -m "feat: psp_convert — center-crop + nearest-neighbor resize"
```

---

### Task 6: Power-of-two padding + alpha strip

**Files:**
- Modify: `scripts/psp_convert.py`

**Step 1: Add PoT padding function after `crop_and_resize`**

```python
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
```

**Step 2: Wire `--pot` and `--alpha` into `__main__`**

```python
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
```

**Step 3: Test PoT padding**

```bash
python scripts/psp_convert.py assets/raw/test-green.png --size 48x48 --name sprite --alpha --pot
python -c "from PIL import Image; img=Image.open('assets/processed/sprite_48x48.png'); print(img.size)"
```

Expected: `(64, 64)` (next PoT above 48)

**Step 4: Commit**

```bash
git add scripts/psp_convert.py
git commit -m "feat: psp_convert — power-of-two padding + alpha strip"
```

---

### Task 7: `/psp-convert` Claude slash command

**Files:**
- Create: `.claude/commands/psp-convert.md`

**Step 1: Create the commands directory and file**

```bash
mkdir -p .claude/commands
```

Create `.claude/commands/psp-convert.md`:

```markdown
Convert a raw AI-generated image in `assets/raw/` to a PSP-ready PNG using `scripts/psp_convert.py`.

The user will describe what they want to convert. You should:

1. List the files in `assets/raw/` to find the right input image.
2. Confirm the target `--size` (WxH) and `--name` with the user if not obvious from context.
3. Run the script:
   ```
   python scripts/psp_convert.py assets/raw/<file> --size <W>x<H> --name <name> [--alpha] [--pot]
   ```
   - Use `--alpha` for sprites (transparent background needed)
   - Use `--pot` for in-game textures (PSP hardware requires power-of-two)
   - Omit both for flat backgrounds (ICON0, PIC1, etc.)
4. Confirm the output path and size to the user.

$ARGUMENTS
```

**Step 2: Test the slash command**

In a Claude Code session, type `/psp-convert` and describe what you want to convert. Verify it runs `psp_convert.py` correctly.

**Step 3: Commit**

```bash
git add .claude/commands/psp-convert.md
git commit -m "feat: /psp-convert Claude slash command"
```

---

### Task 8: Add Pillow to requirements + update CLAUDE.md

**Files:**
- Create: `requirements.txt`
- Modify: `CLAUDE.md`

**Step 1: Create requirements.txt**

```
Pillow>=10.0.0
```

**Step 2: Update CLAUDE.md**

Add a new section after the build section:

```markdown
## Art Pipeline

Generate pixel art assets using ChatGPT with the prompt template in `prompts/psp-scene.md`.
Download images to `assets/raw/`, then process:

```bash
python scripts/psp_convert.py assets/raw/<file>.png --size <W>x<H> --name <name>
# or from Claude Code:
/psp-convert
```

Output lands in `assets/processed/<name>_<W>x<H>.png`.

**Flags:** `--alpha` (keep transparency for sprites) · `--pot` (power-of-two pad for in-game textures)

**Dependency:** `pip install Pillow`
```

**Step 3: Commit**

```bash
git add requirements.txt CLAUDE.md
git commit -m "docs: add Pillow requirement + art pipeline docs to CLAUDE.md"
```

---

## Done

Full pipeline is live:
1. Edit `prompts/psp-scene.md`, paste into ChatGPT, download image to `assets/raw/`
2. Run `/psp-convert` in Claude Code (or call `psp_convert.py` directly)
3. Use the PNG from `assets/processed/`
