# Art Pipeline Design — 2026-03-11

## Goal

A reusable AI-assisted pipeline for generating PSP-ready pixel art assets.
Generate in ChatGPT (browser), download, run one command to get a PSP-ready PNG.

## Repository Structure

```
prompts/
  psp-scene.md       ← ChatGPT prompt template for scenes/backgrounds
  psp-icon.md        ← (future) portrait/icon prompt
  psp-sprite.md      ← (future) character sprite prompt
assets/
  raw/               ← downloaded AI images, version controlled, freeform names
  processed/         ← script outputs, named <name>_<W>x<H>.png
scripts/
  psp_convert.py     ← image processor
.claude/commands/
  psp-convert.md     ← /psp-convert slash command
```

## Prompt Template (`prompts/psp-scene.md`)

Variables declared at the top as a fill-in block the user edits before pasting into ChatGPT:

```
DIMENSIONS: 480x272
DESCRIPTION: <what should be in the scene>
VIEW: <e.g. panoramic side-view> (optional)
PALETTE: <e.g. muted earth tones, neon accents> (optional)
```

ChatGPT instructions:
- Output at **1792×1024** (widest 16:9 tier ChatGPT supports)
- Solid **#00FF00** green background for transparent areas
- Pixel art style: no antialiasing, no gradients, hard pixel edges
- Subject fills the frame naturally

## Python Script (`scripts/psp_convert.py`)

### Usage

```bash
python scripts/psp_convert.py assets/raw/my-image.png \
  --size 480x272 \
  --name bg \
  [--alpha]   # keep transparency (sprites); default strips it (backgrounds)
  [--pot]     # pad to next power-of-two (for in-game textures)
```

### Processing Steps

1. Remove #00FF00 → alpha channel
2. Center-crop to match target aspect ratio
3. Nearest-neighbor resize to exact target dimensions
4. Optional: pad canvas to next power-of-two (16→16, 48→64, 100→128, etc.)
5. Save to `assets/processed/<name>_<W>x<H>.png`

### Output Naming

`assets/processed/<name>_<W>x<H>.png`

Examples:
- `assets/processed/bg_480x272.png`
- `assets/processed/icon_144x80.png`
- `assets/processed/hero_64x64.png` (with --pot, padded to 64x64 if sprite was 48x48)

## Slash Command (`.claude/commands/psp-convert.md`)

Name: `/psp-convert`

Thin wrapper — describe what you want converted, the agent resolves args and runs `scripts/psp_convert.py`.

## Workflow

1. Edit variables at top of `prompts/psp-scene.md`
2. Paste prompt into ChatGPT, generate image
3. Download image to `assets/raw/`
4. In Claude Code: `/psp-convert` (describe what to convert and target size)
5. Find PSP-ready PNG in `assets/processed/`

## Dependencies

- Python 3
- Pillow (`pip install Pillow`)
