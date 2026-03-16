#include "tilemap.h"
#include "gu.h"

/* ABGR colors */
#define COLOR_PARKING  0xFF339933u   /* green zone */

/* Sand/mud base palette (ABGR) */
#define SAND_R  0xC4
#define SAND_G  0x94
#define SAND_B  0x64

#define NUM_GROUND_TILES 8

/* --- PRNG (xorshift32) --- */

static unsigned int xor_state;

static unsigned int xor_next(void) {
    xor_state ^= xor_state << 13;
    xor_state ^= xor_state >> 17;
    xor_state ^= xor_state << 5;
    return xor_state;
}

/* --- Pre-generated tile data --- */

static unsigned int ground_tiles[NUM_GROUND_TILES][TILE_SIZE * TILE_SIZE];
static unsigned char tile_variant[MAP_H * MAP_W];
static unsigned char tile_rotation[MAP_H * MAP_W];

static int clamp(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static unsigned int abgr(int r, int g, int b) {
    return 0xFF000000u
         | ((unsigned int)b << 16)
         | ((unsigned int)g << 8)
         | (unsigned int)r;
}

void tilemap_init(unsigned int seed) {
    xor_state = seed ? seed : 0xDEADBEEF;

    for (int t = 0; t < NUM_GROUND_TILES; t++) {
        /* Each tile gets a slight warm/cool/dark/light color bias */
        int bias_r = (int)(xor_next() & 0xF) - 7;   /* -7 to +8 */
        int bias_g = (int)(xor_next() & 0xF) - 7;
        int bias_b = (int)(xor_next() & 0xF) - 7;
        int roughness = 8 + (int)(xor_next() & 0xF); /* 8-23: noise range */

        /* Decide tile personality */
        unsigned int personality = xor_next();
        int has_mud_patch   = (personality & 0x3) == 0;  /* 25% */
        int has_track_line  = (personality & 0xC) == 0;  /* 25% */

        /* Mud patch center (if applicable) */
        int mud_cx = (int)(xor_next() % 12) + 2;
        int mud_cy = (int)(xor_next() % 12) + 2;
        int mud_r  = 3 + (int)(xor_next() & 1);  /* radius 3-4 */

        /* Track line position (horizontal scratch) */
        int track_y = (int)(xor_next() % 14) + 1;

        for (int y = 0; y < TILE_SIZE; y++) {
            for (int x = 0; x < TILE_SIZE; x++) {
                /* Base noise */
                int noise = ((int)(xor_next() & 0x3F) - 32) * roughness / 16;

                int r = SAND_R + bias_r + noise;
                int g = SAND_G + bias_g + noise;
                int b = SAND_B + bias_b + noise;

                /* Pebble: ~5% chance — dark spot */
                unsigned int roll = xor_next();
                if ((roll & 0xFF) < 12) {
                    r -= 35; g -= 25; b -= 15;
                }
                /* Light speck: ~3% — dry/bright spot */
                else if ((roll & 0xFF) < 20) {
                    r += 25; g += 20; b += 15;
                }

                /* Mud patch: darker wet area */
                if (has_mud_patch) {
                    int dx = x - mud_cx;
                    int dy = y - mud_cy;
                    if (dx * dx + dy * dy < mud_r * mud_r) {
                        r -= 30; g -= 20; b -= 10;
                        /* Wet sheen: occasional lighter pixel in mud */
                        if ((xor_next() & 0xFF) < 15) {
                            r += 15; g += 10; b += 5;
                        }
                    }
                }

                /* Track/scratch line: subtle darker horizontal line */
                if (has_track_line && (y == track_y || y == track_y + 1)) {
                    r -= 15; g -= 10; b -= 8;
                }

                ground_tiles[t][y * TILE_SIZE + x] =
                    abgr(clamp(r, 0, 255), clamp(g, 0, 255), clamp(b, 0, 255));
            }
        }
    }

    /* Assign random variant + rotation to each map cell */
    for (int i = 0; i < MAP_H * MAP_W; i++) {
        tile_variant[i]  = xor_next() % NUM_GROUND_TILES;
        tile_rotation[i] = xor_next() & 3;
    }
}

/* --- Rendering --- */

static void rotate_coords(int px, int py, int rot, int *ox, int *oy) {
    switch (rot) {
    case 1:  *ox = TILE_SIZE - 1 - py; *oy = px; break;                       /* 90 CW  */
    case 2:  *ox = TILE_SIZE - 1 - px; *oy = TILE_SIZE - 1 - py; break;       /* 180    */
    case 3:  *ox = py;                 *oy = TILE_SIZE - 1 - px; break;        /* 270 CW */
    default: *ox = px;                 *oy = py; break;                         /* 0      */
    }
}

void tilemap_render(const unsigned char *map) {
    unsigned int *fb = gu_get_draw_buffer();

    for (int ty = 0; ty < MAP_H; ty++) {
        for (int tx = 0; tx < MAP_W; tx++) {
            int idx = ty * MAP_W + tx;
            int x0 = tx * TILE_SIZE;
            int y0 = ty * TILE_SIZE;

            if (map[idx] == TILE_PARKING) {
                /* Flat parking color */
                for (int py = 0; py < TILE_SIZE; py++) {
                    int sy = y0 + py;
                    if (sy >= SCREEN_HEIGHT) break;
                    for (int px = 0; px < TILE_SIZE; px++) {
                        int sx = x0 + px;
                        if (sx >= SCREEN_WIDTH) break;
                        fb[sy * LINE_SIZE + sx] = COLOR_PARKING;
                    }
                }
            } else {
                /* Textured ground tile with rotation */
                int var = tile_variant[idx];
                int rot = tile_rotation[idx];
                const unsigned int *tile = ground_tiles[var];

                for (int py = 0; py < TILE_SIZE; py++) {
                    int sy = y0 + py;
                    if (sy >= SCREEN_HEIGHT) break;
                    for (int px = 0; px < TILE_SIZE; px++) {
                        int sx = x0 + px;
                        if (sx >= SCREEN_WIDTH) break;

                        int rx, ry;
                        rotate_coords(px, py, rot, &rx, &ry);
                        fb[sy * LINE_SIZE + sx] = tile[ry * TILE_SIZE + rx];
                    }
                }
            }
        }
    }
}
