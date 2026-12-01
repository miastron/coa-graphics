# Status and limits

This is an atmospheric approximation, not a reproduction of WoW Forever's complete lighting renderer.
[Blizzard's official
overview](https://news.blizzard.com/en-gb/article/24303862/world-of-warcraft-forever-whats-next-panel-recap) describes
mist over water and moonlight through trees. Matching those scenes needs matched camera, time, weather and exposure
captures. Surface lighting and bloom remain the client's own. The modern client's glow amounts and colour grading can be
applied with `ForeverGlow` and `ColorGrading`, which stay off until they are compared with Forever in the game, so by
default colours still differ from Classic.

**Testing**

- The fog has been tested in the client with native D3D9 on an RTX 2060 laptop. A first modern-water build ran there on
  Elwynn lakes and the Darkshore coast. The review fixes since (direct-light shading, narrower shore foam, fogged
  reflections, the dry-frame skip) are checked by the harness only. Changes to lighting and occlusion need an owner
  test. The offline harness does not establish in-game appearance or performance.
- Other GPU vendors and integrated GPUs are untested, except for the Proton/DXVK Steam Deck result above. Other Wine
  configurations are untested too.
- Multisampling is checked by the harness on the RTX 2060 (NVAPI), and was tested in game on the Steam Deck (`RESZ`
  through DXVK, see above). Alpha-tested foliage stays jagged.
- The owner reported on 2026-10-15 that the flicker was gone in game with the stabiliser, the tolerant table walk and
  `LightStay` together. No `CoAGraphics.log` from that test has been read, so which of the three ended it is not
  separated. The view-only selection without a camera-distance bound and the edge margin are checked by the harness
  only. The exe patch that `LightStay` mirrors is listed as untested by its patcher.

**Rendering limits**

- The composite and the lit march need more than the 512 instruction slots guaranteed by
  [baseline pixel shader
  3.0](https://learn.microsoft.com/en-us/windows/win32/direct3dhlsl/dx9-graphics-reference-asm-ps-3-0), and lower
  quality does not reduce that. An unsupported required shader disables volumetric fog for that device and logs its
  name, HRESULT and the shader caps. Native fog remains the fallback.
- The silhouette split sees one copied depth sample per pixel, so sub-pixel geometry it misses takes the far fog.
- The screen-space trace cannot see blockers outside the view. Its conservative treatment of depth silhouettes can
  darken fog where geometry hidden behind them would let light through.
- Interior treatment follows the camera's transition weight, not rooms or portals along each ray, so views through
  doorways may differ.
- Transparent materials without depth writes, such as windows, are fogged at the depth behind them, and so are
  see-through effects with `TransparentFog=0`. With `TransparentFog=1`, the default since one tester's game test of
  upstream's build (see [Transparent fog](fog-rendering.md)), M2 effects above water, those the client draws unfogged
  included, take one line fitted to the fog of the first 100 yd, or of a longer range where the fog in those is thin.
  That line cannot follow height fog and fully fogs effects past its end (500–900 yd in tests), so far glows vanish.
- The `gxApi d3d9ex` path is not wrapped, so fog and the settings window stay off there. The settings window also needs
  a fog device, so it is missing when INTZ depth is unsupported.

**Terrain, buildings and lights**

- Terrain blocks the visible sun or moon from the loaded heights, in view or not, out to the window's edge 800 to 1333
  yd from the camera. This is checked by the harness only. Buildings, trees and characters outside the view block it
  only through the client's world shadow maps. Those maps are cast from 52–56° elevation whatever the sun's or moon's,
  so under a low sun or moon they shade far less fog than they should. With the client's shadows off they do not block
  it at all. Native shadow-map alignment in the game is unverified.
- Local lighting captures the current M2 scene's point-light table. It does not create spotlight cones or local shadows,
  and coverage of WMO-only lights is unverified.
- A light's sphere ends where its falloff leaves 1/64 of its peak (1/256 before; in the harness benchmark, eight 130 yd
  lights shrink to 65 yd and the frame changes by at most 1 level of 255). The sphere is capped at 200 yd, and the
  attenuation denominator is floored at 1. A light is a candidate at any camera distance while its sphere meets the view
  and the client keeps it in its light table (see [World lights](engine-lights-shadows.md)). A far light in view costs
  each march ray its chord test, and the scattering is evaluated only where the ray crosses its sphere.
- A march step's light scattering takes the density its layers were sampled at, rather than sampling the layers again at
  each quadrature point. Together with the sphere limits, this cuts the lit march's cost with eight large lights by
  about a third at Quality 2 (harness, Radeon 780M at 1080p). The in-game gain is not yet measured.
- With `LightsFollowObjects=1`, the capture skips a light whose stamp lags the scene's by more than two frames while its
  centre lies at least 2 yd inside the view. Its model is then beyond its fade distance, occluded or otherwise not
  drawn. The stabiliser fades it out over its usual second and back in when the model is drawn again, so the light
  arrives with its object rather than before it. A light whose centre is outside the view keeps shining whether its
  model is drawn or not, as `LightStay` intends. So a lamp hidden behind a wall, or inside a building, while its centre
  is in view now goes dark with its model. A far light no longer takes a slot or keeps the lit march running on its own.
  The stamp bytes are checked separately; when they differ, every light shines as before. The skip is checked by the
  harness on a fake light table. Its effect in game is not yet verified.
- `LightStay` is the only setting that changes an instruction of the client's own code. With `LightStay=1`, a source
  that moves while its model is not drawn (a carried lantern) keeps lighting its last drawn spot, in the fog and in the
  client's own model lighting, until it is drawn again. The client's own choice of four lights per model is unchanged.
  The hooks retarget call sites and vtable slots to the DLL.
- The zone lights' edge fade distance is chosen here: their `TransitionType` is 0 in every row, and the modern client's
  transition rule is not known.

**Spell lights**

- Spell lights come from the additive particles and additive mesh batches of models under `Spells\`, one light per drawn
  model at the centre of its glows' bounds. A particle glow's colour is the mean of the emitter's colour track, weighted
  by its mean alpha and rendered particle count (full at 8 particles). A mesh batch's colour is its batch colour at the
  element's alpha, around its skin section's bounding sphere.
- A flying spell's bounds hold its trail, so their centre lay half a trail behind the head, and the light, published a
  frame after its particles were drawn, trailed further (owner's screenshot, 2026-11-10: the ground lit behind a
  missile). Each particle glow now carries its emitter's origin and its travel over the client's last update, and the
  model's light takes their strength-weighted means (a mesh batch gives its centre and no travel). Along the direction
  of travel the light moves from the bounds' centre to the origin, no further than the front of the bounds, and one
  travel ahead for the frame of delay. Across that direction it stays at the centre. This lead rises from none at
  3 yd/s to full at 12 yd/s (a smoothstep; the speed is the travel over the time between two frames), so a bobbing
  emitter does not throw the light about. The speeds, the 5 yd origin slack and the 10 yd travel limit are choices.
- The light's extent is the half-diagonal of the bounds. For a travelling glow it shrinks, by the same lead, to the
  bounds' reach ahead of the origin along the travel times √3 (at most the half-diagonal), so a 10 yd trail a yard
  wide reaches 5.6 yd instead of 18. A trail diagonal to the world axes fills its bounding box, so there the head's
  width is not known and only that reach ahead bounds the extent.
- A light's power grows with its extent, from 0.5 for a point to 1 at 3 yd and beyond, since every spell with a few
  emitters reached full strength before, whatever its size. The fog's glow along a ray grows with power times reach,
  so a missile that lit the fog like an 18 yd lamp now adds about a fifth of that. The two numbers are choices.
- Each colour is multiplied by its first texture's mean colour, scaled to a peak of 1 (weighted by texel alpha for the
  alpha-added blend). So a white track on a blue texture lights the fog blue.
- The sphere reaches 3 yd plus three times the glows' half-diagonal, at most 17 yd. Textures in formats other than
  DXT1/3/5 and 16- and 32-bit RGB keep the track colour.
- Alpha-blended glows, ribbons, model particles and spell effects stored outside `Spells\` do not glow.
- Spell lights fade in over 0.05 s and out over 0.15 s instead of a second, and have seats of their own after the
  lamps (see [Spell seats](lights.md) in the stabiliser), so a spell never displaces a lamp nor a lamp a spell. A spell
  light keeps its slot and weight while it moves up to 2 yd plus 150 yd/s between captures (40 yd/s for a world light),
  so a fast missile
  is not taken for a new light each frame.
- The reading, the tint and the thunks are checked by the harness on fake client memory and a harness texture, the lead
  and the extent on made-up glows. The mesh batch glows and tints, the lead and the new power are not yet seen in game.

**Water and ripples**

- Modern water: water seen from below keeps the client's look. Rivers have no flow direction, since the client has no
  flow maps, so Forever's river foam is omitted. The surface stays flat, and only its shading moves. Reflections are
  screen-space, so anything off screen falls back to the sky colours. Interiors are detected by liquid type only.
- Shore waves (`WaterShoreWaves`) are an addition of this project with no Forever counterpart. They are checked by the
  harness only. Their periods, drawdowns and wavelengths per class, the waterline fade and the wet-shore shade are
  chosen by eye. They only draw the waterline back from the client's mesh. The shore distance is estimated from the
  water's depth (four yards per yard), so on steep banks the shore waves are narrow. The shore and shallow-water foam
  bands are measured by that depth (the shallow-water band at 1.5 yards of path per yard of depth), not by the view
  depth. So they no longer change with the camera's angle. Rivers take the lake's shore-foam strength, which Forever
  leaves at 0 for them.
- Ripples are checked by the harness only. Walkers (2.5 yd/s) push a mound rather than a V, and every unit is stamped
  round. The ripple step, texel, window, footprint, fades, splash and contact limits are choices, not recovered values.
- The sprite hold is global. Units beyond the 32 nearest, beyond the 24 yd window, or in modern water get no wake at
  all.
- The client's footstep spray (`0x723A50`) is not hooked, and game objects such as boats make no ripples.

**Fog and data**

- The distance fog (`FarFog`, maps without Classic data) has no modern counterpart. It stands in for the stock fog up to
  the 3.3.5 far clip, which is far shorter than the modern client's.
- `FarClipMax` raises memory use (about four times the loaded terrain in a 32-bit process). Ascension's reason for the
  continent cap is unknown. Without the key in the INI, it stays off.
- The noise column mapping, the noise volume and `ClassicPhase`'s normalisation are inferred, so `ClassicPhase` stays 0.
- `ForeverGlow` sets only the amount. The client's glow adds `g·blur²`, while Forever's adds a linear term.
