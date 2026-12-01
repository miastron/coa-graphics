# Spell lights

**Spell lights on surfaces** ([Phase 3](../plans/spell-lights.md), owner's request of 2026-11-10: a purple shield lit
Lumenveil's ground and grass as a wide purple pool at night, ours left them dark green). Lamps keep the path above
unchanged (owner's decision: spells only). Each light slot has a fourth texel in the light texture (texel 48 + slot,
after the sixteen lights' three; 24 + slot before spells had slots of their own):
`x` marks a spell, `y` carries its half-light distance. A spell's light on a surface is
`colour · strength · (1 - d²/R²)² / (1 + d/h) · facing`, with `R` the light's sphere (19.4 yd for the logged shield,
whose attenuation 1, 0, 0.1575 puts 1/64 at 20 yd) and `h = R/4`; at 6 yd it keeps about half of its light at 2 yd,
where the march's `1/(1 + 0.1575 d²)` keeps a quarter, and it ends at its sphere without the sphere-edge fade. A spell's
strength was `6 · SpellSurfaceLights` (12 since, see below) times the surface gain above (0.42 at that night, so
1.26 at the owner's 0.5, against 0.21 before). The albedo it falls on kept half its chroma (none since, see below),
`lerp(luma, albedo, 0.5)`, blended per channel by the spells' share of the light, so purple on green grass reflects
purple. Thin surfaces take a spell's light at a
facing of at least `0.6 · thin`, where `thin` is how far the depth 6 pixels to both sides, across or down, lies behind
the pixel, over 3% of its depth (grass blades, whose faces turn away from the light, are lit through); it is read only
when a spell is uploaded (`c103.w`). The surface reach of a spell is where `peak · strength` times that falloff falls
under the faintness limit below (bisection), so its rectangle holds every pixel it lights. The ideas (a gentler
falloff, half the chroma, a facing floor of 0.6 on thin surfaces) come from reading Lumenveil's `vf_lamp_surfaces.hlsl`
(`1/(0.7 s + 0.03 s²)` with `s² = d² + 0.5²`); its code is not taken. Neither wowdecomp nor DXVK's source was needed:
no client address, and nothing a driver decides (the harness ran under DXVK). The shader uses 11 temporaries and about
593 instruction slots (477 before).

Harness `--scene` default, `CheckThePurpleShieldLightsTheNightGround` (DXVK): the logged shield (uploaded 0.4770 0.2832
0.9403, reach 19.4 yd) 2.25 yd above ground, the camera 13.8 yd away, night ambient `FF183656`, direct `FF3C2C44`,
the owner's `SpellSurfaceLights=0.5`, `SpellLightIntensity=1`, `DecodeLightColours=1`; ground painted as albedo times
that night's light. Lift in 8-bit steps (R G B) at 1, 3, 6 and 10 yd from the point under the light:

| | 1 yd | 3 yd | 6 yd | 10 yd |
|---|---|---|---|---|
| dark grass, before | 7 5 5 | 3 3 3 | 1 1 1 | 0 0 0 |
| dark grass, after | 34 25 37 | 25 17 28 | 15 9 18 | 7 4 8 |
| pale ground, before | 14 8 13 | 7 4 7 | 2 1 2 | 1 0 1 |
| pale ground, after | 56 39 59 | 42 27 44 | 25 15 26 | 11 6 12 |

Grass blades between the camera and the spell, faces turned away: mean lift 0.1 0.2 0.2 before, 20 14 22 after. Step
by step on dark grass at 1 yd and 6 yd: the falloff alone 8 7 7 and 3 2 2; with the chroma 10 6 12 and 4 2 4; the
facing floor changes only the blades (0.8 0.3 0.7 to 6.8 3.0 6.2); the gain of 6 gives the table. The pale ground
under the light stays below 0.5 in linear light (the brightest surface the pass assumes). A lamp's frame is pixel for
pixel the one before the change (the harness's lamp images compared across both builds), and a lamp's ground beyond a
spell's reach is the same with the spell beside it (check). Not seen in game.

**Spell lights keep their slot** (owner's report of 2026-11-12 after playing the build above: a purple shield on their
own character "keeps turning off and on as I move around", the lit ground and grass around it going dark and back; it
still came on late after the cast; its purple on the ground was very slight). Cause, read from the code and reproduced
by the harness: a light's priority is its light at the camera, so the shield 14.7 yd away (uploaded 0.2177 0.1292
0.429, attenuation 1, 0, 0.1575, reach 13 yd) ranked like an Elwynn lamp (1.5 0.4026 0.04349, attenuation 0, 0.7,
0.03, reach 46.1 yd) 53 yd away. With the eight slots full of nearer lamps the shield was the weakest slot; a lamp
drifting closer beat 1.5 times its priority for three captures and evicted it, and with 24 lamps in view it fell out
of the candidate pool altogether, then came back when the lamps moved on. A new shield had to beat 1.5 times the
weakest lamp for three captures, which a faint one never did, then waited out the lamp's fade. Change: spells rank
before world lights in the candidate pool and in the stabiliser (see the [stabiliser](lights.md)); lamps among
themselves rank and swap exactly as before, and every earlier stabiliser check passes unchanged. Not changed: a spell's
priority among spells, the 0.05 s fade-in and 0.15 s fade-out, the 1/64 cutoff (a spell is rejected only below a peak of
1/64, not at the 0.22 the review suggested), and the lead's shrinking of a running spell's reach. Harness (DXVK), with
the logged numbers at 30 fps: the shield among 24 lamps drifting closer at 3 yd/s for 5 s kept its slot at full strength
150 of 150 frames and stayed in the pool every frame (32 frames and 123 before); a shield appearing over eight nearer
lamps reached half strength 0.033 s after its first capture at 30 and at 60 fps (never within 3 s before); the strong
spell of the earlier check 0.050 s (0.250 s before). A review of that first build found two faults, now checked:
a lamp heir whose freed slot a spell took stayed dark for the spell's whole life (it shines after 64 frames now,
while the spell still shines), and a spell captured once blanked the weakest lamp for 63 frames without ever showing
(0 now). Nine spells over eight lamps take all eight slots, the faintest waits, and the lamps are back at full
strength 69 frames after the spells leave. (Spells no longer take lamp slots since: see Spell slots of their own.)
LogLevel=2 now writes spell transitions, rate limited: the
collector's first seen and lost models with strength, extent, reach and lead every 0.25 s per model (frame = publish
count); the reason a spell candidate is rejected when it changes; the stabiliser's added, slotted (and the lamp that
gave up its slot), shining, absent, captured again, evicted, removed and forgotten (frame = capture count). Neither
wowdecomp nor DXVK was needed: no client address and nothing a driver decides.

