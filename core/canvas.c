#include "canvas.h"

#include "art.h"

static int glyph_index(char ch)
{
    if (ch >= 'a' && ch <= 'z')
        ch = (char)(ch - 'a' + 'A');
    if (ch < 32 || ch >= 96 || font_width[ch - 32] == 0)
        return 0;
    return ch - 32;
}

int canvas_text(Canvas *c, int x, int y, uint16_t color, const char *text)
{
    for (; *text; text++) {
        int g = glyph_index(*text), w = font_width[g];
        const uint8_t *alpha = font_alpha + font_start[g];

        for (int gy = 0; g && gy < FONT_H; gy++) {
            for (int gx = 0; gx < w; gx++) {
                int px = x + gx, py = y + gy, a = alpha[gy * w + gx];

                if (a && px >= 0 && px < c->w && py >= 0 && py < c->h) {
                    uint16_t *p = &c->pixels[py * c->w + px];
                    *p = color_mix(*p, color, (uint32_t)a);
                }
            }
        }
        x += w;
    }
    return x;
}

int canvas_text_width(const char *text)
{
    int w = 0;

    for (; *text; text++)
        w += font_width[glyph_index(*text)];
    return w;
}

#define SOAK 16 // time a pixel takes to reach full strength

void canvas_title(Canvas *top, int from, int to)
{
    const uint16_t *paper = art_top + TITLE_Y * SCREEN_W;
    uint16_t *out = top->pixels + TITLE_Y * SCREEN_W;

    for (int i = 0; i < TITLE_H * SCREEN_W; i++) {
        int when = title_when[i], wet = to - when;

        if (wet <= 0 || from - when >= SOAK || title_cover[i] == 0)
            continue;
        if (wet > SOAK)
            wet = SOAK;
        out[i] = color_mix(paper[i], COL_INK, (uint32_t)(title_cover[i] * wet) / SOAK);
    }
}
