# How it attaches

- **Loader.** A `version.dll` proxy. All 17 exports forward lazily to the system copy, and its static import loads
  `CoAGraphics.dll` before the client starts.
- **D3D9.** The client resolves `Direct3DCreate9` through the delay-loaded `GetProcAddress` slot `[0xB2ED98]`. The DLL
  points that slot at a filter that returns a wrapped `IDirect3D9`. No d3d9 code is patched, so DXVK or other `d3d9.dll`
  builds keep working underneath.
- **Depth.** The wrapper creates the device without auto depth and binds an `INTZ` texture as the depth-stencil, which
  the client caches as its world depth. Multisampling is kept only as described below, and `D3DCREATE_PUREDEVICE` is
  removed. The shaders read depth through the captured world viewport's range and treat anything deeper as beyond the
  far clip. When the game asks for multisampling and a depth copy passes its self-test (see [Antialiasing](water.md)),
  the device keeps the game's multisampled back buffer and automatic depth (D24S8 for D24X8) instead, and `INTZ` becomes
  a copy. The `INTZ` and D24S8 support checks pass the desktop's display mode as the adapter format for a windowed
  device and the back buffer's display format for a fullscreen one: X8R8G8B8 for A8R8G8B8 and X1R5G5B5 for A1R5G5B5,
  since D3D9 displays no alpha and DXVK refuses the others (`IsSupportedAdapterFormat` in DXVK's `d3d9_monitor.cpp`
  accepts only A2R10G10B10, X8R8G8B8, X1R5G5B5 and R5G6B5, and `IsSupportedBackBufferFormat` pairs a fullscreen A8R8G8B8
  back buffer with the X8R8G8B8 adapter format). The client's present-parameter builder takes a windowed back buffer
  format from the desktop's mode and a fullscreen one from `s_GxFormatToD3dFormat` = {R5G6B5, X8R8G8B8, A8R8G8B8,
  A2R10G10B10, ...} (`CGxDeviceD3d.cpp:2211`, `:2218`), so a fullscreen A8R8G8B8 back buffer is possible; which colour
  format the 32-bit setting picks is not confirmed. When the `INTZ` texture cannot be created or bound, the wrapper
  binds a plain depth surface of the game's format and turns the fog off for that device; when that surface cannot be
  bound either, `CreateDevice` releases the fog device and creates the device again with the game's own parameters and
  flags, and `Reset` resets the device again with the game's parameters, so the game keeps its automatic depth (the next
  `Reset` tries the fog depth again).
- **Hooks.** Five 5-byte call displacements:
  - the world render call (`0x4FB03D`): stock-fog override and restore;
  - after the opaque M2 pass (`0x4F911D`): captures camera inputs;
  - the liquid surface pass (`0x4F9170`): forces depth writes;
  - world-name text (`0x7E5818`): draws the fog unless it already composited this frame or the glare thunk is installed
    and the glare pass has not yet returned, then suppresses depth writes;
  - before the frame effects (`0x4F9281`): draws the fog over the completed world when the world text did not.

  The original bytes are checked first; on any mismatch nothing is patched. Two more retarget the far-clip clamp calls
  (`0x780810`, `0x781444`) when `FarClipMax` is set at start-up, independently of the fog hooks.
- **Transparent fog hooks.** The M2 batch fog call (`0x81FD15`) and the glare pass call (`0x4F9213`, which then draws
  the fog before the world text unless it already composited this frame), installed after the
  fog hooks whatever `TransparentFog` says, and neither when a byte run checked under M2 batch fog, M2 fog setter or
  Native glare differs. The M2 thunk forwards to the client while nothing is armed. Otherwise it hands the cdecl
  argument block to the DLL (`pushad; lea eax, [esp+0x24]`). An exception in it turns transparent fog off. The unfogged
  batch's fog upload call (`0x81FD29`) is retargeted after them, on its own: when a byte run checked under M2 unfogged
  batch differs it stays unpatched and unfogged effects stay unfogged. Its thunk hands the batch (`esi`) and the
  upload's argument to the DLL, which calls the setter with the fitted line and turns the upload's 0 into 1.
- **Water hooks.** Installed after the fog hooks and only when those installed (`g_waterHooks = engineHooks &&
  InstallWaterHooks()` in `dllmain.cpp`), so a log without a water line after a fog hook mismatch is expected: the water
  pass call (`0x790AA2`) and the `Render` slots of the two water material vtables (`0xA5954C`, `0xA59580`, read-only
  data patched under `VirtualProtect`). The call site, both slots and the layout bytes the classification reads are
  checked first. On any mismatch none are patched and the fog is unaffected. `waterdata.bin` is loaded only once they
  are installed. A water exception restores the device state, turns water off for the session and leaves the fog
  running.
- **Glow and grading.** No patch. The glow override runs before the fog composite, and the grading in the world render's
  frame-end hook, each only while its guarded bytes match. An exception turns that one off for the session, or both when
  it comes from their shared inputs, and `GlowCompensation` then uses the clamped day/night glow.
- **State.** Every state the passes touch is captured with a recorded state block and restored, plus render targets,
  depth and stream 0 (whose offset state blocks drop). The client's shader-constant cache stays valid. The fog, grading
  and image passes restore them in a termination handler, so an exception inside a pass, which the hook's guard catches,
  still hands the client back its own targets and state, and releases the references that would otherwise block the next
  `Reset`.
- **Overlay.** When a fog device is created, the device window's procedure is chained so the settings window sees input
  first, and the wrapper's `Present` draws the window over the finished frame.

**View distance.** Ascension's Extensions.dll detours the far-clip clamp (`0x780770`) and caps maps 0, 1, 530 and 571 at
791.66 yd. The engine allows 1583.33 yd, and instances use it. With `FarClipMax` set, the DLL's calls to the clamp lift
that cap. Terrain loading, the chunk pool, the WDL horizon and the fog follow the far clip. Placed objects keep their
own size-class culling (`environmentDetail`), and creatures keep the server's visibility distance.
