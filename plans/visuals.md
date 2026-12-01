# Phase 6. Visuals, cheapest first

## 6.1 Small ones

1. **Alpha-to-coverage under multisampling [R].** Documented limit ([docs/limits.md](../docs/limits.md)): "Alpha-tested
   foliage stays jagged". The wrapper sees `SetRenderState`, so it can set the vendor toggle while the client's alpha
   test is on and the target is multisampled, and clear it for our passes. DXVK honours both
   (`UpdateAlphaToCoverangeAndAlphaTest`): `D3DRS_POINTSIZE = A2M1` on an AMD adapter, `D3DRS_ADAPTIVETESS_Y = ATOC`
   otherwise; `customVendorId = 1002` takes the AMD path. wowdecomp shows no client use of either. Risk: DXVK drops the
   alpha test while coverage is on, so thin leaves may thin out with distance; native drivers unchecked. Almost free;
   needs the owner's eyes.
2. **Grass root shading [R].** The grass vertex shader knows each doodad's root and tip and has the vertex colour
   (`dcl_color v2`); darken toward the root. No pixel cost.
3. **Caustics on shallow water beds [R].** The water pass already reads the refracted scene and has the FFT slope maps;
   brighten the bed by the slopes' convergence, faded by depth and absorption. One or two more taps.
