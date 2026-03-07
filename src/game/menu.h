#ifndef GAME_MENU_H
#define GAME_MENU_H

#include "states.h"

/* Returns next GameState each frame.
   Returns STATE_MENU while navigating.
   Returns STATE_PLAYING or STATE_EXIT on confirmation. */
GameState menu_update(void);
void      menu_render(void);

#endif
