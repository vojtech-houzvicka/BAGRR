#include "ssl.h"
#include "../engine/input.h"
#include "../engine/math_utils.h"
#include "../engine/tilemap.h"

#include "../engine/sprite.h"
#include "../../assets/processed/ssl_32x32.h"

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
    int margin = INT_TO_FP(SSL_SPRITE_W / 2);
    int max_x  = INT_TO_FP(MAP_W * TILE_SIZE) - margin;
    int max_y  = INT_TO_FP(MAP_H * TILE_SIZE) - margin;
    if (ssl->x_fp < margin)  ssl->x_fp = margin;
    if (ssl->x_fp > max_x)   ssl->x_fp = max_x;
    if (ssl->y_fp < margin)  ssl->y_fp = margin;
    if (ssl->y_fp > max_y)   ssl->y_fp = max_y;
}

void ssl_render(const SSL *ssl) {
    /* Sprite was exported facing south (bucket at bottom of image). */
    sprite_render(ssl_sprite, SSL_SPRITE_W, SSL_SPRITE_H,
                  ssl_screen_x(ssl), ssl_screen_y(ssl),
                  ssl->angle, ANGLE_S);
}

int ssl_screen_x(const SSL *ssl) {
    return FP_TO_INT(ssl->x_fp);
}

int ssl_screen_y(const SSL *ssl) {
    return FP_TO_INT(ssl->y_fp);
}
