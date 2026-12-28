#include "video.h"

#include <nds.h>

// Cache-line aligned so that flushing them for DMA is safe.
static uint8_t top_pixels[SCREEN_W * SCREEN_H] ALIGN(32);
static uint8_t bottom_pixels[SCREEN_W * SCREEN_H] ALIGN(32);

Canvas video_top = {top_pixels, SCREEN_W, SCREEN_H};
Canvas video_bottom = {bottom_pixels, SCREEN_W, SCREEN_H};

static u16 *top_vram;
static u16 *bottom_vram;

static const u16 palette[COL_COUNT] = {
    [COL_PAPER] = RGB15(31, 30, 27),
    [COL_INK] = RGB15(4, 4, 8),
    [COL_RED] = RGB15(27, 5, 5),
    [COL_FAINT] = RGB15(26, 25, 21),
};

void video_init(void)
{
    // The main engine drives the bottom screen, where the game is played.
    lcdMainOnBottom();
    videoSetMode(MODE_5_2D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    int bottom = bgInitHidden(3, BgType_Bmp8, BgSize_B8_256x256, 0, 0);
    int top = bgInitHiddenSub(3, BgType_Bmp8, BgSize_B8_256x256, 0, 0);
    bottom_vram = bgGetGfxPtr(bottom);
    top_vram = bgGetGfxPtr(top);

    // Palette entry 0 is also the backdrop, so empty areas look like paper.
    for (int i = 0; i < COL_COUNT; i++) {
        BG_PALETTE[i] = palette[i];
        BG_PALETTE_SUB[i] = palette[i];
    }

    video_upload(&video_top, 0, SCREEN_H);
    video_upload(&video_bottom, 0, SCREEN_H);
    bgShow(bottom);
    bgShow(top);
}

void video_upload(const Canvas *c, int y, int h)
{
    const uint8_t *src = c->pixels + y * c->w;
    u16 *dst = (c == &video_top) ? top_vram : bottom_vram;
    size_t size = (size_t)(h * c->w);

    // DMA writes 32 bits at a time. VRAM ignores 8-bit writes.
    DC_FlushRange(src, size);
    dmaCopyWords(3, src, dst + y * c->w / 2, size);
}
