// Art painted at build time by tools/gen_font.py and tools/gen_scene.py.
#ifndef INKBLOT_ART_H
#define INKBLOT_ART_H

#include <stdint.h>

#define FONT_H 12
#define TITLE_Y 56 // the title covers these rows of the top screen
#define TITLE_H 80
#define TITLE_END 256 // reveal time at which the title is finished

// ASCII 32..95. Coverage is 0..32.
extern const uint8_t font_alpha[];
extern const uint16_t font_start[64];
extern const uint8_t font_width[64];

// Full screens, 256x192, 15-bit colour.
extern const uint16_t art_top[];
extern const uint16_t art_bottom[];

// Title ink: coverage 0..32, and the time 0..255 at which ink arrives.
extern const uint8_t title_cover[];
extern const uint8_t title_when[];

// 3D textures. Body is A3I5, the others are A5I3.
extern const uint8_t tex_body[];   // 64x64
extern const uint8_t tex_bloom[];  // 64x64
extern const uint8_t tex_dot[];    // 32x32
extern const uint8_t tex_shadow[]; // 32x32
extern const uint16_t pal_body[32];
extern const uint16_t pal_pigment[8];
extern const uint16_t pal_white[8];

#endif
