# Engine notes: shadows, lights and interiors

- Native world shadows. The 12340 image registers the map-shadow callbacks at `0x7BD3A0`: matrix construction
  `0x7BAC10`, cascade setup `0x7BAFD0`, caster gathering `0x7BD200`, and rendering `0x7BBC50`. Exterior shadow quality
  is `[0xD43154]`; `[0xB1D51C]` means its resources need rebuilding. Qualities 1 and 2 supply the dynamic character
  map; qualities 3 and 4 add three environment caches, and quality 5 updates cascaded environment maps. The default
  character extent is 20 yd (`0x875E6E`); environment extents are 40, 160 and 640 yd (`0xB1D520`). Caster gathering
  traverses map chunks and tests their shadow frusta (`0x7BC490`, `0x7BCC00`, `0x7BC890`, `0x7BCF20`), so visibility
  includes geometry outside the camera image, within the client's loaded and culled shadow scene.
  `0x8750B0` constructs four view-space-to-shadow transforms, packs three float4 rows each at `0xD43348` (the first
  store is `D9 1D 48 33 D4 00` at `0x87526B`), and uploads all twelve rows at `0x87450A`. It inverts the current Gx view
  (`0x7BAE25`), builds the light view, and applies a Y flip and a depth scale of 1/4000 (`0x875197`, `0x7BC105`), which
  the client keeps in `CShadowCache::s_shadowScale` `[0xD431C8]` (`D9 05 C8 31 D4 00` at `0x8751A3`) and the hook checks
  before it reads the maps. Both final XY axes map to UV with `0.5*x + 0.5`; Z is normalized linear light-view depth.
  The constant receiver biases are 0.4 yd for the character and first environment map, 0.8 yd for the second and 1.6 yd
  for the third (`0x7BAF4E`–`0x7BAFBE`), with no surface-normal dependence. The native direction comes from
  `[[0xCE04A8] + 0x7C]`, has its Z multiplied by five and capped at -1.2, and is normalized before storage at `0xD43180`
  (`0x7BB570`–`0x7BB628`). It points from the light into the world; volumetric direct scattering reverses it. This
  direction follows the client's surface-shadow lighting, not the visible celestial sprite: `DayNight::SetDirection`
  `0x7EEA90` takes it from fixed tables, pointing along azimuth 225° with a polar angle of 127° at midnight and noon and
  110° at 06:00 and 18:00. After the Z scale and cap the maps are therefore always cast from 52–56° above the horizon,
  from azimuth 45° where the sun and moon also stand (`0x7EECC0`), whatever the sun's or moon's elevation. The optional
  sprite-centred god rays remain a separate effect. Texture handles are `[0xD43250 + 4*hardwareComparison]` and
  `[0xD43290 + 0x3C*cascade + 4*[0xD432C8 + 0x3C*cascade]]`, with hardware comparison selected by `[0xD43014]`.
  A texture resource holds its Gx texture at `+0x44`, or its cache at `+0x5C` holds the Gx texture at `+0x18`
  (`0x4B6CB0`–`0x4B6D80`); Gx `+0x38` is the D3D texture passed to `SetTexture` (`0x6A492E`, `0x6A88D6`). Native
  format 11 is `R32F` (`0xA2F81C`), while format 12 explicitly creates `D24X8` depth textures (`0x6A2C62`,
  `0x6A2D01`). The shipped `ShadowMapSL.bls` pixel shader writes `max(lightViewZ/4000, 0)` to red. The shipped
  `Terrain2_pcf.bls` uses `texldl` with `(0.5*XY+0.5, Z, 0)` for hardware depth comparison; the native texture flags
  select linear minification and magnification with no mip filtering for that path (`0x875DC1`, `0x6A4944`).
  The terrain pixel shaders (`Terrain1`, `Terrain2` and `Terrain3_ps_3_0.bls`, disassembled with `fxc /dumpbin`
  from the copies in `tests/shaders`) end in `mad r, lit, 0.3, 0.7` and multiply the diffuse texture by it: shaded
  ground is 0.7 of lit ground, and the specular term is multiplied by `lit`. `Terrain1` takes `lit` from the alpha
  map's baked shadow alone. `Terrain2` (one map) takes the smaller of that and `1 + fade·(taps − 1)`, where `taps` is
  the mean of five `tap ≥ z` comparisons at `0.5·XY + 0.5` and at the offsets in `c3`, `c5`, `c7` and `c9`, and
  `fade` is `saturate(3.4138 − 3.4483·max(|x|, |y|))`. `Terrain3` (four maps) takes the smaller of the character
  map's result and the first of the near and middle maps with `max(|x|, |y|) < 1`, else the far map faded by
  `saturate(11 − 11.11·max(|x|, |y|))`. `CShadowCache::InitPcfOffsets` `0x8742E0` fills eight offsets at `0xD431D0`
  from the shadow size `[0xD43150]`: `(0.8, −1)`, `(−0.2, −0.8)`, `(0.2, −0.6)`, `(1, −0.4)`, `(−0.6, −0.2)`,
  `(0.6, 0.2)`, `(−1, −0.4)`, `(−0.4, −0.6)` texels (`ShadowCache.cpp:306-345` in wowdecomp), and
  `CShadowCache::SetShadowMapTerrain` `0x874660` uploads them to pixel registers 3 to 10 (`0x8746A5`,
  `6A 08 68 D0 31 D4 00 6A 03 6A 04`). The surface light pass repeats the five taps of `c3`, `c5`, `c7` and `c9` with
  the texel of the character map it acquired; it reads none of these addresses. The WMO, detail doodad and model
  shaders that `SetShadowMapGenericGlobal` and `SetShadowMapDetailDoodad` serve were not disassembled.
  Capture checks the image and relevant instruction bytes, the live formats and matrix values, and texture device
  ownership. It retains D3D references only for the fog draw, releases them on every exit, and falls back when the
  native maps are unavailable. These static contracts and offline tests do not establish in-game visual alignment.
