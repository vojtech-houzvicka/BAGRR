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
