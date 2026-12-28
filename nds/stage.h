// Animated 3D-hardware layer of the boot scene: Blot and wet ink.
#ifndef INKBLOT_STAGE_H
#define INKBLOT_STAGE_H

#include <stdbool.h>

void stage_init(void);

// Advance one frame and draw it. x, y is the stylus, used while touching.
void stage_frame(bool touching, int x, int y);

#endif
