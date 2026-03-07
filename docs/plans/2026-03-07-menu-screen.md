# BAGRR Menu Screen Implementation Plan

> **For Claude:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Build a pixel-perfect title screen menu with "NEW GAME" / "EXIT" options on top of a layered engine architecture.

**Architecture:** PSP GU manages double-buffered frame lifecycle (clear → pixel writes → vsync → swap). Text is rendered by writing pixels directly to VRAM using a hardcoded 8×8 bitmask font — no file loading, no external assets, 1:1 crispy pixels at any integer scale. Input maps both D-pad and analog stick to logical actions; game code never touches raw PSP values. A state machine in main.c drives transitions between screens.

**Tech Stack:** C, PSPSDK (sceGu, sceCtrl, sceDisplay, sceKernel), Docker `pspdev/pspdev` build image.

---

## Build Command (use after every task before committing)

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make
```

Commit rule: **run build first, include EBOOT.PBP + PARAM.SFO in every commit.**

---

### Task 1: Update Makefile for layered structure

**Files:**
- Modify: `Makefile`

**Step 1: Replace Makefile contents**

```makefile
TARGET = bagrr
OBJS = main.o \
       src/engine/gu.o \
       src/engine/font.o \
       src/engine/input.o \
       src/game/menu.o

CFLAGS   = -O2 -G0 -Wall -Isrc
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS  = $(CFLAGS)

BUILD_PRX         = 1
PSP_FW_VERSION    = 500
EXTRA_TARGETS     = EBOOT.PBP
PSP_EBOOT_TITLE   = BAGRR

PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
```

**Step 2: Create source directories**

```bash
mkdir -p src/engine src/game
```

**Step 3: Build (expected: errors about missing .c files — not Makefile errors)**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make 2>&1 | head -10
```

Expected output: `make: *** No rule to make target 'src/engine/gu.o'` — Makefile is valid.

**Step 4: Commit**

```bash
git add Makefile
git commit -m "scaffold: layered src/engine + src/game structure"
```

---

### Task 2: GU engine module

**Files:**
- Create: `src/engine/gu.h`
- Create: `src/engine/gu.c`

**Step 1: Create src/engine/gu.h**

```c
#ifndef ENGINE_GU_H
#define ENGINE_GU_H

#define SCREEN_WIDTH   480
#define SCREEN_HEIGHT  272
#define LINE_SIZE      512   /* power of 2, >= SCREEN_WIDTH */

/* Init GU, enable display. Call once at startup. */
void gu_init(void);

/* Begin a frame: submits GU clear and waits for it to complete.
   After this call, write pixels directly to gu_get_draw_buffer(). */
void gu_start_frame(void);

/* Returns pointer to the active draw buffer in uncached VRAM.
   Use after gu_start_frame(), before gu_end_frame(). */
unsigned int *gu_get_draw_buffer(void);

/* Vsync, swap buffers, advance internal buffer index. */
void gu_end_frame(void);

/* Shut down GU. Call before sceKernelExitGame(). */
void gu_shutdown(void);

#endif
```

**Step 2: Create src/engine/gu.c**

```c
#include <pspgu.h>
#include <pspdisplay.h>
#include "gu.h"

#define VRAM_BASE    0x44000000u   /* uncached VRAM start */
#define BUFFER_SIZE  (LINE_SIZE * SCREEN_HEIGHT * 4)

static unsigned int __attribute__((aligned(16))) display_list[262144];
static int current_buffer = 0;

static unsigned int *buffers[2] = {
    (unsigned int *)VRAM_BASE,
    (unsigned int *)(VRAM_BASE + BUFFER_SIZE)
};

void gu_init(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT, display_list);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0,            LINE_SIZE);
    sceGuDispBuffer(SCREEN_WIDTH, SCREEN_HEIGHT,
                    (void *)BUFFER_SIZE,               LINE_SIZE);
    sceGuDepthBuffer(           (void *)(BUFFER_SIZE * 2), LINE_SIZE);
    sceGuOffset(2048 - SCREEN_WIDTH / 2, 2048 - SCREEN_HEIGHT / 2);
    sceGuViewport(2048, 2048, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuScissor(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

void gu_start_frame(void) {
    sceGuStart(GU_DIRECT, display_list);
    sceGuClearColor(0xFF000000u);  /* ABGR: opaque black */
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuFinish();
    sceGuSync(0, 0);   /* wait for clear before direct pixel writes */
}

unsigned int *gu_get_draw_buffer(void) {
    return buffers[current_buffer];
}

void gu_end_frame(void) {
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
    current_buffer ^= 1;
}

void gu_shutdown(void) {
    sceGuTerm();
}
```

