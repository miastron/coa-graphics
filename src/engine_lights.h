#pragma once

#include "../shaders/vf_local_light_layout.h"

#include <cstdint>

constexpr uint32_t kMaxLampLights = VF_MAX_LAMP_LIGHTS;
constexpr uint32_t kMaxSpellLights = VF_MAX_SPELL_LIGHTS;
constexpr uint32_t kMaxUploadedLights = VF_MAX_UPLOADED_LIGHTS;
constexpr uint32_t kLocalLightCandidatePool = 24;
constexpr uint32_t kSpellLightCandidatePool = 16;
constexpr uint32_t kDefaultSpellLightSlots = 4;
constexpr float kSpellLightMinReach = 1.5f;
constexpr float kCharacterLightHeight = 1.0f;
constexpr float kLocalPointLightContributionCutoff = 1.0f / 64.0f;
constexpr float kMaxLocalPointLightRadius = 200.0f;
constexpr float kLocalLightGamma = 2.2f;
constexpr float kTwinPointLightYards = 2.5f;
constexpr float kTwinPointLightSpanYards = 5.0f;
constexpr float kTwinAttenuationTolerance = 0.1f;
constexpr float kTwinChromaTolerance = 0.15f;

constexpr uintptr_t kWmoInstanceRoot = 0xF4;
constexpr uintptr_t kWmoRootLoaded = 0x1E0;
constexpr uintptr_t kWmoRootGroupCount = 0x1F4;
constexpr uintptr_t kWmoRootGroups = 0x1F8;
constexpr uintptr_t kWmoGroupLoaded = 0x198;
constexpr uintptr_t kWmoGroupFlags = 0x30;
constexpr uint32_t kWmoExteriorFogFlags = 0x48;

struct CameraInteriorWords
{
    uintptr_t instance;
    uintptr_t groupCount;
    uintptr_t groupIds;
    uintptr_t fogBlend;
};

struct LightCaptureSources
{
    uintptr_t sceneSlot;
    CameraInteriorWords interior;
};

struct PointLightUpload
{
    bool linear = true;
    float intensity = 1.0f;
    float spellIntensity = 0.0f;
    bool followObjects = true;
    float reach = 1.0f;
    uint32_t spellSlots = kDefaultSpellLightSlots;
};

struct LocalLightCamera
{
    float position[3] = {};
    float focus[3] = {};
    float cameraRelativeView[16] = {};
    float glProjection[16] = {};
};

enum class LocalLightSource : uint32_t
{
    World,
    Spell,
};

struct LocalPointLight
{
    float position[3] = {};
    float color[3] = {};
    float attenuation[3] = {};
    float uploadedColor[3] = {};
    float sourceIntensity = 1.0f;
    float linearWeight = 1.0f;
    float surfaceShare = 1.0f;
    float cutoff = 0.0f;
    double rankPriority = 0.0;
    uint32_t enabled = 1;
    uintptr_t nativeId = 0;
    LocalLightSource source = LocalLightSource::World;
    uint32_t mergedLights = 1;
};

enum class LocalLightCapture : uint32_t
{
    Captured,
    UnsupportedClient,
    CameraOutOfRange,
    DamagedTable,
    TableTruncated,
    TableChanged,
    ReadFault,
    InteriorRejected,
};

struct LocalLightInputs
{
    LocalPointLight pointLights[kMaxUploadedLights] = {};
    uint32_t pointLightCount = 0;
    uint32_t spellLightCount = 0;
    LocalPointLight candidates[kLocalLightCandidatePool] = {};
    uint32_t candidateCount = 0;
    LocalPointLight spellCandidates[kSpellLightCandidatePool] = {};
    uint32_t spellCandidateCount = 0;
    uint32_t skippedSmallSpells = 0;
    uint32_t skippedDisabled = 0;
    uint32_t skippedNonPoint = 0;
    uint32_t skippedHidden = 0;
    uint32_t mergedTwins = 0;
    uint32_t nodesWalked = 0;
    float interiorBlend = 0.0f;
    bool cameraInterior = false;
    LocalLightCapture capture = LocalLightCapture::Captured;
};

enum class LocalLightSelection : uint32_t
{
    Selected,
    PooledOnly,
    InvalidInputs,
    TooFaint,
    TooSmall,
    OutsideView,
    OutsidePool,
};

bool PointLightMeetsView(const LocalPointLight& light, const LocalLightCamera& camera, float margin = 0.0f);

namespace engine
{
constexpr uintptr_t kWorldM2Scene = 0x00CD754C;

PointLightUpload SourceUpload(const PointLightUpload& upload, LocalLightSource source);
void UploadedPointLightColor(const float captured[3], const PointLightUpload& upload, float uploaded[3]);
float UploadedPointLightPeak(const float captured[3], const PointLightUpload& upload);
float UnscaledShareOfUploadedColor(const LocalPointLight& light, const PointLightUpload& upload);
float DistanceWhereAttenuationReaches(const float attenuation[3], double denominator);
float PointLightCutoff(const float color[3], const float attenuation[3], float reach = 1.0f);
float PointLightCutoffForPeak(float peak, const float attenuation[3], float reach);
double LocalLightPriority(const LocalPointLight& light, const float cameraPosition[3]);
double LocalLightPriorityForPeak(float peak, const LocalPointLight& light, const float cameraPosition[3]);
void CharacterLightPoint(const float focus[3], float point[3]);
double SpellLightRank(const LocalPointLight& light, const float characterPoint[3]);
double SpellLightAtTheCharacter(const LocalPointLight& light, const float focus[3], const float cameraPosition[3]);
float SpellLightReachAtUnitIntensity(const LocalPointLight& light, const PointLightUpload& upload,
                                     float* peakAtUnitIntensity = nullptr);
uint32_t LampLightCount(const LocalLightInputs& lights);
bool SelectLocalPointLight(LocalLightInputs& out, const LocalPointLight& light, const float cameraPosition[3],
                           const PointLightUpload& upload);
bool SelectLocalPointLightInView(LocalLightInputs& out, const LocalPointLight& light,
                                 const LocalLightCamera& camera, const PointLightUpload& upload);
LocalLightSelection SelectLocalPointLightInViewFor(LocalLightInputs& out, const LocalPointLight& light,
                                                   const LocalLightCamera& camera, const PointLightUpload& upload);
const char* LocalLightSelectionName(LocalLightSelection selection);
uint32_t MergeTwinPointLights(LocalLightInputs& lights, const float cameraPosition[3], const PointLightUpload& upload);
bool CapturedLightsUsable(LocalLightCapture capture);
const char* LocalLightCaptureName(LocalLightCapture capture);
LocalLightCapture CapturePointLightTable(uintptr_t sceneSlot, const LocalLightCamera& camera,
                                         const PointLightUpload& upload, LocalLightInputs& out);
LocalLightCapture CaptureLightInputsFrom(const LightCaptureSources& sources, const LocalLightCamera& camera,
                                         bool withPointLights, const PointLightUpload& upload,
                                         LocalLightInputs& out);
bool CaptureLocalLightInputs(const LocalLightCamera& camera, bool withPointLights, const PointLightUpload& upload,
                             LocalLightInputs& out);
}
