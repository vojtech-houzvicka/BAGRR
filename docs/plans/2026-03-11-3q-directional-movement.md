# 3/4 View Directional Movement Implementation Plan

> **For Claude:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Replace the rotation-based SSL movement with 4-directional (up/down/left/right) movement using three directional sprites (side, front, back), with D-pad and analog stick support.

**Architecture:** The SSL struct loses `angle` and `reverse`, gains a `direction` enum (DIR_UP/DOWN/LEFT/RIGHT). Movement is simple axis-aligned fixed-point displacement. The `sprite_render` function is replaced by a simpler `sprite_blit` that draws without rotation. Input is extended with LEFT/RIGHT actions and analog stick support for all 4 directions. The side sprite is flipped horizontally in code for the right-facing direction.

**Tech Stack:** C, PSPSDK, existing engine modules

---

### Task 1: Add `sprite_blit` to the sprite engine

The current `sprite_render` does rotation — we need a simpler blit for axis-aligned sprites, plus a flipped variant for mirroring the side sprite.

**Files:**
- Modify: `src/engine/sprite.h`
- Modify: `src/engine/sprite.c`

**Step 1: Add declarations to `sprite.h`**

Add after the existing `sprite_render` declaration:

```c
/* Blit a sprite centered at (cx, cy) with no rotation.
 * Simpler and faster than sprite_render — use for axis-aligned sprites. */
void sprite_blit(const unsigned int *data, int w, int h, int cx, int cy);

/* Same as sprite_blit but flipped horizontally (for left→right mirroring). */
void sprite_blit_flip_h(const unsigned int *data, int w, int h, int cx, int cy);
```

**Step 2: Implement in `sprite.c`**

Add at the end of `sprite.c`:

```c
void sprite_blit(const unsigned int *data, int w, int h, int cx, int cy) {
    unsigned int *fb = gu_get_draw_buffer();
    int hw = w / 2;
    int hh = h / 2;

    for (int py = 0; py < h; py++) {
        int screeny = cy - hh + py;
        if (screeny < 0 || screeny >= SCREEN_HEIGHT) continue;

        for (int px = 0; px < w; px++) {
            unsigned int pixel = data[py * w + px];
            if ((pixel >> 24) == 0) continue;

            int screenx = cx - hw + px;
            if (screenx < 0 || screenx >= SCREEN_WIDTH) continue;

            fb[screeny * LINE_SIZE + screenx] = pixel;
        }
    }
}

void sprite_blit_flip_h(const unsigned int *data, int w, int h, int cx, int cy) {
    unsigned int *fb = gu_get_draw_buffer();
    int hw = w / 2;
    int hh = h / 2;

    for (int py = 0; py < h; py++) {
        int screeny = cy - hh + py;
        if (screeny < 0 || screeny >= SCREEN_HEIGHT) continue;

        for (int px = 0; px < w; px++) {
            unsigned int pixel = data[py * w + (w - 1 - px)];
            if ((pixel >> 24) == 0) continue;

            int screenx = cx - hw + px;
            if (screenx < 0 || screenx >= SCREEN_WIDTH) continue;

            fb[screeny * LINE_SIZE + screenx] = pixel;
        }
    }
}
```

