// 15-bit colour drawing into main RAM. Portable: no DS headers here.
#ifndef INKBLOT_CANVAS_H
#define INKBLOT_CANVAS_H

#include <stdint.h>

#define SCREEN_W 256
#define SCREEN_H 192

// DS colour from 0..31 channels. The top bit marks the pixel as visible.
#define COLOR(r, g, b) ((uint16_t)(0x8000 | (b) << 10 | (g) << 5 | (r)))
#define COL_INK COLOR(3, 3, 7)

typedef struct {
    uint16_t *pixels; // w * h, row by row
    int w, h;
} Canvas;

// Blend from a to b. t is 0..32, and 32 gives exactly b.
static inline uint16_t color_mix(uint16_t a, uint16_t b, uint32_t t)
{
    // Red and blue are blended together, with room between them to carry.
    uint32_t rb = ((a & 0x7C1Fu) * (32 - t) + (b & 0x7C1Fu) * t) >> 5 & 0x7C1F;
    uint32_t g = ((a & 0x03E0u) * (32 - t) + (b & 0x03E0u) * t) >> 5 & 0x03E0;

    return (uint16_t)(0x8000 | rb | g);
}

// Smooth-edged text, clipped to the canvas. Lower case is drawn as upper case
// and unknown characters as a space. Returns the x after the last character.
int canvas_text(Canvas *c, int x, int y, uint16_t color, const char *text);
int canvas_text_width(const char *text);

// Advance the title over art_top from one time to a later one, 0..TITLE_END.
// Only pixels still soaking in are touched, so call it with every step.
void canvas_title(Canvas *top, int from, int to);

#endif
