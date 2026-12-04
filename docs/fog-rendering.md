# Fog rendering

The march runs at quarter or half resolution (`Quality`). Each step integrates only its overlap with a layer's start and
end distances, so thin layers and partial boundary steps stay consistent across quality levels. Shader variants carry
light code only while a point light is uploaded, and carry noise sampling only while a Classic layer has noise.

**Temporal filter.** With `Temporal` above 0, samples vary between frames and a filter accumulates them. It rejects
history from a different surface depth or depth class (world, distant terrain, sky), and lowers its weight where
animated lighting changes the radiance, judged on the mean of the current 3×3 low-resolution neighbourhood so the
per-texel step jitter does not read as a lighting change. Where it drops history, it shows the average of the current
samples on the pixel's surface in the 3×3 low-resolution neighbourhood. So the jittered sun-shadow samples of the light
shafts do not show as a stipple when sun light dominates. Settings, map, screen-effect slot, projection and large camera
changes discard history. With `Temporal=0`, samples stay at fixed midpoints so a still frame does not shimmer, and the
temporal passes are skipped. Where no history applies (a newly exposed surface, the screen edge while turning, the frame
after a discard), the filter returns the same 3×3 average of the current samples.

**Upsampling.** The full-resolution composite upsamples the march through depth-checked taps. Ground seen at a grazing
angle is interpolated from the current march where the taps lie on the pixel's plane and the march is linear across
them. Thin silhouettes that every tap misses are marched at full resolution, on a 1x device in a pass of their own:
the composite's first pass discards the pixels without a matching tap and marks the others in the stencil of a
`D24S8` surface the fog creates for this, and the same shader then draws the unmarked pixels (the flag is `c97.w`).
The image is the one-pass image; the march of a few scattered pixels no longer holds up the pixels shaded beside
them. Multisampled devices keep the one pass. Before that march, for a pixel off the taps' plane, the lit composites
(any with local lights) look around the footprint: they average the twelve low-resolution taps around the four
bilinear ones that lie on the pixel's surface (same depth class, within 2% or 0.5 yd), weighted by depth difference and
distance, and else take the tap of the same depth class nearest in depth if it lies within 25% of the pixel's depth;
only the rest march with every light. A leaf before the distant background still marches. Pixels on the taps' plane
(grazing ground) keep the paths below. LuxVelum, which has no plane test there, reported the fog at Darkshire at night
with eight lamps going from 8.53 to 3.21 ms with no visible change; not measured here. Where a local light's sphere
meets the ray
of a pixel on the taps' plane, the shadowed lit composites outside authored noise (`LightShafts=1`) no longer march it
again: they interpolate the taps with each tap's own light glow taken out and add the pixel's own glow back. The glow
along a ray is a quadrature of the march's light scattering over the light's chord, clipped to the ray, in four pieces
graded toward the point nearest the light (two Gauss points each), at the lit fog density at that point, dimmed by the
ray's mean extinction from its march opacity. The estimate's error largely cancels between the pixel and its taps. In
the harness, for a light over grazing ground at half resolution, the worst error between the tap rows is 1% of the
brightest full-resolution march without distance falloff and 1.5% with a quadratic falloff, against 18% and 39% for
plain interpolation. A Raven Hill minute in Duskwood (clear weather, eight lights 4–15 yd away) took 6.0–9.3 ms in the
composite before the change (median GPU time per minute, 1920×1200, Radeon 780M under DXVK). The unshadowed lit
composite keeps the full-resolution march there: its march is cheap enough that the glow estimate cost more in the
harness (`derived-lamps8-shafts0` at quality 1 went from 2.78 to 3.43 ms). Under authored noise, the lit composite
interpolates the filtered fog wherever the taps lie on the pixel's plane (lights and curvature aside), and marches only
the rest through the noise (see [Authored noise](classic-fog-data.md)).

**Light shafts.** With `LightShafts=1` the march and composite use shadowed variants, which compile in the sun shadow
code and march the layers in a loop rather than unrolled. A step's sun or moon visibility scales only the direct light
of each layer. Emissive light and density are unchanged, so fog in shadow keeps its ambient colour. Visibility is taken
once per group of steps (every 4th, 3rd and 2nd step at `Quality` 1, 2 and 3), at a point jittered across the group and
held for it. It is skipped once the ray's transmittance is below 1/512. The lit noisy march evaluates it at every step,
since holding it across a group exceeds the 32 temporary registers of ps_3_0 there.

The marches also stop once `stepStart` passes the last layer's end, since no layer contributes beyond it and local
lights need a lit layer. The lit noisy shadowed march keeps marching to the far clip, because the stop's extra state
exceeds the 32 temporary registers of ps_3_0 there.

