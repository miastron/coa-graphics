# CoAGraphics

Graphics enhancements (volumetric fog and modern water) for the Ascension/CoA 3.3.5a (build 12340) Direct3D 9 client.

The DLL is a loader, a Direct3D 9 wrapper that makes the depth buffer readable, hooks into the world renderer, a
ray-marched fog renderer and a water renderer. Fog layers come from the Classic client's own
`LightDataGlobalVolumeFog` data wherever its lights cover the map; Outland, Northrend and the other maps Classic never
had get lights converted from the 3.3.5 client's own light tables, and the remaining maps use layers derived from the
3.3.5 day/night lighting. Water is shaded like WoW Forever's water, using its liquid presets, wave
patterns and foam textures.

How each part works and the evidence behind it: [docs](docs/README.md).

## In-game settings

`Ctrl+F7` (`OverlayKey`) shows and hides a Dear ImGui window over the game. On laptops whose F-keys send media keys by
default, hold Fn (the log names the key that arrived). The window edits every setting below except `Enable`,
`EngineHooks`, `Overlay` and `OverlayKey`, and the next frame uses the change.

- **Save** writes the settings changed in the window back to `CoAGraphics.ini`, keeping the comments and every other line.
  Settings not changed in the window keep what the file holds.
- **Revert** reloads the file. A hand edit of the file also replaces unsaved changes.
- **Time of day** freezes the game clock at an hour, or drags it to move the sun, moon, sky and light. It is not saved
  and is off after a restart; the server's own time updates cannot move it while frozen. Maps with a fixed time of
  day ignore it. **Back to live time** returns the clock to the time it would show now had it never been frozen: the
  live time at the first freeze plus the real seconds since, at the clock's minutes per second (`+0x30`, the 1 game
  minute per 60 s that the server sends), and sets it running again. It has not been tried in game; the next server time
  packet corrects any drift. Turning **Freeze time** off instead continues from the hour you set.
- The window shows whether the fog drew in the last frame, or why it did not, and whether the game's multisampling is
  kept, or why it is off (`Multisampling` applies later, see Settings). It can be moved and resized, and keeps its place
  and size for the session.

While the window is open, clicks and the wheel go to it only while the cursor is over it or a drag started on it, and
keys only while one of its text fields is active (Ctrl+click on a slider). The hotkey never reaches the client, and
neither does the character it types while it is held. The hotkey's character stops being swallowed once another key goes
down or the focus leaves (`WM_KILLFOCUS`, `WM_ACTIVATE` and `WM_ACTIVATEAPP` deactivation, also with `Overlay=0`),
so a hotkey released in another window cannot leave the chat box and edit boxes empty. Mouse moves and key-ups always
reach the client, so no game key sticks. The window is drawn in the wrapper's `Present` with the device state
saved and restored, and releases its resources before every `Reset`. An exception in the overlay turns it off for the
session and is logged. `Overlay=0` leaves the game window untouched from the next start.

## Install

Close the client, then copy `version.dll`, `CoAGraphics.dll`, `CoAGraphics.ini`, `fogdata.bin`, `waterdata.bin`,
`WindProfile.cdbc` and `GroundEffectDoodadWind.cdbc` next to `Ascension.exe`. To uninstall, remove `version.dll` and `CoAGraphics.dll`; nothing else in the client is changed. The DLL
writes `CoAGraphics.log` next to itself, and holds it open for writing, so a second client started from the same folder
cannot truncate it. A client that finds it held writes the first free one of `CoAGraphics-2.log` to `CoAGraphics-8.log`
instead, and its first line names that file and the client's process id. A slot held by a running client is left as it
is; a free one is reused and overwritten, so the clients of one folder share at most eight log files. A ninth client
running beside eight others writes no log. Other programs can still read the log while the client runs.

## Steam Deck and Linux (Proton)

Install the files as above, then set the game's Steam launch options to:

```sh
WINEDLLOVERRIDES=version=n,b %command%
```

This lets the native `version.dll` proxy load CoAGraphics before Proton's builtin version library.

A Steam Deck test on 8 October 2026 (Proton with DXVK, AMD VanGogh, 1280x800) loaded the DLL and installed all hooks.
DXVK copied the multisampled depth through `RESZ` into `INTZ`, passing the depth-copy self-test, so the default
`Multisampling=1` worked on this device.

DXVK answers the `RESZ` format query and honours the `RESZ` trigger write only when its reported vendor ID is AMD
(`d3d9_adapter.cpp` `CheckDeviceFormat`, `d3d9_device.cpp` `SetRenderState`). On NVIDIA or Intel under DXVK the depth
copy therefore finds no method (NVAPI cannot reach DXVK's device) and multisampling is hidden; the log line names the
reason. Setting `d3d9.customVendorId = 1002` in `dxvk.conf` makes DXVK report AMD and enables its `RESZ` path, and its
other AMD workarounds with it. This has not been tested in game.

With `Quality=2` and the game's Multisampling set to 2x, the tested scene held 60 fps at 69% GPU utilisation, 914 MHz and
2.8 W. At 8x, median GPU costs were 6.47 ms per frame for fog and 2.81 ms for water; GPU utilisation was 97% at 1,600 MHz
and 8.3 W. These are effect GPU costs, excluding CPU work and the client's own rendering, and observations of one scene
rather than a frame-rate guarantee. Start with 2x on the Deck; if a scene still dips, lower water quality, then fog
quality. No defaults are changed by these notes. Other Linux hardware and Proton/DXVK versions have not been verified by
this test.

## Credits

- **jealous-sound** wrote CoAVolFog, which this project builds on: the volumetric fog and light shafts, the Classic fog
  data, the modern water, the settings window and the original release build
  ([jealous-sound/coa-vfog](https://github.com/jealous-sound/coa-vfog)).
- **WarcraftXL** ([WarcraftXL/core](https://github.com/WarcraftXL/core)) and the authors of
  [wxl-treewind](https://github.com/manatactical/wxl-treewind) and
  [wxl-grasswind](https://github.com/WarcraftXL/wxl-grasswind), whose GPLv3 tree, bush and grass wind the Tree and bush
  wind and Grass wind and parting sections port.
- **Morfium-G** ([seyris-living-azeroth](https://github.com/Morfium-G/seyris-living-azeroth)), whose GPLv3 Living Azeroth
  module the wind model, the `WindProfile.cdbc` table, the wind grid, the parting around units, the grass motion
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
  time as described under Build; the sharpening follows AMD FidelityFX CAS.

## License

CoAGraphics is licensed under the GNU General Public License version 3 only (`GPL-3.0-only`); see [LICENSE](LICENSE).

As an additional permission under GPLv3 section 7, you may link or combine CoAGraphics, including modified versions,
with the World of Warcraft client, and distribute the resulting combination without providing the client's source
code. GPLv3 continues to apply to CoAGraphics.
