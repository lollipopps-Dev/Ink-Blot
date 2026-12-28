#include <nds.h>
#include <stdio.h>
#include <string.h>

#include "art.h"
#include "canvas.h"
#include "stage.h"
#include "version.h"
#include "video.h"

// Milestone 1 boot check. The readout goes away when drawing arrives.
#define READOUT_X 8
#define READOUT_Y 6
#define ROW_H 13
#define READOUT_H (2 * ROW_H)

#define TITLE_DELAY 40 // frames before the title starts to appear

static void draw_readout(u32 keys, const touchPosition *touch, int fps)
{
    static const struct { u32 key; const char *name; } names[] = {
        {KEY_UP, "UP "}, {KEY_DOWN, "DOWN "}, {KEY_LEFT, "LEFT "},
        {KEY_RIGHT, "RIGHT "}, {KEY_A, "A "}, {KEY_B, "B "},
        {KEY_START, "START "}, {KEY_SELECT, "SELECT "},
    };
    char line[32];

    memcpy(video_bottom.pixels + READOUT_Y * SCREEN_W,
           art_bottom + READOUT_Y * SCREEN_W, READOUT_H * SCREEN_W * 2);

    if (keys & KEY_TOUCH)
        snprintf(line, sizeof(line), "TOUCH %d, %d", touch->px, touch->py);
    else
        snprintf(line, sizeof(line), "TOUCH THE PAPER");
    canvas_text(&video_bottom, READOUT_X, READOUT_Y, COL_INK, line);

    snprintf(line, sizeof(line), "%d FPS", fps);
    canvas_text(&video_bottom, SCREEN_W - READOUT_X - canvas_text_width(line),
                READOUT_Y, COL_INK, line);

    int x = READOUT_X;
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
        if (keys & names[i].key)
            x = canvas_text(&video_bottom, x, READOUT_Y + ROW_H, COL_INK, names[i].name);
}

int main(void)
{
    static const char version[] = "V" GAME_VERSION;
    touchPosition touch = {0};
    u32 frames = 0;
    int fps = 0, title = -TITLE_DELAY;

    memcpy(video_top.pixels, art_top, SCREEN_W * SCREEN_H * 2);
    memcpy(video_bottom.pixels, art_bottom, SCREEN_W * SCREEN_H * 2);
    canvas_text(&video_top, SCREEN_W - 8 - canvas_text_width(version),
                SCREEN_H - 18, COL_INK, version);
    video_init();
    stage_init();
    cpuStartTiming(0);

    while (1) {
        scanKeys();
        u32 keys = keysHeld();
        if (keys & KEY_TOUCH)
            touchRead(&touch);

        // Count frames against a hardware timer, so dropped frames show up.
        frames++;
        u32 ticks = cpuGetTiming();
        if (ticks >= BUS_CLOCK) {
            fps = (int)(((u64)frames * BUS_CLOCK + ticks / 2) / ticks);
            frames = 0;
            cpuStartTiming(0);
        }

        bool revealing = title < TITLE_END;
        if (revealing) {
            canvas_title(&video_top, title, title + 2);
            title += 2;
        }
        draw_readout(keys, &touch, fps);
        stage_frame((keys & KEY_TOUCH) != 0, touch.px, touch.py);

        swiWaitForVBlank();
        video_upload(&video_bottom, READOUT_Y, READOUT_H);
        if (revealing)
            video_upload(&video_top, TITLE_Y, TITLE_H);
    }
}