A point's visibility comes first from the client's world shadow maps (see
[Native world shadows](engine-lights-shadows.md)): the near, middle and far environment maps in that order. Each has one
comparison tap (hardware PCF for `D24X8`) and a coverage that fades over the outer 30% of the map, so the first map that
covers the point decides it. Where no map covers it, a screen-space trace projects the ray toward the light up to the
far clip, clips it to the viewport, and checks 12 perspective-correct depth intervals, stopping at the first occluder.
For rays ending on opaque geometry with the light behind it, depth silhouettes conservatively cover the hidden space
behind them. So a nearer tree or character cannot reveal sunlight through a mountain; sky rays keep a finite occluder
thickness. The character map then darkens what it covers. Without the client's maps (`WorldShadows=0`, its shadows off,
or an unrecognised image) the trace covers everything.

The trace, the native maps and the terrain shadows share one direction: the client's shadow light at `0x00D43180`, the
direction its own shadow maps are cast along. It is used whenever that vector is finite and of length 0.7 to 1.2,
whether or not the maps are acquired. Before, the trace used it only with the maps and the sun or moon body otherwise,
so the shadows switched direction when the maps came and went. The owner's log from 2026-10-19 shows the switch: at
22:31:38 the maps appeared with the light `(0.405 0.405 0.820)` while the moon's `toLight` was `(0.70 0.70 0.13)`, about
50° apart. The fog's glow and direct light still come from the sun or moon in the sky.