- Terrain heights. The terrain query of the shadow maps, `0x7BCF20`, reads the map's area table at `0xCE48D0`
  (`0x7BCF9B 8B 04 85 D0 48 CE 00`) at `64·(row >> 4) + (col >> 4)`, the chunk row counted along world −X and the
  column along −Y in 33.33 yd steps from 17066.67 yd. It skips an area whose asynchronous load at `+0x70` is set
  (`0x7BCFAA 83 78 70 00`) and takes the chunk at `+0xBC + 4·(16·(row & 15) + (col & 15))`
  (`0x7BCFC1 8B 84 B0 BC 00 00 00`). `CMapChunk::GetVertexPosition` `0x790520` places vertex `i` at the offsets of
  `0xD25498` from the chunk's top-left corner at `+0x7C` (`0x790534 D8 41 7C`), its height `[+0x11C][i]` plus the
  corner's Z (`0x79054C 8B 81 1C 01 00 00`). The vertex grid `0x7C3C60` lays out the 145 heights as nine rows of nine
  outer vertices 4.17 yd apart, each row but the last followed by eight centre vertices, so outer vertex `(r, c)` is
  index `17r + c` at `(−4.17r, −4.17c)` from the corner. The fog reads a chunk only when its corner lies at its row
  and column. The heights point into the tile's file buffer and need not be 4-byte aligned (in Dun Morogh, chunk
  674/531 on 2026-11-02 had them at `0x36ECCD2E`), so only their range is checked; an alignment test once left
  whole tiles out of the terrain shadows and the snow. The shadow map render `0x7BBC50` draws WMO groups and M2
  batches only; the terrain queries `0x7BCF20` and `0x7BCC00` walk the chunks for the doodads on them, so the client's
  shadow maps hold no terrain.

