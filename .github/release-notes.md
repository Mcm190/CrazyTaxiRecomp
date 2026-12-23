Crazy Taxi (Dreamcast) as a native Windows and Linux program. No game code or data is included.

**New in 1.0.1**

- **Fixed: scratchy sound and a slow game on displays between 60 and 120 Hz (75, 90, 100 Hz...).** The blended in-between frames made the game wait for the display twice per frame, so it ran at about 83 % speed on a 100 Hz display and 62 % on a 75 Hz one, and the sound kept running dry. 60, 120 and 144 Hz displays were not affected.
- The log now also counts how often the sound was about to run out, to make reports like this one easier to trace.

Updating from 1.0.0: your settings and saves are kept. The launcher builds the game from your disc once more.

**You need your own dump of exactly this disc: Crazy Taxi (USA) for Dreamcast, MK-51035, V1.004**, as `.cue`, `.gdi`, `.chd` or `.cdi`. Other regions and versions do not work; the launcher checks and tells you.

- **Windows:** unzip `CrazyTaxiRecomp-1.0.1-windows-x64.zip` and run `CrazyTaxiRecomp.exe`.
- **Linux:** `chmod +x` the AppImage and run it.

Choose your disc image in the launcher. It builds the game from it once: about 40 seconds on a 16-thread PC, longer on slower ones. It needs 1.5 GB of free space and a graphics card with Vulkan.

Press both sticks in (L3 + R3) in game for the PC options:

- 1x to 12x resolution, windowed or fullscreen
- widescreen and ultrawide up to 32:9, with the HUD in the middle or at the edges
- 120 fps with blended in-between frames, on displays faster than 60 Hz
- 2x and 3x draw distance, and an FPS counter
- on Windows, display through Vulkan or DirectX 12
- controller profiles, rumble and volume

RecompLauncher setup and the Xbox 360 version's twelve achievements are included.

**Known issues**

- The Windows version has been played in Proton (Vulkan and DirectX 12), but the real game has not been tested on a real Windows PC yet. If setup fails, `setup.log` in the game's data folder says why.
- The setup and achievements have not been tried inside RecompLauncher itself.
- Testing so far was mostly scripted driving in all three modes. Not every Crazy Box stage has been played.
