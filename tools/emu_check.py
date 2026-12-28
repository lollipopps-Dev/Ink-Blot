#!/usr/bin/env python3
"""Run the ROM headless in DeSmuME and save screenshots of both screens.

Needs: pip install py-desmume pillow
Usage: SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy emu_check.py ROM OUTDIR
A quick boot check only. It does not replace melonDS or a real DS.
"""
import os
import sys

from desmume.controls import Keys, keymask
from desmume.emulator import DeSmuME

rom, out = sys.argv[1:]
emu = DeSmuME()
emu.open(rom)
emu.volume_set(0)


def shot(name, frames):
    for _ in range(frames):
        emu.cycle(False)
    emu.screenshot().save(os.path.join(out, name))


KEYS = [Keys.KEY_UP, Keys.KEY_DOWN, Keys.KEY_LEFT, Keys.KEY_RIGHT,
        Keys.KEY_A, Keys.KEY_B, Keys.KEY_START, Keys.KEY_SELECT]
shot("idle.png", 200)
emu.input.touch_set_pos(200, 50)
for key in KEYS:
    emu.input.keypad_add_key(keymask(key))
shot("held.png", 120)
emu.input.touch_release()
for key in KEYS:
    emu.input.keypad_rm_key(keymask(key))
shot("released.png", 120)
