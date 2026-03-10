#include <math.h>
#include "math_utils.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static int sin_table[ANGLE_COUNT];

void math_init(void) {
    for (int i = 0; i < ANGLE_COUNT; i++) {
        float rad = i * 2.0f * M_PI / ANGLE_COUNT;
        sin_table[i] = (int)(sinf(rad) * FP_SCALE);
    }
}

int math_sin(int angle) {
    return sin_table[angle & ANGLE_MASK];
}

int math_cos(int angle) {
    return sin_table[(angle + 64) & ANGLE_MASK];
}
