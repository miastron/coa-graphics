#pragma once

namespace spell_light_checks
{
using local_light_stabiliser_checks::CaptureInView;
using local_light_stabiliser_checks::ForwardCamera;
using local_light_stabiliser_checks::kStabiliserFrameSeconds;
using local_light_stabiliser_checks::StabiliserLight;
using local_light_stabiliser_checks::StepFrame;
using local_light_stabiliser_checks::Uploads;

constexpr uint32_t kEmitterWords = 0x240 / 4;
constexpr uint32_t kElementCount = 3;
constexpr uint32_t kSpellElement = 2;
constexpr uint32_t kModelWords = 0x134 / 4;
constexpr uint32_t kSharedWords = 0x154 / 4;
constexpr uint32_t kSceneWords = 0x104 / 4;
constexpr uint32_t kModelDataWords = 0xBC / 4;
constexpr uint32_t kTrackWords = 4;
constexpr uint32_t kSceneRenderWords = 0x60 / 4;
constexpr uint32_t kBatchedFrameWords = 0x14 / 4;
constexpr uint32_t kFullParticles = 8;
constexpr float kGlowTolerance = 1e-4f;
constexpr float kFrontDepth = 10.0f;
constexpr float kBehindDepth = -50.0f;
constexpr double kSpellFadeCheckSeconds = 0.2;
constexpr int kSpellFadeInFrames = 4;
constexpr float kSpellJumpYards = 3.5f;
constexpr int kSpellJumpFrames = 6;
constexpr float kTrailLength = 10.0f;
constexpr float kTrailHalfWidth = 0.5f;
constexpr float kMissileStep = 0.5f;
constexpr float kDriftStep = 0.02f;
constexpr float kQuickFrameStep = 0.125f;
constexpr float kQuickFrameSeconds = 1.0f / 240.0f;
constexpr float kSlowFrameSeconds = 1.0f / 30.0f;
constexpr float kEmitterOriginInBounds[3] = {12.0f, 22.0f, 31.0f};
constexpr float kEmitterStep = 0.5f;
constexpr float kOriginInAnotherFrame[3] = {1.0f, 2.0f, 3.0f};
constexpr uintptr_t kThunkFrameArgument = 0x1111;
constexpr uintptr_t kThunkBufferArgument = 0x2222;
constexpr uintptr_t kThunkFirstArgument = 1;
constexpr int16_t kFullAlpha = 32767;
constexpr int16_t kHalfAlpha = 16384;
constexpr char kSpellModelName[] = "Spells\\Fireball_Missile_High.m2";
constexpr char kCreatureModelName[] = "Creature\\Wisp\\Wisp.m2";
constexpr uint16_t kDxt1Blue = 0x001F;
constexpr uint16_t kDxt1DarkBlue = 0x0010;
constexpr uint16_t kDxt1Red = 0xF800;
constexpr uint32_t kAllThirdIndex = 0xFFFFFFFFu;
constexpr uintptr_t kBlueTexture = 0x5550;
constexpr float kMeshAlpha = 0.8f;
constexpr float kBoneScale = 2.0f;
constexpr float kSkinRadius = 1.5f;
constexpr float kViewOrigin[3] = {100.0f, 200.0f, 300.0f};
constexpr float kBoneOrigin[3] = {1.0f, 2.0f, 3.0f};
constexpr uint32_t kOpaqueTealTexel = 0xFF0080FFu;
constexpr float kAuthoredMin[3] = {-1.0f, -1.0f, 0.2f};
constexpr float kAuthoredMax[3] = {1.0f, 1.0f, 2.2f};
constexpr float kAuthoredCentreHeight = 1.2f;
constexpr float kModelInView[3] = {4.0f, 5.0f, 6.0f};
constexpr float kModelInWorld[3] = {50.0f, 60.0f, 70.0f};
constexpr float kPlacedScale = 2.0f;
constexpr float kUnionBelowAndBehind[3] = {-1.5f, -1.0f, -0.5f};
constexpr float kUnionAboveAndAside[3] = {6.0f, 1.0f, 7.0f};
constexpr float kAnchorTolerance = 0.05f;
constexpr uintptr_t kLoggedShieldModel = 0x4AB10DC0;
constexpr float kShieldFirstStrength = 2.51f;
constexpr float kShieldFirstExtent = 0.02f;
constexpr float kShieldColour[3] = {0.69f, 0.545f, 0.94f};
constexpr float kDimGlowStrength = 0.18f;
constexpr float kDimGlowExtent = 1.66f;
constexpr float kDimGlowColour[3] = {0.8f, 0.8f, 0.8f};
constexpr float kSettledShieldStrength = 1.2f;
constexpr float kSettledShieldExtent = 3.5f;
constexpr float kSpeckStrength = 0.1f;
constexpr float kSpeckExtent = 0.2f;
constexpr double kFirstCaptureSeconds = 300.0;
constexpr float kLoggedSpellIntensity = 0.41f;
constexpr float kFrostfireExtent = 2.64f;
constexpr float kFrostfireStrength = 0.916f;
constexpr float kFrostfireColour[3] = {0.826f, 0.446f, 0.268f};
constexpr float kFrostfireReachBefore = 2.8f;
constexpr float kFrostfireLeastReach = 3.9f;
constexpr float kLoggedShieldExtent = 6.7f;
constexpr float kFrostboltExtent = 4.7f;
constexpr float kFrostboltStrength = 0.8f;
constexpr float kFrostboltColour[3] = {0.35f, 0.6f, 1.0f};
constexpr float kUnchangedTolerance = 1e-4f;
constexpr float kReachInGlowRadii = 8.0f;
constexpr float kShieldReachToday = 5.60796f;
constexpr float kShieldUploadedToday[3] = {0.062172f, 0.037000f, 0.122746f};
constexpr float kFrostboltReachToday = 5.33348f;
constexpr float kFrostboltUploadedToday[3] = {0.011173f, 0.036572f, 0.112516f};
constexpr uint32_t kPurpleTexel = 0xFFBD1CFFu;
constexpr uint32_t kBlueTexel = 0xFF1C40FFu;

struct FakeSpellScene
{
    std::vector<uint32_t> emitter = std::vector<uint32_t>(kEmitterWords);
    std::vector<uint32_t> elements = std::vector<uint32_t>(kElementCount * engine::kM2ElementSize / 4);
    std::vector<uint32_t> model = std::vector<uint32_t>(kModelWords);
    std::vector<uint32_t> shared = std::vector<uint32_t>(kSharedWords);
    std::vector<uint32_t> colorTrack = std::vector<uint32_t>(kTrackWords);
    std::vector<uint32_t> alphaTrack = std::vector<uint32_t>(kTrackWords);
    std::vector<float> colors = {255.0f, 128.0f, 0.0f, 255.0f, 64.0f, 0.0f};
    std::vector<int16_t> alphas = {kFullAlpha, kHalfAlpha};
    std::vector<uint32_t> sceneRender = std::vector<uint32_t>(kSceneRenderWords);
    std::vector<uint32_t> batchedFrame = std::vector<uint32_t>(kBatchedFrameWords);
    std::vector<uint32_t> worldSceneObject = std::vector<uint32_t>(kSceneWords);
    std::vector<uint32_t> modelData = std::vector<uint32_t>(kModelDataWords);
    uint32_t indices[kElementCount] = {0, kSpellElement, 1};
    uintptr_t worldSceneSlot = 0;

    FakeSpellScene()
    {
        worldSceneSlot = WorldScene();
        Put(emitter, engine::kEmitterRenderedParticles, kFullParticles);
        Put(emitter, engine::kEmitterMaterialBlend, engine::kAdditiveParticleBlend);
        Put(emitter, engine::kEmitterColorTrack, Address(colorTrack));
        Put(emitter, engine::kEmitterAlphaTrack, Address(alphaTrack));
        Put(emitter, engine::kEmitterAlphaScale, 1.0f);
        const float bounds[6] = {10.0f, 20.0f, 30.0f, 12.0f, 24.0f, 32.0f};
        for (int i = 0; i < 6; ++i)
            Put(emitter, engine::kEmitterWorldBounds + i * sizeof(float), bounds[i]);
        Put(colorTrack, engine::kPartTrackValueCount, 2u);
        Put(colorTrack, engine::kPartTrackValues, reinterpret_cast<uintptr_t>(colors.data()));
        Put(alphaTrack, engine::kPartTrackValueCount, 2u);
        Put(alphaTrack, engine::kPartTrackValues, reinterpret_cast<uintptr_t>(alphas.data()));
        Put(model, engine::kM2ModelScene, WorldScene());
        Put(model, engine::kM2ModelShared, Address(shared));
        Name(kSpellModelName);
        Put(elements, kSpellElement * engine::kM2ElementSize + engine::kM2ElementModel, Address(model));
        Put(elements, kSpellElement * engine::kM2ElementSize + engine::kM2ElementEmitter, Emitter());
        Put(sceneRender, engine::kSceneRenderCurrentElement, Element());
        Put(batchedFrame, engine::kBatchedDrawElements, Address(elements));
        Put(batchedFrame, engine::kBatchedDrawIndexCursor, reinterpret_cast<uintptr_t>(&indices[1]));
    }

