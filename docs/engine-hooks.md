# Engine notes: hooks, frame and device

Engine notes behind the code:

- Call sites. `0x4FB03D` (`E8 5E DE FF FF`) calls the world render `0x4F8EA0`, a thiscall on the world frame
  with no stack arguments; the thunk keeps ECX across the frame-begin hook. `0x4F911D` (`E8 8E AB 32 00`) calls
  the opaque M2 pass `0x823CB0`, a thiscall with one stack argument (`ret 4`). `0x4F9170` (`E8 AB 5E 28 00`)
  calls the liquid surface pass `0x77F020` (no arguments, outside liquid only). `0x4F9281` (`E8 8A 7D 3C 00`)
  calls FFX end `0x8C1010` (no arguments); the thunk renders the fog, then tail-jumps to it.
- Loader slot. On disk `[0xB2ED98]` holds the delay-load thunk `0x41C654`, which pushes the slot (`0x41C65F`)
  before resolving it; `0x41C673` jumps through it. The hooks install only while the slot still holds the thunk. Any
  other value is another hook: the engine, transparent fog and water hooks are not installed, while `LightStay` and the
  far-clip calls still apply, and `CoAGraphics.log` names the slot's value.
- Matrices. `0x6821A4` reads the camera-relative view matrix at Gx `+0x1B00 + 64·[+0x1AF8]` and then the projection at
  `+0xF88`. Gx `+0x1AF8` is the level of the view `CGxMatrixStack` (`m_xforms[10]`, 0x118 bytes each from `+0x1008`),
  which holds four matrices, so the level is read only below 4 (wowdecomp `CGxMatrixStack.h`). The engine builds its
  projection with `0x6BF370` (OpenGL depth range, w = view z); the D3D backend
  converts it.
- Depth. The world viewport's MaxZ is `[0xADEEE4]` = 0.94 (loaded at `0x4F9019`, passed to GxXformSetViewport
  at `0x4F905A`) and uploaded as `D3DVIEWPORT9::MaxZ` by the D3D9 backend (`0x6A9ACC`). The Gx viewport is
  stored by `0x681890` and uploaded lazily on the next draw or clear (`0x6A99E0`), so after the opaque pass the
  device can still hold the sky's `[0.999, 1]`; the capture reads MinZ/MaxZ from the Gx viewport, which the sky
  and WDL passes restore (`0x7F0CB3`, `0x796466`). The distant WDL terrain draws into `[0.998, 0.999]` with its
  own viewport and projection (`0x7960EB`); the sky viewport is set at `0x7F0A79` and the sky writes no depth,
  so depth at or above max(deepest world depth, 0.99903) is sky.
- Multisampling. The Video options' multisample list (`0x54F1B0`) is built once per process (it returns while
  `[0xBEA744]` is set) by `0x68A170`, which drops each count of `0xAD8CE8` = {0, 2, 4, …, 16} that the wrapped
  `CheckDeviceMultiSampleType` refuses (`0x68A2B9`, `0x68A2DE`). `gxMultisample` (`0xCABCF8`) asks for `gxRestart`,
  not established to reset rather than recreate the device, so `CreateDevice` (`0x68F4DE`) and `Reset` both choose
  between the copied and the bound `INTZ` depth. The present-parameter builder `0x68E250` takes the depth format from
  `0xA2E4A8` = {…, D16, D24X8, D24S8, D32} at `[0xCABCE8]`, where `gxDepthBits` "24" stores D24X8 (`0x7692D0`).
- Depth copy. `NvAPI_D3D9_StretchRectEx` copies a multisampled D24S8 depth into a registered `INTZ` texture, one
  sample per pixel. The NVAPI functions come from `nvapi_QueryInterface` with the IDs of NVIDIA's public headers:
  `0x0150E828` Initialize, `0xA064BDFC` RegisterResource, `0xBB2B17AA` UnregisterResource, `0x22DE03AA` StretchRectEx.
  `nvapi.dll` is loaded by its full path in the system folder (`GetSystemDirectoryW`, which WOW64 redirects to
  SysWOW64 for the 32-bit client) with `LOAD_WITH_ALTERED_SEARCH_PATH`, so its imports are also searched there first;
  the `LOAD_LIBRARY_SEARCH_SYSTEM32` flag would need KB2533623 on Vista and Windows 7. A failed load is logged with its
  Windows error.