Purple strength: the albedo under a spell now keeps none of its chroma (`kSpellAlbedoChroma` 0, was 0.5), so a spell
reflects its own hue at the surface's brightness instead of greying on green grass, and the spell gain is 12 (was 6).
Harness `CheckTheLoggedShieldShowsPurpleOnGrassAndPaleGround` (DXVK), the logged night (ambient `FF243A46`, direct
`FF182E42`) and the logged shield 2.25 yd above ground, 8-bit R G B on screen at 1, 3, 6 and 10 yd:

| | 1 yd | 3 yd | 6 yd | 10 yd |
|---|---|---|---|---|
| dark grass, before | 35 41 44 | 28 36 36 | 20 32 28 | 14 29 22 |
| dark grass, after | 49 47 65 | 39 40 53 | 26 34 37 | 16 30 24 |
| pale ground, before | 64 63 89 | 51 55 76 | 38 48 62 | 29 45 53 |
| pale ground, after | 82 75 111 | 66 64 93 | 46 52 71 | 30 45 55 |

The pale ground under the light stays below 0.5 in linear light (check), and a lamp's ground beside the spell is
unchanged (check). On the earlier check's stronger shield the dark grass lift at 1 yd is 52 35 62 steps (34 25 37
before). Not seen in game.

**Spell slots of their own** (agreed with the owner 2026-11-13 after the Goldshire log, where 80 glowing models took a
lamp's slot 165 times in two minutes under "spells first"). Lamps keep all eight slots and the stabiliser they had
before spells existed; spells get up to eight more after them, `SpellLightSlots` (0..8, default 4).

- Layout. `shaders/vf_local_light_layout.h`, `#define` lines included by `vf_local_light_data.hlsli` and
  `src/engine_lights.h`, fixes 8 lamps and 8 spells, 16 uploaded lights: the light texture (`A32B32G32R32F`, sampler 8)
  grows from 32x1 to 64x1, three texels per light and then one shape texel per light from texel 48. Lamps come first in
  the upload and spells after them, so no shader needs a split index. Every light loop is a dynamic `rep` over
  `defi 255` with `break_ge` against the count (`build/shaders/ps_surface_lights.asm`, `ps_lit_march_high.asm`,
  `ps_lit_composite_high.asm`), so sixteen lights add no instruction slot, register or temporary. DXVK reports 32768
  ps_3_0 slots and no bound on executed instructions (`..\DXVK\src\d3d9\d3d9_adapter.cpp`); native limits not checked.
  A spell in the last of the sixteen slots, behind black lights, lights the fog and the ground exactly as alone in the
  first (check).
- Collector. Two pools: the lamps' 24, ranked from the camera, and their top eight, exactly as before; the spells' 16,
  ranked by the light reaching the character, `peak / max(a0 + a1 d + a2 d², 1)` at 1 yd above
  `FrameInputs.cameraFocus` (`engine::SpellLightRank`, the lamps' priority function at another point; unclipped, so
  the order stays strict beyond a light's reach). The focus is `World::s_currentWorldPos` `0x00CD7778` (Camera focus,
  under the engine addresses below): the unit the camera follows, the camera position during model cameras or when
  the two stores differ. wowdecomp agrees (`CGWorldFrame::UpdateDayNight` `0x004F8410`, `World::PrepareAreaOfInterest`
  `0x00780860`, `WorldFrame.cpp`, `World.cpp`); no new client address. A glow whose reach at `SpellLightIntensity` 1
  is under 1.5 yd (`kSpellLightMinReach`) gets the verdict too small, whatever the slider; the value comes from the
  Goldshire log and is to be re-read from the next one, which prints both reaches. Taken literally, a glow just over
  that size on the character outranks a fireball 10 yd away.
- Stabiliser. `LocalLightStabiliser` runs two sets of the same seat machinery (`LightSeatSet`, see
  [Spell seats](lights.md)). The lamp set has the lamps' values and the hold on a damaged table walk; the 22 generic
  lamp checks pass unedited. The spell set has `SpellLightSlots` seats, fades of 0.05 s in and 0.15 s out, 150 yd/s and
  one capture to win a swap. A spell 1.5 times stronger than the weakest seated one takes that seat on the next capture
  while the replaced light fades out beside it in a spare spell slot (`kSpellLightsSeatOverFadingLights`;
  `LocalLightStabiliser(false)` makes `SpellLightSlots` a hard cap, and then the newcomer waits the 0.15 s, as it does
  with all eight seats full). Lowering `SpellLightSlots` at run time fades the weakest spells out. At LogLevel=2 each
  spell's seat events are logged beside the lamps', and a line a minute counts the spell seatings, replacements and
  fade-outs.
- Fog switch. `SpellLightsInFog=0` keeps spells out of the march and the composite: `c53.x` is now the count the fog
  passes loop to (the lamps, plus the spells with the switch on) and `c53.w`, unused before, the count the surface pass
  loops to. The fog's reach limit (`c53.y`), the choice of the lit march, the lighting history and the stock-fog fit
  for see-through models count only the fog's lights; the surface pass keeps its reach over all of them.
- Harness (DXVK; harness checks, not the game): a spell in a free seat is uploaded at its first capture with weights
  0, 0.26, 0.74 in its first three frames at 60 fps, still 0.26 at 0.1 s after it leaves and gone 9 frames after its
  last capture; a spell missing one capture keeps 0.97 of its strength and is back at 1 the next; nine spells over four
  seats upload the four with most light at the character in 120 of 120 frames, without a swap. With four seats full,
  a spell four times stronger is uploaded on the next capture and at half strength two frames later, the replaced one
  is gone 10 frames after the newcomer appeared and does not come back, five spells are uploaded meanwhile and four
  after; with the hard cap, or eight seats, the newcomer is uploaded in the capture the replaced one goes. In the
  Goldshire-shaped walk (24 drifting lamps, a shield on the character, 80 specks of 0.2 to 3 yd living four captures
  each, 5 s at 30 fps) the lamps equal the lamp-only run in 151 of 151 frames with the same admissions and evictions;
  the shield shines every frame; the specks make 36 seatings and 20 replacements, and spell lights uploaded peak at
  eight and average 2.72 a frame (four and 2.13 with the hard cap). A new spell twice as strong every frame for 12
  frames swaps one for one: four spells lit or rising in every frame, because a challenge waits while all eight spell
  lights are in use and its replacement could not be seated (check). After a lower `SpellLightSlots` with the hard
  cap, the strongest seated spells are the ones uploaded (check). With `SpellLightsInFog=0` the fog of a lamp and the
  owner's purple spell is the lamp's alone pixel for pixel (138821 pixels change with 1), and the ground 1 yd beyond
  the spell is still lifted 80 steps (`spell-lights-in-fog-0.png` and `-1.png` in the harness output).
- Cost (`vfog_harness --scene spell-light-cost`: the derived street at 1920x1080 under the logged night light, the
  character 14.7 yd ahead, spells of peak 0.9 stacked around it or spread 15-40 yd out; Radeon 780M under DXVK, quality
  2, the eight Elwynn lamps lit), fog pass time added:

  | Spell lights | shield (8 yd), stacked | shield, spread | large (20 yd), stacked | large, spread |
  |---|---|---|---|---|
  | 2 | +1.13 ms | +1.42 ms | +3.38 ms | +3.48 ms |
  | 4 | +2.03 ms | +2.05 ms | +5.58 ms | +5.66 ms |
  | 8 | +4.18 ms | +2.75 ms | +9.73 ms | +8.69 ms |

  About 0.5 ms per shield-sized light and 1.2-1.7 ms per large one, 93-97% of it in the fog passes (about 90% in the
  march alone), 0.1-0.3 ms in the surface pass and its copy. That table was measured before the seat set and the fog
  switch. A later run of the same scene with the switch (base fog pass 10.3 ms against 8.6 ms, so a slower GPU state;
  compare within the run): four spell lights add 2.8-6.8 ms in the fog and 0.24-0.68 ms with `SpellLightsInFog=0`,
  eight add 3.5-11.9 ms and 0.2-1.1 ms. A harness scene, not the game; nothing here was played.

**Anchor and dim-glow onset** (owner's play of 2026-11-19: the shield's light sat at the top of the bubble, spells
lit late, some never). Two CPU changes; no setting, shader, ranking, seat or reach constant changed.

- Anchor. A spell light sits at its model's authored bounds centre, carried to the world as the client's
  `CM2Model::GetCurrentBoundingSphere` (`0x0082C2C0`, `M2Model.cpp`) does for models with particles; a moving glow
  still leads by one frame's travel, and the extent still comes from the union of the glows' bounds (which
  `BuildParticleVertices` `0x0097E580` fills with sprite corners, hence the skew). Bytes of the 12340 image
  (`0x0082C2C0`–`0x0082C3D7`, guarded in `kSpellLightCode`): `mov eax,[ebx+2C]; mov eax,[eax+150]` (model shared
  `0x2C`, its data `0x150`); `cmp [ebx+48],0` (attach parent); attached: `[ebx+28]+0C4` (scene inverse view) and
  `lea [ebx+0F4]`, multiplied by `0x004C1F00` as `F4 · inverse view`; otherwise `lea [ebx+0B4]` (world transform);
  `[data+150]+0A0` the box, `fld [eax]; fadd [eax+0C]` and so on, so minimum at `+0`, maximum at `+0C`; `0x004C21B0`
  takes the centre through the matrix. wowdecomp agrees on every offset. A centre that is unreadable, zero-sized or
  more than 5 yd outside the union bounds keeps the union centre. Every one of the 1327 particle spell models in the
  client's archives (`tools/scan_spell_models.py`) has a non-zero box; shield `_State_Base` models centre 0.8 to
  1.3 yd above their origin. Which model the logged shield is was not known; LogLevel=2 now names it.
- Onset. The colour times tint times `SpellLightIntensity` is gamma-decoded as before, and then, in linear light,
  multiplied by `min(strength, 1) · power(extent)` (`LocalPointLight::linearWeight`, 1 for lamps); before, the
  weight went through the decode too, so a power of 0.5 counted 0.22. The logged shield's first frame (strength 2.51,
  extent 0.02 yd) reaches 2.01 yd at intensity 1 (1.30 before, under the 1.5 yd minimum); a dim glow of strength 0.18
  and 1.66 yd 2.13 yd (0); a settled spell uploads the same colour; a speck of 0.1 and 0.2 yd is still too small. The dim glow half a yard above
  pale ground at night (`spell-dim-glow-night.png`, DXVK) lifts the ground under it 15 15 10 steps (none before). The
  Goldshire-shaped walk builds its lights directly (weight 1), so its seatings do not change. Harness only, not played.
