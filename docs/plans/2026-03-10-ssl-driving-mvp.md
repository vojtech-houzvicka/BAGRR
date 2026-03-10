# SSL Driving MVP Implementation Plan

> **For Claude:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Drive a Skid-Steer Loader across an empty construction site to a parking zone using realistic dual-belt controls (L/R shoulder buttons).

**Architecture:** Free-floating SSL entity with pixel-precise position and 256-step angle moves across a tile-based map. Movement uses a sin/cos lookup table (computed once at init) for fixed-point math. SSL is rendered procedurally as a rotated rectangle with tracks and front marker. Tile map renders ground and parking zone. Level state wires everything together with a win condition.

**Tech Stack:** C, PSPSDK, existing engine modules (gu, font, input). No external assets — all data in C arrays.

---

## Build Command

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make
```

**Rule: run build before every commit. Include EBOOT.PBP + PARAM.SFO in every commit.**

---

### Task 1: Math utilities — sin/cos lookup table

**Files:**
- Create: `src/engine/math_utils.h`
- Create: `src/engine/math_utils.c`
- Modify: `Makefile` (add `src/engine/math_utils.o` to OBJS)

**Step 1: Create src/engine/math_utils.h**

```c
#ifndef ENGINE_MATH_UTILS_H
#define ENGINE_MATH_UTILS_H

/* Fixed-point with 8-bit fractional part */
#define FP_SHIFT   8
#define FP_SCALE   256
#define FP_TO_INT(x)  ((x) >> FP_SHIFT)
#define INT_TO_FP(x)  ((x) << FP_SHIFT)

/* Angles: 0-255 (256 steps = 360 degrees)
   0=north(up), 64=east(right), 128=south(down), 192=west(left)
   Wraps with & 0xFF */
#define ANGLE_COUNT  256
#define ANGLE_MASK   0xFF
#define ANGLE_N      0
#define ANGLE_E      64
#define ANGLE_S      128
#define ANGLE_W      192

/* Call once at startup to populate the lookup table. */
void math_init(void);

/* Returns sin(angle) * 256. Range: -256 to 256.
   angle: 0-255 (wraps automatically). */
int math_sin(int angle);

/* Returns cos(angle) * 256 = sin(angle + 64). */
int math_cos(int angle);

#endif
```

**Step 2: Create src/engine/math_utils.c**

```c
#include <math.h>
#include "math_utils.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static int sin_table[ANGLE_COUNT];

void math_init(void) {
    for (int i = 0; i < ANGLE_COUNT; i++) {
        float rad = i * 2.0f * M_PI / ANGLE_COUNT;
        sin_table[i] = (int)(sinf(rad) * FP_SCALE);
    }
}

int math_sin(int angle) {
    return sin_table[angle & ANGLE_MASK];
}

int math_cos(int angle) {
    return sin_table[(angle + 64) & ANGLE_MASK];
}
```

**Step 3: Add to Makefile OBJS**

Add `src/engine/math_utils.o \` to the OBJS list, and add `-lm` to LIBS:

```makefile
OBJS = main.o \
       src/engine/gu.o \
       src/engine/font.o \
       src/engine/input.o \
       src/engine/math_utils.o \
       src/game/menu.o

LIBS = -lpspgu -lm
```

**Step 4: Build**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make 2>&1 | grep "error:"
```

Expected: no math_utils errors. Build may fail on missing later files — that's OK.

**Step 5: Commit**

```bash
git add src/engine/math_utils.h src/engine/math_utils.c Makefile
git commit -m "engine: sin/cos lookup table with fixed-point math"
```

---

### Task 2: Extend input for held buttons + belt/reverse actions

**Files:**
- Modify: `src/engine/input.h`
- Modify: `src/engine/input.c`

**Step 1: Update src/engine/input.h**

Add new actions and `input_held()` function:

