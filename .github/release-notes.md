Crazy Taxi (Dreamcast) as a native Windows and Linux program. No game code or data is included.

**New in 1.1.0**

- **RetroAchievements, if you want them** ([#5](https://github.com/Mcm190/CrazyTaxiRecomp/issues/5)). Sign in on the new Achievements tab of the PC options (Esc, or L3 + R3 in game) and the game's existing set on retroachievements.org unlocks while you play, with a notice at the bottom of the picture. It works with every disc format the game starts from.
  - They count as casual (softcore) unlocks. Hardcore and leaderboards are not open to recompilations.
  - Your password is sent once to sign in and never saved. If you don't sign in, the game does not contact RetroAchievements at all.
  - They pause while mods are on.
  - This was tested against a stand-in server, not with a real account yet. RetroAchievements may also show an "Unknown Emulator" warning until they have added this program to their list. Please tell me in #5 how it goes.

![The new Achievements tab with the sign-in form](https://raw.githubusercontent.com/Mcm190/CrazyTaxiRecomp/v1.1.0/docs/images/options-achievements.jpg)

**From 1.0.5**

- **Fixed: the replays in the end credits showing everything several times, side by side**, in widescreen and ultrawide ([#4](https://github.com/Mcm190/CrazyTaxiRecomp/issues/4)). The motion blur blends each picture with the one before, and that one was drawn narrower and off to the side. The replays were also squeezed. Both now look as they do in 4:3, with only the game's own motion blur.

![The same moment of the credits in 1.0.4, with the taxi repeated sideways, and in 1.0.5](https://raw.githubusercontent.com/Mcm190/CrazyTaxiRecomp/v1.0.5/docs/images/credits-before-after.jpg)

*The same moment in 1.0.4 and in 1.0.5, both in 16:9.*

**From 1.0.4**

- **Fixed: the end credits stuttering at a few frames per second, or seeming to freeze** ([#3](https://github.com/Mcm190/CrazyTaxiRecomp/issues/3)). The replays shown next to the credits are blended with their own previous pictures, and copying each of those back from the graphics card was far too slow, more so at higher resolutions. The credits now run at full speed.
- **Fixed: the replays in the credits flashing over the whole screen** with 2x or 3x draw distance.

**From 1.0.3**

- **Fixed: large dark areas and shapes flashing over the picture** ([#2](https://github.com/Mcm190/CrazyTaxiRecomp/issues/2)). The game's shadows were calculated wrong when they got close to the camera.

**From 1.0.2**

- **Fixed: textures flickering with black stripes after driving for a while.** In busy scenes, most of all with 2x or 3x draw distance, the game drew more than its original graphics buffer holds, and each such frame overwrote a small piece of its textures. That can no longer happen, and everything is still drawn.

**From 1.0.1**

- Full speed and clean sound on displays between 60 and 120 Hz (75, 90, 100 Hz...).

Updating from an older version: your settings and saves are kept. The launcher builds the game from your disc once more.

**You need your own dump of exactly this disc: Crazy Taxi (USA) for Dreamcast, MK-51035, V1.004**, as `.cue`, `.gdi`, `.chd` or `.cdi`. Other regions and versions do not work; the launcher checks and tells you.

- **Windows:** unzip `CrazyTaxiRecomp-1.1.0-windows-x64.zip` and run `CrazyTaxiRecomp.exe`.
- **Linux:** `chmod +x` the AppImage and run it.

Choose your disc image in the launcher. It builds the game from it once: about 40 seconds on a 16-thread PC, longer on slower ones. It needs 1.5 GB of free space and a graphics card with Vulkan.

Press both sticks in (L3 + R3) in game for the PC options:

- 1x to 12x resolution, windowed or fullscreen
- widescreen and ultrawide up to 32:9, with the HUD in the middle or at the edges
- 120 fps with blended in-between frames, on displays faster than 60 Hz
- 2x and 3x draw distance, and an FPS counter
- on Windows, display through Vulkan or DirectX 12
- controller profiles, rumble and volume

RetroAchievements (casual mode), RecompLauncher setup and the Xbox 360 version's twelve achievements are included.

**Known issues**

- The Windows version has been played in Proton (Vulkan and DirectX 12), but the real game has not been tested on a real Windows PC yet. If setup fails, `setup.log` in the game's data folder says why.
- The setup and achievements have not been tried inside RecompLauncher itself.
- RetroAchievements have not been tried with a real account yet.
- Testing so far was mostly scripted driving in all three modes. Not every Crazy Box stage has been played.
