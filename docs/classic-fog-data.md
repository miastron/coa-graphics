# Classic fog data

`tools/convert_classic_fog.py` converts the WoW Forever fog and lighting kit (build 1.60.1.70009, a folder or its zip:
the decoded `LightData`, `LightDataGlobalVolumeFog`, `LightParams` and `ZoneLightPoint` tables and the colour-grading
LUTs, checked against the kit's `SHA256SUMS`) into `data/fogdata.bin`. The kit has no decrypted `Light` and `ZoneLight`,
so lights and zone lights are carried byte for byte from a previous `fogdata.bin` (the shipped file keeps those of
`9bf495a`, from 69876), or read from the Classic client's `Light.csv` and `ZoneLight.csv` exports. It checks that the
fog table's layout hash is still `24290E20`, which keeps the column numbers valid:

```powershell
python tools/convert_classic_fog.py <kit folder or zip> --placements data/fogdata.bin data/fogdata.bin
```

The converter keeps the fog rows the Classic client selects (flag bit 3) at their layer index (0–2). At run time the DLL
blends the Classic lights around the camera:

- spheres at full weight inside the falloff start, falling linearly to the falloff end;
- otherwise the zone light whose outline holds the camera (fading in over 100 yd, innermost outline on top);
- otherwise the map's global light.

Each light uses the condition slot the client uses for its stock lighting: the slot a screen effect forces (the ghost
effect forces slot 4, death), otherwise clear weather (slot 0) blended toward storm (slot 2) by the client's storm
weight. The two time keys around the current time are interpolated, and layers are paired by their Classic layer index.
Storm light params without fog keys (31 lights, among them light 42 in the Eastern Plaguelands) keep the clear layers
through the storm instead of fading the fog out with the rain.

Then the Classic transforms apply: density ×0.01; heights relative to the player when flag bit 1 is set; shadow colour
and density for flag bit 0 while the light is below the horizon; `1 + strength·((d − start)/range)^exponent` over the
`MaxDistance` fog range; and scatter intensities up to 50 in linear light. The sun scattering is scaled by the client's
direct-light luminance over Classic's, capped at 1. That keeps the fog consistent with the older client's darker
lighting. It is a compatibility calibration, not a reproduction of the modern renderer.

Classic data applies on maps where any Classic light has fog, wherever Classic lights hold at least half of the blend
weight. A light without fog in the active slot counts with zero density, so the fog thins smoothly into it and the
distance fog hides the far clip there. Other maps use the derived layers.

Classic never had Outland (map 530), Northrend (map 571) or the Burning Crusade and Wrath dungeons, so the kit holds
no fog for them. `tools/convert_client_lights.py` (ported from Raz0r1337/coa-vfog `st0ny-dev`) adds them to
`fogdata.bin` from the 3.3.5 client's `Light`, `LightIntBand`, `LightFloatBand`, `LightParams` and `LightSkybox`
tables (a `DBFilesClient` folder or zip):

```powershell
python tools/convert_client_lights.py data/fogdata.bin <DBFilesClient folder or zip> data/fogdata.bin
```

The tables sit inside the client's MPQ archives. `python tools/extract_client_tables.py <client folder> <output folder>`
writes them to a folder, each from the archive the client reads it from, and names the other archives that hold a
copy (`--tables` takes other `DBFilesClient` names). The order is read from wowdecomp, not from a run of the client:
`PatchFiles` (`0x405AB0`) lists `Data\patch-?.MPQ` and `Data\<locale>\patch-<locale>-?.MPQ`, sorts the paths in falling
order without regard to case (`0x401200`), then appends `Data\patch.MPQ` and `Data\<locale>\patch-<locale>.MPQ`;
`OpenArchives` (`0x405DD0`) opens that list from its end with priorities rising from 64 and skips a file that does not
open. So `patch-Z` outranks `patch-A`, every `Data\patch-?` outranks the locale's numbered patches, and those outrank
`patch.MPQ`, then `patch-<locale>.MPQ`. The base archives take 63 downwards in the order of `s_archives` (`0xAB6168`);
that the higher number wins is inferred from the patches standing above them. The reader takes archives of format 0
and 1, encrypted files, and zlib and bzip2 sectors; it refuses PKWARE-imploded and incremental patch files by name.
Run on 2026-11-11 on the owner's client, first with the stock 3.3.5a archives and four of Project Reforged's
(`patch-D`, `-E`, `-N`, `-P`): light 5000, 86 yd from the camera of a logged Elwynn frame and inside its 612 yd inner
falloff, gave direct `FF8E3B` and ambient `68829A` at that frame's time of day and `40556A` and `132737` at midnight,
where the log has `FE8E3A`, `68829A`, `40546A` and `122636`. With all of Reforged's archives in `Data` (30 archives
read, none unreadable): `Light` (827 records), `LightFloatBand` (5190), `LightParams` (865) and `LightSkybox` (164)
from `patch-E`, `LightIntBand` (15568) from `patch-N`, `Map` (135) from `patch-enUS-3`, `AreaTable` (2359) from
`patch-S`. Light 5000 then uses params 2014 and gives direct `A6825F` and ambient `7A93AB` by day and `182E42` and
`243A47` at midnight, so the complete set lights Elwynn differently from the partial one the log was written under;
the log of the next game session with the complete set is the check. `Data\patch-Y.mpq` is a saved web page, which
the client skips.