**Step 3: Build**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make 2>&1 | grep "error:"
```

Expected: errors about missing font/input/menu — NOT gu.c errors.

**Step 4: Commit**

```bash
git add src/engine/gu.h src/engine/gu.c
git commit -m "engine: GU frame management with double buffering"
```

---

### Task 3: Bitmap font module

**Files:**
- Create: `src/engine/font.h`
- Create: `src/engine/font.c`

**Step 1: Create src/engine/font.h**

```c
#ifndef ENGINE_FONT_H
#define ENGINE_FONT_H

/* Glyph dimensions in pixels (before scaling) */
#define FONT_CHAR_W  8
#define FONT_CHAR_H  8

/* Draw a single ASCII character at (x, y).
   color: ABGR 32-bit  |  scale: integer (1=8px, 2=16px, 3=24px) */
void font_draw_char(int x, int y, char c,
                    unsigned int color, int scale);

/* Draw a null-terminated ASCII string. */
void font_draw_text(int x, int y, const char *str,
                    unsigned int color, int scale);

/* Draw string horizontally centered at the given y. */
void font_draw_centered(int y, const char *str,
                        unsigned int color, int scale);

#endif
```

**Step 2: Create src/engine/font.c**

Font data: public-domain 8×8 bitmap font (font8x8_basic).
Each character is 8 bytes — one per row, MSB is the leftmost pixel.
Array covers printable ASCII 0x20 (space) through 0x7F (DEL).

```c
#include "font.h"
#include "gu.h"

