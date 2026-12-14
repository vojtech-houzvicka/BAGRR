# AGENT.md — BAGRR Codebase Guide

Quick reference for agentic work on this repo.

## Build & Deploy

```bash
# Build
docker run --rm --platform linux/amd64 -v $(pwd):/src -w /src pspdev/pspdev make

# Clean build
docker run --rm --platform linux/amd64 -v $(pwd):/src -w /src pspdev/pspdev make clean && \
docker run --rm --platform linux/amd64 -v $(pwd):/src -w /src pspdev/pspdev make
```

**Always run build before committing. Always include EBOOT.PBP + PARAM.SFO in commits.**

## Task → Files Map

| Task | Files to touch |
|------|---------------|
| New game screen | `src/game/states.h`, new `src/game/<name>.c/h`, `Makefile` OBJS, `main.c` switch blocks |
| Change font rendering | `src/engine/font.c` only |
| Change input mapping | `src/engine/input.c` only |
| Change math/trig | `src/engine/math_utils.c` only |
| Change tile rendering | `src/engine/tilemap.c` only |
| Change SSL (excavator) behavior | `src/game/ssl.c` — movement, rendering, belt controls |
| Change level layout/win condition | `src/game/level.c` — map data, parking check |
| Add save/load | New `src/engine/save.c/h` |
| Add high scores | New `src/game/records.c/h` + `src/engine/save.c/h` |
| Change title text | `src/game/menu.c` `menu_render()` |

## Conventions

- **Colors:** ABGR 32-bit — `0xAABBGGRR`
  - White: `0xFFFFFFFF`, Grey: `0xFF888888`, Yellow (cursor): `0xFF00FFFF`
- **Font scale:** integer only — `FONT_CHAR_W/H` = 8px base, multiply by scale
- **Include path:** `-Isrc` is set — use `#include "engine/gu.h"` from anywhere in `src/`
- **No dynamic allocation** — PSP has limited RAM; prefer static/stack allocation
- **No float** — use fixed-point or integer math for game logic
- **GU function naming:** init function is `gu_setup()` NOT `gu_init()` — `gu_init` collides with internal libpspgu.a symbol

## Architecture Invariants

- Game code never reads raw PSP button/stick values — always use `input_pressed()`
- Only `src/engine/gu.c` knows VRAM addresses — everything else uses `gu_get_draw_buffer()`
- `gu_start_frame()` must be called before any font draws; `gu_end_frame()` after
- State transitions happen in `update()` functions, not `render()` functions

## Rule

**Keep this file up to date.** Update alongside any structural change, new module, or convention shift.
