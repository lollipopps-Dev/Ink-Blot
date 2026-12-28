#include <string.h>

#include "canvas.h"
#include "test.h"

#define W 40
#define H 20
#define GUARD 0xAA

// The canvas sits between guard bytes, so writes outside it are noticed.
static uint8_t memory[W + W * H + W];
static Canvas canvas = {memory + W, W, H};

static void reset(void)
{
    memset(memory, GUARD, sizeof(memory));
    memset(canvas.pixels, COL_PAPER, W * H);
}

static int count(uint8_t color)
{
    int n = 0;
    for (int i = 0; i < W * H; i++)
        n += canvas.pixels[i] == color;
    return n;
}

static int guards_ok(void)
{
    for (int i = 0; i < W; i++)
        if (memory[i] != GUARD || memory[W + W * H + i] != GUARD)
            return 0;
    return 1;
}

static uint8_t at(int x, int y)
{
    return canvas.pixels[y * W + x];
}

void test_canvas(void)
{
    // Fill covers exactly the rectangle asked for.
    reset();
    canvas_fill(&canvas, 3, 4, 5, 6, COL_INK);
    CHECK(count(COL_INK) == 30);
    CHECK(at(3, 4) == COL_INK && at(7, 9) == COL_INK);
    CHECK(at(2, 4) == COL_PAPER && at(8, 9) == COL_PAPER);

    // Fill clips on every side, and ignores empty or outside rectangles.
    reset();
    canvas_fill(&canvas, -5, -5, 7, 7, COL_INK);
    canvas_fill(&canvas, W - 2, H - 2, 9, 9, COL_RED);
    CHECK(count(COL_INK) == 4 && count(COL_RED) == 4);
    canvas_fill(&canvas, W, 0, 5, 5, COL_FAINT);
    canvas_fill(&canvas, -9, 0, 5, 5, COL_FAINT);
    canvas_fill(&canvas, 0, H, 5, 5, COL_FAINT);
    canvas_fill(&canvas, 5, 5, 0, 5, COL_FAINT);
    CHECK(count(COL_FAINT) == 0);
    CHECK(guards_ok());

    // Frame draws only the outline.
    reset();
    canvas_frame(&canvas, 1, 1, 10, 8, COL_INK);
    CHECK(count(COL_INK) == 2 * 10 + 2 * 6);
    CHECK(at(5, 4) == COL_PAPER);

    // Text matches assets/font.txt, is not mirrored, and scales.
    reset();
    canvas_text(&canvas, 0, 0, 1, COL_INK, "L");
    CHECK(count(COL_INK) == 11);
    CHECK(at(0, 0) == COL_INK && at(4, 6) == COL_INK && at(4, 0) == COL_PAPER);
    canvas_fill(&canvas, 0, 0, W, H, COL_PAPER);
    canvas_text(&canvas, 0, 0, 2, COL_INK, "l");
    CHECK(count(COL_INK) == 44);

    // Text clips, and characters without a glyph are blank.
    reset();
    canvas_text(&canvas, -3, -3, 3, COL_INK, "WWWWWWWW");
    canvas_text(&canvas, W - 2, H - 2, 1, COL_INK, "W");
    CHECK(guards_ok());
    reset();
    canvas_text(&canvas, 0, 0, 1, COL_INK, " \x01\x7f\xff~");
    CHECK(count(COL_INK) == 0);

    CHECK(canvas_text_width("", 1) == 0);
    CHECK(canvas_text_width("A", 1) == 5);
    CHECK(canvas_text_width("AB", 2) == 22);
}