- World lights. `0x4F90EC` loads the world M2 scene `[0xCD754C]` and passes it to the opaque M2 pass. The
  point-light registration `0x834C70` allocates a 64-by-64 pointer table at scene `+0x24`, hashes the light's
  world X/Y in 20-yard cells and inserts it into a null-terminated list. A light holds its scene at `+0`, type at
  `+8` (1 = point), world position at `+0xC`, diffuse RGB at `+0x3C`, constant/linear/quadratic attenuation at
  `+0x54`, enabled state at `+0x60`, the address of its preceding link at `+0x64` and the next light at
  `+0x68`; removal `0x834AB0` and the setters `0x835690`/`0x8356F0` maintain the links. Animated M2 positions
  are already transformed to world space before the setter (`0x828AF4`). The diffuse already includes the
  animated intensity and model scale (`0x8305B9`–`0x8305FE`) and is uploaded unchanged (`0x835527`,
  `0x6A462F`). The attenuation is uploaded as `D3DLIGHT9::Attenuation0/1/2` (`0x835539`, `0x6A46AC`) with the
  fixed range 10000 (`[0xA2F95C]`), so the 200-yd cap on a fog light's sphere and the eight-light selection are
  the fog's own policy. No native spotlight cone has been established.
  Registration skips a disabled light (`0x834C79`, `83 7E 60 00`) and the enable setter `0x8356F0` re-registers or
  unlinks it (`0x835716`, `0x835720`–`0x835740`), so the table holds only enabled lights.
  Lights carry a frame stamp at `+4` that the client writes only when the light's model is drawn (`0x828B9C`), and
  the map light query `0x81E400` disables every light with a stale stamp through `0x8356F0`, so a torch that leaves
  the frustum is unlinked from the table the fog walks; the `je` at `0x81E548` is the branch that skips that
  disable call (St0ny's AIO WoW EXE Patcher No. 70 "lightstay" turns its opcode `74` into `EB` at file offset
  `0x41D948`, which its patch table records as holding `74` in the stock exe; with the image base `0x400000` and
  `.text` at RVA `0x1000` for raw offset `0x400`, that file offset is VA `0x81E548`). `LightStay=1` writes the same
  byte in memory at start-up, after `EngineHooks=1` passed the image check, when the opcode is `74` or `EB` and the
  block the `je` skips (rel8 5..64) holds a `call` to `0x8356F0`; the bytes around the branch have not been
  recorded from a disassembly, only this structure, so the guard is looser than the byte guards of the other sites
  and the patcher itself lists No. 70 as untested. Lights whose model is not drawn then keep their last position
  and colour; removal of the model still unregisters them (`0x824D30`).
  The stamp is the M2 scene's frame counter at `+0x14`, which the scene animation `0x821A20` advances first
  (`0x821A2D`, `83 46 14 01`). The world scene render `0x79A870`, reached from the world render at `0x4F909F`
  through `0x77EFF0`, animates the scene at `0x79AC13` before it draws, so by the opaque M2 pass `0x4F911D`, where
  the fog captures its lights, every model queued for drawing this frame has stamped its lights: `AnimateST`
  `0x828A00` writes `[[model+0x28]+0x14]` to each light's `+4` (`0x828B88`, `0x828B9C`, `89 46 6C`), and the map
  light query compares the same two words (`0x81E53F`, `8B 41 04 8B 55 FC 3B 42 14`). Doodads are queued only
  within their fade distance, by size: up to 1, 4, 15 and 100 yd across they fade out over the last 5, 10, 15 and
  20 yd before 30, 100, 200 and 750 yd, the middle three scaled by the environment detail (`0x78F570`,
  `[0xADF3A0]`), and larger ones at 1250 yd.