That shared direction holds only while the sun or moon is within 25° of the client's shadow light (`PlanSunShadows`,
`shadow_light.h`). From 25° to 35° the native maps fade out: their weight (`cSunShadow.z` and `.w`, which the shader
multiplies into each map's coverage) falls along a smoothstep from 1 to 0, and the trace and terrain direction turns
from the client's shadow light to the sun or moon in step with it. Beyond 35°, as at a low sun, the maps are not used
and the trace and the terrain shadows are cast along the sun or moon itself. The depth of the image and the terrain
heights still block the light there, so a wall or a rock between the camera and a low sun does not let the sun's glow
shine through. Trees, characters and casters outside the view cast no shaft shadow while the sun is that low, and a sun
outside the view cannot be traced against what is on screen, so the shafts a map would draw fade out over those 10°
rather than ending at once. The fade is checked by the harness (`CheckShadowMapWeightFades`), not seen in game.

An earlier build switched the shafts off beyond 25° instead, which left the sun's in-scattered light unshadowed: on
2026-10-22 the owner saw the Stormwind sunset glow (sun about 10° up, the Classic layer 0 lobe of `g 0.94`) through a
wall in that state, and the shafts vanished within one tick of the time-of-day slider (17.88 to 17.80). The harness
check "with the client's shadow light more than 25 degrees from the sun" fails with the shafts off there (the fog keeps
all its sunlight behind a cliff) and passes now (0.04 kept).

**Terrain shadows.** With `LightShafts=1` the terrain blocks the sun or moon from its heights, not from the image. So a
hill or cliff outside the view or behind the camera still shades the fog. The renderer tracks the loaded terrain chunks
(see Terrain heights) in a window of 64×64 chunks, 512×512 outer vertices 4.17 yd apart, about 2133 yd across, centred
on the camera's chunk. Each frame it checks every eighth chunk, so each chunk is checked once in eight frames, and
re-reads a chunk's nine rows of nine outer vertices when its address changes. Unloaded chunks hold no terrain. The
window moves once the camera is more than 8 chunks from its centre. It keeps the chunks that stay inside the new window
and reads only those that enter it.

From the heights and the direction to the visible sun or moon, it computes each vertex's shadow height: the lowest a
point above it can be and still see the light past the terrain. This is one sweep from the light's side:
`S = max(h, S' − d·tan e)`, with `S'` interpolated on the previous line one vertex closer to the light along the
dominant axis, `d` the horizontal length of that step and `e` the light's elevation. Every line of a sweep takes the
same fractional offset, so each line is a lerp of two shifted copies of the previous one. The map is recomputed at once
when the window moves or the light turns by more than about 0.1°. It is also recomputed when terrain changes: a quarter
second after the last change (a map tile's 256 chunks appear together, checked over eight frames), or a second after the
first change under constant streaming. The window is uploaded as 512×512 `R32F`; until then the previous map stays in
use.

A march sample takes the bilinear shadow height `S` at its world position and keeps `saturate(0.5 + (z + 1 − S) / 2)` of
the light (z in yards). A sample outside the window keeps the light. This visibility multiplies that of the other
occluders, and the image trace is skipped where the terrain already blocks the light. Only the outer vertices are kept,
so a peak at a cell's centre vertex counts at the height its corners give. Holes cut into the terrain for caves still
block.

Every full-screen pass draws one triangle whose edges lie outside the viewport (NDC −1.5 and 4.5), so it covers every 4x
sample of the edge columns. Direct3D 9 maps NDC −1 onto the first column's centres.

Fog renders once per frame, before screen effects and the UI: after the world, including its late geometry and the
native sun/moon glare, or, with `TransparentFog=1` (the default) above water, at the end of the liquid pass, after the
glare and before the see-through models (see Transparent fog). While it draws, the stock fog is pushed out of range for
the world render and restored afterwards. Frames without volumetric fog keep the stock fog. An unexpected draw failure
restores it on the next frame. The client's glow
(`screen + g·blur²`, with `g` from the day/night light) runs afterwards and would bleach bright fog to white, so fogged
pixels are pre-compensated with the live glow amount while the fog blends in linear light over a scene copy
(`ColorSpace=1`, the log line `fog blend: linear over a scene copy`). The gamma blends (`ColorSpace=0`) and the
fixed-function blend without a scene copy leave the fog uncompensated; the god rays, which need a scene copy, are
compensated whenever they are drawn. God rays use the display highlight range left after the glow, and
need a scene copy and the low-resolution copy of the world viewport their mask is drawn from; without either they are
omitted, and a failed low-resolution copy is logged once. When the late god ray pass after the early composite fails,
the fog's temporal history stays as the early composite left it, since that pass never writes the fog or history
targets.

**Transparent fog.** Fog drawn once after the world gives every see-through effect the fog of the surface behind it,
where the stock client fogs it by its own distance. With `TransparentFog=1`, above water, the glare and the fog are
drawn at the end of the liquid pass instead, before the see-through models on the camera's side. Every later M2 batch
fog call then gets a linear fog with exponent 1. That is a least-squares line in planar view depth (the depth the
client's M2 shaders fog by), fitted through the volumetric transmittance along 15 rays within 100 yd. The fitted
in-scatter, point lights included, is the colour where the batch uses its lighting colour. Additive, modulate and
modulate-2x batches keep black, white and grey. When those 100 yd keep more than 90% of the light, the fitted range
grows, smoothly with how clear they are, toward the depth where the transmittance along the view axis halves, reached at
99.5%, and never past the far clip; when even the far clip keeps 99.5%, no line is fitted and the effects stay unfogged.
God rays are added at the end of the world render. Batches the client draws unfogged (a material with the unfogged flag,
a lighting without fog), among them lamp glows, wisps and other glowing effects, take the same line with the colour of
their blend mode (blend modes 0 to 6, the client's fog table; a batch of any other mode stays unfogged): drawn after the
composite they had no fog at all and shone through any fog at any distance, where the fog drawn after the world dims
them by the fog behind them (a tester's screenshots of lamps in Duskwood in rain and a lantern in fog, upstream,
2026-10-25). It is on by default (`TransparentFog=1`) since a tester played upstream's TEST Build-2-2 with it in
Duskwood, Darkshore and Orgrimmar (2026-10-27) and reported only improvements: rain, the Darkshore wisps and the
Orgrimmar fire pits stayed visible in the fog, and lamp glows faded with distance; it has not been played in game here.
`TransparentFog=0` remains the fallback if distant effects look wrongly fogged. Under water, with `StockFog=0`, a debug
view or the sun marker, or when the early composite cannot run, the fog is drawn after the world.

Each see-through model whose position can be read (M2 model placement in `engine-hooks.md`) takes its own fog instead
of the screen's line (LuxVelum, ported 2026-12-03): the volumetric transmittance and in-scatter along the ray from the
camera to the model's origin, point lights included, through a line from fog 1 at the camera to that transmittance at
its planar depth. Where the composite blends in linear light, the client's gamma-space lerp takes the opacity and
colour that give the composite's result over black and over white (within 0.11 over mid grey). Upstream's reason:
banners beside lamp-lit doorways in Darkshire at night took the screen's mean colour and looked unfogged (2026-11-22).
Point lights within 3 yd of the model's origin are left out of its fog: upstream, a Reforged brazier carries its fire as
a point light, and the ray ending in its core turned the smoke into a pink column (2026-11-30).
A model behind the camera, an attached model and any past 256 a frame keep the screen's line; the `LogLevel=2`
transparent fog line counts the batches fogged at their model. Not played in game here.
