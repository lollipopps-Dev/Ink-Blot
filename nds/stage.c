#include "stage.h"

#include <nds.h>
#include <stdlib.h>

#include "art.h"

// Positions are fixed point with 64 steps per pixel, which gives smooth
// sub-pixel motion and fits the 3D hardware's 16-bit vertices.
#define PX(n) ((n) * 64)

#define BLOT_X PX(128)
#define FLOOR_Y PX(156)
#define BODY_W PX(66)
#define BODY_H PX(68)
#define GRID 6

#define BLOOMS 20
#define BLOOM_LIFE 90
#define DROPS 24

typedef struct { int x, y, size, turn, age; } Bloom;
typedef struct { int x, y, vx, vy, size; } Drop;

static int tex_ids[5];
enum { T_BODY, T_BLOOM, T_DOT, T_SHADOW, T_WHITE };

static Bloom blooms[BLOOMS];
static Drop drops[DROPS];
static int next_bloom, next_drop;
static int frame;
static int look_x, look_y;   // eye offset
static int lean, lean_speed; // jelly spring
static int depth;            // keeps draw order, each quad nearer than the last

static void load(int slot, int type, int size, const uint8_t *pixels,
                 const uint16_t *palette, int colors)
{
    glBindTexture(0, tex_ids[slot]);
    glTexImage2D(0, 0, type, size, size, 0, TEXGEN_TEXCOORD, pixels);
    glColorTableEXT(0, 0, (uint16_t)colors, 0, 0, palette);
}

void stage_init(void)
{
    glInit();
    glEnable(GL_TEXTURE_2D | GL_BLEND | GL_ANTIALIAS);
    glClearColor(0, 0, 0, 0); // transparent, so the painting shows through
    glClearPolyID(63);
    glClearDepth(GL_MAX_DEPTH);
    glViewport(0, 0, 255, 191);

    glGenTextures(5, tex_ids);
    load(T_BODY, GL_RGB32_A3, TEXTURE_SIZE_64, tex_body, pal_body, 32);
    load(T_BLOOM, GL_RGB8_A5, TEXTURE_SIZE_64, tex_bloom, pal_pigment, 8);
    load(T_DOT, GL_RGB8_A5, TEXTURE_SIZE_32, tex_dot, pal_pigment, 8);
    load(T_SHADOW, GL_RGB8_A5, TEXTURE_SIZE_32, tex_shadow, pal_pigment, 8);
    load(T_WHITE, GL_RGB8_A5, TEXTURE_SIZE_32, tex_dot, pal_white, 8);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrthof32(0, PX(256), PX(192), 0, -inttof32(1), inttof32(1));
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    for (int i = 0; i < BLOOMS; i++)
        blooms[i].age = BLOOM_LIFE;
}

static void vertex(int x, int y, int u, int v)
{
    glTexCoord2t16(inttot16(u), inttot16(v));
    glVertex3v16((v16)x, (v16)y, (v16)depth);
}

static void begin(int slot, int alpha, int id)
{
    glBindTexture(0, tex_ids[slot]);
    glPolyFmt(POLY_ALPHA(alpha) | POLY_CULL_NONE | POLY_ID(id));
    glBegin(GL_QUADS);
    glColor3b(255, 255, 255);
    depth += 8;
}

// Textured quad centred on x, y. turn is a binary angle.
static void sprite(int slot, int tex, int x, int y, int w, int h, int turn,
                   int alpha, int id)
{
    int c = cosLerp((s16)turn), s = sinLerp((s16)turn);
    int ax = (w / 2 * c) >> 12, ay = (w / 2 * s) >> 12;
    int bx = -((h / 2 * s) >> 12), by = (h / 2 * c) >> 12;

    begin(slot, alpha, id);
    vertex(x - ax - bx, y - ay - by, 0, 0);
    vertex(x - ax + bx, y - ay + by, 0, tex);
    vertex(x + ax + bx, y + ay + by, tex, tex);
    vertex(x + ax - bx, y + ay - by, tex, 0);
    glEnd();
}

static void add_bloom(int x, int y, int size)
{
    blooms[next_bloom] = (Bloom){x, y, size, rand() & 0x7FFF, 0};
    next_bloom = (next_bloom + 1) % BLOOMS;
}

static void add_drops(int x, int y)
{
    for (int i = 0; i < 8; i++) {
        drops[next_drop] = (Drop){x, y, rand() % 260 - 130, -(rand() % 200) - 40,
                                  PX(3) + rand() % PX(5)};
        next_drop = (next_drop + 1) % DROPS;
    }
}

static void update_ink(bool touching, int x, int y)
{
    static bool was_touching;

    if (touching && !was_touching) {
        add_bloom(x, y, PX(62));
        add_drops(x, y);
        lean_speed += x < BLOT_X ? 90 : -90; // startled
    } else if (touching && frame % 5 == 0) {
        add_bloom(x, y, PX(26) + rand() % PX(16));
    }
    was_touching = touching;

    for (int i = 0; i < BLOOMS; i++)
        if (blooms[i].age < BLOOM_LIFE)
            blooms[i].age++;

    for (int i = 0; i < DROPS; i++) {
        Drop *d = &drops[i];
        if (d->size == 0)
            continue;
        d->x += d->vx;
        d->y += d->vy;
        d->vy += 9;
        if (d->y > FLOOR_Y + PX(4)) {
            add_bloom(d->x, FLOOR_Y + PX(4), d->size * 3);
            d->size = 0;
        } else if (d->x < 0 || d->x > PX(256)) {
            d->size = 0; // also keeps vertices in range
        }
    }
}

