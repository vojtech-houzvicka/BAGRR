#include "ssl.h"
#include "../engine/input.h"
#include "../engine/math_utils.h"
#include "../engine/gu.h"
#include "../engine/tilemap.h"

/* SSL body colors (ABGR) */
#define COLOR_BODY    0xFF00C8FFu   /* yellow: R=255 G=200 B=0 */
#define COLOR_TRACKS  0xFF444444u   /* dark grey */
#define COLOR_FRONT   0xFF008CFFu   /* orange: R=255 G=140 B=0 */

/* SSL shape in local coordinates (centered on origin)
   +ly = forward (front of machine)
   +lx = right side
   Body:   lx in [-3,3], ly in [-5,5]  (7 wide x 11 long)
   Tracks: |lx| >= 2
   Front:  ly >= 3 and |lx| <= 1 */

#define SSL_HALF_W  5
#define SSL_HALF_L  8
#define SSL_RENDER_R 11   /* bounding radius for rendering loop */

void ssl_init(SSL *ssl, int screen_x, int screen_y) {
    ssl->x_fp = INT_TO_FP(screen_x);
    ssl->y_fp = INT_TO_FP(screen_y);
    ssl->angle = ANGLE_N;
    ssl->reverse = 0;
}

void ssl_update(SSL *ssl) {
    int left  = input_held(INPUT_LBELT);
    int right = input_held(INPUT_RBELT);

    /* Toggle reverse mode on X press */
    if (input_pressed(INPUT_REVERSE))
        ssl->reverse ^= 1;

    if (left && right) {
        /* Both belts: move forward (or backward in reverse) */
        int sa = math_sin(ssl->angle);
        int ca = math_cos(ssl->angle);
        int dir = ssl->reverse ? -1 : 1;
        ssl->x_fp += dir * SSL_MOVE_SPEED * sa;
        ssl->y_fp -= dir * SSL_MOVE_SPEED * ca;
    } else if (left) {
        /* Left belt only: pivot clockwise (turn right) */
        int dir = ssl->reverse ? -1 : 1;
        ssl->angle = (ssl->angle + dir * SSL_ROTATE_SPEED) & ANGLE_MASK;
    } else if (right) {
        /* Right belt only: pivot counter-clockwise (turn left) */
        int dir = ssl->reverse ? -1 : 1;
        ssl->angle = (ssl->angle - dir * SSL_ROTATE_SPEED) & ANGLE_MASK;
    }

    /* Clamp to map boundaries */
    int margin = INT_TO_FP(SSL_RENDER_R);
    int max_x  = INT_TO_FP(MAP_W * TILE_SIZE) - margin;
    int max_y  = INT_TO_FP(MAP_H * TILE_SIZE) - margin;
    if (ssl->x_fp < margin)  ssl->x_fp = margin;
    if (ssl->x_fp > max_x)   ssl->x_fp = max_x;
    if (ssl->y_fp < margin)  ssl->y_fp = margin;
    if (ssl->y_fp > max_y)   ssl->y_fp = max_y;
}

void ssl_render(const SSL *ssl) {
    unsigned int *fb = gu_get_draw_buffer();
    int cx = ssl_screen_x(ssl);
    int cy = ssl_screen_y(ssl);
    int sa = math_sin(ssl->angle);
    int ca = math_cos(ssl->angle);

    for (int py = -SSL_RENDER_R; py <= SSL_RENDER_R; py++) {
        for (int px = -SSL_RENDER_R; px <= SSL_RENDER_R; px++) {
            /* Inverse-rotate screen offset to SSL local coords */
            int lx = (px * ca + py * sa) >> FP_SHIFT;
            int ly = (px * sa - py * ca) >> FP_SHIFT;

            /* Check against SSL body shape */
            unsigned int color = 0;
            if (lx >= -SSL_HALF_W && lx <= SSL_HALF_W &&
                ly >= -SSL_HALF_L && ly <= SSL_HALF_L) {
                if (lx <= -(SSL_HALF_W - 1) || lx >= (SSL_HALF_W - 1)) {
                    color = COLOR_TRACKS;
                } else if (ly >= (SSL_HALF_L - 3) && lx >= -2 && lx <= 2) {
                    color = COLOR_FRONT;
                } else {
                    color = COLOR_BODY;
                }
            }

            if (color) {
                int sx = cx + px;
                int sy = cy + py;
                if (sx >= 0 && sx < SCREEN_WIDTH &&
                    sy >= 0 && sy < SCREEN_HEIGHT)
                    fb[sy * LINE_SIZE + sx] = color;
            }
        }
    }
}

int ssl_screen_x(const SSL *ssl) {
    return FP_TO_INT(ssl->x_fp);
}

int ssl_screen_y(const SSL *ssl) {
    return FP_TO_INT(ssl->y_fp);
}