    template <typename T>
    static void Put(std::vector<uint32_t>& words, uintptr_t offset, T value)
    {
        std::memcpy(reinterpret_cast<unsigned char*>(words.data()) + offset, &value, sizeof(value));
    }
    static uintptr_t Address(const std::vector<uint32_t>& words) { return reinterpret_cast<uintptr_t>(words.data()); }
    void Name(const char* name)
    {
        std::memset(reinterpret_cast<unsigned char*>(shared.data()) + engine::kM2SharedFileName, 0,
                    engine::kM2SharedData - engine::kM2SharedFileName);
        std::memcpy(reinterpret_cast<unsigned char*>(shared.data()) + engine::kM2SharedFileName, name,
                    std::strlen(name));
    }
    static void PutTransform(std::vector<uint32_t>& words, uintptr_t offset, float scale, const float origin[3])
    {
        float matrix[16] = {};
        for (int i = 0; i < 3; ++i)
        {
            matrix[i * 5] = scale;
            matrix[12 + i] = origin[i];
        }
        matrix[15] = 1.0f;
        std::memcpy(reinterpret_cast<unsigned char*>(words.data()) + offset, matrix, sizeof(matrix));
    }
    void Author(const float boundsMin[3], const float boundsMax[3])
    {
        Put(shared, engine::kM2SharedData, Address(modelData));
        for (int axis = 0; axis < 3; ++axis)
        {
            Put(modelData, engine::kM2DataBounds + axis * sizeof(float), boundsMin[axis]);
            Put(modelData, engine::kM2DataBounds + (3 + axis) * sizeof(float), boundsMax[axis]);
        }
    }
    void Attach(const float inView[3], const float viewOrigin[3])
    {
        Put(model, engine::kM2ModelAttachParent, Address(elements));
        PutTransform(model, engine::kM2ModelViewTransform, 1.0f, inView);
        PutTransform(worldSceneObject, engine::kM2SceneInverseView, 1.0f, viewOrigin);
    }
    void Place(float scale, const float origin[3])
    {
        PutTransform(model, engine::kM2ModelWorldTransform, scale, origin);
    }
    void Spread(const float boundsMin[3], const float boundsMax[3])
    {
        for (int axis = 0; axis < 3; ++axis)
        {
            Put(emitter, engine::kEmitterWorldBounds + axis * sizeof(float), boundsMin[axis]);
            Put(emitter, engine::kEmitterWorldBounds + (3 + axis) * sizeof(float), boundsMax[axis]);
        }
    }
    uintptr_t WorldScene() const { return Address(worldSceneObject); }
    uintptr_t WorldSceneSlot() const { return reinterpret_cast<uintptr_t>(&worldSceneSlot); }
    uintptr_t Emitter() const { return Address(emitter); }
    uintptr_t Element() const { return Address(elements) + kSpellElement * engine::kM2ElementSize; }
    uintptr_t Model() const { return Address(model); }
};

bool GlowNear(float a, float b)
{
    return std::fabs(a - b) <= kGlowTolerance;
}

bool Reads(const FakeSpellScene& scene, SpellGlow& glow)
{
    return engine::ReadSpellGlow(scene.Emitter(), scene.Element(), scene.WorldScene(), glow);
}

bool Refused(const FakeSpellScene& scene)
{
    SpellGlow glow;
    return !Reads(scene, glow);
}

void CheckSpellGlowReading()
{
    FakeSpellScene scene;
    SpellGlow glow;
    const bool read = Reads(scene, glow);
    std::printf("     spell glow: colour %.3f %.3f %.3f, strength %.3f\n", glow.color[0], glow.color[1],
                glow.color[2], glow.strength);
    Check(read && glow.model == scene.Model() && GlowNear(glow.color[0], 1.0f) &&
              GlowNear(glow.color[1], 96.0f / 255.0f) && GlowNear(glow.color[2], 0.0f) &&
              GlowNear(glow.strength, (1.0f + kHalfAlpha / 32767.0f) / 2.0f) && glow.boundsMin[0] == 10.0f &&
              glow.boundsMax[1] == 24.0f && glow.boundsMax[2] == 32.0f,
          "an additive emitter of a Spells\\ model reads its mean track colour, its mean alpha and the world bounds "
          "the client gave its rendered particles");

    FakeSpellScene few;
    FakeSpellScene::Put(few.emitter, engine::kEmitterRenderedParticles, 2u);
    FakeSpellScene::Put(few.emitter, engine::kEmitterAlphaScale, 0.5f);
    SpellGlow faint;
    Check(Reads(few, faint) && GlowNear(faint.strength, glow.strength * 0.5f * 2.0f / kFullParticles),
          "a spell glow weakens with fewer rendered particles and with the model's alpha scale");

    FakeSpellScene tinted;
    FakeSpellScene::Put(tinted.emitter, engine::kEmitterFlags, engine::kEmitterReplacesColors);
    for (uint32_t key = 0; key < engine::kReplacementColorCount; ++key)
        FakeSpellScene::Put(tinted.emitter, engine::kEmitterReplacementColors + key * 12 + 8, 255.0f);
    SpellGlow blue;
    Check(Reads(tinted, blue) && GlowNear(blue.color[0], 0.0f) && GlowNear(blue.color[2], 1.0f),
          "an emitter with replacement colours glows in them instead of its track colours");

    FakeSpellScene moving;
    for (int axis = 0; axis < 3; ++axis)
    {
        FakeSpellScene::Put(moving.emitter, engine::kEmitterOrigin + axis * sizeof(float),
                            kEmitterOriginInBounds[axis]);
        FakeSpellScene::Put(moving.emitter, engine::kEmitterPreviousOrigin + axis * sizeof(float),
                            kEmitterOriginInBounds[axis] - (axis == 0 ? kEmitterStep : 0.0f));
    }
    SpellGlow travelling;
    const bool travels = Reads(moving, travelling);
    FakeSpellScene::Put(moving.emitter, engine::kEmitterPreviousOrigin, 0.0f);
    SpellGlow started;
    const bool starts = Reads(moving, started);
    for (int axis = 0; axis < 3; ++axis)
        FakeSpellScene::Put(moving.emitter, engine::kEmitterOrigin + axis * sizeof(float),
                            kOriginInAnotherFrame[axis]);
    SpellGlow carried;
    const bool carries = Reads(moving, carried);
    Check(travels && travelling.originWeight == 1.0f && travelling.travelWeight == 1.0f &&
              travelling.origin[0] == kEmitterOriginInBounds[0] && travelling.origin[2] == kEmitterOriginInBounds[2] &&
              GlowNear(travelling.travel[0], kEmitterStep) && travelling.travel[1] == 0.0f && starts &&
              started.originWeight == 1.0f && started.travelWeight == 0.0f && carries &&
              carried.originWeight == 0.0f && glow.originWeight == 0.0f,
          "a particle glow carries its emitter's origin and how far it moved since the last update; a jump of more "
          "than 10 yd is no travel, and an origin more than 5 yd outside the bounds (an emitter in another frame "
          "of reference) is left out");

    FakeSpellScene creature;
    creature.Name(kCreatureModelName);
    FakeSpellScene alphaBlended;
    FakeSpellScene::Put(alphaBlended.emitter, engine::kEmitterMaterialBlend, 2u);
    FakeSpellScene opaqueAdd;
    FakeSpellScene::Put(opaqueAdd.emitter, engine::kEmitterMaterialBlend, engine::kOpaqueAdditiveParticleBlend);
    FakeSpellScene elsewhere;
    FakeSpellScene::Put(elsewhere.model, engine::kM2ModelScene, elsewhere.WorldScene() + 4);
    FakeSpellScene idle;
    FakeSpellScene::Put(idle.emitter, engine::kEmitterRenderedParticles, 0u);
    FakeSpellScene stranger;
    FakeSpellScene::Put(stranger.elements, kSpellElement * engine::kM2ElementSize + engine::kM2ElementEmitter,
                        stranger.Emitter() + 4);
    FakeSpellScene unbounded;
    FakeSpellScene::Put(unbounded.emitter, engine::kEmitterWorldBounds, std::numeric_limits<float>::max());
    SpellGlow added;
    Check(Refused(creature) && Refused(alphaBlended) && Reads(opaqueAdd, added) && Refused(elsewhere) &&
              Refused(idle) && Refused(stranger) && Refused(unbounded),
          "only additive emitters with rendered particles of a Spells\\ model in the world scene glow; the element "
          "must hold the emitter and the bounds must be set");

    void* reserved = VirtualAlloc(nullptr, 0x10000, MEM_RESERVE, PAGE_NOACCESS);
    SpellGlow unread;
    SpellLightCollector lights;
    const uintptr_t unmapped = reinterpret_cast<uintptr_t>(reserved);
    const bool survives = !engine::ReadSpellGlow(unmapped, unmapped, scene.WorldScene(), unread) &&
                          !engine::ReadSpellGlow(scene.Emitter(), 0, scene.WorldScene(), unread) &&
                          !engine::ObserveSingleParticleRender(lights, scene.Emitter(), unmapped,
                                                               scene.WorldSceneSlot()) &&
                          !engine::ObserveBatchedParticleRender(lights, scene.Emitter(), unmapped,
                                                                scene.WorldSceneSlot());
    if (reserved)
        VirtualFree(reserved, 0, MEM_RELEASE);
    Check(reserved && survives && lights.Gathering() == 0,
          "unreadable emitters, elements and draw frames are refused without a fault");

    const bool single =
        engine::ObserveSingleParticleRender(lights, scene.Emitter(), FakeSpellScene::Address(scene.sceneRender),
                                            scene.WorldSceneSlot());
    const bool batched =
        engine::ObserveBatchedParticleRender(lights, scene.Emitter(), FakeSpellScene::Address(scene.batchedFrame),
                                             scene.WorldSceneSlot());
    Check(single && batched && lights.Gathering() == 1,
          "the single draw finds the emitter's element in the scene render, the batched draw through its element "
          "array and index cursor, and both glows of one model gather into one light");
}

SpellGlow GlowAt(uintptr_t model, float x, float extent, float red, float blue, float strength)
{
    SpellGlow glow;
    glow.model = model;
    glow.boundsMin[0] = x - extent;
    glow.boundsMax[0] = x + extent;
    glow.boundsMin[2] = kFrontDepth - extent;
    glow.boundsMax[2] = kFrontDepth + extent;
    glow.color[0] = red;
    glow.color[2] = blue;
    glow.strength = strength;
    return glow;
}

void CheckSpellLightCollector()
{
    SpellLightCollector lights;
    lights.Add(GlowAt(1, 0.0f, 1.0f, 1.0f, 0.0f, 0.5f));
    lights.Add(GlowAt(1, 2.0f, 1.0f, 0.0f, 1.0f, 0.5f));
    const uint32_t beforePublish = lights.Count();
    lights.Publish();
    LocalPointLight light;
    const bool lit = lights.Light(0, 1.0f, light);
    Check(beforePublish == 0 && lights.Count() == 1 && lit && GlowNear(light.position[0], 1.0f) &&
              GlowNear(light.position[2], kFrontDepth) && GlowNear(light.color[0], 0.5f) &&
              GlowNear(light.color[2], 0.5f) && GlowNear(light.linearWeight, 1.0f) && light.nativeId == 1 &&
              light.source == LocalLightSource::Spell,
          "the emitters of one spell model become one light at the centre of their bounds, in their "
          "strength-weighted colour weighed in linear light by their strength, published at the next frame");

    LocalPointLight brighter;
    LocalPointLight off;
    Check(lights.Light(0, 2.0f, brighter) && GlowNear(brighter.color[0], 1.0f) &&
              GlowNear(brighter.linearWeight, 1.0f) && !lights.Light(0, 0.0f, off),
          "SpellLightIntensity scales the light, and 0 makes none");

    SpellLightCollector point;
    point.Add(GlowAt(2, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f));
    point.Add(GlowAt(3, 0.0f, 10.0f, 1.0f, 0.0f, 4.0f));
    point.Publish();
    LocalPointLight pinpoint;
    LocalPointLight wide;
    point.Light(0, 1.0f, pinpoint);
    point.Light(1, 1.0f, wide);
    const float smallReach = engine::PointLightCutoffForPeak(pinpoint.color[0] * pinpoint.linearWeight,
                                                             pinpoint.attenuation, 1.0f);
    const float largeReach =
        engine::PointLightCutoffForPeak(wide.color[0] * wide.linearWeight, wide.attenuation, 1.0f);
    std::printf("     spell light reach: point %.2f yd at %.2f, 10 yd glow %.2f yd at %.2f\n", smallReach,
                pinpoint.linearWeight, largeReach, wide.linearWeight);
    Check(std::fabs(smallReach - kSpellLightBaseReach) < 0.01f && GlowNear(pinpoint.color[0], 1.0f) &&
              GlowNear(pinpoint.linearWeight, 1.0f) && std::fabs(largeReach - kSpellLightMaxReach) < 0.01f &&
              GlowNear(wide.color[0], 1.0f) && GlowNear(wide.linearWeight, 1.0f),
          "a spell light falls off over 3 yd plus eight of its glow's radii, at most 17 yd; its size sets only its "
          "reach, so a point glow shines at the power of a large one, and strength beyond 1 does not brighten it");

    point.Publish();
    SpellLightCollector crowded;
    for (uintptr_t model = 1; model <= kMaxSpellLightModels + 1; ++model)
        crowded.Add(GlowAt(model, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f));
    crowded.Publish();
    Check(point.Count() == 0 && crowded.Count() == kMaxSpellLightModels,
          "a frame without spell glows publishes none, and one frame gathers at most 32 spell models");
}

SpellGlow TrailBehind(uintptr_t model, float step)
{
    SpellGlow glow;
    glow.model = model;
    glow.boundsMax[0] = kTrailLength;
    glow.boundsMin[1] = -kTrailHalfWidth;
    glow.boundsMax[1] = kTrailHalfWidth;
    glow.boundsMin[2] = kFrontDepth - kTrailHalfWidth;
    glow.boundsMax[2] = kFrontDepth + kTrailHalfWidth;
    glow.color[0] = 1.0f;
    glow.strength = 1.0f;
    glow.origin[0] = kTrailLength - kTrailHalfWidth;
    glow.origin[2] = kFrontDepth;
    glow.originWeight = 1.0f;
    glow.travel[0] = step;
    glow.travelWeight = 1.0f;
    return glow;
}

float FalloffReach(const LocalPointLight& light)
{
    return std::sqrt((1.0f / kLocalPointLightContributionCutoff - 1.0f) / light.attenuation[2]);
}

LocalPointLight LightOf(const SpellGlow& glow, float frameSeconds = kSpellNominalFrameSeconds)
{
    SpellLightCollector lights;
    lights.Add(glow);
    lights.Publish(frameSeconds);
    LocalPointLight light;
    lights.Light(0, 1.0f, light);
    return light;
}

void CheckSpellLightsLeadTheirTrail()
{
    const LocalPointLight missile = LightOf(TrailBehind(1, kMissileStep));
    const LocalPointLight drifting = LightOf(TrailBehind(1, kDriftStep));
    SpellGlow unanchored = TrailBehind(1, kMissileStep);
    unanchored.originWeight = 0.0f;
    const LocalPointLight centred = LightOf(unanchored);
    const float trailCentre = 0.5f * kTrailLength;
    const float headReach = kSpellLightBaseReach + kSpellLightReachPerExtent * kTrailHalfWidth * std::sqrt(3.0f);
    std::printf("     10 yd trail: missile light at x %.2f reaching %.2f yd at %.2f, drifting at x %.2f reaching "
                "%.2f yd at %.2f\n",
                missile.position[0], FalloffReach(missile), missile.linearWeight, drifting.position[0],
                FalloffReach(drifting), drifting.linearWeight);
    Check(GlowNear(missile.position[0], kTrailLength - kTrailHalfWidth + kMissileStep) &&
              GlowNear(missile.position[1], 0.0f) && GlowNear(missile.position[2], kFrontDepth) &&
              GlowNear(drifting.position[0], trailCentre) && GlowNear(centred.position[0], trailCentre),
          "the light of a spell flying at 30 yd/s sits at its emitter, one frame's travel ahead, not at the centre "
          "of the trail behind it; a drifting or unanchored glow keeps the centre of its bounds");
    Check(std::fabs(FalloffReach(missile) - headReach) < 0.01f &&
              FalloffReach(drifting) > 2.0f * FalloffReach(missile) && missile.linearWeight == drifting.linearWeight,
          "a flying spell's trail does not widen its light: the reach follows the glow around the emitter, and the "
          "power is its strength's alone");

    SpellGlow aside = TrailBehind(1, kMissileStep);
    aside.origin[0] = 0.5f * kTrailLength;
    aside.origin[1] = 2.0f * kTrailHalfWidth;
    const LocalPointLight beside = LightOf(aside);
    SpellGlow outrun = TrailBehind(1, kMissileStep);
    outrun.origin[0] = kTrailLength + 3.0f;
    const LocalPointLight ahead = LightOf(outrun);
    Check(GlowNear(beside.position[0], trailCentre + kMissileStep) && GlowNear(beside.position[1], 0.0f) &&
              GlowNear(ahead.position[0], kTrailLength + kMissileStep),
          "the light moves only along the direction of travel, and no further than the front of the bounds plus "
          "one frame");

    const LocalPointLight quickFrame = LightOf(TrailBehind(1, kQuickFrameStep), kQuickFrameSeconds);
    const LocalPointLight slowFrame = LightOf(TrailBehind(1, kQuickFrameStep), kSlowFrameSeconds);
    std::printf("     0.125 yd of travel: light at x %.2f in a 1/240 s frame, x %.2f in a 1/30 s frame\n",
                quickFrame.position[0], slowFrame.position[0]);
    Check(GlowNear(quickFrame.position[0], kTrailLength - kTrailHalfWidth + kQuickFrameStep) &&
              slowFrame.position[0] < trailCentre + 0.2f,
          "the lead follows the speed, not the distance per frame: 0.125 yd leads fully in a 1/240 s frame and "
          "hardly in a 1/30 s frame");

    SpellLightCollector mixed;
    SpellGlow still = TrailBehind(2, 0.0f);
    still.travelWeight = 0.0f;
    still.origin[0] = kTrailLength - 3.0f * kTrailHalfWidth;
    mixed.Add(still);
    mixed.Add(TrailBehind(2, kMissileStep));
    mixed.Publish();
    LocalPointLight merged;
    mixed.Light(0, 1.0f, merged);
    Check(GlowNear(merged.position[0], kTrailLength - 2.0f * kTrailHalfWidth + kMissileStep),
          "the glows of one model share the strength-weighted mean of their origins, and a glow without travel "
          "(a mesh batch) does not slow the lead");
}

void CheckSpellLightsJoinTheCapture()
{
    const LocalLightCamera camera = ForwardCamera();
    SpellLightCollector lights;
    lights.Add(GlowAt(1, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f));
    SpellGlow behind = GlowAt(2, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f);
    behind.boundsMin[2] = kBehindDepth - 1.0f;
    behind.boundsMax[2] = kBehindDepth + 1.0f;
    lights.Add(behind);
    lights.Publish();

    LocalLightInputs inputs;
    const uint32_t added = engine::AddSpellLights(inputs, lights, camera, {false, 1.0f, 1.0f});
    LocalLightInputs off;
    const uint32_t none = engine::AddSpellLights(off, lights, camera, {false, 1.0f, 0.0f});
    LocalLightInputs refused;
    refused.capture = LocalLightCapture::UnsupportedClient;
    const uint32_t unsupported = engine::AddSpellLights(refused, lights, camera, {false, 1.0f, 1.0f});
    Check(added == 1 && inputs.pointLightCount == 1 && inputs.spellCandidateCount == 1 && inputs.candidateCount == 0 &&
              inputs.pointLights[0].source == LocalLightSource::Spell && inputs.pointLights[0].nativeId == 1 &&
              none == 0 && off.pointLightCount == 0 && unsupported == 0,
          "spell lights in view join the captured point lights; SpellLights=0 or a refused client adds none");

    LocalLightStabiliser stabiliser;
    double seconds = 100.0;
    LocalLightInputs empty;
    StepFrame(stabiliser, camera, seconds, empty);
    LocalPointLight world = StabiliserLight(10, -2.0f, 0.0f, kFrontDepth, 1.0f);
    LocalPointLight spell = StabiliserLight(11, 2.0f, 0.0f, kFrontDepth, 1.0f);
    spell.source = LocalLightSource::Spell;
    float worldWeight = 0.0f;
    float spellWeight = 0.0f;
    for (double elapsed = 0.0; elapsed < kSpellFadeCheckSeconds; elapsed += kStabiliserFrameSeconds)
    {
        seconds += kStabiliserFrameSeconds;
        LocalLightInputs frame = CaptureInView({world, spell}, camera);
        StepFrame(stabiliser, camera, seconds, frame);
        Uploads(frame, 10, &worldWeight);
        Uploads(frame, 11, &spellWeight);
    }
    std::printf("     after %.1f s: spell light weight %.3f, world light weight %.3f\n", kSpellFadeCheckSeconds,
                spellWeight, worldWeight);
    Check(GlowNear(spellWeight, 1.0f) && worldWeight < 0.5f,
          "a spell light fades in within 0.15 s while a world light keeps its one-second fade");

    LocalLightStabiliser quick;
    seconds += 10.0;
    StepFrame(quick, camera, seconds, empty);
    float quickWeight = 0.0f;
    for (int frame = 0; frame < kSpellFadeInFrames; ++frame)
    {
        seconds += kStabiliserFrameSeconds;
        LocalLightInputs capture = CaptureInView({spell}, camera);
        StepFrame(quick, camera, seconds, capture);
        Uploads(capture, 11, &quickWeight);
    }
    float fadingWeight = 0.0f;
    for (int frame = 0; frame < kSpellFadeInFrames; ++frame)
    {
        seconds += kStabiliserFrameSeconds;
        LocalLightInputs capture = CaptureInView({}, camera);
        StepFrame(quick, camera, seconds, capture);
        Uploads(capture, 11, &fadingWeight);
    }
    std::printf("     spell light weight %.3f after %d frames, %.3f after %d frames without it\n", quickWeight,
                kSpellFadeInFrames, fadingWeight, kSpellFadeInFrames);
    Check(GlowNear(quickWeight, 1.0f) && fadingWeight > 0.0f && fadingWeight < 1.0f,
          "a spell light is at full weight 0.05 s after it appears and still takes 0.15 s to fade out");

    LocalLightStabiliser jumping;
    seconds += 10.0;
    StepFrame(jumping, camera, seconds, empty);
    LocalPointLight missile = spell;
    LocalPointLight lantern = world;
    float missileWeight = 0.0f;
    float lanternWeight = 0.0f;
    for (int frame = 0; frame < kSpellJumpFrames; ++frame)
    {
        seconds += kStabiliserFrameSeconds;
        missile.position[2] += kSpellJumpYards;
        lantern.position[2] += kSpellJumpYards;
        LocalLightInputs capture = CaptureInView({missile, lantern}, camera);
        StepFrame(jumping, camera, seconds, capture);
        Uploads(capture, 11, &missileWeight);
        Uploads(capture, 10, &lanternWeight);
    }
    std::printf("     after %d jumps of %.1f yd: spell light weight %.3f, world light weight %.3f\n",
                kSpellJumpFrames, kSpellJumpYards, missileWeight, lanternWeight);
    Check(GlowNear(missileWeight, 1.0f) && lanternWeight < 0.1f,
          "a spell light that moves 3.5 yd between captures stays one light at full weight, where a world light "
          "would start a new fade each time");
}

void CheckSpellLightGuards()
{
    size_t count = 0;
    const ClientCodeGuard* guards = engine::SpellLightGuards(count);
    uintptr_t low = UINTPTR_MAX;
    uintptr_t high = 0;
    for (size_t i = 0; i < count; ++i)
    {
        low = std::min(low, guards[i].address);
        high = std::max(high, guards[i].address + guards[i].size);
    }
    std::vector<unsigned char> bytes(high - low, 0xCC);
    for (size_t i = 0; i < count; ++i)
        std::memcpy(&bytes[guards[i].address - low], guards[i].bytes, guards[i].size);
    const ClientCodeView view = {low, bytes.data(), bytes.size()};
    const bool matches = engine::SpellLightCodeMatches(view);
    bytes[guards[count - 1].address - low] ^= 0xFF;
    const bool changed = engine::SpellLightCodeMatches(view);
    Check(matches && !changed, "the spell light hooks need every guarded byte of the client's particle code");
}

struct ParticleRenderCall
{
    uintptr_t emitter = 0;
    uintptr_t frame = 0;
    uintptr_t buffer = 0;
    uintptr_t first = 0;
    int calls = 0;
};

ParticleRenderCall g_particleRenderCall;
uintptr_t g_thunkCallerEbp = 0;
uintptr_t g_thunkEsiAfter = 0;
uintptr_t g_thunkEbpAfter = 0;
uintptr_t g_thunkEspAfter = 0;
uintptr_t g_thunkEspExpected = 0;

void __fastcall FakeParticleRender(uintptr_t emitter, uintptr_t, uintptr_t frame, uintptr_t buffer, uintptr_t first)
{
    g_particleRenderCall.emitter = emitter;
    g_particleRenderCall.frame = frame;
    g_particleRenderCall.buffer = buffer;
    g_particleRenderCall.first = first;
    ++g_particleRenderCall.calls;
}

__declspec(naked) void __cdecl CallParticleRenderThunk(const void*, uintptr_t, uintptr_t, uintptr_t, uintptr_t,
                                                       uintptr_t, uintptr_t)
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        push dword ptr [ebp + 32]
        push dword ptr [ebp + 28]
        push dword ptr [ebp + 24]
        mov eax, dword ptr [ebp + 8]
        mov ecx, dword ptr [ebp + 12]
        mov esi, dword ptr [ebp + 16]
        mov g_thunkCallerEbp, ebp
        mov ebp, dword ptr [ebp + 20]
        call eax
        mov g_thunkEsiAfter, esi
        mov g_thunkEbpAfter, ebp
        mov g_thunkEspAfter, esp
        mov ebp, g_thunkCallerEbp
        lea eax, [ebp - 12]
        mov g_thunkEspExpected, eax
        lea esp, [ebp - 12]
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}

