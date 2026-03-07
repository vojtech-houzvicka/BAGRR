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
