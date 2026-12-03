# Build and test

## Build

Requirements: Visual Studio 2022 (C++ x86), the Windows 10/11 SDK (`fxc.exe`), and CMake 3.20+. The first configure
downloads Dear ImGui v1.92.9b and SMAA (commit `71c806a`, MIT licence) with FetchContent, pinned by SHA-256, into the
build directory.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32
cmake --build build --config Release
```

Outputs in `build/Release`: `version.dll`, `CoAGraphics.dll`, `CoAGraphicsTest.dll` and `vfog_harness.exe`, with
`CoAGraphics.ini`, `fogdata.bin`, `waterdata.bin`, `WindProfile.cdbc` and `GroundEffectDoodadWind.cdbc` copied beside
them. Both DLLs link the same compiled objects
(`coa_core`). `CoAGraphics.dll` is the one to install and exports only `vf_loader_anchor`; `CoAGraphicsTest.dll` adds
the `vf_test_*` entry points (`src/test_exports.cpp`) that the harness calls.

## Test

```powershell
ctest --test-dir build -C Release --output-on-failure
```

This runs the comment, format and evidence checks (`tools/check_comments.py`, `tools/check_format.py`,
`tools/check_evidence.py`), the CPU-only `interior_fog` transition and INI persistence checks, and `vfog_harness`. The
harness creates a real D3D9 device through the wrapper with the client's flags (`0x52`, auto depth D24X8), renders a
Z-up test scene with the client's projection convention, and runs the fog passes through the same entry the hook uses.
Its checks in `tests/` cover:

- the device wrapper and state restoration;
- depth and sky handling;
- Classic light blending and slot selection;
- the march against CPU integrals at every quality, and temporal filtering and upsampling;
- point lights and interiors, and the text and liquid depth overrides;
- fog-data validation, the GPU timer and depth probe;
- the settings window, INI saving and `Reset`.

The water suites check the water data and its loader, the FFT against a double-precision reference, the liquid
classification, the water pass driven through the hook entry points (state restoration, stencil tagging, optics against
a CPU reference, fault recovery) and the water settings. The harness writes `before.png`, `after.png`, `overlay.png` and
the debug views to `build/harness-out`. These checks do not establish in-game appearance or performance.

Further suites check the authored noise and `ClassicPhase`, the transparent fog, glow and grading through the hooks, a
4x device (`SKIP` without a copy method), and the ripples. The sun-shadow suite checks the light shafts behind a wall
and against the client's shadow maps. The terrain-shadow suite checks the terrain window (its chunks, centre and map
changes), the shadow height sweep against a wall, and the march's visibility from the terrain heights. They establish
the offline behaviour only, not the in-game look.

Scenes for looking at the output:

- `vfog_harness --scene harbour <dir> --data data/fogdata.bin` renders the logged in-game frame at the Stormwind harbour
  (sunset, far clip 791.6 yd) with ideal depth and with the client's depth range. It prints fog opacity and colour at
  probe points next to a CPU integration. `--classic-phase 1` renders it with `ClassicPhase=1`, and `--storm 1` in a
  full storm (noisy layers at their mean).
- `vfog_harness --scene ripples <dir> --water-data data/waterdata.bin` renders standing, running, walking, swimming and
  wading-in units at `WaterRipples=0.5`, each as the shaded frame, its normals and a calm reference.
- `vfog_harness --scene performance` times the fog passes at 1920×1080 at each quality on one street: derived layers
  with no point lights, eight flood lights or eight street lamps, Classic layers at the harbour with and without the
  lamps (skipped if `fogdata.bin` beside `CoAGraphics.dll` does not resolve the harbour), and the shipped `LogLevel=1`.
  Each case runs with light shafts, and three cases with `LightShafts=0`. It prints
  `quality,case,point_lights,median_ms,p95_ms` of GPU time. This is a controlled renderer cost, not a game frame-rate
  test. The harness has no world shadow maps, so the shafts are timed with the screen-space trace alone. On an AMD
  Radeon 780M at 1080p it added 0.6 ms at `Quality=1`, 0.8–1.1 ms at 2 and 1.6–1.9 ms at 3, without point lights. It
  also times the harbour in a full storm and the colour grading pass. `--samples 4` creates a 4x device. A second table,
  `quality,case,point_lights,fog_ms,march_ms,temporal_ms,surface_lights_ms,composite_ms,samples`, prints the medians of
  the pass timers the game logs at `LogLevel=1`, the surface lights with their scene copy. Its cases add the street
  lamps behind the camera, where no light reaches a pixel (`behind`), `SurfaceLights=0` and `SpellSurfaceLights=0`
  (`surfaces0`), four synthetic client shadow cascades that leave every pixel lit (`maps4`) and blades of grass
  across the street (`thicket`: 0.15 yd wide, 1 yd tall, every 1.2 yd), whose depth edges the composite marches at
  full resolution. On the 780M under DXVK at `Quality=2`, in the Windows power mode Balanced (Performance gave the
  street rows within 10% of it): the surface pass 0.6 ms with the lamps behind and 0.75–0.8 ms under the flood
  lights; the lit march 0.4–0.5 ms dearer than the unlit one where no light reaches; the composite with the lamps
  1.5 ms on the street and 2.1 ms in the thicket, with the flood lights 1.7–1.8 ms and 3.0–3.2 ms (1.7 and 3.1–3.3 ms,
  2.1 and 5.9–6.4 ms before the unmatched pixels had a pass of their own). In game at
  1920×1200, standing in one place at night, the owner's log showed a composite of 9.1 ms with the grass at its
  defaults and 5.6 ms with `GrassDensity=1` and the client's ground clutter down, the march unchanged at 4.8 ms; with
  nothing changed the march and the composite then moved by 30% between minutes, and the surface pass stayed at
  1.3–1.4 ms with the client's shadows on or off.
  With the surface lights limited to their rectangle (DXVK, Balanced, `Quality=2`, same table; the composite's own copy
  is now timed apart as `scene_copy_ms`, 0.19 ms): the surface pass 0.45 ms with the lamps ahead and 0.54 under the
  flood lights, which with the copy is the 0.6 and 0.75 ms of before, so nothing is saved while the lights cover the
  view; with the lamps behind the camera the pass is skipped and the scene copy is all that is left (0.19 ms against
  0.58). The cases `classic-elwynn8` and `-behind` use the attenuation 0, 0.7, 0.03 of the owner's Elwynn lamps
  (surface pass 0.49 and 0.39 ms; a lamp within 46 yd, in front or behind, makes the rectangle the whole view).
- `vfog_harness --scene upsample-paths <folder>` renders the same cases with `DebugView=4` and prints
  `quality,case,point_lights,matching_taps,between_taps,surrounding_taps,marched_again`, the percent of the viewport
  whose fog the composite takes from low-resolution texels at the pixel's depth, from between texels on one plane, from
  the taps around the footprint (lit composites only), or by marching again (the figures below predate the surrounding
  taps); it saves the composited and the path image of each `Quality=2` thicket case. On the 780M under DXVK at
  `Quality=2` the thicket marches 0.5–1.5% of the pixels again and the street 0.05–1.0%: blades and gaps one pixel
  wide, scattered under the horizon. The cost follows the scatter, not the count. With the fallback's march replaced
  by the nearest texel (a probe, not kept) the composite fell from 2.4–5.9 ms to 1.1–2.1 ms in the thicket and from
  1.5–2.1 ms to 1.1–1.6 ms on the street, so a marching pixel holds the pixels shaded with it for the whole march.
  Drawn in their own stencil-marked pass, the unmatched pixels leave the composite at 1.8–3.2 ms in the thicket and
  1.5–1.8 ms on the street. In the owner's game at 1920×1200 the view showed 1.3% of the screen marching again in
  Elwynn grass and about 3.7% in Duskwood's tree canopies, in a quarter of the 8×8 pixel blocks. There the log's
  composite went from 5.3–5.5 ms to 2.6–2.9 ms with the second pass (sessions minutes apart, the second one moving
  around the same field), and the owner saw no difference in grass or canopies.
- `vfog_harness --scene transfer <folder> --data data/fogdata.bin --contexts tests/transfer_contexts.csv --ini
  CoAGraphics.ini` writes the transfer sheet: how the same settings look under 64 skies (eight places, four hours,
  clear and storm; see [Classic fog data](classic-fog-data.md) for where the contexts come from). `--scene transfer-fog`
  runs only its first half, which needs no device: the fog's opacity along a level ray at 150 yd, 1000 yd and to the fog
  range, its own light at 400 yd, and, for each of 16 fog settings doubled or flipped, how far those four move in each
  context. The second half renders one scene per context at 800×450 (ground, a character, a lamp with the attenuation of
  the owner's Elwynn lamps, a purple spell light with a reach of 8 yd, trees, dark boards 150 and 400 yd away), shaded
  as the surface pass assumes the client shades (albedo times the ambient plus the direct light, in linear light). It
  reads what the fog adds on the boards and at the horizon, and what each light adds in the air above it and on the
  ground 1, 3 and 6 yd from it, in steps of 255 and as a contrast, and repeats that for 25 settings. Output: a picture
  per context, four CSV files and `transfer-sheet.html`. Settings that move the same effect by the same factor, or by a
  fixed power of it, are listed as overlapping. Not on the sheet: `TransparentFog`, `GlowCompensation`, `ForeverGlow`
  and `ColorGrading` (the harness has no glow pass and no models drawn after the world), `NoiseWindSpeed`, the
  interior settings, and `LightShafts` (nothing in the scene stands before the sun). On the 780M under DXVK
  (2026-11-12, the shipped INI): the fog's optical depth at 150 yd differs 194 times between contexts and its own
  light 2210 times; the lamp adds 1 to 36 steps to the ground 3 yd away (contrast 0.02 to 6.4) and shows in the air by
  2 steps or more in 39 contexts; the spell light adds 1.5 steps at most anywhere. A harness render: none of it
  establishes the look in game.
- `vfog_harness --scene water-performance --water-data data/waterdata.bin` times the water pass on the basin scene
  (1280×688 world viewport) with the shipped settings and with one setting changed at a time, and prints
  `case,median_ms` of the water pass's own GPU time over 90 frames.
- `vfog_harness --scene copy-cost` times one full-screen colour copy (`StretchRect` from the back buffer into a texture,
  a resolve when multisampled) and one multisampled depth refresh, each right after a scene draw, at 1280×800 and
  1920×1080 with 1x, 4x and 8x devices, and prints the median GPU ms of 60 rounds. It loads `d3d9.dll` by name, so a
  DXVK `d3d9.dll` placed beside a copy of `vfog_harness.exe` and `CoAGraphicsTest.dll` times DXVK instead of the system
  runtime.