- Liquid depth. While writes are forced on, the wrapper records the client's own `D3DRS_ZWRITEENABLE` requests
  and re-applies the last one afterwards, so the client's render-state cache stays accurate.
- World-name text. `0x7E5818` (`E8 23 76 ED FF`) calls `0x6BCE40`, a cdecl wrapper that takes the font batch
  `[0xD380A8]` and tail-jumps to `0x6C53A0`. The batch is created by `0x6BF160(1, 1)` at `0x7E6511`; its bit 0
  at `+8` selects world rendering (`0x6C5564`), which requests depth testing (Gx state 13, `0x6C5591`) and depth
  writes (Gx state 15, `0x6C55BE`, dispatched as `D3DRS_ZWRITEENABLE` at `0x6A8FC7`). Suppressing the writes
  keeps glyph quads out of the depth the fog is integrated against, where they would end fog rays at the text,
  while keeping the draw and its depth test. The text is drawn without depth writes after lightning, missile arcs and
  the glare, so a fog composite after it fogs each glyph by the depth behind it: names in front of the sky took the
  sky's full fog and vanished, while the same name in front of a nearby tree stayed visible. The thunk therefore draws
  the fog first when it has not composited this frame, as the stock client leaves names unfogged, and the world-done
  hook then skips it. A name in front of a tree was still reported with the sky's fog beside the trunk with only this
  hook, so the glare thunk at `0x4F9213` draws the fog when the glare pass returns, just before the world text call
  (`0x4F9218`) that its byte guard checks; the text hook stays as the fallback while the glare thunk is not installed.
  The later name/icon path at `0x4FB042` is left in place.
- Name text runs inside M2 pass 1. `0x7E5818` lies in `PLAYERNAMEDESC::Render` (`0x7E5640 55 8B EC 81 EC EC 04 00`),
  reached only by the tail jump `0x7E60D1 E9 6A F5 FF FF` of `RenderIfVisible` (`0x7E6090`), which
  `PlayerNameUpdateDrawCallback` stores as the model's draw callback (`0x7E6469 C7 83 BC 01 00 00 90 60 7E 00`, model
  `+0x1BC`). `0x821A20` queues a model with a callback as an element of type 5, in pass 1 above water when its name
  shows; `CM2SceneRender::Draw` calls `DrawCallback` (`0x823ACE` → `0x8230D0`, `call [model+0x1BC]` at
  `0x82310E 8B 80 BC 01 00 00 FF D0`). So names are drawn among the see-through batches of pass 1 (`0x4F918C`),
  before the glare; `0x4F9218` calls `PlayerNameUpdateLate` (`0x7E5580`), which only frees stale name strings
  (wowdecomp `PlayerName.cpp`, `CM2SceneRender.cpp`, `M2Scene.cpp`; bytes from the 12340 image). With the glare thunk
  installed, text before the glare returns does not draw the fog: with `TransparentFog=0` and a unit targeted it was
  drawn there, before the rest of pass 1, and banners in front of the unit lost their fog (LuxVelum, Darkshire,
  2026-11-22). Names drawn before the glare are then fogged by the depth behind them, as before the text hook.
- Registers across the two plain thunks. After the call at `0x4F9213` the next instructions are `call 0x7E5580` (which
  loads `eax` from `[0xAF4704]` itself) and, at `0x4F9235`, `mov ecx, [0xC5DF88]`; `esi`, `edi` and `ebp` are the only
  registers the caller keeps and a cdecl function preserves them. The glare entry `0x7F0870` already clobbers `ecx`.
  After `0x7E5818` the caller does `add esp, 0x14` and jumps to `0x7E5834`, which reloads `edx` and `eax`; `ebx`, `esi`
  and `edi` are used later and are preserved. The x87 stack is empty at both calls (`fld`/`fstp` pairs balance before
  `0x4F9213` and at `0x7E57FC..0x7E5809`), and both targets are cdecl, so the plain C thunks need no `pushad`.