bool ThunkKeptTheCallerState(uintptr_t esi, uintptr_t ebp)
{
    return g_thunkEsiAfter == esi && g_thunkEbpAfter == ebp && g_thunkEspAfter == g_thunkEspExpected;
}

bool RenderForwarded(uintptr_t emitter)
{
    return g_particleRenderCall.calls == 1 && g_particleRenderCall.emitter == emitter &&
           g_particleRenderCall.frame == kThunkFrameArgument && g_particleRenderCall.buffer == kThunkBufferArgument &&
           g_particleRenderCall.first == kThunkFirstArgument;
}

void CheckParticleRenderThunks()
{
    FakeSpellScene scene;
    const void* single = nullptr;
    const void* batched = nullptr;
    vf_test_particle_render_thunks(reinterpret_cast<uintptr_t>(&FakeParticleRender), scene.WorldSceneSlot(),
                                   &single, &batched);
    LocalPointLight published[kMaxSpellLightModels];
    vf_test_publish_spell_lights(published, kMaxSpellLightModels, 1.0f);

    const uintptr_t sceneRender = FakeSpellScene::Address(scene.sceneRender);
    g_particleRenderCall = {};
    CallParticleRenderThunk(single, scene.Emitter(), sceneRender, 0, kThunkFrameArgument, kThunkBufferArgument,
                            kThunkFirstArgument);
    const bool singleForwarded = RenderForwarded(scene.Emitter()) && ThunkKeptTheCallerState(sceneRender, 0);
    const uint32_t singleLights = vf_test_publish_spell_lights(published, kMaxSpellLightModels, 1.0f);

    const uintptr_t frame = FakeSpellScene::Address(scene.batchedFrame);
    g_particleRenderCall = {};
    CallParticleRenderThunk(batched, scene.Emitter(), 0, frame, kThunkFrameArgument, kThunkBufferArgument,
                            kThunkFirstArgument);
    const bool batchedForwarded = RenderForwarded(scene.Emitter()) && ThunkKeptTheCallerState(0, frame);
    const uint32_t batchedLights = vf_test_publish_spell_lights(published, kMaxSpellLightModels, 1.0f);
    std::printf("     particle render thunks: single %d light %u, batched %d light %u\n", singleForwarded,
                singleLights, batchedForwarded, batchedLights);
    Check(singleForwarded && batchedForwarded && singleLights == 1 && batchedLights == 1 &&
              published[0].nativeId == scene.Model() && published[0].source == LocalLightSource::Spell,
          "both particle render thunks forward the emitter and its three arguments, pop them, keep esi and ebp, and "
          "gather the drawn spell glow");
}

