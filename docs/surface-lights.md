# Lights on surfaces

**Lights on surfaces.** The client lights the ground and buildings with the sun or moon and its ambient colour; its
point lights reach models, and of the ground only a patch a few yards wide under a lamp (owner's screenshot at night
with `SurfaceLights=0`, 2026-11-11: a faint orange patch under each Elwynn lamp; whether the terrain's own lighting
or a part of the lamp model draws it is not established, wowdecomp was searched for it only briefly). With a light
uploaded whose strength (`SurfaceLights` for a lamp, `SpellSurfaceLights` for a spell) is above 0, one full-resolution
pass after the march and before the composite redraws the pixels a light reaches, inside the rectangle of the view its
lights can reach (see below). It rebuilds
each pixel's view position from the depth copy. Its normal is the cross product of the smaller of the two depth
differences to its horizontal and vertical neighbours, so silhouettes do not bend it. Each light adds
`colour · strength · falloff · fade · facing`, where the falloff is the march's `1/max(a0 + a1·d + a2·d², 1)`, `fade` is
its sphere-edge fade, and `facing` is wrapped by 0.25. The light falls on an albedo estimated from the scene in linear
light (display gamma 2.2), divided by the client's own illuminant there: ambient plus direct colour times the facing to
the sun or moon (at least 0.02, with the albedo at most 0.5). The pixel becomes `scene + albedo·added`, where `added` is
the soft sum of the lights with the light the pixel already shows (below). Each light's strength rides in the `w` of its
colour texel and its fog gain
(the region's lamp intensity over the region's density for a lamp, the density compensation alone for a spell) in the
`w` of its attenuation texel, so the march, the surface pass and the transparent fog fit weigh lamps and spells apart.

A pixel whose estimated albedo in any channel exceeds 1 is brighter than ambient plus sun could make any surface, so the
client lit it with its own point lights or it glows (a torch, a banner next to a lamp, a character beside a fire). Its
albedo is faded to nothing between 1 and 2, so it is not lit a second time; before this the estimate was capped at 0.5
there, and such models took the light on top of the client's own and shifted in brightness with the camera angle (the
normal comes from the depth differences). Between 0.5 and 1 the cap stays.

Ground is exempt from that fade, by the weight the shadow fill below uses (the normal's world Z from 0.5 to 0.8). At
night the moon's red share is small, so the client's own patch under a lamp read as an albedo far above 2 in red and
lost the whole light, while the ground around it took it: a dark patch under every lamp, the brighter cobbles first
(owner's screenshots, 2026-11-11; by day the estimate stays below 1 and nothing showed). Ground now keeps the 0.5 cap
there and takes the light on top of the client's patch; the depth normal is steady on ground, so it does not shift
with the camera as it did on models. Glowing ground (lava) takes the light too.

The lights join the client's lighting by a soft sum (owner's decision, 2026-11-11, after the ground under the lamps
took the whole light on top of the client's patch): `added = (1 - shown)·(1 - exp(-light))`. `shown` is the light the
pixel already shows, the brightest channel of the client's illuminant there or of `scene / 0.5`, whichever is larger,
at most 1. A surface therefore never passes a fully lit one of its estimated albedo (0.5 in linear light at most, 186
of 255 on display), two lights add less than twice one, and ground the client lit already takes less than the darker
ground beside it. `shown` is one number for the three channels, so a light keeps its hue until `1 - exp(-light)`
whitens one far above 1. A faint light on a dark surface adds what the plain sum added. The pass's visibility scale
(below) multiplies `light`. Lumenveil's `PointLightGain` (`vf_composite.hlsl`), which the decision named, adds the lamp
to the square root of the scene's light and squares the sum; below its cap at 1 that is the plain sum plus
`2·√scene·lamp`, so with our light values it would have brightened the patch, and only its cap softens, which the
Elwynn lamps do not reach. The owner chose the saturating sum over it. Harness (DXVK; a light 2 yd above ground of
display green 107 under a night ambient, lifts in linear light): one light at 4 times a lamp lifts green by 0.155 and
two of them by 0.241, 1.55 times (2.03 times before); under a lamp, ground of display red 140 takes 0.60 of the darker
ground's lift (0.97 before); a light at 16 times a lamp lifts the brightest channel by 0.343 and 0.228 where a fully
lit surface leaves room for 0.346 and 0.228 (0.849 and 0.773 before, white). The lamp's own lift on that ground fell
from 0.073 to 0.051. Not seen in game.

The whole pass is scaled by how visible the lights are: the brightest uploaded light colour divided by the daylight
(linear luma of the ambient colour plus half the direct colour, at least 0.02) is the share a light adds to a surface
right at it. Below 3% the pass and its scene copy are skipped, above 10% it runs at full strength, with a smoothstep
between. That follows the client's own light colours, so a dark zone keeps it on at noon and a bright one turns it off
sooner.

The pass draws only where a light can change a pixel (`surface_light_area`). The shader leaves a pixel alone when
the lights together add less than 1/1024, so a light reaches surfaces no farther than its sphere and no farther than
where it alone, facing the surface, falls under 1/1024 divided by the number of lights on surfaces (with a 5%
margin). Each such sphere projects to the rectangle between its tangents in view space, the whole view when it
holds the camera, nothing when it lies behind it, and one rectangle around all of them is the area drawn. The image
is the whole-view pass's pixel for pixel (harness check, and 200,000 sampled points per case find none that takes
light outside the rectangle). With no rectangle the pass and its copy are skipped. Where the
composite blends over the target (gamma, no god rays) the rectangle of the target is copied and the lit pixels are
redrawn in the target. Where the composite reads a scene copy, that copy is the composite's own and is made first;
a rectangle under 75% of the view is copied from it to a second texture and its lit pixels are redrawn in the scene
copy, and at 75% or more the whole copy is redrawn into the second texture as before, which costs no second copy.
Checked in DXVK (`D3D9DeviceEx::StretchRect`): a copy or a multisampled resolve of a sub-rectangle, and a copy
between two render-target textures, take the fast path. The Elwynn lamps the owner's log lists at `LogLevel=2` all
have the attenuation 0, 0.7, 0.03 and a sphere of 46.1 yd, so the rectangle is the whole view within 46 yd of a lamp
and shrinks only for lamps farther off or behind the camera; a strength low enough shrinks it too (alone at 0.003
such a lamp reaches 5.6 yd). The pass timers split the composite's copy off as `scene copy`, and a line
`surface lights: N of M frames, their rectangle X% of the view on average (the lights' own rectangles add up to Y%),
K frames at 75% or more` follows them: a `Y` far below `X` would mean several rectangles would pay.

The client's terrain shaders multiply the ground by `0.7 + 0.3·lit` where its shadow maps shade it (see
[Native world shadows](engine-lights-shadows.md)), in display space. Dividing the scene by the unshadowed illuminant
there gave an albedo 0.7^2.2 = 0.46 times too dark in linear light, so a shadow stayed as dark under a light as beside
it: the light lay on top of the shadow (owner's screenshots, 2026-11-10). With `WorldShadows=1` the pass now reads the
client's maps itself, with or without `LightShafts`: the character map with its border fade from 0.7 to 0.99, and with
the environment maps the first of the near and middle maps that contains the point, else the far map with its fade from
0.9 to 0.99, each with the client's five taps (the centre and the offsets `(0.8, −1)`, `(0.2, −0.6)`, `(−0.6, −0.2)`,
`(−1, −0.4)` texels), and the smaller of the character and environment results, as the terrain shaders do. The
illuminant is multiplied by `(0.7 + 0.3·lit)^2.2`, so shaded ground takes the light its unshaded albedo would and the
light fills the shadow. This applies to ground only: the weight rises from 0 to 1 as the normal's world Z goes from 0.5
to 0.8, since the terrain shaders are the only receivers whose shading is recorded here. Walls, plants and models in a
shadow keep the old estimate, and so does a shadow baked into the terrain's alpha map, which no shadow map holds. The
harness draws ground of one colour under an ambient of 175 and under an ambient of 250 with fake maps shading it: the
light lifts both by 25 codes (12 for the brighter ambient without the maps), through the character map and each cascade.
Not seen in game. The pass's shadow control is pixel register `c104`, so the fog's state block now records 105
registers. With 104, DXVK left the client's `c104` overwritten after the first lit frame (its state block restores
exactly the registers recorded; the Radeon 780M's native driver restored it anyway), which the harness checks on that
frame.

