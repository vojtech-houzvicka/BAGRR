# BAGRR — The Excavator Game

PSP 3000 homebrew game. Built with PSPSDK in C.

## Build

```bash
docker run --rm --platform linux/amd64 -v $(pwd):/src -w /src pspdev/pspdev make
```

Output: `EBOOT.PBP` + `PARAM.SFO` in project root.
Deploy: copy `EBOOT.PBP` to `PSP/GAME/BAGRR/` on memory stick.

**Rule: always run build before committing. Include EBOOT.PBP + PARAM.SFO in every commit.**

## Testing (PPSSPP Emulator)

After every successful build, open the game in PPSSPP:

```bash
pkill -x PPSSPPSDL; sleep 0.5; open -a ~/Applications/PPSSPPSDL.app EBOOT.PBP
```

**Rule: always launch PPSSPP after a new build so the result can be visually verified.**

**Note:** PPSSPP must use **Software rendering** (Settings > Graphics > Backend > Software) because the game writes pixels directly to VRAM.

## Project Structure

```
src/
  engine/
    gu.c/h          — GU init (gu_setup), double-buffered frame lifecycle
    font.c/h        — hardcoded 8×8 bitmap font, direct VRAM pixel writes
    input.c/h       — logical input actions (UP/DOWN/LEFT/RIGHT/CONFIRM/BACK/SHOVEL_UP/SHOVEL_DOWN), D-pad + analog stick, held buttons
    math_utils.c/h  — sin/cos lookup table, fixed-point math
    tilemap.c/h     — tile map renderer (ground + parking zones)
    sprite.c/h      - sprite blit, horizontal flip, rotated render
  game/
    states.h        — GameState enum (STATE_MENU, STATE_PLAYING, STATE_LEVEL_COMPLETE, STATE_PLAYGROUND, STATE_EXIT)
    menu.c/h        — title screen: navigation + rendering
    ssl.c/h         — SSL (excavator) entity: 4-directional movement, directional sprite rendering
    level.c/h       — level state: map data, game loop, win condition, HUD
    playground.c/h  - sprite playground: sprite versions side by side
main.c              — entry point, callbacks, state machine loop
Makefile
assets/             - raw/ AI images, processed/ PSP-ready PNGs + C headers
prompts/            - ChatGPT prompts for the art
scripts/            - psp_convert.py (art pipeline), dump_tiles.py (ground tile previews)
docs/plans/         — design and implementation docs
```

## Rendering Architecture

- **GU** manages frame lifecycle: gu_setup → gu_start_frame (clear + sync) → pixel writes → gu_end_frame (vsync + swap)
- **Font** writes pixels directly to VRAM via `gu_get_draw_buffer()` — true 1:1 pixels, no filtering
- **Color format:** ABGR 32-bit — `0xAABBGGRR` (e.g. white = `0xFFFFFFFF`, yellow = `0xFF00FFFF`)
- **Scale:** integer only (1×=8px, 2×=16px, 3×=24px) — pixel-perfect at any size
- **Note:** GU init function is named `gu_setup()` (not `gu_init`) to avoid collision with internal `libpspgu.a` symbol

## Adding a New Screen

1. Add a new value to `GameState` in `src/game/states.h`
2. Create `src/game/<screen>.c` and `src/game/<screen>.h`
3. Add `src/game/<screen>.o` to `OBJS` in `Makefile`
4. Add `update` + `render` cases to the switch blocks in `main.c`
5. Update this file

## Future Systems (not yet built)

- `src/engine/save.c` — file I/O to `PSP/SAVEDATA/` (for records, profiles)
- `src/game/records.c` — top 10 high scores
- `src/game/profile.c` — player profiles
- New states: `STATE_RECORDS`, `STATE_PROFILE`

## Art Pipeline

Generate pixel art assets using ChatGPT with the prompt template in `prompts/psp-scene.md`.
Download images to `assets/raw/`, then process:

```bash
python3 scripts/psp_convert.py assets/raw/<file>.png --size <W>x<H> --name <name>
# or from Claude Code:
/psp-convert
```

Output lands in `assets/processed/<name>_<W>x<H>.png`.

**Flags:** `--alpha` (keep transparency for sprites) · `--pot` (power-of-two pad for in-game textures)

**Dependency:** `pip install Pillow`

## Rule

**Keep this file up to date.** Update it whenever you change the architecture, add a module, or change the build process.
