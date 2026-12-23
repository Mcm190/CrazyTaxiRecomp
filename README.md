# Crazy Taxi Recompiled

A static recompilation of **Crazy Taxi** (Sega, Dreamcast, 2000) for Windows and Linux. The game's SH-4 code is translated to C++ and compiled for your PC, on your PC, from your own disc.

**In development.** Nothing is released yet; what works is listed in [docs/STATUS.md](docs/STATUS.md).

**No game code or data is in this repository or in any build of it.** You need your own dump of Crazy Taxi (USA), MK-51035 V1.004.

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
| `src/` | the port: setup, widescreen, settings |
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

Licensed under the GPL, version 2 ([LICENSE](LICENSE)). Crazy Taxi is a trademark and copyright of Sega. This is an unofficial fan project, not affiliated with or endorsed by Sega.
