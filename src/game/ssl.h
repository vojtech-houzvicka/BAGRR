#ifndef GAME_SSL_H
#define GAME_SSL_H

/* Tunable constants */
#define SSL_MOVE_SPEED    2    /* pixels per frame when both belts run */
#define SSL_ROTATE_SPEED  2    /* angle units per frame (~2.8 deg, full turn ~2.1s) */

typedef struct {
    int x_fp;       /* x position in fixed-point (>> 8 for screen pixels) */
    int y_fp;       /* y position in fixed-point */
    int angle;      /* 0-255: 0=north, 64=east, 128=south, 192=west */
    int reverse;    /* 0=forward, 1=reverse mode */
} SSL;

/* Initialize SSL at a screen position facing north. */
void ssl_init(SSL *ssl, int screen_x, int screen_y);

/* Update SSL based on belt inputs. Call once per frame. */
void ssl_update(SSL *ssl);

/* Render SSL to framebuffer. */
void ssl_render(const SSL *ssl);

/* Get screen X coordinate. */
int ssl_screen_x(const SSL *ssl);

/* Get screen Y coordinate. */
int ssl_screen_y(const SSL *ssl);

#endif