- Window messages. `EventInitialize` is called as `EventInitialize(1, 0)` (`0x406A0B`, `push 1` for the thread count),
  so no scheduler thread exists. `OsInputGet` (`PeekMessageA`/`GetMessageA`/`DispatchMessageA`, `Input.cpp:1237-1254` in
  the wowdecomp reconstruction) and `CGxDeviceD3d::ScenePresent` (`0x6A3450`) both run on the main thread, so
  `OverlayWindowProc` and the `Present` hook never run concurrently. The only other threads the reconstruction creates
  are asynchronous file reads, the model cache, URL downloads, sound and a Steelseries HID thread.
- Pure device. The client requests `D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_PUREDEVICE | D3DCREATE_FPU_PRESERVE`
  (`CGxDeviceD3d.cpp:2609`) and calls only `GetBackBuffer`, `GetCreationParameters`, `GetDepthStencilSurface` and
  `GetRenderTarget` on its device, all valid on a pure device. The wrapper removes the flag because the DLL itself calls
  `GetRenderState`, `GetStreamSource`, `GetViewport`, `GetScissorRect`, `GetTexture`, `GetPixelShader`,
  `GetVertexShader`, `GetVertexDeclaration`, `GetFVF` and `GetIndices` on the real device in nine source files.
- Native glare. `0x4F9213` (`E8 58 76 2F 00`) calls the sun/moon glare pass `0x7F0870`, which is not patched.
  Its draw `0x9AC400` adds the `sunGlare`/`moonGlare` quads (`D3DBLEND_SRCALPHA`, `D3DBLEND_ONE`) at depth
  `[0.9990234375, 1]`, and its update `0x9AC3C0` runs a GPU occlusion query against the current world depth
  (`0x9ABE00`). World geometry `0x7984A0` also runs after the opaque hook (`0x4F9154` calls `0x77F010`, which
  jumps to it). Drawing the fog once at `0x4F9281` sees the completed depth and keeps the glare and its query
  order unchanged.
  With `TransparentFog=1` the liquid thunk calls the glare pass instead of its own call, after checking `0x4F9210`
  (`83 C4 14`), `0x4F9218` (`E8 63 C3 2E 00`, world text) and the pass after its entry, which Extensions.dll detours:
  `0x7F0877 74 3C D9 05 48 8B D3 00 51 B9 A8 8E D3 00`, the moon tail jump `0x7F08AB B9 58 8F D3 00 E9 4B BB 1B 00`
  and `ret` at `0x7F08B5`. The entry `0x7F0870 83 3D CC 8C D3 00 00` is only logged (see Extensions.dll). The call
  at `0x4F9213` itself is patched (see [Transparent fog hooks](attaching.md)).
- World render order. In `0x4F8EA0` the map render draws the sky, the WDL, terrain and the WMOs with their alpha
  batches, then M2 pass 0 (`0x4F911D`). Above water come M2 pass 2 (`0x4F9167 6A 02`), the liquid (`0x4F9170`),
  weather, the barrier effect and M2 pass 1 (`0x4F918C 6A 01`), under water pass 1, weather, the liquid (`0x4F91B0`)
  and pass 2; then lightning, missile arcs, the glare (`0x4F9213`), the name cleanup (`0x4F9218`) and FFX end
  (`0x4F9281`); name text is drawn inside pass 1 (see Name text).
  `0x821A20` puts see-through batches (blend mode above 1 or alpha below 0.99999, `0x821F47`) in pass 1 on the
  camera's side of the model's liquid plane and in pass 2 beyond it. The liquid pass sets the Gx fog, draws the water
  (`0x790AA2`) and tail-jumps to the ripples `0x79D5E0`.
- M2 batch fog. `0x81FB10` picks the fog colour by blend mode through `0xA45390` = {1, 1, 1, 2, 2, 3, 4, 0} (eight
  dwords; the second half starts at `0xA453A0`) (`0x81FB7B 8B 04 8D 90 53 A4 00`) and the jump table `0x81FE7C`
  (`0x81FBA3 FF 24 85 7C FE 81 00` → `0x81FBAA`, `0x81FCAE`, `0x81FCC2`, `0x81FCD8`): mode 1 is the lighting fog colour
  with alpha 0xFF (`0x81FC5D C6 45 FB FF`), modes 2, 3 and 4 black, white and grey 0x80 with alpha 0 (`0x81FB20 33 DB`;
  `88 5D FB` at `0x81FCB7`, `0x81FCCD` and `0x81FCE3`), mode 0 unfogged. From `0x81FCEE` to `0x81FD14` it pushes the
  exponent (`[eax+0xB4]` of the lighting `[esi+0x70]`), the colour's address (`lea ecx, [ebp−4]`), the end (`+0xAC`) and
  the start (`+0xA8`), calls the setter at `0x81FD15` (`E8 F6 34 05 00` → `0x873210`), then `0x873390(1)`, and pops the
  arguments (`0x81FD1A 6A 01 E8 6F 36 05 00 83 C4 14`).