static const unsigned char font_data[96][8] = {
    { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 }, /* 0x20   */
    { 0x18,0x3C,0x3C,0x18,0x18,0x00,0x18,0x00 }, /* 0x21 ! */
    { 0x36,0x36,0x00,0x00,0x00,0x00,0x00,0x00 }, /* 0x22 " */
    { 0x36,0x36,0x7F,0x36,0x7F,0x36,0x36,0x00 }, /* 0x23 # */
    { 0x0C,0x3E,0x03,0x1E,0x30,0x1F,0x0C,0x00 }, /* 0x24 $ */
    { 0x00,0x63,0x33,0x18,0x0C,0x66,0x63,0x00 }, /* 0x25 % */
    { 0x1C,0x36,0x1C,0x6E,0x3B,0x33,0x6E,0x00 }, /* 0x26 & */
    { 0x06,0x06,0x03,0x00,0x00,0x00,0x00,0x00 }, /* 0x27 ' */
    { 0x18,0x0C,0x06,0x06,0x06,0x0C,0x18,0x00 }, /* 0x28 ( */
    { 0x06,0x0C,0x18,0x18,0x18,0x0C,0x06,0x00 }, /* 0x29 ) */
    { 0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00 }, /* 0x2A * */
    { 0x00,0x0C,0x0C,0x3F,0x0C,0x0C,0x00,0x00 }, /* 0x2B + */
    { 0x00,0x00,0x00,0x00,0x00,0x0C,0x0C,0x06 }, /* 0x2C , */
    { 0x00,0x00,0x00,0x3F,0x00,0x00,0x00,0x00 }, /* 0x2D - */
    { 0x00,0x00,0x00,0x00,0x00,0x0C,0x0C,0x00 }, /* 0x2E . */
    { 0x60,0x30,0x18,0x0C,0x06,0x03,0x01,0x00 }, /* 0x2F / */
    { 0x3E,0x63,0x73,0x7B,0x6F,0x67,0x3E,0x00 }, /* 0x30 0 */
    { 0x0C,0x0E,0x0C,0x0C,0x0C,0x0C,0x3F,0x00 }, /* 0x31 1 */
    { 0x1E,0x33,0x30,0x1C,0x06,0x33,0x3F,0x00 }, /* 0x32 2 */
    { 0x1E,0x33,0x30,0x1C,0x30,0x33,0x1E,0x00 }, /* 0x33 3 */
    { 0x38,0x3C,0x36,0x33,0x7F,0x30,0x78,0x00 }, /* 0x34 4 */
    { 0x3F,0x03,0x1F,0x30,0x30,0x33,0x1E,0x00 }, /* 0x35 5 */
    { 0x1C,0x06,0x03,0x1F,0x33,0x33,0x1E,0x00 }, /* 0x36 6 */
    { 0x3F,0x33,0x30,0x18,0x0C,0x0C,0x0C,0x00 }, /* 0x37 7 */
    { 0x1E,0x33,0x33,0x1E,0x33,0x33,0x1E,0x00 }, /* 0x38 8 */
    { 0x1E,0x33,0x33,0x3E,0x30,0x18,0x0E,0x00 }, /* 0x39 9 */
    { 0x00,0x0C,0x0C,0x00,0x00,0x0C,0x0C,0x00 }, /* 0x3A : */
    { 0x00,0x0C,0x0C,0x00,0x00,0x0C,0x0C,0x06 }, /* 0x3B ; */
    { 0x18,0x0C,0x06,0x03,0x06,0x0C,0x18,0x00 }, /* 0x3C < */
    { 0x00,0x00,0x3F,0x00,0x00,0x3F,0x00,0x00 }, /* 0x3D = */
    { 0x06,0x0C,0x18,0x30,0x18,0x0C,0x06,0x00 }, /* 0x3E > */
    { 0x1E,0x33,0x30,0x18,0x0C,0x00,0x0C,0x00 }, /* 0x3F ? */
    { 0x3E,0x63,0x7B,0x7B,0x7B,0x03,0x1E,0x00 }, /* 0x40 @ */
    { 0x0C,0x1E,0x33,0x33,0x3F,0x33,0x33,0x00 }, /* 0x41 A */
    { 0x3F,0x66,0x66,0x3E,0x66,0x66,0x3F,0x00 }, /* 0x42 B */
    { 0x3C,0x66,0x03,0x03,0x03,0x66,0x3C,0x00 }, /* 0x43 C */
    { 0x1F,0x36,0x66,0x66,0x66,0x36,0x1F,0x00 }, /* 0x44 D */
    { 0x7F,0x46,0x16,0x1E,0x16,0x46,0x7F,0x00 }, /* 0x45 E */
    { 0x7F,0x46,0x16,0x1E,0x16,0x06,0x0F,0x00 }, /* 0x46 F */
    { 0x3C,0x66,0x03,0x03,0x73,0x66,0x7C,0x00 }, /* 0x47 G */
    { 0x33,0x33,0x33,0x3F,0x33,0x33,0x33,0x00 }, /* 0x48 H */
    { 0x1E,0x0C,0x0C,0x0C,0x0C,0x0C,0x1E,0x00 }, /* 0x49 I */
    { 0x78,0x30,0x30,0x30,0x33,0x33,0x1E,0x00 }, /* 0x4A J */
    { 0x67,0x66,0x36,0x1E,0x36,0x66,0x67,0x00 }, /* 0x4B K */
    { 0x0F,0x06,0x06,0x06,0x46,0x66,0x7F,0x00 }, /* 0x4C L */
    { 0x63,0x77,0x7F,0x7F,0x6B,0x63,0x63,0x00 }, /* 0x4D M */
    { 0x63,0x67,0x6F,0x7B,0x73,0x63,0x63,0x00 }, /* 0x4E N */
    { 0x1C,0x36,0x63,0x63,0x63,0x36,0x1C,0x00 }, /* 0x4F O */
    { 0x3F,0x66,0x66,0x3E,0x06,0x06,0x0F,0x00 }, /* 0x50 P */
    { 0x1E,0x33,0x33,0x33,0x3B,0x1E,0x38,0x00 }, /* 0x51 Q */
    { 0x3F,0x66,0x66,0x3E,0x36,0x66,0x67,0x00 }, /* 0x52 R */
    { 0x1E,0x33,0x07,0x0E,0x38,0x33,0x1E,0x00 }, /* 0x53 S */
    { 0x3F,0x2D,0x0C,0x0C,0x0C,0x0C,0x1E,0x00 }, /* 0x54 T */
    { 0x33,0x33,0x33,0x33,0x33,0x33,0x3F,0x00 }, /* 0x55 U */
    { 0x33,0x33,0x33,0x33,0x33,0x1E,0x0C,0x00 }, /* 0x56 V */
    { 0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00 }, /* 0x57 W */
    { 0x63,0x63,0x36,0x1C,0x1C,0x36,0x63,0x00 }, /* 0x58 X */
    { 0x33,0x33,0x33,0x1E,0x0C,0x0C,0x1E,0x00 }, /* 0x59 Y */
    { 0x7F,0x63,0x31,0x18,0x4C,0x66,0x7F,0x00 }, /* 0x5A Z */
    { 0x1E,0x06,0x06,0x06,0x06,0x06,0x1E,0x00 }, /* 0x5B [ */
    { 0x03,0x06,0x0C,0x18,0x30,0x60,0x40,0x00 }, /* 0x5C \ */
    { 0x1E,0x18,0x18,0x18,0x18,0x18,0x1E,0x00 }, /* 0x5D ] */
    { 0x08,0x1C,0x36,0x63,0x00,0x00,0x00,0x00 }, /* 0x5E ^ */
    { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF }, /* 0x5F _ */
    { 0x0C,0x0C,0x18,0x00,0x00,0x00,0x00,0x00 }, /* 0x60 ` */
    { 0x00,0x00,0x1E,0x30,0x3E,0x33,0x6E,0x00 }, /* 0x61 a */
    { 0x07,0x06,0x06,0x3E,0x66,0x66,0x3B,0x00 }, /* 0x62 b */
    { 0x00,0x00,0x1E,0x33,0x03,0x33,0x1E,0x00 }, /* 0x63 c */
    { 0x38,0x30,0x30,0x3E,0x33,0x33,0x6E,0x00 }, /* 0x64 d */
    { 0x00,0x00,0x1E,0x33,0x3F,0x03,0x1E,0x00 }, /* 0x65 e */
    { 0x1C,0x36,0x06,0x0F,0x06,0x06,0x0F,0x00 }, /* 0x66 f */
    { 0x00,0x00,0x6E,0x33,0x33,0x3E,0x30,0x1F }, /* 0x67 g */
    { 0x07,0x06,0x36,0x6E,0x66,0x66,0x67,0x00 }, /* 0x68 h */
    { 0x0C,0x00,0x0E,0x0C,0x0C,0x0C,0x1E,0x00 }, /* 0x69 i */
    { 0x30,0x00,0x30,0x30,0x30,0x33,0x33,0x1E }, /* 0x6A j */
    { 0x07,0x06,0x66,0x36,0x1E,0x36,0x67,0x00 }, /* 0x6B k */
    { 0x0E,0x0C,0x0C,0x0C,0x0C,0x0C,0x1E,0x00 }, /* 0x6C l */
    { 0x00,0x00,0x33,0x7F,0x7F,0x6B,0x63,0x00 }, /* 0x6D m */
    { 0x00,0x00,0x1F,0x33,0x33,0x33,0x33,0x00 }, /* 0x6E n */
    { 0x00,0x00,0x1E,0x33,0x33,0x33,0x1E,0x00 }, /* 0x6F o */
    { 0x00,0x00,0x3B,0x66,0x66,0x3E,0x06,0x0F }, /* 0x70 p */
    { 0x00,0x00,0x6E,0x33,0x33,0x3E,0x30,0x78 }, /* 0x71 q */
    { 0x00,0x00,0x3B,0x6E,0x66,0x06,0x0F,0x00 }, /* 0x72 r */
    { 0x00,0x00,0x3E,0x03,0x1E,0x30,0x1F,0x00 }, /* 0x73 s */
    { 0x08,0x0C,0x3E,0x0C,0x0C,0x2C,0x18,0x00 }, /* 0x74 t */
    { 0x00,0x00,0x33,0x33,0x33,0x33,0x6E,0x00 }, /* 0x75 u */
    { 0x00,0x00,0x33,0x33,0x33,0x1E,0x0C,0x00 }, /* 0x76 v */
    { 0x00,0x00,0x63,0x6B,0x7F,0x7F,0x36,0x00 }, /* 0x77 w */
    { 0x00,0x00,0x63,0x36,0x1C,0x36,0x63,0x00 }, /* 0x78 x */
    { 0x00,0x00,0x33,0x33,0x33,0x3E,0x30,0x1F }, /* 0x79 y */
    { 0x00,0x00,0x3F,0x19,0x0C,0x26,0x3F,0x00 }, /* 0x7A z */
    { 0x38,0x0C,0x0C,0x07,0x0C,0x0C,0x38,0x00 }, /* 0x7B { */
    { 0x18,0x18,0x18,0x00,0x18,0x18,0x18,0x00 }, /* 0x7C | */
    { 0x07,0x0C,0x0C,0x38,0x0C,0x0C,0x07,0x00 }, /* 0x7D } */
    { 0x6E,0x3B,0x00,0x00,0x00,0x00,0x00,0x00 }, /* 0x7E ~ */
    { 0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF }, /* 0x7F   */
};

