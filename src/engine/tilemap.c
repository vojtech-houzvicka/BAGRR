#include "tilemap.h"
#include "gu.h"

/* ABGR colors */
#define COLOR_GROUND   0xFF6494C4u   /* sandy brown: R=0xC4 G=0x94 B=0x64 */
#define COLOR_PARKING  0xFF339933u   /* green zone:  R=0x33 G=0x99 B=0x33 */

void tilemap_render(const unsigned char *map) {
    unsigned int *fb = gu_get_draw_buffer();

    for (int ty = 0; ty < MAP_H; ty++) {
        for (int tx = 0; tx < MAP_W; tx++) {
            unsigned int color;
            switch (map[ty * MAP_W + tx]) {
            case TILE_PARKING: color = COLOR_PARKING; break;
            default:           color = COLOR_GROUND;  break;
            }

            int x0 = tx * TILE_SIZE;
            int y0 = ty * TILE_SIZE;

            for (int py = 0; py < TILE_SIZE; py++) {
                int sy = y0 + py;
                if (sy >= SCREEN_HEIGHT) break;
                for (int px = 0; px < TILE_SIZE; px++) {
                    int sx = x0 + px;
                    if (sx >= SCREEN_WIDTH) break;
                    fb[sy * LINE_SIZE + sx] = color;
                }
            }
        }
    }
}
