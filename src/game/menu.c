#include "menu.h"
#include "../engine/font.h"
#include "../engine/input.h"
#include "../engine/gu.h"

#define MENU_ITEMS     3
#define ITEM_NEW_GAME  0
#define ITEM_PLAYGROUND 1
#define ITEM_EXIT      2

#define COLOR_WHITE   0xFFFFFFFFu
#define COLOR_GREY    0xFF888888u
#define COLOR_YELLOW  0xFF00FFFFu   /* ABGR: full R + full G */

static int selected = 0;

static const char *labels[MENU_ITEMS] = { "NEW GAME", "PLAYGROUND", "EXIT" };

GameState menu_update(void) {
    if (input_pressed(INPUT_UP))
        selected = (selected - 1 + MENU_ITEMS) % MENU_ITEMS;
    if (input_pressed(INPUT_DOWN))
        selected = (selected + 1) % MENU_ITEMS;
    if (input_pressed(INPUT_CONFIRM)) {
        if (selected == ITEM_NEW_GAME)   return STATE_PLAYING;
        if (selected == ITEM_PLAYGROUND) return STATE_PLAYGROUND;
        if (selected == ITEM_EXIT)       return STATE_EXIT;
    }
    return STATE_MENU;
}

void menu_render(void) {
    const int title_scale = 3;
    const int sub_scale   = 1;
    const int item_scale  = 2;

    const int title_y = 60;
    const int sub_y   = title_y + FONT_CHAR_H * title_scale + 10;
    const int items_y = sub_y   + FONT_CHAR_H * sub_scale   + 36;
    const int row_h   = FONT_CHAR_H * item_scale + 12;

    font_draw_centered(title_y, "BAGRR",                  COLOR_WHITE,  title_scale);
    font_draw_centered(sub_y,   "- THE EXCAVATOR GAME -", COLOR_GREY,   sub_scale);

    for (int i = 0; i < MENU_ITEMS; i++) {
        int y = items_y + i * row_h;
        unsigned int color = (i == selected) ? COLOR_WHITE : COLOR_GREY;

        /* Measure label width to align cursor */
        int len = 0;
        const char *p = labels[i];
        while (*p++) len++;
        int text_w = len * FONT_CHAR_W * item_scale;
        int text_x = (SCREEN_WIDTH - text_w) / 2;

        font_draw_text(text_x, y, labels[i], color, item_scale);

        if (i == selected)
            font_draw_char(text_x - FONT_CHAR_W * item_scale - 6, y,
                           '>', COLOR_YELLOW, item_scale);
    }
}
