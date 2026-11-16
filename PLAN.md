# PLAN

Roadmap for CoAGraphics, in the order agreed with the owner on 2026-11-10. Harness checks never establish in-game
behaviour; figures come from the Radeon 780M harness (native D3D9 or the owner's DXVK) or the owner's
`CoAGraphics.log` unless stated. Committed and installed: the 2026-11-10 performance session (`328a58c`, `8b956bc`;
the owner's verdict on its look is pending, Phase 1), the surface-light rectangle (`5cc13f1`) and the soft sum and
shadow lift under lamps (`d382061`, seen working in game 2026-11-11), the stencil composite (`13028ab`). Committed,
not installed: the Phase 3 transfer sheet (`24fcad9`, harness only). Phase 3 step 2, relative light strengths
(`5a745bb`, `a350256`), is installed and the owner saw it working in game on 2026-11-12. Installed, never committed: the
spells-first build of 2026-11-12/13 (Phase 3, "Spell lights on surfaces"), now superseded; played once, spells and lamps
fight for slots. Committed and installed 2026-11-15: the reserved spell slots (`f833105`; spells filled the slots in
the log, the owner's verdict on the look is pending) and the CPU timers (`06e3f05`). Committed, not installed: the
cheaper lamp selection (`af0fe62`) and the view planes built once per walk (Phase 2). The large items have files in
`plans/`; the design and evidence behind the code are in `docs/`.

## Rules for every item

- A meaningful behaviour change gets a harness check that fails before the fix and passes after it.
- Look-changing items need a before/after harness image and the owner's eyes.
- Ask before launching the client; install only when the owner says it is closed (AGENTS.md).
- Constraints: ps_3_0 only (no compute, no atomics, 32 temporaries; X4505 is the limit that blocks strided shadows in
  the lit noisy variants). Must run on native D3D9 and under DXVK/Proton (Steam Deck).
- Judge shader changes on the lit `flood8` rows of `vfog_harness --scene performance` (under 1% run to run); unlit rows
  move 20-25% with the APU clocks. Water: `--scene water-performance`. Copies: `--scene copy-cost`.
- **[R]** marks items from the review of 2026-11-10: unbuilt, read from code, costs are estimates. Checked: the sources
  and shaders here, DXVK's `d3d9_device.cpp` for alpha-to-coverage, wowdecomp for the client's use of it.

## Order

| Phase | What | Why there |
|---|---|---|
| 1 | One game session before anything new | Much has never been seen in game; more on top hides regressions |
| 2 | Measurement | Small; later decisions wait on the numbers |
| 3 | Settings that transfer | The owner's largest problem; every later look change is judged by its sheet |
| 4 | Cheap performance | Lights' screen projection done; the rest ends with a budget |
| 5 | Structure | Easier before more hooks arrive, on the baseline Phase 1 verified |
| 6 | Visuals, cheapest first | Each new cost lands under the governor of Phase 4; clouds (6.5) last |
| 7 | Big bets | Largest and riskiest; the froxel result decides two other items |

Performance programme steps (owner-approved 2026-11-10): 1 measure, 2 storm composite at 6 taps, 4 glow correction
done; 3 surface lights done (Phase 4); 5 froxel prototype and 6 grading lookup table in Phase 7; 7 water breakdown in
Phase 6. Pass timers (march, temporal, surface lights, composite) log as "fog pass gpu ms (median)" at `LogLevel=1`.

## Phase 1. One game session before anything new

Nothing new is built until the owner has played what is committed. Read `CoAGraphics.log` afterwards.

- **Glow correction (step 4):** the look of lamp and torch glow on the ground.
- **2026-11-10 lights (`328a58c`, `8b956bc`):** spell lights scaled apart from lamps, a flying spell's light at its
  head, lights filling the client's shadows on the ground.
- **LuxVelum ports ([plans/luxvelum.md](plans/luxvelum.md)):** god rays steady while turning past branches; shafts and
  the own character, also on a mount or vehicle; the new defaults (`ClassicNoise=0`, `TransparentFog=1`, Outland and
  Northrend lamps at 8); storms with lamps and noise; lamp-lit streets and spell lights of the stabiliser set.
- **Outland and Northrend region fog:** ported (`40da028`) and never seen there; may conflict with local config.
- **Waiting on the owner from earlier:** Back to live time, the multisampled depth skip, SurfaceLights near torches
  and its daylight fade, DXVK `customVendorId` (Engine inputs), the zeppelin map-ID log.
- **Surface-light rectangle and ground fix:** no dark patch under lamps at night, the pool under a lamp not too
  bright; at `LogLevel=1` the `scene copy`, `surface lights` and coverage lines; at `LogLevel=2` in a Reforged area at
  night against a stock area, the `local light N:` lines.
- **8 point lights with the patched exe** (Patch No. 67), if wanted: `LocalLights=1`, `SurfaceLights=0`,
  `FarClipMax=0`, a copy of the client folder, read the log for "far clip", "call site", "differs", "layout",
  "LightStay". Open: Reforged shader coverage, terrain lights 4-8 doubling, whether LightStay is patch No. 68 not 70.

## Phase 2. Measurement

Details in [plans/performance.md](plans/performance.md). CPU timers are committed and installed (they log at
`LogLevel=1`); two game logs (Elwynn and Goldshire, by day) are in the plan: our CPU work is 2-3 ms of a 27-43 ms frame,
tree sway (1.0-1.4 ms in the forest) is the one cost worth a plan (Phase 7 item 4), grass instancing is not worth it.
The light walk (0.45-0.65 ms) visits the client's whole light table; a benchmark and two behaviour-preserving
speed-ups (pinned by a golden hash) cut it by about a quarter in the harness, not yet seen in the game.
Open: a game log of the faster walk (and whether its time still climbs with the table), the same at night, in a storm
and in a Reforged area, and the surface pass at 1.4-1.9 ms in the game against 0.6-0.75 in the harness. The 5-spells-
in-4-slots lines (19:58:30) are probably a fading light overlapping a new one; unchecked.

## Phase 3. Settings that transfer (agreed with the owner, 2026-11-10)

The owner's problem: 145 keys, many competing or overlapping, wrong a few hundred yards on, in other weather or at
another hour. Plan, sheet results and steps: [plans/settings-that-transfer.md](plans/settings-that-transfer.md).

- Step 1 (transfer sheet) and step 2 (relative strengths): done.
- Step 3, spell lights on surfaces: [plans/spell-lights.md](plans/spell-lights.md). The reserved spell slots are built
  and committed (`f833105`), not installed, not played.
- Steps 4-6 open: retire the overlapping chains, fewer settings in sight, zone overrides as shipped data.

### Fog near the character (owner's question, 2026-11-13; waiting on a screenshot)

The owner: fog should be nearly zero around the character, with visibility falling quickly past some range, more or
less with density. Real fog is as dense next to you as far away; near things look clear because little fog lies
between, and that is how ours works already (transmittance by distance). From `fog_model.cpp`: the haze layer starts
at the camera but is thin; the ground fog starts 12 yd out (`kGroundStart`); the distance fog starts where the
client's fog starts. Every start is measured from the **camera**, so with the camera zoomed out 15-20 yd the
character already stands inside the ground fog. Making the fog thinner near the character saves no spell-light cost:
the march evaluates each light at each step whatever the density.

Open, until the owner sends a screenshot of a spot that looks too foggy close up:
- What is seen there: fog density, light halos in the air (local lights' scattering), or the ground fog reached by a
  zoomed-out camera?
- If the last: measure the ground-fog start from the character instead of the camera (a look change everywhere; sheet
  before and after).
- Should density stop moving the clear range below some distance, as the owner suggests?

## Phase 4. Cheap performance

Details in [plans/performance.md](plans/performance.md). Items 1 (stencil composite) and 2 (surface lights) are done.
Open: 3 lit variants only where the lights project, 4 skip fog that cannot show, 5 frame-time governor (last).

## Phase 5. Structure

1. **`hooks.cpp` split** (about 3000 lines; needs the owner's go-ahead): move the `Test*` stand-ins first, then
   call-site patching behind `hook_patching.h`, then water, transparent fog, wind and spell lights, far clip; shared
   frame state into a `HookFrame` struct. One commit per step, `ctest` at baseline. A `FramePhase` state machine and
   splitting diagnostics out of `Renderer` and `WaterRenderer` come after.
2. **`DllMain` patches client code under the loader lock;** move to first `CreateDevice` (needs the game).
3. **As time allows:** share constant register numbers between HLSL and C++ (or check against the compiled constant
   table); one vertex shader per device. Harness: one `.cpp` per `*_checks.h`, a `TEST(name)` registry, WARP golden
   images, round-trip tests for `tools/convert_*.py` and the new extractor; `/analyze` and ASan presets (ASan component
   missing here).

Baseline: `ctest` shows 13 failures natively (the Multisampling=1 group or config-save, flaky); under DXVK 3
multisampling failures, and the 4x early composite check is occasionally flaky. Keep `CoAGraphics.pdb` of each install
for crash dumps.

## Phase 6. Visuals, cheapest first

- 6.1-6.4 (small ones, ambient and light occlusion, water, the Lumenveil review): [plans/visuals.md](plans/visuals.md).
- 6.5 volumetric clouds, last: [plans/clouds.md](plans/clouds.md).

## Phase 7. Big bets

1. **Step 5, froxel prototype.** First here, since it decides items 2 and 3. Prototype only, behind a setting, default
   off: ps_3_0 needs a ping-pong atlas, so compare cost and look against the march before anything ships. Related
   older ideas (look changes, unbuilt): a `SunVisibility()` atlas (about 120x68x24 against 4.1M per-pixel traces at
   Quality 2; shafts are 0.9 ms of 3.5 unlit, the lights loop is the larger cost: flood8 11.8 ms against 3.5) and a
   near/far split with a closed-form tail checked against CPU `LevelRayFogAt`.
2. **Mist over water [R],** if froxels stay. A Forever look we lack. A camera-centred liquid map built like the snow
   map feeds a low layer above the water at night and dawn. The 32 temporaries make it hard in the current march.
3. **Checkerboarded march [R],** only if froxels are dropped. March half the texels per frame and let the temporal
   filter fill the rest; could save about half of the 2.7-2.9 ms march; ghosting is the risk.
4. **Tree bend by vertex shader rewrite [R].** [plans/treewind.md](plans/treewind.md) lists it as the alternative to the
   bone route; a smaller job now the grass and snow rewrites exist; the free registers and per-draw tree flag must be
   read from the client's M2 vertex shaders first.
5. **Ground relief (parallax occlusion; Lumenveil review):** splice a ps_3_0 fragment into the client's terrain and
   model shaders at `CreatePixelShader`, swap twins per draw, fake `GetPixelShader`; heights built at run time on a
   worker thread; models first. Needs wrapper plumbing we lack; order: draw log and profiler, splicer with a harness
   check, model heights, then terrain. About 40 height taps per pixel within 40 yd.
6. **Step 6, grading lookup table and final-pass merge.** Last, or dropped: it saves about 0.3 ms under DXVK at Deck
   resolution, and both passes are off by default.

## Engine inputs, open and unplaced

Take one when a phase touches its code, or when the owner asks.

- MSAA under DXVK on NVIDIA/Intel: DXVK answers RESZ only for AMD vendor IDs, so `ProbeDriver` finds nothing; the log
  and the docs name `d3d9.customVendorId = 1002`, untested in game (Phase 1). A DXVK patch would be the real fix.
- **Northrend zone lights (found 2026-11-11, unbuilt).** The client picks a zone's light from eleven outlines in the exe
  (`s_zones`, lights 914, 825, 959, 862, 1847, 1703, 1796, 1777, 1792, 1589, 1740); `fogdata.bin` holds those as 2 to
  23 yd spheres, so every Northrend zone's fog is the map-wide light's. A fix puts the outlines into
  `tools/convert_client_lights.py` as zone lights and regenerates from the owner's tables. A look change across
  Northrend; unseen in game either way. The sheet's two Northrend contexts already use the outlines.
- Weather: read `DNInfo.m_weatherIntensity` `0xD38B4C` (continuous 0-1) instead of the storm blend (look change).
- Liquid: keep the camera's liquid type and underwater depth (`SceneCamLiquidStatus` `0x780620`); classification by
  type id 9/17 and path substrings may not match CoA's DBCs.
- Glow through `EffectGlow::SetParameters` (`0x8BFDE0`) instead of raw byte writes; a time-of-day freeze touching only
  visuals (hook the end of `UpdateDayNight` `0x4F8410`); unit ripple events at `0x71CF16`.
- The client picks four lights per model and unlinks a model's light when it is not drawn (`M2Scene.cpp:876`); invisible
  GM models write no depth, so fog treats them as background.

## Record: measured, decided, done

**Glow correction (step 4, `vf_composite.hlsli`, `328a58c`).** For shadowed, authored-noise-free composites, `fog = sum
w (tap - G(tap ray)) + G(pixel ray)`; G integrates the light chord with four graded pieces of two Gauss points
(`kInnerGlowPieceFraction` 0.3). Harness `CheckGlowBetweenGrazingTaps`: error 0.0012 against 0.0202 for plain
interpolation. Benchmark before to after (ms): flood8 mid 11.40 to 10.40, high 14.60 to 12.64; lamps8 mid 5.11 to 4.94.
Unshadowed composites regressed (Q1 2.78 to 3.43, unconfirmed), so it applies only to shadowed ones. Owner log, Raven
Hill, 2026-11-10: composite 4.5-6.0 ms (6.0-9.3 before; not a controlled comparison), fog total 9.4-11.3.

**Performance**
- Folded layer terms in the march (`d9c04e9`): derived-flood8 14.29 to 11.85 ms. Dropped: hoisting phases per pixel and
  shared density variation (register limit), a single `exp` in `HeightProfile`. Not done: stepping over `[first layer,
  layers end]` (moves the look).
- Frame pipeline: one depth refresh per frame skipped when the client wrote no depth; surface lights write a second
  texture the composite reads; god ray copy from the lit scene. 780M under DXVK: colour copy 0.30 (1280x800) to 0.83 ms
  (1080p 8x); depth refresh 0.36-0.90 ms. Not seen under MSAA in game. Wrapper state shadowing and
  `D3DCREATE_PUREDEVICE` dropped unless a CPU profile asks (Phase 2).
- Not worth it: one low-resolution linear depth (under 0.1 ms), temporal variance clipping and blue noise (look change,
  no noise metric), anisotropy cache, overlay state block, tree sway mutex, lazy shader variants (18 ms for 42).
- Ruled out: pixel-projected and hierarchical-depth reflections, epipolar sampling, 1D min-max shadow mips.
- Open, unplaced: a single-tap temporal option (drops the history-depth pass, ghosting risk); noise volume mips (128^3,
  LOD from step length); late god rays merged with the composite copy (`GodRays=0` by default).

**Done and committed:** map ID from `DayNight::s_mapId` `0xD38AC4`, tree sway placement cache, bounds, player position
and ring-ordered light walk, grass shader cache by token hash, low-sun shadows, config parsed once, `/GL /LTCG`; test
seams, shared core and D3D helpers, `--filter`, evidence and format checks, `/W4 /WX`, release PDB; the LuxVelum
st0ny-dev port ([plans/luxvelum.md](plans/luxvelum.md)) with the Outland and Northrend region fog (both wait for Phase
1).

## Open questions

- Does the owner give the go-ahead for the `hooks.cpp` split before the visual work (Phase 5)?
- Spell slots (Phase 3): maximum `SpellLightSlots` and its default, after the cost measurement; surfaces-only spell
  lights if the fog share is too high (owner's eyes on the side-by-side image).
- Fog near the character (Phase 3): what the owner sees close up; waits on a screenshot.
- Phase 3 step 4: may `Exposure`, the region density keys and `Ambient` be retired now, given the sheet shows them dead
  or duplicate? Is "fog effects at their own distance" the owner's name for `TransparentFog`?
- Which settings does the owner re-tune most, if not the light strengths?
- Outland lamps are dim at night under the new gains (bright Outland night sky): soften with a lamp exponent of about
  -0.25, or leave it? Should a fog-free lamp halo give Hellfire lamps a glow in the air?
- Which client Shadows setting do target players run? It decides the cost of the screen-space trace.
- Is the default peak-normalised phase (`ClassicPhase=0`) intended? Raising `g` lowers total scattered light.
- Check `jealous-sound/coa-vfog` and Lumenveil's changes to shared files for newer commits.
- Which Lumenveil features first? Suggested: tooling, corpse lights, rain rings, effect lights step 1, model relief.
- Do shadow bands and `s_needsRebuild` matter for visibility caching?

## Sources

Wronski, "Volumetric fog" (SIGGRAPH 2014); Cichocki, "Optimized pixel-projected reflections" (ARTR 2017); Engelhardt and
Dachsbacher, epipolar sampling (I3D 2010); Chen et al., 1D min-max mipmaps (I3D 2011).
