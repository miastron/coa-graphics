# Spell lights on surfaces, to Lumenveil's look (owner's request, 2026-11-10)

The owner's two screenshots of one spot at night, a purple shield around the character: with Lumenveil the ground and
grass lie in a wide purple pool; with ours the ground stays dark green and no light shows (the screenshots are not in
the repository). The owner's log and INI of that session (`C:\Warcraft\WoW-Base`, map 0 at (-9953 264 47), 1920x1200):
8 lights uploaded, 3 to 4 from spells, the nearest 15.7 yd away, the surface pass running, `SpellLightIntensity=0.41`,
`SpellSurfaceLights=0.5`, `DecodeLightColours=0`; the installed DLL was `8b956bc`. So a spell light was most likely
there and too weak to see; the sheet confirms it is too weak in every context.

Why, from reading both sources (`..\coa-graphics-similar projects\Lumenveil\engine`: `vf_lamp_surfaces.hlsl`,
`vf_lamp_shadow.hlsli`, `vf_composite.hlsl`, `effect_lights.h`); not measured except where noted:
- **Albedo chroma.** Ours multiplies by the full-colour albedo estimate (at most 0.5), so purple on green has almost
  nothing to reflect. Lumenveil keeps half the chroma (`lerp(luminance, albedo, 0.5)`).
- **Falloff.** Ours is `1/(1 + a2 d^2)` with 1/64 left at its reach (3 yd plus three times the glow's half-diagonal, at
  most 16; since 2026-11-19 3 yd plus 4.62 times, at most 17, see [Size, seats and tints](../docs/spell-lights.md)):
  half gone at an eighth of the reach. Lumenveil's `1/(0.7 s + 0.03 s^2)`, `s^2 = d^2 + near^2`, to a reach of
  6-24 yd with intensity up to 2.5: about 0.3 at 4 yd against 0.06 for ours at 8 yd reach.
- **Strength.** `SpellLightIntensity` scales the surface light as well as the glow, so 0.41 left the ground 0.2 of it.
- **Decode** (measured on the sheet): `DecodeLightColours=0` raises it 4 times at the median.
- **Grass.** Our normal comes from depth differences, noisy across blades; Lumenveil gives thin surfaces a facing of at
  least 0.6.