- M2 model placement. `esi` at the setter call is the batch of `0x81FB10`, the M2 scene's render state (wowdecomp
  `CM2SceneRender`): `CM2SceneRender::Draw` (`0x823130`) keeps the current element at `+0x50`, its type at `+0x58` and
  its model at `+0x60` (`0x823A1A 8B 40 04 89 46 60`, element `+4`). `CM2Model::AnimateMTSimple` (`0x82E140`)
  multiplies the model's world matrix at `+0xB4` (`0x82E349 8D 96 B4 00 00 00`) by the view into `+0xF4`
  (`0x82E354 8D BE F4 00 00 00`) and stores the squared length of that product's translation (`+0x124`..`+0x12C`,
  `0x82E37F D9 86 2C 01 00 00 D9 86 28 01 00 00 D9 86 24 01 00 00`) as `m_scaleSq` `+0x88`
  (`0x82E3A2 D9 9E 88 00 00 00`), or copies the parent's `+0x88` for an attached model (`0x82E36F 74 0E F6 40 04 01 75
  08 D9 80 88 00 00 00`). The DLL reads the translation row of `+0xB4` (`+0xE4`) as the model's position and uses it
  only where its squared distance to the camera matches `+0x88` within 2% (at least 1 yd²), so attached models and any
  other mismatch keep the screen's line. These runs and `0x81FB18 8B F1` are checked at install; on a mismatch the log
  says the models are fogged by one line. Bytes from the 12340 image; offsets match wowdecomp `M2Model.h` and
  `CM2SceneRender.h` (LuxVelum names the function at `0x82E0C0`, which wowdecomp and the bytes show is
  `HasDeferredSequence`).
- M2 unfogged batch. The batch is `esi` throughout `0x81FB10` (`0x81FB18 8B F1`; wowdecomp
  `CM2SceneRender::SetupLighting`); seven calls reach it. It reads the material (`0x81FB58 8B 8E 98 00 00 00`), takes
  mode 0 when its flags have 0x2 (`0x81FB61 F6 01 02`) or the lighting's fog scale is not above 0, and otherwise the
  table entry of the blend mode at material `+2` (`0x81FB77 0F B7 49 02`). Mode 0 jumps
  (`0x81FB86 3B C3 89 86 80 00 00 00 0F 84 92 01 00 00`) to `0x81FD26 53 DD D8 E8 62 36 05 00 83 C4 04`, the upload
  `0x873390(0)` (`CShaderEffect::SetFogEnabled`) with `ebx` = 0, and `0x81FD2E 83 C4 04` pops its argument.
  The upload (`55 8B EC 83 EC 10 83 7D 08 00 74 5D`) with 1 sets vertex c30 from the setter's stored constants at
  `0xD43068` (`0x8733C6 68 68 30 D4 00 6A 1E 6A 00 FF D2`, written at `0x87327F A3 68 30 D4 00`); with 0 it sets c30 =
  (0, 1, 1, 0), fog 1 at every depth. The fog table `0xA45390` has no entry for blend mode 7 (the eighth dword is 0), so
  the DLL gives the unfogged batch a colour only for modes 0 to 6 (lighting, lighting, lighting, black, black, white,
  grey). Bytes read from the 12340 image (timestamp `0x4C2452FE`); the setter is called only from `0x7A84BA`, `0x7A9B35`
  and `0x81FD15`, as LuxVelum's reading of the same image reports, which was not repeated here.
- M2 fog setter. `0x873210` (`55 8B EC 83 EC 14 83 3D 20 30 D4 00 00`) writes the colour's bytes +2, +1 and +0 over
  255 (`0x873225 8B 75 14 0F B6 46 02`, `0x873242 0F B6 4E 01`, `0x873254 0F B6 16`) to pixel c2 and builds vertex
  `c30 = (−1/(end − start), end/(end − start), exponent, 0)` from the start and end (`0x873263 D9 45 0C D9 45 08 D8
  E9`) and the exponent (`0x87328C D9 45 10`). The client's M2 and WMO shaders fog by planar view depth, `oFog =
  min(pow(max(c30.x·z + c30.y, 0), c30.z), 1)`, blending `lerp(c2, colour, fog)`. c2.w is the alpha-test reference,
  so the DLL changes the colour only through the setter's argument; each WMO render resets its fog cache.
- Weather fog. `0x78AE20` draws weather either with its own grey fog and a vertex fade (`0x78A7C7`) or with the Gx
  fog set to 0x80808080 from 70 yd (`0x7893B5`) to 75 yd (`0x7893C6`); no weather draw reads the zone fog.
- Extensions.dll. Ascension's Extensions.dll (TimeDateStamp `0x6ABAD5C2`, read statically) detours the glare pass
  `0x7F0870` (7 bytes; it then draws a second moon), the LightParams getter `0x7EB180` (it multiplies the glow by its
  `ambientGlow` CVar, so the glow can exceed 1), the light blend `0x7F3230` and M2 and DayNight functions. None
  touches `0x4F9170`, `0x81FD15`, `0x873210`, `0x4F9213`, `0x4F9281`, `0x4F8770`, `0xD38C2C` or the FFX code, or
  overlaps a byte run checked before the M2 unfogged batch hook; at `LogLevel=2` the log says what `0x7F0870` begins
  with. The runs of that hook (`0x81FB18`-`0x81FD30`, `0x873390`, `0x8733C6`, `0x87327F`) and its call `0x81FD29` were
  not checked against it; when one differs the log says so and the hook stays off.
- Screen effects. FFX end runs the current effect `[0xD45780]` when the `ffx` CVar (`[0xD45774]`, int at `+0x30`)
  and the effect's own CVar (`+4`) are on. The glow effect `[0xB74364]` keeps `ffxGlow` there (`0x8BFEDB`);
  `0x4F8770` feeds it the DayNight glow (`0xD38C2C`) as the additive weight of `lerp(screen, blur, other) +
  g·blur²`, where `other` is the screen effect's own blend amount, which the fog leaves as is.
  The ghost effect is `[0xB74368]` (`FFXDeath`, vtable `0xA418D8`, stored at `0x7EA274` by its constructor).
- Glow feed. The world frame callback `0x4FAF90` rewrites `0xD38C2C` from the light blend every world frame before
  the world render. There `0x4F8F3D`, the only call of `0x4F8770`, feeds the glow effect while it is current: it
  turns the glow into a byte with the +512.0 trick (`0x4F878E`–`0x4F87AC`, floor(255·g) mod 256, so 1.1 gives 24) and
  passes {underwater, glow byte, blur byte} with id 3 to SetParam (`0x4F883C 8B 40 10 52 6A 03 FF D0`), slot
  `0xA941D8` of the glow vtable `0xA941C8` (stored at `0x8BFE98 C7 03 C8 41 A9 00`). SetParam `0x8BFDE0` (`55 8B EC 8B
  45 0C 8B 10 89 51 2C 8A 50 04 8A 40 08`) stores the D3DCOLOR {B = G = R = blur, A = glow} at `+0x30` of pass [2] in
  the clear-view list at `+0x08` (`0x8BFE14 8B 41 10 8B 48 08`, `0x8BFE21 89 51 30`) and the underwater list at
  `+0x1C` (`0x8BFDF2 8B 71 24 8B 76 08`, `0x8BFE08 89 7E 30`), and returns with `ret 8` (`0x8BFE26 C2 08 00`). A list
  is {capacity, count, array}; pass [2] is the composite (vtable `0xA94294`, stored at `0x8C2206 C7 06 94 42 A9 00`),
  which hands that colour to its draw (`0x8C28A1 83 C6 30`). `0x4F8F3D` precedes both liquid pass calls, so when the
  liquid pass returns the byte holds this frame's value. The ghost composite `0x7E87B0` reads `0xD38C2C` itself. The
  glow override requires these byte runs and `0x4F9286`, and each frame an effect graph with these vtables.
- FFXGlow. The shader loader `0x684970` accepts only BLS version `0x10003`, so Ascension's ps_3_0 `FFXGlow` falls
  back to ps_2_0, `lerp(screen, blur, v0.z) + blur²·v0.w` with the pass colour as `v0`. Every FFX pass end rebinds
  the default target (`0x8C15A7 8B 01 8B 50 5C 6A 00 6A 00 6A 00 FF D2`), so the composite draws to the back buffer.
- After the frame effects. After FFX end the world render only runs `0x747AE0` (`A1 68 13 CA 00`, clearing flag
  `0x1000` along `[0xCA1368]`) and returns (`0x4F9286 E8 55 E8 24 00 5F 5E 8B E5 5D C3`); names and icons follow
  (`0x4FB042 E8 F9 A0 2E 00`). Early returns skip FFX end and the world-done hook, and with them the grading, which
  requires `0x4F9286`, `0x747AE0`, `0x4FB042` and `0x8C15A7`. None of these guarded bytes is one the hooks patch.
- Light params slots. `0x7EB180` returns a light's `LightParams` for a slot (`Light` record `+0x1C + 4·slot`).
  For each light, `0x7EE510` takes slot 0 and, while the storm weight `[0xD38B88]` is above zero, blends in
  slot 2 by it (`0x7EC220`). The DayNight update sets that weight to `min(1, 4·[0xD38B4C])` (`0x7F3995`); the
  weather update writes `[0xD38B4C]` (`0x784A01`). When `[0xD38B58]` holds a slot, the light blend `0x7F3230`
  uses it instead (`0x7F346F`). `0x7ECEC0` stores it from the current `ScreenEffect` row (`+0x1C`, called at
  `0x4F712D`; values above 7 become −1) and `0x7ECEE0` clears it. In CoA's `ScreenEffect.dbc` the ghost effect
  (ID 1) and the other death-style effects use slot 4; a few event effects force slots 0, 1, 2, 3 or 5.
- Current map. `DayNight::s_mapId` `[0xD38AC4]` is stored by `DayNight::LoadMap` `0x7F2790` (`A3 C4 8A D3 00` at
  `0x7F27A1`, the argument of `CMap::LoadMap` `Map.cpp:3040`), the same map the light tables are loaded for, and
  is not cleared on unload. `World::QueryMapId` `0x77F080` returns the map's own copy `[0xADFBC4]`
  (`A1 C4 FB AD 00 C3`), which `Map.cpp:709` resets to −1 on unload. The earlier source `[0xAB63BC]` is the
  loading screen's `s_simpleMapID`: the world-transfer loading screen `0x40AD50` stores its map argument there
  (`0x40AD56`, `A3 BC 63 AB 00`) and `0x40AE0A` and `0x40AECF` set it to −1 for the ship and zeppelin screens, so
  it is not the world's map. Bytes checked in the 12340 image (timestamp `0x4C2452FE`). In-game logs showed map 0
  in Elwynn Forest with the old address; the value after a zeppelin ride is not yet confirmed in game.
- Camera focus. The world render takes the world position it hands to the world update from the object the active
  camera follows: `0x4FAAA0` (`8B 8F 20 7E 00 00 83 79 48 00 75 13 85 DB 74 0F`) takes the object's position when
  `[camera + 0x48]` is 0 and the object exists, else the camera position (wowdecomp `WorldFrame.cpp`:
  `position = (m_camera->m_model || !target) ? camPos : target->GetPosition()`), and calls `0x7831A0` with it
  (`0x4FAADF`). `0x7831A0` hands it to `World::PrepareAreaOfInterest` `0x780860` (`0x783209`), which first stores it as
  `World::s_currentWorldPos` at `0xCD7778`–`0xCD7780` (`0x780871`, `A3 78 77 CD 00 8B 4F 04 89 0D 7C 77 CD 00`;
  `0x78087F`, `8B 57 08 89 15 80 77 CD 00`; wowdecomp `World.cpp`, `// STATIC: 0x00CD7778`). Bytes checked in the 12340
  image (timestamp `0x4C2452FE`). The DLL reads the focus there while both stores match, and the camera position
  otherwise (the log says which). It differs from `DNInfo.m_playerPos` `[0xD38B0C]` on a mount or vehicle the camera
  follows instead of the player; not seen in game.
