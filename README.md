<div align="center">
<img width="256" height="256" alt="Butterscotch Logo" src="https://github.com/user-attachments/assets/ef8bdd5c-d407-4b3c-a4d5-07b25e8bbc70" />
</div>

<h1 align="center">🥧 Butterscotch 🥧</h1>

# Butterscotch for the Anbernic RG35XX (Original model).

**An unofficial port of [Butterscotch](https://github.com/ButterscotchRunner/Butterscotch), the
open-source GameMaker: Studio runner, to the Anbernic RG35XX, with drawing on its GPU (PowerVR SGX544, OpenGL ES 2.0).
It's based on [cobaltgit's Miyoo Mini fork](https://github.com/cobaltgit/Butterscotch/tree/miyoomini), which provides the software renderer, at commit `bf71e243`.**

> [!NOTE]
> This build was made and tested on [MiaUI](https://github.com/miaui-cfw/MiaUI-GPU-RG35XX) 2.0, the only system it has been tried on.
> It only needs SDL2 and OpenGL ES 2.0 with the GPU driver, so other systems for this console that have them
> (based on MinUI or Batocera, for example) might run it too, possibly with different button numbers.
> The fixes here have been done specifically for the RG35XX, and haven't been tested in other consoles.
> One build runs all the games below, from this branch (`rg35xx`). Each game has its own launcher and folder.
> Since the MiaUI release after 3.0.1 this build is part of the system, as `/usr/bin/butterscotch`, and the game
> paks only carry their `launch.sh` (see [Installation](#installation)).
> **See [The original README](README.original.md).**

> [!TIP]
> The earlier version for GarlicOS (software rendering only) is at
> [Butterscotch-RG35XX-GarlicOS](https://github.com/arklese1zure/Butterscotch-RG35XX-GarlicOS).
> This branch still builds it (`port/build.sh arm`), but it's no longer tested.

## Status
| Game | Notes |
| -------- | ----- |
| AM2R | Tested with AM2R 1.1 (WAD version 14), drawn by the GPU. Every area was visited from a save near the end of the game, including the rooms with lava, water, darkness and fading walls.<br>It holds 60 fps in nearly all rooms at MiaUI's game CPU speed. The heaviest room tested, the sand room in area 3, takes about 13 ms a frame, against 15 ms with the software renderer. |
| Undertale | Tested with the Steam Linux version (WAD version 16, `game.unx`), from the start through Waterfall, with the software renderer.<br>It runs at the game's 30 fps at the full 640x480 in the areas tested, with short pauses when new graphics load. Later areas are untested.<br>MiaUI's pak (Undertale 1.08 for Windows, `data.win`) now draws it with the GPU renderer; with it, only the start of the game has been checked. |
| UFO 50 | Tested with the Windows version (GameMaker 2024, with its audio groups and `Textures/*.yytex` outside `data.win`), drawn by the GPU at the full 640x480.<br>Barbuta (game 1) plays at 60 fps: about 11 ms of work a frame with `--opt 15`, 14.5 ms without it. Bug Hunter (game 2) starts and plays its intro. The other games of the collection are untested. |
|Other games|Untested|

## Building
The build uses a container image with the public Batocera RG35XX SDK, the same base as MiaUI's own ports.
Its `Dockerfile` is in `port/miaui`. The script expects this repository in a folder named `am2r-port`, inside a
folder of your choice (the workspace), and uses rootless Podman:

    podman build -t miaui-toolchain port/miaui/
    port/build.sh miaui-clean

The result is `butterscotch` in `am2r-miaui/build`, next to `am2r-port` in the workspace.

## Installation
### On MiaUI
MiaUI (releases after 3.0.1) already has this build as `/usr/bin/butterscotch`. The AM2R, UFO 50 and Undertale
paks in MiaUI's Ports Pack only hold a `launch.sh` that runs it, plus licence notes. Copy the pak to `Ports`
and add your own game files as each pak's README says. Their launchers are kept in MiaUI's port repositories:
[UFO50-RG35XX-Port](https://github.com/miaui-cfw/UFO50-RG35XX-Port),
[AM2R-RG35XX-Port](https://github.com/miaui-cfw/AM2R-RG35XX-Port) and
[Undertale-MiaUI-Port](https://github.com/miaui-cfw/Undertale-MiaUI-Port).

The steps below are for running your own build from the pak folder instead.

### AM2R
> [!NOTE]
> There are no AM2R files in this repository, and no links to them. Finding your own copy of the game is up to you.
1. Copy the `port/miaui/AM2R.pak` folder to `Ports` on the SD card (`/userdata/Ports`), and copy `butterscotch` into it.
2. Copy `data.win`, the `lang` folder and the `.ogg` files from your own copy of the game into `Ports/AM2R.pak`.
   They aren't included here.
3. Start it from the Ports menu.

### Undertale
> [!NOTE]
> There are no Undertale files in this repository, and no links to them. Finding your own copy of the game is up to you.
1. Copy the `port/miaui/Undertale.pak` folder to `Ports` on the SD card, and copy `butterscotch` into it.
2. Copy the contents of the `assets` folder from your own copy of the game (`game.unx` and the `.ogg` files)
   into `Ports/Undertale.pak`. Other versions, such as Windows, use `data.win` instead. They're untested,
   but changing the last argument in its `launch.sh` to match should be enough.
3. Start it from the Ports menu.

### Settings in `launch.sh`
- `RENDERER`: `modern-gl` draws with the GPU (AM2R's default), `software` with the CPU (Undertale's default).
- `GL_TEXTURE_BUDGET_MB`: how much of the game's graphics the GPU keeps loaded (48 for AM2R). Older ones are
  unloaded and reloaded when needed, since the console only has 256 MB of memory.
- `MIAUI_VSYNC=0`: frames are shown without waiting for the screen refresh, which keeps the pacing steady.
  No tearing has been seen. `1` turns vsync on.
- The CPU runs at MiaUI's game speed, like its emulators and ports.
- `--opt <mask>`: optional optimisations, one per bit (1 draw-event mask, 2 tile culling, 4 collision broad
  phase, 8 locals on the C stack; 15 = all). Off by default. See
  [docs/PERFORMANCE_OPTIONS.md](docs/PERFORMANCE_OPTIONS.md).
- `--aspect keep|integer|crop|fullscreen`: how the game's frame fits the screen, the same four modes as MiaUI's
  emulators. `keep` (the default) keeps its proportions, `integer` uses the largest whole scale with borders
  (pixel perfect), `crop` fills the screen in one direction and crops the rest, `fullscreen` stretches it.
- `--filter nearest|linear`: the filter of the final scale to the screen, crisp (`nearest`, the default) or soft
  (`linear`), like the emulators' Screen Sharpness. The game's own graphics keep their filter.
- `--no-shaders`: tells the game shaders aren't supported, so it takes its own path without them (UFO 50's
  launcher uses it).
- `MIAUI_PAD_PROFILE=am2r`: plays with AM2R's keyboard layout (see [Controls](#controls)). Without it, the pad is
  a GameMaker gamepad.
- MiaUI's launchers write no log file to the SD card: the runner's output goes to MiaUI, which keeps it in memory
  and shows it if the game fails to start.

## Controls
In every game, **Menu** on its own (or Select + Start) quits to the system menu, as in MiaUI's other ports, and
Vol+ / Vol- change the system volume.

### AM2R
The layout follows Metroid Fusion. With `MIAUI_PAD_PROFILE=am2r` (set by its launcher) the buttons act as AM2R's
default keyboard keys (the table is `rgBindings` in `src/backends/miaui.c`), and the game's own gamepad mapping is
turned off, so no button does two things. On its first run the launcher sets the game to one-button aiming and
hold-to-arm missiles.

| Button | Action | Button | Action |
|---|---|---|---|
| D-pad | Move | L1 | Hold to aim diagonally, with up or down |
| A | Jump, menu OK | R1 | Hold to arm missiles |
| B or Y | Fire, menu cancel | R2 | Aim lock |
| X | Morph | Select | Switch weapon |
| Start | Start, pause | Menu | Quit to the system menu |

### UFO 50, Undertale and other games
The pad is a GameMaker gamepad, laid out by the labels on its buttons: A is the accept button (`gp_face1`),
B the back button (`gp_face2`), X `gp_face3`, Y `gp_face4`, then the shoulders, Select, Start and the D-pad.
A line for the pad in a `gamecontrollerdb.txt` next to the game takes priority over this layout.

## Changes from the base fork
### GPU rendering
- A backend for SDL2 and OpenGL ES 2.0 (`src/backends/miaui.c`). With the software renderer, frames go to the
  GPU as 16-bit textures at the game's size and are scaled there. With the GPU renderer, the game draws into an
  image of the same size, so it sees the same screen size either way.
- Butterscotch's GL renderer was twice as slow as the software one on this GPU: every batch of sprites asked the
  driver for a new vertex buffer. Batches now reuse a ring of buffers.
- Fades, darkness, and the water and lava tints drew blue: blending lowered the alpha of solid pixels, so the
  room's background showed through. Alpha now builds up as in the software renderer.
- Graphics the game hasn't used for a while are unloaded, and surfaces left unused for a minute are freed
  (AM2R leaks one in every dark room). Without this, a long session ran out of memory.
- `port/pctest` runs the same build on a PC, loads a save, and compares both renderers room by room.

### MiaUI's system runner and UFO 50
These changes made one build good enough to ship with MiaUI as `/usr/bin/butterscotch` for all three games.
Several come from the runtime of the [UFO 50 RG35XX port](https://github.com/miaui-cfw/UFO50-RG35XX-Port)
(AGPL-3.0 too), merged here so that port no longer needs its own runner.

**Performance**
- Legacy tiles on asset layers were drawn by walking every tile of the room once per tile layer, which grew with
  the square of the tile count. In UFO 50's Barbuta it took about 300 ms a frame (3 fps, the game looked like slow
  motion). They're now drawn in a single pass: about 15 ms, 60 fps.
- `--opt <mask>` adds four optional optimisations, one per bit, all off by default and checked to give
  pixel-identical frames. In Barbuta, `--opt 15` brought the work per frame from 14.5 to 11 ms, and frames over
  the 16.7 ms budget from 82 of 872 to 60 of 924. Details, guarantees and measurements are in
  [docs/PERFORMANCE_OPTIONS.md](docs/PERFORMANCE_OPTIONS.md).
  - `1` skips the draw event for objects that don't have one.
  - `2` skips tiles outside the visible part of the room (GPU renderer only).
  - `4` keeps each object's collision targets between steps, and rejects far targets with the spatial grid
    (in collision events and `collision_rectangle`).
  - `8` keeps a script's local variables and arguments on the C stack instead of allocating them.

**Virtual machine and built-ins**
- 64-bit integers keep all their bits in `&`, `|`, `^`, `~`, `<<` and `>>` (they were cut to 32 bits), with sign
  extension where GameMaker has it.
- Integer addition, subtraction and multiplication wrap around on overflow as in GameMaker, instead of being
  undefined behaviour in C.
- `ds_list_set` takes its three arguments, grows the list with real 0 and frees the value it replaces.
- New `ds_grid` cells start as real 0, not undefined, when a grid is created, reused or resized.
- `layer_element_move` with an unknown element or to the layer it's already on no longer crashes;
  `font_add_sprite` no longer leaves the new font half initialised; `audio_get_name` skips groups never loaded.

**Display and controls**
- `--aspect`, `--filter` and `--no-shaders`, described in [Settings in `launch.sh`](#settings-in-launchsh).
- Menu alone quits, as in MiaUI's other ports. AM2R's keyboard layout is now chosen by `MIAUI_PAD_PROFILE=am2r`;
  other games get the pad as a GameMaker gamepad laid out by its button labels, so they work without a
  `gamecontrollerdb.txt`.

### Bug fixes
**See [bug_fixes.md](bug_fixes.md).**

## Credits and licence
- Butterscotch is by MrPowerGamerBR and contributors.
- Software renderer and Miyoo Mini port come from cobaltgit's fork.
- The build image follows MiaUI's (by DSkywalk), which uses the Batocera RG35XX SDK.
- This work is licensed under the AGPL-3.0, like the projects it's based on. See `LICENSE`.
- Butterscotch has no association with the games it can run, and neither does this port.

## LLM usage
- Substantial parts were written using LLMs, particularly Claude.