`python tools/make_transfer_contexts.py <DBFilesClient folder> tests/transfer_contexts.csv` writes the sky light of
eight places at four hours in clear weather and in a storm from those tables: direct, ambient, fog and sun colour, the
fog distances, and the direction to the sun or moon. It blends as wowdecomp reads the client, not as a run of it:
`DayNight::SetColors` starts from the map's light at the origin (`LightLoad` keeps the last such record of the map,
light 1 where a map has none), each light's clear params mixed with its storm params (the third of the record's
eight) by the storm blend; `DoAreaLights` then mixes in every placed light whose outer falloff reaches the camera,
the farthest first, with weight 1 inside the inner falloff falling to 0 at the outer (`BlendAreaLight`, `0x7EE5D0`).
Bands 0, 1, 7 and 9 of `LightIntBand` (record `18 * params - 17 + band`) are the direct, ambient, fog and sun colours,
band 0 of `LightFloatBand` the fog distance in 1/36 yd and band 1 the share of it where the fog starts
(`LoadLightingBands`, `0x7EBFF0`); the band time is the day fraction times 2880, less a half, rounded. The sun's angle
from the zenith runs from 1.7453 at 0.2292 of the day through 0.0873 at noon to 1.7453 at 0.8958, the moon's from
0.6109 at midnight to 1.7453 at 0.1667 and from 0.9167 back, both at azimuth 0.7854 (`SetPlanets`, `0x7EECC0`); the
moon lights outside the day window 0.2014 to 0.9236 (the floats at `0xA41CA4` and `0xA41CA0`, read from the image).
Northrend takes a zone's light another way: eleven outlines are written into the client (`s_zones`, `0xADEF58`, with
lights 914, 825, 959, 862, 1847, 1703, 1796, 1777, 1792, 1589 and 1740; `FindAndAddZoneLight`, `0x77EED0`), and a
camera more than 50 yd inside one takes that light whole before the placed lights. Tested against the decomp's
outline strings, Valiance Keep lies 1883 yd inside the outline of light 914 and K3 243 yd inside that of light 1777,
so the two Northrend places name those lights; the outlines themselves are not in the tool. Not modelled: the merge
rule for placed lights closer than the client's merge distance, light overrides, liquids and interiors. Against the
owner's log of 2026-11-11 (Elwynn, the complete Reforged set) the tool gives direct `A06A3F`, ambient `848EA2`, fog
`63829A`, sun `FEE0A7`, a fog start of 22.6 yd of 1557 and a zone distance of 2361.1 yd at 0.7091 of the day, and
`182E42`, `243A47`, `070F24`, `A8A8A8` and a start of 0 at midnight, where the log has `A06A3E`, `848EA2`, `62829A`,
`FEE0A6`, 22.6 and 2361.1, and `182E42`, `243A46`, `060E24`, `A8A8A8` and 0; the direction to the sun is (0.578 0.578
0.577) against the logged (0.575 0.575 0.582), to the moon (0.406 0.406 0.819) against (0.394 0.394 0.830).
`fogdata.bin` does not know the eleven outlines: its Northrend lights are the client's records as spheres, so away
from the placed lights the fog of every Northrend zone is the map-wide light's, while the client lights each zone by
its own.