void PutDxt1Block(unsigned char* block, uint16_t first, uint16_t second, uint32_t indices)
{
    block[0] = static_cast<unsigned char>(first);
    block[1] = static_cast<unsigned char>(first >> 8);
    block[2] = static_cast<unsigned char>(second);
    block[3] = static_cast<unsigned char>(second >> 8);
    std::memcpy(block + 4, &indices, sizeof(indices));
}

bool TintNear(const float tint[3], float r, float g, float b)
{
    return std::fabs(tint[0] - r) < 0.02f && std::fabs(tint[1] - g) < 0.02f && std::fabs(tint[2] - b) < 0.02f;
}

void CheckTexelTints()
{
    unsigned char blue[8];
    PutDxt1Block(blue, kDxt1Blue, kDxt1DarkBlue, 0u);
    float dxt1[3] = {};
    const bool blueKnown = engine::AverageTexelTint(D3DFMT_DXT1, blue, 8, 4, 4, true, dxt1);

    unsigned char punched[8];
    PutDxt1Block(punched, kDxt1DarkBlue, kDxt1Blue, kAllThirdIndex);
    float hole[3] = {};
    const bool holeKnown = engine::AverageTexelTint(D3DFMT_DXT1, punched, 8, 4, 4, true, hole);

    unsigned char dxt5[16] = {};
    dxt5[0] = 255;
    dxt5[1] = 0;
    PutDxt1Block(dxt5 + 8, kDxt1Red, kDxt1Red, 0u);
    float red[3] = {};
    const bool redKnown = engine::AverageTexelTint(D3DFMT_DXT5, dxt5, 16, 4, 4, true, red);

    const unsigned char argb[8] = {0, 0, 255, 255, 0, 255, 0, 0};
    float weighted[3] = {};
    float unweighted[3] = {};
    const bool argbKnown = engine::AverageTexelTint(D3DFMT_A8R8G8B8, argb, 8, 2, 1, true, weighted) &&
                           engine::AverageTexelTint(D3DFMT_A8R8G8B8, argb, 8, 2, 1, false, unweighted);
    const unsigned char black[8] = {0, 0, 0, 255, 0, 0, 0, 255};
    float none[3] = {};
    const bool blackRefused = !engine::AverageTexelTint(D3DFMT_A8R8G8B8, black, 8, 2, 1, true, none);
    const bool formatRefused = !engine::AverageTexelTint(D3DFMT_L8, argb, 8, 2, 1, true, none);
    std::printf("     texel tints: dxt1 %.2f %.2f %.2f, dxt5 %.2f %.2f %.2f, argb weighted %.2f %.2f %.2f\n",
                dxt1[0], dxt1[1], dxt1[2], red[0], red[1], red[2], weighted[0], weighted[1], weighted[2]);
    Check(blueKnown && TintNear(dxt1, 0.0f, 0.0f, 1.0f) && !holeKnown && redKnown && TintNear(red, 1.0f, 0.0f, 0.0f) &&
              argbKnown && TintNear(weighted, 1.0f, 0.0f, 0.0f) && TintNear(unweighted, 1.0f, 1.0f, 0.0f) &&
              blackRefused && formatRefused,
          "a texture's tint is its mean texel colour scaled to a peak of 1, weighted by alpha for alpha-added "
          "glows; DXT1, DXT5 and A8R8G8B8 decode, and black, fully cut-out or unknown formats give no tint");
}

