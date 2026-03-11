#include <pspkernel.h>
#include <pspctrl.h>
#include "engine/gu.h"
#include "engine/input.h"
#include "engine/math_utils.h"
#include "game/states.h"
#include "game/menu.h"
#include "game/level.h"
#include "game/playground.h"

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
    GameState prev_state = STATE_EXIT;

    while (running && state != STATE_EXIT) {
        /* One-time init on state entry */
        if (state != prev_state) {
            if (state == STATE_PLAYING)
                level_init();
            prev_state = state;
        }

        input_update();

        switch (state) {
        case STATE_MENU:           state = menu_update(); break;
        case STATE_PLAYING:        state = level_update(); break;
        case STATE_LEVEL_COMPLETE: state = level_complete_update(); break;
        case STATE_PLAYGROUND:     state = playground_update(); break;
        default:                   break;
        }

        gu_start_frame();

        switch (state) {
        case STATE_MENU:           menu_render(); break;
        case STATE_PLAYING:        level_render(); break;
        case STATE_LEVEL_COMPLETE: level_complete_render(); break;
        case STATE_PLAYGROUND:     playground_render(); break;
        default:                   break;
        }

        gu_end_frame();
    }

    gu_shutdown();
    sceKernelExitGame();
    return 0;
}
