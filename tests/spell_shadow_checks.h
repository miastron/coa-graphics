#pragma once

namespace spell_shadow_checks
{
using spell_surface_checks::kCharacterAhead;
using spell_surface_checks::kEarlierNight;
using spell_surface_checks::kPaleGroundAlbedo;
using spell_surface_checks::kSpellHeight;
using spell_surface_checks::Lift;
using spell_surface_checks::LitFrame;
using spell_surface_checks::Night;
using spell_surface_checks::Scene;
using spell_surface_checks::SpellFrames;

constexpr float kWallNearFace = 9.75f;
constexpr float kWallFarFace = 10.25f;
constexpr float kWallHalfLength = 3.0f;
constexpr float kWallHeight = 3.0f;
constexpr Vec3 kGroundBeforeTheWall = {9.0f, 0.0f, 0.0f};
constexpr float kBeyondTheSpell[] = {6.0f, 10.0f};
constexpr float kMostLiftKeptInShadow = 0.35f;
constexpr int kStepsBeyondTheSpell = 2;
constexpr float kBladeProbeBeforeTheSpell = 5.0f;
constexpr float kBladeBeyondTheProbe = 1.0f;
constexpr float kLoneBladeThickness = 0.04f;
constexpr float kLoneBladeWidth = 0.12f;
constexpr float kLoneBladeHeight = 0.6f;
constexpr float kLiftBackOutOfTheBladeShadow = 0.9f;
constexpr float kThicketNearest = 5.0f;
constexpr float kThicketFarthest = 21.0f;
constexpr float kThicketHalfWidth = 5.0f;
constexpr float kThicketRowSpacing = 0.35f;
constexpr float kThicketBladeSpacing = 0.25f;
constexpr int kNoPixelSteps = 0;
constexpr int kPixelStepsShortOfTheLoneBlade = 32;

Config ShadowConfig(const Config& saved, bool shadows, int pixelSteps = Config{}.spellShadowPixelSteps)
{
    Config config = spell_surface_checks::OwnersConfig(saved);
    config.spellLightShadows = shadows;
    config.spellShadowPixelSteps = pixelSteps;
    return config;
}

DWORD SideColour(const Night& night, const float albedo[3])
{
    return spell_surface_checks::NightColour(night, albedo, {-1, 0, 0});
}

void AddWall(std::vector<SceneVertex>& v, const Night& night)
{
    AddBox(v, {kWallNearFace, -kWallHalfLength, 0}, {kWallFarFace, kWallHalfLength, kWallHeight},
           SideColour(night, kPaleGroundAlbedo));
}

Vec3 BladeProbe()
{
    return {kCharacterAhead - kBladeProbeBeforeTheSpell, 0, 0};
}

void AddLoneBlade(std::vector<SceneVertex>& v, const Night& night, float side)
{
    const float x = BladeProbe().x + kBladeBeyondTheProbe;
    const float y = side - 0.5f * kLoneBladeWidth;
    AddBox(v, {x, y, 0}, {x + kLoneBladeThickness, y + kLoneBladeWidth, kLoneBladeHeight},
           spell_surface_checks::BladeColour(night));
}

void AddThicket(std::vector<SceneVertex>& v, const Night& night)
{
    int row = 0;
    for (float x = kThicketNearest; x < kThicketFarthest; x += kThicketRowSpacing, ++row)
        for (float y = -kThicketHalfWidth + (row % 2) * 0.5f * kThicketBladeSpacing; y < kThicketHalfWidth;
             y += kThicketBladeSpacing)
            AddBox(v, {x, y, 0}, {x + kLoneBladeThickness, y + kLoneBladeWidth, kLoneBladeHeight},
                   spell_surface_checks::BladeColour(night));
}

std::vector<SceneVertex> PaleGround()
{
    return spell_surface_checks::NightGround(kEarlierNight, kPaleGroundAlbedo, false);
}

SpellFrames RenderOn(Harness& h, const std::vector<SceneVertex>& ground, Scene& scene, const Config& config)
{
    h.scene = ground;
    return spell_surface_checks::RenderSpellAtNight(h, kEarlierNight, scene, config);
}

float LinearLiftAt(const SpellFrames& frames, UINT x, UINT y)
{
    return spell_surface_checks::BrightestLinear(spell_surface_checks::LiftAt(frames, x, y));
}

int MostStepsApart(const Image& a, const Image& b, UINT x, UINT y)
{
    const unsigned char* p = a.At(x, y);
    const unsigned char* q = b.At(x, y);
    return std::max({std::abs(p[0] - q[0]), std::abs(p[1] - q[1]), std::abs(p[2] - q[2])});
}

void CheckAWallBetweenTheCameraAndASpellShadowsTheGroundBeforeIt(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    UINT x = 0;
    UINT y = 0;
    UINT beyondX[std::size(kBeyondTheSpell)] = {};
    UINT beyondY[std::size(kBeyondTheSpell)] = {};
    bool inView = surface_light_checks::ScenePixel(scene, kGroundBeforeTheWall, x, y);
    for (size_t i = 0; i < std::size(kBeyondTheSpell); ++i)
        inView = inView && surface_light_checks::ScenePixel(scene, {kCharacterAhead + kBeyondTheSpell[i], 0, 0},
                                                            beyondX[i], beyondY[i]);
    if (!inView)
    {
        Check(false, "the ground before the wall and the ground beyond the spell are in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> walled = PaleGround();
    AddWall(walled, kEarlierNight);
    std::vector<SceneVertex> grassWalled = spell_surface_checks::NightGround(
        kEarlierNight, spell_surface_checks::kGrassAlbedo, true);
    AddWall(grassWalled, kEarlierNight);
    const Config on = ShadowConfig(saved, true);
    const Config off = ShadowConfig(saved, false);
    const SpellFrames open = RenderOn(h, PaleGround(), scene, on);
    const SpellFrames shadowed = RenderOn(h, walled, scene, on);
    const SpellFrames unshadowed = RenderOn(h, walled, scene, off);
    const SpellFrames spaced = RenderOn(h, walled, scene, ShadowConfig(saved, true, kNoPixelSteps));
    const SpellFrames grassOff = RenderOn(h, grassWalled, scene, off);
    const SpellFrames grassOn = RenderOn(h, grassWalled, scene, on);
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-wall-off.png", unshadowed.lit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-wall-on.png", shadowed.lit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-grass-wall-off.png", grassOff.lit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-grass-wall-on.png", grassOn.lit, scene.world);
    const float openLift = LinearLiftAt(open, x, y);
    const float shadowedLift = LinearLiftAt(shadowed, x, y);
    const float unshadowedLift = LinearLiftAt(unshadowed, x, y);
    const float spacedLift = LinearLiftAt(spaced, x, y);
    int beyond = 0;
    for (size_t i = 0; i < std::size(kBeyondTheSpell); ++i)
        beyond = std::max(beyond, MostStepsApart(shadowed.lit.image, unshadowed.lit.image, beyondX[i], beyondY[i]));
    std::printf("     pale ground 1 yd before a wall between the camera and the spell: linear lift %.4f open, %.4f "
                "walled with SpellLightShadows=0, %.4f with 1, %.4f with 1 and no per-pixel steps; ground 6 and 10 "
                "yd beyond the spell differs by at most %d steps between 0 and 1\n",
                openLift, unshadowedLift, shadowedLift, spacedLift, beyond);
    Check(open.lit.rendered && shadowed.lit.rendered && shadowed.lit.draws == 1 && unshadowedLift > 0.0f &&
              openLift > 0.0f && shadowedLift <= kMostLiftKeptInShadow * openLift &&
              beyond <= kStepsBeyondTheSpell,
          "with SpellLightShadows a wall between the ground and a spell keeps 35% or less of the spell's lift on the "
          "ground before it, and the ground beyond the spell stays within 2 steps");
    Check(LinearLiftAt(unshadowed, x, y) >= (1.0f - kMostLiftKeptInShadow) * openLift,
          "with SpellLightShadows=0 the wall leaves the spell's lift on the ground before it as in the open, as "
          "before spell shadows");
    vf_test_set_config(&saved);
}

void CheckABladeShadowFollowsTheBlade(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    UINT x = 0;
    UINT y = 0;
    if (!surface_light_checks::ScenePixel(scene, BladeProbe(), x, y))
    {
        Check(false, "the ground before the lone blade is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> upright = PaleGround();
    AddLoneBlade(upright, kEarlierNight, 0.0f);
    std::vector<SceneVertex> swayed = PaleGround();
    AddLoneBlade(swayed, kEarlierNight, kLoneBladeWidth);
    const Config on = ShadowConfig(saved, true);
    const SpellFrames open = RenderOn(h, PaleGround(), scene, on);
    const SpellFrames behindTheBlade = RenderOn(h, upright, scene, on);
    const SpellFrames besideTheBlade = RenderOn(h, swayed, scene, on);
    const SpellFrames fewerSteps =
        RenderOn(h, upright, scene, ShadowConfig(saved, true, kPixelStepsShortOfTheLoneBlade));
    const SpellFrames spacedOnly = RenderOn(h, upright, scene, ShadowConfig(saved, true, kNoPixelSteps));
    const SpellFrames unshadowed = RenderOn(h, upright, scene, ShadowConfig(saved, false));
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-blade-upright.png", behindTheBlade.lit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-blade-swayed.png", besideTheBlade.lit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-blade-spaced-only.png", spacedOnly.lit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-blade-32-steps.png", fewerSteps.lit, scene.world);
    const float openLift = LinearLiftAt(open, x, y);
    const float shadowedLift = LinearLiftAt(behindTheBlade, x, y);
    const float swayedLift = LinearLiftAt(besideTheBlade, x, y);
    const float spacedLift = LinearLiftAt(spacedOnly, x, y);
    std::printf("     pale ground 1 yd before a lone blade toward the spell: linear lift %.4f open, %.4f behind the "
                "blade with %d per-pixel steps, %.4f with the blade swayed one width aside, %.4f behind it with %d "
                "steps, %.4f with no per-pixel steps, %.4f with SpellLightShadows=0\n",
                openLift, shadowedLift, Config{}.spellShadowPixelSteps, swayedLift, LinearLiftAt(fewerSteps, x, y),
                kPixelStepsShortOfTheLoneBlade, spacedLift, LinearLiftAt(unshadowed, x, y));
    Check(behindTheBlade.lit.rendered && besideTheBlade.lit.rendered && openLift > 0.0f &&
              shadowedLift <= kMostLiftKeptInShadow * openLift &&
              swayedLift >= kLiftBackOutOfTheBladeShadow * openLift,
          "with SpellLightShadows (64 per-pixel steps) a lone blade between the ground and a spell keeps 35% or "
          "less of the spell's lift on the ground 1 yd behind it, and when the blade sways one width aside the "
          "ground gets 90% or more back");
    vf_test_set_config(&saved);
}

constexpr float kTallBladeHeight = 2.0f;
constexpr UINT kFarShadowFirstRow = 80;
constexpr UINT kFarShadowRows = 80;
constexpr UINT kFarShadowHalfWidth = 16;
constexpr UINT kStripeSpan = 2;
constexpr float kShadowedShare = 0.6f;
constexpr float kLitShare = 0.8f;

float LiftShare(const SpellFrames& shadowed, const SpellFrames& open, UINT x, UINT y)
{
    return LinearLiftAt(shadowed, x, y) / std::max(LinearLiftAt(open, x, y), 1e-4f);
}

int StripePixels(const SpellFrames& shadowed, const SpellFrames& open, UINT left, UINT top, UINT right, UINT bottom)
{
    int stripes = 0;
    for (UINT y = top; y < bottom; ++y)
        for (UINT x = left; x < right; ++x)
        {
            const float here = LiftShare(shadowed, open, x, y);
            const float before = LiftShare(shadowed, open, x - kStripeSpan, y);
            const float after = LiftShare(shadowed, open, x + kStripeSpan, y);
            const bool darkLine = here < kShadowedShare && before > kLitShare && after > kLitShare;
            const bool litLine = here > kLitShare && before < kShadowedShare && after < kShadowedShare;
            stripes += darkLine || litLine ? 1 : 0;
        }
    return stripes;
}

void AddTallBlade(std::vector<SceneVertex>& v, const Night& night)
{
    const float x = BladeProbe().x + kBladeBeyondTheProbe;
    const float y = -0.5f * kLoneBladeWidth;
    AddBox(v, {x, y, 0}, {x + kLoneBladeThickness, y + kLoneBladeWidth, kTallBladeHeight},
           spell_surface_checks::BladeColour(night));
}

constexpr float kGrazingEyeHeight = 2.5f;
constexpr float kGrazingEyeBack = 4.0f;

Scene GrazingScene()
{
    Scene scene = spell_surface_checks::NightScene();
    scene.eye = Add(kGameLikeWorldOffset, {kGrazingEyeBack, -kThicketHalfWidth, kGrazingEyeHeight});
    scene.at = Add(kGameLikeWorldOffset, {kCharacterAhead, 0, 0});
    CameraRelativeLookAt(scene.eye, scene.at, scene.view);
    return scene;
}

void CheckAFarBladeShadowHasNoStripes(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    UINT x = 0;
    UINT y = 0;
    if (!surface_light_checks::ScenePixel(scene, {BladeProbe().x + kBladeBeyondTheProbe, 0, 0}, x, y) ||
        y + kFarShadowFirstRow + kFarShadowRows >= scene.world.Height)
    {
        Check(false, "the ground below a tall blade is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> tall = PaleGround();
    AddTallBlade(tall, kEarlierNight);
    const SpellFrames open = RenderOn(h, PaleGround(), scene, ShadowConfig(saved, true));
    const SpellFrames shadowed = RenderOn(h, tall, scene, ShadowConfig(saved, true));
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-tall-blade.png", shadowed.lit, scene.world);
    Scene grazing = GrazingScene();
    std::vector<SceneVertex> thicket = PaleGround();
    AddThicket(thicket, kEarlierNight);
    h.scene = thicket;
    const LitFrame grazingGrass =
        spell_surface_checks::RenderNight(h, kEarlierNight, grazing, ShadowConfig(saved, true), {true, false});
    spell_surface_checks::RenderNight(h, kEarlierNight, grazing, saved, {});
    h.scene = withoutTheNightGround;
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-grazing-thicket.png", grazingGrass, grazing.world);
    const UINT top = y + kFarShadowFirstRow;
    const int stripes =
        StripePixels(shadowed, open, x - kFarShadowHalfWidth, top, x + kFarShadowHalfWidth, top + kFarShadowRows);
    std::printf("     ground %u to %u px below a thin blade 2 yd tall in front of the spell: %d stripe pixels (a "
                "shadowed pixel between lit ones %u px either side, or the reverse); share at the blade's column "
                "%.2f\n",
                kFarShadowFirstRow, kFarShadowFirstRow + kFarShadowRows, stripes, kStripeSpan,
                LiftShare(shadowed, open, x, top + kFarShadowRows / 2));
    Check(shadowed.lit.rendered && stripes == 0,
          "a thin blade's shadow beyond the per-pixel steps does not break into lines along the blade's edges");
    vf_test_set_config(&saved);
}

constexpr float kSpellCutoffShare =1.0f / kLocalPointLightContributionCutoff - 1.0f;
constexpr float kPastTheReach = 1.0f;

FrameInputs LargeSpellInputs(Scene& scene, const Config& config)
{
    FrameInputs input = spell_surface_checks::NightInputs(kEarlierNight, scene, config, {});
    const float attenuation[3] = {1.0f, 0.0f, kSpellCutoffShare / (kSpellLightMaxReach * kSpellLightMaxReach)};
    spell_surface_checks::AddLight(input, config, {kCharacterAhead, 0, spell_surface_checks::kSpellHeight},
                                   kEarlierNight.spellDiffuse, attenuation, LocalLightSource::Spell);
    return input;
}

void CheckALargeSpellsPoolEndsAtItsReach(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    const Config config = ShadowConfig(saved, false);
    Scene scene = spell_surface_checks::NightScene();
    const FrameInputs probe = LargeSpellInputs(scene, config);
    const float reach = probe.localLights.pointLightCount == 1 ? probe.localLights.pointLights[0].cutoff : 0.0f;
    UINT halfX = 0;
    UINT halfY = 0;
    UINT pastX = 0;
    UINT pastY = 0;
    if (reach <= 0.0f ||
        !surface_light_checks::ScenePixel(scene, {kCharacterAhead + 0.5f * reach, 0, 0}, halfX, halfY) ||
        !surface_light_checks::ScenePixel(scene, {kCharacterAhead + reach + kPastTheReach, 0, 0}, pastX, pastY))
    {
        Check(false, "a large spell light is uploaded and the ground at half its reach and past it is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    h.scene = spell_surface_checks::NightGround(kEarlierNight, spell_surface_checks::kGrassAlbedo, true);
    const LitFrame unlit = spell_surface_checks::RenderNight(h, kEarlierNight, scene, config, {});
    const LitFrame lit = spell_surface_checks::RenderSettled(h, scene, config,
                                                             [&] { return LargeSpellInputs(scene, config); });
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    wchar_t name[64];
    std::swprintf(name, std::size(name), L"spell-large-reach-%.0f.png", kSpellLightMaxReach);
    surface_light_checks::SaveWorldView(outDir, name, lit, scene.world);
    const SpellFrames frames = {unlit, lit};
    const int half = spell_surface_checks::BrightestSteps(spell_surface_checks::LiftAt(frames, halfX, halfY));
    const int past = spell_surface_checks::BrightestSteps(spell_surface_checks::LiftAt(frames, pastX, pastY));
    std::printf("     a large spell light at the %.0f yd cap: uploaded reach %.1f yd; dark grass lifted %d steps at "
                "half the reach, %d steps 1 yd past it\n",
                kSpellLightMaxReach, reach, half, past);
    Check(lit.rendered && lit.draws == 1 && half > 0 && past == 0,
          "a large spell light lights dark grass at half its reach and leaves it unlit 1 yd past the reach");
    vf_test_set_config(&saved);
}

void CheckBladesStillTakeTheSpellsLightWithShadows(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    UINT xs[spell_surface_checks::kProbeCount] = {};
    UINT ys[spell_surface_checks::kProbeCount] = {};
    if (!spell_surface_checks::GroundProbes(scene, xs, ys))
    {
        Check(false, "the ground 1 to 10 yd beyond the spell is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    const std::vector<SceneVertex> grass =
        spell_surface_checks::NightGround(kEarlierNight, spell_surface_checks::kGrassAlbedo, true);
    std::vector<SceneVertex> thicket = PaleGround();
    AddThicket(thicket, kEarlierNight);
    const SpellFrames off = RenderOn(h, grass, scene, ShadowConfig(saved, false));
    const SpellFrames on = RenderOn(h, grass, scene, ShadowConfig(saved, true));
    const SpellFrames thicketOff = RenderOn(h, thicket, scene, ShadowConfig(saved, false));
    const SpellFrames thicketOn = RenderOn(h, thicket, scene, ShadowConfig(saved, true));
    const SpellFrames thicketSpaced = RenderOn(h, thicket, scene, ShadowConfig(saved, true, kNoPixelSteps));
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-grass-off.png", off.lit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-grass-on.png", on.lit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-thicket-off.png", thicketOff.lit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-thicket-on.png", thicketOn.lit, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-thicket-spaced-only.png", thicketSpaced.lit,
                                        scene.world);
    const spell_surface_checks::BladeReading bladesOff = spell_surface_checks::ReadBlades(kEarlierNight, scene, off);
    const spell_surface_checks::BladeReading bladesOn = spell_surface_checks::ReadBlades(kEarlierNight, scene, on);
    const float groundOff = spell_surface_checks::BrightestLinear(spell_surface_checks::LiftAt(off, xs[1], ys[1]));
    const float groundOn = spell_surface_checks::BrightestLinear(spell_surface_checks::LiftAt(on, xs[1], ys[1]));
    std::printf("     grass blades between the camera and the spell (%d pixels): mean linear lift %.4f with "
                "SpellLightShadows=0, %.4f with 1; dark grass 3 yd beyond the spell %.4f and %.4f\n",
                bladesOn.pixels, spell_surface_checks::BrightestLinear(bladesOff),
                spell_surface_checks::BrightestLinear(bladesOn), groundOff, groundOn);
    Check(bladesOn.pixels > 0 && spell_surface_checks::BrightestLinear(bladesOn) >=
                                     spell_surface_checks::kBladeShareOfTheGround * groundOn,
          "with SpellLightShadows grass blades whose faces turn away from a spell still take its light, like thin "
          "surfaces lit through");
    vf_test_set_config(&saved);
}

constexpr float kShieldHeight = 1.2f;
constexpr float kFigureNearFace = 2.5f;
constexpr float kFigureDepth = 0.3f;
constexpr float kFigureHalfWidth = 0.3f;
constexpr float kFigureHeight = 2.0f;
constexpr float kLegsHeight = kShieldHeight;
constexpr float kShownLifts[] = {0.0f, 2.0f, 3.0f, 4.0f};
constexpr float kBehindTheFigure[] = {3.4f, 4.2f, 5.0f};
constexpr float kUpperBodyShadowOnly = 4.6f;
constexpr float kPastTheHeadShadow = 6.5f;

float ShadowTip(float blockerHeight, float lift)
{
    const float lightHeight = kShieldHeight + lift;
    return (kFigureNearFace + kFigureDepth) * lightHeight / (lightHeight - blockerHeight);
}

void AddFigure(std::vector<SceneVertex>& v, const Night& night, float height)
{
    AddBox(v, {kCharacterAhead - kFigureHalfWidth, kFigureNearFace, 0},
           {kCharacterAhead + kFigureHalfWidth, kFigureNearFace + kFigureDepth, height},
           SideColour(night, kPaleGroundAlbedo));
}

Vec3 BehindTheShield(float yards)
{
    return {kCharacterAhead, yards, 0};
}

SpellFrames RenderLowShield(Harness& h, const std::vector<SceneVertex>& ground, Scene& scene, const Config& config,
                            float lift)
{
    const float shipped = vf_test_lift_spell_shadow_trace(lift);
    h.scene = ground;
    SpellFrames frames;
    frames.unlit = spell_surface_checks::RenderNight(h, kEarlierNight, scene, config, {});
    frames.lit = spell_surface_checks::RenderSettled(h, scene, config, [&] {
        FrameInputs input = spell_surface_checks::NightInputs(kEarlierNight, scene, config, {});
        spell_surface_checks::AddLight(input, config, {kCharacterAhead, 0, kShieldHeight}, kEarlierNight.spellDiffuse,
                                       spell_surface_checks::kSpellAttenuation, LocalLightSource::Spell);
        return input;
    });
    vf_test_lift_spell_shadow_trace(shipped);
    return frames;
}

bool ShieldProbes(const Scene& scene, UINT xs[], UINT ys[])
{
    bool inView = true;
    for (size_t i = 0; i < std::size(kBehindTheFigure); ++i)
        inView = inView && surface_light_checks::ScenePixel(scene, BehindTheShield(kBehindTheFigure[i]), xs[i], ys[i]);
    return inView;
}

float MostLiftShare(const SpellFrames& shadowed, const SpellFrames& open, const UINT xs[], const UINT ys[])
{
    float most = 0.0f;
    for (size_t i = 0; i < std::size(kBehindTheFigure); ++i)
        most = std::max(most, LiftShare(shadowed, open, xs[i], ys[i]));
    return most;
}

void CheckALiftedTraceShadowsTheGroundBehindAFigureBesideALowShield(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    UINT xs[std::size(kBehindTheFigure)] = {};
    UINT ys[std::size(kBehindTheFigure)] = {};
    UINT pastX = 0;
    UINT pastY = 0;
    if (!ShieldProbes(scene, xs, ys) ||
        !surface_light_checks::ScenePixel(scene, BehindTheShield(kPastTheHeadShadow), pastX, pastY))
    {
        Check(false, "the ground behind a figure beside a low shield is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> figure = PaleGround();
    AddFigure(figure, kEarlierNight, kFigureHeight);
    const Config on = ShadowConfig(saved, true);
    const float shipped = vf_test_lift_spell_shadow_trace(0.0f);
    vf_test_lift_spell_shadow_trace(shipped);
    float shares[std::size(kShownLifts)] = {};
    float past[std::size(kShownLifts)] = {};
    for (size_t i = 0; i < std::size(kShownLifts); ++i)
    {
        const SpellFrames open = RenderLowShield(h, PaleGround(), scene, on, kShownLifts[i]);
        const SpellFrames shadowed = RenderLowShield(h, figure, scene, on, kShownLifts[i]);
        shares[i] = MostLiftShare(shadowed, open, xs, ys);
        past[i] = LiftShare(shadowed, open, pastX, pastY);
        wchar_t name[64];
        std::swprintf(name, std::size(name), L"spell-shadow-lift-%.0f.png", kShownLifts[i]);
        surface_light_checks::SaveWorldView(outDir, name, shadowed.lit, scene.world);
    }
    const SpellFrames open = RenderLowShield(h, PaleGround(), scene, on, shipped);
    const SpellFrames shadowed = RenderLowShield(h, figure, scene, on, shipped);
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    std::printf("     a figure %.1f yd tall, %.1f yd from a shield light %.1f yd up: head shadow ends %.2f / %.2f / "
                "%.2f yd from the light at a trace lift of 2 / 3 / 4 yd; most lift share on the ground %.1f to %.1f "
                "yd behind it at lifts 0 / 2 / 3 / 4: %.2f / %.2f / %.2f / %.2f, at %.1f yd %.2f / %.2f / %.2f / "
                "%.2f\n",
                kFigureHeight, kFigureNearFace, kShieldHeight, ShadowTip(kFigureHeight, 2.0f),
                ShadowTip(kFigureHeight, 3.0f), ShadowTip(kFigureHeight, 4.0f), kBehindTheFigure[0],
                kBehindTheFigure[std::size(kBehindTheFigure) - 1], shares[0], shares[1], shares[2], shares[3],
                kPastTheHeadShadow, past[0], past[1], past[2], past[3]);
    Check(shipped > 0.0f && kBehindTheFigure[std::size(kBehindTheFigure) - 1] < ShadowTip(kFigureHeight, shipped) &&
              kPastTheHeadShadow > ShadowTip(kFigureHeight, shipped) && shadowed.lit.rendered &&
              MostLiftShare(shadowed, open, xs, ys) <= kMostLiftKeptInShadow &&
              LiftShare(shadowed, open, pastX, pastY) >= kLiftBackOutOfTheBladeShadow,
          "with SpellLightShadows the lifted trace shadows the ground behind a 2 yd figure beside a shield light "
          "1.2 yd up out to the head's shadow (35% or less of the lift), and leaves the ground past it lit");
    vf_test_set_config(&saved);
}

void CheckATallBlockerKeepsTheShadowOfItsUpperBody(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    UINT x = 0;
    UINT y = 0;
    if (!surface_light_checks::ScenePixel(scene, BehindTheShield(kUpperBodyShadowOnly), x, y))
    {
        Check(false, "the ground behind a figure beside a low shield is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> tall = PaleGround();
    AddFigure(tall, kEarlierNight, kFigureHeight);
    std::vector<SceneVertex> legs = PaleGround();
    AddFigure(legs, kEarlierNight, kLegsHeight);
    const Config on = ShadowConfig(saved, true);
    const float shipped = vf_test_lift_spell_shadow_trace(0.0f);
    vf_test_lift_spell_shadow_trace(shipped);
    const SpellFrames open = RenderLowShield(h, PaleGround(), scene, on, shipped);
    const SpellFrames tallShadow = RenderLowShield(h, tall, scene, on, shipped);
    const SpellFrames legsShadow = RenderLowShield(h, legs, scene, on, shipped);
    const SpellFrames unlifted = RenderLowShield(h, tall, scene, on, 0.0f);
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    surface_light_checks::SaveWorldView(outDir, L"spell-shadow-lift-legs.png", legsShadow.lit, scene.world);
    std::printf("     ground %.1f yd from a shield light %.1f yd up, beyond the legs' shadow (%.2f yd) and inside the "
                "head's (%.2f yd) at a %.1f yd lift: lift share %.2f behind a %.1f yd figure, %.2f behind its %.1f yd "
                "legs, %.2f behind the figure unlifted\n",
                kUpperBodyShadowOnly, kShieldHeight, ShadowTip(kLegsHeight, shipped), ShadowTip(kFigureHeight, shipped),
                shipped, LiftShare(tallShadow, open, x, y), kFigureHeight, LiftShare(legsShadow, open, x, y),
                kLegsHeight, LiftShare(unlifted, open, x, y));
    Check(shipped > 0.0f && ShadowTip(kLegsHeight, shipped) < kUpperBodyShadowOnly &&
              kUpperBodyShadowOnly < ShadowTip(kFigureHeight, shipped) && tallShadow.lit.rendered &&
              LiftShare(tallShadow, open, x, y) <= kMostLiftKeptInShadow &&
              LiftShare(legsShadow, open, x, y) >= kLiftBackOutOfTheBladeShadow,
          "with SpellLightShadows a tall blocker beside a low shield keeps the shadow of its upper body: the ground "
          "only its torso and head shade stays shadowed, and stays lit behind its legs alone");
    vf_test_set_config(&saved);
}

constexpr size_t kFlatGroundVertices = 6;
constexpr size_t kRampGroundVertices = 18;
constexpr int kMapPixelSteps = 8;
constexpr float kFarBladeBeyondTheProbe = 3.0f;
constexpr float kRampSlopeDegrees = 20.0f;
constexpr float kRampLength = 6.0f;
constexpr float kRampProbeBeforeTheBlade = 2.0f;
constexpr float kFarSideOfTheLight[] = {1.0f, 3.0f, 6.0f};
constexpr float kTallBladeBesideTheSpell = 2.0f;
constexpr unsigned kLargestDumpedMap = 2048;

void UseCasters(const std::vector<SceneVertex>& scene, size_t firstCaster)
{
    std::vector<float> positions;
    for (size_t i = firstCaster; i < scene.size(); ++i)
        positions.insert(positions.end(), {scene[i].x, scene[i].y, scene[i].z});
    vf_test_spell_grass_casters(positions.data(), static_cast<unsigned>(positions.size() / 3));
}

void DropCasters()
{
    vf_test_spell_grass_casters(nullptr, 0);
}

Config MapConfig(const Config& saved, int pixelSteps)
{
    Config config = ShadowConfig(saved, true, pixelSteps);
    config.spellGrassShadowMap = true;
    return config;
}

SpellFrames RenderWithCasters(Harness& h, const std::vector<SceneVertex>& ground, Scene& scene, const Config& config,
                              size_t firstCaster = kFlatGroundVertices)
{
    UseCasters(ground, firstCaster);
    const SpellFrames frames = RenderOn(h, ground, scene, config);
    DropCasters();
    return frames;
}

struct MapLooks
{
    SpellFrames trace;
    SpellFrames map;
    SpellFrames mapAndSteps;
};

MapLooks RenderMapLooks(Harness& h, const std::vector<SceneVertex>& ground, Scene& scene, const Config& saved,
                        size_t firstCaster = kFlatGroundVertices)
{
    MapLooks looks;
    looks.trace = RenderOn(h, ground, scene, ShadowConfig(saved, true));
    looks.mapAndSteps = RenderWithCasters(h, ground, scene, MapConfig(saved, kMapPixelSteps), firstCaster);
    looks.map = RenderWithCasters(h, ground, scene, MapConfig(saved, kNoPixelSteps), firstCaster);
    return looks;
}

void SaveMapLooks(const std::wstring& outDir, const wchar_t* subject, const LitFrame& trace, const LitFrame& map,
                  const LitFrame& mapAndSteps, const D3DVIEWPORT9& world)
{
    const std::pair<const wchar_t*, const LitFrame*> looks[] = {
        {L"trace64", &trace}, {L"map0", &map}, {L"map8", &mapAndSteps}};
    for (const auto& look : looks)
    {
        wchar_t name[96];
        std::swprintf(name, std::size(name), L"spell-grass-map-%ls-%ls.png", subject, look.first);
        surface_light_checks::SaveWorldView(outDir, name, *look.second, world);
    }
}

void SaveMapLooks(const std::wstring& outDir, const wchar_t* subject, const MapLooks& looks, const D3DVIEWPORT9& world)
{
    SaveMapLooks(outDir, subject, looks.trace.lit, looks.map.lit, looks.mapAndSteps.lit, world);
}

bool SaveGrassMap(const std::wstring& outDir, const wchar_t* name)
{
    std::vector<float> texels(static_cast<size_t>(kLargestDumpedMap) * kLargestDumpedMap);
    const unsigned size = vf_test_read_spell_grass_map(texels.data(), static_cast<unsigned>(texels.size()));
    if (size == 0)
        return false;
    std::vector<unsigned char> bgra(static_cast<size_t>(size) * size * 4, 255);
    for (size_t i = 0; i < static_cast<size_t>(size) * size; ++i)
    {
        const float depth = std::clamp(texels[i], 0.0f, 1.0f);
        const unsigned char shade = static_cast<unsigned char>(std::lround(depth * 255.0f));
        bgra[i * 4] = bgra[i * 4 + 1] = bgra[i * 4 + 2] = shade;
    }
    return SavePng(outDir + L"\\" + name, size, size, bgra);
}

void AddBladeBeyondTheProbe(std::vector<SceneVertex>& v, const Night& night, float beyond, float height)
{
    const float x = BladeProbe().x + beyond;
    const float y = -0.5f * kLoneBladeWidth;
    AddBox(v, {x, y, 0}, {x + kLoneBladeThickness, y + kLoneBladeWidth, height},
           spell_surface_checks::BladeColour(night));
}

void CheckAGrassMapShadowsALoneBladeWithoutPixelSteps(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    UINT x = 0;
    UINT y = 0;
    if (!surface_light_checks::ScenePixel(scene, BladeProbe(), x, y))
    {
        Check(false, "the ground before the lone blade is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> upright = PaleGround();
    AddLoneBlade(upright, kEarlierNight, 0.0f);
    std::vector<SceneVertex> swayed = PaleGround();
    AddLoneBlade(swayed, kEarlierNight, kLoneBladeWidth);
    const Config map = MapConfig(saved, kNoPixelSteps);
    const SpellFrames open = RenderOn(h, PaleGround(), scene, map);
    const MapLooks looks = RenderMapLooks(h, upright, scene, saved);
    const bool dumped = SaveGrassMap(outDir, L"spell-grass-map-blade-dump.png");
    const SpellFrames besideTheBlade = RenderWithCasters(h, swayed, scene, map);
    const SpellFrames spacedOnly = RenderOn(h, upright, scene, ShadowConfig(saved, true, kNoPixelSteps));
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    SaveMapLooks(outDir, L"blade", looks, scene.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-grass-map-blade-swayed-map0.png", besideTheBlade.lit,
                                        scene.world);
    const float openLift = LinearLiftAt(open, x, y);
    const float mapLift = LinearLiftAt(looks.map, x, y);
    const float swayedLift = LinearLiftAt(besideTheBlade, x, y);
    std::printf("     pale ground 1 yd before a lone blade toward the spell, no per-pixel steps: linear lift %.4f "
                "open, %.4f behind the blade with the grass map, %.4f with the blade swayed one width aside, %.4f "
                "with the map and %d steps, %.4f with the 64-step trace, %.4f with the spaced taps alone; map dump "
                "%s\n",
                openLift, mapLift, swayedLift, LinearLiftAt(looks.mapAndSteps, x, y), kMapPixelSteps,
                LinearLiftAt(looks.trace, x, y), LinearLiftAt(spacedOnly, x, y), dumped ? "saved" : "missing");
    Check(looks.map.lit.rendered && besideTheBlade.lit.rendered && openLift > 0.0f &&
              mapLift <= kMostLiftKeptInShadow * openLift && swayedLift >= kLiftBackOutOfTheBladeShadow * openLift,
          "with the grass shadow map and no per-pixel steps a lone blade between the ground and a spell keeps 35% or "
          "less of the spell's lift on the ground 1 yd behind it, and when the blade sways one width aside the "
          "ground gets 90% or more back");
    vf_test_set_config(&saved);
}

void CheckAGrassMapShadowsFarBlades(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    UINT x = 0;
    UINT y = 0;
    UINT bladeX = 0;
    UINT bladeY = 0;
    if (!surface_light_checks::ScenePixel(scene, BladeProbe(), x, y) ||
        !surface_light_checks::ScenePixel(scene, {BladeProbe().x + kFarBladeBeyondTheProbe, 0, 0}, bladeX, bladeY))
    {
        Check(false, "the ground before a far blade is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> farBlade = PaleGround();
    AddBladeBeyondTheProbe(farBlade, kEarlierNight, kFarBladeBeyondTheProbe, kTallBladeHeight);
    const SpellFrames open = RenderOn(h, PaleGround(), scene, MapConfig(saved, kNoPixelSteps));
    const MapLooks looks = RenderMapLooks(h, farBlade, scene, saved);
    const bool dumped = SaveGrassMap(outDir, L"spell-grass-map-far-blade-dump.png");
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    SaveMapLooks(outDir, L"far-blade", looks, scene.world);
    const float openLift = LinearLiftAt(open, x, y);
    std::printf("     pale ground %.0f yd before a %.0f yd blade %.1f yd from the spell (%u px apart on screen): linear "
                "lift %.4f open, %.4f with the 64-step trace, %.4f with the grass map, %.4f with the map and %d steps; "
                "map dump %s\n",
                kFarBladeBeyondTheProbe, kTallBladeHeight, kCharacterAhead - BladeProbe().x - kFarBladeBeyondTheProbe,
                y - bladeY, openLift, LinearLiftAt(looks.trace, x, y), LinearLiftAt(looks.map, x, y),
                LinearLiftAt(looks.mapAndSteps, x, y), kMapPixelSteps, dumped ? "saved" : "missing");
    Check(looks.map.lit.rendered && openLift > 0.0f && LinearLiftAt(looks.map, x, y) <= kMostLiftKeptInShadow * openLift,
          "with the grass shadow map a blade 3 yd toward the spell, beyond the per-pixel steps, keeps 35% or less of "
          "the spell's lift on the ground behind it");
    vf_test_set_config(&saved);
}

Vec3 BesideTheSpell(float side)
{
    return {kCharacterAhead, side, 0};
}

void CheckAGrassMapLeavesTheFarSideOfTheLightLit(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    UINT farX[std::size(kFarSideOfTheLight)] = {};
    UINT farY[std::size(kFarSideOfTheLight)] = {};
    UINT nearX = 0;
    UINT nearY = 0;
    bool inView = surface_light_checks::ScenePixel(scene, BesideTheSpell(-kTallBladeBesideTheSpell - 1.0f), nearX,
                                                   nearY);
    for (size_t i = 0; i < std::size(kFarSideOfTheLight); ++i)
        inView = inView && surface_light_checks::ScenePixel(scene, BesideTheSpell(kFarSideOfTheLight[i]), farX[i],
                                                            farY[i]);
    if (!inView)
    {
        Check(false, "the ground on both sides of the spell is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> besideTheSpell = PaleGround();
    const Vec3 root = BesideTheSpell(-kTallBladeBesideTheSpell);
    AddBox(besideTheSpell, {root.x - 0.5f * kLoneBladeWidth, root.y, 0},
           {root.x + 0.5f * kLoneBladeWidth, root.y + kLoneBladeThickness, kTallBladeHeight},
           spell_surface_checks::BladeColour(kEarlierNight));
    const SpellFrames open = RenderOn(h, PaleGround(), scene, MapConfig(saved, kNoPixelSteps));
    const MapLooks looks = RenderMapLooks(h, besideTheSpell, scene, saved);
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    SaveMapLooks(outDir, L"beside", looks, scene.world);
    float leastFarSide = 1.0f;
    for (size_t i = 0; i < std::size(kFarSideOfTheLight); ++i)
        leastFarSide = std::min({leastFarSide, LiftShare(looks.map, open, farX[i], farY[i]),
                                 LiftShare(looks.mapAndSteps, open, farX[i], farY[i])});
    const float nearSide = LiftShare(looks.map, open, nearX, nearY);
    std::printf("     a %.0f yd blade %.1f yd beside the spell: lift share 1 yd behind the blade %.2f, least share 1 to 6 "
                "yd on the far side of the light %.2f with the grass map (0 and %d steps), %.2f with the 64-step "
                "trace\n",
                kTallBladeHeight, kTallBladeBesideTheSpell, nearSide, leastFarSide, kMapPixelSteps,
                LiftShare(looks.trace, open, farX[0], farY[0]));
    Check(looks.map.lit.rendered && nearSide <= kMostLiftKeptInShadow && leastFarSide >= kLiftBackOutOfTheBladeShadow,
          "with the grass shadow map a 2 yd blade 2 yd beside the spell shadows the ground behind it and leaves the "
          "ground 1 to 6 yd on the far side of the light with 90% or more of its lift");
    vf_test_set_config(&saved);
}

std::vector<SceneVertex> RampGround(const Night& night, float topX, float slope)
{
    const float bottomX = topX - kRampLength;
    const float drop = -kRampLength * slope;
    const float* albedo = kPaleGroundAlbedo;
    std::vector<SceneVertex> v;
    AddQuad(v, {topX, -2000, 0}, {2000, -2000, 0}, {2000, 2000, 0}, {topX, 2000, 0},
            spell_surface_checks::NightColour(night, albedo, {0, 0, 1}));
    AddQuad(v, {bottomX, -2000, drop}, {topX, -2000, 0}, {topX, 2000, 0}, {bottomX, 2000, drop},
            spell_surface_checks::NightColour(night, albedo, Norm({-slope, 0, 1})));
    AddQuad(v, {-2000, -2000, drop}, {bottomX, -2000, drop}, {bottomX, 2000, drop}, {-2000, 2000, drop},
            spell_surface_checks::NightColour(night, albedo, {0, 0, 1}));
    return v;
}

void CheckAGrassMapShadowsASlope(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    const float slope = std::tan(kRampSlopeDegrees * kPi / 180.0f);
    const float topX = BladeProbe().x + kBladeBeyondTheProbe;
    const Vec3 probe = {topX - kRampProbeBeforeTheBlade, 0, -kRampProbeBeforeTheBlade * slope};
    UINT x = 0;
    UINT y = 0;
    if (!surface_light_checks::ScenePixel(scene, probe, x, y))
    {
        Check(false, "the ramp below the blade is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    const std::vector<SceneVertex> ramp = RampGround(kEarlierNight, topX, slope);
    std::vector<SceneVertex> bladed = ramp;
    AddLoneBlade(bladed, kEarlierNight, 0.0f);
    const SpellFrames open = RenderOn(h, ramp, scene, MapConfig(saved, kNoPixelSteps));
    const MapLooks looks = RenderMapLooks(h, bladed, scene, saved, kRampGroundVertices);
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    SaveMapLooks(outDir, L"ramp", looks, scene.world);
    const float openLift = LinearLiftAt(open, x, y);
    const float lightToBlade = kCharacterAhead - topX;
    const float flatShadowBeyondTheBlade =
        kSpellHeight * lightToBlade / (kSpellHeight - kLoneBladeHeight) - lightToBlade;
    std::printf("     a %.0f degree ramp falling away from the spell below a lone blade, %.0f yd down the ramp (on flat "
                "ground the shadow ends %.2f yd from the blade): linear lift %.4f open, %.4f with the 64-step trace, "
                "%.4f with the grass map, %.4f with the map and %d steps\n",
                kRampSlopeDegrees, kRampProbeBeforeTheBlade, flatShadowBeyondTheBlade, openLift,
                LinearLiftAt(looks.trace, x, y), LinearLiftAt(looks.map, x, y), LinearLiftAt(looks.mapAndSteps, x, y),
                kMapPixelSteps);
    Check(looks.map.lit.rendered && openLift > 0.0f && kRampProbeBeforeTheBlade > flatShadowBeyondTheBlade &&
              LinearLiftAt(looks.map, x, y) <= kMostLiftKeptInShadow * openLift,
          "with the grass shadow map a lone blade shadows a 20 degree slope falling away from the spell beyond where "
          "its shadow on flat ground would end");
    vf_test_set_config(&saved);
}

LitFrame RenderGrazingThicket(Harness& h, Scene& grazing, const std::vector<SceneVertex>& thicket,
                              const Config& config)
{
    h.scene = thicket;
    UseCasters(thicket, kFlatGroundVertices);
    const LitFrame frame = spell_surface_checks::RenderNight(h, kEarlierNight, grazing, config, {true, false});
    DropCasters();
    return frame;
}

void CheckAGrassMapKeepsThinShadowsWhole(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    UINT x = 0;
    UINT y = 0;
    if (!surface_light_checks::ScenePixel(scene, {BladeProbe().x + kBladeBeyondTheProbe, 0, 0}, x, y) ||
        y + kFarShadowFirstRow + kFarShadowRows >= scene.world.Height)
    {
        Check(false, "the ground below a tall blade is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> tall = PaleGround();
    AddTallBlade(tall, kEarlierNight);
    std::vector<SceneVertex> thicket = PaleGround();
    AddThicket(thicket, kEarlierNight);
    const SpellFrames open = RenderOn(h, PaleGround(), scene, MapConfig(saved, kNoPixelSteps));
    const SpellFrames map = RenderWithCasters(h, tall, scene, MapConfig(saved, kNoPixelSteps));
    const SpellFrames mapAndSteps = RenderWithCasters(h, tall, scene, MapConfig(saved, kMapPixelSteps));
    const MapLooks thicketLooks = RenderMapLooks(h, thicket, scene, saved);
    const bool dumped = SaveGrassMap(outDir, L"spell-grass-map-thicket-dump.png");
    Scene grazing = GrazingScene();
    h.scene = thicket;
    const LitFrame grazingTrace =
        spell_surface_checks::RenderNight(h, kEarlierNight, grazing, ShadowConfig(saved, true), {true, false});
    const LitFrame grazingMap = RenderGrazingThicket(h, grazing, thicket, MapConfig(saved, kNoPixelSteps));
    const LitFrame grazingMapAndSteps = RenderGrazingThicket(h, grazing, thicket, MapConfig(saved, kMapPixelSteps));
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    SaveMapLooks(outDir, L"thicket", thicketLooks, scene.world);
    SaveMapLooks(outDir, L"grazing-thicket", grazingTrace, grazingMap, grazingMapAndSteps, grazing.world);
    surface_light_checks::SaveWorldView(outDir, L"spell-grass-map-tall-blade-map0.png", map.lit, scene.world);
    const UINT top = y + kFarShadowFirstRow;
    const UINT left = x - kFarShadowHalfWidth;
    const UINT right = x + kFarShadowHalfWidth;
    const int stripes = StripePixels(map, open, left, top, right, top + kFarShadowRows);
    const int stripesWithSteps = StripePixels(mapAndSteps, open, left, top, right, top + kFarShadowRows);
    std::printf("     ground %u to %u px below a thin blade 2 yd tall in front of the spell, grass map: %d stripe "
                "pixels with no per-pixel steps, %d with %d steps; share at the blade's column %.2f; thicket map "
                "dump %s\n",
                kFarShadowFirstRow, kFarShadowFirstRow + kFarShadowRows, stripes, stripesWithSteps, kMapPixelSteps,
                LiftShare(map, open, x, top + kFarShadowRows / 2), dumped ? "saved" : "missing");
    Check(map.lit.rendered && mapAndSteps.lit.rendered && stripes == 0 && stripesWithSteps == 0,
          "with the grass shadow map a thin blade's far shadow does not break into lines along the blade's edges");
    vf_test_set_config(&saved);
}

void CheckBladesStillTakeTheSpellsLightWithTheGrassMap(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    UINT xs[spell_surface_checks::kProbeCount] = {};
    UINT ys[spell_surface_checks::kProbeCount] = {};
    if (!spell_surface_checks::GroundProbes(scene, xs, ys))
    {
        Check(false, "the ground 1 to 10 yd beyond the spell is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    const std::vector<SceneVertex> grass =
        spell_surface_checks::NightGround(kEarlierNight, spell_surface_checks::kGrassAlbedo, true);
    const SpellFrames map = RenderWithCasters(h, grass, scene, MapConfig(saved, kNoPixelSteps));
    const SpellFrames mapAndSteps = RenderWithCasters(h, grass, scene, MapConfig(saved, kMapPixelSteps));
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    surface_light_checks::SaveWorldView(outDir, L"spell-grass-map-grass-map0.png", map.lit, scene.world);
    const spell_surface_checks::BladeReading blades = spell_surface_checks::ReadBlades(kEarlierNight, scene, map);
    const spell_surface_checks::BladeReading bladesWithSteps =
        spell_surface_checks::ReadBlades(kEarlierNight, scene, mapAndSteps);
    const float ground = spell_surface_checks::BrightestLinear(spell_surface_checks::LiftAt(map, xs[1], ys[1]));
    const float groundWithSteps =
        spell_surface_checks::BrightestLinear(spell_surface_checks::LiftAt(mapAndSteps, xs[1], ys[1]));
    std::printf("     grass blades between the camera and the spell (%d pixels), grass map: mean linear lift %.4f "
                "with no per-pixel steps, %.4f with %d; dark grass 3 yd beyond the spell %.4f and %.4f\n",
                blades.pixels, spell_surface_checks::BrightestLinear(blades),
                spell_surface_checks::BrightestLinear(bladesWithSteps), kMapPixelSteps, ground, groundWithSteps);
    Check(blades.pixels > 0 &&
              spell_surface_checks::BrightestLinear(blades) >= spell_surface_checks::kBladeShareOfTheGround * ground &&
              spell_surface_checks::BrightestLinear(bladesWithSteps) >=
                  spell_surface_checks::kBladeShareOfTheGround * groundWithSteps,
          "with the grass shadow map grass blades whose faces turn away from a spell still take its light");
    vf_test_set_config(&saved);
}

bool SameImage(const Image& a, const Image& b)
{
    return a.w == b.w && a.h == b.h && a.bgra == b.bgra;
}

void CheckAnEmptyGrassMapChangesNothing(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> upright = PaleGround();
    AddLoneBlade(upright, kEarlierNight, 0.0f);
    AddWall(upright, kEarlierNight);
    DropCasters();
    const SpellFrames traceOnly = RenderOn(h, upright, scene, ShadowConfig(saved, true));
    const SpellFrames emptyMap = RenderOn(h, upright, scene, MapConfig(saved, Config{}.spellShadowPixelSteps));
    const SpellFrames spacedOnly = RenderOn(h, upright, scene, ShadowConfig(saved, true, kNoPixelSteps));
    const SpellFrames emptyMapSpaced = RenderOn(h, upright, scene, MapConfig(saved, kNoPixelSteps));
    const bool drawn = SaveGrassMap(outDir, L"spell-grass-map-empty-dump.png");
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    std::printf("     a blade and a wall with no grass casters: map on and off give %s images with 64 per-pixel "
                "steps, %s with none; empty map %s\n",
                SameImage(traceOnly.lit.image, emptyMap.lit.image) ? "identical" : "different",
                SameImage(spacedOnly.lit.image, emptyMapSpaced.lit.image) ? "identical" : "different",
                drawn ? "drawn" : "not drawn");
    Check(emptyMap.lit.rendered && emptyMapSpaced.lit.rendered && drawn &&
              SameImage(traceOnly.lit.image, emptyMap.lit.image) &&
              SameImage(spacedOnly.lit.image, emptyMapSpaced.lit.image),
          "with no grass casters the grass shadow map is drawn empty and leaves the image byte-identical to the trace "
          "alone");
    vf_test_set_config(&saved);
}

void CheckAWallShadowsWithTheGrassMapAndNoPixelSteps(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    UINT x = 0;
    UINT y = 0;
    UINT beyondX[std::size(kBeyondTheSpell)] = {};
    UINT beyondY[std::size(kBeyondTheSpell)] = {};
    bool inView = surface_light_checks::ScenePixel(scene, kGroundBeforeTheWall, x, y);
    for (size_t i = 0; i < std::size(kBeyondTheSpell); ++i)
        inView = inView && surface_light_checks::ScenePixel(scene, {kCharacterAhead + kBeyondTheSpell[i], 0, 0},
                                                            beyondX[i], beyondY[i]);
    if (!inView)
    {
        Check(false, "the ground before the wall and the ground beyond the spell are in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> walled = PaleGround();
    AddWall(walled, kEarlierNight);
    const Config map = MapConfig(saved, kNoPixelSteps);
    const SpellFrames open = RenderOn(h, PaleGround(), scene, map);
    const SpellFrames shadowed = RenderWithCasters(h, walled, scene, map, walled.size());
    const SpellFrames unshadowed = RenderOn(h, walled, scene, ShadowConfig(saved, false));
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    surface_light_checks::SaveWorldView(outDir, L"spell-grass-map-wall-map0.png", shadowed.lit, scene.world);
    const float openLift = LinearLiftAt(open, x, y);
    const float shadowedLift = LinearLiftAt(shadowed, x, y);
    int beyond = 0;
    for (size_t i = 0; i < std::size(kBeyondTheSpell); ++i)
        beyond = std::max(beyond, MostStepsApart(shadowed.lit.image, unshadowed.lit.image, beyondX[i], beyondY[i]));
    std::printf("     pale ground 1 yd before a wall, grass map on and no per-pixel steps: linear lift %.4f open, "
                "%.4f walled; ground beyond the spell differs by at most %d steps from SpellLightShadows=0\n",
                openLift, shadowedLift, beyond);
    Check(shadowed.lit.rendered && openLift > 0.0f && shadowedLift <= kMostLiftKeptInShadow * openLift &&
              beyond <= kStepsBeyondTheSpell,
          "with the grass shadow map on and no per-pixel steps a wall between the ground and a spell still keeps 35% "
          "or less of the spell's lift on the ground before it, and the ground beyond the spell stays within 2 steps");
    vf_test_set_config(&saved);
}

constexpr float kAboveEverySpellLight = 1.0e3f;
constexpr float kEveryLitPixelTraced = 1.0f / 1024.0f;
constexpr int kUnseenSteps = 2;

Config GatedConfig(const Config& saved, bool shadows, float faintestShadowedLight)
{
    Config config = ShadowConfig(saved, shadows);
    config.spellShadowFaintestLight = faintestShadowedLight;
    return config;
}

struct ImageGap
{
    int most = 0;
    double mean = 0.0;
    int pixelsPastUnseen = 0;
};

ImageGap GapBetween(const Image& a, const Image& b)
{
    ImageGap gap;
    if (a.w != b.w || a.h != b.h || a.bgra.empty())
    {
        gap.most = 255;
        return gap;
    }
    double total = 0.0;
    for (UINT y = 0; y < a.h; ++y)
        for (UINT x = 0; x < a.w; ++x)
        {
            const int apart = MostStepsApart(a, b, x, y);
            const unsigned char* p = a.At(x, y);
            const unsigned char* q = b.At(x, y);
            for (int channel = 0; channel < 3; ++channel)
                total += std::abs(p[channel] - q[channel]);
            gap.most = std::max(gap.most, apart);
            gap.pixelsPastUnseen += apart > kUnseenSteps ? 1 : 0;
        }
    gap.mean = total / (3.0 * a.w * a.h);
    return gap;
}

struct GatedView
{
    const wchar_t* name;
    std::vector<SceneVertex> ground;
    bool grazing;
};

std::vector<GatedView> GatedViews()
{
    std::vector<GatedView> views = {{L"wall", PaleGround(), false},
                                    {L"blade", PaleGround(), false},
                                    {L"thicket", PaleGround(), false},
                                    {L"grazing-thicket", PaleGround(), true}};
    AddWall(views[0].ground, kEarlierNight);
    AddLoneBlade(views[1].ground, kEarlierNight, 0.0f);
    AddThicket(views[2].ground, kEarlierNight);
    AddThicket(views[3].ground, kEarlierNight);
    return views;
}

LitFrame RenderGatedView(Harness& h, const GatedView& view, const Config& config)
{
    Scene scene = view.grazing ? GrazingScene() : spell_surface_checks::NightScene();
    h.scene = view.ground;
    return spell_surface_checks::RenderNight(h, kEarlierNight, scene, config, {true, false});
}

void CheckASpellLightBelowTheTraceGateIsNotShadowed(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    int untracedApart = 0;
    int shippedShadowed = 0;
    bool rendered = true;
    for (const GatedView& view : GatedViews())
    {
        const LitFrame off = RenderGatedView(h, view, GatedConfig(saved, false, kAboveEverySpellLight));
        const LitFrame untraced = RenderGatedView(h, view, GatedConfig(saved, true, kAboveEverySpellLight));
        const LitFrame shipped = RenderGatedView(h, view, ShadowConfig(saved, true));
        rendered = rendered && off.rendered && untraced.rendered && shipped.rendered;
        untracedApart = std::max(untracedApart, GapBetween(untraced.image, off.image).most);
        shippedShadowed += GapBetween(shipped.image, off.image).pixelsPastUnseen;
    }
    Scene scene = spell_surface_checks::NightScene();
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    std::printf("     wall, blade, thicket and grazing thicket: SpellLightShadows=1 with the trace gate above every "
                "spell light differs from 0 by at most %d steps; with the shipped gate (1/%.0f) %d pixels differ by "
                "more than %d\n",
                untracedApart, 1.0f / Config{}.spellShadowFaintestLight, shippedShadowed, kUnseenSteps);
    Check(rendered && untracedApart == 0 && shippedShadowed > 0,
          "a spell light below the trace gate is not traced: shadows on and off are byte-identical there, and with "
          "the shipped gate the same views still show shadows");
    vf_test_set_config(&saved);
}

void CheckTheTraceGateLeavesShadowsUnseenlyChanged(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    ImageGap widest;
    bool rendered = true;
    for (const GatedView& view : GatedViews())
    {
        const LitFrame everyPixel = RenderGatedView(h, view, GatedConfig(saved, true, kEveryLitPixelTraced));
        const LitFrame shipped = RenderGatedView(h, view, ShadowConfig(saved, true));
        rendered = rendered && everyPixel.rendered && shipped.rendered;
        const ImageGap gap = GapBetween(shipped.image, everyPixel.image);
        std::printf("     %ls: shipped trace gate 1/%.0f against 1/1024: most %d steps, mean %.4f, %d pixels past %d\n",
                    view.name, 1.0f / Config{}.spellShadowFaintestLight, gap.most, gap.mean, gap.pixelsPastUnseen,
                    kUnseenSteps);
        widest.most = std::max(widest.most, gap.most);
    }
    Scene scene = spell_surface_checks::NightScene();
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    Check(rendered && widest.most <= kUnseenSteps,
          "the shipped trace gate changes no pixel of the wall, blade and thicket views by more than 2 steps against "
          "tracing every lit pixel");
    vf_test_set_config(&saved);
}

struct Unit
{
    const wchar_t* name;
    float radius;
    float height;
    float fromTheLight;
};

constexpr Unit kPerson = {L"person", 0.4f, 2.0f, 2.0f};
constexpr Unit kBoss = {L"boss", 1.2f, 5.0f, 3.0f};
constexpr float kBehindTheUnit[] = {3.0f, 6.0f};
constexpr int kStripeSides = 3;
constexpr float kAcrossTheBody[kStripeSides] = {-1.0f, 0.0f, 1.0f};
constexpr float kWidthsPastTheShadowEdge = 1.0f;
constexpr float kLeastLiftKeptBeside = 0.9f;
constexpr float kBodyThickness = 0.6f;
constexpr float kPastTheDrawnBody[] = {7.0f, 9.0f};
constexpr float kBeyondEverySpellReach = 30.0f;
constexpr uint64_t kFirstUnitGuid = 0xF130000000000001ull;

float UnitX(const Unit& unit)
{
    return kCharacterAhead + unit.fromTheLight;
}

WaterContact UnitContact(const Unit& unit, float x)
{
    WaterContact contact;
    const Vec3 feet = Add(kGameLikeWorldOffset, {x, 0, 0});
    contact.guid = kFirstUnitGuid;
    contact.position[0] = feet.x;
    contact.position[1] = feet.y;
    contact.position[2] = feet.z;
    contact.radius = unit.radius;
    contact.height = unit.height;
    return contact;
}

WaterContact UnitContact(const Unit& unit)
{
    return UnitContact(unit, UnitX(unit));
}

void AddBody(std::vector<SceneVertex>& v, const Night& night, const Unit& unit)
{
    const float x = UnitX(unit);
    AddBox(v, {x - 0.5f * kBodyThickness, -unit.radius, 0}, {x + 0.5f * kBodyThickness, unit.radius, unit.height},
           SideColour(night, kPaleGroundAlbedo));
}

FrameInputs ShieldInputs(Scene& scene, const Config& config)
{
    FrameInputs input = spell_surface_checks::NightInputs(kEarlierNight, scene, config, {});
    spell_surface_checks::AddLight(input, config, {kCharacterAhead, 0, kShieldHeight}, kEarlierNight.spellDiffuse,
                                   spell_surface_checks::kSpellAttenuation, LocalLightSource::Spell);
    return input;
}

WaterContactFrame UnitFrame(const std::vector<WaterContact>& units)
{
    WaterContactFrame frame;
    frame.count = static_cast<uint32_t>(std::min<size_t>(units.size(), kMaxShadowUnits));
    std::copy(units.begin(), units.begin() + frame.count, frame.contacts);
    return frame;
}

SpellFrames RenderShieldAmong(Harness& h, const std::vector<SceneVertex>& ground, Scene& scene, const Config& config,
                              const std::vector<WaterContact>& units)
{
    h.scene = ground;
    SpellFrames frames;
    frames.unlit = spell_surface_checks::RenderNight(h, kEarlierNight, scene, config, {});
    frames.lit = spell_surface_checks::RenderSettled(h, scene, config, [&] {
        FrameInputs input = ShieldInputs(scene, config);
        input.shadowUnits = UnitFrame(units);
        return input;
    });
    return frames;
}

struct StripeProbes
{
    UINT behindX[std::size(kBehindTheUnit) * kStripeSides] = {};
    UINT behindY[std::size(kBehindTheUnit) * kStripeSides] = {};
    UINT besideX[std::size(kBehindTheUnit) * 2] = {};
    UINT besideY[std::size(kBehindTheUnit) * 2] = {};
};

float ShadowHalfWidth(const Unit& unit, float fromTheLight)
{
    return unit.radius * fromTheLight / unit.fromTheLight;
}

bool UnitStripeProbes(const Scene& scene, const Unit& unit, StripeProbes& probes)
{
    bool inView = true;
    for (size_t i = 0; i < std::size(kBehindTheUnit); ++i)
    {
        const float fromTheLight = unit.fromTheLight + kBehindTheUnit[i];
        const float x = kCharacterAhead + fromTheLight;
        for (int side = 0; side < kStripeSides; ++side)
        {
            const size_t probe = i * kStripeSides + side;
            inView = inView && surface_light_checks::ScenePixel(scene, {x, kAcrossTheBody[side] * unit.radius, 0},
                                                                probes.behindX[probe], probes.behindY[probe]);
        }
        const float aside = ShadowHalfWidth(unit, fromTheLight) + kWidthsPastTheShadowEdge * 2.0f * unit.radius;
        for (int side = 0; side < 2; ++side)
            inView = inView && surface_light_checks::ScenePixel(scene, {x, side == 0 ? -aside : aside, 0},
                                                                probes.besideX[i * 2 + side],
                                                                probes.besideY[i * 2 + side]);
    }
    return inView;
}

float MostLiftShareBehind(const SpellFrames& shadowed, const SpellFrames& open, const StripeProbes& probes)
{
    float most = 0.0f;
    for (size_t i = 0; i < std::size(probes.behindX); ++i)
        most = std::max(most, LiftShare(shadowed, open, probes.behindX[i], probes.behindY[i]));
    return most;
}

float LeastLiftShareBeside(const SpellFrames& shadowed, const SpellFrames& open, const StripeProbes& probes)
{
    float least = std::numeric_limits<float>::max();
    for (size_t i = 0; i < std::size(probes.besideX); ++i)
        least = std::min(least, LiftShare(shadowed, open, probes.besideX[i], probes.besideY[i]));
    return least;
}

void SaveUnitLooks(Harness& h, const std::wstring& outDir, const Unit& unit, const Config& config)
{
    std::vector<SceneVertex> body = PaleGround();
    AddBody(body, kEarlierNight, unit);
    const std::vector<WaterContact> units = {UnitContact(unit)};
    Scene scenes[] = {spell_surface_checks::NightScene(), GrazingScene()};
    const wchar_t* sceneNames[] = {L"night", L"grazing"};
    for (size_t i = 0; i < std::size(scenes); ++i)
    {
        const SpellFrames traced = RenderShieldAmong(h, body, scenes[i], config, {});
        const SpellFrames capsules = RenderShieldAmong(h, body, scenes[i], config, units);
        wchar_t name[96];
        std::swprintf(name, std::size(name), L"spell-shadow-%ls-%ls-trace.png", unit.name, sceneNames[i]);
        surface_light_checks::SaveWorldView(outDir, name, traced.lit, scenes[i].world);
        std::swprintf(name, std::size(name), L"spell-shadow-%ls-%ls-capsule.png", unit.name, sceneNames[i]);
        surface_light_checks::SaveWorldView(outDir, name, capsules.lit, scenes[i].world);
    }
}

void PrintTheDrawnBodysTraceShadow(Harness& h, const Unit& unit)
{
    Config saved;
    vf_test_get_config(&saved);
    const Config config = ShadowConfig(saved, true);
    Scene scene = spell_surface_checks::NightScene();
    UINT xs[std::size(kPastTheDrawnBody)] = {};
    UINT ys[std::size(kPastTheDrawnBody)] = {};
    bool inView = true;
    for (size_t i = 0; i < std::size(kPastTheDrawnBody); ++i)
        inView = inView &&
                 surface_light_checks::ScenePixel(scene, {UnitX(unit) + kPastTheDrawnBody[i], 0, 0}, xs[i], ys[i]);
    if (!inView)
    {
        Check(false, "the ground past a drawn body is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> body = PaleGround();
    AddBody(body, kEarlierNight, unit);
    const SpellFrames open = RenderShieldAmong(h, PaleGround(), scene, config, {});
    const SpellFrames traced = RenderShieldAmong(h, body, scene, config, {});
    const SpellFrames capsule = RenderShieldAmong(h, body, scene, config, {UnitContact(unit)});
    std::printf("     a %.1f yd thick box body %.1f yd wide and %.1f yd tall, %.1f yd beyond a shield light %.1f yd "
                "up, depth trace only: lift share %.2f / %.2f on the ground %.0f / %.0f yd behind it (%.2f / %.2f with its "
                "capsule)\n",
                kBodyThickness, 2.0f * unit.radius, unit.height, unit.fromTheLight, kShieldHeight,
                LiftShare(traced, open, xs[0], ys[0]), LiftShare(traced, open, xs[1], ys[1]), kPastTheDrawnBody[0],
                kPastTheDrawnBody[1], LiftShare(capsule, open, xs[0], ys[0]), LiftShare(capsule, open, xs[1], ys[1]));
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    vf_test_set_config(&saved);
}

void CheckAUnitCapsuleShadowsAStripe(Harness& h, const std::wstring& outDir, const Unit& unit, const char* message)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    StripeProbes probes;
    if (!UnitStripeProbes(scene, unit, probes))
    {
        Check(false, "the ground behind and beside a unit beyond a shield light is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    const Config on = ShadowConfig(saved, true);
    const SpellFrames open = RenderShieldAmong(h, PaleGround(), scene, on, {});
    const SpellFrames shadowed = RenderShieldAmong(h, PaleGround(), scene, on, {UnitContact(unit)});
    SaveUnitLooks(h, outDir, unit, on);
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    const float behind = MostLiftShareBehind(shadowed, open, probes);
    const float beside = LeastLiftShareBeside(shadowed, open, probes);
    std::printf("     a %ls capsule (radius %.1f, height %.1f yd) %.1f yd beyond a shield light %.1f yd up: most lift "
                "share %.2f on the ground %.0f and %.0f yd behind it across its width, least %.2f one width past the "
                "shadow's edge\n",
                unit.name, unit.radius, unit.height, unit.fromTheLight, kShieldHeight, behind, kBehindTheUnit[0],
                kBehindTheUnit[1], beside);
    Check(shadowed.lit.rendered && behind <= kMostLiftKeptInShadow && beside >= kLeastLiftKeptBeside, message);
    vf_test_set_config(&saved);
}

void CheckAPersonsCapsuleShadowsABodyWideStripe(Harness& h, const std::wstring& outDir)
{
    CheckAUnitCapsuleShadowsAStripe(h, outDir, kPerson,
                                    "with SpellLightShadows a person's capsule 2 yd beyond a shield light keeps 35% "
                                    "or less of the lift on the ground 3 and 6 yd behind it across its width, and 90% "
                                    "or more one width past the shadow's edge");
    PrintTheDrawnBodysTraceShadow(h, kPerson);
}

void CheckABossCapsuleShadowsAStripeAsWideAsItself(Harness& h, const std::wstring& outDir)
{
    CheckAUnitCapsuleShadowsAStripe(h, outDir, kBoss,
                                    "with SpellLightShadows a boss's capsule (radius 1.2, 5 yd tall) 3 yd beyond a "
                                    "shield light keeps 35% or less of the lift on the ground 3 and 6 yd behind it "
                                    "across its whole width, and 90% or more one width past the shadow's edge");
}

constexpr float kInsideTheFaceEdge = 0.05f;
constexpr int kFaceColumns = 9;
constexpr int kFaceRows = 25;
constexpr int kStepsOnTheOwnFace = 2;

std::vector<Vec3> FaceTowardTheLight(const Unit& unit)
{
    const float x = UnitX(unit) - 0.5f * kBodyThickness;
    const float side = unit.radius - kInsideTheFaceEdge;
    const float bottom = kInsideTheFaceEdge;
    const float top = unit.height - kInsideTheFaceEdge;
    std::vector<Vec3> points;
    for (int row = 0; row < kFaceRows; ++row)
        for (int column = 0; column < kFaceColumns; ++column)
            points.push_back({x, -side + 2.0f * side * column / (kFaceColumns - 1),
                              bottom + (top - bottom) * row / (kFaceRows - 1)});
    return points;
}

void CheckAUnitsOwnFaceKeepsTheLightWithItsCapsule(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = GrazingScene();
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    const Config on = ShadowConfig(saved, true);
    int most = 0;
    bool rendered = true;
    bool inView = true;
    for (const Unit* unit : {&kPerson, &kBoss})
    {
        std::vector<SceneVertex> body = PaleGround();
        AddBody(body, kEarlierNight, *unit);
        const SpellFrames traced = RenderShieldAmong(h, body, scene, on, {});
        const SpellFrames capsule = RenderShieldAmong(h, body, scene, on, {UnitContact(*unit)});
        rendered = rendered && traced.lit.rendered && capsule.lit.rendered;
        for (const Vec3& point : FaceTowardTheLight(*unit))
        {
            UINT x = 0;
            UINT y = 0;
            inView = inView && surface_light_checks::ScenePixel(scene, point, x, y);
            if (inView)
                most = std::max(most, MostStepsApart(traced.lit.image, capsule.lit.image, x, y));
        }
    }
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    std::printf("     the light-facing faces of a person's and a boss's box body (%d by %d points each): at most %d "
                "steps between the trace alone and the trace with the unit's capsule\n",
                kFaceColumns, kFaceRows, most);
    Check(rendered && inView && most <= kStepsOnTheOwnFace,
          "a unit's capsule does not shadow the unit's own faces toward the light, corners outside the capsule "
          "included");
    vf_test_set_config(&saved);
}

bool ImageUnchangedBy(Harness& h, const std::vector<SceneVertex>& ground, Scene& scene, const Config& config,
                      const std::vector<WaterContact>& units, const SpellFrames& without)
{
    const SpellFrames with = RenderShieldAmong(h, ground, scene, config, units);
    return with.lit.rendered && SameImage(with.lit.image, without.lit.image);
}

void CheckTheCastersOwnCapsuleThrowsNoShadow(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> body = PaleGround();
    AddBody(body, kEarlierNight, kPerson);
    const Config on = ShadowConfig(saved, true);
    const SpellFrames without = RenderShieldAmong(h, body, scene, on, {});
    const bool unchanged = ImageUnchangedBy(h, body, scene, on, {UnitContact(kPerson, kCharacterAhead)}, without);
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    Check(without.lit.rendered && unchanged,
          "the caster's own capsule, which holds the shield light, throws no shadow: the image is byte-identical to "
          "one without it");
    vf_test_set_config(&saved);
}

constexpr float kHandGlowFromTheAxis = 1.0f;

void CheckACasterBesideItsHandGlowThrowsNoShadow(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    const Config on = ShadowConfig(saved, true);
    const SpellFrames without = RenderShieldAmong(h, PaleGround(), scene, on, {});
    const bool unchanged = ImageUnchangedBy(h, PaleGround(), scene, on,
                                            {UnitContact(kPerson, kCharacterAhead + kHandGlowFromTheAxis)}, without);
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    Check(without.lit.rendered && unchanged,
          "a person's capsule 1 yd from a light 1.2 yd up (a hand glow, or a light running ahead of the body), "
          "inside the trace's clear radius, throws no shadow: the image is byte-identical to one without it");
    vf_test_set_config(&saved);
}

void CheckAnOutOfReachOrFlatCapsuleChangesNothing(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    std::vector<SceneVertex> body = PaleGround();
    AddBody(body, kEarlierNight, kPerson);
    const Config on = ShadowConfig(saved, true);
    const SpellFrames without = RenderShieldAmong(h, body, scene, on, {});
    Unit flat = kPerson;
    flat.height = 0.0f;
    const bool farUnchanged = ImageUnchangedBy(
        h, body, scene, on, {UnitContact(kPerson, kCharacterAhead + kBeyondEverySpellReach)}, without);
    const bool flatUnchanged = ImageUnchangedBy(h, body, scene, on, {UnitContact(flat)}, without);
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = withoutTheNightGround;
    Check(without.lit.rendered && farUnchanged && flatUnchanged,
          "a capsule beyond the shield light's reach, or one of zero height, leaves the image byte-identical");
    vf_test_set_config(&saved);
}

struct HookedFrame
{
    LitFrame frame;
    unsigned reads = 0;
};

template <typename MakeInputs>
HookedFrame RenderSettledThroughTheHooks(Harness& h, Scene& scene, const Config& config,
                                         const std::vector<WaterContact>& units, int worldDonesPerFrame,
                                         MakeInputs makeInputs)
{
    vf_test_set_config(&config);
    vf_test_hook_spell_shadow_units(units.data(), static_cast<unsigned>(units.size()));
    const unsigned before = vf_test_hook_spell_shadow_unit_reads();
    HookedFrame hooked;
    for (int settle = 0; settle < spell_surface_checks::kSettlingFrames; ++settle)
    {
        const FrameInputs input = makeInputs();
        vf_test_use_fog_hook_client(&input);
        vf_test_hook_frame_begin();
        h.BeginFrame();
        h.DrawScene(scene.eye, scene.view, scene.projection, scene.world);
        for (int i = 0; i < worldDonesPerFrame; ++i)
            vf_test_hook_world_done();
        hooked.frame.image = Capture(h.dev);
        hooked.frame.rendered = true;
        vf_test_hook_frame_end();
        h.dev->EndScene();
        h.dev->Present(nullptr, nullptr, nullptr, nullptr);
    }
    hooked.reads = vf_test_hook_spell_shadow_unit_reads() - before;
    vf_test_hook_spell_shadow_units(nullptr, 0);
    return hooked;
}

struct HookedShield
{
    SpellFrames frames;
    unsigned reads = 0;
};

HookedShield RenderShieldThroughTheHooks(Harness& h, Scene& scene, const Config& config,
                                         const std::vector<WaterContact>& units, int worldDonesPerFrame = 1)
{
    h.scene = PaleGround();
    HookedShield shield;
    const HookedFrame unlit = RenderSettledThroughTheHooks(h, scene, config, {}, 1, [&] {
        return spell_surface_checks::NightInputs(kEarlierNight, scene, config, {});
    });
    const HookedFrame lit = RenderSettledThroughTheHooks(h, scene, config, units, worldDonesPerFrame,
                                                         [&] { return ShieldInputs(scene, config); });
    shield.frames = {unlit.frame, lit.frame};
    shield.reads = lit.reads;
    return shield;
}

void RestoreAfterHookedFrames(Harness& h, Scene& scene, const std::vector<SceneVertex>& ground, const Config& saved)
{
    spell_surface_checks::RenderNight(h, kEarlierNight, scene, saved, {});
    h.scene = ground;
    vf_test_set_config(&saved);
}

void CheckTheHookedUnitListShadowsTheGroundBehindAPerson(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    StripeProbes probes;
    if (!UnitStripeProbes(scene, kPerson, probes))
    {
        Check(false, "the ground behind and beside a unit beyond a shield light is in view");
        return;
    }
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    const Config on = ShadowConfig(saved, true);
    const HookedShield open = RenderShieldThroughTheHooks(h, scene, on, {});
    const HookedShield shadowed = RenderShieldThroughTheHooks(h, scene, on, {UnitContact(kPerson)});
    RestoreAfterHookedFrames(h, scene, withoutTheNightGround, saved);
    const float behind = MostLiftShareBehind(shadowed.frames, open.frames, probes);
    const float beside = LeastLiftShareBeside(shadowed.frames, open.frames, probes);
    std::printf("     through the world-done hook, a person from the unit gather: most lift share %.2f behind it, "
                "least %.2f beside its shadow; %u gathers in %d frames\n",
                behind, beside, shadowed.reads, spell_surface_checks::kSettlingFrames);
    Check(shadowed.reads == static_cast<unsigned>(spell_surface_checks::kSettlingFrames) &&
              behind <= kMostLiftKeptInShadow && beside >= kLeastLiftKeptBeside,
          "with SpellLightShadows and a spell light slotted, the world-done hook gathers the units once a frame and a "
          "person among them shadows the ground behind it (35% or less of the lift) and not beside its shadow");
}

void CheckTheUnitGatherWaitsForShadowsAndASpellLight(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    const std::vector<WaterContact> person = {UnitContact(kPerson)};
    const Config off = ShadowConfig(saved, false);
    const Config on = ShadowConfig(saved, true);
    const HookedShield offWithout = RenderShieldThroughTheHooks(h, scene, off, {});
    const HookedShield offWith = RenderShieldThroughTheHooks(h, scene, off, person);
    h.scene = PaleGround();
    const HookedFrame noSpell = RenderSettledThroughTheHooks(h, scene, on, person, 1, [&] {
        return spell_surface_checks::NightInputs(kEarlierNight, scene, on, {});
    });
    RestoreAfterHookedFrames(h, scene, withoutTheNightGround, saved);
    std::printf("     gathers: %u with SpellLightShadows=0, %u with no spell light slotted\n", offWith.reads,
                noSpell.reads);
    Check(offWith.reads == 0 && SameImage(offWith.frames.lit.image, offWithout.frames.lit.image),
          "with SpellLightShadows=0 the unit gather is not called and the image is byte-identical to one without "
          "units");
    Check(noSpell.reads == 0, "with SpellLightShadows=1 but no spell light slotted the unit gather is not called");
}

void CheckTheUnitGatherRunsOnceAFrame(Harness& h, const std::wstring& outDir)
{
    Config saved;
    vf_test_get_config(&saved);
    Scene scene = spell_surface_checks::NightScene();
    const std::vector<SceneVertex> withoutTheNightGround = h.scene;
    const HookedShield twice =
        RenderShieldThroughTheHooks(h, scene, ShadowConfig(saved, true), {UnitContact(kPerson)}, 2);
    RestoreAfterHookedFrames(h, scene, withoutTheNightGround, saved);
    std::printf("     two fog reads a frame: %u gathers in %d frames\n", twice.reads,
                spell_surface_checks::kSettlingFrames);
    Check(twice.reads == static_cast<unsigned>(spell_surface_checks::kSettlingFrames),
          "a frame that reads the fog inputs twice gathers the units once");
}

void CheckTheShadowUnitWalkKeepsDryUnits()
{
    using namespace water_contact_checks;
    const float centre[3] = {0.0f, 0.0f, kSurfaceZ};
    SyntheticObjects world;
    UnitFixture dry = WadingUnit(1, 2.0f, 1.0f);
    dry.liquidFlags = 0;
    world.AddUnit(dry);
    world.AddUnit(WadingUnit(2, -1.0f, 0.5f));
    UnitFixture player = WadingUnit(3, -3.0f, 0.5f);
    player.typeMask = kPlayerTypeMask;
    player.liquidFlags = kLiquidBelowFlags;
    world.AddUnit(player);
    UnitFixture unloaded = WadingUnit(4, 4.0f, 0.0f);
    unloaded.entity = false;
    world.AddUnit(unloaded);
    UnitFixture passenger = WadingUnit(5, 0.25f, 0.5f);
    passenger.transportGuid = 0xF120000000001234ull;
    const float deck[3] = {0.5f, -0.25f, kSurfaceZ + 3.0f};
    std::copy(deck, deck + 3, passenger.entityPosition);
    world.AddUnit(passenger);
    UnitFixture gameObject = WadingUnit(6, 1.0f, 1.0f);
    gameObject.typeMask = kGameObjectTypeMask;
    UnitFixture detached = WadingUnit(7, 1.0f, 1.0f);
    detached.movementInBlock = false;
    UnitFixture broken = WadingUnit(8, 1.0f, 1.0f);
    broken.radius = std::numeric_limits<float>::quiet_NaN();
    UnitFixture flat = WadingUnit(9, 1.0f, 1.0f);
    flat.height = 0.0f;
    UnitFixture negative = WadingUnit(10, 1.0f, 1.0f);
    negative.radius = -0.5f;
    UnitFixture towering = WadingUnit(11, 1.0f, 1.0f);
    towering.height = kMaxShadowUnitSize + 1.0f;
    UnitFixture distant = WadingUnit(12, kShadowUnitRange + 1.0f, 0.0f);
    UnitFixture strandedPassenger = WadingUnit(13, 1.0f, 1.0f);
    strandedPassenger.transportGuid = 0xF120000000001235ull;
    strandedPassenger.entity = false;
    for (const UnitFixture* rejected :
         {&gameObject, &detached, &broken, &flat, &negative, &towering, &distant, &strandedPassenger})
        world.AddUnit(*rejected);
    WaterContactFrame frame;
    const bool captured = engine::CaptureShadowUnitsFrom(world.Manager(), centre, frame);
    WaterContactFrame water;
    engine::CaptureWaterContactsFrom(world.Manager(), centre, water);
    const WaterContact* dryUnit = ContactOf(frame, 1);
    const WaterContact* rider = ContactOf(frame, 5);
    std::printf("     synthetic object manager: %u shadow units (the water walk keeps %u)\n", frame.count, water.count);
    Check(captured && frame.count == 5 && dryUnit && ContactOf(frame, 2) && ContactOf(frame, 3) &&
              ContactOf(frame, 4) && rider && frame.contacts[0].guid == 5,
          "the shadow unit walk keeps units and players wet or dry, with or without a loaded model, nearest first, "
          "and skips game objects, units without the movement block, sizes that are not finite, zero, negative or "
          "over 20 yd, units beyond 48 yd and passengers without a world entity");
    Check(dryUnit && dryUnit->radius == kUnitRadius && dryUnit->height == kUnitHeight &&
              dryUnit->position[0] == dry.position[0] && rider && rider->position[0] == deck[0] &&
              rider->position[2] == deck[2],
          "a shadow unit carries the raw position (a passenger its world entity's), the collision radius and height");
}
}
