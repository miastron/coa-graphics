# Phases 2 and 4. Measurement and cheap performance

## Phase 2. Measurement

1. **CPU timers beside the GPU ones [R].** None exist, and several dropped items wait "unless a CPU profile asks".
   Time the hooks (tree sway, unit and light walks, grass constants, grass copy draws) and log medians like the pass
   timers. That also says whether hardware instancing of the grass copies pays (`SetStreamSourceFreq` already passes
   through the wrapper).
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
