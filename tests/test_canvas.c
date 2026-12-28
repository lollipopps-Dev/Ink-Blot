#include <string.h>

#include "art.h"
#include "canvas.h"
#include "test.h"

#define W 40
#define H 20
#define GUARD 0xAAAA
#define WHITE COLOR(31, 31, 31)
#define BLACK COLOR(0, 0, 0)

// The canvas sits between guard rows, so writes outside it are noticed.
static uint16_t memory[W + W * H + W];
static Canvas canvas = {memory + W, W, H};

static void reset(void)
{
    for (int i = 0; i < W + W * H + W; i++)
        memory[i] = i >= W && i < W + W * H ? WHITE : GUARD;
}

static int changed(void)
{
    int n = 0;
    for (int i = 0; i < W * H; i++)
        n += canvas.pixels[i] != WHITE;
    return n;
}

static int guards_ok(void)
{
    for (int i = 0; i < W; i++)
        if (memory[i] != GUARD || memory[W + W * H + i] != GUARD)
            return 0;
    return 1;
}

static void test_mix(void)
{
    // Ends are exact, and channels never leak into each other.
    int bad = 0;
    for (uint32_t t = 0; t <= 32; t++) {
        for (int a = 0; a < 32; a++) {
            for (int b = 0; b < 32; b++) {
                int m = (int)((unsigned)a * (32 - t) + (unsigned)b * t) >> 5;
                bad += color_mix(COLOR(a, b, a), COLOR(b, b, b), t) != COLOR(m, b, m);
                bad += color_mix(COLOR(0, a, 31), COLOR(0, b, 31), t) != COLOR(0, m, 31);
            }
        }
    }
    CHECK(bad == 0);
    CHECK(color_mix(0, BLACK, 0) == BLACK); // always visible
}

static void test_text(void)
{
    // Solid strokes, soft edges, and "L" is not mirrored.
    reset();
    int end = canvas_text(&canvas, 0, 0, BLACK, "L");
    int soft = 0;
    for (int i = 0; i < W * H; i++)
        soft += canvas.pixels[i] != WHITE && canvas.pixels[i] != BLACK;
    CHECK(changed() > 0 && soft > 0);
    CHECK(end == canvas_text_width("L"));
    CHECK(canvas.pixels[3 * W + 1] != WHITE);
    CHECK(canvas.pixels[3 * W + 4] == WHITE);

    // Lower case looks the same as upper case.
    static uint16_t upper[W * H];
    memcpy(upper, canvas.pixels, sizeof(upper));
    reset();
    canvas_text(&canvas, 0, 0, BLACK, "l");
    CHECK(memcmp(upper, canvas.pixels, sizeof(upper)) == 0);

    // Clipping, and characters without a glyph are blank.
    reset();
    canvas_text(&canvas, -3, -3, BLACK, "WWWWWWWW");
    canvas_text(&canvas, W - 2, H - 2, BLACK, "W");
    CHECK(guards_ok());
    reset();
    canvas_text(&canvas, 0, 0, BLACK, " \x01\x7f\xff~");
    CHECK(changed() == 0);

    CHECK(canvas_text_width("") == 0);
    CHECK(canvas_text_width("AB") == canvas_text_width("A") + canvas_text_width("B"));
}

static void test_title(void)
{
    static uint16_t pixels[SCREEN_W * SCREEN_H], final[SCREEN_W * SCREEN_H];
    Canvas top = {pixels, SCREEN_W, SCREEN_H};
    size_t rows = SCREEN_W * 2;

    // Nothing at time 0, and nothing outside its rows at the end.
    memcpy(pixels, art_top, sizeof(pixels));
    canvas_title(&top, 0, 0);
    CHECK(memcmp(pixels, art_top, sizeof(pixels)) == 0);
    canvas_title(&top, 0, TITLE_END);
    CHECK(memcmp(pixels, art_top, sizeof(pixels)) != 0);
    CHECK(memcmp(pixels, art_top, TITLE_Y * rows) == 0);
    CHECK(memcmp(pixels + (TITLE_Y + TITLE_H) * SCREEN_W,
                 art_top + (TITLE_Y + TITLE_H) * SCREEN_W,
                 (SCREEN_H - TITLE_Y - TITLE_H) * rows) == 0);

    // The animated reveal ends on the same picture, already complete.
    memcpy(final, pixels, sizeof(final));
    memcpy(pixels, art_top, sizeof(pixels));
    for (int t = 0; t < TITLE_END; t += 2)
        canvas_title(&top, t, t + 2);
    CHECK(memcmp(pixels, final, sizeof(final)) == 0);
    canvas_title(&top, TITLE_END, TITLE_END + 50);
    CHECK(memcmp(pixels, final, sizeof(final)) == 0);
}

void test_canvas(void)
{
    test_mix();
    test_text();
    test_title();
}
