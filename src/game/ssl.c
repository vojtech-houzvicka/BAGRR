#include "ssl.h"
#include "../engine/input.h"
#include "../engine/math_utils.h"
#include "../engine/tilemap.h"
#include "../engine/sprite.h"

#include "../../assets/processed/ssl_side_32x32.h"
#include "../../assets/processed/ssl_down_32x32.h"
#include "../../assets/processed/ssl_up_32x32.h"

void ssl_init(SSL *ssl, int screen_x, int screen_y) {
    ssl->x_fp = INT_TO_FP(screen_x);
    ssl->y_fp = INT_TO_FP(screen_y);
    ssl->dir = DIR_DOWN;
    ssl->moving = 0;
}

void ssl_update(SSL *ssl) {
    ssl->moving = 0;

    if (input_held(INPUT_UP)) {
        ssl->y_fp -= SSL_MOVE_SPEED;
        ssl->dir = DIR_UP;
        ssl->moving = 1;
    } else if (input_held(INPUT_DOWN)) {
        ssl->y_fp += SSL_MOVE_SPEED;
        ssl->dir = DIR_DOWN;
        ssl->moving = 1;
    } else if (input_held(INPUT_LEFT)) {
        ssl->x_fp -= SSL_MOVE_SPEED;
        ssl->dir = DIR_LEFT;
        ssl->moving = 1;
    } else if (input_held(INPUT_RIGHT)) {
        ssl->x_fp += SSL_MOVE_SPEED;
        ssl->dir = DIR_RIGHT;
        ssl->moving = 1;
    }

    /* Clamp to map boundaries */
    int margin = INT_TO_FP(16);
    int max_x  = INT_TO_FP(MAP_W * TILE_SIZE) - margin;
    int max_y  = INT_TO_FP(MAP_H * TILE_SIZE) - margin;
    if (ssl->x_fp < margin)  ssl->x_fp = margin;
    if (ssl->x_fp > max_x)   ssl->x_fp = max_x;
    if (ssl->y_fp < margin)  ssl->y_fp = margin;
    if (ssl->y_fp > max_y)   ssl->y_fp = max_y;
}

void ssl_render(const SSL *ssl) {
    int cx = ssl_screen_x(ssl);
    int cy = ssl_screen_y(ssl);

    switch (ssl->dir) {
    case DIR_UP:
        sprite_blit(ssl_up_sprite, SSL_UP_SPRITE_W, SSL_UP_SPRITE_H, cx, cy);
        break;
    case DIR_DOWN:
        sprite_blit(ssl_down_sprite, SSL_DOWN_SPRITE_W, SSL_DOWN_SPRITE_H, cx, cy);
        break;
    case DIR_LEFT:
        sprite_blit(ssl_side_sprite, SSL_SIDE_SPRITE_W, SSL_SIDE_SPRITE_H, cx, cy);
        break;
    case DIR_RIGHT:
        sprite_blit_flip_h(ssl_side_sprite, SSL_SIDE_SPRITE_W, SSL_SIDE_SPRITE_H, cx, cy);
        break;
    }
}

int ssl_screen_x(const SSL *ssl) {
    return FP_TO_INT(ssl->x_fp);
}

int ssl_screen_y(const SSL *ssl) {
    return FP_TO_INT(ssl->y_fp);
}