- Spell particles. `CParticleEmitter2::Render` `0x97EA60` is a thiscall with three stack arguments (frame of
  reference, vertex buffer, first-in-batch) that returns with `ret 0xC` (`0x97EAFF`). It resets the emitter's world
  bounds at `+0x218` (`0x97EA81`), returns early when the live list count `+0x50` is 0 and clears the rendered count
  `+0x1C` (`0x97EABA`); otherwise the vertex build `0x97E580` grows the bounds over the rendered particles, transforms
  them back to world space and stores the rendered count. The M2 renderer calls it from two sites. The single draw
  `0x8214E0` keeps the scene renderer in ESI and its current element `[esi+0x50]` holds the emitter at `+0x18`
  (`0x8214E7`, `8B F1 8B 46 50 57 8B 78 18`); the call is at `0x821633` (`E8 28 D4 15 00`, ECX = EDI), guarded from
  `0x821623` (`8B 56 60 8B 82 74 01 00 00 6A 01 6A 00 50 8B CF`, its arguments and ECX). The batched
  draw `0x821100` reuses its third argument slot `[ebp+0x10]` as the cursor into the element index list and indexes
  the element array `[ebp+0xC]` by 0x44 (`0x821411`, `8B 55 10 8B 02 8B 55 0C 8B C8 C1 E1 04 03 C8`) for the emitter
  at `+0x18` (`0x821420`, `8B 74 8A 18`); the call is at `0x82143F` (`E8 1C D6 15 00`, ECX = ESI), guarded from
  `0x82143C` (`51 8B CE`). An element's model is at `+4` (`0x821169`, `8B 4F 04`), a model's scene at `+0x28`
  (`0x824141`, `8B 56 28`) and its shared data at `+0x2C`, whose file name starts at `+0x3C` (`0x8245BE`,
  `8B 46 2C 53 57 83 C0 3C`). The emitter's blend is at `+0xD0` and its material flags at `+0xD4`
  (`0x8214F0`–`0x8214F9`); the model loader `0x832EA0` maps the file's blend 4 (add) to 3 and 3 (no-alpha add) to 10.
  The colour track pointer is at `+0xD8` with the value count at `+8` and the values, RGB floats 0..255, at `[+0xC]`
  (`0x9795DA`); flag `0x10` at `+0x134` replaces them with the three colours at `+0xF4` (`0x979642`, `0x979652`). The
  alpha track, fixed16 values in the same layout, is at `+0xDC`, scaled by `+0x130` (`0x979F01`, `0x979F0F`,
  `0x9794F7`). `0x82143F` and `0x821633` are the only calls to `0x97EA60` in the image (a byte search). The hook
  replaces both calls with thunks that call the original, then read the emitter after its bounds were built, and
  installs only when every recorded byte above matches. Particles draw after the fog's light capture, so a frame's spell
  lights reach the fog on the next frame. The emitter's transform `m_xform` is at `+0x184`
  (`CParticleEmitter2::UpdateXform` `0x97AC20` assigns it at `0x97AC7E`, `8D 8E 84 01 00 00`), so its translation, the
  emitter's origin, is at `+0x1B4`. `CParticleEmitter2::Update` `0x97EB10` copies that origin to `+0x1D0` before it
  takes the new transform (`0x97EB57`, `8B 86 B4 01 00 00 89 86 D0 01 00 00`), so the two differ by the emitter's travel
  over its last update. The model passes its bone matrix times the scene's inverse view as the transform
  (`M2Model.cpp:5797-5804` in wowdecomp), a world-space matrix; with a frame of reference and without flag `0x200` the
  transform is relative to that frame (`0x97AC51`), which the reading rejects by requiring the origin within 5 yd of the
  world bounds. A travel of more than 10 yd (the first update, a teleport) counts as none.
