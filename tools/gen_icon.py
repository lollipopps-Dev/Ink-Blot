#!/usr/bin/env python3
"""Draw the 32x32 ROM icon (Blot) as a 16-colour BMP. Usage: gen_icon.py OUT"""
import struct
import sys

PAPER, INK, WHITE = 1, 2, 3
COLORS = [(255, 0, 255), (250, 242, 216), (32, 32, 60), (255, 255, 255)]


def pixel(x, y):
    if y in (11, 12, 13) and x in (12, 13, 18, 19):
        return INK if y == 13 and x in (13, 19) else WHITE
    if (x - 15.5) ** 2 + (y - 15) ** 2 <= 72:           # body
        return INK
    if 2 <= y < 10 and abs(x - 15.5) <= (y - 1) * 0.6:  # pointed top
        return INK
    if 22 <= y < 28 and x in (11, 12, 19, 20):          # legs
        return INK
    if y in (27, 28) and x in (11, 12, 13, 14, 19, 20, 21, 22):  # feet
        return INK
    return PAPER


def main(dst):
    palette = b"".join(bytes((b, g, r, 0)) for r, g, b in COLORS + [(0, 0, 0)] * 12)
    rows = b"".join(bytes(pixel(x, y) << 4 | pixel(x + 1, y) for x in range(0, 32, 2))
                    for y in range(31, -1, -1))
    offset = 14 + 40 + len(palette)
    with open(dst, "wb") as f:
        f.write(struct.pack("<2sIHHI", b"BM", offset + len(rows), 0, 0, offset))
        f.write(struct.pack("<IiiHHIIiiII", 40, 32, 32, 1, 4, 0, len(rows), 0, 0, 16, 0))
        f.write(palette + rows)


main(*sys.argv[1:])