void font_draw_char(int x, int y, char c,
                    unsigned int color, int scale) {
    unsigned int *fb = gu_get_draw_buffer();
    int idx = (unsigned char)c - 32;
    if (idx < 0 || idx >= 96) idx = 0;

    for (int row = 0; row < FONT_CHAR_H; row++) {
        unsigned char bits = font_data[idx][row];
        for (int col = 0; col < FONT_CHAR_W; col++) {
            if (bits & (0x80 >> col)) {
                for (int sy = 0; sy < scale; sy++) {
                    for (int sx = 0; sx < scale; sx++) {
                        int px = x + col * scale + sx;
                        int py = y + row * scale + sy;
                        if (px >= 0 && px < SCREEN_WIDTH &&
                            py >= 0 && py < SCREEN_HEIGHT) {
                            fb[py * LINE_SIZE + px] = color;
                        }
                    }
                }
            }
        }
    }
}

void font_draw_text(int x, int y, const char *str,
                    unsigned int color, int scale) {
    while (*str) {
        font_draw_char(x, y, *str, color, scale);
        x += FONT_CHAR_W * scale;
        str++;
    }
}

void font_draw_centered(int y, const char *str,
                        unsigned int color, int scale) {
    int len = 0;
    const char *p = str;
    while (*p++) len++;
    int x = (SCREEN_WIDTH - len * FONT_CHAR_W * scale) / 2;
    font_draw_text(x, y, str, color, scale);
}
```

**Step 3: Build**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make 2>&1 | grep "error:"
```

