#include "level.h"
#include "ssl.h"
#include "../engine/tilemap.h"
#include "../engine/font.h"
#include "../engine/input.h"

/* Level 1 map: empty field with parking zone at bottom-right */
static const unsigned char level1_map[MAP_H * MAP_W] = {
    /* Row 0 */  0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 1 */  0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 2 */  0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 3 */  0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 4 */  0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 5 */  0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 6 */  0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 7 */  0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 8 */  0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 9 */  0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 10 */ 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 11 */ 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 12 */ 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,
    /* Row 13 */ 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,1,1,1,
    /* Row 14 */ 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,1,1,1,
    /* Row 15 */ 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,1,1,1,
    /* Row 16 */ 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,1,1,1,
};

/* SSL start: top-left area */
#define SSL_START_X  60
#define SSL_START_Y  50

static SSL ssl;

void level_init(void) {
    tilemap_init(0xBAD00DAD);
    ssl_init(&ssl, SSL_START_X, SSL_START_Y);
}

static int check_parking(void) {
    /* Check if SSL center is on a parking tile */
    int tx = ssl_screen_x(&ssl) / TILE_SIZE;
    int ty = ssl_screen_y(&ssl) / TILE_SIZE;
    if (tx >= 0 && tx < MAP_W && ty >= 0 && ty < MAP_H) {
        return level1_map[ty * MAP_W + tx] == TILE_PARKING;
    }
    return 0;
}

GameState level_update(void) {
    ssl_update(&ssl);
    if (check_parking())
        return STATE_LEVEL_COMPLETE;
    return STATE_PLAYING;
}

void level_render(void) {
    tilemap_render(level1_map);
    ssl_render(&ssl);

    /* Shovel HUD */
    if (input_held(INPUT_SHOVEL_UP))
        font_draw_text(4, 4, "SHOVEL UP", 0xFF00FFFFu, 1);
    else if (input_held(INPUT_SHOVEL_DOWN))
        font_draw_text(4, 4, "SHOVEL DOWN", 0xFF00FFFFu, 1);
}

GameState level_complete_update(void) {
    if (input_pressed(INPUT_CONFIRM))
        return STATE_MENU;
    return STATE_LEVEL_COMPLETE;
}

void level_complete_render(void) {
    font_draw_centered(100, "LEVEL COMPLETE!", 0xFFFFFFFFu, 3);
    font_draw_centered(160, "PRESS X TO CONTINUE", 0xFF888888u, 1);
}
