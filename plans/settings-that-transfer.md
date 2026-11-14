# Phase 3. Settings that transfer (agreed with the owner, 2026-11-10)

The owner's problem: 145 keys, many competing or overlapping. Tuned in one place, they are wrong a few hundred yards
on, in other weather or at another hour. Players should install and play; few will learn what the sliders mean.

The cause: strength settings are absolute multipliers on effects whose visibility depends on the surroundings. A
lamp's glow is its intensity times the fog density around it (ground fog 35 times thinner in Borean Tundra at night
than in Tirisfal, per [docs/lights.md](../docs/lights.md)); a light on the ground is added to a scene far brighter at
noon than at night. The owner's INI of 2026-11-10 differed from the defaults mostly in light strengths
(`SurfaceLights=0.03`, `LocalLightIntensity=0.59`, `AzerothLocalLights=0.25`, `SpellLightIntensity=0.41`,
`DecodeLightColours=0`). The code already patches this twice (lamps scatter with the region's intensity over its
density; the surface pass scales by daylight). Lumenveil's per-zone settings are the same patch by hand; not adopted,
they hand the tuning to players.

## Step 1. Transfer sheet: done (2026-11-12, `24fcad9`)

`vfog_harness --scene transfer <folder> --data data/fogdata.bin --contexts tests/transfer_contexts.csv --ini
CoAGraphics.ini`: 64 contexts (Elwynn, Duskwood, Tirisfal, Tanaris, Hellfire, Nagrand, Borean Tundra, Storm Peaks; 07,
12, 19:30, 00; clear, storm), each rendering a lamp, a purple spell light of 8 yd, a character, trees and boards at
150 and 400 yd, shaded by that context's ambient and direct light. Under DXVK about 7 minutes; output kept in
`build/transfer-sheet` (open `transfer-sheet.html`). `--scene transfer-fog` is the CPU half alone (a second).
Sky light comes from the client's own tables, `tools/extract_client_tables.py` (the owner's 30 archives, re-extract in
a new session) and `tools/make_transfer_contexts.py` (blended as the decomp reads the client; matches the owner's
Elwynn log to a step; [docs/classic-fog-data.md](../docs/classic-fog-data.md) has the evidence). `Data\patch-Y.mpq` on
the owner's client is a saved web page, which the client skips. Harness renders under shipped settings, not the game.

**As shipped, across the 64 contexts:**
- Fog optical depth at 150 yd spans 194 times (opacity 0.010 Borean Tundra by day to 0.87 Duskwood at midnight), at
  1000 yd 129 times, the fog's own light at 400 yd 2210 times.
- Lamp on the ground 3 yd away: 1 step of 255 (Hellfire noon) to 36 (Storm Peaks midnight storm), contrast 0.02 to 6.4,
  292 times; 2 steps or more in 58 contexts; noon clear 1-5, midnight 7-36.
- Lamp glow in the air: 0 to 29 steps, 2 or more in 39 contexts, under half a step in 12 (all eight Hellfire).
- **Spell light never reaches 2 steps** in any context (at most 1.5 in the air, 0.7 on the ground), matching the
  owner's screenshots.

**What each setting moves (doubled or flipped, per context):**
- `Exposure` moves nothing (all 64 use Classic layers, where `ClassicExposure` rules). `Ambient` is `ClassicExposure`
  to the power 2.2 on the fog's light: one knob, two names, two curves.
- `AzerothDensity`, `OutlandDensity`, `NorthrendDensity` equal `Density` wherever they act. `GroundFog` moves all 64
  contexts (median 2.00) and matches `Density` in 124 of 200 shared cases (58 of 60 in Outland). `Haze` moves 20
  contexts (at most 1.29), `FarFog` 4 near and 22 at the horizon, `StockFog=0` 6 at 1000 yd only (at most 26%),
  `ClassicNoise=1` 8 (halves). `MaxDistance` halved raises the near thickness in 55 contexts (up to 1.59): a range
  setting that changes density. `DataMode=0` moves all (0.13 to 4.9 times).
- Lamp glow, nine settings: `LocalLightIntensity` 2.00, region lamp values 2.0 in their region, `Density` 1.81,
  `GroundFog` 1.79, `ClassicExposure` 1.72, `LocalLightPhase` 0.3 to 0.6 gives 0.70, `DecodeLightColours=0` 1.52,
  `ColorSpace`.
- Lamp on the ground: `LocalLightIntensity` 1.92, `SurfaceLights` 1.63, `DecodeLightColours=0` 1.60; `Density`,
  `GroundFog`, `ClassicExposure` about 1.2 through the glow in front of it.
- Spell light: `SpellLightIntensity` doubled gives up to 3.2 in the air and 5.9 on the ground; `SpellSurfaceLights`
  moves 10 contexts. **`DecodeLightColours=0` raises the spell light on the ground 4 times at the median, up to 21:**
  the decode to linear light crushes a spell colour whose channels lie under 1. A lead for step 3.