**Step 3: Build and verify**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make clean && docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make
```

Expected: compiles with no errors.

**Step 4: Commit**

```bash
git add src/engine/sprite.h src/engine/sprite.c EBOOT.PBP PARAM.SFO
git commit -m "feat: sprite_blit + sprite_blit_flip_h — axis-aligned sprite rendering"
```

---

### Task 2: Extend input with LEFT/RIGHT and analog stick for all 4 directions

Currently `input.h` has `INPUT_UP` and `INPUT_DOWN` but no `INPUT_LEFT` or `INPUT_RIGHT`. Analog stick only supports up/down. We need all 4 directions on both D-pad and analog, plus L/R triggers remapped for the shovel.

**Files:**
- Modify: `src/engine/input.h`
- Modify: `src/engine/input.c`

**Step 1: Update `input.h`**

Replace the entire `InputAction` enum with:

```c
typedef enum {
    INPUT_UP       = 0,
    INPUT_DOWN     = 1,
    INPUT_LEFT     = 2,
    INPUT_RIGHT    = 3,
    INPUT_CONFIRM  = 4,
    INPUT_BACK     = 5,
    INPUT_SHOVEL_UP   = 6,   /* L shoulder — raise shovel */
    INPUT_SHOVEL_DOWN = 7,   /* R shoulder — lower shovel */
    INPUT_COUNT    = 8
} InputAction;
```

Note: `INPUT_LBELT`, `INPUT_RBELT`, `INPUT_REVERSE` are removed. `INPUT_SHOVEL_UP` and `INPUT_SHOVEL_DOWN` replace them.

**Step 2: Update `input_pressed` in `input.c`**

Replace the entire `input_pressed` function:

```c
int input_pressed(InputAction action) {
    switch (action) {
    case INPUT_UP:
        return just_pressed(PSP_CTRL_UP) ||
               (curr.Ly < ANALOG_CENTER - ANALOG_DEADZONE &&
                prev.Ly >= ANALOG_CENTER - ANALOG_DEADZONE);
    case INPUT_DOWN:
        return just_pressed(PSP_CTRL_DOWN) ||
               (curr.Ly > ANALOG_CENTER + ANALOG_DEADZONE &&
                prev.Ly <= ANALOG_CENTER + ANALOG_DEADZONE);
    case INPUT_LEFT:
        return just_pressed(PSP_CTRL_LEFT) ||
               (curr.Lx < ANALOG_CENTER - ANALOG_DEADZONE &&
                prev.Lx >= ANALOG_CENTER - ANALOG_DEADZONE);
    case INPUT_RIGHT:
        return just_pressed(PSP_CTRL_RIGHT) ||
               (curr.Lx > ANALOG_CENTER + ANALOG_DEADZONE &&
                prev.Lx <= ANALOG_CENTER + ANALOG_DEADZONE);
    case INPUT_CONFIRM:
        return just_pressed(PSP_CTRL_CROSS);
    case INPUT_BACK:
        return just_pressed(PSP_CTRL_CIRCLE);
    case INPUT_SHOVEL_UP:
        return just_pressed(PSP_CTRL_LTRIGGER);
    case INPUT_SHOVEL_DOWN:
        return just_pressed(PSP_CTRL_RTRIGGER);
    default:
        return 0;
    }
}
```

**Step 3: Update `input_held` in `input.c`**

Replace the entire `input_held` function:

```c
int input_held(InputAction action) {
    switch (action) {
    case INPUT_UP:
        return is_held(PSP_CTRL_UP) ||
               curr.Ly < ANALOG_CENTER - ANALOG_DEADZONE;
    case INPUT_DOWN:
        return is_held(PSP_CTRL_DOWN) ||
               curr.Ly > ANALOG_CENTER + ANALOG_DEADZONE;
    case INPUT_LEFT:
        return is_held(PSP_CTRL_LEFT) ||
               curr.Lx < ANALOG_CENTER - ANALOG_DEADZONE;
    case INPUT_RIGHT:
        return is_held(PSP_CTRL_RIGHT) ||
               curr.Lx > ANALOG_CENTER + ANALOG_DEADZONE;
    case INPUT_SHOVEL_UP:
        return is_held(PSP_CTRL_LTRIGGER);
    case INPUT_SHOVEL_DOWN:
        return is_held(PSP_CTRL_RTRIGGER);
    default:
        return 0;
    }
}
```

**Step 4: Build and verify**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make clean && docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make
```

Expected: may get warnings/errors in `ssl.c` about removed `INPUT_LBELT`/`INPUT_RBELT`/`INPUT_REVERSE`. That's fine — we fix `ssl.c` in the next task.