4. **Sharpening fades with distance (owner's idea, 2026-11-13; unbuilt).** The filter (`vp_sharpen.hlsl`) is CAS on a
   3×3 screen neighbourhood and knows nothing about distance, so far terrain and tree lines are sharpened as hard as
   a wall at arm's length, and distant detail is sub-pixel noise that comes out crunchy. The strength curve was fixed
   first (`Sharpening` now starts from nothing and reaches the old maximum at 1; the old minimum is about 0.6).
   Agreed design: no new settings, constants in the shader, tuned by eye in game. `weight = −s·fade/5`,
   `fade = lerp(1, 0.3·s², smoothstep(30, 150, viewZ))` with `viewZ` in yards, so the slider also lowers the far
   floor (at 0.5 the far floor is 7.5% of the near strength; at 1, 30%). Cost estimate: one point-sampled depth read
   and about ten instructions per pixel on a pass that already reads nine colours (not measured). Without the fog
   there is no depth texture, so the pass would keep sharpening everywhere at full strength (owner chose this).
   **Why it was parked: the depth is not there at frame end.** `ImageQualityAtFrameEnd` runs from `vf_on_frame_end`
   (`hooks.cpp`), after the interface has drawn, and the client clears the whole depth buffer while drawing 3D
   portraits and model frames (`CSimpleModel.cpp:477` `GxSceneClear(GxBufferBit_Depth, ...)`, `PortraitButton.cpp`,
   `CGxDeviceD3d::SceneClear` clears the full buffer, not a rectangle). Without game MSAA the INTZ texture is the
   client's live depth surface (`FogDevice::Depth()` returns `m_depthTexture` when `m_clientDepth` is null), so any
   frame with a portrait or model would read the world as beyond the far plane and fade the whole picture. With MSAA
   the INTZ is a copy refreshed at fog or water time and holds the world depth; a refresh at frame end would copy
   the cleared buffer (`Clear(ZBUFFER)` sets `m_depthWrittenSinceRefresh`), so it must not be called there.
   Options: (1) capture depth at world done into a private R32F texture with one extra full-screen pass (a
   `StretchRect` cannot copy INTZ without MSAA), only while `Sharpening` > 0 and fog depth exists; the sharpen pass
   samples that copy; recommended, correct with and without MSAA. (2) Move the sharpen pass to world done, before the
   interface: no copy, but it moves where sharpening sits in the frame and anything drawn after the world render
   would no longer be sharpened. (3) Fade only under game MSAA: poor fit, since sharpening matters most without it.
   Plumbing notes: `cDepthToViewZ` (c3) comes from `MapWorldDepth(proj, vp)` in `renderer.cpp` using
   `FrameInputs::glProjection`, which `EnhanceImage` does not have; the INTZ covers the whole back buffer, so the
   sample UV is `(pixel + 0.5) / depthSize`, not the viewport-relative `ImageUv`; `vp_image.hlsli` uses c0..c2 and the
   settings register c2 carries only `.x`. Harness check: render an edge against a depth texture of known depths and
   compare the steepest step near and far, and with no depth.

## 6.2 Ambient occlusion and light occlusion

1. **Ambient occlusion [R].** The client and we have none. The surface-lights pass rebuilds view position and normal
   from depth, estimates albedo and runs before the composite: a half-resolution occlusion target applied there can
   darken the ambient share only. Guess: about 1 ms on the 780M; off by default at first. Sky and water masked.
2. **Occlusion for the surface lights [R].** They cast no shadows, so a lamp behind a wall lights the ground in front.
   A short depth trace toward the strongest one or two lights stops the leak, sharing the occlusion target. In view
   only. Lumenveil's is 16 steps per light; Phase 3 wants it for spell lights: options and first step in
   [spell-lights.md](spell-lights.md), Shadows.
3. **Night darkness where nothing lights a surface [R].** Lumenveil darkens night where no light reaches
   (`NightDarkness() * Moonlit(albedoLuminance)`), so lamps stand out. A look change; judge after the soft sum is seen.

## 6.3 Water

1. **Step 7, water breakdown.** Shipped quality 2, basin scene 4.7 ms: waves 2.5-2.8 (FFT runs for any non-zero
   setting), scene reflection about 1.0, foam and specular under 0.1, ripples 0.1. In game: lake 4.56 ms, ocean 7.39.
   Reflected fog and the water-depth pass unmeasured. `WaterWaveRate=20` is the default (30 Hz possible after the
   owner's look). Left: water-depth pass (INTZ sampled while bound for stencil differs by driver, about 0.3 ms),
   alternate FFT tiles or fewer mips, reflected fog at lower resolution, atlas hitches (`EnsureAtlas`,
   `EnsureMasks`). Ripple optimisations dropped.
2. **Terrain in reflections that miss the screen [R].** They fall back to sky colours. `terrain_shadows.cpp` keeps the
   512x512 height window on the CPU; upload the heights too and march a missed reflection ray through the heightfield
   (8 to 12 steps) at the fog's colour. Cost only where the screen-space march misses.

## 6.4 From the Lumenveil review (`..\Lumenveil`, read 2026-10-23; unbuilt, mostly from reading code)

It matches us on cost and lacks our MSAA depth, image passes, FFT water, wind and real sun shadows. Both mods hook the
same five sites, so they cannot run together. Record decomp evidence in `docs/` before relying on its addresses.

1. **Tooling:** master compare key; per-section profiler; one-frame draw log to CSV; spots recorder for A/B work.
2. **Features, cheapest first:** corpse lights (`EnumVisibleObjects` `0x4D4B30`, dynamic flags `+0x13C` bit 0, health
   `+0x60`, SEH around the walk); rain rings on water; cloud shadows; glow into fog; weather and clock preview (use
   `GetType` `0x783B60`, declare `GameTimeSetMinutesPerSecond` as returning a float in ST0); effect lights by scene
   differencing (detection only first, about 1,000-1,400 lines, under 0.5 ms at 1080p; traps: early composite order,
   extra depth copy under MSAA, weather false lights). Settings per zone, hour and weather are replaced by Phase 3.
3. **Bigger:** baked town lamps out to 800 yd, wet surfaces and puddles, valley fog banks, sky filter.
4. **Robustness and packaging:** hash-span site guards, per-feature install with fault latching, grass wind without
   `d3dcompiler_47.dll` under Wine (binary token splicing), release script and install docs.
5. **Not adopting:** shaft memory, lamp tiles, sum-of-sines water (except as low quality), forcing MSAA off.

Ground relief from the same review is in Phase 7.
