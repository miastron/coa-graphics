# Changes from upstream

CoAGraphics grew out of CoAVolFog, a fork ([Raz0r1337/coa-vfog](https://github.com/Raz0r1337/coa-vfog)) of
[jealous-sound/coa-vfog](https://github.com/jealous-sound/coa-vfog). Its changes are summarised here; the sections
after it say how each works and what is checked.

**Fixes to flickering and vanishing fog lights**

- **LightStay** (`LightStay=1`, on by default) keeps the client from switching off a light whose model was not drawn.
  It is the same byte as patch No. 70 "lightstay" of St0ny's AIO WoW EXE Patcher.
- **Steady light slots**: the eight slots are held with hysteresis instead of being re-ranked every frame, and a
  jittering table read no longer drops the whole capture.
- **Lights in view**: a light stays on at any distance while its sphere meets the view, not within a fixed distance.
- **Smooth swaps**: lights fade in and out over about a second when they take or give up a slot. A light entering from
  the edge of the view shines at once.
- **Fog in the rain**: where the Forever kit has no storm fog for a light, the clear fog stays when it rains.
- **Storm fog over water**: no bright lines on grazing water in noisy fog near point lights.
- **Cheaper fog lights**: shorter light spheres and no second density sampling in the lit march.

**New lights**

- **Spell lights** (`SpellLights`): glowing spell effects light the fog around them in their particles' colour, in
  slots of their own after the world's eight lamps (`SpellLightSlots`, 4 by default), won by the spells with most
  light on your character. `SpellLightsInFog=0` keeps them on the surfaces only, which saves most of their cost.
- **Lights on surfaces** (`SurfaceLights`, `SpellSurfaceLights`): the point and spell lights also light the ground,
  walls and models around them, without shadows of their own, and fill the shadows the game's shadow maps cast on
  the ground.
- **Lights follow their objects** (`LightsFollowObjects`): a lamp or fire the game stops drawing (beyond its fade
  distance, or hidden) takes its light with it.

**Shadows**

- **Light shafts are back** (`LightShafts`, `WorldShadows`): upstream removed them in a cost cut, and the sun or moon
  halo then shone through cliffs and terrain. They return in their own shaders, using a quarter to half of their former
  trace work.
- **Terrain shadows** (part of `LightShafts`): hills, cliffs and mountains block the sun or moon in the fog even outside
  the view, using the terrain the client has loaded around the camera.
- **Shafts without stipple**: the temporal filter averages the current jittered sun-shadow samples where it drops
  history, so the shafts do not sparkle when sun light dominates.

**Water and shores**

- **Shores and reflections**: the waterline washes in and out (`WaterShoreWaves`); shore foam has its own strength
  (`WaterShoreFoam`) and looks the same from any camera angle; sky reflections are fogged front to back, so night
  reflections are no brighter than the sky.

**Image quality** (all in the world viewport)

- **Anisotropic filtering** (`AnisotropicFiltering`, 8x by default): the game's Texture Filtering option never reaches
  the ground, buildings and grass, so their mipmapped textures are filtered anisotropically here.
- **Antialiasing, sharpening and bloom** (`Antialiasing`, `Sharpening`, `Bloom`): SMAA, a contrast-adaptive sharpen and
  a bloom halo, all off by default.

**Interface**

- **Target facing arrow** (`TargetArrow`): a small arrow on the rim of the target's ground circle points the way the
  target faces, as in the modern game.
