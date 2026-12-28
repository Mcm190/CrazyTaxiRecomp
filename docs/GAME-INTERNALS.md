# Crazy Taxi (USA) internals

Disc MK-51035 V1.004. `1ST_READ.BIN`: 1,468,208 bytes, SHA-1 `8b5bd2a2380799e4e1de46cf801c352fd90c2f3e`, linked at `0x0C010000`.

The framework's own study of this game: [widescreen](../dreamcomp/engine/docs/widescreen-crazytaxi-study.md), [config notes](../dreamcomp/engine/games/crazytaxi/crazytaxi.toml).

## City blocks

`0x0C04C7DC` draws the city every frame and branches on `[0x0C1EBF2C]` to one of three loops: 0 at
`0x0C04C84C` (seen in Arcade mode), 1 at `0x0C04CCF8`, 2 at `0x0C04D01C`. Each goes over the blocks listed
for the stretch of road the camera is on, in two lists.

- Loop 0 asks `0x0C04D3F6` (r4 block, r5 stretch, r6 list, fr4 distance) whether to draw; its limits are
  2000 to 7000, by block and stretch. The other two loops use one limit, handed to them in fr4 (2500, 3000).
- `0x0C02E17A` (r4 block, r5 list, fr4 distance) draws the block if it is loaded, else queues it.
- Blocks are streamed from the disc into 288 slots of 8 KB at `0x0C640000`. The slot table is at
  `0x0C26A2FC`, 24 bytes each: state (0 free, 1 waiting, 2-3 loading, 4 loaded), file, further slots used,
  priority, uses this frame, data. A slot is freed after a frame without use.
- The view's far plane is 300 in both projection functions.

`src/drawdistance.cpp` hooks these. Distant blocks are let in only while 72 slots stay free, so near ones
never wait for them.

The hardware's parameter buffer holds 20,408 packets (`TA_ISP_LIMIT` 0x9FB00, in each of two 4 MB halves).
Arcade reaches 20,910 at the original distance and 33,794 at 3x. The game writes its background plane at
`TA_ITP_CURRENT` after the last list, so that must stop at the limit or the plane lands in texture memory.

## Shadows

Shadows of buildings, trees and cars are modifier volumes, clipped against the near plane by the game itself. The
clipper calls its helpers with `fschg` in the delay slot of the call, so they run with 64-bit `fmov`. Translated with
the wrong size, the helpers write over the view matrix, and the rest of the volume lands behind the camera.

## End credits

After the result screen of a good game (seen with $24,000 in Arcade) the credits roll next to replays. Their motion
blur is a render to texture (`FB_W_SOF1` bit 24) nearly every game frame, drawn into the next one: about 4,000 of them
from start to end. A vblank may fall between such a render and the picture that uses it (every other frame for
stretches at 3x draw distance), so it must never reach the window.
The texture is 512x480 and the replay's projection is centred on x = 256. The next replay picture draws all of it over
itself at half strength, and the screen shows its columns 96 to 416 at x = 0 to 320. All of that is 2D for a 4:3 picture, so
the replay in the texture must be 4:3 too, however wide the window is (`hud::unwiden_texture`).
To get there in a development build: `CT_POKE=4000:0C1EC4C8:4:249F00,4300:0C1EC4B4:4:1` during an Arcade game.

## What is worth drawing

`0x0C06A246` (r4 position, fr4 radius) and `0x0C06A27C` (the same, position already in view space) test a
sphere against a horizontal cone: 1/sin and 1/tan of half the camera's field of view, at `0x0C13DBC8` and
`0x0C13DBCC`. City, scenery, cars, people and signs all go through them. `0x0C06A1FC` (fr4 degrees) sets the
cone each frame from the camera's field of view at `0x0C177624`, apart from the projection, so a wider
picture needs it widened too (`src/widescreen.cpp`).

## Modes, earnings and licences

| Address | What |
|---|---|
| `0x0C1EBF2C` | mode: 0 Arcade, 1 Original, 2 Crazy Box |
| `0x0C1EBF34` | Crazy Box stage, 0 to 15: 1-1 is 0, 1-S is 3, 2-1 is 4, S-S is 15 |
| `0x0C1EBF58` | 9 while the result screen is up |
| `0x0C1EC4B4` | time left, in frames |
| `0x0C1EC4C8` | money earned, in cents |
| `0x0C2A6CE8` | licence on the result screen: 999 at $20,000, 99 at $10,000, then 0 S, 1 A, 2 B, 3 C, 4 D, 5 E, 6 none |
| `0x0C2A6C1C`, `0x0C2A6CB8` | result screen's frame counter, and the frame the licence is shown |
| `0x0C2A6E2C`, `0x0C2A6E28` | Crazy Box stage cleared, failed |

`0x0C05854E` turns earnings into a licence: $1,000 D, $2,000 C, $3,000 B, $4,000 A, $5,000 S.
`0x0C05ABE8` runs when a Crazy Box stage is cleared, `0x0C05AC3A` when it is failed.
The achievements (`tools/achievements.json`) are built on these.
