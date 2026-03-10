#ifndef ENGINE_MATH_UTILS_H
#define ENGINE_MATH_UTILS_H

/* Fixed-point with 8-bit fractional part */
#define FP_SHIFT   8
#define FP_SCALE   256
#define FP_TO_INT(x)  ((x) >> FP_SHIFT)
#define INT_TO_FP(x)  ((x) << FP_SHIFT)

/* Angles: 0-255 (256 steps = 360 degrees)
   0=north(up), 64=east(right), 128=south(down), 192=west(left)
   Wraps with & 0xFF */
#define ANGLE_COUNT  256
#define ANGLE_MASK   0xFF
#define ANGLE_N      0
#define ANGLE_E      64
#define ANGLE_S      128
#define ANGLE_W      192

/* Call once at startup to populate the lookup table. */
void math_init(void);

/* Returns sin(angle) * 256. Range: -256 to 256.
   angle: 0-255 (wraps automatically). */
int math_sin(int angle);

/* Returns cos(angle) * 256 = sin(angle + 64). */
int math_cos(int angle);

#endif
