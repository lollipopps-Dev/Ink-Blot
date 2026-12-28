# Ink Blot

Nintendo DS homebrew puzzle game in C. Blot walks by himself; the player draws ink lines to guide him to the exit.

**Current milestone: 1 (v0.1.0), built and waiting for the user's playtest.**

## Commands

| Command | Does |
|---|---|
| `make` | Builds `inkblot.nds`. Warnings are errors. |
| `make test` | Builds and runs the PC tests with address and undefined-behaviour checks. |
| `make clean` | Removes build output. |
| `tools/get_blocksds.sh` | Installs BlocksDS into `/opt/wonderful` (x86-64 Linux, used in cloud sessions). |
| `tools/emu_check.py ROM OUTDIR` | Headless DeSmuME screenshots. See the file for setup. |

The build needs BlocksDS 2.1.0, `make` and `python3`. The tests need only a PC C compiler, `make` and `python3`.
If BlocksDS is not in `/opt/wonderful`, set `WONDERFUL_TOOLCHAIN` and `BLOCKSDS`.
To install it with the project's own package manager, follow https://blocksds.skylyrac.net/docs/setup/.

## Layout

- `core/`: portable C, no DS headers. All game logic belongs here so the tests can run it.
- `nds/`: DS-only code (video, input, later sound and saving).
- `tools/`: scripts that paint the art at build time (`art.py` holds the shared helpers), plus the toolchain and emulator scripts.
- `tests/`: PC tests. Add a file, declare its function in `test.h`, call it from `main.c`.
- `build/`: generated, never committed.

## Decisions

- The version lives only in `core/version.h`; the Makefile reads it for the ROM banner.
- The user asked for a modern, eye-catching look that uses the DS to its limits. **No retro pixel art**: smooth edges, full colour, fluid motion, 60 FPS always.
- The main engine drives the bottom screen because it has the 3D hardware. Mode 5: BG0 is 3D in front, BG3 is a 15-bit bitmap behind, and 3D alpha blends with it through `REG_BLDCNT`.
- The top screen is a 15-bit bitmap on the sub engine.
- VRAM: A+B main bitmap (room for the 512x256 level), C top bitmap, D textures, E texture palettes. F-I are free.
- 3D textures use A3I5 or A5I3, whose alpha gives smooth edges. Each quad gets a higher z than the last, because solid texels write depth.
- 3D positions have 64 steps per pixel.
- Art is dithered to 15-bit colour to hide banding.
- Drawing goes to a canvas in main RAM, then changed rows are copied to VRAM by 32-bit DMA. VRAM ignores 8-bit writes.
- Palette index 0 is the cream paper and also the backdrop.
- No floats in game code. Use fixed point.
- BlocksDS comes from its official Docker image in cloud sessions, because its package host was blocked there. The layers are pinned by SHA-256.

## Milestones

Stop after each one so the user can playtest.

1. Boot, both screens (v0.1.0)
2. Stylus drawing, ink meter, undo (v0.2.0)
3. Blot walks, climbs, turns, falls, dies (v0.3.0)
4. Exit, stars, restart, 3 tutorial levels (v0.4.0)
5. Scrolling and top-screen map (v0.5.0)
6. Title, level select, pause, saving (v0.6.0)
7. Special inks one by one: bouncy, ice, fading (v0.7.0)
8. 20 levels, sound, polish (v1.0.0)

## Game rules

- Levels are 512x192: 64x24 tiles of 8 px, readable text converted at build time.
- Per-pixel collision map in main RAM; drawing updates it and the bitmap together.
- Lines are 3 px thick, joined between stylus samples. 1 ink per new pixel. Never draw inside Blot, terrain or the exit.
- Blot climbs steps up to 3 px, turns at taller ones, falls without ground. Spikes, pits and falls over 64 px kill him.
- Blot's sprite shrinks as ink runs out; the hitbox does not change.
- 1 star for finishing, 2 and 3 for using less ink. Ink types: normal, bouncy, ice (slippery), fading (3 seconds).
- Bottom screen: play area, scrolls horizontally. Top: half-scale map, ink meter, stars, level name.
- Stylus draws, before and while Blot walks. D-pad scrolls. A starts Blot, then fast-forwards. B undoes the last stroke, only before the start. Start pauses. Select restarts.
- Stars and progress save to the SD card. If saving fails, keep playing.
- Style: ink-wash painting. Cream paper, blue-black ink, pale indigo washes, red only for danger. No pixel art. All art and sound is original and made by scripts in the repo.

## Working rules

- After each change, build and fix all errors and warnings, and run the tests.
- PC tests must cover walking, slopes, falling, ink cost and line drawing. Every level stores an example solution that a test proves reaches the exit.
- Do not claim something works on DS unless it was run. Say what to check in melonDS.
- Do not add features the user did not ask for. Suggest them.
- Never commit a broken build, secrets or build files.
- Update CHANGELOG.md, the README status and this file for every version. Bug fixes raise the last number.
- Push, tag and create the GitHub Release (with the .nds and short notes) only after the user approves the milestone. Never force-push.
