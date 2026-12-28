#include <nds.h>
#include <stdio.h>

#include "canvas.h"
#include "version.h"
#include "video.h"

// Milestone 1 boot check. The readout goes away when drawing arrives.
#define READOUT_X 24
#define READOUT_Y 104
#define ROW_H 14
#define READOUT_ROWS 5

static void centered(Canvas *c, int y, int scale, uint8_t color, const char *text)
{
    canvas_text(c, (c->w - canvas_text_width(text, scale)) / 2, y, scale, color, text);
}

static void readout_row(int row, const char *text)
{
    canvas_text(&video_bottom, READOUT_X, READOUT_Y + row * ROW_H, 1, COL_INK, text);
}

static void draw_static(void)
{
    canvas_frame(&video_top, 4, 4, SCREEN_W - 8, SCREEN_H - 8, COL_INK);
    centered(&video_top, 60, 4, COL_INK, "INK BLOT");
    canvas_fill(&video_top, 32, 98, SCREEN_W - 64, 3, COL_RED);
    centered(&video_top, 116, 1, COL_INK, "TOP SCREEN OK");
    centered(&video_top, 132, 1, COL_INK, "V" GAME_VERSION);

    canvas_frame(&video_bottom, 4, 4, SCREEN_W - 8, SCREEN_H - 8, COL_INK);
    centered(&video_bottom, 36, 2, COL_INK, "BOTTOM SCREEN OK");
    centered(&video_bottom, 68, 1, COL_INK, "TOUCH THE SCREEN AND PRESS BUTTONS");
    canvas_fill(&video_bottom, READOUT_X, 90, SCREEN_W - 2 * READOUT_X, 1, COL_FAINT);
}

static void draw_readout(u32 keys, const touchPosition *touch, int fps, u32 seconds)
{
    static const struct { u32 key; const char *name; } names[] = {
        {KEY_UP, "UP "}, {KEY_DOWN, "DOWN "}, {KEY_LEFT, "LEFT "},
        {KEY_RIGHT, "RIGHT "}, {KEY_A, "A "}, {KEY_B, "B "},
        {KEY_START, "START "}, {KEY_SELECT, "SELECT "},
    };
    char line[64];

    canvas_fill(&video_bottom, READOUT_X, READOUT_Y, SCREEN_W - READOUT_X - 8,
                READOUT_ROWS * ROW_H, COL_PAPER);

    if (keys & KEY_TOUCH)
        snprintf(line, sizeof(line), "TOUCH: %d, %d", touch->px, touch->py);
    else
        snprintf(line, sizeof(line), "TOUCH: -");
    readout_row(0, line);

    // All eight names together still fit on one row.
    readout_row(1, "BUTTONS:");
    int n = 0;
    line[0] = '\0';
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
        if (keys & names[i].key)
            n += snprintf(line + n, sizeof(line) - (size_t)n, "%s", names[i].name);
    readout_row(2, line);

    snprintf(line, sizeof(line), "FPS: %d", fps);
    readout_row(3, line);
    snprintf(line, sizeof(line), "SECONDS: %lu", (unsigned long)seconds);
    readout_row(4, line);
}

int main(void)
{
    touchPosition touch = {0};
    u32 frames = 0, seconds = 0, ticks = 0;
    int fps = 0;

    draw_static();
    video_init();
    cpuStartTiming(0);

    while (1) {
        scanKeys();
        u32 keys = keysHeld();
        if (keys & KEY_TOUCH)
            touchRead(&touch);

        // Count frames against a hardware timer, so dropped frames show up.
        frames++;
        ticks = cpuGetTiming();
        if (ticks >= BUS_CLOCK) {
            fps = (int)(((u64)frames * BUS_CLOCK + ticks / 2) / ticks);
            seconds++;
            frames = 0;
            cpuStartTiming(0);
        }

        draw_readout(keys, &touch, fps, seconds);
        swiWaitForVBlank();
        video_upload(&video_bottom, READOUT_Y, READOUT_ROWS * ROW_H);
    }
}
