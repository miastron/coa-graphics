# Glow, grading, antialiasing and bloom

**Glow and colour grading.** With `ForeverGlow=1`, the DLL rewrites the glow byte the client hands the glow composite
(see Glow feed) once per frame, before the fog composite, to `lerp(client byte/255, Forever glow, t)`, where
`t = saturate((coverage − 0.5)/0.5)` from the Classic lights' share of the blend. It restores the byte at the frame end.
It never writes the day/night glow, and writes nothing under the ghost effect or an unexpected effect graph.
`GlowCompensation` uses the byte the composite receives, so a glow above 1, which wraps, is compensated as drawn.

`ColorGrading` passes a copy of the world viewport through the blended 32-entry curve per channel, at the end of the
world render, after the world-name text (`0x4F9218`) and the glow and before the later name and icon pass (`0x4FB042`)
and the interface. It writes `lerp(scene, curve(scene), ColorGrading·t)`. The ghost view, the view
under water, and a view without a grading key are left alone.

**Antialiasing and sharpening.** With `Antialiasing=1` or `Sharpening` above 0, the world viewport captured at the
world-done hook is copied at the frame end. SMAA 1x (Jimenez et al., the `SMAA_PRESET_HIGH` settings of the reference
`SMAA.hlsl`, fetched at build time) finds luma edges into one texture. It computes blending weights into a second, from
its area and search tables (`D3DFMT_A8L8` and `D3DFMT_L8`), and blends the neighbourhood back into the world viewport.
Reads and writes happen in linear light where the device supports sRGB reads and writes of the back buffer format. It
runs with or without the game's multisampling, and smooths the alpha-tested edges multisampling misses.

Sharpening then redraws the smoothed image (or the copy) through a contrast-adaptive filter after AMD FidelityFX CAS.
From the minimum and maximum of the 3×3 neighbourhood, `w = −Sharpening·sqrt(saturate(min(lo, 2 − hi)/hi))/5`, with
`lo` and `hi` the cross plus box minima and maxima. The pixel becomes `(e + w·(b + d + f + h))/(1 + 4w)`. Flat areas
stay as they are, and edges that already have contrast are sharpened less than soft ones. The strength starts from
nothing: the earlier `lerp(8, 5, Sharpening)` gave 0.01 about 63% of the weight at 1, so any value looked fully on; the
old minimum now sits at about 0.6. The filter looks at screen pixels only, so what is far away is sharpened as hard as
what is close (see [plans/visuals.md](../plans/visuals.md), 6.1, for the distance fade left for later). A frame without
a world render is left alone. With all three off, nothing is drawn and the textures are released.

**Bloom.** With `Bloom` above 0, the copy is also reduced to five levels at 1/2 to 1/32 of the viewport, in
`D3DFMT_A16B16G16R16F` where the device filters and blends it (`D3DFMT_A8R8G8B8` otherwise). The first level keeps the
part of each pixel's linear colour (display gamma 2.2) above a soft threshold: `max(soft, m − 0.7)/m` of the colour,
with `m` its brightest channel and `soft` a quadratic knee from 0.5 to 0.9. It is averaged over four bilinear taps
weighted by `1/(1 + luma)`, so single bright pixels do not flicker. Each further level averages a centre tap and four
diagonal ones, and each level is added to the one above it through a 3×3 tent. After antialiasing and sharpening, the
first level is divided by the level count, scaled by `Bloom`, returned to display gamma, and blended onto the world
viewport as a screen (`src·(1 − dst) + dst`), so it never clips. Colours below the threshold, the interface, and the
client's own full-screen glow (which runs earlier in the frame) are left as they are. The halo adds to that glow.
