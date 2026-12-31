# Crazy Taxi Recompiled 

A static recompilation of **Crazy Taxi** (Sega, Dreamcast, 2000) for Windows and Linux. The game's SH-4 code is translated to C++ and compiled for your PC, on your PC, from your own disc.

![Axel jumps into his cab, at 21:9](docs/images/hero-21x9.jpg)

**No game code or data is in this repository or in any build of it.** You need your own dump of the disc.

## The version you need

Exactly this one: **Crazy Taxi (USA) for Dreamcast, MK-51035, V1.004**. 

| | |
|---|---|
| Region | USA (NTSC-U) |
| Product number | `MK-51035` |
| Version | `V1.004`, dated 1999-12-19 in the disc header |
| Formats | `.cue` with its `.bin` files, `.gdi` with its tracks, `.chd` or `.cdi` |
| SHA-1 of `1ST_READ.BIN` on the disc | `8b5bd2a2380799e4e1de46cf801c352fd90c2f3e` |

European, Japanese and other versions do not work, nor do the arcade, PS2, GameCube, PC or Xbox 360 games. The launcher checks your disc and tells you if it is the wrong one.

## Download

Get the latest version from [Releases](../../releases/latest).

- **Windows:** unzip the `.zip` and run `CrazyTaxiRecomp.exe`.
- **Linux:** `chmod +x` the AppImage and run it.

Choose your disc image in the launcher, or drop it on the window. The game is built from it once: about 40 seconds on a 16-thread PC, longer on slower ones. You need a graphics card with Vulkan and 1.5 GB of free space for the build.

![The launcher](docs/images/launcher.jpg)

![The game being built from your disc](docs/images/setup.jpg)

## Screenshots

Ultrawide widens the view instead of stretching it, and nothing disappears at the old 4:3 edges.

![Driving at 21:9](docs/images/ultrawide-21x9.jpg)

At 32:9, with the HUD out at the edges:

![Driving at 32:9 with the HUD at the edges](docs/images/ultrawide-32x9.jpg)

Pressing both sticks in (L3 + R3) opens the PC options at any time:

![Graphics options over the game: resolution, aspect ratio, window mode, frame rate, FPS counter](docs/images/options-graphics.jpg)

Signing in to RetroAchievements, for those who want it:

![The Achievements tab with the sign-in form](docs/images/options-achievements.jpg)

The city can be drawn two or three times as far away:

![The same street at the original draw distance and at 3x](docs/images/draw-distance.jpg)

![Looking for a customer](docs/images/customer-21x9.jpg)

![Sparks on the hills](docs/images/attract-hills.jpg)

![A customer beside the cab](docs/images/attract-fare.jpg)

![The street to the ferris wheel](docs/images/attract-wheel.jpg)

![Downtown from above](docs/images/attract-downtown.jpg)

![Crazy Box 1-1, on the ramp](docs/images/crazy-box-ramp.jpg)

![Crazy Box 1-1, in the air](docs/images/crazy-box-jump.jpg)

The game's own menus:

| | |
|---|---|
| ![Title screen](docs/images/title.jpg) | ![Mode selection](docs/images/mode-select.jpg) |
| ![Choosing Axel](docs/images/cabbie.jpg) | ![The launcher's settings](docs/images/launcher-settings.jpg) |

## Features

- Native game code. The console's graphics and sound chips are emulated around it, with a Vulkan renderer.
- 1x to 12x resolution (640x480 up to 5760 lines), windowed or fullscreen.
- Widescreen and ultrawide, any window shape up to 32:9. Menus and other 2D screens stay 4:3.
- HUD in the middle, as on the console, or out at the edges.
- The game's own 60 fps, or 120 with blended in-between frames on faster displays.
- Draw distance: original, 2x or 3x. Traffic and people appear where they always did.
- A small FPS counter.
- On Windows, the picture can go to the screen through Vulkan or DirectX 12. The game is drawn with Vulkan either way.
- Controller profiles, rumble and keyboard. Memory card saves.
- Optional [RetroAchievements](https://retroachievements.org) in casual mode: sign in on the Achievements tab of the PC options. Without that the game does not contact them.
- For [RecompLauncher](recomplauncher.json): one-step setup, the settings above, and the twelve achievements of the Xbox 360 version.

## Known issues

- The Windows version has been tested with the real game in Proton, with both Vulkan and DirectX 12, but not yet on a real Windows PC. There, CI runs only the setup step, with a small stand-in program.
- The setup file and achievements have not been tried inside RecompLauncher itself. The achievements' rules were checked by forcing earnings and a Crazy Box clear in the game's memory. The S-license and Crazy Box finale ones have not been earned by real play.
- RetroAchievements were tested against a stand-in server ([tools/ra_test_server.py](tools/ra_test_server.py)), not yet with a real account. They pause while mods are on.
- Testing so far is mostly scripted driving in all three modes, over an hour and a half of game time. Not every Crazy Box stage has been played.
- In widescreen, the picture behind some 2D screens (pause, Crazy Box's "try again?") goes back to 4:3 while they are up.

## Building from source

You need CMake, Ninja, a C++20 compiler, SDL3, the Vulkan headers and loader, and `glslangValidator` or `glslc`.

```sh
tools/fetch_zig.sh linux
cmake -S . -B build-host -G Ninja -DCMAKE_BUILD_TYPE=Release -DCT_ZIG_DIR="$PWD/build/zig"
cmake --build build-host
build-host/game/CrazyTaxiRecomp
```

Choose your disc image (`.cue`, `.gdi`, `.chd` or `.cdi`) in the window, or drop it there. The first start builds the game from it.

For Windows, cross-compiled from Linux:

```sh
tools/fetch_win_deps.sh && tools/fetch_zig.sh windows
cmake -S . -B build-win -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=cmake/zig-windows.cmake -DCT_ZIG_DIR="$PWD/build/zig-windows"
cmake --build build-win
```

## How it works

| Folder | What |
|---|---|
| `src/` | the port: setup, widescreen, draw distance, settings, achievements |
| `gamelib/` | the glue compiled together with your game's code |
| `game/` | the translator's configuration for this disc |
| `dreamcomp/` | the framework: SH-4 translator, console hardware, renderer, launcher |
| `lib/` | the Recomp Achievements library |
| `tools/` | toolchain downloads, packaging and test bots |

Facts about the game itself are in [docs/GAME-INTERNALS.md](docs/GAME-INTERNALS.md).

## Credits

- **Sega** (Hitmaker / AM3): the original game.
- [dreamcomp](https://github.com/danielgomesvieira2000/dreamcomp) by danielgomesvieira2000: the porting framework, launcher and options menu.
- dream-recomp by phobos665: the SH-4 translator, console hardware and Vulkan renderer dreamcomp is built on.
- [Flycast](https://github.com/flyinghead/flycast): parts of the hardware emulation, and the widescreen address for this game.
- [Recomp Achievements](lib/recomp_achievements), with [rcheevos](https://github.com/RetroAchievements/rcheevos) and cJSON.
- SDL 3, RmlUi, FreeType, zig, zstd, libchdr, LZMA SDK, miniz and toml++. Licences: [licenses/](licenses) and [dreamcomp/THIRD_PARTY_NOTICES.md](dreamcomp/THIRD_PARTY_NOTICES.md).

Licensed under the GPL, version 2 ([LICENSE](LICENSE)). Crazy Taxi is a trademark and copyright of Sega. This is an unofficial fan project, not affiliated with or endorsed by Sega. Screenshots are shown for identification only.
