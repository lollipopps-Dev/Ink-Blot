// Font data generated from assets/font.txt by tools/gen_font.py.
#ifndef INKBLOT_FONT_H
#define INKBLOT_FONT_H

#include <stdint.h>

#define FONT_W 5
#define FONT_H 7
#define FONT_FIRST 32
#define FONT_COUNT 64 // ASCII 32..95

// One byte per row, bit 0 is the leftmost pixel.
extern const uint8_t font_rows[FONT_COUNT][FONT_H];

#endif
