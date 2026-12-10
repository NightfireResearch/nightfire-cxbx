# EON's unsafe behaviour, checked in Nightfire

Neon's tracker of EON's undefined and unsafe behaviour (Q:\Neon\docs\original-quirks.md, sections 2-5 and 9) lists
reads and writes out of bounds, overlapping copies, unwritten and freed memory, races and unchecked divisions and
pointers in EON's driving engine. EON's engine is Nightfire's a year on, so this file maps every row to Nightfire
(9 December 2026): whether Nightfire has the function, whether we have ported it, whether the flaw is there, and
what we did about it.

## The rule

The same as Neon's: where a port has the flaw, a guard that keeps the original's behaviour for everything the
original does safely, and only adds the out-of-range branch.

- An out-of-range read answers a zero or null entry, or the nearest entry where that is plainly what the code means.
- An out-of-range write is skipped.
- An unchecked pointer is tested; a null does nothing.
- A division by a zero divisor answers 0.
- A string copy into a fixed buffer is bounded and terminated.
- A freed pointer is cleared.
- A race gets a lock.

None of these needs `FIX_ORIGINAL_GAME_BUGS`. Every lockstep recording (missions 1-8, idle and accelerating, to tick
4500) gives the same frames and sound trace as before, and the shadow tests of the code they touch still pass. Each is
marked at the function with a short `ours:` clause. A guard that would change a result for shipped data is not taken
silently; those are listed under "Left" and "Proposed".

## What was done, by kind

- **Bounds on reads.** Checks of the form `index < size ? table[index] : 0` (or the last entry) are ours; the
  original would have read past the table:
  - the event tables (`RegisterEvent::LookupEvent`, `ResolveEvent`);
  - the auto-drive camera's response table;
  - the render method's opcode table;
  - the SND library's volume table and low-pass cutoff (outside their block only; inside it they read the
    original's own neighbouring data, as before);
  - a negative pan in `SNDI_pantoazimuth`;
  - the stream header's user data (`SNDSTRMI_parseheader`'s walk stops at four).
