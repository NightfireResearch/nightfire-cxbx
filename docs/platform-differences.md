# Platform differences

What the Xbox, PS2 and GameCube versions do differently, by subsystem. Details live in the linked docs; this is the
index. Addresses are each platform's own (Xbox `default.xbe`, PS2 `ACTION.ELF`, GameCube `/GameCube_US/Nightfire.elf`
in Ghidra). An entry marked *(to detail)* is known but not yet written up. Our builds on the other consoles' data,
where most of these were found: [console-data.md](console-data.md).

## Platform layer

Each version has its own platform layer under the shared game code: graphics (Direct3D 8 on the Xbox, the GS and VU
on the PS2, GX on the GameCube), sound, input, file system, memory cards / saves and threads. The GameCube's sources
are under `Q:/SS/source/Gamecube/` (its fatal-error paths name them, e.g. `GC Common/GC FontInc.cpp`). Our
replacement of the Xbox's layer: docs/cxbx-removal-plan.md, docs/action-standalone.md, docs/action-portable.md,
docs/driving/portable.md.

## Rendering

- **Resolution.** PS2 512x512; Xbox 640x480 (docs/architecture/rendering.md: viewport, fades and background movies
  are all 640x480). `Script_SpriteStart` rescales sprite coordinates to 512x448 on the PS2, where the Xbox stores them
  raw (docs/nightfire-port-lifts.md).
- **Back-face culling of effects (GameCube bug).** The GameCube culls a number of effects the Xbox draws: the dust and
  gas when a bullet hits a drone, and explosion effects in the final mission. They are flat additive meshes with depth
  writes off (`Blast_frame_*`, `flash`, `HitSpark`, `gas_steam`, `smoke_*_dust`). The Xbox draws them double-sided;
  the GameCube data has the double-sided bit (bit 28 of each strip group's first word) clear on most of them, so GX
  culls them. Also, the GameCube's `psiDrawParticleList` always sets back-face culling, where the Xbox's sets no cull
  mode and inherits the last mesh's. docs/gc-data.md, docs/original-bug-fixes.md.
- **Render methods (driving engine).** The Xbox's are data on the disc (`eaglrm.o`, `bondrm.o`: NV2A vertex shaders,
  register-combiner set-ups, packet programs); the PS2's are VU1 microcode in the same files, the GameCube's C++
  classes over the TEV in `driving.elf`. The three sets do not pair one for one (the Xbox alone has `BondCarShadow`,
  `BondCarSpecularBump`, the `BondRoad*` methods...). docs/ps2-driving.md, docs/gc-driving.md.
- **Car lighting tuning (driving engine).** The car materials' lighting comes from
  `data\tuning\render\carrender\default.tun` (`GAME::CarLighting*Props`), and each version's file is tuned for its
  own renderer. The PS2's against the Xbox's: `[Dull]Ambient{vanquish}` 0.57 / 0.26, `[Dull]Diffuse` 0.80 / 0.386,
  `[Paint]Reflect` 0.38 / 0.2, `[Chrome]Ambient` 0.98 / 0.3, the defaults 0.5 / 0.2-0.25, and 1,180 keys / 970 (the
  PS2's `Desat`, `Skyblend`, `Refl*`...). Ambient and diffuse are mostly about twice the Xbox's, but not uniformly, so
  no one scale converts them: the PS2's cars drawn with the Xbox's methods come out 1.4-2.4 times lighter on the
  body. Some missions' `render\lighting\*.tun` differ too (Paris's `Light2{World}` 0.478 / 0.258).
  docs/ps2-driving.md, "Car lighting tuning differs". The GameCube's file is not yet compared. *(to detail)*

## Asset quality

What each disc holds, from the conversions' file-by-file comparisons (docs/gc-data.md, docs/ps2-data.md,
docs/gc-driving.md, docs/ps2-driving.md). In short: the Xbox's movies and sound are the best; the GameCube's sound
is the poorest; the PS2's movies are the lowest resolution.

