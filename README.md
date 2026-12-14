<p align="center">
  <img src="PIC1.PNG" alt="Pixel art of an overgrown, abandoned construction site" width="480">
  <br>
  <sub>PIC1.PNG, the background the PSP shows when the game is selected.</sub>
</p>

<h1 align="center">BAGRR</h1>

<p align="center">
  <b>The excavator game for the Sony PSP.</b><br>
  Homebrew, written in C with the open-source PSP SDK.
</p>

---

You drive a little skid-steer loader across a muddy construction site and park it in the green zone. It is an early prototype: a title menu, one level, and a "sprite playground" screen for comparing sprite versions. *Bagr* is Czech for excavator.

## What's inside

- **A software renderer.** The PSP's graphics chip only clears the screen and swaps buffers. Ground, sprites and text are written pixel by pixel straight into VRAM.
- **Procedural ground.** At startup a seeded xorshift32 generator paints 8 sand-and-mud tiles, and every map cell gets a random tile and rotation.
- **An AI art pipeline.** Sprites start as ChatGPT pixel art on a green screen (prompts in [`prompts/`](prompts/)). [`scripts/psp_convert.py`](scripts/psp_convert.py) removes the green, shrinks the image while keeping the dark outlines, and writes a C header that gets baked into the game.

<p align="center">
  <img src="assets/raw/ssl_side.png" alt="AI-generated loader, 1024x1024, on a green background" width="128">
  &nbsp;&nbsp;➜&nbsp;&nbsp;
  <img src="assets/processed/ssl_side_32x32.png" alt="The same loader as a 32x32 in-game sprite">
</p>

## Run it

A prebuilt `EBOOT.PBP` is in the repo, so you can play without building.

1. Install [PPSSPP](https://www.ppsspp.org/), the free PSP emulator.
2. In PPSSPP's graphics settings, turn on **software rendering**. The game writes straight to VRAM, which needs the software renderer.
3. Load `EBOOT.PBP` in PPSSPP.

On a real PSP with custom firmware, copy `EBOOT.PBP` to `PSP/GAME/BAGRR/` on the Memory Stick.

| Button | What it does |
| --- | --- |
| D-pad or analog stick | Move in the menu, drive the loader |
| ✕ Cross | Select, continue |
| ○ Circle | Leave the sprite playground |
| L / R | Shovel up / down (only shows on the HUD so far) |

## Build it

You only need Docker. The [pspdev](https://github.com/pspdev/pspdev) toolchain image does the rest:

```bash
docker run --rm --platform linux/amd64 -v "$(pwd)":/src -w /src pspdev/pspdev make
```

This writes a fresh `EBOOT.PBP` to the repo root. The image is amd64 only, so `--platform linux/amd64` lets it run on Apple Silicon too.

The art tools need Python 3 and Pillow:

```bash
pip install -r requirements.txt
python3 scripts/psp_convert.py assets/raw/ssl_side.png --size 32x32 --name demo --alpha --defring --output-c
python3 scripts/dump_tiles.py   # the procedural ground tiles as PNGs
```

---

<sub>Built with [Claude Code](https://claude.com/claude-code). The design notes and plans are in [`docs/plans/`](docs/plans/), the agent notes in [`CLAUDE.md`](CLAUDE.md).</sub>
