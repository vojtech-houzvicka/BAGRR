#ifndef ENGINE_TILEMAP_H
#define ENGINE_TILEMAP_H

#define TILE_SIZE    16
#define MAP_W        30    /* 480 / 16 */
#define MAP_H        17    /* 272 / 16 */

#define TILE_GROUND   0
#define TILE_PARKING  1

/* Render the tile map to the framebuffer. */
void tilemap_render(const unsigned char *map);

#endif
