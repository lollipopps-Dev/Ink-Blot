// Both screens as 8-bit bitmaps. Draw into the canvases in main RAM, then
// upload the rows that changed.
#ifndef INKBLOT_VIDEO_H
#define INKBLOT_VIDEO_H

#include "canvas.h"

extern Canvas video_top;
extern Canvas video_bottom;

void video_init(void);

// Copy h rows starting at y to VRAM. Call during VBlank to avoid tearing.
void video_upload(const Canvas *c, int y, int h);

#endif
