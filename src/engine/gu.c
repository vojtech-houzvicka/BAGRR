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

void gu_setup(void) {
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