```c
#ifndef ENGINE_INPUT_H
#define ENGINE_INPUT_H

typedef enum {
    INPUT_UP       = 0,
    INPUT_DOWN     = 1,
    INPUT_CONFIRM  = 2,
    INPUT_BACK     = 3,
    INPUT_LBELT    = 4,   /* L shoulder — left belt */
    INPUT_RBELT    = 5,   /* R shoulder — right belt */
    INPUT_REVERSE  = 6,   /* X — toggle reverse mode */
    INPUT_COUNT    = 7
} InputAction;

/* Call once per frame before any input checks. */
void input_update(void);

/* Returns 1 if action was triggered this frame (edge-detect, not held). */
int input_pressed(InputAction action);

/* Returns 1 if action is currently held down (continuous). */
int input_held(InputAction action);

#endif
```

**Step 2: Update src/engine/input.c**

Add `input_held()` and wire new actions:

```c
#include <pspctrl.h>
#include "input.h"

#define ANALOG_DEADZONE  40
#define ANALOG_CENTER   128

static SceCtrlData prev, curr;

void input_update(void) {
    prev = curr;
    sceCtrlPeekBufferPositive(&curr, 1);
}

static int just_pressed(unsigned int button) {
    return (curr.Buttons & button) && !(prev.Buttons & button);
}

static int is_held(unsigned int button) {
    return (curr.Buttons & button) != 0;
}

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
    case INPUT_CONFIRM:
        return just_pressed(PSP_CTRL_CROSS);
    case INPUT_BACK:
        return just_pressed(PSP_CTRL_CIRCLE);
    case INPUT_REVERSE:
        return just_pressed(PSP_CTRL_CROSS);
    default:
        return 0;
    }
}

int input_held(InputAction action) {
    switch (action) {
    case INPUT_LBELT:
        return is_held(PSP_CTRL_LTRIGGER);
    case INPUT_RBELT:
        return is_held(PSP_CTRL_RTRIGGER);
    case INPUT_UP:
        return is_held(PSP_CTRL_UP);
    case INPUT_DOWN:
        return is_held(PSP_CTRL_DOWN);
    default:
        return 0;
    }
}
```

**Note:** INPUT_REVERSE uses X for toggle (edge-detect via `input_pressed`), while INPUT_LBELT/RBELT use `input_held` (continuous). INPUT_CONFIRM and INPUT_REVERSE both map to X — context determines which is checked (menu vs gameplay).

**Step 3: Build**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make 2>&1 | grep "error:"
```

Expected: clean compile for input module.

**Step 4: Commit**

```bash
git add src/engine/input.h src/engine/input.c
git commit -m "engine: add held button support + belt/reverse input actions"
```

---

### Task 3: Tile map renderer

**Files:**
- Create: `src/engine/tilemap.h`
- Create: `src/engine/tilemap.c`
- Modify: `Makefile` (add `src/engine/tilemap.o`)

**Step 1: Create src/engine/tilemap.h**

```c
#ifndef ENGINE_TILEMAP_H
#define ENGINE_TILEMAP_H

#define TILE_SIZE    16
#define MAP_W        30    /* 480 / 16 */
#define MAP_H        17    /* 272 / 16 */

#define TILE_GROUND   0
#define TILE_PARKING  1

/* Render the tile map to the framebuffer. */
void tilemap_render(const unsigned char *map);

#endif
```

**Step 2: Create src/engine/tilemap.c**

```c
#include "tilemap.h"
#include "gu.h"

/* ABGR colors */
#define COLOR_GROUND   0xFF6494C4u   /* sandy brown: R=0xC4 G=0x94 B=0x64 */
#define COLOR_PARKING  0xFF339933u   /* green zone:  R=0x33 G=0x99 B=0x33 */

