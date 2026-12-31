# Status

Version 1.1.0. Every game run below was in a window, with the real disc.

| What | Checked |
|---|---|
| Arcade, Original, Crazy Box | six runs of 60,000 frames of random driving (`tools/monkey.py` does the same): no crash, no untranslated call, no unmapped access |
| Linux AppImage | first start, a bad file refused, the disc accepted, built in 39 s, played |
| Windows zip in GE-Proton11-15 | the same path, then Vulkan and DirectX 12 at 2x, and at 21:9 5x with 120 fps |
| Windows zip on Windows | CI: setup with a stand-in game only |
| Memory card | a cleared Crazy Box stage is still there after a restart |
| Achievements | licences by setting the money (Arcade C and all four at once, Original C and B), Crazy Box by clearing 1-1 with a lowered target and the rule pointed at that stage |

Refresh rates of 60, 75, 100, 120 and 144 Hz: full speed in a headless compositor (gamescope).

Flickering black stripes on textures (1.0.1, player report): made to happen with 3x draw distance in Arcade, where
the game wrote 4,512 words over its textures in 30,000 frames; none with 1.0.2 and the same input.

Dark areas flashing over the picture (1.0.2, player reports): shadow volumes with vertices behind the camera. Four
scripted drives of 30,000 frames in Arcade and Original had over 1,100 volumes that do not close each; with 1.0.3
and the same input none has a vertex behind the camera (a few still do not close, with nothing to see). Of 118 pictures of one drive, 114 are identical between the two versions.

End credits at a few frames per second (1.0.3, player report): reached by setting the money and the clock. At the
player's settings (5x, 3x draw distance) on an RX 9070 XT the slowest 1% of frames took 260 ms and more, the worst 527;
with 1.0.4 the whole credits run at full speed (10,499 frames from the start, one over 20 ms), also with 120 fps, for the first part of them at 12x,
and in GE-Proton11-15 with low latency and with DirectX 12. The replay's own picture filled the screen in 75 of 196
consecutive frames at 3x draw distance, and in none with 1.0.4.

Replays in the credits repeated sideways (1.0.4, player report): any picture wider than 4:3. Ten moments of the
credits at 16:9 now differ from the same ones at 4:3 by 0.06% on average at most (8% before), and four at 4:3 are
identical between the two versions. Also looked at in 21:9, in 32:9, with 120 fps, and at the player's settings (5x, 3x draw distance)
from start to end.

RetroAchievements (1.1.0, player request), against `tools/ra_test_server.py`: a wrong password, signing in and out, the
next start's automatic sign-in, a start without the server, unlocks and progress sent as casual, and the notices at 1440p with
120 fps, also while driving. The Windows build in GE-Proton11-20: signing in, unlocks and notices. The real site was only asked
which game this disc is: 3399. Not signed in: no connection in 30 seconds of the title. Six runs of 30,000 frames of random
driving with this version: no crash, no untranslated call, no unmapped access.

Not checked: a real RetroAchievements account, RecompLauncher itself, a real Windows PC with the real game, most Crazy Box stages, a real display faster than 60 Hz.
