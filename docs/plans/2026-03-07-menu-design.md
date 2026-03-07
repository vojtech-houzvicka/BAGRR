# BAGRR — Menu Screen Design

**Date:** 2026-03-07
**Status:** Approved

---

## Overview

First playable milestone: a title screen menu for BAGRR — The Excavator Game.
Renders on PSP 3000 (480×272) using the PSP GU with a hardcoded 8×8 bitmap font
written directly to the framebuffer for crispy 1:1 pixel text.

---

## Project Structure

```
BAGRR/
├── src/
│   ├── engine/
│   │   ├── gu.c / gu.h        — GU init, frame lifecycle, screen clear
│   │   ├── font.c / font.h    — bitmap font renderer (hardcoded 8×8 bitmask array)
│   │   └── input.c / input.h  — input abstraction (INPUT_UP/DOWN/CONFIRM/BACK)
│   └── game/
│       ├── states.h           — game state enum (MENU, PLAYING, EXIT)
│       └── menu.c / menu.h    — menu logic + rendering
├── main.c                     — entry point, game loop, state machine
├── Makefile
├── CLAUDE.md
├── AGENT.md
└── docs/
    └── plans/
```

---

## Rendering Architecture

- **GU** manages frame lifecycle: init → clear → swap buffers → vsync (double-buffered, no tearing)
- **Font renderer** writes pixels directly to VRAM — bypasses GU draw calls for text, gives true 1:1 crispy pixels
- **Font format:** 96 ASCII printable chars (32–127), each stored as 8 bytes (8×8 bitmask, 1 bit per pixel)
- **Scale factor:** integer-only (1×, 2×, 3×) — pixel-perfect at any size, no filtering
- **Color format:** ABGR 32-bit (PSP native)

---

## Input Abstraction

`input.c` maps raw PSP input to logical actions. Game code never touches raw PSP values.

| Action         | D-pad            | Analog stick              |
|----------------|------------------|---------------------------|
| `INPUT_UP`     | PSP_CTRL_UP      | Ly < 128 - deadzone (40) |
| `INPUT_DOWN`   | PSP_CTRL_DOWN    | Ly > 128 + deadzone (40) |
| `INPUT_CONFIRM`| PSP_CTRL_CROSS   | —                         |
| `INPUT_BACK`   | PSP_CTRL_CIRCLE  | —                         |

---

## Menu Screen Layout

```
[480×272, black background]

         BAGRR           <- 3× scaled white pixel font, centered
    THE EXCAVATOR GAME   <- 1× scaled grey, centered, below title

    > NEW GAME           <- cursor `>` marks selection
      EXIT
```

- D-pad or analog stick UP/DOWN moves cursor
- X confirms selection
- **NEW GAME** → transitions to `STATE_PLAYING` (stub for this milestone)
- **EXIT** → calls `sceKernelExitGame()`

---

## State Machine

```c
typedef enum {
    STATE_MENU,
    STATE_PLAYING,
    STATE_EXIT
} GameState;
```

`main.c` runs the loop: read input → update current state → render current state.
New screens are added by: extending the enum + adding a new file in `src/game/`.

---

## Future Extensions (no action needed now)

- `src/engine/save.c` — file I/O for memory stick (saves, records)
- `src/game/records.c` — top 10 high scores
- `src/game/profile.c` — user profiles
- New states: `STATE_RECORDS`, `STATE_PROFILE`