void tilemap_render(const unsigned char *map) {
    unsigned int *fb = gu_get_draw_buffer();

    for (int ty = 0; ty < MAP_H; ty++) {
        for (int tx = 0; tx < MAP_W; tx++) {
            unsigned int color;
            switch (map[ty * MAP_W + tx]) {
            case TILE_PARKING: color = COLOR_PARKING; break;
            default:           color = COLOR_GROUND;  break;
            }

            int x0 = tx * TILE_SIZE;
            int y0 = ty * TILE_SIZE;

            for (int py = 0; py < TILE_SIZE; py++) {
                int sy = y0 + py;
                if (sy >= SCREEN_HEIGHT) break;
                for (int px = 0; px < TILE_SIZE; px++) {
                    int sx = x0 + px;
                    if (sx >= SCREEN_WIDTH) break;
                    fb[sy * LINE_SIZE + sx] = color;
                }
            }
        }
    }
}
```

**Step 3: Add to Makefile OBJS**

```makefile
OBJS = main.o \
       src/engine/gu.o \
       src/engine/font.o \
       src/engine/input.o \
       src/engine/math_utils.o \
       src/engine/tilemap.o \
       src/game/menu.o
```

**Step 4: Build + commit**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make 2>&1 | grep "error:"
git add src/engine/tilemap.h src/engine/tilemap.c Makefile
git commit -m "engine: tile map renderer (ground + parking zone)"
```

---

### Task 4: SSL entity — movement logic + procedural rendering

**Files:**
- Create: `src/game/ssl.h`
- Create: `src/game/ssl.c`
- Modify: `Makefile` (add `src/game/ssl.o`)

**Step 1: Create src/game/ssl.h**

```c
#ifndef GAME_SSL_H
#define GAME_SSL_H

/* Tunable constants */
#define SSL_MOVE_SPEED    2    /* pixels per frame when both belts run */
#define SSL_ROTATE_SPEED  2    /* angle units per frame (~2.8 deg, full turn ~2.1s) */

typedef struct {
    int x_fp;       /* x position in fixed-point (>> 8 for screen pixels) */
    int y_fp;       /* y position in fixed-point */
    int angle;      /* 0-255: 0=north, 64=east, 128=south, 192=west */
    int reverse;    /* 0=forward, 1=reverse mode */
} SSL;

/* Initialize SSL at a screen position facing north. */
void ssl_init(SSL *ssl, int screen_x, int screen_y);

/* Update SSL based on belt inputs. Call once per frame. */
void ssl_update(SSL *ssl);

/* Render SSL to framebuffer. */
void ssl_render(const SSL *ssl);

/* Get screen X coordinate. */
int ssl_screen_x(const SSL *ssl);

/* Get screen Y coordinate. */
int ssl_screen_y(const SSL *ssl);

#endif
```

**Step 2: Create src/game/ssl.c**

