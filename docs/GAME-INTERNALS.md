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

## What is worth drawing

`0x0C06A246` (r4 position, fr4 radius) and `0x0C06A27C` (the same, position already in view space) test a
sphere against a horizontal cone: 1/sin and 1/tan of half the camera's field of view, at `0x0C13DBC8` and
`0x0C13DBCC`. City, scenery, cars, people and signs all go through them. `0x0C06A1FC` (fr4 degrees) sets the
cone each frame from the camera's field of view at `0x0C177624`, apart from the projection, so a wider
picture needs it widened too (`src/widescreen.cpp`).