Every client light on a map without Classic lights becomes a light of its own (id + 1000000), placed as the client
places it: world X = 17066.666 − z/36, Y = 17066.666 − x/36, Z = y/36, falloff /36, a light at the origin without
falloff stays map-wide. 257 Classic lights have a twin with the same id and position in the client table (light 77 at
the Stormwind harbour: (593586, 0, 931236)/36 → (−8801.0, 578.2), as in the Classic placement). Those with fog in
their clear slot are the templates: each new light takes the layers of the template whose 3.3.5 lighting is most
alike, compared every hour over the fog, sky top, sky middle, direct and ambient bands (linear) and the log of the
fog distance. Per condition slot and template key the layers keep their shape and grading curve; absolute heights move
by the new light's height above the template light, in 25 yd steps, so the ground fog of Hellfire Peninsula (its lights
170 to 250 yd below their template) stays below the ground as the template's does instead of filling the valley.
Map-wide lights and lights at Z 0 keep the template's heights, as Z 0 marks a light placed without a height (234
Classic lights, light 77 at the harbour among them). The Classic noise is left out: it showed nowhere in Outland or
Northrend and made Netherstorm look worse. The emissive, shadow and noise colours take the hue of the new light's fog
band (band 7) at the template's luminance scaled by the ratio of the two lights' fog-band luminance (0.5–2), the sun
scattering and the direct light likewise from the direct band (band 0), and the density follows the ratio of the fog
distances (float band 0, 0.5–2, median 0.87 over Outland and Northrend). The glow is the Forever glow of the template's
params in the same slot: the 3.3.5 `LightParams` glow drives the old client's bloom, is far higher (1.0 in Ashenvale
where Forever has 0) and washed the colours out when a test build used it on every map. Recipes shared by several lights
are written once; the run first drops the lights, params and zone lights it generated (ids from 1000000 up), so it is
repeatable on its own output and leaves the Classic lights and zone lights byte for byte. Run it again after
`convert_classic_fog.py`, which keeps only the kit's light params and the zone lights the kit has points for. 445 lights
on 47 maps come from 194 templates, and one more light is a copy for Northrend's zone outlines (below; 3.2 MB in all).

The converted layers carry flag 0x10 where the client draws its sky without sun and moon: the light params' skybox
(`LightParams` column 2) lacks `LightSkybox` flag 0x2, which adds the procedural sky to the skybox model, or the sun
colour (`LightIntBand` band 9) is black all day. That holds for Hellfire Peninsula, Netherstorm, Shadowmoon Valley,
Zangarmarsh (`shadowmoon_sky_forest01.mdx` in the Reforged HD client), Blade's Edge, the Bone Wastes, Icecrown, the
Storm Peaks, Wintergrasp, Zul'Drak, Dragonblight, the Howling Fjord, Crystalsong Forest and Northrend's global light;
Shattrath City, Terokkar Forest, Eversong Woods and the Netherstorm eco-domes keep the sun, and Grizzly Hills,
Sholazar Basin and Borean Tundra keep it by the exceptions below. There the scene layers and the distance fog scatter
neither sun nor moon and no god rays are drawn. The 17 lights with Hellfire Peninsula's skybox (`hellfireskybox.mdx`)
keep only the ground fog, at 0.3 of the template's density, and carry flag 0x20: testers found the template's haze
and far wall too strong there and its fog on the sky out of place. Under that clear sky the distance fog is off and
the scene layers fall off on sky pixels by `exp(−upward·falloff)` with `falloff=−ln(1−clear)/0.005` (1842 fully clear,
so the ground fog is gone from the sky a tenth of a degree above the horizon; at a light's edge the share fades with
the blend).