```c
#include "ssl.h"
#include "../engine/input.h"
#include "../engine/math_utils.h"
#include "../engine/gu.h"
#include "../engine/tilemap.h"

/* SSL body colors (ABGR) */
#define COLOR_BODY    0xFF00C8FFu   /* yellow: R=255 G=200 B=0 */
#define COLOR_TRACKS  0xFF444444u   /* dark grey */
#define COLOR_FRONT   0xFF008CFFu   /* orange: R=255 G=140 B=0 */

/* SSL shape in local coordinates (centered on origin)
   +ly = forward (front of machine)
   +lx = right side
   Body:   lx in [-3,3], ly in [-5,5]  (7 wide x 11 long)
   Tracks: |lx| >= 2
   Front:  ly >= 3 and |lx| <= 1 */

#define SSL_HALF_W  3
#define SSL_HALF_L  5
#define SSL_RENDER_R 7   /* bounding radius for rendering loop */

void ssl_init(SSL *ssl, int screen_x, int screen_y) {
    ssl->x_fp = INT_TO_FP(screen_x);
    ssl->y_fp = INT_TO_FP(screen_y);
    ssl->angle = ANGLE_N;
    ssl->reverse = 0;
}

void ssl_update(SSL *ssl) {
    int left  = input_held(INPUT_LBELT);
    int right = input_held(INPUT_RBELT);

    /* Toggle reverse mode on X press */
    if (input_pressed(INPUT_REVERSE))
        ssl->reverse ^= 1;

    if (left && right) {
        /* Both belts: move forward (or backward in reverse) */
        int sa = math_sin(ssl->angle);
        int ca = math_cos(ssl->angle);
        int dir = ssl->reverse ? -1 : 1;
        ssl->x_fp += dir * SSL_MOVE_SPEED * sa;
        ssl->y_fp -= dir * SSL_MOVE_SPEED * ca;
    } else if (left) {
        /* Left belt only: pivot clockwise (turn right) */
        int dir = ssl->reverse ? -1 : 1;
        ssl->angle = (ssl->angle + dir * SSL_ROTATE_SPEED) & ANGLE_MASK;
    } else if (right) {
        /* Right belt only: pivot counter-clockwise (turn left) */
        int dir = ssl->reverse ? -1 : 1;
        ssl->angle = (ssl->angle - dir * SSL_ROTATE_SPEED) & ANGLE_MASK;
    }

    /* Clamp to map boundaries */
    int margin = INT_TO_FP(SSL_RENDER_R);
    int max_x  = INT_TO_FP(MAP_W * TILE_SIZE) - margin;
    int max_y  = INT_TO_FP(MAP_H * TILE_SIZE) - margin;
    if (ssl->x_fp < margin)  ssl->x_fp = margin;
    if (ssl->x_fp > max_x)   ssl->x_fp = max_x;
    if (ssl->y_fp < margin)  ssl->y_fp = margin;
    if (ssl->y_fp > max_y)   ssl->y_fp = max_y;
}

void ssl_render(const SSL *ssl) {
    unsigned int *fb = gu_get_draw_buffer();
    int cx = ssl_screen_x(ssl);
    int cy = ssl_screen_y(ssl);
    int sa = math_sin(ssl->angle);
    int ca = math_cos(ssl->angle);

    for (int py = -SSL_RENDER_R; py <= SSL_RENDER_R; py++) {
        for (int px = -SSL_RENDER_R; px <= SSL_RENDER_R; px++) {
            /* Inverse-rotate screen offset to SSL local coords */
            int lx = (px * ca + py * sa) >> FP_SHIFT;
            int ly = (px * sa - py * ca) >> FP_SHIFT;

            /* Check against SSL body shape */
            unsigned int color = 0;
            if (lx >= -SSL_HALF_W && lx <= SSL_HALF_W &&
                ly >= -SSL_HALF_L && ly <= SSL_HALF_L) {
                if (lx <= -(SSL_HALF_W - 1) || lx >= (SSL_HALF_W - 1)) {
                    color = COLOR_TRACKS;
                } else if (ly >= (SSL_HALF_L - 2) && lx >= -1 && lx <= 1) {
                    color = COLOR_FRONT;
                } else {
                    color = COLOR_BODY;
                }
            }

            if (color) {
                int sx = cx + px;
                int sy = cy + py;
                if (sx >= 0 && sx < SCREEN_WIDTH &&
                    sy >= 0 && sy < SCREEN_HEIGHT)
                    fb[sy * LINE_SIZE + sx] = color;
            }
        }
    }
}

int ssl_screen_x(const SSL *ssl) {
    return FP_TO_INT(ssl->x_fp);
}

int ssl_screen_y(const SSL *ssl) {
    return FP_TO_INT(ssl->y_fp);
}
```

**Step 3: Add to Makefile OBJS**

```makefile
OBJS = main.o \
       src/engine/gu.o \
       src/engine/font.o \
       src/engine/input.o \
       src/engine/math_utils.o \
       src/engine/tilemap.o \
       src/game/menu.o \
       src/game/ssl.o
```