Expected: errors about missing input/menu — NOT font errors.

**Step 4: Commit**

```bash
git add src/engine/font.h src/engine/font.c
git commit -m "engine: hardcoded 8x8 bitmap font renderer"
```

---

### Task 4: Input abstraction module

**Files:**
- Create: `src/engine/input.h`
- Create: `src/engine/input.c`

**Step 1: Create src/engine/input.h**

```c
#ifndef ENGINE_INPUT_H
#define ENGINE_INPUT_H

typedef enum {
    INPUT_UP      = 0,
    INPUT_DOWN    = 1,
    INPUT_CONFIRM = 2,
    INPUT_BACK    = 3,
    INPUT_COUNT   = 4
} InputAction;

/* Call once per frame before any input_pressed() checks. */
void input_update(void);

/* Returns 1 if action was triggered this frame (edge-detect, not held). */
int input_pressed(InputAction action);

#endif
```

**Step 2: Create src/engine/input.c**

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
    default:
        return 0;
    }
}
```

**Step 3: Build**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make 2>&1 | grep "error:"
```

Expected: errors about missing menu — NOT input errors.

**Step 4: Commit**

```bash
git add src/engine/input.h src/engine/input.c
git commit -m "engine: input abstraction — d-pad + analog, edge-detect"
```

---

### Task 5: Game state machine + main loop

**Files:**
- Create: `src/game/states.h`
- Modify: `main.c` (full rewrite)

**Step 1: Create src/game/states.h**

```c
#ifndef GAME_STATES_H
#define GAME_STATES_H

typedef enum {
    STATE_MENU,
    STATE_PLAYING,   /* stub — future gameplay loop */
    STATE_EXIT
} GameState;

#endif
```

**Step 2: Rewrite main.c**

