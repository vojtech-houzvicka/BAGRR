# BAGRR — SSL Driving MVP Design

**Date:** 2026-03-10
**Status:** Approved

---

## Overview

Milestone 1: drive a Skid-Steer Loader across an empty construction site to a parking lot.
One machine, one level, no obstacles. Focus entirely on making the driving feel perfect and realistic.

---

## Design Decisions Log

| # | Decision | Choice | Alternatives considered |
|---|----------|--------|------------------------|
| 1 | Graphics style | Top-down 2D | Isometric, side-scrolling |
| 2 | Level completion | Sim task (no failure state) | Puzzle (pass/fail), scored run |
| 3 | MVP job | Drive to parking lot (learn controls) | Fill truck, clear area, transport material |
| 4 | Movement model | Free-floating, continuous (hold buttons) | Tile-snapped grid, free analog |
| 5 | Controls | L/R shoulder = left/right belt | D-pad steering, analog stick |
| 6 | Reverse | X button toggles reverse mode | D-pad down, no reverse |
| 7 | Obstacles (future) | Hard stop | Slide along walls |
| 8 | Co-op | Deferred to later milestone | Turn-based same-level |
| 9 | Tile size | 16×16 pixels | 8×8, 32×32 |
| 10 | SSL sprite | Top-down, rotatable | Fixed 4-direction sprites |

---

## Gameplay

- **One level:** flat construction site, no obstacles
- **One machine:** Skid-Steer Loader (SSL)
- **One goal:** drive to the parking zone
- **Win:** SSL enters the parking zone → "Level Complete!" screen
- **No failure, no timer, no score** — just drive

---

## Controls

The SSL has two independent belt drives, mapped to the PSP shoulder buttons:

```
L held          → left belt runs → SSL pivots clockwise (right turn)
R held          → right belt runs → SSL pivots counter-clockwise (left turn)
L + R held      → both belts run → SSL moves forward
X toggle        → reverse mode (flips belt direction: forward ↔ backward)
neither held    → stop (immediate, no inertia in MVP)
```

This mimics real skid-steer operation: differential belt speed = steering.

---

## Movement Model

- **SSL position:** pixel-precise (int x, y in world coordinates)
- **SSL angle:** degrees (0–359), 0 = north, increases clockwise
- **Rotation speed:** constant while one belt held (~2–3 degrees per frame, tunable)
- **Movement speed:** constant while both belts held (~2 pixels per frame, tunable)
- **No inertia/momentum in MVP** — start/stop is instant
- **No collision in MVP** — empty field, nothing to hit
- **Map boundary:** SSL cannot leave the map area

---

## Map / Tiles

- **Tile size:** 16×16 pixels
- **Map size:** fits PSP screen (30×17 tiles = 480×272)
- **Tile types (MVP):**
  - `TILE_GROUND` — flat dirt/gravel, driveable
  - `TILE_PARKING` — goal zone, visually distinct (bright green outline or flashing)
- **Future tile types (not MVP):**
  - `TILE_WALL` — solid obstacle (hard stop on collision)
  - `TILE_TREE` — solid obstacle
  - `TILE_MUD` — slower movement
  - `TILE_CONE` — soft obstacle

---

## Graphics

- **Art style:** chunky pixel art, earthy construction tones
- **Ground:** sandy/brown flat tiles
- **Parking zone:** bright green marked area (clearly different from ground)
- **SSL sprite:** 16×16 pixel top-down view of a Skid-Steer Loader
  - Yellow body, visible tracks on sides
  - Rotates smoothly with angle (pre-rendered at N discrete angles, or rotation via pixel math)
  - Must be instantly recognizable as "a machine" to a child
- **Color palette:** sandy ground (#C4A464-ish), dark outlines, yellow SSL, green parking

### SSL Sprite Rotation Approach

For MVP, pre-render the SSL at 8 or 16 fixed angles (every 45° or 22.5°) and select the nearest one during rendering. This avoids runtime rotation math and keeps pixels crispy. Can upgrade to more angles later.

---

## Level Layout (MVP)

```
+------------------------------+
|                              |
|     [SSL]                    |
|       ↑                      |
|       start                  |
|                              |
|                              |
|                              |
|                              |
|                    [PARKING] |
|                    [  LOT  ] |
+------------------------------+
```

SSL starts top-left-ish, parking lot is bottom-right-ish.
Entire map is flat ground with a parking zone. No obstacles.

---

## Win Condition

When the SSL's center pixel enters any `TILE_PARKING` tile → trigger win:
1. Freeze SSL movement
2. Show "Level Complete!" text (using existing font renderer)
3. Wait for X press → return to menu

---

## Future Roadmap (not built now, informs architecture)

```
Milestone 1 — DRIVE     ← THIS MVP
  Empty field, SSL, parking lot. Perfect the driving feel.

Milestone 2 — OBSTACLES
  Add walls, trees, cones. Hard stop collision. Level design matters.
  Crash simulation/sound effects.

Milestone 3 — WORK
  Add bucket/scoop mechanic. Dirt tiles. Fill a truck job.
  Offload/onload materials.

Milestone 4 — MACHINES
  Add excavator, maybe crane. Machine selection screen.
  Different controls per machine type.

Milestone 5 — PROGRESSION
  Multiple levels, increasing complexity.
  Machine upgrades or unlocking better machines.

Milestone 6 — CO-OP
  Turn-based same-PSP co-op. Split jobs between players.
```

---

## Technical Notes

- Movement uses fixed-point integers (no float on PSP for perf)
- Angle stored as 0–359 int, use lookup tables for sin/cos
- SSL sprite rotation: pre-rendered angles stored as sprite sheet data in C arrays (like font data)
- Existing engine modules (gu, font, input) reused directly
- New input actions needed: INPUT_LEFT_BELT, INPUT_RIGHT_BELT, INPUT_REVERSE
- Tile map stored as a simple C array (char grid)
