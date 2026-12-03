# Steam Deck and Linux (Proton)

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
other AMD workarounds with it. `DxvkAmdVendor=1` (the default) does that without the file: while
`CoAGraphics.dll` attaches, `Multisampling=1`, `nvapi.dll` in the system folder (an NVIDIA driver), `d3d9.dll` not loaded
yet and no `d3d9.customVendorId` in `DXVK_CONFIG`, it appends `d3d9.customVendorId = 1002` to the process's `DXVK_CONFIG`
(DXVK reads that variable with the `dxvk.conf` syntax, `config.cpp` `getUserConfig`); the log line `DXVK vendor:`
names the decision. The `version.dll` proxy imports `CoAGraphics.dll` statically, so the attach runs during
the client's own load, before it creates Direct3D. The harness checks the decision only; whether DXVK honours the
variable can be seen only in game, as it once read its settings before a later hook set the variable. It has not
been tried in game here.

With `Quality=2` and the game's Multisampling set to 2x, the tested scene held 60 fps at 69% GPU utilisation, 914 MHz
and 2.8 W. At 8x, median GPU costs were 6.47 ms per frame for fog and 2.81 ms for water; GPU utilisation was 97% at
1,600 MHz and 8.3 W. These are effect GPU costs, excluding CPU work and the client's own rendering, and observations of
one scene rather than a frame-rate guarantee. Start with 2x on the Deck; if a scene still dips, lower water quality,
then fog quality. No defaults are changed by these notes. Other Linux hardware and Proton/DXVK versions have not been
verified by this test.
