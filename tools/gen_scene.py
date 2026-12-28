#!/usr/bin/env python3
"""Paint the boot scene and the 3D textures. Usage: gen_scene.py OUT"""
import math
import sys

from art import Noise, curve, rgb15, smooth, stroke_distance, write_c

W, H = 256, 192
PAPER = (0.985, 0.95, 0.865)
WASH = (0.17, 0.27, 0.60)   # ink thinned with water
INK = (0.085, 0.09, 0.19)
noise, grain = Noise(11), Noise(7)


def mix(a, b, t):
    return tuple(p + (q - p) * t for p, q in zip(a, b))


def paper(x, y):
    fibre = grain.at(x * .9, y * .9) * .5 + grain.at(x * .16 + y * .02, y * 1.1) * .5
    v = 1 + (fibre - .5) * .045 + (noise.fbm(x / 70, y / 70, 3) - .5) * .07
    return tuple(c * v for c in PAPER)


# Misty hills: (base height, roughness, wavelength, strength, fade length).
# One landscape 384 px tall runs over both screens.
HILLS = [(150, 60, 62, .30, 60), (196, 70, 48, .36, 70), (262, 60, 70, .30, 52), (306, 46, 40, .40, 48)]


def wash(x, y):
    density = .10 * (1 - smooth(0, 120, y)) * noise.fbm(x / 60, y / 26, 3)
    for k, (base, rough, length, strength, fade) in enumerate(HILLS):
        top = base - rough * (noise.fbm(x / length + k * 31, k * 9.5, 5) - .35) * 1.6
        inside = smooth(-.8, .8, y - top)
        if inside:
            depth = max(0, y - top)
            tone = strength * math.exp(-depth / fade) + .10 * math.exp(-depth / 2.5)
            tone *= .72 + .56 * noise.fbm(x / 22 + k * 7, y / 34, 4)
            density = density * (1 - inside * .75 * math.exp(-depth / fade)) + tone * inside
    return density


def backdrop(x, y):
    d = wash(x, y)
    moon = math.hypot(x - 196, y - 47)
    d += .16 * math.exp(-max(0, moon - 25) / 20) * smooth(24, 26, moon)
    if moon < 26:
        d *= smooth(24, 26, moon)
    return mix(paper(x, y), WASH, min(.85, d))


# "Ink Blot" as brush strokes of (x, y, brush radius), in writing order.
TITLE = [
    [(27, 72, 3), (31, 71, 5.5), (30, 90, 4.6), (28, 109, 5.4), (30, 117, 3)],
    [(45, 86, 2.5), (48, 90, 4.4), (47, 104, 4), (46, 117, 3.4)],
    [(47, 100, 2), (54, 89, 3.2), (62, 88, 4.4), (65, 97, 4.2), (64, 109, 4), (69, 117, 2.2)],
    [(82, 66, 2.6), (84, 72, 4.8), (82, 94, 4), (81, 117, 4)],
    [(101, 86, 3.6), (93, 96, 3), (84, 102, 2)],
    [(87, 100, 2.4), (95, 108, 3.8), (105, 117, 3.8), (111, 118, 1.4)],
    [(136, 70, 3), (139, 74, 5.4), (137, 95, 4.8), (136, 116, 5)],
    [(134, 71, 2.6), (150, 67, 4.4), (161, 75, 5), (155, 87, 4.4), (141, 92, 2.4)],
    [(141, 92, 2.4), (158, 92, 4.4), (167, 103, 5.4), (157, 115, 5), (137, 118, 3)],
    [(181, 65, 2.6), (183, 71, 4.6), (181, 94, 4), (182, 111, 3.8), (188, 117, 2.2)],
    [(208, 88, 2.6), (199, 92, 4), (196, 103, 4.6), (202, 115, 4.6), (213, 113, 4.4), (217, 101, 4), (211, 90, 3), (205, 88, 2)],
    [(231, 71, 2.6), (232, 77, 4.6), (230, 95, 4), (231, 111, 4), (239, 117, 3), (244, 113, 1.2)],
    [(220, 89, 1.6), (231, 87, 3.4), (244, 85, 2)],
]
SPLATS = [(117, 74, 1.6), (122, 68, .9), (175, 121, 1.7), (249, 122, 1.4), (17, 112, 1.6), (12, 118, .8), (126, 122, 2.2)]


def title():
    """Coverage 0..32, tone 0..31 and arrival time 0..255 for rows 56..135."""
    strokes = [curve(s, 6) for s in TITLE]
    cover, when = [], []
    for y in range(56, 136):
        for x in range(W):
            best, arrive = 1e9, 0.0
            rough = (noise.fbm(x / 5, y / 5, 3) - .5) * 1.9
            for i, s in enumerate(strokes):
                if abs(x - s[0][0]) > 45:
                    continue
                d, t = stroke_distance(x + .5, y + .5, s)
                if d < best and best > -1:                       # crossings keep the first stroke
                    best, arrive = d, (i + t * .9) / len(strokes)
            for sx, sy, r in SPLATS:
                d = math.hypot(x + .5 - sx, y + .5 - sy) - r
                if d < best:
                    best, arrive = d, .95
            best += rough
            solid = smooth(.8, -.8, best) if best < .8 else 0
            solid *= .80 + .20 * smooth(-3.4, -.6, best)          # pigment gathers at the edge
            solid *= .90 + .20 * noise.fbm(x / 9, y / 13, 3)
            bleed = .26 * math.exp(-max(0, best) / 2.6) if best < 14 else 0
            a = max(min(1, solid), bleed)
            late = max(0, best + 5) * .010                       # spreads outwards
            cover.append(round(32 * a))
            when.append(min(235, int(220 * min(1, arrive * .85 + late))))
    return cover, when


