#ifndef ENGINE_GU_H
#define ENGINE_GU_H

#define SCREEN_WIDTH   480
#define SCREEN_HEIGHT  272
#define LINE_SIZE      512   /* power of 2, >= SCREEN_WIDTH */

/* Init GU, enable display. Call once at startup. */
void gu_setup(void);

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