**Step 5: Commit (even if ssl.c has warnings — it will be fixed next task)**

```bash
git add src/engine/input.h src/engine/input.c
git commit -m "feat: 4-directional input — D-pad + analog stick + shovel triggers"
```

---

### Task 3: Rewrite SSL struct and movement to 4-directional

Replace the rotation-based movement with simple axis-aligned movement. The SSL now has a `direction` instead of `angle`.

**Files:**
- Modify: `src/game/ssl.h`
- Modify: `src/game/ssl.c`

**Step 1: Rewrite `ssl.h`**

Replace the entire file:

```c
#ifndef GAME_SSL_H
#define GAME_SSL_H

#define SSL_MOVE_SPEED  2   /* pixels per frame */

typedef enum {
    DIR_UP    = 0,
    DIR_DOWN  = 1,
    DIR_LEFT  = 2,
    DIR_RIGHT = 3
} Direction;

typedef struct {
    int x_fp;           /* x position in fixed-point */
    int y_fp;           /* y position in fixed-point */
    Direction dir;      /* current facing direction */
    int moving;         /* 1 if moving this frame, 0 if idle */
} SSL;

void ssl_init(SSL *ssl, int screen_x, int screen_y);
void ssl_update(SSL *ssl);
void ssl_render(const SSL *ssl);
int ssl_screen_x(const SSL *ssl);
int ssl_screen_y(const SSL *ssl);

#endif
```

**Step 2: Rewrite `ssl.c`**

Replace the entire file:

```c
#include "ssl.h"
#include "../engine/input.h"
#include "../engine/math_utils.h"
#include "../engine/tilemap.h"
#include "../engine/sprite.h"

#include "../../assets/processed/ssl_side_32x32.h"
#include "../../assets/processed/ssl_down_32x32.h"
#include "../../assets/processed/ssl_up_32x32.h"

void ssl_init(SSL *ssl, int screen_x, int screen_y) {
    ssl->x_fp = INT_TO_FP(screen_x);
    ssl->y_fp = INT_TO_FP(screen_y);
    ssl->dir = DIR_DOWN;
    ssl->moving = 0;
}

void ssl_update(SSL *ssl) {
    ssl->moving = 0;

    if (input_held(INPUT_UP)) {
        ssl->y_fp -= SSL_MOVE_SPEED;
        ssl->dir = DIR_UP;
        ssl->moving = 1;
    } else if (input_held(INPUT_DOWN)) {
        ssl->y_fp += SSL_MOVE_SPEED;
        ssl->dir = DIR_DOWN;
        ssl->moving = 1;
    } else if (input_held(INPUT_LEFT)) {
        ssl->x_fp -= SSL_MOVE_SPEED;
        ssl->dir = DIR_LEFT;
        ssl->moving = 1;
    } else if (input_held(INPUT_RIGHT)) {
        ssl->x_fp += SSL_MOVE_SPEED;
        ssl->dir = DIR_RIGHT;
        ssl->moving = 1;
    }

    /* Clamp to map boundaries */
    int margin = INT_TO_FP(16);
    int max_x  = INT_TO_FP(MAP_W * TILE_SIZE) - margin;
    int max_y  = INT_TO_FP(MAP_H * TILE_SIZE) - margin;
    if (ssl->x_fp < margin)  ssl->x_fp = margin;
    if (ssl->x_fp > max_x)   ssl->x_fp = max_x;
    if (ssl->y_fp < margin)  ssl->y_fp = margin;
    if (ssl->y_fp > max_y)   ssl->y_fp = max_y;
}

void ssl_render(const SSL *ssl) {
    int cx = ssl_screen_x(ssl);
    int cy = ssl_screen_y(ssl);

    switch (ssl->dir) {
    case DIR_UP:
        sprite_blit(ssl_up_sprite, SSL_UP_SPRITE_W, SSL_UP_SPRITE_H, cx, cy);
        break;
    case DIR_DOWN:
        sprite_blit(ssl_down_sprite, SSL_DOWN_SPRITE_W, SSL_DOWN_SPRITE_H, cx, cy);
        break;
    case DIR_LEFT:
        sprite_blit(ssl_side_sprite, SSL_SIDE_SPRITE_W, SSL_SIDE_SPRITE_H, cx, cy);
        break;
    case DIR_RIGHT:
        sprite_blit_flip_h(ssl_side_sprite, SSL_SIDE_SPRITE_W, SSL_SIDE_SPRITE_H, cx, cy);
        break;
    }
}

int ssl_screen_x(const SSL *ssl) {
    return FP_TO_INT(ssl->x_fp);
}

int ssl_screen_y(const SSL *ssl) {
    return FP_TO_INT(ssl->y_fp);
}
```