- Far clip. The clamp `0x780770` is cdecl `float(float farclip, int mapId)`, result in ST0, caller pops; it
  bounds the value to `[0xA3E708]` (183.33) .. `[0xA3E710]` (1583.33). Its calls at `0x780810` (in the
  `farclip` CVar setter `0x780800`, also reached from Extensions.dll on zone changes) and `0x781444` (map load
  `0x781430`) are rare, so the hook re-reads the INI on every call.
- Present. The D3D9 backend presents through the device at Gx `+0x397C` (`0x6A3584`, `0x6A7724`), which is the
  wrapper, so every frame passes through its `Present`.
- Input. `GxWindowClassD3d` and `GxWindowClassD3d9Ex` share the window procedure `0x6A0360`, which hands keyboard
  and mouse messages to the Gx input callback. The message pump's pre-filter `0x86CB00` acts only on the client's
  own dialog windows, and DirectInput only enumerates game controllers (`0x870725`), so keyboard and mouse
  reach the chained window procedure. The client draws its own D3D cursor (`0x6A009C`, `0x6A058E`), so ImGui
  leaves the cursor alone.

- Texture filtering. Read from the wowdecomp reconstruction of the 12340 client, not yet checked against the
  binary's bytes: the `textureFilteringMode` CVar sets the filter mode and anisotropy (`0x4B61C0`, `0x4B6230`) that
  `TextureCreate` (`0x4B8C80`) gives a texture only when its caller passes `defaultFilter` = 1, as the M2 textures
  do. `CMap::LoadTexture` (`0x7D9990`), which loads the terrain layers (`CMapArea`), the WMO materials and the detail
  doodads, passes 0 with `GxTex_LinearMipLinear`, so those stay trilinear at any Texture Filtering setting. The
  override needs no client address: it acts on the `SetTexture` and `SetSamplerState` calls the game makes through
  the wrapper, and the client never reads a sampler state back or records a state block (`CGxDeviceD3d`).
