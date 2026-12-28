// 8-bit paletted drawing into main RAM. Portable: no DS headers here.
#ifndef INKBLOT_CANVAS_H
#define INKBLOT_CANVAS_H

#include <stdint.h>

#define SCREEN_W 256
#define SCREEN_H 192

// Palette indices shared by both screens.
enum {
    COL_PAPER = 0,
    COL_INK,
    COL_RED,
    COL_FAINT,
    COL_COUNT
};

typedef struct {
    uint8_t *pixels; // w * h bytes, row by row
    int w, h;
} Canvas;

// Everything below clips to the canvas edges.
void canvas_fill(Canvas *c, int x, int y, int w, int h, uint8_t color);
void canvas_frame(Canvas *c, int x, int y, int w, int h, uint8_t color);

// Lower case is drawn as upper case. Unknown characters are left blank.
void canvas_text(Canvas *c, int x, int y, int scale, uint8_t color,
                 const char *text);
int canvas_text_width(const char *text, int scale);

#endif