- LogLevel=2: `spell model X: <file>, anchor authored|union, attached 0|1` at first sight; the placement line adds the
  authored centre; a candidate line (colour, tint, weight, peak and reach at intensity 1, verdict) at first sight and
  at each change of verdict; `onset T s after first sight` when a model is first selected.

**Size, seats and tints** (owner's play of 2026-11-19 at `SpellLightIntensity=0.41`: Frostfire Bolt small and late,
Blizzard's caster light gone mid-cast, a purple light on blue spells). Three CPU changes; no setting or shader.

- Size counted once. Reach `min(3 + 4.62 e, 17)` yd, `e` the box half-diagonal: a glowing sphere's
  `1/(1 + 63 d^2/R^2)` matches its far field when `R` is about `sqrt(63)`, 8 radii, and `e` is `sqrt(3)` radii. The
  linear weight is `min(strength, 1)`; the size power (0.5 for a point, 1 from 3 yd) counted size a second time and is
  gone. At 0.41 the logged Frostfire Bolt (2.64 yd, strength 0.916) reaches 4.02 yd (2.78 before); the settled shield
  (6.7 yd) and a Frostbolt (4.7 yd) upload the same colour and reach within 1e-4.
- An absent seat holder frees its seat. The log at 15:37:19.576: four caster glows held the four seats, the Frostfire
  ranked 0.012 against the weakest 0.0165 (under the 1.5 margin). A holder went absent at 19.725, but
  `ChallengeWeakestSlot` waits while `vacating > waitingHeirs` and `FillFreeSlots` counts a slotted light that is not
  `leaving` as seated, so the seat opened only when its 0.15 s fade ended (19.860). Now, with
  `kSpellLightsSeatOverFadingLights`, a seated spell absent past its brief miss (3 captures) is `leaving` and fades in a
  spare slot; a waiting spell is lit 4 captures after the holder's last (11 before). Lamps are untouched (their set
  has no spare slots). The Goldshire-shaped walk: 41 seatings (36), 20 replacements (20), 2.82 spells on average
  (2.72), at most 8 (8).