**Step 4: Build + commit**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make 2>&1 | grep "error:"
git add src/game/ssl.h src/game/ssl.c Makefile
git commit -m "game: SSL entity with belt controls + procedural rendering"
```

---

### Task 5: Level / playing state

**Files:**
- Create: `src/game/level.h`
- Create: `src/game/level.c`
- Modify: `src/game/states.h` (add STATE_LEVEL_COMPLETE)
- Modify: `Makefile` (add `src/game/level.o`)

**Step 1: Modify src/game/states.h**

```c
#ifndef GAME_STATES_H
#define GAME_STATES_H

typedef enum {
    STATE_MENU,
    STATE_PLAYING,
    STATE_LEVEL_COMPLETE,
    STATE_EXIT
} GameState;

#endif
```

**Step 2: Create src/game/level.h**

```c
#ifndef GAME_LEVEL_H
#define GAME_LEVEL_H

#include "states.h"

/* Initialize the level (SSL position, load map). Call once on STATE_PLAYING entry. */
void level_init(void);

/* Update game logic. Returns next state. */
GameState level_update(void);

/* Render the level (tilemap + SSL). */
void level_render(void);

/* Update win screen. Returns next state. */
GameState level_complete_update(void);

/* Render win screen. */
void level_complete_render(void);

#endif
```

**Step 3: Create src/game/level.c**

```c
#include "level.h"
#include "ssl.h"
#include "../engine/tilemap.h"
#include "../engine/font.h"
#include "../engine/input.h"
#include "../engine/math_utils.h"

/* Level 1 map: empty field with parking zone at bottom-right */
static const unsigned char level1_map[MAP_H * MAP_W] = {
    /* Row 0-12: all ground */
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 13-16: parking zone at bottom-right (3x4 tiles) */
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,1,1,1,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,1,1,1,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,1,1,1,
    0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,1,1,1,
};

/* SSL start: top-left area */
#define SSL_START_X  60
#define SSL_START_Y  50

static SSL ssl;

void level_init(void) {
    ssl_init(&ssl, SSL_START_X, SSL_START_Y);
}

static int check_parking(void) {
    /* Check if SSL center is on a parking tile */
    int tx = ssl_screen_x(&ssl) / TILE_SIZE;
    int ty = ssl_screen_y(&ssl) / TILE_SIZE;
    if (tx >= 0 && tx < MAP_W && ty >= 0 && ty < MAP_H) {
        return level1_map[ty * MAP_W + tx] == TILE_PARKING;
    }
    return 0;
}

GameState level_update(void) {
    ssl_update(&ssl);
    if (check_parking())
        return STATE_LEVEL_COMPLETE;
    return STATE_PLAYING;
}

void level_render(void) {
    tilemap_render(level1_map);
    ssl_render(&ssl);

    /* HUD: show reverse indicator */
    if (ssl.reverse) {
        font_draw_text(4, 4, "REVERSE", 0xFF0000FFu, 1);
    }
}

GameState level_complete_update(void) {
    if (input_pressed(INPUT_CONFIRM))
        return STATE_MENU;
    return STATE_LEVEL_COMPLETE;
}

void level_complete_render(void) {
    font_draw_centered(100, "LEVEL COMPLETE!", 0xFFFFFFFFu, 3);
    font_draw_centered(160, "PRESS X TO CONTINUE", 0xFF888888u, 1);
}
```

**Step 4: Add to Makefile OBJS**

```makefile
OBJS = main.o \
       src/engine/gu.o \
       src/engine/font.o \
       src/engine/input.o \
       src/engine/math_utils.o \
       src/engine/tilemap.o \
       src/game/menu.o \
       src/game/ssl.o \
       src/game/level.o
```

**Step 5: Build + commit**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make 2>&1 | grep "error:"
git add src/game/states.h src/game/level.h src/game/level.c Makefile
git commit -m "game: level state with tilemap, SSL, and win condition"
```

---

### Task 6: Wire into main.c

**Files:**
- Modify: `main.c`

**Step 1: Update main.c**

Replace the full contents of `main.c`:

```c
#include <pspkernel.h>
#include <pspctrl.h>
#include "engine/gu.h"
#include "engine/input.h"
#include "engine/math_utils.h"
#include "game/states.h"
#include "game/menu.h"
#include "game/level.h"

PSP_MODULE_INFO("BAGRR", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static volatile int running = 1;

static int exit_callback(int arg1, int arg2, void *common) {
    running = 0;
    return 0;
}

static int callback_thread(SceSize args, void *argp) {
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

static void setup_callbacks(void) {
    int thid = sceKernelCreateThread("update_thread", callback_thread,
                                     0x11, 0xFA0, 0, 0);
    if (thid >= 0) sceKernelStartThread(thid, 0, 0);
}

int main(void) {
    setup_callbacks();
    gu_setup();
    math_init();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    GameState state = STATE_MENU;
    GameState prev_state = STATE_EXIT; /* force init on first entry */

    while (running && state != STATE_EXIT) {
        input_update();

        /* Init on state entry */
        if (state != prev_state) {
            switch (state) {
            case STATE_PLAYING: level_init(); break;
            default: break;
            }
            prev_state = state;
        }

        /* Update */
        switch (state) {
        case STATE_MENU:           state = menu_update();           break;
        case STATE_PLAYING:        state = level_update();          break;
        case STATE_LEVEL_COMPLETE: state = level_complete_update(); break;
        default: break;
        }

        /* Render */
        gu_start_frame();

        switch (state) {
        case STATE_MENU:           menu_render();           break;
        case STATE_PLAYING:        level_render();          break;
        case STATE_LEVEL_COMPLETE: level_complete_render(); break;
        default: break;
        }

        gu_end_frame();
    }

    gu_shutdown();
    sceKernelExitGame();
    return 0;
}
```

**Key changes from previous main.c:**
- Added `#include "engine/math_utils.h"` and `#include "game/level.h"`
- Added `math_init()` call after `gu_setup()`
- Added `prev_state` tracking for state-entry initialization
- Added `STATE_PLAYING` and `STATE_LEVEL_COMPLETE` to update and render switches
- `level_init()` called on entry to `STATE_PLAYING`

**Step 2: Update menu to trigger STATE_PLAYING**

Verify that `src/game/menu.c` already returns `STATE_PLAYING` when "NEW GAME" is selected. It should — this was built in the menu implementation. No changes needed.

**Step 3: Full clean build**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make clean && \
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make
```

Expected: clean build. EBOOT.PBP and PARAM.SFO generated.

**Step 4: Commit with build artifacts**

```bash
git add main.c EBOOT.PBP PARAM.SFO
git commit -m "core: wire SSL driving level into main game loop"
```

---

### Task 7: Update CLAUDE.md + AGENT.md

**Files:**
- Modify: `CLAUDE.md`
- Modify: `AGENT.md`

**Step 1: Update CLAUDE.md**

Add the new modules to the project structure and document the new systems:

- Add to structure: `math_utils.c/h`, `tilemap.c/h`, `ssl.c/h`, `level.c/h`
- Add to rendering architecture: tilemap rendering, SSL procedural rendering
- Update "Adding a New Screen" if needed
- Add section on movement model: 256-step angles, fixed-point positions, sin/cos lookup

**Step 2: Update AGENT.md**

Add to task→files map:
- Change SSL movement → `src/game/ssl.c` (speed/rotation constants)
- Change tile colors → `src/engine/tilemap.c`
- Add new tile type → `src/engine/tilemap.h` + `tilemap.c` + level data
- Change level layout → `src/game/level.c` (level1_map array)

Add conventions:
- Angles: 0-255 (256 steps), 0=north, wraps with `& 0xFF`
- Position: fixed-point `>> 8` for screen pixels
- `math_init()` must be called before any sin/cos usage

**Step 3: Build + commit + push**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make
git add CLAUDE.md AGENT.md EBOOT.PBP PARAM.SFO
git commit -m "docs: update CLAUDE.md and AGENT.md with SSL driving architecture"
git push
```