int g_tintReads = 0;

bool BlueTint(uintptr_t texture, bool, float tint[3])
{
    ++g_tintReads;
    if (texture != kBlueTexture)
        return false;
    tint[0] = 0.0f;
    tint[1] = 0.25f;
    tint[2] = 1.0f;
    return true;
}

void CheckTintedSpellLights()
{
    SpellLightCollector lights;
    lights.UseTextureTints(&BlueTint);
    g_tintReads = 0;
    SpellGlow white = GlowAt(1, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    white.color[1] = 1.0f;
    white.texture = kBlueTexture;
    lights.Add(white);
    lights.Add(white);
    SpellGlow untextured = GlowAt(2, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    untextured.color[1] = 1.0f;
    untextured.texture = kBlueTexture + 4;
    lights.Add(untextured);
    lights.Publish();
    LocalPointLight blue;
    LocalPointLight kept;
    const bool lit = lights.Light(0, 1.0f, blue) && lights.Light(1, 1.0f, kept);
    Check(lit && TintNear(blue.color, 0.0f, 0.25f, 1.0f) && TintNear(kept.color, 1.0f, 1.0f, 1.0f) &&
              GlowNear(blue.linearWeight, 1.0f) && GlowNear(kept.linearWeight, 1.0f) && g_tintReads == 2,
          "a white glow takes its texture's tint, a texture without one keeps the track colour, and each texture is "
          "read once");

    FakeSpellScene scene;
    std::vector<uint32_t> texture(0x48 / 4);
    std::vector<uint32_t> gxTexture(0x3C / 4);
    FakeSpellScene::Put(gxTexture, engine::kGxTextureDeviceTexture, kBlueTexture);
    FakeSpellScene::Put(texture, engine::kTextureGxTexture, FakeSpellScene::Address(gxTexture));
    FakeSpellScene::Put(scene.emitter, engine::kEmitterTexture, FakeSpellScene::Address(texture));
    SpellGlow added;
    const bool read = Reads(scene, added);
    FakeSpellScene::Put(scene.emitter, engine::kEmitterMaterialBlend, engine::kOpaqueAdditiveParticleBlend);
    SpellGlow opaque;
    const bool opaqueRead = Reads(scene, opaque);
    Check(read && added.texture == kBlueTexture && added.textureAlphaWeighted && opaqueRead &&
              opaque.texture == kBlueTexture && !opaque.textureAlphaWeighted,
          "a particle glow carries its emitter's device texture, weighted by alpha only for the alpha-added blend");
}

struct FakeMeshDraw
{
    std::vector<uint32_t> sceneRender = std::vector<uint32_t>(0xA0 / 4);
    std::vector<uint32_t> element = std::vector<uint32_t>(engine::kM2ElementSize / 4);
    std::vector<uint32_t> model = std::vector<uint32_t>(0x1B0 / 4);
    std::vector<uint32_t> shared = std::vector<uint32_t>(kSharedWords);
    std::vector<uint32_t> worldScene = std::vector<uint32_t>(0x110 / 4);
    std::vector<uint32_t> data = std::vector<uint32_t>(0x90 / 4);
    std::vector<uint32_t> bones = std::vector<uint32_t>(16);
    std::vector<uint32_t> colors = std::vector<uint32_t>(0x20 / 4);
    std::vector<uint32_t> textures = std::vector<uint32_t>(1);
    std::vector<uint32_t> texture = std::vector<uint32_t>(0x48 / 4);
    std::vector<uint32_t> gxTexture = std::vector<uint32_t>(0x3C / 4);
    std::vector<uint32_t> batch = std::vector<uint32_t>(0x18 / 4);
    std::vector<uint32_t> skin = std::vector<uint32_t>(0x30 / 4);
    std::vector<uint32_t> material = std::vector<uint32_t>(1);
    std::vector<uint16_t> boneCombos = {0};
    std::vector<uint16_t> textureCombos = {0};
    uintptr_t worldSceneSlot = 0;

    FakeMeshDraw()
    {
        using S = FakeSpellScene;
        worldSceneSlot = S::Address(worldScene);
        S::Put(sceneRender, engine::kSceneRenderData, S::Address(data));
        S::Put(sceneRender, engine::kSceneRenderCurrentElement, S::Address(element));
        S::Put(sceneRender, engine::kSceneRenderCurrentModel, S::Address(model));
        S::Put(sceneRender, engine::kSceneRenderCurrentBatch, S::Address(batch));
        S::Put(sceneRender, engine::kSceneRenderCurrentSkinSection, S::Address(skin));
        S::Put(sceneRender, engine::kSceneRenderCurrentMaterial, S::Address(material));
        S::Put(element, 0, engine::kM2MeshBatchElement);
        S::Put(element, engine::kM2ElementModel, S::Address(model));
        S::Put(element, engine::kM2ElementAlpha, kMeshAlpha);
        S::Put(model, engine::kM2ModelScene, S::Address(worldScene));
        S::Put(model, engine::kM2ModelShared, S::Address(shared));
        S::Put(model, engine::kM2ModelBoneMatrices, S::Address(bones));
        S::Put(model, engine::kM2ModelColors, S::Address(colors));
        S::Put(model, engine::kM2ModelTextures, S::Address(textures));
        for (int i = 0; i < 3; ++i)
            S::Put(model, engine::kM2ModelDiffuseColor + i * sizeof(float), 1.0f);
        std::memcpy(reinterpret_cast<unsigned char*>(shared.data()) + engine::kM2SharedFileName, kSpellModelName,
                    sizeof(kSpellModelName));
        PutMatrix(worldScene, engine::kM2SceneInverseView, 1.0f, kViewOrigin);
        PutMatrix(bones, 0, kBoneScale, kBoneOrigin);
        S::Put(data, engine::kM2DataBoneCount, 1u);
        S::Put(data, engine::kM2DataColorCount, 1u);
        S::Put(data, engine::kM2DataTextureCount, 1u);
        S::Put(data, engine::kM2DataBoneCombos, reinterpret_cast<uintptr_t>(boneCombos.data()));
        S::Put(data, engine::kM2DataTextureComboCount, 1u);
        S::Put(data, engine::kM2DataTextureCombos, reinterpret_cast<uintptr_t>(textureCombos.data()));
        const float trackColor[3] = {1.0f, 0.5f, 0.25f};
        for (int i = 0; i < 3; ++i)
            S::Put(colors, engine::kM2ModelColorValue + i * sizeof(float), trackColor[i]);
        S::Put(textures, 0, S::Address(texture));
        S::Put(texture, engine::kTextureGxTexture, S::Address(gxTexture));
        S::Put(gxTexture, engine::kGxTextureDeviceTexture, kBlueTexture);
        const float centre[3] = {0.5f, 0.0f, 0.0f};
        for (int i = 0; i < 3; ++i)
            S::Put(skin, engine::kM2SkinSectionBoundsCenter + i * sizeof(float), centre[i]);
        S::Put(skin, engine::kM2SkinSectionRadius, kSkinRadius);
        S::Put(material, engine::kM2MaterialBlend, static_cast<uint16_t>(engine::kM2AdditiveBlend));
    }

    static void PutMatrix(std::vector<uint32_t>& words, uintptr_t offset, float scale, const float origin[3])
    {
        float matrix[16] = {};
        for (int i = 0; i < 3; ++i)
        {
            matrix[i * 5] = scale;
            matrix[12 + i] = origin[i];
        }
        matrix[15] = 1.0f;
        std::memcpy(reinterpret_cast<unsigned char*>(words.data()) + offset, matrix, sizeof(matrix));
    }
    uintptr_t Render() const { return FakeSpellScene::Address(sceneRender); }
    uintptr_t Scene() const { return FakeSpellScene::Address(worldScene); }
    uintptr_t Slot() const { return reinterpret_cast<uintptr_t>(&worldSceneSlot); }
};

bool MeshRefused(const FakeMeshDraw& draw)
{
    SpellGlow glow;
    return !engine::ReadSpellMeshGlow(draw.Render(), draw.Scene(), glow);
}

void CheckSpellMeshGlows()
{
    FakeMeshDraw draw;
    SpellGlow glow;
    const bool read = engine::ReadSpellMeshGlow(draw.Render(), draw.Scene(), glow);
    float centre[3];
    float extentSquared = 0.0f;
    for (int axis = 0; axis < 3; ++axis)
    {
        centre[axis] = 0.5f * (glow.boundsMin[axis] + glow.boundsMax[axis]);
        const float half = 0.5f * (glow.boundsMax[axis] - glow.boundsMin[axis]);
        extentSquared += half * half;
    }
    std::printf("     mesh glow: centre %.2f %.2f %.2f, extent %.2f, colour %.2f %.2f %.2f, strength %.2f\n",
                centre[0], centre[1], centre[2], std::sqrt(extentSquared), glow.color[0], glow.color[1],
                glow.color[2], glow.strength);
    Check(read && glow.model == FakeSpellScene::Address(draw.model) && GlowNear(centre[0], 102.0f) &&
              GlowNear(centre[1], 202.0f) && GlowNear(centre[2], 303.0f) &&
              std::fabs(std::sqrt(extentSquared) - kSkinRadius * kBoneScale) < 1e-3f && GlowNear(glow.color[1], 0.5f) &&
              GlowNear(glow.color[2], 0.25f) && GlowNear(glow.strength, kMeshAlpha) &&
              glow.texture == kBlueTexture && glow.textureAlphaWeighted,
          "an additive mesh batch of a spell model glows at its skin section's bounds centre carried through its "
          "bone and the inverse view, as wide as the section's radius, in its batch colour, element alpha and "
          "texture");

    FakeMeshDraw alphaBlended;
    FakeSpellScene::Put(alphaBlended.material, engine::kM2MaterialBlend, uint16_t{2});
    FakeMeshDraw creature;
    std::memcpy(reinterpret_cast<unsigned char*>(creature.shared.data()) + engine::kM2SharedFileName,
                kCreatureModelName, sizeof(kCreatureModelName));
    FakeMeshDraw particle;
    FakeSpellScene::Put(particle.element, 0, 4u);
    FakeMeshDraw boneless;
    FakeSpellScene::Put(boneless.data, engine::kM2DataBoneCount, 0u);
    FakeMeshDraw faded;
    FakeSpellScene::Put(faded.element, engine::kM2ElementAlpha, 0.0f);
    SpellLightCollector lights;
    const bool observed = engine::ObserveMeshBatchDraw(lights, draw.Render(), draw.Slot());
    Check(MeshRefused(alphaBlended) && MeshRefused(creature) && MeshRefused(particle) && MeshRefused(boneless) &&
              MeshRefused(faded) && observed && lights.Gathering() == 1,
          "alpha-blended, non-spell, non-mesh, unbound or fully faded batches give no glow; an observed spell batch "
          "is gathered");
}

void __fastcall FakeMeshBatchDraw(uintptr_t sceneRender, uintptr_t)
{
    g_particleRenderCall.emitter = sceneRender;
    ++g_particleRenderCall.calls;
}

__declspec(naked) void __cdecl CallMeshBatchThunk(const void*, uintptr_t)
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 8]
        mov ecx, dword ptr [ebp + 12]
        call eax
        mov g_thunkEspAfter, esp
        lea eax, [ebp - 12]
        mov g_thunkEspExpected, eax
        lea esp, [ebp - 12]
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}

