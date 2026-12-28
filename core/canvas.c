#include "canvas.h"

#include <string.h>

#include "font.h"

void canvas_fill(Canvas *c, int x, int y, int w, int h, uint8_t color)
{
    int x1 = x + w, y1 = y + h;

    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 > c->w) x1 = c->w;
    if (y1 > c->h) y1 = c->h;
    if (x >= x1) return;

    for (; y < y1; y++)
        memset(c->pixels + y * c->w + x, color, (size_t)(x1 - x));
}

void canvas_frame(Canvas *c, int x, int y, int w, int h, uint8_t color)
{
    canvas_fill(c, x, y, w, 1, color);
    canvas_fill(c, x, y + h - 1, w, 1, color);
    canvas_fill(c, x, y, 1, h, color);
    canvas_fill(c, x + w - 1, y, 1, h, color);
}

static const uint8_t *glyph(char ch)
{
    if (ch >= 'a' && ch <= 'z')
        ch = (char)(ch - 'a' + 'A');
    if (ch < FONT_FIRST || ch >= FONT_FIRST + FONT_COUNT)
        ch = ' ';
    return font_rows[ch - FONT_FIRST];
}

void canvas_text(Canvas *c, int x, int y, int scale, uint8_t color,
                 const char *text)
{
    for (; *text; text++, x += (FONT_W + 1) * scale) {
        const uint8_t *rows = glyph(*text);

        for (int gy = 0; gy < FONT_H; gy++)
            for (int gx = 0; gx < FONT_W; gx++)
                if (rows[gy] >> gx & 1)
                    canvas_fill(c, x + gx * scale, y + gy * scale,
                                scale, scale, color);
    }
}

int canvas_text_width(const char *text, int scale)
{
    int n = (int)strlen(text);

    return n ? (n * (FONT_W + 1) - 1) * scale : 0;
}
