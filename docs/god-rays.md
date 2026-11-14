# God rays

**God ray mask.** The rays are the bright sky around the sun, masked at a quarter of the viewport. A mask texel covers
4x4 pixels, and one depth tap with one colour from a 4:1 copy let a thin branch switch the texel on and off as it slid
across, so the rays trembled while the camera turned. The mask now averages 16 depth taps per texel (the sky share of
its footprint) and reads four texels of a scene copy at half the viewport, each through the brightness threshold and
weighted by the sky share of its own four taps; the harness checks that a one-pixel occluder moving across the
footprint keeps the mask at three quarters, that one beside the footprint leaves it open, and that the four copy
texels are thresholded separately. The copy has four times the pixels (half the viewport's width and height instead of a
quarter) and the mask pass takes 16 depth reads instead of one; neither was timed here. Upstream's change (LuxVelum
`51a748b`); seen in the harness only.

**God-ray shafts.** A tester found that the God rays slider brightened the whole sky around the sun like Sun scatter
(upstream, 2026-10-27): the radial blur of an open sky is a round glow, and the rays only showed as the edges of the
occluders cut into it. The mask now also writes each texel's sky share into its alpha, which the radial blur carries
along with the colour, and a third pass after the blur keeps only the shafts. For each ray texel it reads the blurred
sky share along an arc around the sun, twelve taps 2.5 degrees apart on each side, takes the smallest on each side and
keeps the part of the texel's rays that its sky share holds above the larger of the two. An open sky, clear or brighter
toward the horizon, and the one-sided edge of a horizon or a mountain keep nothing; a gap between trunks or leaves, with
shadow on both sides, keeps its shaft. The arc compares the sky share and not the rays' colour, because a sky that
brightens toward the horizon, as at dusk, peaks along the arc above the skyline: the colour-based first version of the
pass brought back 1.8/255 on average there, up to 23/255, in the harness. Clouds and the skybox's models write no depth,
so they count as open sky: gaps between clouds give no shafts. So God rays never darken and leave the sun's glow to Sun
scatter and the client; within 30 degrees of a gap that spans the whole arc, next to the sun, they add nothing either.
The pass reads 25 bilinear taps at a sixteenth of the screen's pixels and writes into the blur's first target, which
both composites read. The harness renders the sun over a clear sky, over a dusk sky brightening toward the skyline below
it, behind thirteen trunks and behind a canopy of leaves at God rays 0, 1 and 4 and saves the images
(`god-rays-*.png`): at 4 the clear sky changed by 40.5/255 on average before (up to 91/255) and both skies by 0/255 now,
while the shafts between the trunks reach 0.36 in luma and nothing darkens (DXVK on the Radeon 780M). Upstream's change
(LuxVelum `8550566` and `4358ace`); seen in the harness only.

**The own character.** A tester found rays on and around the own character that moved with it, and none from the sun
over the open plains of the Barrens and Durotar (upstream, 2026-10-28). The character stands in front of the sun more
often than any tree: the mask counted it as an occluder like any other, and the shaft pass kept the open sky on both
sides of it as a gap, so rays fanned out around the character wherever it walked. The DLL now reads the position of the
unit the camera follows at `0xCD7778` (the camera position when the code that stores it there differs, see the
evidence below) and treats an upright cylinder around it as the character: 3 yards in radius, from half a yard below
the focus to 5 yards above. Each test rebuilds the world position of a depth sample from its pixel and depth and checks
it against the cylinder, after a screen rectangle around the projected box that holds the cylinder; when a corner of
that box comes within a quarter yard of the camera's plane, the rectangle is the whole viewport. The mask writes a
second target, the sky share with the character's samples counted as open, which the radial blur carries along with
the first; the shaft pass takes the minima along its arcs from it and the texel's own share from the first, so the
character no longer makes a gap, and trunks behind and beside it keep their shafts. Both composites draw no rays on the
character's pixels, so those shafts do not shine through it. A camera zoomed in closer than 3 yards beside the focus,
within the cylinder's height, narrows the cylinder to stay a quarter yard clear of it; below three quarters of a yard,
as in first person, beyond 100 yards and for an unreadable focus nothing is excluded. The second share is a second
render target in the ray format; on a device without two simultaneous render targets the character casts shafts again,
which the log says, and only the rays on its own pixels stay off. The harness renders a character 8 yards ahead, just
below the sun, 2.5 yards beside it over the ground, in front of the thirteen trunks and between trunks 4 yards to either
side at its own distance, and 2 yards ahead, at God rays 4 (`god-rays-character-*.png`): without the focus the sky
around it changed by up to 42/255 and 92/255, the character brightened by up to 114/255, and at 2 yards by up to 96/255;
with it all four stay at 0/255, the far trunks' shafts still reach 0.36 in luma, and the near trunks' shafts reach 0.052
with or without the character (DXVK on the Radeon 780M). The mask grows to about 729 instruction slots at a sixteenth of
the screen's pixels, the blur to 72, the late composite to 100 and the medium composite to 1018 (none past the ps_3_0
limits). Mounts and vehicles larger than the cylinder, other players and creatures still cast shafts, ground and leaves
inside the cylinder count as open sky, and the composites test one depth per pixel, so under multisampling the rays'
edge along the character is not antialiased. An open plain with nothing in front of the sun has no shafts by design; the
glow around the sun there is Sun scatter's and the client's. Upstream's change (LuxVelum `e7bda6b`); seen in the
harness only.

**God ray blur and banding.** The rays are then
blurred toward the sun in two passes of eight taps: the first steps 0.075 of the way to the sun per tap, the second an
eighth of that. The two passes only form one smooth falloff if the second decays by `0.9^(1/8)` per tap, so that the
product of the weights is `0.9^(distance / 0.075)`; with `0.9` per tap in both, the weight rose by 88% at every eighth
tap, which showed as a fan of stripes behind every branch (`god_ray_blur.h` holds the parameters, the harness checks the
kernel never rises and that the shader follows it). The ray targets are fp16 where the device filters them (the scene
copy they start from stays 8 bit), so faint streaks no longer step in 1/255 levels that the ray strength multiplies. The
composite that blends over a scene copy (and the late god ray composite) rounds only the difference it adds to the scene
(the fog and the rays) to whole display levels with a per-pixel noise (`InterleavedGradientNoise`, fixed in time), so
smooth fog gradients do not contour in the 8-bit target; pixels the fog does not touch keep the scene's own value exactly.
The fixed-function blend path (no scene copy) and the colour grading pass add a static noise of half a code either
way to what they write instead (`DitheredForDisplay` in `vf_pixel_noise.hlsli`, the same noise): the 8-bit codes then
average to the continuous value over a gradient, and a pixel the fog or the grade does not change keeps its exact code,
since the noise stays below half a code. The grading rereads the 8-bit frame through a curve that steepens by up to 1.22
codes per code, which would round the dithered fog into steps again. In the harness, a fog ramp from code 30 to 38
through the fixed-function blend is off by up to 0.52 codes per column without the dither and 0.06 with it, and the
Stormwind noon curve over code stripes by up to 0.58 codes per stripe without it and 0.13 with it (DXVK on the Radeon
780M); the curve texture's filtering adds up to 0.05 codes to the largest single-pixel error. Upstream's change
(LuxVelum `8fa1168`, the dither part; its scene-copy composites keep the rounding described above).