- Spell meshes and textures. The M2 draw `0x823130` dispatches on the element type through a jump table
  (`0x823A6C`–`0x823A81`); type 0 calls `CM2SceneRender::DrawBatch` `0x8203B0` at `0x823A83` (`E8 28 C9 FF FF`,
  ECX = ESI = the scene renderer), its only call in the image, and the batch draw returns with a bare `ret`
  (`0x820615`). The batch draw stores the element's batch `+0x28` and skin section `+0x2C` at renderer `+0x88` and
  `+0x90` (`0x8203D8`) and its material, the data's material array `[+0x74]` indexed by the batch's `+0xA`, at
  `+0x98` (`0x8203ED`); a material's blend is the word at `+2` (`0x82021F`), 3 no-alpha add and 4 add. The renderer
  holds the model's data at `+0x48`. The batch colour is the model's diffuse `+0x1A0` (`0x8201E9`) times, when the
  batch's colour index `+8` is below the data's colour count `+0x48`, the current value `+8` of the model's colour
  `[+0xA0]` at a stride of 0x20 (`0x82023F`, `0x820251`); the element's alpha is at `+0xC`. The first texture is the
  model's texture `[+0xA4]` at the data's texture combo `[+0x84]` indexed by the batch's `+0x10`, bounded by the
  texture count `+0x50` (`0x81F4E6`–`0x81F508`). A section's bone is the data's bone combo `[+0x7C]` at the
  section's `+0xE` (`0x820486`); the bone matrices `[model+0x98]` map model space to view space and the scene's
  inverse view is at `+0xC4` (`0x828AC2`, the light placement in `AnimateST`), and the section holds its bounds
  centre at `+0x20` and radius at `+0x2C` (the M2 skin layout). A `CTexture` holds its `CGxTex` at `+0x44`
  (`0x4B6D4B`), which holds the Direct3D texture the device binds at `+0x38` (`0x6A492E`); textures are created in
  the managed pool (`0x6A2C00`), and an emitter's texture is at `+0x128` (`0x821563`). The tint locks the smallest
  mip level of 4 to 16 texels a side read-only, once per texture, and only for an object whose interface table
  matches a texture the client created through the wrapper.
- Interiors. `0x795D40` stores the camera's WMO instance at `[0xCD87A4]`, its active group IDs at `[0xCDB0DC]`
  and their count at `[0xCDB0D8]`. The instance's root is at `+0xF4`; the root's loaded flag is `+0x1E0`, its
  group count `+0x1F4` (set at `0x7D7F18`, bounded at `0x7AE467`) and inline group pointers start at `+0x1F8`
  (`m_mapObjGroupArray[512]`, so the group count is accepted up to 512);
  group `+0x198` bit 0 means loaded (`0x7AEA80`). The client's camera-fog query at `0x7A11C7` accepts an interior
  group when its `+0x30` flags have neither bit in `0x48` set. Day/night fog update `0x7F17B5` writes the
  transition weight to `[0xD38B9C]` at `0x7F1931` and from `0x7F1955` blends the outdoor fog toward the WMO fog,
  so the stock fog inputs already hold the blended colour, start and end.
- Capture guards. Before reading the light and interior inputs, the module checks the image timestamp and base
  and the instruction bytes at `0x4F90EC`, `0x834C8D`, `0x834D3C`, `0x835539`, `0x7A11B0`, `0x7A11C7`,
  `0x7AEA83` and `0x7F1931`. Reads are SEH-guarded with pointer, span and count limits (512 nodes per bucket,
  links checked against their owner); no client references survive the capture. A disabled or non-point node is
  skipped and counted, a walk beyond 8192 nodes stops as truncated, and a damaged link, a table that changed during
  the walk or a read fault end the walk; in each case the lights read before it stay usable and the reason is
  logged once. The interior inputs are read after the walk whatever it returned and kept when their reads were
  consistent; a read fault leaves them exterior. An unsupported client or an out-of-range camera gives an empty
  result. `LocalLights=0` skips the point-light walk.
- Light grid. The 4096 buckets at the scene's `+0x24` are the 64 by 64 `CM2Scene::m_lightGrid`: a light's bucket is
  `x + 64·y` with `x`, `y` = `floor(position·0.05) & 63` (`M2Light.cpp:150`, `s_lightGridScale`; the client's own
  `CM2Scene::SelectLights` `0x81E400` visits the cells around a model's sphere with the same cell formula and wraps at
  64). The walk visits every cell in rings around the camera's cell, nearest ring first, so the 8192-node limit drops
  the lights farthest from the camera, not those in the later buckets. It still covers all 4096 cells, because a light's
  reach (up to 200 yd) lights surfaces far from the camera. Candidates are ranked by a priority computed once when the
  candidate is ranked, not at each comparison. `CM2Light::Link` `0x834C70` multiplies both coordinates by `[0xAF59D4]`
  (`0.05`, `CD CC 4C 3D`; `D8 0D D4 59 AF 00`), floors them, masks with 63 (`83 E7 3F C1 E7 06`, `83 E1 3F`) and adds
  `64·y` to `x` (`03 F9`).
