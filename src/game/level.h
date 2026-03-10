#ifndef GAME_LEVEL_H
#define GAME_LEVEL_H

#include "states.h"

/* Initialize the level (SSL position, load map). Call once on STATE_PLAYING entry. */
void level_init(void);

/* Update game logic. Returns next state. */
GameState level_update(void);

/* Render the level (tilemap + SSL). */
void level_render(void);

/* Update win screen. Returns next state. */
GameState level_complete_update(void);

/* Render win screen. */
void level_complete_render(void);

#endif
