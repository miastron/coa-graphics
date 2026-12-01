# Documentation

The [project README](../README.md) is the overview. These files hold the design and the reverse-engineering evidence;
read only the one you need. The roadmap is [PLAN.md](../PLAN.md); its large items are in [plans](../plans/).

The DLL is a loader, a Direct3D 9 wrapper that makes the depth buffer readable, hooks into the world renderer, a
ray-marched fog renderer and a water renderer. Fog layers come from the Classic client's own
`LightDataGlobalVolumeFog` data wherever its lights cover the map; Outland, Northrend and the other maps Classic never
had get lights converted from the 3.3.5 client's own light tables, and the remaining maps use layers derived from the
3.3.5 day/night lighting. Water is shaded like WoW Forever's water, using its liquid presets, wave patterns and foam
textures.

| File | Covers | Modules |
|---|---|---|
| [features.md](features.md) | Everything the DLL draws, with its tuning | all |
| [changes-from-upstream.md](changes-from-upstream.md) | What differs from CoAVolFog | all |
| [settings.md](settings.md) | Every `CoAGraphics.ini` key, the in-game window | `config`, `settings_panel`, `overlay` |
| [steam-deck.md](steam-deck.md) | Proton and DXVK notes and costs | `msaa_depth` |
| [limits.md](limits.md) | Test status and known limits | all |
| [log.md](log.md) | `CoAGraphics.log` lines | `log`, `status_log` |
| [fog-rendering.md](fog-rendering.md) | March, temporal filter, upsampling, shafts, terrain shadows, composite, see-through | `renderer`, `fog_model`, `transparent_fog`, `vf_*` |
| [lights.md](lights.md) | Point-light capture and the eight slots | `engine_lights`, `local_light_stabiliser` |
| [surface-lights.md](surface-lights.md) | Lights on the ground and models | `surface_light_area`, `vf_surface_lights` |
| [spell-lights.md](spell-lights.md) | Spell lights, their slots and surface light | `spell_lights`, `spell_shadow_units` |
| [god-rays.md](god-rays.md) | God rays: mask, shafts, own character, blur | `vf_ray_*` |
| [image-quality.md](image-quality.md) | Glow, grading, SMAA, sharpening, bloom | `forever_look`, `grading_renderer`, `image_*`, `vp_*` |
| [water.md](water.md) | Water shading, FFT, ripples, Forever water data | `water_*`, `vw_*` |
| [classic-fog-data.md](classic-fog-data.md) | `fogdata.bin`, its converters, authored noise | `fog_data`, `tools/convert_*` |
| [attaching.md](attaching.md) | Loader, D3D9 wrapper, depth, hooks, state, view distance | `proxy/`, `d3d9_wrap`, `hooks`, `msaa_depth` |
| [wind.md](wind.md) | Tree, bush and grass wind, grass parting | `tree_wind`, `grass_*`, `wind_model`, `engine_grass` |
| [snow.md](snow.md) | Snow cover, trenches, footprints, decals | `snow_*`, `engine_snow` |
| [target-arrow.md](target-arrow.md) | Target facing arrow | `target_facing` |
| [engine-addresses.md](engine-addresses.md) | Table of client addresses | `engine`, `client_code` |
| [engine-hooks.md](engine-hooks.md) | Call sites, depth, matrices, frame order, fog, glow, input | `engine`, `hooks` |
| [engine-lights-shadows.md](engine-lights-shadows.md) | World shadows, terrain heights, M2 lights, interiors | `engine_lights` |
| [engine-water.md](engine-water.md) | Water pass, classification, contacts, ripple sprites | `engine`, `water_*` |
| [build-and-test.md](build-and-test.md) | Build, ctest, harness scenes | `tests/`, `tools/` |