| | Xbox | PS2 | GameCube |
|---|---|---|---|
| Action movies | XMV (WMV2), 640x480 | MPEG-2 (PSS), 512x512, a fifth less detail across; 16-bit PCM at 48 kHz | HVQM4 1.5, 640x480, 29.97 fps; IMA ADPCM at 32,028 Hz |
| Action sound effects | Xbox ADPCM, mostly 22,050-32,000 Hz (some 44,100 Hz stereo) | SPU ADPCM; rates seen in HendersonA 11,025, 12,000 and 22,050 Hz (no full census) | DSP ADPCM, mostly 19,000 Hz or less, a third at 11-12 kHz; stereo split into two mono samples; 78 MB of samples against the Xbox's 148 MB |
| Action music | Xbox ADPCM stereo, 44.1 kHz | SPU ADPCM stereo, 32 kHz | IMA ADPCM stereo, 32 kHz |
| Speech | in the banks, 22,050 Hz mono | streamed, SPU ADPCM 22,050 Hz mono | *(to detail)* |
| Action textures | DXT1/3/5, A8R8G8B8 | 4- and 8-bit palettes | CMPR (DXT1), RGB5A3, RGBA8: the HUD and menu art the Xbox's sizes, but RGB5A3 or CMPR where the Xbox has 32-bit |
| Driving movies | EA MAD, 640x480, 5.1 audio at 48 kHz | *(to detail)* | EA MAD, 640x448, stereo at 32 kHz |
| Driving streams | EA-XA, 48 kHz | *(to detail)* | EA-XA, 32 kHz |
| Driving images | DXT, 8- and 32-bit | 4-, 8- and 32-bit; of 2,028 images in both, 121 another size (the PS2's often smaller); 356 Xbox-only images (car specular maps, effects) | mostly 8-bit and DXT1, no mip levels |

## Loading screen

- **Loading dots** (the action game's loader).
  - Xbox: `ShowLoadProgressScreen` (src/action/gfx/LowLevel.cpp), six dots, always gold: lit `0xff7b5416`, unlit
    `0xff1f1505`. Every 12 frames one more lights, up to six, then they go out one at a time.
  - GameCube: the colour follows the loading picture. `FUN_8000ddac` sets a palette index when the picture is set: 0
    (orange) for `HT_Texture_Castle`, `Henderson`, `Tower` and `Tower2` (0x030000d0, d2, d5, d6), 1 (blue) for any
    other (`Evil`, `Power`, `Space`, `General`...). The palette table at 0x801da6dc holds four colours per entry, dim
    then three brighter: orange `#3e2a0b #885c18 #b97f22 #f6a82c`, blue `#0b2a3e #185c88 #227fb9 #2ca8f6` (orange with
    red and blue swapped). `FUN_8003c718` fills six dots with the dim colour and runs the three bright ones along the
    row, one dot every 5 frames, wrapping round; `FUN_80035470` draws them, 22 pixels apart as on the Xbox. A debug
    switch, "Loading Blob Pos" (0x801c7ec0), offsets them.
- **Hard-disk cache (Xbox only).** The Xbox's file system state machine can cache level data on the hard disk (`Z:`,
  states 5-9); ours skips those states (docs/architecture/audio-loading-saves-scripts.md).

## Debugging

- **Asserts and debug output (GameCube only).** The GameCube build keeps the game's debug `printf` checks and
  `platform_fatal_error_handler` asserts, which the Xbox build compiled out (every one, matched to its Xbox function:
  docs/gamecube-checks.md), and a dormant debug tweak menu with overlays (heap map, statistics, texture viewer) and
  switches such as "Loading Blob Pos" (docs/gc-debug-overlays.md).

## Multiplayer

The human players take slots 0-3 on all three; the bots follow from slot 4. Each version's `MP_Start` clamps the bot
count:

| | Human players | Bots | Agent slots | Where |
|---|---|---|---|---|
| Xbox | 4 | 6 | 10 | `NUM_PLAYERS`, `NUM_BOTS`, `NUM_AGENTS` (src/action/game/mp/MPLimits.h); `MP_Start` (src/action/game/mp/multiplayer.cpp) clamps `numBots` to `NUM_BOTS` |
| PS2 | 4 | 4 | 8 | `MP_Start` 0x00184150: `if (4 < numBots) numBots = 4`, `BOT_init(i + 4, ...)` |
| GameCube | 4 | 6 | 10 | `MP_Start` 0x800d1f00 (unnamed in Ghidra, matched by its body): clamps to 6, bots from slot 4 |

The menu text has "Setup Bot 1" to "Setup Bot 16" on the Xbox. docs/architecture/player-weapons-mp.md, "The bot
limit".

## Structures

- The PS2's camera block is 0x50 bytes, the Xbox's 0x48 (docs/nightfire-port-lifts.md).

## Checked, and the same on all three

- **Lip sync in play.** Outside cutscenes a face talks only when a drone says a line whose `Drone_SfxInfo` entry names
  a speech script (`NDrone2_SpeechSFX` plays the script, which carries the line's sound, instead of the sound alone);
  in cutscenes any script on a head with morph targets is the face's speech (`AnimFacialBlend`, engine/Anim.cpp).
  The table has 0x15a entries on all three (PS2 0x002820f0, GameCube file offset 0x1f4a5c in Nightfire.elf), and the
  same 61 have speech scripts: 57 in-game Castle lines (`HT_Script_Speech_CAS_IG_*`) and 4 of Mayhew's
  (`M2_MAY_SCOLDING`). The final mission's in-game lines (`SFX_CHR_SPEECH_ISS_IG_DRA_*`) have none on any version, so
  the face behind the glass only blinks, takes its moods and moves its eyes.