```c
#include <pspkernel.h>
#include <pspctrl.h>
#include "engine/gu.h"
#include "engine/input.h"
#include "game/states.h"
#include "game/menu.h"

PSP_MODULE_INFO("BAGRR", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static int running = 1;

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
    gu_init();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    GameState state = STATE_MENU;

    while (running && state != STATE_EXIT) {
        input_update();

        switch (state) {
        case STATE_MENU:    state = menu_update(); break;
        default:            break;
        }

        gu_start_frame();

        switch (state) {
        case STATE_MENU:    menu_render(); break;
        default:            break;
        }

        gu_end_frame();
    }

    gu_shutdown();
    sceKernelExitGame();
    return 0;
}
```

**Step 3: Build**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make 2>&1 | grep "error:"
```

Expected: errors about missing menu — NOT main.c or states.h errors.

**Step 4: Commit**

```bash
git add src/game/states.h main.c
git commit -m "core: state machine and main game loop"
```

---

### Task 6: Menu screen

**Files:**
- Create: `src/game/menu.h`
- Create: `src/game/menu.c`

**Step 1: Create src/game/menu.h**

```c
#ifndef GAME_MENU_H
#define GAME_MENU_H

#include "states.h"

/* Returns next GameState each frame.
   Returns STATE_MENU while navigating.
   Returns STATE_PLAYING or STATE_EXIT on confirmation. */
GameState menu_update(void);
void      menu_render(void);

#endif
```

**Step 2: Create src/game/menu.c**

PSP ABGR color format (32-bit): 0xAABBGGRR
- White:  0xFFFFFFFF
- Grey:   0xFF888888
- Yellow: 0xFF00FFFF  (cursor highlight)

```c
#include "menu.h"
#include "../engine/font.h"
#include "../engine/input.h"
#include "../engine/gu.h"

#define MENU_ITEMS     2
#define ITEM_NEW_GAME  0
#define ITEM_EXIT      1

#define COLOR_WHITE   0xFFFFFFFFu
#define COLOR_GREY    0xFF888888u
#define COLOR_YELLOW  0xFF00FFFFu   /* ABGR: full R + full G */

static int selected = 0;

static const char *labels[MENU_ITEMS] = { "NEW GAME", "EXIT" };

GameState menu_update(void) {
    if (input_pressed(INPUT_UP))
        selected = (selected - 1 + MENU_ITEMS) % MENU_ITEMS;
    if (input_pressed(INPUT_DOWN))
        selected = (selected + 1) % MENU_ITEMS;
    if (input_pressed(INPUT_CONFIRM)) {
        if (selected == ITEM_NEW_GAME) return STATE_PLAYING;
        if (selected == ITEM_EXIT)     return STATE_EXIT;
    }
    return STATE_MENU;
}

void menu_render(void) {
    const int title_scale = 3;
    const int sub_scale   = 1;
    const int item_scale  = 2;

    const int title_y = 60;
    const int sub_y   = title_y + FONT_CHAR_H * title_scale + 10;
    const int items_y = sub_y   + FONT_CHAR_H * sub_scale   + 36;
    const int row_h   = FONT_CHAR_H * item_scale + 12;

    font_draw_centered(title_y, "BAGRR",                  COLOR_WHITE,  title_scale);
    font_draw_centered(sub_y,   "- THE EXCAVATOR GAME -", COLOR_GREY,   sub_scale);

    for (int i = 0; i < MENU_ITEMS; i++) {
        int y = items_y + i * row_h;
        unsigned int color = (i == selected) ? COLOR_WHITE : COLOR_GREY;

        /* Measure label width to align cursor */
        int len = 0;
        const char *p = labels[i];
        while (*p++) len++;
        int text_w = len * FONT_CHAR_W * item_scale;
        int text_x = (SCREEN_WIDTH - text_w) / 2;

        font_draw_text(text_x, y, labels[i], color, item_scale);

        if (i == selected)
            font_draw_char(text_x - FONT_CHAR_W * item_scale - 6, y,
                           '>', COLOR_YELLOW, item_scale);
    }
}
```

**Step 3: Full clean build**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make
```

Expected: clean build, `EBOOT.PBP` and `PARAM.SFO` generated in project root.