GROUND = curve([(-12, 163, 5), (40, 160, 6), (96, 164, 7), (150, 162, 6), (205, 159, 7), (268, 163, 5)], 10)


def bottom_pixel(x, y):
    c = backdrop(x, y + H)
    d, _ = stroke_distance(x + .5, y + .5, GROUND)
    d += (noise.fbm(x / 7, y / 4, 3) - .5) * 3.2
    dry = noise.fbm(x / 46, y * 1.3, 2)                          # dry-brush streaks
    a = smooth(.8, -.8, d) * (.95 - .30 * smooth(.55, .75, dry))
    return mix(c, INK, max(a, .28 * math.exp(-max(0, d) / 3.5)))


def body():
    """Blot, 64x64, A3I5: 32 shades with 8 alpha levels."""
    out = []
    for y in range(64):
        for x in range(64):
            px, py = x + .5 - 32, y + .5
            r = 21.5 if py > 40 else 21.5 * max(0, math.sin(max(0, (py - 2) / 38) * math.pi / 2)) ** 1.55
            d = abs(px) - r if py <= 40 else math.hypot(px, py - 40) - r
            if py <= 40:
                d *= .72
            alpha = smooth(.9, -.9, d) if py > 3 else 0
            light = .20 + .16 * smooth(60, 12, py)
            light += .20 * math.exp(-((px + 9) ** 2 / 34 + (py - 30) ** 2 / 70))   # soft sheen
            light += .75 * smooth(4.2, 2.4, math.hypot((px + 11) * 1.25, (py - 27) * .8))  # wet glint
            light += .30 * smooth(-4.5, -.5, d) * smooth(-6, 16, px) * smooth(24, 50, py)  # rim light
            shade = min(31, max(0, int(light * 31 + (noise.at(x * 3.1, y * 3.3)))))
            out.append(round(alpha * 7) << 5 | shade)
    return out


def body_palette():
    ramp = [(0, (.05, .05, .13)), (.3, (.13, .15, .33)), (.55, (.30, .38, .66)), (1, (.93, .96, 1))]
    out = []
    for i in range(32):
        t = i / 31
        for (a, ca), (b, cb) in zip(ramp, ramp[1:]):
            if a <= t <= b:
                out.append(rgb15(mix(ca, cb, (t - a) / (b - a)), dither=False) & 0x7FFF)
                break
    return out


def bloom():
    """Watercolour blotch, 64x64, A5I3: 8 shades with 32 alpha levels."""
    out = []
    for y in range(64):
        for x in range(64):
            px, py = x + .5 - 32, y + .5 - 32
            ang = math.atan2(py, px)
            r = 25 + 9 * (noise.fbm(5 + 1.6 * math.cos(ang), 5 + 1.6 * math.sin(ang), 4) - .5)
            d = math.hypot(px, py) - r
            a = smooth(1.2, -1.2, d) * (.42 + .5 * math.exp(-abs(d + 1.5) / 2.6)
                                        + .3 * (noise.fbm(x / 9, y / 9, 3) - .5))
            shade = min(7, max(0, int(6.5 * noise.fbm(x / 13 + 40, y / 13, 3) + .5)))
            out.append(round(31 * min(1, max(0, a))) << 3 | shade)
    return out


def soft(size, hard):
    """Round dot. hard=1 has a crisp smooth edge, hard=0 is a blurred shadow."""
    out = []
    for y in range(size):
        for x in range(size):
            r = math.hypot(x + .5 - size / 2, y + .5 - size / 2) / (size / 2)
            a = smooth(1, 1 - 3.4 / size, r) if hard else smooth(1, 0, r)
            out.append(round(31 * a) << 3)
    return out


def main(dst):
    top = [rgb15(backdrop(x, y), x, y) for y in range(H) for x in range(W)]
    bottom = [rgb15(bottom_pixel(x, y), x, y) for y in range(H) for x in range(W)]
    cover, when = title()
    pigment = [rgb15(mix((.10, .11, .24), (.24, .25, .47), i / 7), dither=False) & 0x7FFF for i in range(8)]
    write_c(dst, "art.h", [
        ("const uint16_t art_top[]", top), ("const uint16_t art_bottom[]", bottom),
        ("const uint8_t title_cover[]", cover), ("const uint8_t title_when[]", when),
        ("const uint8_t tex_body[] __attribute__((aligned(4)))", body()),
        ("const uint16_t pal_body[32]", body_palette()),
        ("const uint8_t tex_bloom[] __attribute__((aligned(4)))", bloom()),
        ("const uint8_t tex_dot[] __attribute__((aligned(4)))", soft(32, 1)),
        ("const uint8_t tex_shadow[] __attribute__((aligned(4)))", soft(32, 0)),
        ("const uint16_t pal_pigment[8]", pigment),
        ("const uint16_t pal_white[8]", [0x7FFF] * 8)])


main(*sys.argv[1:])
