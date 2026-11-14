# CoAGraphics

Volumetric fog, modern water, wind and snow for the Ascension/CoA 3.3.5a (build 12340) Direct3D 9 client. It loads next
to the game as `version.dll`, changes no client files and is switched on and off in `CoAGraphics.ini`.

## What it adds

- **Volumetric fog.** Distance haze, ground mist and fog banks, lit by the sun, the moon and nearby lights. It uses the
  Classic client's fog data where there is any, and the 3.3.5 client's own light tables on Outland, Northrend and the
  maps Classic never had.
- **Light shafts.** Terrain, buildings, trees and characters block the sun or moon in the fog, with optional god rays.
- **Lamp and spell lights.** Lamps and glowing spells light the fog, the ground and the models around them, and hold
  steady instead of flickering or vanishing.
- **Modern water** (`Water`, off in the shipped file). Waves, refraction, foam, shore waves and reflections, with wakes
  and ripples where characters wade or swim.
- **Wind and snow.** Trees, bushes and grass sway, and grass parts around characters. `Snow` (off in the shipped file)
  raises the zone's painted snow ground into a layer that characters sink into.
- **Image quality.** Anisotropic filtering, SMAA antialiasing, sharpening and optional bloom.
- **Target arrow.** A small arrow on the target's ground circle shows which way it faces.

The full list is in [docs/features.md](docs/features.md); what differs from the upstream CoAVolFog is in
[docs/changes-from-upstream.md](docs/changes-from-upstream.md).

## Install

1. Close the client.
2. Copy `version.dll`, `CoAGraphics.dll`, `CoAGraphics.ini`, `fogdata.bin`, `waterdata.bin`, `WindProfile.cdbc` and
   `GroundEffectDoodadWind.cdbc` next to `Ascension.exe`.
3. Start the game. `Ctrl+F7` opens the settings window, and `CoAGraphics.log` appears beside the DLL.

To uninstall, remove `version.dll` and `CoAGraphics.dll`; nothing else in the client is changed.

## Settings

`CoAGraphics.ini` has a comment on every key and is re-read within a second while the game runs; the few keys that need
a restart are listed in [docs/settings.md](docs/settings.md). `Ctrl+F7` shows a window with the same settings, Save and
Revert, and a time-of-day control (hold Fn on laptops whose F-keys send media keys).

## Steam Deck and Linux (Proton)

Install the files as above, then set the game's Steam launch options to:

```sh
WINEDLLOVERRIDES=version=n,b %command%
```

Tested on a Steam Deck with Proton and DXVK; notes and costs are in [docs/steam-deck.md](docs/steam-deck.md).

## Limits

This is an atmospheric approximation, not a reproduction of WoW Forever's lighting. It has been tested in game on an
RTX 2060 laptop and a Steam Deck; other GPUs are untested. Details: [docs/limits.md](docs/limits.md).

## More

- [docs/](docs/README.md): how each part works and the evidence behind it, by topic.
- [docs/build-and-test.md](docs/build-and-test.md): building and testing.
- [PLAN.md](PLAN.md): the roadmap.

## Credits

- **jealous-sound** wrote CoAVolFog, which this project builds on: the volumetric fog and light shafts, the Classic fog
  data, the modern water, the settings window and the original release build
  ([jealous-sound/coa-vfog](https://github.com/jealous-sound/coa-vfog)).
- **WarcraftXL** ([WarcraftXL/core](https://github.com/WarcraftXL/core)) and the authors of
  [wxl-treewind](https://github.com/manatactical/wxl-treewind) and
  [wxl-grasswind](https://github.com/WarcraftXL/wxl-grasswind), whose GPLv3 tree, bush and grass wind are ported in
  [docs/wind.md](docs/wind.md).
- **Morfium-G** ([seyris-living-azeroth](https://github.com/Morfium-G/seyris-living-azeroth)), whose GPLv3 Living
  Azeroth module the wind model, the `WindProfile.cdbc` table, the wind grid, the parting around units, the grass motion
  block and the snow rules come from.
- **Luca Foscili** added the interior distance-fog control and the Steam Deck and Proton notes upstream
  (pull requests #9 and #10).
- **St0ny** and the AIO WoW EXE Patcher, whose patch No. 70 "lightstay" byte the `LightStay` setting reproduces.
- **The wowdecomp project** ([SatyPardus/wowdecomp](https://github.com/SatyPardus/wowdecomp)), by Saty and its
  contributors: a C++ decompilation of the 3.3.5a (build 12340) client, which the texture-filtering notes are read
  from.
- **Claude**, the AI model by Anthropic, which wrote the code, shaders, harness checks and documentation of this
  fork's additions and fixes.
- **Third-party code**: Dear ImGui (the settings window) and SMAA (Jimenez et al., the antialiasing), fetched at build
  time as described in [docs/build-and-test.md](docs/build-and-test.md); the sharpening follows AMD FidelityFX CAS.

## License

CoAGraphics is licensed under the GNU General Public License version 3 only (`GPL-3.0-only`); see [LICENSE](LICENSE).

As an additional permission under GPLv3 section 7, you may link or combine CoAGraphics, including modified versions,
with the World of Warcraft client, and distribute the resulting combination without providing the client's source
code. GPLv3 continues to apply to CoAGraphics.
