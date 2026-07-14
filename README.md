# VB Wario Land — Dynamic Palette Player

A custom front-end for Virtual Boy Wario Land that applies dynamic color palettes based on the current level, room, and music — turning the original monochrome red display into a fully colorized experience.

Built with C, SDL2, and OpenGL 3.3. Loads the game via the [Mednafen VB libretro core](https://github.com/libretro/mednafen-vb) — no RetroArch required.

## How it works

The player reads the game's WRAM in real time to detect the current level, room, and music track. When the state changes, it swaps the active color palette by updating GPU shader uniforms. Palettes are stored as `.slangp` text files and can be created or edited without recompiling.

## Download (prebuilt)

If you just want to play, grab the latest packaged build from the
[**Releases**](../../releases) page. Unzip it, run `vb_wario_player.exe`, and pick
your ROM on first launch — no compiling required. Building from source (below) is
only needed if you want to modify the player.

## Dependencies

- [CMake](https://cmake.org/) 3.20+
- [MinGW-w64](https://www.mingw-w64.org/) (Windows) or GCC (Linux)
- [SDL2](https://www.libsdl.org/) development libraries
- OpenGL 3.3 capable GPU

## Building

```sh
mkdir build && cd build
cmake .. -G "MinGW Makefiles"   # Windows
# cmake .. -G "Unix Makefiles"  # Linux
mingw32-make                    # or: make
```

The executable lands at `build/vb_wario_player.exe`.

## Setup

**1. Get the libretro core**

Download `mednafen_vb_libretro.dll` (Windows) or `mednafen_vb_libretro.so` (Linux) from the [libretro buildbot](https://buildbot.libretro.com/nightly/) and place it next to the executable.

**2. Get SDL2**

Place `SDL2.dll` next to the executable (Windows), or install SDL2 via your package manager (Linux).

**3. ROM**

You need a legally obtained Virtual Boy Wario Land ROM (`.vb`). On first launch a file picker will open. The path is saved to `config.txt` for subsequent runs.

## Controls

Default keyboard mapping:

| Key | Action |
|-----|--------|
| Arrow keys | D-pad (left) |
| W / S / A / D | D-pad (right) → X / Y / L2 / R2 |
| Z | B button |
| X | A button |
| Q / E | L / R triggers |
| Enter | Start |
| Backspace | Select |
| **TAB** | Open menu |
| **Escape** | Back / close menu / quit |
| **F11** or **Alt+Enter** | Toggle fullscreen |

The window is freely resizable and the image is letterboxed to preserve the
384×224 aspect ratio.

Key bindings are configurable: open the menu with **TAB**, choose **Controls**,
select an action and press Enter, then press the new key. Bindings are saved to
`controls.txt` (created on first run) and can also be edited by hand.

## Palettes

Palettes live in `palettes/Custom/` and `palettes/SGB/`. Each `.slangp` file defines four RGB colors corresponding to the four VB brightness levels. Copy and edit any existing file to create your own.

The `.slangp` palettes are compatible with standard emulators (RetroArch / Mednafen
VB), so you can load them elsewhere too:

- **Palette collection** (ready to load in emulators): [IgnacioLeivaP/Virtual-boy-colorize](https://github.com/IgnacioLeivaP/Virtual-boy-colorize)
- **Palette editor / gallery** (browse and create your own): [virtualboypalettes.pages.dev](https://virtualboypalettes.pages.dev/)

## Related projects

- **Nintendo Switch port** of this player: [IgnacioLeivaP/VB-Wario-land-Switch](https://github.com/IgnacioLeivaP/VB-Wario-land-Switch)

## Project structure

```
src/
  main.c           — SDL2 event loop, audio, input, window/viewport
  core.c           — libretro dynamic loader
  renderer.c       — OpenGL game renderer + palette shader
  ui.c             — CPU canvas overlay (rendered via fullscreen quad)
  overlay.c        — TAB menu: palette info, controls, address config, info
  controls.c       — configurable key bindings (controls.txt)
  memory_watcher.c — WRAM polling → palette change callbacks
  palette.c        — .slangp parser
  mapping.c        — level/room/music → palette stem mapping
  gl.c / gl.h      — OpenGL 3.3 function pointer loader
palettes/          — color palette files
app.rc / favicon.ico — Windows executable icon
```

## License

Source code: MIT.  
Palettes: Creative Commons CC0 (public domain).  
This project does not include any Nintendo or Mednafen copyrighted files. The libretro core and SDL2 are obtained separately under their respective licenses (GPL and zlib).
