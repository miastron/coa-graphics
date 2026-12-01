#pragma once

namespace spell_surface_checks
{
using surface_light_checks::LitFrame;
using surface_light_checks::Scene;

constexpr D3DVIEWPORT9 kView = {0, 0, 768, 576, 0.0f, 1.0f};
constexpr float kCharacterAhead = 12.8f;
constexpr float kEyeHeight = 7.4f;
constexpr float kSpellHeight = 2.25f;
constexpr float kSpellDiffuse[3] = {0.7143f, 0.5636f, 0.9724f};
constexpr float kSpellAttenuation[3] = {1.0f, 0.0f, 0.1575f};
constexpr float kLampColour[3] = {1.5f, 0.3125f, 0.02276f};
constexpr float kLampAttenuation[3] = {0.0f, 0.7f, 0.03f};
constexpr Vec3 kLampFarFromTheSpell = {40.0f, -22.0f, 3.0f};
constexpr Vec3 kGroundUnderTheLampOnly = {40.0f, -22.0f, 0.0f};
constexpr uint32_t kNightAmbient = 0xFF183656;
constexpr uint32_t kNightDirect = 0xFF3C2C44;
constexpr uint32_t kLoggedNightAmbient = 0xFF243A46;
constexpr uint32_t kLoggedNightDirect = 0xFF182E42;
constexpr float kLoggedSpellDiffuse[3] = {0.5000f, 0.3945f, 0.6807f};
constexpr Vec3 kMoon = {0.394f, 0.394f, 0.830f};
constexpr float kOwnersSpellSurfaceLights = 0.5f;
constexpr float kOwnersSpellLightIntensity = 1.0f;
constexpr float kGrassAlbedo[3] = {0.08f, 0.15f, 0.04f};
constexpr float kPaleGroundAlbedo[3] = {0.40f, 0.36f, 0.30f};
constexpr float kBladeAlbedo[3] = {0.10f, 0.20f, 0.05f};
constexpr int kProbeCount = 4;
constexpr float kProbeDistances[kProbeCount] = {1.0f, 3.0f, 6.0f, 10.0f};
constexpr float kBladesNearest = kCharacterAhead - 4.5f;
constexpr float kBladesFarthest = kCharacterAhead - 2.0f;
constexpr float kBladesLeft = 1.5f;
constexpr float kBladesRight = 4.0f;
constexpr float kBladeThickness = 0.04f;
constexpr float kBladeWidth = 0.12f;
constexpr float kBladeHeight = 0.6f;
constexpr float kBladeRowSpacing = 0.5f;
constexpr float kBladeSpacing = 0.3f;
constexpr int kSettlingFrames = 3;
constexpr int kBladeColourTolerance = 2;
constexpr int kSixYards = 2;
constexpr int kTenYards = 3;
constexpr float kShareKeptAtSixYards = 0.25f;
constexpr float kShareKeptAtTenYards = 0.1f;
constexpr int kStepsSeenOnDarkGrassAtSixYards = 8;
constexpr float kBrightestAssumedAlbedo = 0.5f;
constexpr float kBlueOverGreenOnGrass = 1.3f;
constexpr float kBladeShareOfTheGround = 0.3f;
constexpr int kStepsOnGrassNearTheLoggedShield = 40;
constexpr uintptr_t kDimGlowModel = 0xD1;
constexpr float kDimGlowHeight = 0.5f;
constexpr float kDimGlowStrength = 0.18f;
constexpr float kDimGlowExtent = 1.66f;
constexpr float kDimGlowColour = 0.8f;
constexpr int kStepsSeenUnderADimGlow = 2;

struct Night
{
    uint32_t ambient;
    uint32_t direct;
    const float* spellDiffuse;
};

constexpr Night kEarlierNight = {kNightAmbient, kNightDirect, kSpellDiffuse};
constexpr Night kLoggedNight = {kLoggedNightAmbient, kLoggedNightDirect, kLoggedSpellDiffuse};

struct Lift
{
    float linear[3] = {};
    int steps[3] = {};
};

struct SpellFrames
{
    LitFrame unlit;
    LitFrame lit;
};

float LinearChannel(unsigned char onDisplay)
{
    return std::pow(onDisplay / 255.0f, kDisplayGamma);
}

void LinearSkyLight(const Night& night, const Vec3& normal, float sky[3])
{
    float ambient[3];
    float direct[3];
    UnpackColor(night.ambient, ambient);
    UnpackColor(night.direct, direct);
    const float facing = std::max(Dot(normal, kMoon), 0.0f);
    for (int channel = 0; channel < 3; ++channel)
        sky[channel] = std::pow(ambient[channel], kDisplayGamma) + std::pow(direct[channel], kDisplayGamma) * facing;
}

DWORD NightColour(const Night& night, const float albedo[3], const Vec3& normal)
{
    float sky[3];
    LinearSkyLight(night, normal, sky);
    DWORD packed = 0xFF000000u;
    for (int channel = 0; channel < 3; ++channel)
    {
        const float display = std::pow(std::min(albedo[channel] * sky[channel], 1.0f), 1.0f / kDisplayGamma);
        packed |= static_cast<DWORD>(std::lround(display * 255.0f)) << (16 - 8 * channel);
    }
    return packed;
}

DWORD BladeColour(const Night& night)
{
    return NightColour(night, kBladeAlbedo, {-1, 0, 0});
}

std::vector<SceneVertex> NightGround(const Night& night, const float albedo[3], bool withBlades)
{
    std::vector<SceneVertex> v;
    AddQuad(v, {-2000, -2000, 0}, {2000, -2000, 0}, {2000, 2000, 0}, {-2000, 2000, 0},
            NightColour(night, albedo, {0, 0, 1}));
    if (!withBlades)
        return v;
    int row = 0;
    for (float x = kBladesNearest; x < kBladesFarthest; x += kBladeRowSpacing, ++row)
        for (float y = kBladesLeft + (row % 2) * 0.5f * kBladeSpacing; y < kBladesRight; y += kBladeSpacing)
            AddBox(v, {x, y, 0}, {x + kBladeThickness, y + kBladeWidth, kBladeHeight}, BladeColour(night));
    return v;
}

Scene NightScene()
{
    Scene scene;
    scene.world = kView;
    scene.eye = Add(kGameLikeWorldOffset, {0, 0, kEyeHeight});
    scene.at = Add(kGameLikeWorldOffset, {kCharacterAhead, 0, 0});
    CameraRelativeLookAt(scene.eye, scene.at, scene.view);
    EngineProjection(static_cast<float>(kView.Width) / kView.Height, scene.projection);
    return scene;
}

Config OwnersConfig(const Config& saved)
{
    Config config = surface_light_checks::SurfaceConfig(saved, 1.0f);
    config.spellLights = true;
    config.spellLightIntensity = kOwnersSpellLightIntensity;
    config.spellSurfaceLights = kOwnersSpellSurfaceLights;
    config.decodeLightColours = true;
    return config;
}

void AddLight(FrameInputs& input, const Config& config, const Vec3& at, const float colour[3],
              const float attenuation[3], LocalLightSource source)
{
    LocalPointLight light;
    const Vec3 position = Add(kGameLikeWorldOffset, at);
    light.position[0] = position.x;
    light.position[1] = position.y;
    light.position[2] = position.z;
    for (int channel = 0; channel < 3; ++channel)
    {
        light.color[channel] = colour[channel];
        light.attenuation[channel] = attenuation[channel];
    }
    light.source = source;
    engine::SelectLocalPointLight(input.localLights, light, input.camPos, LocalLightUpload(config, input.mapId));
}

struct Lights
{
    bool spell = false;
    bool lamp = false;
};

FrameInputs NightInputs(const Night& night, Scene& scene, const Config& config, Lights lights)
{
    FrameInputs input = MakeInputs(scene.view, scene.projection, scene.eye, scene.at, scene.world);
    input.dayFraction = 0.0f;
    input.lightIsMoon = true;
    const Vec3 moon = Norm(kMoon);
    input.toLight[0] = moon.x;
    input.toLight[1] = moon.y;
    input.toLight[2] = moon.z;
    input.ambientColor = night.ambient;
    input.directColor = night.direct;
    if (lights.spell)
        AddLight(input, config, {kCharacterAhead, 0, kSpellHeight}, night.spellDiffuse, kSpellAttenuation,
                 LocalLightSource::Spell);
    if (lights.lamp)
        AddLight(input, config, kLampFarFromTheSpell, kLampColour, kLampAttenuation, LocalLightSource::World);
    return input;
}

template <typename MakeInputs>
LitFrame RenderSettled(Harness& h, Scene& scene, const Config& config, MakeInputs makeInputs)
{
    vf_test_set_config(&config);
    LitFrame frame;
    for (int settle = 0; settle < kSettlingFrames; ++settle)
    {
        FrameInputs input = makeInputs();
        const unsigned before = vf_test_surface_light_draws();
        h.BeginFrame();
        h.DrawScene(scene.eye, scene.view, scene.projection, scene.world);
        const char* skip = nullptr;
        frame.rendered = vf_test_render(&input, &skip) != 0;
        frame.image = Capture(h.dev);
        h.dev->EndScene();
        h.dev->Present(nullptr, nullptr, nullptr, nullptr);
        frame.draws = vf_test_surface_light_draws() - before;
    }
    return frame;
}

LitFrame RenderNight(Harness& h, const Night& night, Scene& scene, const Config& config, Lights lights)
{
    return RenderSettled(h, scene, config, [&] { return NightInputs(night, scene, config, lights); });
}

SpellFrames RenderSpellAtNight(Harness& h, const Night& night, Scene& scene, const Config& config)
{
    return {RenderNight(h, night, scene, config, {}), RenderNight(h, night, scene, config, {true, false})};
}

Lift LiftAt(const SpellFrames& frames, UINT x, UINT y)
{
    Lift lift;
    const unsigned char* lit = frames.lit.image.At(x, y);
    const unsigned char* unlit = frames.unlit.image.At(x, y);
    for (int channel = 0; channel < 3; ++channel)
    {
        const int bgra = 2 - channel;
        lift.linear[channel] = LinearChannel(lit[bgra]) - LinearChannel(unlit[bgra]);
        lift.steps[channel] = static_cast<int>(lit[bgra]) - static_cast<int>(unlit[bgra]);
    }
    return lift;
}

int BrightestSteps(const Lift& lift)
{
    return std::max({lift.steps[0], lift.steps[1], lift.steps[2]});
}

float BrightestLinear(const Lift& lift)
{
    return std::max({lift.linear[0], lift.linear[1], lift.linear[2]});
}

bool GroundProbes(const Scene& scene, UINT xs[kProbeCount], UINT ys[kProbeCount])
{
    for (int i = 0; i < kProbeCount; ++i)
        if (!surface_light_checks::ScenePixel(scene, {kCharacterAhead + kProbeDistances[i], 0, 0}, xs[i], ys[i]))
            return false;
    return true;
}

struct GroundReading
{
    Lift at[kProbeCount];
};

GroundReading ReadGround(const SpellFrames& frames, const UINT xs[kProbeCount], const UINT ys[kProbeCount])
{
    GroundReading reading;
    for (int i = 0; i < kProbeCount; ++i)
        reading.at[i] = LiftAt(frames, xs[i], ys[i]);
    return reading;
}

void PrintGround(const char* name, const GroundReading& reading)
{
    std::printf("     purple spell on %s, lift in 8-bit steps (R G B) and brightest linear lift:", name);
    for (int i = 0; i < kProbeCount; ++i)
        std::printf(" %.0f yd %d %d %d (%.4f);", kProbeDistances[i], reading.at[i].steps[0], reading.at[i].steps[1],
                    reading.at[i].steps[2], BrightestLinear(reading.at[i]));
    std::printf("\n");
}

bool IsBladePixel(const Night& night, const Image& unlit, UINT x, UINT y)
{
    const DWORD blade = BladeColour(night);
    const unsigned char* pixel = unlit.At(x, y);
    for (int bgra = 0; bgra < 3; ++bgra)
        if (std::abs(static_cast<int>(pixel[bgra]) - static_cast<int>((blade >> (8 * bgra)) & 0xFF)) >
            kBladeColourTolerance)
            return false;
    return true;
}

struct BladeReading
{
    int pixels = 0;
    float linear[3] = {};
    float steps[3] = {};
};

BladeReading ReadBlades(const Night& night, const Scene& scene, const SpellFrames& frames)
{
    UINT left = 0;
    UINT top = 0;
    UINT right = 0;
    UINT bottom = 0;
    BladeReading reading;
    if (!surface_light_checks::ScenePixel(scene, {kBladesFarthest, kBladesRight, kBladeHeight}, left, top) ||
        !surface_light_checks::ScenePixel(scene, {kBladesNearest, kBladesLeft, 0}, right, bottom))
        return reading;
    for (UINT y = top; y <= bottom; ++y)
        for (UINT x = std::min(left, right); x <= std::max(left, right); ++x)
        {
            if (!IsBladePixel(night, frames.unlit.image, x, y))
                continue;
            const Lift lift = LiftAt(frames, x, y);
            ++reading.pixels;
            for (int channel = 0; channel < 3; ++channel)
            {
                reading.linear[channel] += lift.linear[channel];
                reading.steps[channel] += static_cast<float>(lift.steps[channel]);
            }
        }
    for (int channel = 0; channel < 3 && reading.pixels > 0; ++channel)
    {
        reading.linear[channel] /= static_cast<float>(reading.pixels);
        reading.steps[channel] /= static_cast<float>(reading.pixels);
    }
    return reading;
}

float BrightestLinear(const BladeReading& reading)
{
    return std::max({reading.linear[0], reading.linear[1], reading.linear[2]});
}

float LitLinear(const SpellFrames& frames, UINT x, UINT y)
{
    const unsigned char* lit = frames.lit.image.At(x, y);
    return LinearChannel(std::max({lit[0], lit[1], lit[2]}));
}

LitFrame RenderOverTheWholeView(Harness& h, const Night& night, Scene& scene, const Config& config, Lights lights)
{
    vf_test_light_surfaces_over_the_whole_view(1);
    LitFrame frame = RenderNight(h, night, scene, config, lights);
    vf_test_light_surfaces_over_the_whole_view(0);
    return frame;
}

void CheckThePurpleShieldLightsTheNightGround(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    const Config config = OwnersConfig(saved);
    Scene scene = NightScene();
    UINT xs[kProbeCount] = {};
    UINT ys[kProbeCount] = {};
    UINT lampX = 0;
    UINT lampY = 0;
    if (!GroundProbes(scene, xs, ys) || !surface_light_checks::ScenePixel(scene, kGroundUnderTheLampOnly, lampX, lampY))
    {
        Check(false, "the ground 1 to 10 yd beyond the spell and the ground under a lamp far from it are in view");
        return;
    }
    const FrameInputs probe = NightInputs(kEarlierNight, scene, config, {true, false});
    const LocalPointLight& spell = probe.localLights.pointLights[0];
    std::printf("     the owner's purple spell: uploaded (%.4f %.4f %.4f), reach %.1f yd, %.1f yd from the camera, "
                "night surface gain %.3f\n",
                spell.uploadedColor[0], spell.uploadedColor[1], spell.uploadedColor[2], spell.cutoff,
                std::sqrt(kCharacterAhead * kCharacterAhead +
                          (kEyeHeight - kSpellHeight) * (kEyeHeight - kSpellHeight)),
                surface_light_checks::SurfaceGainOf(probe));
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    h.scene = NightGround(kEarlierNight, kGrassAlbedo, true);
    const SpellFrames grass = RenderSpellAtNight(h, kEarlierNight, scene, config);
    const LitFrame grassOverTheWholeView = RenderOverTheWholeView(h, kEarlierNight, scene, config, {true, false});
    const LitFrame lamp = RenderNight(h, kEarlierNight, scene, config, {false, true});
    const LitFrame lampAndSpell = RenderNight(h, kEarlierNight, scene, config, {true, true});
    h.scene = NightGround(kEarlierNight, kPaleGroundAlbedo, false);
    const SpellFrames pale = RenderSpellAtNight(h, kEarlierNight, scene, config);
    RenderNight(h, kEarlierNight, scene, config, {});
    h.scene = withoutTheNightGround;
    surface_light_checks::SaveWorldView(outDir, L"spell-surface-night-off.png", grass.unlit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-surface-night-grass.png", grass.lit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-surface-night-pale.png", pale.lit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-surface-night-lamp.png", lamp, scene.world);
    const GroundReading onGrass = ReadGround(grass, xs, ys);
    const GroundReading onPale = ReadGround(pale, xs, ys);
    const BladeReading blades = ReadBlades(kEarlierNight, scene, grass);
    PrintGround("dark grass", onGrass);
    PrintGround("pale ground", onPale);
    const Lift& grassNear = onGrass.at[0];
    std::printf("     dark grass 1 yd from the spell, linear lift R G B %.4f %.4f %.4f; grass blades between the "
                "camera and the spell (%d pixels): mean lift %.1f %.1f %.1f steps, linear %.4f\n",
                grassNear.linear[0], grassNear.linear[1], grassNear.linear[2], blades.pixels, blades.steps[0],
                blades.steps[1], blades.steps[2], BrightestLinear(blades));
    Check(grass.lit.rendered && pale.lit.rendered && grass.lit.draws == 1 && pale.lit.draws == 1 &&
              blades.pixels > 0,
          "the owner's purple spell scene renders at night with the surface pass, over dark grass, blades and pale "
          "ground");
    const float paleNear = BrightestLinear(onPale.at[0]);
    Check(paleNear > 0.0f && BrightestLinear(onPale.at[kSixYards]) >= kShareKeptAtSixYards * paleNear &&
              BrightestLinear(onPale.at[kTenYards]) >= kShareKeptAtTenYards * paleNear,
          "a spell's light on the ground falls off gently toward its reach: at 6 yd it keeps a quarter of its light "
          "at 1 yd, at 10 yd a tenth");
    Check(BrightestSteps(onGrass.at[kSixYards]) >= kStepsSeenOnDarkGrassAtSixYards &&
              LitLinear(pale, xs[0], ys[0]) <= kBrightestAssumedAlbedo,
          "the owner's purple spell at SpellSurfaceLights=0.5 lifts dark grass by a visible step count 6 yd away "
          "and leaves pale ground under it short of the brightest surface the pass assumes");
    Check(grassNear.linear[2] >= kBlueOverGreenOnGrass * grassNear.linear[1],
          "a purple spell on green grass lifts the grass toward purple: the light reflects off the grass's brightness, "
          "not its green, so blue rises well above green");
    Check(BrightestLinear(blades) >= kBladeShareOfTheGround * BrightestLinear(onGrass.at[1]),
          "grass blades whose faces turn away from a spell still take its light, like thin surfaces lit through");
    Check(image_quality_checks::SameImage(grass.lit.image, grassOverTheWholeView.image),
          "lighting only the rectangle the spell's surface reach projects to draws the whole-view pass's frame "
          "pixel for pixel");
    const unsigned char* lampOnly = lamp.image.At(lampX, lampY);
    const unsigned char* besideTheSpell = lampAndSpell.image.At(lampX, lampY);
    const unsigned char* unlit = grass.unlit.image.At(lampX, lampY);
    std::printf("     ground under a lamp 35 yd from the spell: %d %d %d unlit, %d %d %d lamp alone, %d %d %d with the "
                "spell\n",
                unlit[2], unlit[1], unlit[0], lampOnly[2], lampOnly[1], lampOnly[0], besideTheSpell[2],
                besideTheSpell[1], besideTheSpell[0]);
    Check(lamp.draws == 1 && lampAndSpell.draws == 1 && std::memcmp(lampOnly, unlit, 3) != 0 &&
              std::memcmp(lampOnly, besideTheSpell, 3) == 0,
          "a lamp lights the ground beyond a spell's reach exactly as it does without the spell");
    vf_test_set_config(&saved);
}

LocalPointLight BlackLightAt(const LocalPointLight& spell)
{
    LocalPointLight black;
    std::copy(std::begin(spell.position), std::end(spell.position), std::begin(black.position));
    black.source = LocalLightSource::World;
    return black;
}

FrameInputs SpellInTheLastUploadedSlot(const Night& night, Scene& scene, const Config& config)
{
    FrameInputs input = NightInputs(night, scene, config, {true, false});
    const LocalPointLight spell = input.localLights.pointLights[0];
    for (uint32_t i = 0; i + 1 < kMaxUploadedLights; ++i)
        input.localLights.pointLights[i] = BlackLightAt(spell);
    input.localLights.pointLights[kMaxUploadedLights - 1] = spell;
    input.localLights.pointLightCount = kMaxUploadedLights;
    return input;
}

size_t DifferingPixels(const Image& a, const Image& b)
{
    size_t differing = 0;
    for (UINT y = 0; y < a.h; ++y)
        for (UINT x = 0; x < a.w; ++x)
            differing += std::memcmp(a.At(x, y), b.At(x, y), 3) != 0 ? 1 : 0;
    return differing;
}

void CheckASpellInTheLastUploadedSlotLightsAsInTheFirst(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    const Config config = OwnersConfig(saved);
    Scene scene = NightScene();
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    h.scene = NightGround(kEarlierNight, kPaleGroundAlbedo, false);
    const LitFrame unlit = RenderNight(h, kEarlierNight, scene, config, {});
    const LitFrame first = RenderNight(h, kEarlierNight, scene, config, {true, false});
    const LitFrame last = RenderSettled(h, scene, config,
                                        [&] { return SpellInTheLastUploadedSlot(kEarlierNight, scene, config); });
    RenderNight(h, kEarlierNight, scene, config, {});
    h.scene = withoutTheNightGround;
    surface_light_checks::SaveWorldView(outDir, L"spell-surface-last-slot.png", last, scene.world);
    const size_t lit = DifferingPixels(unlit.image, first.image);
    const size_t apart = DifferingPixels(first.image, last.image);
    std::printf("     the spell alone in slot 0 changes %zu pixels of the night frame; in slot %u behind %u black "
                "lights it differs from slot 0 in %zu pixels\n",
                lit, kMaxUploadedLights - 1, kMaxUploadedLights - 1, apart);
    Check(first.rendered && last.rendered && first.draws == 1 && last.draws == 1 && lit > 0 &&
              image_quality_checks::SameImage(first.image, last.image),
          "a spell light in the last of the uploaded slots, behind black lights in every other slot, lights the fog "
          "and the night ground exactly as it does alone in the first slot");
    vf_test_set_config(&saved);
}

Config InFog(const Config& config, bool spellLightsInFog, bool lightsOnSurfaces)
{
    Config fogged = config;
    fogged.density = Config{}.density;
    fogged.spellLightsInFog = spellLightsInFog;
    if (!lightsOnSurfaces)
    {
        fogged.surfaceLights = 0.0f;
        fogged.spellSurfaceLights = 0.0f;
    }
    return fogged;
}

void CheckSpellLightsInFogZeroKeepsTheGroundPoolOnly(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    const Config config = OwnersConfig(saved);
    Scene scene = NightScene();
    UINT xs[kProbeCount] = {};
    UINT ys[kProbeCount] = {};
    if (!GroundProbes(scene, xs, ys))
    {
        Check(false, "the ground 1 to 10 yd beyond the spell is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    h.scene = NightGround(kEarlierNight, kPaleGroundAlbedo, false);
    const Config fogOnly = InFog(config, true, false);
    const Config fogOnlyWithoutSpells = InFog(config, false, false);
    RenderNight(h, kEarlierNight, scene, fogOnly, {false, true});
    const LitFrame lampFog = RenderNight(h, kEarlierNight, scene, fogOnly, {false, true});
    const LitFrame bothFog = RenderNight(h, kEarlierNight, scene, fogOnly, {true, true});
    const LitFrame lampFogOff = RenderNight(h, kEarlierNight, scene, fogOnlyWithoutSpells, {false, true});
    const LitFrame bothFogOff = RenderNight(h, kEarlierNight, scene, fogOnlyWithoutSpells, {true, true});
    const LitFrame lampLit = RenderNight(h, kEarlierNight, scene, InFog(config, false, true), {false, true});
    const LitFrame bothLit = RenderNight(h, kEarlierNight, scene, InFog(config, false, true), {true, true});
    const LitFrame bothLitInFog = RenderNight(h, kEarlierNight, scene, InFog(config, true, true), {true, true});
    RenderNight(h, kEarlierNight, scene, config, {});
    h.scene = withoutTheNightGround;
    surface_light_checks::SaveWorldView(outDir, L"spell-lights-in-fog-0.png", bothLit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-lights-in-fog-1.png", bothLitInFog, scene.world);
    const size_t glow = DifferingPixels(lampFog.image, bothFog.image);
    const size_t left = DifferingPixels(lampFogOff.image, bothFogOff.image);
    const unsigned char* pool = bothLit.image.At(xs[0], ys[0]);
    const unsigned char* lampOnly = lampLit.image.At(xs[0], ys[0]);
    const int poolLift = std::max({pool[0] - lampOnly[0], pool[1] - lampOnly[1], pool[2] - lampOnly[2]});
    std::printf("     fog, a lamp and the owner's purple spell: the spell's glow changes %zu pixels of the lamp's fog "
                "with SpellLightsInFog=1 and %zu with 0; with surface lights and 0, the ground 1 yd beyond the spell "
                "lifted %d steps over the lamp alone\n",
                glow, left, poolLift);
    Check(lampFog.rendered && bothFogOff.rendered && glow > 0 &&
              image_quality_checks::SameImage(lampFog.image, lampFogOff.image) &&
              image_quality_checks::SameImage(lampFog.image, bothFogOff.image),
          "with SpellLightsInFog=0 the fog of a lamp and a spell light is the lamp's fog alone pixel for pixel, "
          "where with 1 the spell glows in it");
    Check(bothLit.rendered && bothLit.draws == 1 && poolLift >= kStepsSeenOnDarkGrassAtSixYards,
          "with SpellLightsInFog=0 the spell light still lights the ground around it with the surface pass");
    vf_test_set_config(&saved);
}

LocalPointLight DimGlowLight(const Config& config)
{
    SpellGlow glow;
    glow.model = kDimGlowModel;
    const Vec3 centre = Add(kGameLikeWorldOffset, {kCharacterAhead + kProbeDistances[0], 0, kDimGlowHeight});
    const float at[3] = {centre.x, centre.y, centre.z};
    const float half = kDimGlowExtent / std::sqrt(3.0f);
    for (int axis = 0; axis < 3; ++axis)
    {
        glow.boundsMin[axis] = at[axis] - half;
        glow.boundsMax[axis] = at[axis] + half;
        glow.color[axis] = kDimGlowColour;
    }
    glow.strength = kDimGlowStrength;
    SpellLightCollector lights;
    lights.Add(glow);
    lights.Publish();
    LocalPointLight light;
    lights.Light(0, config.spellLightIntensity, light);
    return light;
}

FrameInputs DimGlowInputs(Scene& scene, const Config& config)
{
    FrameInputs input = NightInputs(kEarlierNight, scene, config, {});
    engine::SelectLocalPointLight(input.localLights, DimGlowLight(config), input.camPos,
                                  LocalLightUpload(config, input.mapId));
    return input;
}

void CheckADimSpellGlowLightsTheNightGround(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Config config = OwnersConfig(saved);
    config.spellLightIntensity = Config{}.spellLightIntensity;
    Scene scene = NightScene();
    UINT xs[kProbeCount] = {};
    UINT ys[kProbeCount] = {};
    if (!GroundProbes(scene, xs, ys))
    {
        Check(false, "the ground 1 to 10 yd beyond the dim glow is in view");
        return;
    }
    const FrameInputs probe = DimGlowInputs(scene, config);
    const LocalPointLight& glow = probe.localLights.pointLights[0];
    std::printf("     dim glow on the ground: %u light uploaded (%.4f %.4f %.4f), reach %.2f yd\n",
                probe.localLights.pointLightCount, glow.uploadedColor[0], glow.uploadedColor[1],
                glow.uploadedColor[2], glow.cutoff);
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    h.scene = NightGround(kEarlierNight, kPaleGroundAlbedo, false);
    const LitFrame unlit = RenderNight(h, kEarlierNight, scene, config, {});
    const LitFrame lit = RenderSettled(h, scene, config, [&] { return DimGlowInputs(scene, config); });
    RenderNight(h, kEarlierNight, scene, config, {});
    h.scene = withoutTheNightGround;
    surface_light_checks::SaveWorldView(outDir, L"spell-dim-glow-night-off.png", unlit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-dim-glow-night.png", lit, scene.world);
    const SpellFrames frames = {unlit, lit};
    const GroundReading onPale = ReadGround(frames, xs, ys);
    PrintGround("pale ground under a dim glow (strength 0.18, 1.66 yd)", onPale);
    Check(lit.rendered && BrightestSteps(onPale.at[0]) >= kStepsSeenUnderADimGlow,
          "a dim spell glow half a yard above pale ground at night lights the ground under it at the shipped "
          "SpellLightIntensity");
    vf_test_set_config(&saved);
}

void CheckTheLoggedShieldShowsPurpleOnGrassAndPaleGround(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    const Config config = OwnersConfig(saved);
    Scene scene = NightScene();
    UINT xs[kProbeCount] = {};
    UINT ys[kProbeCount] = {};
    if (!GroundProbes(scene, xs, ys))
    {
        Check(false, "the ground 1 to 10 yd beyond the logged shield is in view");
        return;
    }
    const FrameInputs probe = NightInputs(kLoggedNight, scene, config, {true, false});
    const LocalPointLight& spell = probe.localLights.pointLights[0];
    std::printf("     the logged shield: uploaded (%.4f %.4f %.4f), reach %.1f yd, night surface gain %.3f\n",
                spell.uploadedColor[0], spell.uploadedColor[1], spell.uploadedColor[2], spell.cutoff,
                surface_light_checks::SurfaceGainOf(probe));
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    h.scene = NightGround(kLoggedNight, kGrassAlbedo, true);
    const SpellFrames grass = RenderSpellAtNight(h, kLoggedNight, scene, config);
    h.scene = NightGround(kLoggedNight, kPaleGroundAlbedo, false);
    const SpellFrames pale = RenderSpellAtNight(h, kLoggedNight, scene, config);
    RenderNight(h, kLoggedNight, scene, config, {});
    h.scene = withoutTheNightGround;
    surface_light_checks::SaveWorldView(outDir, L"spell-surface-logged-off.png", grass.unlit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-surface-logged-grass.png", grass.lit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-surface-logged-pale.png", pale.lit, scene.world);
    const GroundReading onGrass = ReadGround(grass, xs, ys);
    const GroundReading onPale = ReadGround(pale, xs, ys);
    PrintGround("dark grass under the logged night", onGrass);
    PrintGround("pale ground under the logged night", onPale);
    for (int i = 0; i < kProbeCount; ++i)
    {
        const unsigned char* g = grass.lit.image.At(xs[i], ys[i]);
        const unsigned char* p = pale.lit.image.At(xs[i], ys[i]);
        std::printf("     logged shield %.0f yd: dark grass %d %d %d, pale ground %d %d %d (8-bit R G B)\n",
                    kProbeDistances[i], g[2], g[1], g[0], p[2], p[1], p[0]);
    }
    Check(grass.lit.rendered && pale.lit.rendered && grass.lit.draws == 1 && pale.lit.draws == 1,
          "the logged shield's night renders with the surface pass over dark grass and pale ground");
    const unsigned char* grassNear = grass.lit.image.At(xs[0], ys[0]);
    Check(grassNear[2] > grassNear[1] && grassNear[0] > grassNear[1] &&
              onGrass.at[0].steps[2] >= kStepsOnGrassNearTheLoggedShield &&
              LitLinear(pale, xs[0], ys[0]) <= kBrightestAssumedAlbedo,
          "the logged shield turns dark grass 1 yd from it purple on screen (red and blue above green, blue lifted by "
          "40 steps or more) and leaves pale ground under it short of the brightest surface the pass assumes");
    vf_test_set_config(&saved);
}
}
