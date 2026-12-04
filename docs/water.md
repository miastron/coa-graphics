# Water

**Water.** The client draws every water and ocean surface, and nothing else, inside one call of its liquid renderer.
Before that call the DLL copies the scene colour and its linear depth, clears the stencil, and turns on stencil writes
of 0 and depth writes for the whole call. Each water draw is classified from its liquid type (lake, river, ocean,
indoor) and tags its pixels with that class in the stencil. After the call, the DLL simulates the waves of the classes
drawn this frame, copies the water surface's depth, and draws one stencil-tested full-screen pass per class that
replaces the client's water colour. This runs before weather, alpha models and the fog, so the fog is integrated against
the water surface. Frames without queued water skip the pass entirely. The client queues water it cannot see: it culls
liquids only against the view frustum and a coarse terrain horizon, never against trees, models or most buildings (in
Duskwood most of the zone reported `Drawing (lake)` with no water on screen), so an occlusion query counts the pixels of
the client's water draws in every pass. While the newest finished count is 0 the pass is not armed and the client draws
its own (hidden) water; the first count above 0 arms it again, so water coming into sight shows the client's look for
the one or two frames the count takes to arrive. A frame without queued water forgets the count, so water entering the
view is shaded at once.

The waves are a GPU FFT (Tessendorf/Phillips spectra with Forever's tile parameters, 256² or 128² per tile, normalised
to 256² so the wave height does not depend on the resolution). It yields slopes, slope variance and a persistent foam
state per tile. The shading ports Forever's deferred water pass: Beer–Lambert absorption, Henyey–Greenstein
in-scattering, the EnvBRDF reflection weight, and foam compositing. Its unknown sun lookup table is replaced by a GGX
lobe, and its reflection probe by a screen-space march against the pre-water copies.

The march (LuxVelum `b9e7c8f`–`3d9d630`) follows the wave slope scaled by `WaterReflectionWaviness` (0.35; Fresnel,
roughness and the glint keep the full normal), so rough water does not alternate between scene and sky per pixel. It
stops at every screen edge, and every screen colour fades into the sky gradient over the outer 15% of the screen.
Geometry nearer than 0.9 of the water's depth is neither a hit nor an occluder, in the march and its refinement, so
the own character does not show in the water behind it. A ray without a hit takes the scene where it first went
behind reflectable geometry, else the last reflectable step; the sky gradient is left to rays turning toward the
camera. Hits fade as the ray turns parallel to the screen.

The glint (LuxVelum `4f44302`–`d10aa68`, `water_glint`) takes the sun sprite's hue (band 9) at the direct light's
luminance; the moon's keeps the scaled moonlight and is multiplied by `WaterMoonGlint` (1.5) on top of `WaterSpecular`.
The GGX lobe is anisotropic: the disc (alpha 0.02) widens it along the view and, times `WaterGlintWidth` (4.15), across
it, with the peak falling only as it widens across. The glint is dimmed by the fog's transmittance toward the sky's end
along the light, segmented as the sky reflection's, and its brightest channel eases toward 0.8; a water pixel above 1
is scaled down whole to keep its hue. The debug views now return before the glint and the environment term, which keeps
`vw_water` within fxc's 32 temporaries (2602 slots at 16 and 32 steps, 1812 at 0).

Since the fog is drawn after the water, each reflection carries the fog along its reflected path. The fog layers are
integrated analytically over eight segments spaced like the march's steps, and composited front to back. So dark near
fog hides bright distant fog in a reflection, as it does on the sky. (One layer-weighted average over the whole path
made night reflections several times brighter than the sky in Classic zones whose layers differ in colour.)