- **Bounds on writes.** Checks of the form `if (count < size) table[count++] = ...` are ours; the original would
  have written past the array:
  - the patch's handles (`SNDBANKI_playpatch`, twelve);
  - the user data of `SNDI_parsetimbre` and `SNDI_patchtohdr` (four);
  - `UMemory::NewClass` past class 15 (the class fails, -1);
  - `RStateManager::GetGeoPrimState`'s deferred tags (16) and states (32; a 33rd answers NULL);
  - `ModelFindShape` (the NUL is written only into its own four-character copy, never into the file's long name);
  - `URefCounterMap`'s 128-byte key (a bounded copy).
- **Null pointers.** Tests of the form `if (p == NULL) return` are ours; the original would have read or called
  through null:
  - a null event callback (`Schedule::RunTasks`, `WTrigger::FireEvents`, `EFireEventList::Process`);
  - a schedule's missing task list (`Schedule::RemoveTask`);
  - an empty filter list (`SFILTER_remove`);
  - a viewport not in the list (both `DeleteViewPort`s);
  - a failed allocation (`GameStd::Mutex`);
  - an empty rigid-body slot (`EInflictDamage`);
  - a missing AI element or tracking (`EKickAIElement`).
- **Divisions.** An envelope segment of 0 ticks gives a step of 0 (`SNDSYSI_100hzserver`, `SNDBANKI_playtimbre`); the
  original divides by zero. `mixc` returns at once for a count of 0 or less, where the original mixes 16 samples
  before its buffers.
- **Stale pointers.** `RMissileStreak::Kill` clears its GeoPrims after freeing them; the original keeps them.
- **Races.** Locks are ours where the original shares state between threads with none:
  - the timer's task list: the tick's pass, `TIMER_addtask` and `TIMER_removetask` under one lock, so a removed task
    no longer runs after its removal returns (Neon's 3a5ca546);
  - `STREAM_get`: the reader's bytes tested and its chunk taken under the stream's mutex (Neon's c027ea15);
  - the stream read loop's wait for space: the state stored under the mutex, and a release that came meanwhile taken
    up (Neon's bb829d51);
  - `STREAM_gettable`, `STREAM_state`, `STREAM_isendofstream`: the reads under the mutex;
  - `STREAM_kill`: the request list and the ring walked under the mutex, though not across its calls out.

  SndStreamFileShadow now counts the lock calls without logging them, since the two sides' differ.

## Left, and proposed

- **Pinned by a shadow test.** Guards were tried on four more and taken out: each changed a result that a shadow
  test checks against the original, on inputs past the original's bounds. They are:
  - the C runtime's character classes past 255 (CRuntimeShadowA and B test up to 383);
  - `IosBase::AddStandard`'s ninth standard stream (CRuntimeShadowB);
  - `AIndex::Construct` with a name under four characters (AudioIndexShadow's synthetic headers; no shipped name is
    shorter than eight, from a census of 1379 defines in 56 headers);
  - `UMemory::ReleaseFastBlocks`'s two list heads (CoreUtilShadow; nothing reads them before `Shutdown` clears the
    pools);
  `SNDPKTPLAY_stop`'s freed stretch data pointers were a fifth (SndStreamShadow's packet cases: the original frees
  them again at a later stop). That one is now cleared, as a departure in docs/core-deviations.md, and the shadow
  clears the original's after each stop.

- **The fx buses.** `SNDPLATFORM_setfxlevel` and the per-bus fx level and send accessors (`Voices.cpp`) index the
  voice's fields by bus. Bus 1's values are the next fields' bytes, written and read back, so a guard would change
  what plays. Left as it is.
- **`FindGlyph`** (Realgraph.cpp) reads before the glyph table for a code below 0x20, and shipped text reaches it
  ('\n'). A guard changes nothing unless a font's bytes there match the code, but no census of the fonts has been
  done. Left.
- **In-block reads.** Several reads run past one table into the next table of the same block, and the block holds
  the original's data in the original's order: the reverb's node, entry and route tables, the XA decoder's
  predictors, and the pan table. `WRoadNetwork::Init` forms row pointers past its tables but never reads them. Left.
- **The TAR value array** (`TARProperty::Destruct`) is freed with size 4 whatever its length. Changing the bucket
  would move later allocations. Left.
- **Proposed for `FIX_ORIGINAL_GAME_BUGS`, not taken:** `SNDSTRMI_create` passes the stream's pointer where its index
  belongs, so the greedy level is never set (a logic bug, not an unsafe one).

Nightfire's allocators zero every block they hand out and every block they take back (`UMemory::Alloc`,
`FastAlloc`, `FastFree`). So most of EON's "never written" rows, from EON's own allocators, have no counterpart here.
The action engine (Eurocom's) shares none of these libraries.

## The map

The EON row (tracker section, address, function) | Nightfire's | ported here (file) | the same flaw | action.

| EON row | Nightfire | Ported | Same flaw | Action |
|---|---|---|---|---|
| 2: 0x000ef940 `EonCloak::Construct` | none (EON's cloak) | - | - | - |
| 2: 0x001b2d30 `EonIndex::Fill`, short name | 0x001276c0 `AIndex::Construct` | audio/Index.cpp | yes: the '_' search and '.' scan run past a name under four characters | left: a shadow pins it; no shipped name is that short |
| 2: 0x000c6ee0 `EonSceneHandle::Construct` | 0x00076fe0 `Handle::Construct` | anim/AnimEngine.cpp | no: Nightfire reads the instance's own dimensions | - |
| 2: 0x0025d800 `SNDI_pantoazimuth` | 0x00142e90 | sound/snd/Voices.cpp | a negative pan only (a signed byte) | guard: 0 |
| 2: 0x0025a960 `SNDBANKI_playpatch` | 0x001405d0 | sound/snd/Banks.cpp | yes | guard: twelve handles |
| 2: 0x0025d2d0 `SNDI_gstrtohdr` | none; the same in `SNDI_parsetimbre` 0x00140aa0, `SNDI_patchtohdr` 0x0013f1c0 and the reader in `SNDSTRMI_parseheader` | sound/snd/Banks.cpp, Streams.cpp | yes | guard: four user-data entries |
| 2: 0x00258b90 `SNDPLATFORM_setfxlevel` | 0x00140070, and the per-bus accessors | sound/snd/Platform.cpp, Voices.cpp | yes, wider (reads and writes) | left: the values carry |
| 2: the volume and low-pass lookups | `GainDb`, `SNDPLATFORM_setvol` 0x0013df50, `SNDPLATFORM_lowpass` 0x001429f0 | sound/snd/Platform.cpp | yes; inside the block the neighbours are the original's own | guard outside the block |
| 2: the reverb node and route lookups | the same | sound/snd/Reverb.cpp | within the block | left |
| 2: the XA decode's predictor | 0x00149d80 `decodexac` | sound/snd/Decode.cpp | within the block | left |
| 2: 0x00164ff0 `NextIdleAnimation` | none | - | - | - |
| 2: 0x000bd2f0 `SetAutoDriveRotationX` | 0x00081540 `SetAutoDriveRotation` | camera/PlayerCameraA.cpp | yes | guard: the last entry |
| 2: 0x00219b80 `EonRenderMethod::Draw` | the draw loop's opcode table (37) | eagl/RenderMethod.cpp | yes | guard: not called |
| 2: 0x0015c550, 0x0015c570 `LookupEvent`, `ResolveEvent` | 0x0005a5e0, 0x0005a5f0 (283 entries, 46 null) | Scheduler.cpp | yes | guard: NULL; three callers test it |
| 2: 0x001e0790 `UIHudUnknown35c::Reset` | none (EARSUI is EON's) | - | - | - |
| 2: 0x000c5b90 `FindPointInList` | 0x0007a8a0 | camera/CameraSpline.cpp | no: `Begin()` tests the head | - |
| 2: 0x002490a0 `EonShapeSwizzleOffset` | none found | - | - | - |
| 2: `EonFindGlyph` | `FindGlyph` (under 0x001073f0, 0x00107770) | eagl/Realgraph.cpp | yes, reached ('\n') | left |
| 2: `_pctype` | `Ctype` | platform/CRuntimeInternal.h | yes | left: a shadow pins it |
| 2: 0x00136af0 `FECodeListBox::SetNumCells` | none (FEngine is EON's) | - | - | - |
| 3: 0x001b2db3 `EonIndex::Fill`, overlap | 0x001276c0 | audio/Index.cpp | no: it copies into a separate block | - |
| 3: 0x001c5e60 `EonCheckAmbienceBank` | none found | - | - | - |
| 3: 0x00257680 `dsndMixInit` | ours (the sound seam) | sound/dsndSeam.cpp | no | - |
| 3: 0x0023dd60, 0x00240de0, 0x002407a0 PathFinder | none (EON's music system) | - | - | - |
| 3: 0x00251d90 `MEMCLASS_findfree`, `NewClass` | 0x00150300, 0x00114400 | platform/RealMemory.cpp, engine/UMemory.cpp | yes | guard: the class fails; `DeleteClass` skips the table |
| 3: 0x00211e80 `ModelFindShape` | 0x000e9010 | eagl/Model.cpp | yes | guard |
| 3: 0x0008f6c0 `URefCounterMap::GetReference` | 0x00125270 (the key copy) | engine/URefCounter.cpp | yes | guard: bounded |
| 3: 0x00269ee3 `AddStandard` | 0x001310fa | platform/CRuntimeStd.cpp | yes | left: a shadow pins it |
| 3: 0x0002c7a0 `WRoadNetwork::Init` | 0x000c8950 | world/RoadNetwork.cpp | yes (pointers only) | left: never read |
| 3: 0x001516f0 `GetGeoPrimState` | 0x00092d20 | render/StateManager.cpp | yes, and the frame's deferred tags | guard |
| 3: 0x00132c10 `FEListBox::SetNumColumns` | none | - | - | - |
| 3: 0x002525c0 `MEM_copy` | 0x0010a5b0 | platform/RealPrint.cpp | no: ours is memmove | - |
| 4: the heap rows from EON's allocators (`StepAll`'s `stepped`, `EonProjectedData`, the camera's fields, the D98's +0xb8, the pedestrian's +0xec, `WeaponAudio`, `EonTargeting`, the draw entries, `UIResource::Copy`, `MadBitPointer`, `unknown130`) | no counterpart, or Nightfire's allocators zero the block | - | no | - |
| 4: 0x0001f2c0 `EonSimpleRigidBody::Construct` | 0x000b1e10 | physics/SimpleRigidBody.cpp | no: every byte written | - |
| 4: 0x0007d290 `EAudioEvent::Destruct` | not paired | - | - | - |
| 4: 0x00241be0, 0x002408e0 PathFinder | none | - | - | - |
| 4: 0x00257cc0 `SNDPLATFORM_init` | 0x0013dc50 | sound/snd/Platform.cpp | no: ours loads no DSP image | - |
| 4: 0x001974c0 `EonMemoryReleaseFastBlocks` | 0x00114540 | engine/UMemory.cpp | yes | left: a shadow pins it |
| 4: 0x00254a50 `SNDPKTPLAY_stop` | 0x0013f040 | sound/snd/Streams.cpp | yes, a double free in a shadow's cases | fixed, a departure |
| 4: `RMissileStreak::Kill` | 0x000a1460 | game/WeaponEffects.cpp | yes | cleared |
| 4: the TAR value arrays' free | 0x000ed320 | eagl/Tar.cpp | yes | left: heap layout |
| 4: the particle manager's free | `RParticleSystemManager` | render/Particles.cpp | no: freed at its own size | - |
| 4: 0x0001d590 `EonAddPhysicsObject` | none (a stack word) | - | - | - |
| 5: `PathCurrentHandle` | none | - | - | - |
| 5: 0x0024abe0 `STREAM_get` | 0x0014b520 | sound/snd/Stream.cpp | yes | lock |
| 5: 0x0024ae40 the read loop | 0x0014b730 | sound/snd/Stream.cpp | yes | lock (`WaitForSpace`) |
| 5: 0x00252910, 0x00252a40 the timer thread | `TIMER_ontick`, `TIMER_addtask`, `TIMER_removetask` | platform/RealSystem.cpp | yes | lock |
| 5: 0x00252200, 0x00251f90 `THREAD_create` | 0x0010a930, 0x0010a730 | platform/RealSystem.cpp | no: already atomic, the block read first | - |
| 5: 0x0024b3c0 `STREAM_kill` and the state reads | 0x0014bcb0, 0x0014b5d0-0x0014b610 | sound/snd/Stream.cpp | yes | lock |
| 5: 0x0023db80, 0x00242430 PathFinder | none | - | - | - |
| 5: 0x00029ba0 the feedback thread | 0x0004fe10 `IFeedback_Thread` | engine/Feedback.cpp | values only | left |
| 5: single words polled (the SND thread, FILESYS, the tick counts) | the same | sound, platform/FileSys.cpp, RealSystem.cpp | none on x86 | left |
| 9: 0x0025a3c0 the envelopes' step | 0x0013b7b0 `SNDSYSI_100hzserver`, 0x00140260 `SNDBANKI_playtimbre` | sound/snd/System.cpp, Banks.cpp | yes | guard: 0 |
| 9: 0x0025da30 `mixc` | 0x00143b40 | sound/snd/Mixer.cpp | yes | guard |
| 9: 0x00095570 `DebugUIntVariable::Fraction` | none | - | - | - |
| 9: 0x00210bc0 `DeleteViewPort` | 0x000ee0a0, 0x000f3540 | eagl/View.cpp | yes | guard |
| 9: 0x0025e360 `SFILTER_remove` | 0x001444a0 | sound/snd/Filters.cpp | yes | guard (the back link left as the original) |
| 9: 0x0015f690 `Schedule::RemoveTask` | 0x0005bc70 | Scheduler.cpp | yes | guard |
| 9: 0x0026a1c7 `GameStd::Mutex::Construct` | 0x001313fe, 0x0013142b, 0x00131434 | platform/CRuntimeStd.cpp | yes | guard (the STL's own head allocations left) |
| 9: 0x000804c0, 0x00080590 the events' objects | 0x00040530 `EInflictDamage`, 0x00040710 `EKickAIElement` | game/EventsB.cpp | yes | guard |
| 9: 0x00161df0 the time step | 0x0005c740 | Scheduler.cpp | yes | already under `FIX_ORIGINAL_GAME_BUGS` |
| 9: 0x002557b0 `SNDSTRMI_create` | the same | sound/snd/Streams.cpp | yes | proposed, not taken |
| 9: 0x00118060, 0x001050b0, 0x000f9490 register leftovers | not paired | - | - | - |
| 9: 0x0014e690 RDTSC | none | - | - | - |
| 9: the `VU0_` loads | ported to C | platform | no | - |