- Game clock. Read from the `Wow-Base-RDP.exe` image (timestamp `0x4C2452FE`) and the wowdecomp reconstruction. The
  day fraction `0xD38B04` is `DayNight::g_dnInfo.m_dayProgression`; the world frame rewrites it every frame from
  `CGameTime::GameTimeGetDayProgression` (`0x76CFF0`) on `g_clientGameTime` (`0xD37F98`), whose `UpdateTime`
  (`0x7E2730`) loads it at `0x7E273F` (`B9 98 7F D3 00`). The progression is
  `(now - [clock+0x3C]) * 0.001 * [clock+0x30] + [clock+0x44]`, with the elapsed time 0 while `[clock+0x40]` is 0
  (`0x76CFF7 80 7E 40 00`, `0x76D007 2B 46 3C`, `0x76D024 D8 4E 30 D8 46 44`). `CGameTime::GameTimeSetTime` (`0x76D810`,
  `55 8B EC 83 EC 20 8B 45 08 53 56 8B D9 83 7B 24`; `this` in ecx, the time and a tick flag on the stack,
  `0x76D8FA C2 08 00`) stores the hour at `+4` and the minute at `+0`, steps one minute back and ticks, which sets the
  tick time, the running flag and the base minute. Pinning the clock writes the minute, hour, fractional minutes
  (`+0x34`), running flag and base minute each `Present`; resuming calls `GameTimeSetTime` once with the pinned time.
  The server's `SMSG_GAME_TIME_UPDATE` ticks the clock through `GameTimeSync`, so the pin is rewritten every frame. Maps
  with a time of day override and ghosts in the spirit realm ignore the clock (`CGWorldFrame` at
  `WorldFrame.cpp:1588-1609`).
- Not used. `0xD38B98` is fog group 0's exponent, which Extensions.dll overrides (group 0's end is `0xD38B94`), and
  `0xD38C9C` is a near-constant model lighting direction, not the visible sun, so the fog's light direction
  follows the sprite positions.
