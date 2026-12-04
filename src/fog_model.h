#pragma once

#include "config.h"
#include "engine.h"
#include "fog_data.h"

#include <limits>

struct FogLayer
{
    float start;
    float density;
    float g;
    float isotropic;
    float emissive[3];
    float strength;
    float diffuse[3];
    float exponent;
    float upperHeight;
    float upperFalloff;
    float lowerHeight;
    float lowerFalloff;
    float shadowEmissive[3];
    float shadowDensity;
    float shadowed;
    float skyFalloff;
    float endDistance;
    float densityVariation;
};

static_assert(sizeof(FogLayer) == 6 * sizeof(float[4]), "FogLayer uploads as a march layer's six float4 registers");

constexpr float kMoonLightScale = 0.35f;

constexpr int kFogLayers = 4;
constexpr int kSceneLayers = 3;
constexpr int kDistanceFogLayer = kSceneLayers;
static_assert(kDistanceFogLayer + 1 == kFogLayers, "the distance fog follows the scene layers");

constexpr float kNoiseCurveContrast = 20.0f;
constexpr float kNoiseCurvePivot = 0.5f;
constexpr float kNoiseCurveMean = 0.5f;

struct LayerNoise
{
    float alpha;
    float octaveWeight[kAuthoredNoiseOctaves];
    float inverseTileYards[kAuthoredNoiseOctaves];
    float velocity[kAuthoredNoiseOctaves][3];
    float fade[3];
};

struct LayerNoiseRegisters
{
    float octaveOffsetAndInverseTile[kAuthoredNoiseOctaves][4];
    float fadeAndAlpha[4];
    float octaveWeights[4];
};

static_assert(sizeof(LayerNoiseRegisters) == 4 * sizeof(float[4]),
              "LayerNoiseRegisters uploads as a scene layer's four float4 noise registers");

struct FogParams
{
    FogLayer layers[kFogLayers];
    LayerNoise noise[kSceneLayers];
    float lightColor[3];
    float sunScatterColor[3];
    float rayColor[3];
    float lightVisibility;
    float lightAboveHorizon;
    float directLightMatch;
    float maxDistance;
    float horizonStart;
    float farClip;
    float referenceZ;
    float farLimit;
    float skyIlluminant = 1.0f;
    bool linear;
    bool authored;
};

FogLayer MarchLayerOf(const FogLayer& layer, float lightAboveHorizon);
void PackMarchLayers(const FogParams& fog, FogLayer (&out)[kFogLayers]);

void UnpackColor(uint32_t argb, float* rgb);
FogParams BuildFogParams(const FrameInputs& in, const Config& cfg, const AuthoredFog* authored);

enum class MapRegion
{
    Azeroth,
    Outland,
    Northrend,
    TBCStart,
};

constexpr float kUnreadCameraY = std::numeric_limits<float>::quiet_NaN();

struct MapPlace
{
    int mapId;
    float y;
    MapPlace(int map, float cameraY = kUnreadCameraY) : mapId(map), y(cameraY) {}
};

MapPlace PlaceOf(int mapId, const float* position);
MapPlace CameraPlace(const FrameInputs& in);
MapRegion RegionOf(const MapPlace& place);
const char* RegionName(MapRegion region);
bool UsesFogData(const Config& cfg, const MapPlace& place);
Config ConfigForPlace(const Config& cfg, const MapPlace& place);
uint32_t SpellLightSlotsOf(const Config& cfg);
PointLightUpload LocalLightUpload(const Config& cfg, const MapPlace& place);
float LocalLightGlowGain(const FogParams& fog, const LocalPointLight& light, float distance);
float LocalLightSurfaceStrength(const Config& cfg, const LocalPointLight& light);

constexpr float kFogGlowReferenceDensity = 0.003f;
constexpr float kFogGlowDensityExponent = 1.0f;
constexpr float kFogGlowReferenceIlluminant = 0.045f;
constexpr float kFogGlowLampIlluminantExponent = -0.5f;
constexpr float kFogGlowSpellIlluminantExponent = -0.25f;
constexpr float kFogGlowGainLowest = 0.1f;
constexpr float kFogGlowGainHighest = 128.0f;
constexpr float kSurfaceLightReferenceIlluminant = 0.045f;
constexpr float kSurfaceLightGainAtReference = 0.42f;
constexpr float kSurfaceLightGainExponent = -0.5f;
constexpr float kSurfaceLightGainLowest = 0.05f;
constexpr float kSurfaceLightGainHighest = 2.0f;
constexpr float kSpellSurfaceLightGain = 12.0f;
constexpr float kSurfaceDisplayGamma = 2.2f;
constexpr float kGlowMeasureYards = 40.0f;

float SkyIlluminant(uint32_t ambient, uint32_t direct);
float FogGlowGain(float extinction, float illuminant, float illuminantExponent);
float SurfaceLightGain(float illuminant);

constexpr float kLevelRayLogDistances[] = {50.0f, 150.0f, 400.0f};

struct LevelRayFog
{
    float opacity;
    float emission;
    float opticalDepth;
};

LevelRayFog LevelRayFogAt(const FogParams& fog, float distance);
bool AnyLayerNoise(const FogParams& fog);
float EnergyNormalisedPhaseScale(float g);

float NoiseDensityCurve(float x);
float MeanNoiseDensity(const LayerNoise& noise);
void MeanNoiseEmissive(const LayerNoise& noise, const float* emissive, float* out);
FogLayer MeanNoiseLayer(const FogLayer& layer, const LayerNoise& noise, float lightAboveHorizon);
FogParams WithMeanNoise(const FogParams& fog);

class AuthoredNoiseScroll
{
public:
    void Advance(const FogParams& fog, const float* camera, double seconds);
    void Registers(const FogParams& fog, LayerNoiseRegisters* out) const;

private:
    double m_phaseInTiles[kSceneLayers][kAuthoredNoiseOctaves][3] = {};
    double m_inverseTileYards[kSceneLayers][kAuthoredNoiseOctaves] = {};
};

void Mul4x4(const float* a, const float* b, float* out);
bool Invert4x4(const float* m, float* out);
void TransformDirection(const float* v, const float* m, float* out);
