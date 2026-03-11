#ifndef ENGINE_SPRITE_H
#define ENGINE_SPRITE_H

/* Render a sprite centered at (cx, cy) rotated to face `angle`.
 *
 * data       — pixel array in PSP ABGR format (w * h entries, row-major)
 * w, h       — sprite dimensions in pixels (must be power of two for textures)
 * cx, cy     — screen position of sprite center
 * angle      — current facing angle (0-255, same scale as math_utils)
 * base_angle — direction the sprite faces in the source image (e.g. ANGLE_S)
 *
 * Transparent pixels (alpha == 0) are skipped.
 */
void sprite_render(const unsigned int *data, int w, int h,
                   int cx, int cy, int angle, int base_angle);

#endif
