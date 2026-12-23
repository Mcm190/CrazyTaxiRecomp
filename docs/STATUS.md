# Status

Version 1.0.1. Every game run below was in a window, with the real disc.

| What | Checked |
|---|---|
| Arcade, Original, Crazy Box | six runs of 60,000 frames of random driving (`tools/monkey.py` does the same): no crash, no untranslated call, no unmapped access |
| Linux AppImage | first start, a bad file refused, the disc accepted, built in 39 s, played |
| Windows zip in GE-Proton11-15 | the same path, then Vulkan and DirectX 12 at 2x, and at 21:9 5x with 120 fps |
| Windows zip on Windows | CI: setup with a stand-in game only |
| Memory card | a cleared Crazy Box stage is still there after a restart |
| Achievements | licences by setting the money (Arcade C and all four at once, Original C and B), Crazy Box by clearing 1-1 with a lowered target and the rule pointed at that stage |

Refresh rates of 60, 75, 100, 120 and 144 Hz: full speed in a headless compositor (gamescope).

Not checked: RecompLauncher itself, a real Windows PC with the real game, most Crazy Box stages, a real display faster than 60 Hz.
