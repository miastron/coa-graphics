# Phases 2 and 4. Measurement and cheap performance

## Phase 2. Measurement

1. **CPU timers beside the GPU ones (built, played once).** Several dropped items wait "unless a CPU profile asks".
   `cpu_timing` sums each span's calls per frame, keeps frames where it ran, and logs medians at `LogLevel=1` as `cpu
   ms per frame (median, calls per frame)`: frame begin and end hooks, fog render, tree sway, unit walk, water
   contacts, light walk, grass constants, grass chunk setup, grass hooks, the client's original grass draw and its copy
   draws. The two draw spans are the time between hook entries, so the original draw is measured only on chunks that
   have copies. Compare the two to see whether hardware instancing of the grass copies pays (`SetStreamSourceFreq`
   already passes through the wrapper). Timing adds two clock reads per call, most on tree sway; read the first
   numbers with that in mind. Harness: `cpu_timing_checks.h`, which does not time a game frame.
   Owner's game, Elwynn Forest and Goldshire by day, 1920x1200, 23-38 fps, DXVK `d3d9.dll` in the folder, ms per frame
   (median per minute): tree sway 0.8-1.4 over 1,000-1,700 calls in the forest, 0.15-0.35 in town; light walk 0.15 rising
   to 0.65 (cause unread); fog render 0.3-0.6; grass hooks 0.1-0.2 over about 400 calls; grass copy draws 0.04-0.12 over
   about 90, one minute 0.66 (original draws 0.10-0.29, that minute 1.01); frame begin and end under 0.01; unit walk
   0.04. Our CPU work is 2-3 ms of a 27-43 ms frame; the fog GPU is 12-20 ms (march 7-15, surface lights 1.4-1.9, scene
   copy 0.3-0.4). Instancing the grass copies could save 0.05-0.1 ms of submission: not worth it. The tree sway is the
   one CPU cost worth a plan, which is Phase 7 item 4. Not seen: night, storms, a Reforged area, spells, water.
   Light walk, second log (7 minutes, Goldshire and Elwynn, 21:17-21:25): the `light table` span is 97-99% of it
   (0.25 to 0.53 ms). The walk visits 376 to 580 nodes, the client's whole table (the 64x64 grid of 20 yd cells covers
   the map; 400 nodes for three minutes of moving), so about 1 us per node, far above a read and a range check. Each
   non-hidden node is bounded (colour, share, cutoff with a square root) and copied before the view test, and every
   in-view node is ranked with list shifts and a re-composed upload. Cost did not track the node count cleanly (400
   nodes 0.45 ms, 561 nodes 0.44 ms); the cause of the climb from 0.15 ms is not proven.
   Benchmark (`light_walk_benchmark.h`, 500 nodes, 780M, warm caches, us per walk and ns per node beyond an empty walk
   of 5.2 us): hidden 27-55 (44-100), outside the view 144-249 (278-487), in view 182 (355), mixed 30% hidden, 40%
   outside, 30% in view 120 (230); cold caches (64 MB flushed before each walk): hidden 67, in view 224, mixed 203.
   Warm runs vary up to 2x between runs on this APU. Nodes cost 100-480 ns, not the game's 900: cold caches explain
   only 1.3x of the rest. A non-hidden node ran `pow` (gamma 2.2) six times (three for the uploaded colour, three in
   `UnscaledShareOfUploadedColor`) whether or not it reached the view.
   Done, uncommitted: a lamp's cutoff, view test and pool test now use the uploaded peak (`UploadedPointLightPeak`, at
   most one `pow`); the full colour and share are computed only for lamps that enter the pool. Spell lights keep the
   old path. `light_selection_checks.h` pins a hash of 4,000 seeded world and spell lights (five upload settings, two
   cameras, every verdict) taken from the old code, and checks the peak helper bit for bit over 400,000 colours.
   Best of 300 warm walks, ns per node beyond an empty walk, old to new: outside the view 258 to 178, in view 333 to
   260, mixed 218 to 181 (17-31% lower); cold-cache runs are too noisy to show a gain. Smaller than the six `pow` calls
   suggested: the rest is the cutoff's square roots, the five-plane view test (a square root each) and the node
   copies. In the game, 0.45 ms should fall by about 0.1 ms.
   Then, uncommitted: the five view planes and their lengths are built once per walk (`ViewFrustum`) instead of a
   square root per plane per node; `PointLightMeetsView` builds one per call, so the stabiliser is unchanged. Best warm
   walk of five alternating runs of the old and new binaries, us: hidden 26.9 to 15.8, outside the view 94.1 to 83.4,
   in view 135.5 to 123.6, mixed 95.0 to 84.3. A single run can mislead: runs on this APU alternate between speeds up
   to 2x apart, and one pair of processes showed a false 50% loss for in-view nodes. Compare binaries by alternating
   runs and taking the best.
2. **Pass timers in the harness (done).** `--scene performance` prints the pass timers the game logs. DXVK, 1920x1080,
   quality 2, street scene, ms: fog 3.4 (no lights) to 10.5 (flood8); march 1.2 to 7.1; temporal about 0.5; surface
   lights 0.58 with no light reaching, 0.6-0.75 with lights; composite 1.5-2.0. Owner's game, same night, 1920x1200:
   fog 11.8-13, march 2.8-3.6, temporal 0.9-1.0, surface lights 1.3-1.5, composite 6.6.
3. **The street benchmark understates the game; depth edges are the composite's cost.** Blades across the street
   (`thicket` rows) raise the composite 1.65 to 3.13 ms with lamps8 and 2.10 to 5.86 with flood8; march and surface
   lights do not move. In game, grass costs about 3.5 ms of composite (5.6 with grass down, 9.1 with it up); four open
   client shadow cascades raise nothing. Judge composite changes on the thicket rows.
4. **One minute of a game log is not a measurement.** The march and composite moved 30% for two minutes and back with
   nothing changed (owner confirmed): compare several minutes. The surface pass does not move with it.
5. **Power mode** does not explain the game's surface pass (rerun under Balanced: street within 10%). The mode is an
   overlay on Balanced, so `powercfg /getactivescheme` always says Balanced; read `ActiveOverlayAcPowerScheme` under
   `HKLM\SYSTEM\CurrentControlSet\Control\Power\User\PowerSchemes` (all zeros is Balanced, `ded574b5-...` Best
   performance) and record it beside every figure.
6. **Open: the surface pass at 1.3-1.4 ms in game against 0.6 here.** Not the shadow fill, power mode or grass. It
   points at the scene copy or the depth and scene reads at 1920x1200; read the `scene copy` column and the coverage
   line from the game, and `--scene copy-cost`.

## Phase 4. Cheap performance

1. **Cheaper composite at depth edges (done, `13028ab`).** A pixel whose depth no low-resolution tap matches runs
   `IntegrateFogAtDepth` at full resolution, and grass makes most such. `DebugView=4` (blue matching taps, green
   between, red marched again) and `--scene upsample-paths` showed few misses (street 0.05-0.96%, thicket 0.54-1.54%;
   owner's game 1.3% red in Elwynn grass, 3.7% in Duskwood canopies) but scattered, and a GPU group waits on its one
   marching pixel. Built: a stencil-marked second pass (1x devices only; multisampled devices keep one pass): the
   first pass discards pixels without a matching tap and marks the rest, the same shader draws the unmarked ones.
   Harness (DXVK, Balanced, Medium) thicket composite: flood8 5.90 to 2.98-3.15 ms, lamps8 3.18 to 2.11-2.13, unlit 2.41
   to 1.75-1.79; the image equals the one-pass image pixel for pixel (check). Played 2026-11-11: composite 2.6-2.9 ms
   against 5.3-5.5 (standing against moving, not controlled); the owner saw no difference. Open: 0.6-1.0 ms left above
   the no-march probe floor in the thicket; the same split on multisampled devices.
2. **Surface lights (done: `5cc13f1`, `d382061`; seen working in game 2026-11-11).**
   - `surface_light_area` projects each light's sphere (cut where the light alone falls under the shader's 1/1024) to a
     view rectangle; one rectangle around all is drawn, none means no pass and no copy. Pixel for pixel equal to the
     whole-view pass (harness check). The composite's scene copy is timed apart (`scene copy`) and a log line gives
     the rectangle's share of the view. A strength skip was dropped (the owner chose to keep faint lights exact).
   - Saves nothing while a lamp's sphere covers the view (Elwynn lamps: attenuation 0, 0.7, 0.03, sphere 46.1 yd),
     about 0.4 ms when no light reaches. It does not explain the game's 1.4 ms (Phase 2 item 6).
   - **Ground under lamps at night:** a dark patch where the client's own orange patch lay (read as albedo above 2,
     losing the whole light). Ground (normal Z 0.5-0.8) is now exempt from the already-lit fade and keeps the 0.5
     albedo cap.
   - **Soft sum (owner's decision):** `scene + albedo*(1 - shown)*(1 - exp(-light))`, `shown` the brightest channel of
     the client's illuminant or of `scene/0.5`, at most 1. Lumenveil's `PointLightGain`, read closely, would have
     brightened the patch (plain sum plus `2*sqrt(scene)*lamp`). Two equal lights 1.55 times one (2.03 before); lit
     ground takes 0.60 of the darker ground's lift. Expect lamps' ground light somewhat dimmer, most at dusk, on snow
     and cobbles; `SurfaceLights` is the lever. Checks write `surface-lights-night-*.png`.
   - **Shadow lift under lamps:** the client's terrain shader multiplies its own lamp patch by `0.7 + 0.3*lit`, so a
     tree shadow stayed dark under a lamp. Where a light reaches ground, the scene minus `0.5 x` shaded sky light is
     multiplied back by `1 / shade`, weighted `1 - exp(-light / 0.1)` (`ShadowLiftedScene`); the sky's share keeps its
     shadow. Ground only: shadows baked into the terrain's alpha map, and models or walls, are not covered. Harness
     `CheckLampLightUndoesTheClientsShadowOnGround`.
   - Full harness under DXVK at the last run: 1798 passes, 3 failures (the known 4x ones). Native not run. The owner's
     INI keeps `LocalLightIntensity=0.65` and `LogLevel=2` against the repository's 1.0 and 1. Lumenveil also darkens
     night where nothing lights a surface; ours does not (6.2 item 3).
   - **`lampdata.bin` (Lumenveil's lamp positions) is not taken:** positions, not lighting; it would add lamps the
     client's table lacks, needs its own MPQ extraction tool and a licence check. Revisit only if lamps are missing.
   - **The goal is Project Reforged.** If its models carry light records, our capture of the client's light table
     already sees them. One `LogLevel=2` night log in a changed area against a stock area settles it: count the
     `local light N:` lines, whether torches and braziers now have one, their attenuation. WMO lights may take another
     path (unchecked). Where the client's patch under a lamp comes from is not established; the client's light
     selection per terrain chunk (Phase 1, terrain lights 4-8) would have to be known before dividing its share out of
     the albedo, the principled alternative to the soft sum.
3. **Lit variants only where the lights project [R].** The march and composite could draw the unlit variant over the
   screen and the lit one inside the lights' rectangle. Pixels no light covers cost about 0.5 ms in the street, almost
   all in the march; near lamps can fill the screen. Wait for Phase 2 item 3.
4. **Skip fog that cannot show [R].** Every skip reason in `renderer.cpp` is a failure; none is "nothing visible".
   With a region at 0.15 density and no lights, a conservative CPU test of the level rays (`LevelRayFogAt`) can skip
   the march, temporal passes and composite.
5. **Frame-time governor [R].** The pass timers exist and nothing acts on them; the fog took 9.4-11.3 ms at Raven Hill.
   A budget setting lowers the march resolution, steps, wave rate or grass copies when the median exceeds it, with
   hysteresis (a quality switch discards the temporal history). Matters most on the Deck. Last in this phase, so
   Phase 6 has a budget.