- Fog light on the boards: `Ambient` doubled gives 4.6 at the median (up to 8.7), `ClassicExposure` 2.0, `Density`
  1.6, `GroundFog` 1.5. `SunScatter` moves 25-28 contexts, `MoonScatter` 2, `ClassicPhase` 20-28. `AzerothSkyColor`
  shifts hue in 23, `NorthrendSkyColor` in 14, `OutlandSkyColor` in none. `NoiseAmount`, `NoiseScale`, `LightShafts`
  move nothing a still image shows (nothing stands before the sun in the scene).
- Not on the sheet: `TransparentFog`, `GlowCompensation`, `ForeverGlow`, `ColorGrading`, `NoiseWindSpeed`, the interior
  settings (no client glow pass, no models after the world, no indoor context).

Step 2 takes its before from these files. Found on the way: Northrend's zone lights (Engine inputs in
[PLAN.md](../PLAN.md)).

## Steps 2-6 (step 2 done)

2. **Relative strengths: done, installed, seen working in game (`5a745bb`, `a350256`, 2026-11-12).** 1.0 means "the
   same look in every fog at night, cancelled by daylight": the DLL scales each of the four light strengths every frame
   (lamps and spells in the fog, lamps and spells on surfaces). Glow gain of a lamp =
   `clamp((0.003 / e) * (0.045 / I)^0.5, 0.1, 128)`, of a spell the same with `^0.25`; `e` is the fog's mean extinction
   over the 40 yd around that light's distance from the camera (`LocalLightGlowGain`, from `LevelRayFogAt`'s optical
   depth), `I` = linear luma of ambient + half direct; surface gain = `clamp(0.42 * (0.045 / I)^0.5, 0.05, 2)`.
   `SpellSurfaceLights` no longer rides on `SpellLightIntensity`; the region lamp values set reach only
   (`fog_model.h`, [docs/features.md](../docs/features.md)).
   Two corrections after the first install, both the owner's finding: (1) the first build raised the gain with
   brightness to hold a lamp's contrast constant, which made lamps 6 times as strong on the ground at Elwynn noon and 30
   times in the air; the owner's rule is that full sun cancels lamps while spells still show, so the gains now fall with
   `I`. (2) The glow gain was measured at the camera, so it swung while the client's fog start swept from 29 to 556 yd
   across the Orgrimmar gate (about 20 times the outdoor glow near interior blend 0.97, by hand from the owner's
   `LogLevel=2` log); it is now taken per light, at the light's distance. The owner confirmed after the second install:
   lamp lights look great, the gate flare is gone. An independent review found that opacity capped the optical depth, so
   a distant lamp in dense fog got the highest gain; fixed, with checks.
   Sheet (64 contexts, DXVK, not the game), lamp on ground contrast before step 2 / now: Elwynn noon 0.073 / 0.011, dusk
   0.81 / 0.32, midnight 1.78 / 0.91; lamp glow in the air at Elwynn noon 0.003 / 0.004 (first build 0.099).
   Open: Outland's night sky is bright, so its lamps are dim at night (Hellfire midnight on the ground 0.064 against
   0.355; an exponent of about -0.25 for lamps would soften it and cancel noon less: owner's call, not asked in game);
   Hellfire glow absent in the air (no fog within 40 yd: a fog-free lamp halo is a new feature, owner's call); a spell's
   reach still grows with `SpellLightIntensity` and spells stay under 1 step on the ground (step 3); indoors the thinned
   fog raises the glow gain up to the cap (the doorway check covers the sweep, not a room); nothing smooths the gain
   frame to frame. Full harness under DXVK: 3 failures, the two 4x water checks and the 4x gamma fixed-function
   silhouette check (the last also fails at `5a745bb`; the 4x early-composite depth check fails now and then); comments
   and format pass. The surface checks run at `Density=0` so the glow gain does not brighten the pixel they measure.
   The owner's installed INI keeps `LogLevel=2`; the repository default is 1.
3. **Spell lights on surfaces, to Lumenveil's look** (below): the same four strengths, done here.
4. **Overlapping chains removed.** `Density` x region densities x `Haze`, `GroundFog`, `FarFog`;
   `LocalLightIntensity` x `AzerothLocalLights` x `SurfaceLights`; `Exposure`, `ClassicExposure`, `Ambient`,
   `SunScatter`. The sheet already shows `Exposure`, the region densities and `Ambient`/`ClassicExposure` as
   duplicates or dead. An INI with retired keys still loads, and the log names them.
5. **Fewer settings in sight.** Players see the feature toggles, one look preset and one performance preset (the
   governor of Phase 4 item 5); the rest moves to an Advanced part of the window and the INI. Trees and bushes alone
   have 35 keys that can sit behind one strength each.
6. **Zone overrides as shipped data, not settings** (a file like `WindProfile.cdbc`) for the places the sheet still
   shows as outliers. It replaces the "settings per zone, hour and weather" of 6.4.

Every step changes the look everywhere: sheet before and after, then the owner's eyes. Taste stays a setting (hue,
grading, how strong the fog should be). The weather and clock preview of 6.4 would let the owner check hours and
weather at one spot.