**Ripples.** Units in the water drive Forever's local displacement recurrence,
`next = 0.97·edge·(0.5·(L + D + R + U) − C.g)`, with output `(next, C.r)` (R the height, G the previous one, edge
`saturate(16·min(u, 1 − u, v, 1 − v))`). It runs on a G16R16F ping-pong map that follows the camera target by whole
texels. Every step holds the footprint of each unit whose world entity reports the liquid surface crossing its body (see
[Water contacts](engine-water.md)), along its path: `R = lerp(R, level, k)`, then `G = lerp(G, R, k)`. `k` fades over
the footprint, and the level is raised with immersion and speed. So a standing unit leaves the water still, a unit
faster than the ripples drags a V, and starting or stopping each release one ring. Wading makes splashes once.

The shading adds Forever's one-map slope (prepass 7552035) of `lerp(G, R, w)`, where `w` is the elapsed fraction of the
next step. With `WaterClientSplashes=0`, while ripples can run on shaded water, the DLL holds the client's
`waterRipples` value at 0, so its `splash.blp` and `wake.blp` sprites stop. It restores the value when the hold ends.

**Antialiasing.** D3D9 textures cannot be multisampled, so with the game's Multisampling option the depth the passes
read is a copy. `CheckDeviceMultiSampleType` offers the game's sample counts only while `Multisampling=1` and a copy
method exists: `NvAPI_D3D9_StretchRectEx` on native NVIDIA D3D9, or the driver's `RESZ` resolve where
`CheckDeviceFormat` reports it (AMD, Intel). The multisampled depth is created as D24S8, since the game's D24X8 has no
stencil for the water tags and the silhouette split. A self-test copies two known depths before the game sees the
device. If it fails, the device stays single-sampled.

The depth is copied before the water pass, after the water surfaces and before the fog, one sample per pixel. Under DXVK
the `RESZ` copy is sample 0 (`VK_RESOLVE_MODE_SAMPLE_ZERO_BIT` in `D3D9DeviceEx::ResolveZ`), which the standard 4x
pattern places at (-1/8, -3/8) pixel from the pixel centre; the harness takes D3D9's pixel centres at integer
coordinates and allows the 4x water to differ from the 1x water by what that offset moves it. Scene copies
become resolves, and water is tagged and shaded per sample. Where a pixel's 3×3 copied depths are not planar, a pass
marks its near and far samples in the stencil with an `oDepth` halfway between them (clamped to the viewport, so the
split uses MinZ 0 and MaxZ 1). The composite fogs each side at its own depth, so a pixel half tree and half sky blends
both fogs by coverage.

## Forever water data

`tools/convert_forever_water.py` converts the WoW Forever water kit (a folder or its zip: decoded `LiquidType`,
`LiquidTypeXTexture`, `LiquidTypeXFFTTile` and `FFTTile` tables and the foam BLP textures, checked against the kit's
SHA-256 manifest) into `data/waterdata.bin`:

```powershell
python tools/convert_forever_water.py <kit folder or zip> data/waterdata.bin
```

It holds four presets (Forever liquids 1240 generic lake, 1288 generic river, 1250 generic ocean, 1290 WMO interior),
their seven FFT tiles, and six foam masks (1024², full mip chain, alpha as 8-bit coverage with a fitted linear colour).
Forever's CPU packing of the table fields into its GPU structure is not in the kit, so the mapping is inferred from
value ranges and shader use:

- absorption from `-ln(Color[0])` scaled by `Float[0]`;
- crest and trough scattering colours from `Color[1]`/`Color[2]` with `Float[2]`/`Float[1]`, and scattering weights
  `Float[3..6]`;
- depth, shore and wave foam `Float[7..19]`;
- sun and reflection roughness `Float[27]`/`Float[29]`, and reflection strength `Float[30]`;
- tile size, amplitude, wind alignment and multiplier from `FFTTile` fields 0–3, and the foam and oxygen rates from
  fields 4–9. The loader rejects a tile whose size is not a whole number of yards of at least 1, because the spectrum,
  the loop clock and the slope stencil simulate a tile over floor(size) yards while the shading maps world yards onto it
  with 1/size, so a tile of 37.5 yd would be simulated over 37 and sampled over 37.5, stretching its slopes and foam.

The water is tuned by eye against this mapping, not matched to Forever captures.