void CheckMeshBatchThunk()
{
    FakeMeshDraw draw;
    const void* single = nullptr;
    const void* batched = nullptr;
    vf_test_particle_render_thunks(reinterpret_cast<uintptr_t>(&FakeParticleRender), draw.Slot(), &single,
                                   &batched);
    const void* mesh = vf_test_mesh_batch_draw_thunk(reinterpret_cast<uintptr_t>(&FakeMeshBatchDraw));
    LocalPointLight published[kMaxSpellLightModels];
    vf_test_publish_spell_lights(published, kMaxSpellLightModels, 1.0f);
    g_particleRenderCall = {};
    CallMeshBatchThunk(mesh, draw.Render());
    const uint32_t lights = vf_test_publish_spell_lights(published, kMaxSpellLightModels, 1.0f);
    Check(g_particleRenderCall.calls == 1 && g_particleRenderCall.emitter == draw.Render() &&
              g_thunkEspAfter == g_thunkEspExpected && lights == 1 &&
              published[0].nativeId == FakeSpellScene::Address(draw.model),
          "the mesh batch thunk calls the client's batch draw with its scene renderer, returns with the stack as "
          "it was and gathers the drawn spell batch");
}

void CheckTextureTintOnTheDevice(IDirect3DDevice9* dev)
{
    IDirect3DTexture9* texture = nullptr;
    const bool created =
        dev && SUCCEEDED(dev->CreateTexture(4, 4, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &texture, nullptr));
    D3DLOCKED_RECT locked;
    if (created && SUCCEEDED(texture->LockRect(0, &locked, nullptr, 0)))
    {
        for (int y = 0; y < 4; ++y)
        {
            auto* row = reinterpret_cast<uint32_t*>(static_cast<unsigned char*>(locked.pBits) + y * locked.Pitch);
            for (int x = 0; x < 4; ++x)
                row[x] = kOpaqueTealTexel;
        }
        texture->UnlockRect(0);
    }
    float tint[3] = {};
    const int known = created ? vf_test_texture_tint(reinterpret_cast<uintptr_t>(texture), 1, tint) : 0;
    const float notATexture[4] = {};
    float none[3] = {};
    const int refused = vf_test_texture_tint(reinterpret_cast<uintptr_t>(notATexture), 1, none);
    if (texture)
        texture->Release();
    std::printf("     device texture tint: %d (%.2f %.2f %.2f), plain memory %d\n", known, tint[0], tint[1], tint[2],
                refused);
    Check(created && known && TintNear(tint, 0.0f, 0.5f, 1.0f) && !refused,
          "a managed texture made through the device reads back its tint, and memory that is not a device texture "
          "is refused");
}

bool PaintTexture(IDirect3DTexture9* texture, uint32_t texel)
{
    D3DLOCKED_RECT locked;
    if (!texture || FAILED(texture->LockRect(0, &locked, nullptr, 0)))
        return false;
    for (int y = 0; y < 4; ++y)
    {
        auto* row = reinterpret_cast<uint32_t*>(static_cast<unsigned char*>(locked.pBits) + y * locked.Pitch);
        for (int x = 0; x < 4; ++x)
            row[x] = texel;
    }
    texture->UnlockRect(0);
    return true;
}

