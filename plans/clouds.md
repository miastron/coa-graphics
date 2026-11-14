# 6.5 Volumetric clouds (from the friends-graphics review, 2026-11-11; unbuilt, read from code and docs)

We have no clouds. `..\coa-graphics-similar projects\friends-graphics` (a fork of `modern-wow-renderer`) ray-marches a
cloud deck the owner finds very good. Nothing was measured.

- **Licence first.** Neither repository has a LICENSE file, and this project is GPLv3. No code is copied: either a
  clean-room implementation from the published design (Nubis-style layered noise, dual-lobe Henyey-Greenstein,
  multiple-scatter octaves, powder term) or the author's written permission
  (`github.com/kasperfriend/friends-graphics`).
- **Design, from their code (`src/Effects/VolumetricClouds.cpp`, `docs/volumetric-clouds.md`):**
  1. A march into a half-float target at 20-100% of the screen (default 75%), upsampled with depth-aware weights; no
     temporal pass, interleaved-gradient jitter averaged by the upsample.
  2. A flat slab between two world heights, clipped by scene depth. 3D textures (shape 64^3, detail 32^3, a 512^2
     weather map); detail read only after a coarse probe hits; step length grows with distance.
  3. A light march of at most 8 `[loop]` iterations (`[unroll]` overflows 32 temporaries), lit by the client's sun or
     moon colour.
  4. Composited as `scene * transmittance + scatter` over the native sky, before the fog composite, so fog, halo and
     god rays see the clouds; the sun and moon sprites must show through.
  5. Weather: native rain, snow or sand pushes coverage toward overcast over about 18 s, clears over about 35 s. One
     global look first; per-zone climates only if needed.
  6. Second stage: ground shadows and cloud-filtered god rays from a 512^2 top-down shadow map sampled 8 times along
     each fog ray (the "cloud shadows" of 6.4.2).
- **Already here:** INTZ depth including the multisampled copy, the camera and sun or moon vector, `wind_model`, the
  weather read, `noise_volume`, the full-screen triangle and the scene copy at world done; their disc tracker and
  light-state workarounds do not apply.
- **Their pitfalls:** shadow flicker (snap the map origin to texels), grey wash (unitless amount with a contrast curve),
  light blinking when the sun left the frustum (we use world-space light), banding (dither), sky classified from raw
  depth (`rawDepth >= (MaxZ + 1) / 2`), coverage stuck overcast after a teleport, the Death Knight start zone gives
  clouds no depth (expect a per-map off switch for custom Ascension maps).
- **Conflicts to check:** order against the early and late composites; the temporal history seeing moving cloud pixels;
  sun glow and god-ray masks assuming a bright open sky; SMAA and bloom on a noisy half-resolution march; keep it a
  separate pass (32 temporaries).
- **Cost and size:** unknown; add `clouds` to the pass timers and a `--scene` row first. About 1,500-2,500 lines, 2-4
  sessions. Off by default; look-changing. Last in the phase, under the governor of Phase 4 item 5.
