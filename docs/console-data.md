# The engines on the PS2's and GameCube's data

Experimental builds of our action and driving engines that load another console's discs in place of the Xbox's.
The game code stays the Xbox port; what changes is how files are found and how formats that differ become what the
Xbox code expects. Each is a CMake switch, default OFF; off, the targets are built exactly as without it.

These were five branches (`gc-data`/`gc-fmv`, `gc-driving-rm`, `gc-debug-overlays`, `ps2-rooms`, `ps2-driving-rm`),
merged into `console-data` on 3 November 2026 as they stood. **None of them is finished, and none is at the
standard of the Xbox builds**: they are work in progress kept in the tree so that it does not drift from them.

| Switch | Engine | Data | Doc | Reads from the Xbox disc | State |
|---|---|---|---|---|---|
| `NIGHTFIRE_ACTION_DATA_PS2` | action_standalone | PS2 `SLES-51258` (EU) | [ps2-data.md](ps2-data.md) | nothing | furthest along: levels play with the PS2's meshes, skins, textures, sound, speech, music and movies; the time demos play the same |
| `NIGHTFIRE_ACTION_DATA_GC` | action_standalone | GameCube US | [gc-data.md](gc-data.md) | nothing | levels load and draw; sound and music play; movies decode offline but not seen in game; no button symbols; time demos not tried |
| `NIGHTFIRE_DRIVING_DATA_PS2` | driving_standalone | PS2 EU | [ps2-driving.md](ps2-driving.md) | `driving\misc.viv`'s render methods | every mission draws; no characters, roads and many methods drawn with simpler ones, car lighting tuned for the PS2 |
| `NIGHTFIRE_DRIVING_DATA_GC` | driving_standalone | GameCube US | [gc-driving.md](gc-driving.md) | `driving\misc.viv`'s render methods | every mission draws; no characters, morphs or movies; cars drawn unlit |

The GC and PS2 switches of one engine are one or the other (CMake stops on both). Only the standalone targets take
them; actioninject and drivinginject, which map the XBE, never do.

**The XBE.** No data build needs an XBE: action_standalone and driving_standalone are XBE-free
([action-standalone.md](action-standalone.md), [driving/standalone.md](driving/standalone.md)). Both driving builds
need the **Xbox disc** beside the console's (`XboxDiscPath` in settings.ini) for two files, the Xbox's render methods
`data\render\eaglrm.o` and `bondrm.o`: the PS2's and GameCube's are code or microcode for their own GPUs, so their
discs have nothing to stand in. Render methods of our own would remove that. The offline checkers (`gcdata_check`,
`ps2data_check`, `tools/gcdriving_check.py`) compare against an Xbox disc but are not needed to play.

The GameCube build's debug tweak menu and overlays ([gc-debug-overlays.md](gc-debug-overlays.md)) are a devtool for
any build, not a data switch.

## Before they are at the Xbox builds' standard

Each doc's "What is left", "Milestones" or "State" has the detail. In short:

- **Action, PS2:** one time-demo recording parts from the Xbox's ([ps2-data.md](ps2-data.md), Time demos); every
  converted primitive drawn double-sided.
- **Action, GameCube:** the button symbols; movies in game; the time demos; mesh states the data does not obviously
  give (alpha reference, clamping); HendersonA's bundle is empty in our extraction.
- **Driving, both:** skinned characters (left out of the draw lists); morph targets; the methods drawn with simpler
  Xbox ones (lit and reflective cars on the GameCube, damage, scrolling and animated textures, water, roads and their
  shadows); the car lighting tuning ([platform-differences.md](platform-differences.md)); the PS2's movies and
  speech languages; the GameCube's movies; converted GeoPrims never freed.
- **All:** only Windows tried (not the Linux, 64-bit or macOS builds, nor case-sensitive file systems); no CI job
  builds the switches.

**The default build after the merge** (3 November 2026, `tools/pe_compare.py`, both built from folders of the same
path length): driving_standalone is dev's, section for section. action_standalone is dev with `gc-debug-overlays`
merged, section for section (the only other bytes are the build folder's name in `__FILE__` strings and the
timestamps): that branch's devtools hook in `psiPostDraw` (`GcDebugOverlays_Draw`, which does nothing until an
overlay is switched on) and its `MemBlock` moved to memory.h are in every build. All four switches and both checkers
(`gcdata_check`, `ps2data_check`) build on Windows; the GC and PS2 switches of one engine together stop CMake.
