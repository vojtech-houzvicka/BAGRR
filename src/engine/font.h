#ifndef ENGINE_FONT_H
#define ENGINE_FONT_H

/* Glyph dimensions in pixels (before scaling) */
#define FONT_CHAR_W  8
#define FONT_CHAR_H  8

/* Draw a single ASCII character at (x, y).
   color: ABGR 32-bit  |  scale: integer (1=8px, 2=16px, 3=24px) */
void font_draw_char(int x, int y, char c,
                    unsigned int color, int scale);

/* Draw a null-terminated ASCII string. */
void font_draw_text(int x, int y, const char *str,
                    unsigned int color, int scale);

/* Draw string horizontally centered at the given y. */
void font_draw_centered(int y, const char *str,
                        unsigned int color, int scale);

#endif
