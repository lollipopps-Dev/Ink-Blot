#include "video.h"

#include <nds.h>

// Cache-line aligned so that flushing them for DMA is safe.
static uint16_t top_pixels[SCREEN_W * SCREEN_H] ALIGN(32);
static uint16_t bottom_pixels[SCREEN_W * SCREEN_H] ALIGN(32);

Canvas video_top = {top_pixels, SCREEN_W, SCREEN_H};
Canvas video_bottom = {bottom_pixels, SCREEN_W, SCREEN_H};

static u16 *top_vram;
static u16 *bottom_vram;

void video_init(void)
{
    // The main engine has the 3D hardware, so it drives the bottom screen.
    lcdMainOnBottom();
    videoSetMode(MODE_5_3D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG_0x06000000);
    vramSetBankB(VRAM_B_MAIN_BG_0x06020000);
    vramSetBankC(VRAM_C_SUB_BG);
    vramSetBankD(VRAM_D_TEXTURE);
    vramSetBankE(VRAM_E_TEX_PALETTE);

    int bottom = bgInitHidden(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    int top = bgInitHiddenSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    bottom_vram = bgGetGfxPtr(bottom);
    top_vram = bgGetGfxPtr(top);

    // The 3D layer goes in front, and its alpha blends with the painting.
    bgSetPriority(0, 0);
    bgSetPriority(bottom, 1);
    REG_BLDCNT = BLEND_ALPHA | BLEND_SRC_BG0 | BLEND_DST_BG3;

    video_upload(&video_top, 0, SCREEN_H);
    video_upload(&video_bottom, 0, SCREEN_H);
    bgShow(bottom);
    bgShow(top);
}

void video_upload(const Canvas *c, int y, int h)
{
    const uint16_t *src = c->pixels + y * c->w;
    u16 *dst = (c == &video_top) ? top_vram : bottom_vram;
    size_t size = (size_t)(h * c->w) * 2;

    // DMA writes 32 bits at a time. VRAM ignores 8-bit writes.
    DC_FlushRange(src, size);
    dmaCopyWords(3, src, dst + y * c->w, size);
}
