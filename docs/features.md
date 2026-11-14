# What it draws

- **Distance haze** thickening toward the horizon and fading with altitude, tinted by the zone's stock fog colour.
- **Ground mist** hugging the terrain around the player; zones with short stock fog get more.
- **Distance fog** replacing the stock linear fog on maps without Classic data. It turns opaque where the stock fog did,
  is lit by the direct light (warm at sunset), and fades into a horizon band on the sky. With Classic layers it returns
  only across the edge of Classic coverage, and where those layers are too thin to hide the far clip. Sky seen below
  the horizon, such as the void under the edges of Netherstorm, takes the fog of the sky mirrored above it; levelled
  to the horizon, its rays crossed the whole fog range and showed a white wall.
- **Sun scatter colour of the derived layers and the distance fog**: the zone's fog colour at the direct light's
  brightness, with a quarter of the direct light's own colour mixed in. A frame logged in Elwynn at noon (fog
  `FF4C788E`, direct light `FFFE8E40`, day 0.4921, map 0 without Classic data) scattered the raw direct colour, 1.61
  0.45 0.08 after the gamma decode, and turned the far fog salmon under a blue sky.
- **Forward scattering** (glow brighter toward the light) around the visible sun or moon sprite, using the
  Henyey–Greenstein phase function.
- **Light shafts**: terrain, buildings, trees and characters block the sun or moon in the fog, so the halo shines only
  where light reaches (`LightShafts`). Terrain blocks it from the client's loaded heights, in view or not. The client's
  world shadow maps include casters outside the view (`WorldShadows`); a trace through the image's depth covers the
  rest.
- **Local lights**: up to eight native point lights in view scatter into the fog with the client's constant, linear and
  quadratic attenuation. Light/ray intersections keep small light volumes between march samples. All point lights share
  one phase (`LocalLightPhase`), and a light brighter than 1 keeps its intensity.
- **Spell lights**: the additive particles and mesh batches (shields, auras) of each drawn spell model become one light
  in their colour times their texture's mean colour, in up to eight slots of their own after the eight lamps
  (`SpellLights`, `SpellLightIntensity`, `SpellLightSlots`, `SpellLightsInFog`; see
  [Spell slots of their own](spell-lights.md)). Only `SpellLightIntensity` scales them: `LocalLightIntensity` and the
  region values are the lamps' alone, so a spell keeps its brightness, reach and glow when the lamps are turned down,
  and glows with the fog gain below alone. A flying spell's light sits at its emitters, one frame's travel ahead, rather
  than at the centre of the trail behind it, and the trail neither widens nor brightens it; a small glow shines at half
  the power of a large one.
- **Lights on surfaces** (`SurfaceLights` for lamps, `SpellSurfaceLights` for spells): the eight lights also light the
  opaque world around them, before the fog composite, from the depth buffer and without shadows of their own. Ground
  the client's shadow maps shade (`WorldShadows`) takes the light of its unshaded albedo, so a light fills the shadow.
  A light joins the client's own lighting by a soft sum: two lights add less than twice one, and a surface the client
  lit already takes less, never past a fully lit surface.
