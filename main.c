#include <pspkernel.h>
#include <pspctrl.h>
#include "engine/gu.h"
#include "engine/input.h"
#include "game/states.h"
#include "game/menu.h"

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