**Step 3: Build and verify**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make clean && docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make
```

Expected: compiles with no errors. If there are warnings about unused `math_utils.h` functions, that's fine.

**Step 4: Commit**

```bash
git add src/game/ssl.h src/game/ssl.c EBOOT.PBP PARAM.SFO
git commit -m "feat: 4-directional SSL movement with directional sprites"
```

---

### Task 4: Fix level.c references if any

The level code may reference `ssl->angle` or `ssl->reverse` (e.g. for the win condition). Check and fix.

**Files:**
- Modify: `src/game/level.c` (if needed)

**Step 1: Check for broken references**

Search `level.c` for `angle`, `reverse`, `INPUT_LBELT`, `INPUT_RBELT`, `INPUT_REVERSE`. If any exist, remove or replace them.

The win condition likely checks the SSL's position on a parking tile — that should still work with the new x/y system.

**Step 2: Build and verify**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make clean && docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make
```

Expected: clean compile, no errors.

**Step 3: Commit (only if changes were needed)**

```bash
git add src/game/level.c EBOOT.PBP PARAM.SFO
git commit -m "fix: update level.c for new SSL struct"
```

---

### Task 5: Clean up — remove unused rotation code

Now that 4-directional movement is working, clean up leftover rotation references.

**Files:**
- Modify: `src/game/ssl.c` — remove `#include "../engine/math_utils.h"` if no longer needed
- Modify: `src/engine/sprite.h` — keep `sprite_render` for now (other things may use it later), but consider adding a comment that it's unused by SSL

**Step 1: Remove math_utils include from ssl.c if unused**

Check if `ssl.c` still calls `math_sin`, `math_cos`, `INT_TO_FP`, `FP_TO_INT`, `ANGLE_*`, etc.

`INT_TO_FP` and `FP_TO_INT` come from `math_utils.h` and ARE still used. Keep the include.

No changes needed — `math_utils.h` is still required for fixed-point macros.

**Step 2: Build final clean check**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make clean && docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make
```

**Step 3: Commit build artifacts**

```bash
git add EBOOT.PBP PARAM.SFO
git commit -m "build: final EBOOT with 3/4 view directional movement"
```

---

### Task 6: Update CLAUDE.md

**Files:**
- Modify: `CLAUDE.md`

**Step 1: Update the SSL description in Project Structure**

Change the `ssl.c/h` line from:
```
ssl.c/h         — SSL (excavator) entity: belt controls, movement, procedural rendering
```
to:
```
ssl.c/h         — SSL (excavator) entity: 4-directional movement, directional sprite rendering
```

**Step 2: Commit**

```bash
git add CLAUDE.md EBOOT.PBP PARAM.SFO
git commit -m "docs: update CLAUDE.md for 3/4 view directional movement"
```

---

## Done

The SSL now:
- Moves in 4 directions (up/down/left/right) with D-pad and analog stick
- Shows the correct sprite per direction (side mirrored for left/right)
- Uses simple axis-aligned blit instead of rotation math
- L/R triggers are mapped to shovel up/down (visual only, ready for future mechanic)