**Step 4: Commit with build artifacts**

```bash
git add src/game/menu.h src/game/menu.c EBOOT.PBP PARAM.SFO
git commit -m "game: title screen menu — BAGRR / NEW GAME / EXIT"
```

---

### Task 7: CLAUDE.md + AGENT.md

**Files:**
- Create: `CLAUDE.md`
- Create: `AGENT.md`

**Step 1: Create CLAUDE.md**

```markdown
# BAGRR — The Excavator Game

PSP 3000 homebrew game. Built with PSPSDK in C.

## Build

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make
```

Output: `EBOOT.PBP` + `PARAM.SFO` in project root.
Deploy: copy `EBOOT.PBP` to `PSP/GAME/BAGRR/` on memory stick.

**Rule: always run build before committing. Include EBOOT.PBP + PARAM.SFO in every commit.**

## Project Structure

```
src/
  engine/
    gu.c/h      — GU init, double-buffered frame lifecycle
    font.c/h    — hardcoded 8×8 bitmap font, direct VRAM pixel writes
    input.c/h   — logical input actions (INPUT_UP/DOWN/CONFIRM/BACK)
  game/
    states.h    — GameState enum (STATE_MENU, STATE_PLAYING, STATE_EXIT)
    menu.c/h    — title screen: navigation + rendering
main.c          — entry point, callbacks, state machine loop
Makefile
docs/plans/     — design and implementation docs
```

## Rendering Architecture

- **GU** manages frame lifecycle: init → clear (batched) → sync → pixel writes → vsync → swap
- **Font** writes pixels directly to VRAM via `gu_get_draw_buffer()` — true 1:1 pixels, no filtering
- **Color format:** ABGR 32-bit — `0xAABBGGRR` (e.g. white = `0xFFFFFFFF`, yellow = `0xFF00FFFF`)
- **Scale:** integer only (1×=8px, 2×=16px, 3×=24px) — pixel-perfect at any size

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

## Rule

**Keep this file up to date.** Update it whenever you change the architecture, add a module, or change the build process.
```

**Step 2: Create AGENT.md**

```markdown
# AGENT.md — BAGRR Codebase Guide

Quick reference for agentic work on this repo.

## Build & Deploy

```bash
# Build
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make

# Clean build
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make clean && \
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make
```

**Always run build before committing. Always include EBOOT.PBP + PARAM.SFO in commits.**

## Task → Files Map

| Task | Files to touch |
|------|---------------|
| New game screen | `src/game/states.h`, new `src/game/<name>.c/h`, `Makefile` OBJS, `main.c` switch blocks |
| Change font rendering | `src/engine/font.c` only |
| Change input mapping | `src/engine/input.c` only |
| Add save/load | New `src/engine/save.c/h` |
| Add high scores | New `src/game/records.c/h` + `src/engine/save.c/h` |
| Change title text | `src/game/menu.c` `menu_render()` |

## Conventions

- **Colors:** ABGR 32-bit — `0xAABBGGRR`
  - White: `0xFFFFFFFF`, Grey: `0xFF888888`, Yellow (cursor): `0xFF00FFFF`
- **Font scale:** integer only — `FONT_CHAR_W/H` = 8px base, multiply by scale
- **Include path:** `-Isrc` is set — use `#include "engine/gu.h"` from anywhere
- **No dynamic allocation** — PSP has limited RAM; prefer static/stack allocation
- **No float** — use fixed-point or integer math for game logic

## Architecture Invariants

- Game code never reads raw PSP button/stick values — always use `input_pressed()`
- Only `src/engine/gu.c` knows VRAM addresses — everything else uses `gu_get_draw_buffer()`
- `gu_start_frame()` must be called before any font draws; `gu_end_frame()` after
- State transitions happen in `update()` functions, not `render()` functions

## Rule

**Keep this file up to date.** Update alongside any structural change, new module, or convention shift.
```

**Step 3: Build + commit**

```bash
docker run --rm -v $(pwd):/src -w /src pspdev/pspdev make
git add CLAUDE.md AGENT.md EBOOT.PBP PARAM.SFO
git commit -m "docs: add CLAUDE.md and AGENT.md project guides"
git push
```

---

### Task 8: Push everything

```bash
git push
```
