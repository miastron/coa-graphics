# Settings

`CoAGraphics.ini` is re-read within a second while the game runs (except `Enable`, `EngineHooks` and `LightStay`). Its
comments describe every key. In the game, `Ctrl+F7` opens the same settings in a window (see
[In-game settings](#in-game-settings)).

| Key | Default | Meaning |
|---|---|---|
| `Enable` | 1 | Master switch (restart) |
| `EngineHooks` | 1 | Install the hooks; 0 leaves the client unmodified (restart) |
| `LightStay` | 1 | Keep point lights on while their model is not drawn: exe patch No. 70, applied in memory (restart, hooks) |
| `Overlay` | 1 | In-game settings window; 0 hides it at once, and from the next start leaves the game window alone |
| `OverlayKey` | Ctrl+F7 | Key that shows and hides the window, with optional `Ctrl+`, `Shift+`, `Alt+` |
| `Quality` | 2 | 1 quarter resolution / 16 steps, 2 half / 24, 3 half / 32 |
| `Density`, `Haze`, `GroundFog`, `FarFog` | 1, 1, 0.6, 1 | Density multipliers; with Classic data `Haze`, `FarFog` and `GroundFog` relative to their defaults scale layers 0, 1 and 2 (haze, far wall, ground fog) |
| `NoiseAmount` | 0.15 | World-space density variation, 0..1; 0 disables it |
| `NoiseScale` | 0.025 | Inverse feature size of the variation |
| `NoiseWindSpeed` | 0.5 | Drift of the variation along world +X, in yd/s |
| `ClassicNoise` | 0 | The modern client's authored noise on the Classic layers that carry it (mostly storms); 0 = off |
| `StockFog` | 1 | 1 replaces the stock fog with the distance fog; 0 keeps it |
| `TransparentFog` | 1 | 1 fogs see-through effects at their own distance; 0 at the scene behind them (see [Transparent fog](fog-rendering.md)) |
| `DataMode` | 1 | 1 Classic layers where available; 0 derived layers everywhere |
| `AzerothDensity`, `OutlandDensity`, `NorthrendDensity`, `TBCStartDensity` | 1, 0.15, 0.15, 1 | Density per region, on top of `Density`; `TBCStart` is map 530 below y -2550 yd (see [Regions](classic-fog-data.md#regions)) |
| `OutlandClassicFog`, `NorthrendClassicFog` | 1, 1 | 1 the converted client lights there, 0 derived layers (the starting zones always use theirs) |
| `AzerothSkyColor`, `OutlandSkyColor`, `NorthrendSkyColor`, `TBCStartSkyColor` | 0, 0, 0, 0 | Share of the client's fog hue in the layers |
| `ColorSpace` | 1 | 1 scatters and blends in linear light with a highlight roll-off; 0 uses gamma |
| `SunScatter`, `Ambient`, `Exposure` | 1, 0.8, 1 | Light in the fog |
| `MoonScatter` | 0.2 | Moon light in the fog at night, on its own (`SunScatter` is the sun's), Classic and derived |
| `AzerothLocalLights`, `OutlandLocalLights`, `NorthrendLocalLights`, `TBCStartLocalLights` | 1, 8, 8, 8 | Local light intensity per region, 0..128; it also lengthens each lamp's reach |
| `ClassicExposure` | 1 | Brightness of the Classic layers (1 = as authored) |
| `ClassicPhase` | 0 | Classic sun and moon scattering: 0 peaks at 1 toward the light; 1 is energy-normalised |
| `LocalLights`, `LocalLightIntensity` | 1, 1 | Scatter up to eight world point lights in view; intensity 0..8 |
| `LocalLightPhase` | 0.6 | Henyey–Greenstein g of every point light in the fog: how strongly its glow peaks toward the viewer, −0.9..0.9 (a calibration) |
| `SpellLights`, `SpellLightIntensity` | 1, 0.7 | Spell effects light the fog (needs `LocalLights=1`); intensity 0..8, the only scale on spell lights |
| `SpellLightSlots` | 4 | Spell lights that shine at once, 0..8, after the eight lamps; 0 = none |
| `SpellLightsInFog` | 1 | 0 = spell lights light surfaces only, without their glow in the fog (most of their cost) |
| `SurfaceLights` | 1 | The world's lamps also light surfaces, 0..2 (needs `LocalLights=1`); 0 = off |
| `SpellSurfaceLights` | 0.6 | The spell lights also light surfaces, 0..2 (needs `LocalLights=1`); 0 = off |
| `SpellLightShadows` | 0 | 1 = on-screen blockers shadow the strongest spell light's pool on surfaces (0.2-1 ms) |
| `LightsFollowObjects` | 1 | A light in view whose object the client stopped drawing fades out with it |
| `InteriorAware`, `InteriorDensity` | 1, 0.15 | Fade outdoor layers indoors, keeping this fraction of their density |
| `InteriorFarFog` | 1.0 | Native distance-fog density kept indoors (0..1); lower values clear dungeon haze |
| `LightShafts` | 1 | Terrain, buildings and trees block the sun or moon light in the fog |
| `WorldShadows` | 1 | Use the client's world shadow maps when available: for the shafts (needs `LightShafts`) and for the lights on surfaces to fill shadows on the ground |
| `GodRays` | 0 | Shafts of light through gaps in trees, buildings and terrain in front of the sun, 0 = off |
| `GlowCompensation` | 1 | Pre-compensate for the client's glow: the fog with `ColorSpace=1`, else only the god rays |
| `ForeverGlow` | 0 | 1 gives the client's glow Forever's per-light amount where Classic lights cover the camera |
| `ColorGrading` | 0 | Strength 0..1 of Forever's per-light colour curve over the 3D view; 0 = off |
| `AnisotropicFiltering` | 8 | Anisotropic filtering of the game's mipmapped textures: 0 = the game's own; 2–16 |
| `Antialiasing` | 1 | SMAA antialiasing of the 3D view |
| `Sharpening` | 0.63 | Contrast-adaptive sharpening of the 3D view, 0..1; 0 = off |
| `Bloom` | 0 | Halo around the brightest parts of the 3D view, 0..1; 0 = off |
| `TargetArrow` | 1 | Arrow on the target circle's rim in the target's facing; 0 = the plain circle |
| `FarClipMax` | 1583 | Continent view distance up to 1583 yd, within `farclip`; 0 keeps Ascension's 791 cap |
| `MaxDistance` | 5000 | Fog range: sky integration length and the Classic distance-curve scale |
| `Temporal` | 0.85 | History weight; 0 = off |
| `Underwater` | 0 | Keep the effect under water |
| `LiquidDepth` | 1 | Water surfaces write depth so fog uses their distance (always on while modern water is drawn) |
| `Multisampling` | 1 | Keep the game's Multisampling when its depth can be copied; 0 = multisampling off (see below) |
| `DxvkAmdVendor` | 1 | NVIDIA behind DXVK: ask DXVK to report AMD (`d3d9.customVendorId = 1002`) so it offers `RESZ` for multisampling (restart; see [Steam Deck and DXVK](steam-deck.md)) |
| `DebugView` | 0 | 1 radiance, 2 transmittance, 3 linear depth, 4 upsample path (blue matching taps, green between taps, cyan taps around the footprint, red marched again) |
| `SunMarker` | 0 | Red dot where the light direction projects |
| `LogLevel` | 1 | 0 errors, 1 info (frame summary with the fog's GPU time, depth probe; see [Log](log.md)), 2 debug |
| `Water` | 0 | Modern water; 0 = the client's own water |
| `WaterQuality` | 2 | 1 128² waves, sky reflections only; 2 256², scene reflections; 3 256², finer reflections |
| `WaterWaveRate` | 20 | Wave updates per second, 0..120; 0 = every frame. Between updates the surface maps are rebuilt every frame from a blend of the previous and the latest displacement, so the waves show one update late and keep moving. On the basin benchmark an update costs about 2.6 ms and a blended frame about 0.5 ms over flat water, so 30 at 60 frames per second saves about 1.0 ms on average |
| `WaterWaves` | 1 | Wave height 0..2; 0 = flat water |
| `WaterWind` | 2 | Wind driving the waves, 0.5..10 |
| `WaterFoam`, `WaterReflections` | 1, 1 | Crest foam and reflection strength, 0..2 |
| `WaterReflectionWaviness` | 0.35 | How much the waves bend the reflections, 0..1; 0 = a mirror |
| `WaterShoreFoam` | 1 | Shore and shallow-water foam, 0..2 |
| `WaterShoreWaves` | 1 | Waves washing in and out at the waterline, 0..2; 0 = a still waterline |
| `WaterSpecular` | 1 | Sun or moon glint, 0..4 |
| `WaterMoonGlint` | 1.5 | The moon's glint on top of `WaterSpecular`, 0..10; 1 = as dim as the night's light |
| `WaterGlintWidth` | 4.15 | Sideways spread of the glint, 0..10; 1 = the disc's own width |
| `WaterClarity` | 1 | How far you see into the water, 0.25..4 |
| `WaterZoneColors` | 0.5 | Tint by the zone's own water colours, 0..1 |
| `WaterRipples` | 0.5 | Wakes of units in the water, 0..2; 0 = no unit reads and no ripple simulation |
| `WaterClientSplashes` | 0 | 1 keeps the client's splash and wake sprites; 0 hides them for all units while wakes run |
| `WaterDebugView` | 0 | 1 wave normals, 2 foam, 3 transmittance, 4 reflection, 5 liquid class, 6 ripple height |
| `TreeWind` | 1 | Placed trees sway; the other `TreeWind*` keys shape the wind: `Direction` 35 (degrees), `Speed` 3 (yd/s), `Amplitude` 0.6 and `CrossAmplitude` 0.22 (tilt, degrees), `Wavelength` 26 and `CrossWavelength` 9 (yd), `CrossAngle` 40, `Lean` 0.25, `Variance` 0.5, `Gust` 0.35, `DistanceFade` 0 |
| `TreeDoodadsOnly`, `TreeMatchNames`, `TreeMatchTallThin`, `TreeSkipDead` | 1, 1, 0, 1 | Which models count as trees; every enabled test must pass |
| `TreeMinHeight`, `TreeMinAspect`, `TreeMaxHeight`, `TreeMaxDistance` | 6, 1.8, 200, 0 | Tall-model test (yd, height over width), tallest tree that sways and farthest tree from the camera; 0 = no limit |
| `BushWind` | 1 | Placed bushes, ferns and hedges sway with their own `BushWind*` keys (same names as `TreeWind*`; defaults `Speed` 2, `Amplitude` 0.5, `Wavelength` 9, `CrossAmplitude` 0.25, `CrossWavelength` 5, `Lean` 0.2, `Variance` 0.6, `Gust` 0.4) |
| `BushDoodadsOnly`, `BushSkipDead`, `BushMaxDistance` | 1, 1, 0 | Map-placed models only, skip dead bushes, farthest bush from the camera; 0 = no limit |
| `WindStrength` | 1 | Scale of the whole wind (0..4) that `WindProfile.cdbc` describes; 0 = calm |
| `GrassWind` | 1 | Grass blades sway with the wind; the other `GrassWind*` keys shape the sway: `Amplitude` 0.35 (yd at wind strength 1), `Flutter` 0.4 (yd), `FlutterSpeed` 3 (rad/s), `Anchor` 0.3 (the share of the blade that never moves). Needs 1 here or in `GrassParting` at start to rewrite the shaders |
| `GrassModelBend` | 1 | Each kind of grass, flower and pebble bends from its own root to its own tip, measured from its model; 0 = every doodad bends by its texture row |
| `GrassDensity` | 2 | Plants drawn per plant the client places, near you (1 to 4): the client's own grass drawn again on the GPU, each copy moved sideways in a direction of its plant's own and kept on its ground slope; `GrassDensityRadius` 150 (yd from the camera, the copies thin out plant by plant from half of it to all of it, each plant sinking into the ground), `GrassDensitySpread` 1 (yd), `GrassDensityFade` 32 (yd of approach over which a plant grows out of the ground). Needs the doodad hooks; 1 here, in `GrassWind` and in `GrassParting` at start leaves the shaders alone |
| `GrassParting` | 1 | Grass leans away from your character and the 16 nearest units within 40 yd; `GrassPartingForce` 0.25 (yd), `GrassPartingRadiusScale` 4.5 (times the collision radius), `GrassPartingMinRadius` 1 (yd), `GrassPartingMountedScale` 2 |
| `Snow` | 0 | Ground painted with snow is raised by a layer of snow with ragged edges; `SnowDepth` 0.15 (yd, 0 to 0.6), `SnowMaxSlope` 40 and `SnowSlopeFade` 15 (degrees), `SnowDrift` 0.35 (share of the depth), `SnowEdges` 1 (0 = the client's own snow texture alone), `SnowBreakup` 0.5; `SnowFootprints` 1 (units leave left and right footprints, four tracks for mounts and four-legged beasts), `SnowFootprintSeconds` 30 (fill-in time), `SnowFootprintRim` 0.3 (share of the depth), `SnowFootprintRadius` 28 (yd from the camera), `SnowFootprintFade` 8 (yd over which the prints fade out one by one); selection and spell circles are laid on the snow. Needs 1 at start to rewrite the terrain shaders |

Turning `FarClipMax` on from 0 needs a restart. Other changes, including turning it off, apply at the next `farclip`
change, map load or zone change, where raising it shows a loading screen.

Turning `Multisampling` on from 0 also needs a restart: the game builds its Video options' Multisampling list once per
start (see [Engine inputs](engine-hooks.md)), and with 0 that list holds only 1x. Turning it off applies the next time
the game resets or recreates its display, for example after changing Multisampling or the resolution.

## In-game settings

`Ctrl+F7` (`OverlayKey`) shows and hides a Dear ImGui window over the game. On laptops whose F-keys send media keys by
default, hold Fn (the log names the key that arrived). The window edits every setting below except `Enable`,
`EngineHooks`, `Overlay` and `OverlayKey`, and the next frame uses the change.

- **Save** writes the settings changed in the window back to `CoAGraphics.ini`, keeping the comments and every other
  line. Settings not changed in the window keep what the file holds.
- **Revert** reloads the file. A hand edit of the file also replaces unsaved changes.
- **Time of day** freezes the game clock at an hour, or drags it to move the sun, moon, sky and light. It is not saved
  and is off after a restart; the server's own time updates cannot move it while frozen. Maps with a fixed time of
  day ignore it. **Back to live time** returns the clock to the time it would show now had it never been frozen: the
  live time at the first freeze plus the real seconds since, at the clock's minutes per second (`+0x30`, the 1 game
  minute per 60 s that the server sends), and sets it running again. It has not been tried in game; the next server time
  packet corrects any drift. Turning **Freeze time** off instead continues from the hour you set.
- The window shows whether the fog drew in the last frame, or why it did not, and whether the game's multisampling is
  kept, or why it is off (`Multisampling` applies later, see Settings). It can be moved and resized, and keeps its place
  and size for the session.

While the window is open, clicks and the wheel go to it only while the cursor is over it or a drag started on it, and
keys only while one of its text fields is active (Ctrl+click on a slider). The hotkey never reaches the client, and
neither does the character it types while it is held. The hotkey's character stops being swallowed once another key goes
down or the focus leaves (`WM_KILLFOCUS`, `WM_ACTIVATE` and `WM_ACTIVATEAPP` deactivation, also with `Overlay=0`),
so a hotkey released in another window cannot leave the chat box and edit boxes empty. Mouse moves and key-ups always
reach the client, so no game key sticks. The window is drawn in the wrapper's `Present` with the device state
saved and restored, and releases its resources before every `Reset`. An exception in the overlay turns it off for the
session and is logged. `Overlay=0` leaves the game window untouched from the next start.