- Tints follow re-created textures. The cache was keyed on the `IDirect3DTexture9` pointer and overwritten only when
  its 256-entry ring wrapped. The client frees device textures in `CGxDeviceD3d::TexDestroy` (`0x006A2BB0`, `Release`
  of `m_apiSpecificData`) and creates them through `m_d3dDevice->CreateTexture` in `ITexCreate` (`0x006A2C00`, from
  `ITexMarkAsUpdated` `0x006A3070` and the render-target paths; wowdecomp), so a new texture at a freed one's address
  kept the old tint: 0.74 0.11 1.00 (`SPELLS\GradientCrescentPurple.blp`) appeared 505 times, first on
  `ice_lance_impact`. `RememberDeviceTexture` (called from the wrapper's `CreateTexture`) now bumps a creation stamp in
  a 4096-slot table hashed by address; a cached tint whose stamp differs is read again (a collision only costs a
  read). No `AddRef`. Textures are created and tinted on the render thread (the Gx device calls).
- LogLevel=2: `absent past its brief miss: seat freed, fading in a spare slot`; `waiting for a seat: K seated, rank r,
  weakest w` once per wait; `texture X: tint r g b (fmt F WxH)`; `texture X: read again, the client created a texture
  at its address (was r g b)`. Harness only, not played.

**Shadow trace gate** (2026-11-19, harness only). The spell-shadow trace runs only where the shadowed spell's light is
above `Config::spellShadowFaintestLight` (1/256, no INI key, `c106.z`); fainter pixels keep the full light, and the
light itself still ends at 1/1024. Checks (DXVK): with the gate above every light, shadows on and off are
byte-identical; at 1/256 the wall, blade, thicket and grazing thicket views stay within 2 steps of 1/1024. Surface pass
910 slots, 22 temporaries, unchanged. Sweep (`--scene spell-shadow-cost`, median of 5, DXVK, Balanced; ms added over
shadows off, large spell at 17 yd; most step difference against 1/1024 in the thicket and grazing views):

| Gate | street | thicket | dense | shield (thicket) | most steps | pixels past 2 |
|---|---|---|---|---|---|---|
| 1/1024 | 0.83 | 0.87 | 0.84 | 0.24 | 0 | 0 |
| 1/256 | 0.78 | 0.82 | 0.80 | 0.21 | 2 | 0 |
| 1/128 | 0.72 | 0.79 | 0.76 | 0.20 | 3 | 99-155 |
| 1/64 | 0.64 | 0.72 | 0.69 | 0.18 | 5 | 784-1660 |
| 1/32 | 0.55 | 0.66 | 0.61 | 0.16 | 7 | 2333-5615 |
| 1/16 | 0.43 | 0.55 | 0.51 | 0.12 | 12 | 5467-15995 |

The faint rim is a small share of the cost: an invisible gate saves 0.05 ms, and halving the cost needs 1/16, which is
visible.

**Unit capsule shadows** (2026-11-19, harness only). The depth holds only a model's front surface and the trace counts
a blocker only within about 0.25 yd (or a step span) behind it, so it cannot represent a solid body. The surface pass
now also tests the ray from each pixel to the shadowed spell against up to 8 vertical capsules (`CapsulesLit` in
`vf_spell_shadows.hlsli`, view-space bottom and radius plus length at `c109`-`c124`, count in `c106.w`;
`spell_shadow_units.cpp`): from the unit's feet, `WaterContact` radius and height (a mount included), the radius capped
at half the height; the units nearest the light within its reach, any capsule holding or touching the light (the
caster) left out. A blocked ray gives lit 0 like the trace, which still runs for walls and grass. A capsule ignores
pixels within 1.5 radii of its axis: a model sticks out of its capsule and would otherwise shade its own lit faces (49
steps on a box body's edges before, 0 after). Physics: a light at waist height (1.2 yd) cannot put the head's shadow
on the ground; a unit taller than the light throws a body-wide wedge from its feet, widening away from the light, not a
silhouette. Checks: a person capsule (0.4 by 2 yd, 2 yd out) keeps at most 18% of the lift 3 and 6 yd behind it and all
of it one width past the shadow's edge; a boss (1.2 by 5 yd, 3 yd out) 16% and all; caster, out-of-reach and
zero-height capsules byte-identical; with none, the 62 earlier spell-shadow images are byte-identical. Not reproduced:
a 0.6 yd thick box body drawn into the depth already keeps 14-17% of the lift 7 and 9 yd behind it with the trace
alone. Surface pass 1019 slots (910 before), 22 temporaries. Cost: within run-to-run noise (DXVK, Balanced, median of 5,
1080p, ms of the surface pass; 0 / 4 / 8 capsules in a ring 2.5-6 yd round the character):

| Ground | shield | large |
|---|---|---|
| street | 1.20 / 1.21 / 1.21 | 1.88 / 1.90 / 1.86 |
| thicket | 1.26 / 1.24 / 1.23 | 1.94 / 1.98 / 1.94 |
| dense | 1.34 / 1.28 / 1.32 | 1.95 / 1.97 / 1.98 |

**Capsule feed** (2026-11-19, harness only). `FrameInputs::shadowUnits` holds the units, filled at the fog's input
read in `hooks.cpp` only with `SpellLightShadows=1` and a spell among the slotted lights, at most once a frame (CPU span
`spell shadow units` in the log's timer line). `engine::CaptureShadowUnits` walks the visible object list as the water
contacts do (same list, `IsUnit` test, guard bytes `kWaterContactLayout` and SEH wrapper) but without the liquid
filter: units and players within 48 yd of the camera focus, nearest 32, a passenger at its world entity's position;
radius and height must be finite, above 0 and at most 20 yd. The surface pass uses the 8 nearest the shadowed light.
Offsets: `CMovement_C::m_collisionRadius` `+0xC8` and `m_collisionHeight` `+0xCC` (`Movement.h`) in the unit's
embedded `m_movementData` at `+0x788` (`Unit_C.h`), so unit `+0x850` and `+0x854`; set by
`CMovement_C::SetCollisionBox` `0x006E9570` (radius `width × scale × 0.5`, height `scale × height`), whose stores
`0x006E95AF` and `0x006E95CE` are guarded. A capsule comes from the collision box, not the model, so a shadow can be
narrower or shorter than the body. The caster is left out only when the light lies in or on its capsule; the unit a
spell model is attached to is not known without new reads, so a capsule whose axis is horizontally within the
trace's clear radius of the light (`kSpellShadowClearYards`, 1.5 yd) is skipped too: a hand glow or a light running
ahead of the body casts no caster shadow, and other characters standing that close to the light cast none either
(check: a person 1 yd from a light 1.2 yd up, byte-identical to none). Checks: a person gathered through the
world-done hook keeps 18% of the lift behind it; no gather (and an unchanged image) with shadows off or no spell
light; one gather with two input reads in a frame; the walk keeps dry units and players and drops implausible sizes;
the 68 earlier spell-shadow images are byte-identical. Not played.