Northrend's global light is 1406. Four client lights on map 571 sit at the origin, which wowdev.wiki's `Light` page
calls the fallback where no other light applies, but 752 among them has a falloff (32.6 to 46.1 client units). The
converter and the DLL take only an origin light without falloff for map-wide, so 752 becomes a sphere of about 1 yd at
(17066.7, 17066.7), the corner of the map grid, that reaches no reachable position, and the DLL's background is the
first map-wide light in file order, 1406 (1407 and 1408 repeat it; which origin light the client itself shows is not
known). 1406 borrows the Howling Fjord's sky, `fiord.mdx`, whose sun band is black, and is the only light over 90% of
Grizzly Hills, 63% of Sholazar Basin and 88% of Borean Tundra, so the rule above took the sun from those zones, which
testers missed. Two exceptions on map 571 give it back. The skyboxes `shalozar.mdx`, `shalozar(red).mdx`,
`ashrand_sky01.mdx`, `8riv_stormsongsky01.mdx` and `10drg_sky01.mdx` (Coldarra, part of Borean Tundra) keep the sun in
every slot that uses them, ahead of both tests; the 32 lights with them have their centres in those three zones
(`10drg_sky01.mdx` also serves the Oculus, map 578, which keeps the rule), but Borean Tundra's light 1386
(`ashrand_sky01.mdx`, falloff 247 to 347 yd) reaches about 240 yd into Wintergrasp and Dragonblight and causes most of
their change below. And two zone outlines, Borean Tundra with Sholazar Basin as one, so that no sunless seam opens at
their shared border, and Grizzly Hills, hold light 2001406, a copy of 1406 whose clear and storm slots keep the sun:
the same layers, colours, densities, glow and grading, only flag 0x10 dropped, while its other slots, the ghost's
spirit sky among them, are 1406's own. The copy sits at the client origin's world position without falloff, so it is
not map-wide and its sphere reaches no reachable position; it acts only through the outlines (zone lights 1000000 and
1000001, heights −64000 to 64000 as the Classic outlines have, vertices traced from the 3.3.5 `WorldMapOverlay`
subzone boxes and simplified to 150 yd, good to about 150–300 yd at the inner borders). `fiord.mdx` stays sunless, as
the Howling Fjord's own sky, and so does light 1411, the Howling Fjord's 611 yd highland light over Camp Winterhoof.
Sampled every 50 yd at an estimated ground height (+5 yd), at 18:00 in clear weather, the DLL's blend now leaves
Grizzly Hills 12.6% sunless (99.0% before: 1411 on the southern rim, the 100 yd fade inside the outline and the
Zul'Drak cliff lights), Sholazar Basin 7.5% (100%) and Borean Tundra 4.7% (99.3%), while Icecrown (96.4%, from 96.6%),
the Storm Peaks (99.8%), Dragonblight (99.7%, from 100%), the Howling Fjord (96.2%, from 96.4%) and Wintergrasp
(98.7%, from 100%) stay sunless and Outland is unchanged. These shares are an offline estimate over zones labelled by
the overlay boxes, not a measurement in the game.

The converted data, its counts and the shares above are the upstream converter's own, as LuxVelum's README reports
them for the `fogdata.bin` it ships; this repository ships that file, whose Classic lights, params, keys, layers, zone
lights and grading curves are identical to the previous `fogdata.bin`, and the harness checks its sunless, clear-sky
and sun-keeping lights. They were not re-measured against the client tables here, which are not on this machine. A
`fogdata.bin` built before the two flags carries neither and draws as it did.

`OutlandDensity` and `NorthrendDensity` start at 0.15, as the fog read as too strong there in play, and
`OutlandClassicFog=0` or `NorthrendClassicFog=0` brings back the derived layers with the client's glow.
## Regions

The region that picks the density, sky colour and lamp reach is read from the map and, on map 530, the camera's y:
Outland from y -2550 yd up, `TBCStart` (Eversong Woods, the Ghostlands, Silvermoon, Quel'Danas, the Azuremyst and
Bloodmyst isles, the Exodar, which share Outland's map) below it, and Outland when the position cannot be read. The
`TBCStart` region takes Azeroth's density and sky colour (`TBCStartDensity` 1, `TBCStartSkyColor` 0) and its own
`TBCStartLocalLights` (8, Outland's value: the region values here set the lamps' reach only, so the value LuxVelum chose by
eye, 2.5, for a lamp gain we no longer apply is not carried over). The converted client lights of the starting zones
are always used, whatever `OutlandClassicFog` says (LuxVelum's code does the same; its commit message says otherwise).
The map lines of `CoAGraphics.log` name the region.

Coordinate evidence: the position is the client's camera at `0xCD8F5C`, `CWorldScene::s_activeWorldView` in wowdecomp,
the same three floats `FrameInputs.camPos` holds and that `FogData::Resolve` compares with each light's position, so
the y of the split is in the frame of `fogdata.bin`. Read from our `fogdata.bin`, the 179 lights of map 530 lie at
y 166 and up for Outland (excluding the map-wide light at the origin, 1000374) and at y -5610 and below for the starting
zones (Falconwing Square -6866, the Exodar's isles about -9900 to -12700); -2550 sits in the empty band between them.

`AzerothSkyColor`, `OutlandSkyColor` and `NorthrendSkyColor` (0 by default) mix the scene layers' emissive and shadow
colours at run time toward the hue of the client's current stock fog colour, which blends the scene into its sky and
follows the weather, at each colour's own luminance: the stock colour itself is far darker than the Classic emissive
(0x282A2A against about 0.5 at dusk in Hellfire Peninsula), so taking it whole would blacken the fog.

The phase of the Classic sun and moon scattering peaks at 1 toward the light. The authored intensities rise as g falls,
to about 4π for evenly scattering rows, which suggests that the modern lookup is energy-normalised (inferred; it is not
in the kit). `ClassicPhase=1` multiplies the scattering by `k(g) = (1+g)/(4π(1−g)²)`, capped at g = 0.95.

**Authored noise.** Layers with flag bit 2 modulate their density as the modern global fog kernel does (shader 6674335,
variant 002). Two octaves sample a tileable 3D noise volume at `frac((p − offset_i)·inverseTile_i)`. Their average
passes through a fixed S-curve of contrast 20 about 0.5, and `f = lerp(1, curve, alpha)` scales the density, while the
emission moves toward the fade colour by `1 − f`. So storm fog becomes patchier and about half as dense. It is off by
default (`ClassicNoise=0`), as a tester judged the storms without it right (upstream, 2026-10-25). Alpha is the share of
a layer's blend weight that carries noise, and each octave scrolls as a phase in tiles, so a blend that changes the tile
size scales the pattern about the camera. The modern `t_perlinNoise3D` is not in the kit; the volume here is a 64³
tileable Perlin noise built at load.

The water's reflection fog and the far-clip check take a noisy layer at its mean. A march at the mean is more opaque
than the noisy march on average: each long far step takes the noise of one point, the curve is nearly binary, and
transmittance averaged over dense and clear patches lets more light through than a uniform half density. The lit
composites once marched silhouettes that every low-resolution tap missed at the mean, and in rain the trunks and hill
crests before brighter fog showed bright specks and streaks (a tester's screenshots in Mulgore, `ClassicNoise=1` against
`0`, upstream; the specks follow from the code, the match is inferred). The lit noisy composites, the plain and the
shadowed one (`ps_lit_noisy_composite` and `ps_shadowed_noisy_composite`, each with a split twin for multisampled
silhouettes), sample the noise in that march as the lit noisy march does. To stay within the 32 temporary registers of
ps_3_0 they leave out the density variation (`NoiseAmount`), which a noisy layer takes only at weight `1 − alpha`, so a
silhouette marched again in a layer without noise lacks the variation's patches, at most `±NoiseAmount` of its density;
the shadowed one also traces the sun's shadow at every march step and does not stop past the layers, as the shadowed
lit noisy march does (about 1700 instruction slots against 1680 for the shadowed composite). A shadow held over two to
four steps needs one temporary register more than ps_3_0 has (`X4505` at every stride above one, in the composite and
the march alike; recomputing the ray's world direction and the light density scales inside the loop left the compiled
code unchanged). So these storm shaders trace the sun's shadow with six screen-space taps instead of twelve, which keeps
their depth reads per march near the strided shaders' (24 × 6 against 8 × 12 at mid quality). The march's taps shift
with its per-frame jitter, so a thin occluder that falls between two taps in one frame is caught in others. In-game,
before the change, a Duskwood storm composite took 6.1–6.2 ms against 2.0–2.1 ms for a clear Kalimdor scene (median GPU
time per minute, 1920×1200, Radeon 780M under DXVK). In the harness's `--scene performance` under DXVK,
`classic-storm-lamps8` fell from 5.33 to 5.06 ms at mid quality and from 6.94 to 6.18 ms at high quality. The storm
march passes the wall, world shadow map and terrain shadow checks of the shadowed march at every quality. On grazing
water the rows between the low-resolution taps match no tap. Where the lit composite marched them again at the mean,
they showed as bright horizontal lines one low-resolution texel apart (inferred from the code and a tester's screenshot
of grazing water in rain; not yet confirmed in game). So under noise it interpolates the filtered fog of the taps on the
pixel's plane instead. It takes the filtered fog rather than the current march, whose samples jitter each frame, so the
noise cannot turn the jitter into shimmer on every other row (inferred). In the harness, at thin silhouettes with a
noise of 0.40 the lit composite that marches without the noise misses the noisy fog by 188/255 in transmittance and the
lit noisy composite by 0.53/255; the split twin's sides beside them miss by 0.53/255. The shadowed noisy composite is
checked only as the one the renderer draws for a storm with shafts, not at silhouettes. Upstream's change (LuxVelum
`7337c37`, which has no shadowed families; the shadowed noisy composite is ours); seen in the harness only.

`fogdata.bin` format 4 holds the lights, the light params they reference (with `LightParams.Glow`), the fog keys (with a
grading curve index), the layers, the zone lights and their outlines, and the grading curves. The loader rejects any
other format. The layer noise columns are inferred (`FogData::UnpackNoise`): c4 the fade colour, c16–18 and c19–21 the
octaves' scroll directions, c27[i] octave i's tile in hundreds of yards, c28[i] its drift in yd/s. c24 is carried raw
and unused. `LightData.ColorGradingFileDataID` names a 32³ LUT. Every LUT that placed lights reach applies one curve
alike to R, G and B, so the file keeps 32 codes per LUT, and the converter fails otherwise
(`DarkerColorGradingFileDataID` is left out). The curve is interpolated between the nearest keys that set one, wrapping
past midnight (inferred). Glow and grading blend like the fog, on every map with a placed light.