- **Shadows.** Lumenveil traces 16 depth steps toward the light; ours has none (6.2 item 2).
- **Night.** Lumenveil darkens night where no light reaches, which raises contrast; not proposed here.
- **Detection** differs (Lumenveil finds glows on screen, ours reads additive particles and mesh batches under
  `Spells\`); `LogLevel=2` lists each light.

Steps (each a look change: harness image before and after, then the owner's eyes at the same spot):
1. The sheet's spell-light measurements (purple light, 1/3/6 yd) are the "before"; a one-spot scene under the logged
   night light (ambient `FF122636`, direct `FF40546A`) at the owner's settings can be added if the sheet's is not close.
2. `SpellSurfaceLights` no longer rides on `SpellLightIntensity` (with step 2 of the phase). Done.
3. A surface falloff of its own for spell lights, gentler than the fog's. Built, installed, committed (`f833105`).
4. Albedo chroma kept in part, as Lumenveil does. Built for spells only (the owner's decision: lamps keep their look),
   then set to none after the owner's first look. Built, installed, committed (`f833105`).
5. A floor under the facing on grass and other thin surfaces. Built, installed, committed (`f833105`).
6. Shadows from the depth trace (6.2 item 2). A built as `SpellLightShadows` (default 0), not installed or played;
   see Shadows below.

**Built 2026-11-12/13 (installed in `C:\Warcraft\WoW-Base`, surface look committed in `f833105`, spells-first superseded
and never committed; harness checks pass, played once):**
- **Surface look, spells only** (`vf_surface_lights.hlsl`): falloff `inside^2 / (1 + d/h)`, `inside = saturate(1 -
  d^2/R^2)`, read from a fourth shape texel per light; facing at least `kSpellFacingOnThinSurfaces = 0.6` on thin
  surfaces (a fixed 6-pixel depth span, so it depends on resolution); `kSpellAlbedoChroma` 0.5 then 0 (the light's
  own colour, not the green of the grass); `kSpellSurfaceLightGain` 6 then 12 (`fog_model.h`). 593 instruction
  slots, 11 temporaries. The surface-light rectangle follows the new falloff.
- **The spell delay** (the owner: "about a full second", "just looks broken"). Cause, read from code and reproduced
  in the harness: the 8 slots are always full of the client's lamps, ranked by the light reaching the camera, so the
  shield on the character at 14.7 yd ranked like a lamp 54 yd away; a spell had to beat the weakest lamp by 1.5x on 3
  captures and then wait out the lamp's 1.0 s fade, and lost the slot again as the character moved (the on/off the
  owner saw). First fix (an evicted lamp fades in 0.15 s when a spell replaces it): 1.1 s to 0.25 s, still too slow.
  Second fix, **spells first**: spells outrank every lamp (`engine::OutranksBySource`), take the weakest lamp's slot on
  the first capture and shine within about one frame; a displaced lamp stays until the spell has weight and comes
  back if the spell vanishes first. `LogLevel=2` logs each spell light's transitions.
- **Lumenveil comparison:** it avoids the fight because its effect lights have slots of their own (up to 12), rise in
  0.1 s and fall in 0.3 s, intensity up to 2.5, reach 6-24 yd (`effect_lights.h`, `lamp_selection.h`).

**Played 2026-11-13 (owner, Goldshire; `CoAGraphics.log` 11:51-11:53):** the shield lights faster and purpler, but
spells and lamps now fight for the light, most visibly in Goldshire. The log says why: 80 distinct glowing models took
a slot 165 times in about two minutes; 111 of them reach under 1 yd and 44 more 1-3 yd (peak 0.02-0.3, against about
0.9 for the shield); 6 reach over 6 yd. These are likely NPC hand glows, candles and ambient particles, since the
collector reads any additive glow on a model, not only spells. Under "spells first" each one displaces a lamp that
lights a street, and the lamp comes back when the speck goes.

**Spell slots of their own (agreed with the owner 2026-11-13; built and measured 2026-11-14, committed in `f833105`, not
installed, not played).** Design and evidence in [docs/spell-lights.md](../docs/spell-lights.md), Spell slots of their
own.
1. **Lamps keep all 8 slots.** Built. Spells and effects have a pool and a seat set of their own after the lamps, so a
   spell never displaces a lamp; "spells first" is gone. The instant seating and the 0.05 s / 0.15 s fades live in the
   spell set. The 22 generic lamp stabiliser checks pass unedited, and a Goldshire-shaped walk (24 drifting lamps, a
   shield, 80 short-lived specks) uploads the lamps of the run without spells in every frame.
2. **Ranked by the light reaching the player's character.** Built: `peak / max(a0 + a1 d + a2 d^2, 1)` at 1 yd above
   `FrameInputs.cameraFocus` (`World::s_currentWorldPos` `0x00CD7778`, the unit the camera follows). A glow just over
   the minimum size standing on the character outranks a fireball 10 yd away; a size term would change that.
3. **A minimum size.** Built: 1.5 yd of reach at `SpellLightIntensity` 1 (`kSpellLightMinReach`), whatever the slider;
   to be re-read from the next Goldshire log, which prints the reaches.
4. **`SpellLightSlots`, 0 to 8, default 4.** Built: 16 uploaded lights (light texture 64x1, shape texels from 48, one
   layout header shared by the CPU and the shaders). 0 = spell lights off; lamps are never touched. A stronger spell
   takes a full set's weakest seat on the next capture while the replaced light fades out beside it, so up to 8 spell
   lights are uploaded for 0.15 s (in the Goldshire walk at most 8 and 2.72 a frame on average, against 4 and 2.13
   with the hard cap; a challenge waits while all 8 are in use, so swaps stay one for one; with
   `kSpellLightsSeatOverFadingLights` false the set is a hard cap of `SpellLightSlots` and the newcomer waits 0.15 s).
   The performance preset of step 5 is still to pick it.
5. **Cost measured** (`vfog_harness --scene spell-light-cost`, 1080p street at night, Radeon 780M under DXVK, quality 2,
   8 lamps, harness only): each lit spell light adds to the fog pass

   | Spell lights | shield (8 yd), stacked | shield, spread | large (20 yd), stacked | large, spread |
   |---|---|---|---|---|
   | 2 | +1.13 ms | +1.42 ms | +3.38 ms | +3.48 ms |
   | 4 | +2.03 ms | +2.05 ms | +5.58 ms | +5.66 ms |
   | 8 | +4.18 ms | +2.75 ms | +9.73 ms | +8.69 ms |

   about +0.5 ms per shield-sized light and +1.2-1.7 ms per large one, 93-97% of it in the fog passes (about 90% in
   the march alone); the surface pass and its copy add 0.1-0.3 ms. Default 4 kept for now; the owner decides after
   playing.
6. **Spell lights on surfaces only.** Built as `SpellLightsInFog` (0/1, default 1): with 0 the march and composite loop
   over the lamps only (`c53.x`), the surface pass over all lights (`c53.w`). The fog image of a lamp and a spell with
   0 is the lamp's alone pixel for pixel, and the spell's pool on the ground stays (checks). The side-by-side harness
   images are `spell-lights-in-fog-0.png` and `-1.png` in the harness output. Its saving is the fog share above;
   measured in a later run of the same scene (base 10.3 ms, a slower GPU state than the table's 8.6 ms), 4 spell
   lights add 2.8-6.8 ms in the fog and 0.24-0.68 ms with 0, 8 add 3.5-11.9 ms and 0.2-1.1 ms.
7. **Cheaper fog for small lights.** Not started: a closed-form glow per spell light, Phase 4 item 3, Phase 7 item 1.

In game, after an install on the owner's word: `CoAGraphics.log` at `LogLevel=2` in Goldshire for the lamp set's
activity, spell seatings and replacements per minute (one line a minute), the too-small count and reaches, and pass
times with `SpellLightSlots` 0 and 4 and `SpellLightsInFog` 0 and 1.

## Shadows (step 6; discussed with the owner 2026-11-16, A built 2026-11-19)

The owner wants shadows that also hold in a field of grass. Costs in the options below are the guesses made before
building.

**Built (harness only; `SpellLightShadows=1`, default 0).** `vf_spell_shadows.hlsli` in the surface pass (825 slots, 20
temporaries): for the one spell with the most light at the character, 64 per-pixel steps from the surface toward the
light, then 8 spaced taps that count a blocker only with no depth edge within 6 px; 1.5 yd clear round the light; a shadowed
pixel keeps 15% of the light (the owner asked for darker after playing at 25%; 12% failed the blades-still-lit check). Checks in `tests/spell_shadow_checks.h`: a
wall keeps 31% of the lift before it; a lone blade 1 yd from the ground keeps 30% and gives it all back when swayed one
width aside; blades still take the spell's light (lift 0.048 to 0.024, above the check's floor).
- **Per-pixel reach is in pixels, not yards.** 32 steps (the plan's guess) miss a blade 1 yd away in a 768x576 view
  (1 yd is about 35 px there; more at 1080p), so the shipped trace is 64. A blade's shadow ends 64 px from it.
- **Hatch lines (owner, in game).** The spaced taps first skipped thin blockers with `ThinSurface`, which misses a
  blade's edge pixels, so far blade shadows became pairs of lines along the blade's edges (check: 237 stripe pixels
  before, 0 after the depth-edge test).
- **Cost** (1080p, 8 lamps, 4 spells, quality 2, surface pass added, median of 5 runs): DXVK 0.2-0.3 ms for a shield
  (8 yd), 0.7-0.77 ms for a large spell at 16 yd (the cap is now 17 yd, not re-timed; 0.92-1.03 ms at the old 20 yd); native about half of that.
  The sweep at 20 yd (DXVK, large spell, thicket): 0 / 16 / 32 / 64 steps cost 0.33 / 0.52 / 0.69 / 1.03 ms with 8 taps,
  0.46 / 0.63 / 0.85 / 1.13 ms with 12; a shield 0.09-0.28 ms.
- **Trace gate (2026-11-19, harness only).** The trace now skips pixels whose shadowed spell light is below 1/256
  (`Config::spellShadowFaintestLight`, no INI key), the largest gate within 2 steps of 1/1024 in every checked view;
  it saves only 0.05 ms (large spell, thicket, 0.87 to 0.82 ms over shadows off), 1/16 saves 0.32 ms but changes
  pixels by up to 12 steps. The cost is in the bright pixels; table in
  [docs/spell-lights.md](../docs/spell-lights.md).
- **Next:** the owner's eyes in game; C if grass shadows still look wrong.
- **Unit capsules (harness only, 2026-11-19).** "Just leg shadows" behind other characters (owner, in game): the
  depth holds only a body's front surface, so the trace cannot see a solid torso. Up to 8 nearby units are now tested
  as vertical capsules against the ray to the shadowed spell, ALU only; details and checks in
  [docs/spell-lights.md](../docs/spell-lights.md). Not reproduced in the harness (a drawn box body already shadows
  with the trace alone). Fed in game by `FrameInputs::shadowUnits` (harness only, 2026-11-19): a liquid-free twin of
  the water contact walk, gathered only with shadows on and a spell slotted, 48 yd, 32 units, 8 used; see
  [docs/spell-lights.md](../docs/spell-lights.md) Capsule feed. **Open:** the owner's eyes; whether the caster's own
  capsule stays out when its glow sits off the body's axis.
- **Grass shadow map, step 1 (harness only, 2026-11-19; `Config::spellGrassShadowMap`, no INI key).**
  `spell_grass_shadow.cpp` draws caster triangles (a test export in step 1) into a paraboloid map of the lower
  hemisphere centred on the shadowed spell (R32F distance / reach, own D24X8, 1024 default; cleared on a frame's first
  `Begin`, `End` restores target, depth, viewport, states, shaders and two constant registers). The surface pass reads
  it at s9 (`c107` light in view space, `c108` 1/reach, 0.09 yd bias, texel) with 4 point taps and multiplies the
  trace by it; s9 is rebound to the noise volume after the draw. Checks (DXVK): a lone blade with 0 steps keeps 18% of
  the lift and gives all back swayed; a blade 3 yd out (97 px, missed by the 64-step trace) keeps 18%; a 20 degree
  slope 2 yd below a blade keeps 17% where flat ground's shadow ends at 1.45 yd; no stripes, blades still lit, no
  shadow on the far side of the light, empty map byte-identical, wall unchanged. Cost (`--scene spell-shadow-cost`,
  median of 5, DXVK, large spell, thicket): trace64 1.77 ms surface pass; map+8 at 1024 1.26 + 0.09 ms map (76% of the
  pass, 50% of the cost added over shadows off), at 512 1.25 + 0.03 ms; a 0.25 yd patch of 19k caster vertices costs
  0.30 ms at 1024, 0.05 ms at 512. Extra `Begin`/`End` pairs between scene draws: 0.018 ms each (DXVK), 0.004 ms
  (native). In game the map would lag a frame. Step 2 (hooking the client's grass draws) is not built.

- **A. Pixel-exact depth march (build first).** After Bend Studio's screen-space shadows (Days Gone, SIGGRAPH 2023,
  source Apache-2.0: <https://www.bendstudio.com/blog/inside-bend-screen-space-shadows/>): test every pixel on the
  line toward the light, so no blade is skipped and its shadow sways with it (the depth already holds the swayed
  grass). Bend shares samples between pixels in a compute shader; ps_3_0 has to march per pixel: every pixel for the
  last 24-32, then spaced taps to the light. In `vf_surface_lights.hlsl` (593 slots, 11 temporaries today), the
  strongest spell light at each pixel only, a shadowed pixel keeping about 30% of the light, a setting
  `SpellLightShadows`. Guess +0.5-1.5 ms with a pool over much of the screen. From Lumenveil's `vf_lamp_shadow.hlsli`:
  the clear radius round the light, the caster's body left out, start offset, bias and thickness by view Z. Our own
  trace to copy from is `ScreenSpaceSunVisibility` (`vf_sun_shadows.hlsli`). In view only; thickness is guessed.
- **Sparse trace (the comparison, and the fallback).** About 8 taps, dense near the surface, guess +0.2-0.5 ms. A
  blade blocks only where a tap lands on it, so grass shadows flicker as it sways; thin surfaces would have to be left
  out as blockers, so no grass shadows. Still stops a spell behind a visible wall lighting the ground in front.
- **B. Top-down caster map from the client's own renderer (later; large, can crash the client).** Spell lights sit
  low (the owner's observation), so ground shadows are nearly a top-down problem: one straight-down map of the casters
  around the player, cut a few yards above the ground so canopies do not count, marched as a height field, would
  shadow every near spell light, casters outside the view too. `CShadowQuery::RenderCallback` `0x7BBC50` (wowdecomp
  `ShadowQuery.cpp`) draws WMO groups and M2 batches, units too, into the target it is given with the projection
  `data.m_matrices[band]`, the eye 2000 yd back along `CShadowCache::s_sunDir`: orthographic along one global
  direction, no grass, no terrain ([docs/engine-lights-shadows.md](../docs/engine-lights-shadows.md)). Needs a
  hand-built `CShadowCacheQueryData`, targets of our own, the global direction overridden for the call, the gather
  (`GatherShadowCasters` `0x7BB9D0`, a walk over every entity and map object) paid a second time each frame, and the
  spell's own caster left out. Read in the decomp only: no bytes verified, not checked at client shadow quality 0.
- **C. Grass shadow copies (the owner's idea; only if A leaves grass wrong).** Re-issue a chunk's grass draw as the
  density copies do, each blade laid flat away from the light; it sways with its blade for free. Open: grass draws
  before the surface pass, so the copy darkens the scene directly (wrong by day) or writes a mask the pass reads;
  slopes; a capped or fixed length (blades as tall as the light); one light only.
- **Not pursued.** One direction for all shadows (they must point away from the light, whose position we have); cube
  shadow maps (five or six caster redraws a light); reading the client's shadow maps as depth (with PCF they are
  D24X8, compare-only under DXVK: `DetermineShadowState`, `d3d9_common_texture.cpp`).
- **DXVK.** A and the sparse trace read raw depth from INTZ, which that function excludes from compare sampling; the
  surface pass relies on it already.

Open from the review of this work: hue wash at high `SpellSurfaceLights`; a few weak harness checks;
`vfog_harness --filter spell` fails "a spell light lights the ground ... exactly as before" on HEAD too (filter order;
the full run passes).
