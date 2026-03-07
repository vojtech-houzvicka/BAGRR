#include <pspkernel.h>
#include <pspdebug.h>
#include <pspdisplay.h>

/* Basic Metadata */
PSP_MODULE_INFO("BAGRR", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

int main() {
    pspDebugScreenInit(); // Start the text engine

    while(1) {
        pspDebugScreenPrintf("Hello PSP 3000!\n");
        pspDebugScreenPrintf("Ultra Sharp Pixel Mode Active.\n");
        pspDebugScreenPrintf("Press HOME to exit to Lime Launcher.");

        sceDisplayWaitVblankStart(); // Prevent flickering
    }

    return 0;
}