LocalPointLight TintedLight(SpellLightCollector& lights, IDirect3DTexture9* texture)
{
    SpellGlow white = GlowAt(1, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    white.color[1] = 1.0f;
    white.texture = reinterpret_cast<uintptr_t>(texture);
    white.textureAlphaWeighted = true;
    lights.Add(white);
    lights.Publish();
    LocalPointLight light;
    lights.Light(0, 1.0f, light);
    return light;
}

void CheckARecreatedTextureForgetsItsTint(IDirect3DDevice9* dev)
{
    IDirect3DTexture9* texture = nullptr;
    const bool created =
        dev && SUCCEEDED(dev->CreateTexture(4, 4, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &texture, nullptr));
    SpellLightCollector lights;
    lights.UseTextureTints(&engine::TextureTint);
    const bool purplePainted = created && PaintTexture(texture, kPurpleTexel);
    engine::RememberDeviceTexture(texture);
    const LocalPointLight purple = TintedLight(lights, texture);
    const bool bluePainted = created && PaintTexture(texture, kBlueTexel);
    const LocalPointLight stillPurple = TintedLight(lights, texture);
    engine::RememberDeviceTexture(texture);
    const LocalPointLight blue = TintedLight(lights, texture);
    if (texture)
        texture->Release();
    std::printf("     texture re-created at one address: tint %.2f %.2f %.2f, %.2f %.2f %.2f before the client "
                "creates it again, %.2f %.2f %.2f after\n",
                purple.color[0], purple.color[1], purple.color[2], stillPurple.color[0], stillPurple.color[1],
                stillPurple.color[2], blue.color[0], blue.color[1], blue.color[2]);
    Check(purplePainted && bluePainted && TintNear(purple.color, 0.74f, 0.11f, 1.0f) &&
              TintNear(stillPurple.color, 0.74f, 0.11f, 1.0f) && TintNear(blue.color, 0.11f, 0.25f, 1.0f),
          "a texture's tint is read once per texture the device creates: a texture the client creates again at "
          "the address of one it freed is read again, not given the freed texture's tint");
}

LocalPointLight UploadedLight(const LocalPointLight& light, const Config& cfg)
{
    LocalLightInputs inputs;
    const float cameraPosition[3] = {};
    engine::SelectLocalPointLight(inputs, light, cameraPosition, LocalLightUpload(cfg, kEasternKingdoms));
    return inputs.pointLightCount ? inputs.pointLights[0] : LocalPointLight{};
}

bool SameUpload(const LocalPointLight& a, const LocalPointLight& b)
{
    return a.cutoff > 0.0f && a.cutoff == b.cutoff && a.uploadedColor[0] == b.uploadedColor[0] &&
           a.uploadedColor[1] == b.uploadedColor[1] && a.uploadedColor[2] == b.uploadedColor[2];
}

void CheckSpellLightsIgnoreTheLampSettings()
{
    SpellLightCollector lights;
    lights.Add(GlowAt(4, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f));
    lights.Publish();
    LocalPointLight spell;
    lights.Light(0, 1.0f, spell);
    LocalPointLight lamp = spell;
    lamp.source = LocalLightSource::World;
    const Config defaults;
    Config dimmedLamps;
    dimmedLamps.localLightIntensity = 0.25f;
    dimmedLamps.azerothLocalLights = 0.25f;
    const LocalPointLight spellAsShipped = UploadedLight(spell, defaults);
    const LocalPointLight spellBesideDimLamps = UploadedLight(spell, dimmedLamps);
    const LocalPointLight lampAsShipped = UploadedLight(lamp, defaults);
    const LocalPointLight dimLamp = UploadedLight(lamp, dimmedLamps);
    std::printf("     with LocalLightIntensity and AzerothLocalLights at 0.25: spell red %.3f reach %.2f yd (%.3f, "
                "%.2f yd as shipped), lamp red %.3f reach %.2f yd (%.3f, %.2f yd)\n",
                spellBesideDimLamps.uploadedColor[0], spellBesideDimLamps.cutoff, spellAsShipped.uploadedColor[0],
                spellAsShipped.cutoff, dimLamp.uploadedColor[0], dimLamp.cutoff, lampAsShipped.uploadedColor[0],
                lampAsShipped.cutoff);
    Check(SameUpload(spellAsShipped, spellBesideDimLamps) &&
              dimLamp.uploadedColor[0] < lampAsShipped.uploadedColor[0] && dimLamp.cutoff < lampAsShipped.cutoff,
          "LocalLightIntensity and the region's lamp intensity dim and shorten the world's lamps, not the spell "
          "lights, which SpellLightIntensity alone scales");

    Config spellSurfaces;
    spellSurfaces.surfaceLights = 0.0f;
    spellSurfaces.spellSurfaceLights = 0.75f;
    Check(LocalLightSurfaceStrength(spellSurfaces, spell) == kSpellSurfaceLightGain * 0.75f &&
              LocalLightSurfaceStrength(spellSurfaces, lamp) == 0.0f && defaults.spellSurfaceLights == 0.6f &&
              defaults.surfaceLights == 1.0f,
          "SpellSurfaceLights sets how strongly spell lights light surfaces, times the spells' surface gain, and "
          "SurfaceLights how strongly lamps do; spells start at 0.6 and lamps at 1");

    float lightOnSurfaces[2] = {};
    const float spellIntensities[2] = {0.5f, 2.0f};
    for (int i = 0; i < 2; ++i)
    {
        Config scaled = spellSurfaces;
        scaled.spellLightIntensity = spellIntensities[i];
        LocalPointLight scaledSpell;
        lights.Light(0, scaled.spellLightIntensity, scaledSpell);
        const LocalPointLight uploaded = UploadedLight(scaledSpell, scaled);
        const float* colour = uploaded.uploadedColor;
        lightOnSurfaces[i] = std::max({colour[0], colour[1], colour[2]}) * LocalLightSurfaceStrength(scaled, uploaded);
    }
    std::printf("     spell colour times surface strength at SpellLightIntensity 0.5 and 2: %.5f, %.5f\n",
                lightOnSurfaces[0], lightOnSurfaces[1]);
    Check(lightOnSurfaces[0] > 0.0f && Near(lightOnSurfaces[0], lightOnSurfaces[1]),
          "SpellSurfaceLights alone sets how strongly spell lights light surfaces: SpellLightIntensity changes "
          "their glow in the fog and leaves their light on surfaces as it was");
}

void SpreadAround(FakeSpellScene& scene, const float anchor[3])
{
    float low[3];
    float high[3];
    for (int axis = 0; axis < 3; ++axis)
    {
        low[axis] = anchor[axis] + kUnionBelowAndBehind[axis];
        high[axis] = anchor[axis] + kUnionAboveAndAside[axis];
    }
    scene.Spread(low, high);
}

bool LightOfScene(const FakeSpellScene& scene, LocalPointLight& light)
{
    SpellGlow glow;
    if (!Reads(scene, glow))
        return false;
    SpellLightCollector lights;
    lights.Add(glow);
    lights.Publish();
    return lights.Light(0, 1.0f, light);
}

float YardsBetween(const float a[3], const float b[3])
{
    float squared = 0.0f;
    for (int axis = 0; axis < 3; ++axis)
        squared += (a[axis] - b[axis]) * (a[axis] - b[axis]);
    return std::sqrt(squared);
}

void CheckSpellLightsSitAtTheAuthoredCentre()
{
    FakeSpellScene attached;
    attached.Author(kAuthoredMin, kAuthoredMax);
    attached.Attach(kModelInView, kViewOrigin);
    float attachedCentre[3];
    for (int axis = 0; axis < 3; ++axis)
        attachedCentre[axis] = kViewOrigin[axis] + kModelInView[axis] + (axis == 2 ? kAuthoredCentreHeight : 0.0f);
    SpreadAround(attached, attachedCentre);
    LocalPointLight onTheCharacter;
    const bool attachedLit = LightOfScene(attached, onTheCharacter);
    std::printf("     attached spell model: light at %.2f %.2f %.2f, authored centre %.2f %.2f %.2f\n",
                onTheCharacter.position[0], onTheCharacter.position[1], onTheCharacter.position[2], attachedCentre[0],
                attachedCentre[1], attachedCentre[2]);
    Check(attachedLit && YardsBetween(onTheCharacter.position, attachedCentre) <= kAnchorTolerance,
          "a spell model attached to a unit lights from its authored bounds centre carried through its matrix and "
          "the inverse view, not from the centre of its particles' 7.5 yd bounds skewed up and to one side");

    FakeSpellScene placed;
    placed.Author(kAuthoredMin, kAuthoredMax);
    placed.Attach(kModelInView, kViewOrigin);
    FakeSpellScene::Put(placed.model, engine::kM2ModelAttachParent, uintptr_t{0});
    placed.Place(kPlacedScale, kModelInWorld);
    float placedCentre[3];
    for (int axis = 0; axis < 3; ++axis)
        placedCentre[axis] = kModelInWorld[axis] + (axis == 2 ? kPlacedScale * kAuthoredCentreHeight : 0.0f);
    SpreadAround(placed, placedCentre);
    LocalPointLight inTheWorld;
    const bool placedLit = LightOfScene(placed, inTheWorld);
    std::printf("     placed spell model: light at %.2f %.2f %.2f, authored centre %.2f %.2f %.2f\n",
                inTheWorld.position[0], inTheWorld.position[1], inTheWorld.position[2], placedCentre[0],
                placedCentre[1], placedCentre[2]);
    Check(placedLit && YardsBetween(inTheWorld.position, placedCentre) <= kAnchorTolerance,
          "a spell model attached to nothing lights from its authored bounds centre carried through its world "
          "transform");

    void* reserved = VirtualAlloc(nullptr, 0x10000, MEM_RESERVE, PAGE_NOACCESS);
    FakeSpellScene unread;
    unread.Author(kAuthoredMin, kAuthoredMax);
    unread.Attach(kModelInView, kViewOrigin);
    FakeSpellScene::Put(unread.shared, engine::kM2SharedData, reinterpret_cast<uintptr_t>(reserved));
    SpreadAround(unread, attachedCentre);
    LocalPointLight atTheUnion;
    const bool unreadLit = LightOfScene(unread, atTheUnion);
    if (reserved)
        VirtualFree(reserved, 0, MEM_RELEASE);
    float unionCentre[3];
    for (int axis = 0; axis < 3; ++axis)
        unionCentre[axis] = attachedCentre[axis] + 0.5f * (kUnionBelowAndBehind[axis] + kUnionAboveAndAside[axis]);
    std::printf("     spell model with unreadable bounds: light at %.2f %.2f %.2f, union centre %.2f %.2f %.2f\n",
                atTheUnion.position[0], atTheUnion.position[1], atTheUnion.position[2], unionCentre[0],
                unionCentre[1], unionCentre[2]);
    Check(reserved && unreadLit && YardsBetween(atTheUnion.position, unionCentre) <= kAnchorTolerance,
          "a spell model whose authored bounds cannot be read still glows, from the centre of its particles' "
          "bounds");
}

SpellGlow GlowOfExtent(uintptr_t model, float extent, const float colour[3], float strength)
{
    SpellGlow glow;
    glow.model = model;
    const float half = extent / std::sqrt(3.0f);
    for (int axis = 0; axis < 3; ++axis)
    {
        const float centre = axis == 2 ? kFrontDepth : 0.0f;
        glow.boundsMin[axis] = centre - half;
        glow.boundsMax[axis] = centre + half;
        glow.color[axis] = colour[axis];
    }
    glow.strength = strength;
    return glow;
}

PointLightUpload ShippedSpellUpload()
{
    PointLightUpload upload;
    upload.linear = true;
    upload.spellIntensity = Config{}.spellLightIntensity;
    return upload;
}

struct SpellVerdict
{
    uint32_t added = 0;
    float reach = 0.0f;
    LocalLightInputs inputs;
};

SpellVerdict VerdictOn(const SpellGlow& glow)
{
    const PointLightUpload upload = ShippedSpellUpload();
    SpellLightCollector lights;
    lights.Add(glow);
    lights.Publish();
    SpellVerdict verdict;
    LocalPointLight light;
    if (lights.Light(0, upload.spellIntensity, light))
        verdict.reach = engine::SpellLightReachAtUnitIntensity(light, upload);
    verdict.added = engine::AddSpellLights(verdict.inputs, lights, ForwardCamera(), upload);
    return verdict;
}

void CheckDimSpellGlowsLightFromTheirFirstFrame()
{
    SpellVerdict shield =
        VerdictOn(GlowOfExtent(kLoggedShieldModel, kShieldFirstExtent, kShieldColour, kShieldFirstStrength));
    LocalLightStabiliser stabiliser;
    LocalLightInputs empty;
    StepFrame(stabiliser, ForwardCamera(), kFirstCaptureSeconds, empty);
    StepFrame(stabiliser, ForwardCamera(), kFirstCaptureSeconds + kStabiliserFrameSeconds, shield.inputs);
    const bool uploaded = Uploads(shield.inputs, kLoggedShieldModel);
    std::printf("     the logged shield's first frame (strength %.2f, extent %.2f yd): reach at intensity 1 %.2f yd, "
                "selected %u, uploaded %d\n",
                kShieldFirstStrength, kShieldFirstExtent, shield.reach, shield.added, uploaded);
    Check(shield.added == 1 && uploaded,
          "the logged shield's first frame, a pinpoint glow at strength 2.51, is selected and uploaded at its first "
          "capture");

    const SpellVerdict dim = VerdictOn(GlowOfExtent(1, kDimGlowExtent, kDimGlowColour, kDimGlowStrength));
    std::printf("     dim glow (strength %.2f, extent %.2f yd, colour %.2f): reach at intensity 1 %.2f yd, selected "
                "%u\n",
                kDimGlowStrength, kDimGlowExtent, kDimGlowColour[0], dim.reach, dim.added);
    Check(dim.added == 1, "a dim spell glow of strength 0.18 and 1.66 yd in colour 0.8 is selected: its strength and "
                          "size weigh its light in linear light, after the colour's gamma decode");

    const SpellVerdict settled =
        VerdictOn(GlowOfExtent(2, kSettledShieldExtent, kShieldColour, kSettledShieldStrength));
    const PointLightUpload upload = ShippedSpellUpload();
    float captured[3];
    for (int channel = 0; channel < 3; ++channel)
        captured[channel] = kShieldColour[channel] * upload.spellIntensity;
    float expected[3];
    engine::UploadedPointLightColor(captured, engine::SourceUpload(upload, LocalLightSource::Spell), expected);
    const float* uploadedColour = settled.inputs.pointLights[0].uploadedColor;
    bool sameColour = settled.added == 1;
    for (int channel = 0; channel < 3; ++channel)
        sameColour = sameColour && std::fabs(uploadedColour[channel] - expected[channel]) <= 1e-6f * expected[channel];
    const SpellVerdict speck = VerdictOn(GlowOfExtent(3, kSpeckExtent, kDimGlowColour, kSpeckStrength));
    std::printf("     settled shield uploaded %.5f %.5f %.5f (expected %.5f %.5f %.5f); speck reach %.2f yd, selected "
                "%u\n",
                uploadedColour[0], uploadedColour[1], uploadedColour[2], expected[0], expected[1], expected[2],
                speck.reach, speck.added);
    Check(sameColour && speck.added == 0 && speck.inputs.skippedSmallSpells == 1,
          "a settled spell (strength over 1, 3 yd or more) uploads the decoded colour it did before, and a speck of "
          "strength 0.1 and 0.2 yd is still too small for a spell slot");
}

struct LoggedSpellLight
{
    float reach = 0.0f;
    float uploaded[3] = {};
    float attenuation = 0.0f;
    float linearWeight = 0.0f;
};

LoggedSpellLight AtTheLoggedIntensity(const SpellGlow& glow)
{
    PointLightUpload upload = ShippedSpellUpload();
    upload.spellIntensity = kLoggedSpellIntensity;
    SpellLightCollector lights;
    lights.Add(glow);
    lights.Publish();
    LocalLightInputs inputs;
    engine::AddSpellLights(inputs, lights, ForwardCamera(), upload);
    LoggedSpellLight logged;
    if (inputs.spellCandidateCount == 0)
        return logged;
    const LocalPointLight& light = inputs.spellCandidates[0];
    logged.reach = light.cutoff;
    std::memcpy(logged.uploaded, light.uploadedColor, sizeof(logged.uploaded));
    logged.attenuation = light.attenuation[2];
    logged.linearWeight = light.linearWeight;
    return logged;
}

bool SameLoggedLight(const LoggedSpellLight& light, float reach, const float uploaded[3])
{
    bool same = std::fabs(light.reach - reach) <= kUnchangedTolerance;
    for (int channel = 0; channel < 3; ++channel)
        same = same && std::fabs(light.uploaded[channel] - uploaded[channel]) <= kUnchangedTolerance;
    return same;
}

void PrintLoggedLight(const char* name, const LoggedSpellLight& light)
{
    std::printf("     %s at SpellLightIntensity 0.41: reach %.5f yd, uploaded %.6f %.6f %.6f, weight %.4f\n", name,
                light.reach, light.uploaded[0], light.uploaded[1], light.uploaded[2], light.linearWeight);
}

void CheckSpellLightReachFollowsTheGlowsSize()
{
    const LoggedSpellLight frostfire =
        AtTheLoggedIntensity(GlowOfExtent(1, kFrostfireExtent, kFrostfireColour, kFrostfireStrength));
    const LoggedSpellLight shield =
        AtTheLoggedIntensity(GlowOfExtent(2, kLoggedShieldExtent, kShieldColour, kSettledShieldStrength));
    const LoggedSpellLight frostbolt =
        AtTheLoggedIntensity(GlowOfExtent(3, kFrostboltExtent, kFrostboltColour, kFrostboltStrength));
    PrintLoggedLight("logged Frostfire Bolt", frostfire);
    PrintLoggedLight("settled shield", shield);
    PrintLoggedLight("Frostbolt", frostbolt);
    const float glowReach = std::min(
        kSpellLightBaseReach + kReachInGlowRadii / std::sqrt(3.0f) * kFrostfireExtent, kSpellLightMaxReach);
    Check(frostfire.reach >= kFrostfireLeastReach && frostfire.reach > kFrostfireReachBefore &&
              GlowNear(frostfire.linearWeight, kFrostfireStrength) &&
              std::fabs(FalloffReach(LightOf(GlowOfExtent(1, kFrostfireExtent, kFrostfireColour,
                                                          kFrostfireStrength))) -
                        glowReach) < 0.01f,
          "the logged Frostfire Bolt (2.64 yd, strength 0.916) falls off over 3 yd plus 8 of its glow's radii and "
          "is weighed by its strength alone, so it reaches 3.9 yd or more at SpellLightIntensity 0.41 (2.8 before)");
    Check(SameLoggedLight(shield, kShieldReachToday, kShieldUploadedToday) &&
              SameLoggedLight(frostbolt, kFrostboltReachToday, kFrostboltUploadedToday),
          "the settled shield (6.7 yd) and a Frostbolt (4.7 yd) upload the colour and reach they did before, within "
          "1e-4");
}

void CheckSpellLights()
{
    CheckSpellGlowReading();
    CheckSpellLightCollector();
    CheckSpellLightsSitAtTheAuthoredCentre();
    CheckDimSpellGlowsLightFromTheirFirstFrame();
    CheckSpellLightReachFollowsTheGlowsSize();
    CheckSpellLightsLeadTheirTrail();
    CheckSpellLightsIgnoreTheLampSettings();
    CheckSpellLightsJoinTheCapture();
    CheckSpellLightGuards();
    CheckParticleRenderThunks();
    CheckTexelTints();
    CheckTintedSpellLights();
    CheckSpellMeshGlows();
    CheckMeshBatchThunk();
}
}
