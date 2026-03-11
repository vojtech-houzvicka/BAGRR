#include "sprite.h"
#include "gu.h"
#include "math_utils.h"

void sprite_render(const unsigned int *data, int w, int h,
                   int cx, int cy, int angle, int base_angle) {
    unsigned int *fb = gu_get_draw_buffer();

    /* Effective rotation: how much to rotate image coords relative to screen */
    int a = (angle - base_angle) & ANGLE_MASK;
    int sa = math_sin(a);
    int ca = math_cos(a);

    int hw = w / 2;
    int hh = h / 2;

    /* Bounding radius: covers sprite at any rotation angle.
     * For a w×h sprite the max screen radius is sqrt((w/2)²+(h/2)²).
     * Using (w * 3 / 4 + 1) as a safe upper bound for square sprites. */
    int r = (w > h ? w : h) * 3 / 4 + 1;

    for (int py = -r; py <= r; py++) {
        for (int px = -r; px <= r; px++) {
            /* Inverse-rotate screen offset to sprite local coords.
             * +lx = right, +ly = forward (north = screen up). */
            int lx = (px * ca + py * sa) >> FP_SHIFT;
            int ly = (px * sa - py * ca) >> FP_SHIFT;

            /* Map local coords to sprite image coords.
             * Image x=0 is left (lx = -hw), y=0 is top (ly = +hh, forward). */
            int sx = lx + hw;
            int sy = hh - ly;

            if (sx < 0 || sx >= w || sy < 0 || sy >= h)
                continue;

            unsigned int pixel = data[sy * w + sx];

            /* Skip transparent pixels */
            if ((pixel >> 24) == 0)
                continue;

            int screenx = cx + px;
            int screeny = cy + py;

            if (screenx >= 0 && screenx < SCREEN_WIDTH &&
                screeny >= 0 && screeny < SCREEN_HEIGHT)
                fb[screeny * LINE_SIZE + screenx] = pixel;
        }
    }
}

void sprite_blit(const unsigned int *data, int w, int h, int cx, int cy) {
    unsigned int *fb = gu_get_draw_buffer();
    int hw = w / 2;
    int hh = h / 2;

    for (int py = 0; py < h; py++) {
        int screeny = cy - hh + py;
        if (screeny < 0 || screeny >= SCREEN_HEIGHT) continue;

        for (int px = 0; px < w; px++) {
            unsigned int pixel = data[py * w + px];
            if ((pixel >> 24) == 0) continue;

            int screenx = cx - hw + px;
            if (screenx < 0 || screenx >= SCREEN_WIDTH) continue;

            fb[screeny * LINE_SIZE + screenx] = pixel;
        }
    }
}

void sprite_blit_flip_h(const unsigned int *data, int w, int h, int cx, int cy) {
    unsigned int *fb = gu_get_draw_buffer();
    int hw = w / 2;
    int hh = h / 2;

    for (int py = 0; py < h; py++) {
        int screeny = cy - hh + py;
        if (screeny < 0 || screeny >= SCREEN_HEIGHT) continue;

        for (int px = 0; px < w; px++) {
            unsigned int pixel = data[py * w + (w - 1 - px)];
            if ((pixel >> 24) == 0) continue;

            int screenx = cx - hw + px;
            if (screenx < 0 || screenx >= SCREEN_WIDTH) continue;

            fb[screeny * LINE_SIZE + screenx] = pixel;
        }
    }
}
