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
  most 20): half gone at an eighth of the reach. Lumenveil's `1/(0.7 s + 0.03 s^2)`, `s^2 = d^2 + near^2`, to a reach of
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
6. Shadows from the depth trace (6.2 item 2). Not started.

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

Open from the review of this work: hue wash at high `SpellSurfaceLights`; a few weak harness checks;
`vfog_harness --filter spell` fails "a spell light lights the ground ... exactly as before" on HEAD too (filter order;
the full run passes).
