#ifndef ENGINE_INPUT_H
#define ENGINE_INPUT_H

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

/* Call once per frame before any input checks. */
void input_update(void);

/* Returns 1 if action was triggered this frame (edge-detect, not held). */
int input_pressed(InputAction action);

/* Returns 1 if action is currently held down (continuous). */
int input_held(InputAction action);

#endif
