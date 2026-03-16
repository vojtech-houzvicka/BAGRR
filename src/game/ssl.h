#ifndef GAME_SSL_H
#define GAME_SSL_H

#define SSL_MOVE_SPEED  (2 << 8)   /* 2 pixels per frame in fixed-point */

typedef enum {
    DIR_UP    = 0,
    DIR_DOWN  = 1,
    DIR_LEFT  = 2,
    DIR_RIGHT = 3
} Direction;

typedef struct {
    int x_fp;           /* x position in fixed-point */
    int y_fp;           /* y position in fixed-point */
    Direction dir;      /* current facing direction */
    int moving;         /* 1 if moving this frame, 0 if idle */
} SSL;

void ssl_init(SSL *ssl, int screen_x, int screen_y);
void ssl_update(SSL *ssl);
void ssl_render(const SSL *ssl);
int ssl_screen_x(const SSL *ssl);
int ssl_screen_y(const SSL *ssl);

#endif