The fill above lifts the light's own share; the shadow also darkens what the client lit already, because its terrain
shader multiplies the whole ground colour, its own patch under a lamp included (owner's screenshot, 2026-11-11: a tree
shadow stayed dark on cobbles directly under a lamp). Where a light reaches ground, the part of the scene the sky
cannot explain (the scene minus `0.5 x` the shaded sky light, at least 0) is multiplied back by `1 / shade`, weighted by
`1 - exp(-light / 0.1)`; the sky's own share keeps its shadow, so ground beyond the light's reach is untouched. Harness
(DXVK; the ground drawn 0.7 darker, a near-cascade shadow, a night ambient): shaded ground reads 0.72 of the open ground
without the light, 0.86 under it before this and 1.02 after; beyond the light's reach 0.75 both ways. Ground only, like
the fill, and a shadow baked into the terrain's alpha map is still not seen. Not seen in game.

So ground lit dimly at night takes a point light at nearly its full colour, while in daylight the same light adds to a
much brighter scene and shows less. The sky, pixels beyond every light sphere, and pixels a light adds under 1/1024 to
are discarded and keep their colour. Translucent effects drawn after the pass are not lit. There are no shadows. With
multisampling, a lit pixel writes one colour to all its samples.

When the composite blends in the shader (linear blending or god rays), the pass writes the whole lit scene into a second
texture, unlit pixels copied as they are, and the composite reads that texture, so the composite's own copy of the
target is not made (one full-resolution colour copy fewer in lit frames). The frame is bit-identical to lighting the
target and copying it again (harness check). Measured with `--scene performance` at 1080p on the Radeon 780M, native: no
change (within 0.1 ms of 11.4 ms for eight flood lights); under the installed DXVK: about 0.3-0.7 ms less on a 6-15 ms
frame (four runs each, 5-10% run to run).

The god rays' low-resolution copy of the scene is taken from the same texture (the lit scene, or the composite's copy of
the target) instead of a second resolve of the target; the frame is bit-identical (harness check, single-sampled and
under DXVK at 4x). It measured no change at 4x and 8x at 1080p under DXVK (within the 5-10% run to run); the most it can
save is the difference between a multisampled and a single-sampled copy, 0.1-0.15 ms at 8x by `--scene copy-cost`.
