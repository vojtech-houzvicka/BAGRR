#include "playground.h"
#include "../engine/font.h"
#include "../engine/input.h"
#include "../engine/gu.h"
#include "../engine/sprite.h"

/* --- Sprite variants for comparison --- */

/* Side view: 32 old, 32 smart, 48 smart */
#include "../../assets/processed/pg_side_old_32x32.h"
#include "../../assets/processed/pg_side_smart_32x32.h"
#include "../../assets/processed/pg_side_48_48x48.h"

/* Front view: 32 old, 48 smart */
#include "../../assets/processed/pg_front_old_32x32.h"
#include "../../assets/processed/pg_front_48_48x48.h"

/* Back/up view: 32 old, 48 smart */
#include "../../assets/processed/pg_up_old_32x32.h"
#include "../../assets/processed/pg_up_48_48x48.h"

#define COLOR_WHITE   0xFFFFFFFFu
#define COLOR_GREY    0xFF888888u
#define COLOR_YELLOW  0xFF00FFFFu
#define COLOR_DKGREY  0xFF555555u

/* Column X positions for sprites */
#define COL1_X   80    /* 32 old */
#define COL2_X  170    /* 32 smart */
#define COL3_X  280    /* 48 smart */
#define COL4_X  390    /* 48 smart (flip) */

GameState playground_update(void) {
    if (input_pressed(INPUT_BACK))
        return STATE_MENU;
    return STATE_PLAYGROUND;
}

void playground_render(void) {
    /* Title */
    font_draw_centered(4, "SPRITE PLAYGROUND", COLOR_WHITE, 2);

    /* Column headers */
    int hdr_y = 30;
    font_draw_text(COL1_X - 16, hdr_y, "32 OLD",  COLOR_GREY, 1);
    font_draw_text(COL2_X - 20, hdr_y, "32 SMART", COLOR_GREY, 1);
    font_draw_text(COL3_X - 20, hdr_y, "48 SMART", COLOR_GREY, 1);
    font_draw_text(COL4_X - 16, hdr_y, "48 FLIP",  COLOR_GREY, 1);

    /* --- Row 1: SIDE --- */
    int row1_y = 44;
    font_draw_text(4, row1_y + 10, "SIDE", COLOR_YELLOW, 1);

    sprite_blit(pg_side_old_sprite,
                PG_SIDE_OLD_SPRITE_W, PG_SIDE_OLD_SPRITE_H,
                COL1_X, row1_y + 16);

    sprite_blit(pg_side_smart_sprite,
                PG_SIDE_SMART_SPRITE_W, PG_SIDE_SMART_SPRITE_H,
                COL2_X, row1_y + 16);

    sprite_blit(pg_side_48_sprite,
                PG_SIDE_48_SPRITE_W, PG_SIDE_48_SPRITE_H,
                COL3_X, row1_y + 16);

    sprite_blit_flip_h(pg_side_48_sprite,
                       PG_SIDE_48_SPRITE_W, PG_SIDE_48_SPRITE_H,
                       COL4_X, row1_y + 16);

    /* --- Row 2: FRONT --- */
    int row2_y = 114;
    font_draw_text(4, row2_y + 10, "FRONT", COLOR_YELLOW, 1);

    sprite_blit(pg_front_old_sprite,
                PG_FRONT_OLD_SPRITE_W, PG_FRONT_OLD_SPRITE_H,
                COL1_X, row2_y + 16);

    sprite_blit(pg_front_48_sprite,
                PG_FRONT_48_SPRITE_W, PG_FRONT_48_SPRITE_H,
                COL3_X, row2_y + 16);

    /* --- Row 3: BACK --- */
    int row3_y = 184;
    font_draw_text(4, row3_y + 10, "BACK", COLOR_YELLOW, 1);

    sprite_blit(pg_up_old_sprite,
                PG_UP_OLD_SPRITE_W, PG_UP_OLD_SPRITE_H,
                COL1_X, row3_y + 16);

    sprite_blit(pg_up_48_sprite,
                PG_UP_48_SPRITE_W, PG_UP_48_SPRITE_H,
                COL3_X, row3_y + 16);

    /* Footer */
    font_draw_centered(258, "PRESS O TO EXIT", COLOR_DKGREY, 1);
}