static void draw_ink(void)
{
    for (int i = 0; i < BLOOMS; i++) {
        const Bloom *b = &blooms[i];
        int left = BLOOM_LIFE - b->age;

        if (left <= 0)
            continue;
        // Spreads fast, then settles while it dries.
        int dry = left * left / BLOOM_LIFE;
        int size = b->size * (BLOOM_LIFE - dry * 7 / 10) / BLOOM_LIFE;
        int alpha = left > 40 ? 26 : 1 + left * 25 / 40;
        sprite(T_BLOOM, 64, b->x, b->y, size, size, b->turn, alpha, 10 + i);
    }
    for (int i = 0; i < DROPS; i++)
        if (drops[i].size)
            sprite(T_DOT, 32, drops[i].x, drops[i].y, drops[i].size,
                   drops[i].size, 0, 31, 32 + i);
}

static void draw_eye(int x, int y, int open)
{
    sprite(T_WHITE, 32, x, y, PX(12), PX(15) * open / 16, 0, 31, 6);
    if (open > 5)
        sprite(T_DOT, 32, x + look_x, y + look_y, PX(7), PX(8) * open / 16, 0, 31, 7);
}

static void draw_blot(void)
{
    // Breathing: he gets wider as he gets shorter, keeping his volume.
    int breath = sinLerp((s16)(frame * 420));
    int h = BODY_H + breath * PX(3) / 4096;
    int w = BODY_W - breath * PX(3) / 4096;
    int base = FLOOR_Y - PX(7);

    sprite(T_SHADOW, 32, BLOT_X, FLOOR_Y + PX(3), w + PX(16), PX(14), 0, 20, 1);

    // Feet tap in turn.
    for (int side = -1; side <= 1; side += 2) {
        int tap = sinLerp((s16)(frame * 840 + (side > 0 ? 16384 : 0)));
        int lift = tap > 2048 ? (tap - 2048) * PX(4) / 2048 : 0;
        int x = BLOT_X + side * PX(11);
        sprite(T_DOT, 32, x, FLOOR_Y - PX(6) - lift, PX(8), PX(16), 0, 31, 2);
        sprite(T_DOT, 32, x + PX(3), FLOOR_Y - lift, PX(15), PX(8), 0, 31, 3);
    }

    // The body is a soft grid. Higher rows follow the lean more, so he wobbles.
    int row_x[GRID + 1], row_y[GRID + 1];
    for (int r = 0; r <= GRID; r++) {
        int up = GRID - r;
        int wave = sinLerp((s16)(frame * 600 - up * 3000)) * up / GRID;
        row_x[r] = BLOT_X + lean * up * up / (GRID * GRID) + wave * PX(2) / 4096;
        row_y[r] = base - h * up / GRID;
    }
    begin(T_BODY, 31, 4);
    for (int r = 0; r < GRID; r++) {
        int v0 = r * 64 / GRID, v1 = (r + 1) * 64 / GRID;
        vertex(row_x[r] - w / 2, row_y[r], 0, v0);
        vertex(row_x[r + 1] - w / 2, row_y[r + 1], 0, v1);
        vertex(row_x[r + 1] + w / 2, row_y[r + 1], 64, v1);
        vertex(row_x[r] + w / 2, row_y[r], 64, v0);
    }
    glEnd();

    // Blink every few seconds.
    int blink = frame % 210;
    int open = blink < 5 ? 16 - blink * 3 : blink < 10 ? 1 + (blink - 5) * 3 : 16;
    int face = row_x[GRID / 2] + look_x / 2;
    draw_eye(face - PX(6), row_y[GRID / 2] + PX(9), open);
    draw_eye(face + PX(9), row_y[GRID / 2] + PX(9), open);
}

static int clamp(int v, int limit)
{
    return v < -limit ? -limit : v > limit ? limit : v;
}

void stage_frame(bool touching, int px, int py)
{
    int x = PX(px), y = PX(py);
    int want_x = touching ? clamp((x - BLOT_X) / 16, PX(3)) : PX(1);
    int want_y = touching ? clamp((y - PX(118)) / 16, PX(3)) : 0;

    frame++;
    look_x += (want_x - look_x) / 5;
    look_y += (want_y - look_y) / 5;

    // He leans towards the stylus and overshoots like jelly.
    int target = touching ? clamp((x - BLOT_X) / 6, PX(12)) : 0;
    lean_speed += (target - lean) / 14;
    lean_speed -= lean_speed / 10;
    lean += lean_speed;

    update_ink(touching, x, y);

    depth = -4000;
    draw_ink();
    draw_blot();
    glFlush(GL_TRANS_MANUALSORT);
}