- **Relative light strengths** ([Phase 3 step 2](../plans/settings-that-transfer.md)): the four light strengths are
  scaled each frame so 1.0 looks about alike in every fog at night and is cancelled by daylight (the owner's call: lamps
  must not outshine the sun). The glow of a lamp is multiplied by `clamp((0.003 / e) * (0.045 / I)^0.5, 0.1, 128)` and
  that of a spell by the same with `^0.25`, where `e` is the fog's mean extinction over the 40 yd around that light's
  distance from the camera (from `LevelRayFogAt`, so the fog the glow sits in, not the fog at the camera) and `I` the
  sky illuminant, the linear luma of the ambient plus half the direct light; the light on surfaces by
  `clamp(0.42 * (0.045 / I)^0.5, 0.05, 2)`. The first build raised the gain with `I` to hold the lamp's contrast
  constant, which made lamps 6 times as strong at Elwynn noon on the ground and 30 times in the air; the owner reversed
  it. Measuring `e` only at the camera also let the glow swing across the Orgrimmar gate, where the client's fog start
  sweeps from 29 to 556 yd while the lamps stay put.
  `SpellSurfaceLights` no longer rides on `SpellLightIntensity`: the light carries the share of its colour the intensity
  did not add. The exponents and limits are named constants in `fog_model.h`, tuned on the transfer sheet
  (`--scene transfer`, DXVK, not the game): at Elwynn noon the lamp on the ground reads a contrast of 0.011 (0.073
  before step 2, 0.447 in the first build) and in the air 0.004 (0.099 in the first build); at Elwynn midnight 0.9 and
  1.7. Outland's night sky is bright (illuminant 0.15 at Hellfire midnight), so its lamps on the ground read 0.064 at
  midnight against 0.355 before step 2; Hellfire stays at no glow in the air: no fog within 40 yd. The region lamp
  values (`AzerothLocalLights`, `OutlandLocalLights`,
  `NorthrendLocalLights`) now set the glow's reach only; the gain no longer multiplies by them, nor divides by the
  region's `Density` key.
- **Interior transitions**: the camera's native WMO blend reduces outdoor layers and sunlight, keeping the interior's
  own fog colour and range.
- **Authored noise** (optional, off by default): drifting fog banks where the Classic layers carry the modern
  client's noise, mostly in storms (`ClassicNoise`).
- **Density variation**: a two-octave noise field anchored in world space modulates the scene layers around their
  authored mean and drifts along world +X. Distance fog stays smooth so it cannot uncover the far clip. This is an
  artistic control, not a reconstruction of Classic's authored noise; layers with authored noise use that instead.
- **God rays** (optional): shafts of light through gaps in trees, buildings and terrain in front of the sun, from a
  radial blur of the bright sky; an open sky, its clouds included, gets none.
- **Modern water** on lakes, rivers, the sea and indoor pools: waves from a GPU FFT (fast Fourier transform) using
  Forever's wave tiles, refraction, depth absorption and in-scattering, foam on crests, along shores and in shallows,
  small waves washing in and out at the waterline, a sun or moon glint, and reflections of the scene with the sky as a
  fallback. The zone's own water colours can tint it (`WaterZoneColors`). Magma, slime, custom non-water liquids and
  water seen from below keep the client's look. Players, creatures, pets and mounts that wade or swim drag a V-shaped
  wake and stir the water as they start and stop (`WaterRipples`), in place of the client's flat splash and wake sprites
  (`WaterClientSplashes`).
- **Snow cover** (`Snow`): ground the zone paints with snow is raised by a layer of snow, so characters sink in and
  grass is buried, with ragged edges spreading past the painted ground.
- **Multisampling**: the game's Multisampling option is kept where the DLL can copy the multisampled depth
  (`Multisampling`); fog and water edges are resolved per sample.
- **Anisotropic filtering** (`AnisotropicFiltering`): the device wrapper turns the game's linear minification of every
  mipmapped texture into anisotropic filtering, so the ground, buildings and grass stay sharp at grazing angles.
  Textures with one level (render targets, shadow maps) and point-filtered samplers keep the game's filter. A higher
  level the game asks for is kept, and the level is capped at the device's `MaxAnisotropy`. The DLL's own passes are not
  affected.
- **SMAA antialiasing** (`Antialiasing`), **sharpening** (`Sharpening`) and **bloom** (`Bloom`), all off by default,
  applied to the world viewport after colour grading, so names drawn in the world are included, and before the later
  name and icon pass and the interface.
- **See-through effects in the fog** (`TransparentFog=1`, on by default): the fog is drawn before particles, spell
  effects and other see-through models, which take a linear fog fitted to it by their own distance, as in the stock
  client, instead of the fog of the scene behind them; lamp glows fade with distance (see
  [Transparent fog](fog-rendering.md)).
- **Opt-in** (all off by default): Forever's per-light glow amount (`ForeverGlow`) and colour curve (`ColorGrading`)
  where Classic lights cover the camera, and an energy-normalised phase for the Classic layers' sun and moon scattering
  (`ClassicPhase`).
