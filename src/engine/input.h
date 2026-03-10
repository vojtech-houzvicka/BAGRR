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
