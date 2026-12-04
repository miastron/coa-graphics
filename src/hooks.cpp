#include "hooks.h"

#include "client_ripple_sprites.h"
#include "config.h"
#include "cpu_timing.h"
#include "d3d9_wrap.h"
#include "engine.h"
#include "engine_environment.h"
#include "engine_grass.h"
#include "engine_snow.h"
#include "fog_model.h"
#include "forever_look.h"
#include "frame_copies.h"
#include "grass_density.h"
#include "grass_doodads.h"
#include "grass_wind.h"
#include "image_quality.h"
#include "log.h"
#include "snow_cover.h"
#include "snow_decals.h"
#include "snow_footprints.h"
#include "snow_shaders.h"
#include "snow_trenches.h"
#include "test_seams.h"
#include "spell_lights.h"
#include "texture_tint.h"
#include "transparent_fog.h"
#include "tree_wind.h"
#include "water_classify.h"
#include "water_renderer.h"
#include "status_log.h"
#include "target_facing.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{
using GetProcAddressFn = FARPROC(WINAPI*)(HMODULE, LPCSTR);
using M2FogSetterFn = void(__cdecl*)(float start, float end, float exponent, const uint32_t* colour);
using WaterMaterialRenderFn = void(__thiscall*)(void* material, void* environment, void* geometry, void* aux,
                                                const float* cameraPosition, const float* world, const float* bounds,
                                                void* liquidSettings);

constexpr unsigned char kCallRel32Opcode = 0xE8;
constexpr uintptr_t kCallRel32Size = 5;
constexpr float kOutOfRangeStockFogStart = 50000.0f;
constexpr DWORD kConfigReloadIntervalMs = 1000;
constexpr int kEasternKingdomsMap = 0;
constexpr int kKalimdorMap = 1;
constexpr int kOutlandMap = 530;
constexpr int kNorthrendMap = 571;
constexpr size_t kDrawnWaterClassesTextSize = 64;
constexpr unsigned kFlatWavesBit = 1u << 31;
constexpr const char* kCameraUnderLiquid = "camera under liquid";
constexpr const char* kWorldNotCaptured = "the world render inputs were not captured";
constexpr const char* kInvalidFrameInputs = "invalid frame inputs";
constexpr DWORD kTransparentFogStatsIntervalMs = 60000;
constexpr unsigned kGrassUploadedEnd = kGrassDoodadFirstRegister + kGrassDoodadEntries;
constexpr unsigned kGrassUploadedCount = kGrassUploadedEnd - engine::kGrassGridFirstRegister;
constexpr DWORD kGrassStatusFirstMs = 5000;
constexpr DWORD kGrassStatusIntervalMs = 60000;
constexpr DWORD kSnowStatusFirstMs = 5000;
constexpr DWORD kSnowStatusIntervalMs = 60000;
constexpr int kNoMap = -1;
constexpr float kTrenchMaxFrameSeconds = 0.5f;
constexpr size_t kGlarePassEntryTextSize = 64;
constexpr double kPercent = 100.0;

uintptr_t g_worldRenderTarget = engine::kWorldRenderTarget;
uintptr_t g_opaqueM2PassTarget = engine::kOpaqueM2PassTarget;
uintptr_t g_liquidSurfaceTarget = engine::kLiquidSurfaceTarget;
FogDevice* g_liquidDepthWriteDevice = nullptr;
uintptr_t g_screenEffectsTarget = engine::kScreenEffectsTarget;
bool g_failed = false;
bool g_renderedLastFrame = false;
bool g_renderedThisFrame = false;
WaterContactFrame g_spellShadowUnits = {};
bool g_spellShadowUnitsGathered = false;
bool g_stockFogPushed = false;
engine::StockFog g_savedStockFog = {};
bool g_deviceChecked = false;
DWORD g_lastReload = 0;
const char* g_fogNotDrawnReason = "";
StatusLog g_fogLog;
StatusLog g_godRayLog;

uintptr_t g_particleRenderTarget = engine::kParticleEmitterRender;
uintptr_t g_meshBatchDrawTarget = engine::kM2BatchDraw;
uintptr_t g_worldSceneSlot = engine::kWorldM2Scene;
bool g_spellLightHooksInstalled = false;
uintptr_t g_modelAnimateFullTarget = engine::kModelAnimateFull;
uintptr_t g_modelAnimateSimpleTarget = engine::kModelAnimateSimple;
bool g_treeWindHooksInstalled = false;
bool g_treeWindFailed = false;
int g_treeWindMap = -1;
const float* g_testTreeWindCamera = nullptr;
Config g_windConfigured;
uintptr_t g_grassConstantsTarget = engine::kInitializeShaderConstants;
uintptr_t g_grassSetupTarget = engine::kSetupGrassShader;
float* g_grassConstantsDestination = nullptr;
const GrassInputs* g_testGrassInputs = nullptr;
GrassUploadFn g_testGrassUpload = nullptr;
uintptr_t g_grassFillTarget = engine::kFillGrassVertices;
uintptr_t g_grassDrawTarget = engine::kDrawGrassBatch;
uintptr_t g_grassPassEndTarget = engine::kGrassPassEnd;
GrassBandsFn g_testGrassBands = nullptr;
GrassShadowFn g_testGrassShadow = nullptr;
engine::SlotTagging g_grassFillTagging = {};
uintptr_t g_grassFillSlot = 0;
bool g_grassFillTagged = false;
bool g_grassConstantsDirty = false;
bool g_grassDoodadHooksInstalled = false;
bool g_grassWindHooksInstalled = false;
bool g_grassWindFailed = false;
bool g_snowInstalled = false;
bool g_snowFailed = false;
DWORD g_snowLastStatus = 0;
int g_trenchMapId = -1;
LARGE_INTEGER g_trenchLastTick = {};
LARGE_INTEGER g_spellLightLastTick = {};
unsigned g_trenchStamps = 0;
uintptr_t g_decalNormalBuildTarget = engine::kProjectedNormalBuild;
uintptr_t g_decalColourBuildTarget = engine::kProjectedColourBuild;
bool g_decalLiftInstalled = false;
unsigned g_decalBatchesLifted = 0;
engine::ClientSnowTerrain g_snowTerrain;
unsigned g_grassConstantFrames = 0;
unsigned g_grassChunkUploads = 0;
unsigned g_grassChunkUploadsLogged = 0;
DWORD g_grassLastTick = 0;
DWORD g_grassLastStatus = 0;
bool g_grassFrameReady = false;
GrassFrame g_grassFrame;
GrassDensitySettings g_grassDensity = GrassDensitySettingsFrom(Config());
unsigned g_grassChunkCopies = 0;
bool g_grassCopyOffsetDirty = false;
unsigned g_grassCopiedChunks = 0;
unsigned g_grassCopiedChunksLogged = 0;
int g_spellLightsObserved = 0;

uintptr_t g_m2BatchFogTarget = engine::kM2BatchFogTarget;
uintptr_t g_m2FogUploadTarget = engine::kM2FogUploadTarget;
uintptr_t g_glarePassTarget = engine::kGlarePassTarget;
uintptr_t g_worldTextDrawTarget = engine::kWorldTextDrawTarget;
int g_m2BatchFogObserved = 0;
bool g_transparentFogHooksInstalled = false;
bool g_objectFogPlacement = false;
bool g_transparentFogFailed = false;
StatusLog g_transparentFogLog;

constexpr int kObjectFogsPerFrame = 256;

struct CachedObjectFog
{
    uintptr_t model;
    bool fitted;
    ObjectFog fog;
};

struct TransparentFogFrame
{
    bool inWorld;
    bool pastLiquid;
    bool composited;
    bool drawnBeforeWorldText;
    bool armed;
    bool glareDrawn;
    bool glareReturned;
    StockFogFit fit;
    int objectCount;
    CachedObjectFog objects[kObjectFogsPerFrame];
};

TransparentFogFrame g_transparentFog = {};

struct TransparentFogStats
{
    unsigned frames;
    unsigned earlyComposites;
    unsigned batchesBeforeLiquid;
    unsigned batchesAfterLiquid;
    unsigned batchesOutsideWorld;
    unsigned batchesRewritten;
    unsigned lightingColours;
    unsigned additiveColours;
    unsigned modulateColours;
    unsigned modulate2xColours;
    unsigned otherColours;
    unsigned linearExponents;
    unsigned lowerExponents;
    unsigned higherExponents;
    float lowestExponent;
    float highestExponent;
    unsigned glareDrawnEarly;
    unsigned glareCallsPassed;
    unsigned glareCallsSkipped;
    unsigned unfoggedBatches;
    unsigned unfoggedBatchesFogged;
    unsigned worldTextBeforeGlare;
    unsigned batchesFoggedAtTheirModel;
    unsigned objectsOffCamera;
};

TransparentFogStats g_transparentFogStats = {};
DWORD g_transparentFogStatsTicks = 0;
bool g_transparentFogStatsDue = false;

uintptr_t g_waterPassTarget = engine::kWaterPassTarget;
bool g_waterHooksInstalled = false;
bool g_waterFailed = false;
bool g_waterFaultLogged = false;
bool g_waterPassBeginReusesArgumentSlot = false;
FogDevice* g_waterPassDevice = nullptr;
FogDevice* g_waterResourcesDevice = nullptr;
FogDevice* g_waterCountDevice = nullptr;
bool g_waterPassRanThisFrame = false;
bool g_waterShadedThisFrame = false;
bool g_waterRipplesAvailable = true;
unsigned g_waterClassesThisPass = 0;
WaterFrameStatus g_waterStatus = {false, "waiting for the world to render"};
StatusLog g_waterLog;
unsigned g_drawnWaterClassesTextMask = 0;
char g_drawnWaterClassesText[kDrawnWaterClassesTextSize] = "";

FARPROC WINAPI GetProcAddressFilter(HMODULE module, LPCSTR name)
{
    FARPROC proc = GetProcAddress(module, name);
    if (!proc || !name || IS_INTRESOURCE(name))
        return proc;
    if (std::strcmp(name, "Direct3DCreate9") == 0)
    {
        HMODULE pinned = nullptr;
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                           reinterpret_cast<LPCSTR>(proc), &pinned);
        SetRealDirect3DCreate9(reinterpret_cast<Direct3DCreate9Fn>(proc));
        VF_LOG_INFO("Direct3DCreate9 resolved at %p; wrapping", reinterpret_cast<void*>(proc));
        return reinterpret_cast<FARPROC>(&WrappedDirect3DCreate9);
    }
    if (std::strcmp(name, "Direct3DCreate9Ex") == 0)
        VF_LOG_INFO("Direct3DCreate9Ex requested; the D3D9Ex path is not wrapped (fog unavailable with gxApi d3d9ex)");
    return proc;
}

FogDevice* GameFogDevice()
{
    void* game = engine::GameD3DDevice();
    FogDevice* device = WrapperOrLatestFogDevice(game);
    if (!g_deviceChecked && device)
    {
        g_deviceChecked = true;
        if (!IsWrapperOf(device, game))
            VF_LOG_ERROR("the client's D3D device %p is not a fog wrapper; using the latest fog device", game);
    }
    return device;
}

struct WorldClient
{
    FogDevice* (*device)();
    void (*captureOpaqueState)(IDirect3DDevice9* device);
    bool (*worldCaptured)();
    bool (*frameInputs)(FrameInputs& in, bool withPointLights, const PointLightUpload& upload);
    bool (*cameraInLiquid)();
    engine::StockFog (*readStockFog)();
    void (*writeStockFog)(const engine::StockFog& fog);
    void (*endWorld)();
    bool (*glowScreenEffectRuns)();
    MapPlace (*place)();
    void (*shadowUnits)(const FrameInputs& in, WaterContactFrame& out);
};

void CaptureGameOpaqueState(IDirect3DDevice9* device)
{
    engine::CaptureOpaqueState(device);
}

void GameSpellShadowUnits(const FrameInputs& in, WaterContactFrame& out)
{
    const CpuScope timed(CpuSpan::SpellShadowUnits);
    engine::CaptureShadowUnits(in.cameraFocus, out);
}

MapPlace GameCameraPlace()
{
    float position[3];
    engine::ReadCameraPosition(position);
    return PlaceOf(engine::ReadCurrentMap(), position);
}

const WorldClient kGameWorldClient = {&GameFogDevice,
                                      &CaptureGameOpaqueState,
                                      &engine::HasOpaqueState,
                                      &engine::BuildFrameInputs,
                                      &engine::CameraInLiquid,
                                      &engine::ReadStockFog,
                                      &engine::WriteStockFog,
                                      &engine::ClearOpaqueState,
                                      &engine::GlowScreenEffectRuns,
                                      &GameCameraPlace,
                                      &GameSpellShadowUnits};

FrameInputs g_testWorldFrame = {};
bool g_testGlowScreenEffectRuns = false;
engine::StockFog g_testStockFog = {};

void CaptureTestOpaqueState(IDirect3DDevice9* device)
{
    engine::CaptureOpaqueState(device, g_testWorldFrame.cameraRelativeView, g_testWorldFrame.glProjection);
}

bool TestFrameInputsInCapturedViewport(FrameInputs& in, bool, const PointLightUpload&)
{
    D3DVIEWPORT9 viewport = {};
    if (!engine::OpaqueViewport(viewport))
        return false;
    in = g_testWorldFrame;
    in.viewport = viewport;
    return true;
}

bool TestWorldCaptured()
{
    return true;
}

bool TestFrameInputs(FrameInputs& in, bool, const PointLightUpload&)
{
    in = g_testWorldFrame;
    return true;
}

bool TestCameraInLiquid()
{
    return g_testWorldFrame.inLiquid;
}

engine::StockFog TestReadStockFog()
{
    return g_testStockFog;
}

void TestWriteStockFog(const engine::StockFog& fog)
{
    g_testStockFog = fog;
}

void TestEndWorld()
{
}

bool TestGlowScreenEffectRuns()
{
    return g_testGlowScreenEffectRuns;
}

MapPlace TestCameraPlace()
{
    return CameraPlace(g_testWorldFrame);
}

WaterContactFrame g_testSpellShadowUnits = {};
unsigned g_testSpellShadowUnitReads = 0;

void TestSpellShadowUnits(const FrameInputs&, WaterContactFrame& out)
{
    out = g_testSpellShadowUnits;
    ++g_testSpellShadowUnitReads;
}

const WorldClient kTestOpaqueCaptureClient = {&LatestFogDevice,
                                              &CaptureTestOpaqueState,
                                              &engine::HasOpaqueState,
                                              &TestFrameInputsInCapturedViewport,
                                              &TestCameraInLiquid,
                                              &TestReadStockFog,
                                              &TestWriteStockFog,
                                              &engine::ClearOpaqueState,
                                              &TestGlowScreenEffectRuns,
                                              &TestCameraPlace,
                                              &TestSpellShadowUnits};
const WorldClient kTestFogClient = {&LatestFogDevice,
                                    &CaptureTestOpaqueState,
                                    &TestWorldCaptured,
                                    &TestFrameInputs,
                                    &TestCameraInLiquid,
                                    &TestReadStockFog,
                                    &TestWriteStockFog,
                                    &TestEndWorld,
                                    &TestGlowScreenEffectRuns,
                                    &TestCameraPlace,
                                    &TestSpellShadowUnits};
const WorldClient* g_worldClient = &kGameWorldClient;

bool FogDrawsInPlaceOfStockFog()
{
    return !g_failed && g_renderedLastFrame && GlobalConfig().Get().stockFog == 1 && !g_worldClient->cameraInLiquid() &&
           g_worldClient->device();
}

void PushStockFogOutOfRange()
{
    g_savedStockFog = g_worldClient->readStockFog();
    engine::StockFog outOfRange;
    for (int group = 0; group < engine::kDayNightFogGroupCount; ++group)
    {
        outOfRange.start[group] = kOutOfRangeStockFogStart;
        outOfRange.end[group] = kOutOfRangeStockFogStart * 2.0f;
    }
    g_worldClient->writeStockFog(outOfRange);
    g_stockFogPushed = true;
}

void RestorePushedStockFog()
{
    if (!g_stockFogPushed)
        return;
    g_worldClient->writeStockFog(g_savedStockFog);
    g_stockFogPushed = false;
}

bool TransparentFogStatsCounted()
{
    return g_transparentFogHooksInstalled && LogEnabled(LogLevel::Debug);
}

void ObserveM2BatchFog()
{
    g_m2BatchFogObserved = g_transparentFog.armed || TransparentFogStatsCounted() ? 1 : 0;
}

void DisarmTransparentFog()
{
    g_transparentFog.armed = false;
    ObserveM2BatchFog();
}

void ResetTransparentFogFrame()
{
    g_transparentFog = {};
    g_transparentFog.inWorld = true;
    ObserveM2BatchFog();
}

void LeaveTransparentFogWorld()
{
    g_transparentFog.inWorld = false;
    g_transparentFog.pastLiquid = false;
    DisarmTransparentFog();
}

float SpellLightFrameSeconds()
{
    LARGE_INTEGER now;
    LARGE_INTEGER frequency;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&frequency);
    const float seconds = g_spellLightLastTick.QuadPart && frequency.QuadPart
                              ? static_cast<float>(now.QuadPart - g_spellLightLastTick.QuadPart) / frequency.QuadPart
                              : kSpellNominalFrameSeconds;
    g_spellLightLastTick = now;
    return seconds;
}

void PublishSpellLights()
{
    const Config& cfg = GlobalConfig().Get();
    GlobalSpellLights().Publish(SpellLightFrameSeconds());
    const bool observed = g_spellLightHooksInstalled && cfg.enable && cfg.localLights && cfg.spellLights &&
                          cfg.spellLightIntensity > 0.0f && cfg.spellLightSlots > 0;
    g_spellLightsObserved = observed ? 1 : 0;
}

void ConfigureGrassDensity(const Config& cfg)
{
    g_grassDensity = GrassDensitySettingsFrom(cfg);
}

GrassWindSettings LiveGrassSettings(const Config& cfg)
{
    GrassWindSettings settings = GrassWindSettingsFrom(cfg);
    settings.modelBend = settings.modelBend && g_grassDoodadHooksInstalled;
    return settings;
}

void ConfigureWind()
{
    if (!g_treeWindHooksInstalled && !g_grassWindHooksInstalled)
        return;
    const Config& cfg = GlobalConfig().Get();
    if (!SameLiveSettings(cfg, g_windConfigured))
    {
        g_windConfigured = cfg;
        GlobalTreeWind().Configure(TreeWindSettingsFrom(cfg));
        GlobalGrassWind().Configure(LiveGrassSettings(cfg));
        ConfigureGrassDensity(cfg);
    }
    const int map = engine::ReadCurrentMap();
    if (map != g_treeWindMap)
    {
        g_treeWindMap = map;
        GlobalTreeWind().Clear();
    }
}

void ReloadConfigAfterInterval()
{
    DWORD now = GetTickCount();
    if (now - g_lastReload > kConfigReloadIntervalMs)
    {
        g_lastReload = now;
        GlobalConfig().ReloadIfChanged();
    }
}

void LogSnowStatus(const SnowMap& map, int mapId)
{
    const DWORD now = GetTickCount();
    if (!g_snowLastStatus)
    {
        g_snowLastStatus = (now ? now : 1) - (kSnowStatusIntervalMs - kSnowStatusFirstMs);
        return;
    }
    if (now - g_snowLastStatus < kSnowStatusIntervalMs)
        return;
    g_snowLastStatus = now ? now : 1;
    const SnowShaderRewriter& shaders = GlobalSnowShaders();
    const SnowSurfaceStats surface = SnowSurfaceStatsOf(GameFogDevice());
    VF_LOG_INFO("snow: map %d, %d of %d chunks around the camera read, %d with snow, %d waiting; terrain shaders "
                "rewritten: %u vertex (%u not), %u pixel (%u left stock), %u in use on the device; snow map %s, %u "
                "uploads; %u terrain draws so far, %u of them found the snow constants or map unbound and rebound "
                "them; %d footprint texels, %u footprints since the last line, %u footprint rows uploaded so far; %u "
                "ground circle batches lifted onto the snow since the last line",
                mapId, map.FilledChunks(), kSnowWindowChunks * kSnowWindowChunks, map.SnowChunks(),
                map.PendingChunks(), shaders.VertexInjected(), shaders.VertexFailed(), shaders.PixelInjected(),
                shaders.PixelLeft(), surface.terrainShaders, surface.ready ? "ready" : "not ready", surface.uploads,
                surface.terrainDraws, surface.reboundDraws, GlobalTrenchMap().ActiveTexels(), g_trenchStamps,
                surface.trenchRowsUploaded, g_decalBatchesLifted);
    g_trenchStamps = 0;
    g_decalBatchesLifted = 0;
}

float TrenchSeconds()
{
    LARGE_INTEGER now;
    LARGE_INTEGER frequency;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&frequency);
    const float seconds = g_trenchLastTick.QuadPart && frequency.QuadPart
                              ? static_cast<float>(now.QuadPart - g_trenchLastTick.QuadPart) / frequency.QuadPart
                              : 0.0f;
    g_trenchLastTick = now;
    return std::clamp(seconds, 0.0f, kTrenchMaxFrameSeconds);
}

void MarkUnitsOnGround(const NearbyUnitFrame& units, bool* onGround)
{
    for (uint32_t i = 0; i < units.count; ++i)
    {
        const NearbyUnit& unit = units.units[i];
        float ground = 0.0f;
        onGround[i] = engine::TerrainHeightAt(unit.position[0], unit.position[1], ground) &&
                      std::fabs(unit.position[2] - ground) < kTrenchGroundTolerance;
    }
}

TrenchConstants UpdateTrenches(const Config& cfg, FogDevice* device, int mapId, bool snowActive)
{
    TrenchMap& map = GlobalTrenchMap();
    FootprintStamper& stamper = GlobalFootprintStamper();
    TrenchLight light = {{}, {0.0f, 0.0f, 1.0f}, 1.0f};
    const TrenchReach reach = {cfg.snowFootprintRadius, cfg.snowFootprintFade};
    if (!snowActive || !cfg.snowFootprints || mapId != g_trenchMapId)
    {
        if (map.Placed())
        {
            map.Reset();
            stamper.Reset();
            UploadTrenchMap(device, map);
        }
        g_trenchMapId = mapId;
        TrenchSeconds();
        if (!snowActive || !cfg.snowFootprints)
            return TrenchConstantsFor(map, false, cfg.snowFootprintRim, light, reach);
    }
    engine::ReadCameraPosition(light.camera);
    float centre[3];
    if (!engine::ReadActivePlayerPosition(centre))
        std::memcpy(centre, light.camera, sizeof(centre));
    map.Place(centre[0], centre[1]);
    NearbyUnitFrame units;
    bool onGround[kMaxNearbyUnits] = {};
    if (engine::CaptureNearbyUnits(centre, kTrenchUnitRange, units))
        MarkUnitsOnGround(units, onGround);
    const float seconds = TrenchSeconds();
    g_trenchStamps += stamper.Step(map, units, onGround, seconds);
    map.Relax(seconds, cfg.snowFootprintSeconds);
    const bool uploaded = UploadTrenchMap(device, map);
    uint32_t ambient = 0;
    uint32_t direct = 0;
    if (engine::ReadSceneLight(light.toLight, ambient, direct))
        light.ambientShare = AmbientShare(ambient, direct);
    return TrenchConstantsFor(map, uploaded, cfg.snowFootprintRim, light, reach);
}

float DecalSnowLift(float x, float y)
{
    return SnowLiftAt(GlobalSnowMap(), GlobalSnowFrame().vertex, x, y);
}

void UpdateSnowUnsafe()
{
    const Config& cfg = GlobalConfig().Get();
    SnowMap& map = GlobalSnowMap();
    map.Configure(SnowSettingsFrom(cfg));
    const int mapId = engine::ReadCurrentMap();
    FogDevice* device = GameFogDevice();
    bool active = false;
    if (cfg.snow && device && mapId != kNoMap)
    {
        float camera[3];
        engine::ReadCameraPosition(camera);
        map.Track(camera, mapId, g_snowTerrain, kSnowChunksPerFrame);
        active = UploadSnowMap(device, map);
        LogSnowStatus(map, mapId);
    }
    else if (map.Placed())
    {
        map.Reset();
    }
    SnowFrame& frame = GlobalSnowFrame();
    frame.vertex = SnowVertexConstantsFor(map, active);
    frame.pixel = SnowPixelConstantsFor(map, active && GlobalSnowShaders().Paired());
    frame.trench = UpdateTrenches(cfg, device, mapId, active && GlobalSnowShaders().Paired());
    frame.trenchDepth = frame.trench.registers[0][3] > 0.0f && GlobalTrenchMap().ActiveTexels() > 0;
    engine::WriteVertexShadowConstants(kSnowVertexRegister, &frame.vertex.registers[0][0], kSnowVertexRegisterCount);
}

void UpdateSnow()
{
    if (!g_snowInstalled || g_snowFailed)
        return;
    __try
    {
        UpdateSnowUnsafe();
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        g_snowFailed = true;
        GlobalSnowFrame() = {};
        VF_LOG_ERROR("exception 0x%08X in the snow update; the snow stops for this session",
                     static_cast<unsigned>(GetExceptionCode()));
    }
}

void OnFrameBegin()
{
    GlobalCpuProfile().Enable(LogEnabled(LogLevel::Info));
    const CpuScope timed(CpuSpan::FrameBegin);
    GlobalFrameCopies().CountFrame();
    ReloadConfigAfterInterval();
    PublishSpellLights();
    ConfigureWind();
    UpdateSnow();
    g_renderedThisFrame = false;
    g_spellShadowUnitsGathered = false;
    ResetTransparentFogFrame();
    if (FogDrawsInPlaceOfStockFog())
        PushStockFogOutOfRange();
}

void OnLiquidSurfaceBegin()
{
    if (g_failed || !g_renderedLastFrame || !GlobalConfig().Get().liquidDepth)
        return;
    g_liquidDepthWriteDevice = GameFogDevice();
    ForceDepthWrite(g_liquidDepthWriteDevice, true);
}

void OnLiquidSurfaceEnd()
{
    ForceDepthWrite(g_liquidDepthWriteDevice, false);
    g_liquidDepthWriteDevice = nullptr;
}

const char* GlarePassEntryText()
{
    static char text[kGlarePassEntryTextSize] = "";
    engine::DescribeGlarePassEntry(text, sizeof(text));
    return text;
}

double Share(unsigned part, unsigned whole)
{
    return whole ? kPercent * part / whole : 0.0;
}

void LogTransparentFogStats(const TransparentFogStats& s)
{
    const unsigned batches = s.batchesBeforeLiquid + s.batchesAfterLiquid + s.batchesOutsideWorld;
    VF_LOG_DEBUG("transparent fog: %u frames, %u early composites; M2 batch fog %u before the liquid end, %u after, "
                 "%u outside the world render, %u rewritten; colours lighting %.1f%%, black %.1f%%, white %.1f%%, "
                 "grey %.1f%%, other %.1f%%; %u unfogged M2 batches, %u fogged by the fit; %u batches fogged at "
                 "their model, %u models left to the line",
                 s.frames, s.earlyComposites, s.batchesBeforeLiquid, s.batchesAfterLiquid, s.batchesOutsideWorld,
                 s.batchesRewritten,
                 Share(s.lightingColours, batches), Share(s.additiveColours, batches),
                 Share(s.modulateColours, batches), Share(s.modulate2xColours, batches),
                 Share(s.otherColours, batches), s.unfoggedBatches, s.unfoggedBatchesFogged,
                 s.batchesFoggedAtTheirModel, s.objectsOffCamera);
    VF_LOG_DEBUG("  fog exponent 1: %.1f%%, below 1: %.1f%%, above 1: %.1f%% (lowest %.3f, highest %.3f); glare pass "
                 "%u drawn before the fog, %u at its own call, %u own calls skipped; 0x%08X holds %s; %u world texts "
                 "before the glare",
                 Share(s.linearExponents, batches), Share(s.lowerExponents, batches),
                 Share(s.higherExponents, batches), batches ? s.lowestExponent : 0.0f,
                 batches ? s.highestExponent : 0.0f, s.glareDrawnEarly, s.glareCallsPassed, s.glareCallsSkipped,
                 static_cast<unsigned>(engine::kGlarePassTarget), GlarePassEntryText(), s.worldTextBeforeGlare);
}

void LogTransparentFogStatsWhenDue()
{
    if (!TransparentFogStatsCounted())
    {
        g_transparentFogStats = {};
        g_transparentFogStatsTicks = 0;
        return;
    }
    ++g_transparentFogStats.frames;
    const DWORD now = GetTickCount();
    if (!g_transparentFogStatsTicks)
        g_transparentFogStatsTicks = now;
    if (!g_transparentFogStatsDue && now - g_transparentFogStatsTicks < kTransparentFogStatsIntervalMs)
        return;
    g_transparentFogStatsDue = false;
    g_transparentFogStatsTicks = now;
    LogTransparentFogStats(g_transparentFogStats);
    g_transparentFogStats = {};
}

void FinishFrame()
{
    const CpuScope timed(CpuSpan::FrameEnd);
    OnLiquidSurfaceEnd();
    LeaveTransparentFogWorld();
    RestorePushedStockFog();
    g_renderedLastFrame = g_renderedThisFrame;
    LogTransparentFogStatsWhenDue();
    LogFrameCopiesWhenDue();
}

void OnFrameEnd()
{
    FinishFrame();
    GlobalCpuProfile().EndFrame();
}

void UseClientFogRangeInsteadOfPushed(FrameInputs& in)
{
    in.fogStart = g_savedStockFog.start[engine::kFrameInputsFogGroup];
    in.fogEnd = g_savedStockFog.end[engine::kFrameInputsFogGroup];
}

void UseDeliveredGlow(FrameInputs& in)
{
    float delivered = 0.0f;
    if (DeliveredGlowThisFrame(delivered))
        in.clientGlowAmount = !in.inLiquid && g_worldClient->glowScreenEffectRuns() ? delivered : 0.0f;
}

struct WaterClient
{
    FogDevice* (*device)();
    bool (*frameInputs)(FrameInputs& in);
    bool (*waterInputs)(WaterInputs& water);
    void (*contacts)(const FrameInputs& in, WaterContactFrame& out);
    bool (*contactsSupported)();
    WaterClass (*classify)(const void* liquidSettings);
};

bool GameWaterFrameInputs(FrameInputs& in)
{
    if (!engine::BuildFrameInputs(in, false, {}))
        return false;
    if (g_stockFogPushed)
        UseClientFogRangeInsteadOfPushed(in);
    return true;
}

bool GameWaterInputs(WaterInputs& water)
{
    if (!engine::BuildWaterInputs(water))
        return false;
    water.stockFogApplies = !g_stockFogPushed;
    return true;
}

void GameWaterContacts(const FrameInputs& in, WaterContactFrame& out)
{
    const CpuScope timed(CpuSpan::WaterContacts);
    engine::CaptureWaterContacts(in.camTarget, out);
}

const WaterClient kGameWaterClient = {&GameFogDevice,
                                      &GameWaterFrameInputs,
                                      &GameWaterInputs,
                                      &GameWaterContacts,
                                      &engine::WaterContactsSupported,
                                      &engine::ClassifyWaterSettings};

FrameInputs g_testWaterFrame = {};
WaterInputs g_testWaterInputs = {};

bool TestWaterFrameInputs(FrameInputs& in)
{
    std::memcpy(&in, &g_testWaterFrame, sizeof(in));
    return true;
}

bool TestWaterInputs(WaterInputs& water)
{
    water = g_testWaterInputs;
    return true;
}

unsigned g_testWaterContactReads = 0;
bool g_testWaterContactsRefused = false;

void TestWaterContacts(const FrameInputs&, WaterContactFrame& out)
{
    out = g_testWaterInputs.contacts;
    ++g_testWaterContactReads;
}

bool TestWaterContactsSupported()
{
    return !g_testWaterContactsRefused;
}

WaterClass TestWaterClass(const void* liquidSettings)
{
    return liquidSettings ? static_cast<WaterClass>(*static_cast<const int*>(liquidSettings)) : WaterClass::None;
}

const WaterClient kTestWaterClient = {&LatestFogDevice,   &TestWaterFrameInputs,       &TestWaterInputs,
                                      &TestWaterContacts, &TestWaterContactsSupported, &TestWaterClass};
const WaterClient* g_waterClient = &kGameWaterClient;

void RecordFogFrame(bool rendered, bool cameraUnderLiquid, const char* skip)
{
    if (rendered)
    {
        g_fogNotDrawnReason = "";
        g_fogLog.Drawn();
        return;
    }
    if (cameraUnderLiquid)
    {
        g_fogNotDrawnReason = kCameraUnderLiquid;
        const StatusLogLine line = g_fogLog.Idle(kCameraUnderLiquid);
        if (line.write)
            LogWrite(line.level, "fog idle: %s%s", kCameraUnderLiquid,
                     line.level == LogLevel::Info ? " (repeats are logged at LogLevel 2)" : "");
        return;
    }
    g_fogNotDrawnReason = skip;
    const StatusLogLine line = g_fogLog.Skip(skip);
    if (line.write)
        LogWrite(line.level, "fog skipped: %s", skip);
}

struct FogAttempt
{
    bool tried;
    bool rendered;
    bool cameraUnderLiquid;
    const char* skip;
};

struct WorldFogInputs
{
    bool valid;
    bool cameraUnderLiquid;
    FrameInputs in;
};

bool SpellLightSlotted(const LocalLightInputs& lights)
{
    for (uint32_t i = 0; i < std::min(lights.pointLightCount, kMaxUploadedLights); ++i)
        if (lights.pointLights[i].source == LocalLightSource::Spell)
            return true;
    return false;
}

void GatherSpellShadowUnits(const Config& cfg, FrameInputs& in)
{
    in.shadowUnits = {};
    if (!cfg.spellLightShadows || !SpellLightSlotted(in.localLights))
        return;
    if (!g_spellShadowUnitsGathered)
    {
        g_worldClient->shadowUnits(in, g_spellShadowUnits);
        g_spellShadowUnitsGathered = true;
    }
    in.shadowUnits = g_spellShadowUnits;
}

WorldFogInputs ReadWorldFogInputs(const Config& cfg)
{
    WorldFogInputs world = {};
    const PointLightUpload upload = LocalLightUpload(cfg, g_worldClient->place());
    world.valid = g_worldClient->frameInputs(world.in, cfg.localLights, upload);
    if (g_stockFogPushed)
        UseClientFogRangeInsteadOfPushed(world.in);
    UseDeliveredGlow(world.in);
    if (world.valid)
        GatherSpellShadowUnits(cfg, world.in);
    world.cameraUnderLiquid = world.valid && world.in.inLiquid && !cfg.underwater;
    return world;
}

FogAttempt RenderWorldFogFrom(FogDevice* device, const WorldFogInputs& world, const Config& cfg, FogPass pass)
{
    const char* skip = kInvalidFrameInputs;
    const bool rendered =
        world.valid && !world.cameraUnderLiquid && RenderFog(device, world.in, cfg, pass, &skip);
    return {true, rendered, world.cameraUnderLiquid, skip};
}

FogAttempt RenderWorldFog(FogDevice* device, FogPass pass)
{
    if (!device || !g_worldClient->worldCaptured())
        return {false, false, false, ""};

    const Config& cfg = GlobalConfig().Get();
    return RenderWorldFogFrom(device, ReadWorldFogInputs(cfg), cfg, pass);
}

void RecordFogAttempt(const FogAttempt& attempt)
{
    g_renderedThisFrame = attempt.rendered;
    RecordFogFrame(attempt.rendered, attempt.cameraUnderLiquid, attempt.skip);
}

bool RenderCurrentWorldFog(FogDevice* device)
{
    const FogAttempt attempt = RenderWorldFog(device, FogPass::WholeFrame);
    if (attempt.tried)
        RecordFogAttempt(attempt);
    return attempt.tried;
}

void RenderGodRaysOverTheWorld(FogDevice* device)
{
    const char* skip = "";
    if (RenderGodRaysAfterWorld(device, &skip))
    {
        g_godRayLog.Drawn();
        return;
    }
    const StatusLogLine line = g_godRayLog.Skip(skip);
    if (line.write)
        LogWrite(line.level, "god rays after the world skipped: %s", skip);
}

const char* EarlyCompositeBlocked(const Config& cfg)
{
    if (!cfg.transparentFog)
        return "TransparentFog=0";
    if (!g_transparentFogHooksInstalled)
        return "its hooks are not installed";
    if (g_transparentFogFailed)
        return "it stopped after an exception";
    if (!g_stockFogPushed)
        return "the stock fog is not replaced in this frame";
    if (cfg.debugView != 0)
        return "a debug view is shown";
    if (cfg.sunMarker)
        return "the sun marker is shown";
    if (g_worldClient->cameraInLiquid())
        return kCameraUnderLiquid;
    return nullptr;
}

void NoteEarlyCompositeBlocked(const Config& cfg, const char* blocked)
{
    if (!cfg.transparentFog)
        return;
    const StatusLogLine line = g_transparentFogLog.Idle(blocked);
    if (line.write)
        LogWrite(line.level, "transparent fog: the fog is drawn after the world because %s%s", blocked,
                 line.level == LogLevel::Info ? " (repeats are logged at LogLevel 2)" : "");
}

void NoteEarlyCompositeSkipped(const char* reason)
{
    const StatusLogLine line = g_transparentFogLog.Skip(reason);
    if (line.write)
        LogWrite(line.level, "transparent fog: the early composite was skipped: %s; the fog is drawn after the world",
                 reason);
}

const char* EarlyCompositeUnready(FogDevice* device, const WorldFogInputs& world)
{
    if (!world.valid)
        return kInvalidFrameInputs;
    if (world.cameraUnderLiquid)
        return kCameraUnderLiquid;
    const char* skip = "";
    return FogReadyToRender(device, world.in.viewport, &skip) ? nullptr : skip;
}

void DrawGlareBeforeTheFog()
{
    g_transparentFog.glareDrawn = true;
    ++g_transparentFogStats.glareDrawnEarly;
    reinterpret_cast<void(__cdecl*)()>(g_glarePassTarget)();
}

void ArmTransparentFog(FogDevice* device)
{
    g_transparentFog.composited = true;
    g_transparentFog.fit = LastStockFogFit(device);
    g_transparentFog.armed = true;
    ++g_transparentFogStats.earlyComposites;
    ObserveM2BatchFog();
}

struct EarlyCompositePlan
{
    FogDevice* device;
    WorldFogInputs world;
};

bool PrepareEarlyComposite(EarlyCompositePlan& plan)
{
    g_transparentFog.pastLiquid = true;
    if (g_failed)
        return false;
    const Config& cfg = GlobalConfig().Get();
    const char* blocked = EarlyCompositeBlocked(cfg);
    FogDevice* device = blocked ? nullptr : g_worldClient->device();
    if (!blocked && !device)
        blocked = "there is no fog device";
    if (blocked)
    {
        NoteEarlyCompositeBlocked(cfg, blocked);
        return false;
    }
    if (!g_worldClient->worldCaptured())
    {
        NoteEarlyCompositeSkipped(kWorldNotCaptured);
        return false;
    }
    ForeverLookBeforeEarlyFog();
    const WorldFogInputs world = ReadWorldFogInputs(cfg);
    if (const char* unready = EarlyCompositeUnready(device, world))
    {
        NoteEarlyCompositeSkipped(unready);
        return false;
    }
    plan.device = device;
    plan.world = world;
    return true;
}

void RenderEarlyComposite(const EarlyCompositePlan& plan)
{
    const Config& cfg = GlobalConfig().Get();
    FogDevice* device = plan.device;
    const WorldFogInputs& world = plan.world;
    const FogAttempt attempt = RenderWorldFogFrom(device, world, cfg, FogPass::BeforeTransparents);
    if (!attempt.rendered)
    {
        NoteEarlyCompositeSkipped(attempt.skip);
        return;
    }
    g_transparentFogLog.Drawn();
    RecordFogAttempt(attempt);
    ArmTransparentFog(device);
}

void CountM2BatchFog(const M2BatchFogArgs& args)
{
    TransparentFogStats& s = g_transparentFogStats;
    const unsigned batches = s.batchesBeforeLiquid + s.batchesAfterLiquid + s.batchesOutsideWorld;
    if (!g_transparentFog.inWorld)
        ++s.batchesOutsideWorld;
    else
        ++(g_transparentFog.pastLiquid ? s.batchesAfterLiquid : s.batchesBeforeLiquid);
    const uint32_t colour = args.colour ? *args.colour : kAdditiveFogColour;
    if (UsesLightingFogColour(colour))
        ++s.lightingColours;
    else if (colour == kAdditiveFogColour)
        ++s.additiveColours;
    else if (colour == kModulateFogColour)
        ++s.modulateColours;
    else if (colour == kModulate2xFogColour)
        ++s.modulate2xColours;
    else
        ++s.otherColours;
    if (args.exponent == kLinearStockFogExponent)
        ++s.linearExponents;
    else if (args.exponent < kLinearStockFogExponent)
        ++s.lowerExponents;
    else
        ++s.higherExponents;
    s.lowestExponent = batches ? std::min(s.lowestExponent, args.exponent) : args.exponent;
    s.highestExponent = batches ? std::max(s.highestExponent, args.exponent) : args.exponent;
}

const ObjectFog* ObjectFogOf(const void* batch)
{
    engine::M2ModelPlacement placement;
    if (!g_objectFogPlacement || !engine::ReadM2BatchModelPlacement(batch, placement))
        return nullptr;
    TransparentFogFrame& frame = g_transparentFog;
    for (int i = 0; i < frame.objectCount; ++i)
        if (frame.objects[i].model == placement.model)
            return frame.objects[i].fitted ? &frame.objects[i].fog : nullptr;
    if (frame.objectCount >= kObjectFogsPerFrame)
        return nullptr;
    CachedObjectFog& cached = frame.objects[frame.objectCount++];
    cached.model = placement.model;
    cached.fitted = PlacementMatchesCamera(placement.world, placement.cameraDistanceSquared,
                                           frame.fit.scene.in.camPos) &&
                    FitObjectFog(frame.fit, placement.world, cached.fog);
    if (!cached.fitted)
        ++g_transparentFogStats.objectsOffCamera;
    return cached.fitted ? &cached.fog : nullptr;
}

void ApplyFogOfBatch(const void* batch, M2BatchFogArgs& args)
{
    if (const ObjectFog* fog = ObjectFogOf(batch))
    {
        ApplyObjectFog(*fog, args);
        ++g_transparentFogStats.batchesFoggedAtTheirModel;
        return;
    }
    ApplyStockFogFit(g_transparentFog.fit, args);
}

void OnM2BatchFog(const void* batch, M2BatchFogArgs& args)
{
    if (TransparentFogStatsCounted())
        CountM2BatchFog(args);
    if (!g_transparentFog.armed)
        return;
    ApplyFogOfBatch(batch, args);
    ++g_transparentFogStats.batchesRewritten;
}

void OnM2UnfoggedBatch(const void* batch, int& fogOn)
{
    if (TransparentFogStatsCounted())
        ++g_transparentFogStats.unfoggedBatches;
    if (!g_transparentFog.armed || !g_transparentFog.fit.fogs)
        return;
    uint16_t blendMode = 0;
    uint32_t colour = 0;
    if (!engine::ReadM2BatchBlendMode(batch, blendMode) || !UnfoggedBatchFogColour(blendMode, colour))
        return;
    M2BatchFogArgs args = {0.0f, 0.0f, kLinearStockFogExponent, &colour};
    ApplyFogOfBatch(batch, args);
    reinterpret_cast<M2FogSetterFn>(g_m2BatchFogTarget)(args.start, args.end, args.exponent, args.colour);
    fogOn = 1;
    ++g_transparentFogStats.unfoggedBatchesFogged;
}

int TransparentFogGuardFilter(unsigned code, const char* where)
{
    VF_LOG_ERROR("exception 0x%08X in %s; transparent fog disabled for this session, the fog is drawn after the world",
                 code, where);
    return EXCEPTION_EXECUTE_HANDLER;
}

void FailTransparentFog()
{
    g_transparentFogFailed = true;
    DisarmTransparentFog();
}

void OnOpaqueDone()
{
    FogDevice* device = g_worldClient->device();
    if (!device)
        return;
    g_worldClient->captureOpaqueState(RealDevice(device));
}

void DrawFogBeforeWorldText()
{
    if (g_failed || !g_transparentFog.inWorld || g_transparentFog.composited || g_transparentFog.drawnBeforeWorldText)
        return;
    ForeverLookBeforeEarlyFog();
    g_transparentFog.drawnBeforeWorldText = RenderCurrentWorldFog(g_worldClient->device());
}

void OnWorldDone()
{
    if (!g_failed && g_transparentFog.composited)
        RenderGodRaysOverTheWorld(g_worldClient->device());
    else if (!g_failed && !g_transparentFog.drawnBeforeWorldText)
        RenderCurrentWorldFog(g_worldClient->device());
    DisarmTransparentFog();
    g_worldClient->endWorld();
}

int GuardFilter(unsigned code, const char* where)
{
    VF_LOG_ERROR("exception 0x%08X in %s; fog disabled for this session", code, where);
    return EXCEPTION_EXECUTE_HANDLER;
}

void RecordWaterSkip(const char* reason)
{
    g_waterStatus = {false, reason};
    const StatusLogLine line = g_waterLog.Skip(reason);
    if (line.write)
        LogWrite(line.level, "water skipped: %s", reason);
}

void RecordWaterIdle(const char* state)
{
    g_waterStatus = {false, state};
    const StatusLogLine line = g_waterLog.Idle(state);
    if (line.write)
        LogWrite(line.level, "water idle: %s%s", state,
                 line.level == LogLevel::Info ? " (repeats are logged at LogLevel 2)" : "");
}

unsigned WaterClassBit(WaterClass waterClass)
{
    return 1u << static_cast<unsigned>(waterClass);
}

const char* DrawnWaterClassesText(unsigned classMask, bool flatWaves)
{
    const unsigned key = classMask | (flatWaves ? kFlatWavesBit : 0u);
    if (key == g_drawnWaterClassesTextMask)
        return g_drawnWaterClassesText;
    g_drawnWaterClassesTextMask = key;
    g_drawnWaterClassesText[0] = 0;
    for (WaterClass waterClass : {WaterClass::Lake, WaterClass::River, WaterClass::Ocean, WaterClass::Interior})
    {
        if (!(classMask & WaterClassBit(waterClass)))
            continue;
        const size_t used = std::strlen(g_drawnWaterClassesText);
        std::snprintf(g_drawnWaterClassesText + used, sizeof(g_drawnWaterClassesText) - used, "%s%s",
                      used ? ", " : "", WaterClassLabel(waterClass));
    }
    if (flatWaves)
    {
        const size_t used = std::strlen(g_drawnWaterClassesText);
        std::snprintf(g_drawnWaterClassesText + used, sizeof(g_drawnWaterClassesText) - used, "; flat waves");
    }
    return g_drawnWaterClassesText;
}

void RecordWaterDrawn(unsigned classMask, bool flatWaves)
{
    g_waterStatus = {true, DrawnWaterClassesText(classMask, flatWaves)};
    g_waterLog.Drawn();
}

enum class WaterArming
{
    Armed,
    Idle,
    Failed,
};

WaterArming ArmWaterPass(FogDevice* device, const Config& cfg, const char** reason)
{
    FrameInputs in = {};
    if (!g_waterClient->frameInputs(in))
    {
        *reason = "invalid frame inputs";
        return WaterArming::Failed;
    }
    if (in.inLiquid)
    {
        *reason = "camera under water";
        return WaterArming::Idle;
    }
    WaterInputs water = {};
    if (!g_waterClient->waterInputs(water))
    {
        *reason = "the client's water colours are unavailable";
        return WaterArming::Failed;
    }
    water.contacts = {};
    if (cfg.waterRipples > 0.0f)
        g_waterClient->contacts(in, water.contacts);
    const char* skip = "";
    if (BeginWaterPass(device, in, water, cfg, &skip))
        return WaterArming::Armed;
    *reason = skip && *skip ? skip : "the water pass could not start";
    return WaterArming::Failed;
}

void StartWaterCount(FogDevice* device)
{
    g_waterCountDevice = device;
    BeginWaterCount(device);
}

void FinishWaterCount(bool counted)
{
    FogDevice* device = g_waterCountDevice;
    g_waterCountDevice = nullptr;
    EndWaterCount(device, counted);
}

void OnWaterPassBegin(const void* liquidRenderer)
{
    FinishWaterCount(false);
    g_waterPassRanThisFrame = true;
    g_waterPassDevice = nullptr;
    g_waterClassesThisPass = 0;
    const Config& cfg = GlobalConfig().Get();
    if (g_waterFailed || !cfg.water)
        return;
    if (g_failed)
    {
        RecordWaterSkip("the fog stopped after an exception");
        return;
    }
    if (!engine::TransparentLiquidsQueued(liquidRenderer))
    {
        ForgetWaterVisibility(g_waterClient->device());
        RecordWaterIdle("no water in view");
        return;
    }
    FogDevice* device = g_waterClient->device();
    if (!device)
    {
        RecordWaterSkip("no fog device");
        return;
    }
    g_waterResourcesDevice = device;
    if (WaterHidden(device))
    {
        RecordWaterIdle("water hidden behind the scene");
        StartWaterCount(device);
        return;
    }
    const char* reason = "the water pass could not start";
    g_waterPassDevice = device;
    const WaterArming arming = ArmWaterPass(device, cfg, &reason);
    StartWaterCount(device);
    if (arming == WaterArming::Armed)
        return;
    g_waterPassDevice = nullptr;
    if (arming == WaterArming::Idle)
        RecordWaterIdle(reason);
    else
        RecordWaterSkip(reason);
}

void OnWaterPassEnd()
{
    FinishWaterCount(true);
    if (!g_waterPassDevice)
        return;
    const WaterPassEnd end = EndWaterPass(g_waterPassDevice);
    g_waterPassDevice = nullptr;
    g_waterShadedThisFrame = g_waterShadedThisFrame || end.shaded;
    if (end.shaded)
    {
        g_waterRipplesAvailable = end.ripplesAvailable;
        RecordWaterDrawn(end.shadedClasses, end.flatWaves);
    }
    else if (!g_waterClassesThisPass)
        RecordWaterIdle("no water in view");
    else
        RecordWaterSkip(end.skipReason && *end.skipReason ? end.skipReason : "the water pass shaded nothing");
}

void TagWaterDrawUnsafe(const void* liquidSettings)
{
    const WaterClass waterClass = g_waterClient->classify(liquidSettings);
    TagWaterDraw(g_waterPassDevice, waterClass);
    if (waterClass != WaterClass::None)
        g_waterClassesThisPass |= WaterClassBit(waterClass);
}

void AbortArmedWaterPass()
{
    FogDevice* device = g_waterPassDevice;
    g_waterPassDevice = nullptr;
    if (device)
        AbortWaterPass(device);
}

void ReleaseWaterWhenOff()
{
    if (!g_waterResourcesDevice || (!g_waterFailed && GlobalConfig().Get().water))
        return;
    FogDevice* device = g_waterResourcesDevice;
    g_waterResourcesDevice = nullptr;
    if (device == g_waterClient->device())
        ReleaseWaterResources(device);
}

bool RingsReplaceClientSprites(const Config& cfg)
{
    return !g_waterFailed && cfg.water && cfg.waterRipples > 0.0f && !cfg.waterClientSplashes &&
           g_waterRipplesAvailable && g_waterClient->contactsSupported();
}

void UpdateClientRippleSprites()
{
    const bool allowed = RingsReplaceClientSprites(GlobalConfig().Get());
    GlobalClientRippleSprites().Update(allowed, g_waterShadedThisFrame, WaterClockSeconds());
    g_waterShadedThisFrame = false;
}

void EndWaterFrame()
{
    if (!g_waterHooksInstalled)
        return;
    FinishWaterCount(false);
    if (g_waterPassDevice)
    {
        AbortArmedWaterPass();
        RecordWaterSkip("the water pass did not finish");
    }
    else if (!g_waterPassRanThisFrame)
        RecordWaterIdle("no liquid pass in this frame");
    g_waterPassRanThisFrame = false;
    UpdateClientRippleSprites();
    ReleaseWaterWhenOff();
}

int WaterGuardFilter(unsigned code, const char* where)
{
    if (!g_waterFaultLogged)
        VF_LOG_ERROR("exception 0x%08X in %s; water disabled for this session, the fog continues", code, where);
    g_waterFaultLogged = true;
    return EXCEPTION_EXECUTE_HANDLER;
}

void FailWater()
{
    g_waterFailed = true;
    GlobalClientRippleSprites().Restore();
    __try
    {
        AbortArmedWaterPass();
    }
    __except (WaterGuardFilter(GetExceptionCode(), "water pass abort"))
    {
        g_waterPassDevice = nullptr;
    }
}

bool TagArmedWaterDraw(const void* liquidSettings)
{
    if (!g_waterPassDevice)
        return false;
    __try
    {
        TagWaterDrawUnsafe(liquidSettings);
        return true;
    }
    __except (WaterGuardFilter(GetExceptionCode(), "water draw classification"))
    {
        FailWater();
        return false;
    }
}

void UntagArmedWaterDraw()
{
    if (!g_waterPassDevice)
        return;
    __try
    {
        UntagWaterDraw(g_waterPassDevice);
    }
    __except (WaterGuardFilter(GetExceptionCode(), "water draw untag"))
    {
        FailWater();
    }
}

void EndWaterFrameGuarded()
{
    __try
    {
        EndWaterFrame();
    }
    __except (WaterGuardFilter(GetExceptionCode(), "water frame end"))
    {
        FailWater();
    }
}

bool PatchCallSite(uintptr_t site, uintptr_t expectedTarget, const void* thunk)
{
    auto* bytes = reinterpret_cast<unsigned char*>(site);
    int32_t rel;
    std::memcpy(&rel, bytes + 1, sizeof(rel));
    if (bytes[0] != kCallRel32Opcode || site + kCallRel32Size + rel != expectedTarget)
    {
        VF_LOG_ERROR("call site 0x%08X does not match (E8 -> 0x%08X expected); hooks not installed",
                     static_cast<unsigned>(site), static_cast<unsigned>(expectedTarget));
        return false;
    }
    int32_t newRel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(thunk) - (site + kCallRel32Size));
    DWORD old;
    if (!VirtualProtect(bytes + 1, sizeof(newRel), PAGE_EXECUTE_READWRITE, &old))
        return false;
    std::memcpy(bytes + 1, &newRel, sizeof(newRel));
    VirtualProtect(bytes + 1, sizeof(newRel), old, &old);
    FlushInstructionCache(GetCurrentProcess(), bytes, kCallRel32Size);
    return true;
}

bool SiteMatches(uintptr_t site, uintptr_t expectedTarget)
{
    auto* bytes = reinterpret_cast<const unsigned char*>(site);
    int32_t rel;
    std::memcpy(&rel, bytes + 1, sizeof(rel));
    return bytes[0] == kCallRel32Opcode && site + kCallRel32Size + rel == expectedTarget;
}

float g_loggedFarClip = -1.0f;
int g_loggedFarClipMap = -1;

float ClientFarClipClamp(float farClipSetting, int mapId)
{
    return reinterpret_cast<engine::FarClipClampFn>(engine::kFarClipClamp)(farClipSetting, mapId);
}

bool IsContinentCappedByExtensionsDll(int mapId)
{
    return mapId == kEasternKingdomsMap || mapId == kKalimdorMap || mapId == kOutlandMap || mapId == kNorthrendMap;
}

const Config& ReloadedConfig()
{
    ReloadConfigAfterInterval();
    return GlobalConfig().Get();
}

float LiftedFarClipClamp(float farClipSetting, int mapId)
{
    float result = ClientFarClipClamp(farClipSetting, mapId);
    const float farClipMax = ReloadedConfig().farClipMax;
    if (farClipMax > 0.0f && IsContinentCappedByExtensionsDll(mapId) && std::isfinite(farClipSetting))
        result = std::max(result,
                          std::clamp(farClipSetting, kEngineFarClipMin, std::min(farClipMax, kEngineFarClipMax)));
    if (result != g_loggedFarClip || mapId != g_loggedFarClipMap)
    {
        g_loggedFarClip = result;
        g_loggedFarClipMap = mapId;
        VF_LOG_INFO("far clip: map %d, farclip setting %.1f -> %.2f", mapId, farClipSetting, result);
    }
    return result;
}
}

extern "C" float __cdecl vf_far_clip_clamp(float farClipSetting, int mapId)
{
    __try
    {
        return LiftedFarClipClamp(farClipSetting, mapId);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return ClientFarClipClamp(farClipSetting, mapId);
    }
}

extern "C" void __cdecl vf_on_frame_begin()
{
    __try
    {
        OnFrameBegin();
    }
    __except (GuardFilter(GetExceptionCode(), "frame begin hook"))
    {
        g_failed = true;
    }
}

extern "C" void __cdecl vf_on_frame_end()
{
    EndWaterFrameGuarded();
    __try
    {
        OnFrameEnd();
    }
    __except (GuardFilter(GetExceptionCode(), "frame end hook"))
    {
        g_failed = true;
    }
    ForeverLookAtFrameEnd();
    ImageQualityAtFrameEnd(g_worldClient->device);
}

extern "C" void __cdecl vf_on_water_pass_begin(const void* liquidRenderer)
{
    __try
    {
        OnWaterPassBegin(liquidRenderer);
    }
    __except (WaterGuardFilter(GetExceptionCode(), "water pass begin hook"))
    {
        FailWater();
    }
    if (Seam(g_waterPassBeginReusesArgumentSlot, false))
        *static_cast<const void* volatile*>(&liquidRenderer) = nullptr;
}

extern "C" void __cdecl vf_on_water_pass_end()
{
    __try
    {
        OnWaterPassEnd();
    }
    __except (WaterGuardFilter(GetExceptionCode(), "water pass end hook"))
    {
        FailWater();
    }
}

extern "C" void __cdecl vf_on_single_particle_render(uintptr_t emitter, uintptr_t sceneRender)
{
    engine::ObserveSingleParticleRender(GlobalSpellLights(), emitter, sceneRender, g_worldSceneSlot);
}

extern "C" void __cdecl vf_on_batched_particle_render(uintptr_t emitter, uintptr_t callerFrame)
{
    engine::ObserveBatchedParticleRender(GlobalSpellLights(), emitter, callerFrame, g_worldSceneSlot);
}

extern "C" void __cdecl vf_on_mesh_batch_drawn(uintptr_t sceneRender)
{
    engine::ObserveMeshBatchDraw(GlobalSpellLights(), sceneRender, g_worldSceneSlot);
}

extern "C" void __cdecl vf_on_model_animate(void* instance)
{
    if (g_treeWindFailed)
        return;
    const int64_t begin = CpuSpanBegin();
    __try
    {
        float camera[3];
        if (Seam<const float*>(g_testTreeWindCamera, nullptr))
            std::memcpy(camera, g_testTreeWindCamera, sizeof(camera));
        else
            engine::ReadCameraPosition(camera);
        GlobalTreeWind().Sway(instance, camera, GetTickCount());
        CpuSpanEnd(CpuSpan::TreeSway, begin);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        g_treeWindFailed = true;
        VF_LOG_ERROR("exception 0x%08X in the tree wind hook; trees and bushes stop swaying for this session",
                     static_cast<unsigned>(GetExceptionCode()));
    }
}

void GatherGrassInputs(GrassInputs& in, NearbyUnitFrame& units)
{
    engine::ReadCameraPosition(in.camera);
    in.havePlayer = engine::ReadActivePlayerPosition(in.player);
    const float* subject = in.havePlayer ? in.player : in.camera;
    engine::ReadWindPlace(subject, in.place);
    if (GlobalGrassWind().Settings().parting && engine::CaptureNearbyUnits(subject, kGrassActorRange, units))
        in.units = &units;
}

void LogGrassStatus(const GrassInputs& in, DWORD now)
{
    if (g_grassLastStatus && now - g_grassLastStatus < kGrassStatusIntervalMs)
        return;
    if (!g_grassLastStatus)
    {
        g_grassLastStatus = now ? now : 1;
        g_grassLastStatus -= kGrassStatusIntervalMs - kGrassStatusFirstMs;
        return;
    }
    g_grassLastStatus = now ? now : 1;
    const float* subject = in.havePlayer ? in.player : in.camera;
    const wind::WindModel& model = wind::GlobalWindModel();
    const wind::Sample here = model.At(subject);
    const GrassWindSettings& settings = GlobalGrassWind().Settings();
    VF_LOG_INFO("grass wind: map %d, area %u of %d in the chain, weather %.2f, steady wind %.2f toward %.0f deg, at "
                "the player strength %.2f with gust %.2f, amplitude %.2f yd, %u units, %u chunk uploads since the "
                "last line, %u of them with extra plants (density %.1f within %.0f yd)",
                in.place.mapId, in.place.areaCount ? in.place.areaChain[0] : 0u, in.place.areaCount,
                in.place.weather, model.Steady(), model.Bearing(), here.strength, here.gust, settings.amplitude,
                in.units ? in.units->count : 0u, g_grassChunkUploads - g_grassChunkUploadsLogged,
                g_grassCopiedChunks - g_grassCopiedChunksLogged, g_grassDensity.multiplier, g_grassDensity.radius);
    g_grassChunkUploadsLogged = g_grassChunkUploads;
    g_grassCopiedChunksLogged = g_grassCopiedChunks;
}

void UploadGrassConstants(unsigned first, const float* data, unsigned count)
{
    g_grassConstantsDirty = true;
    const GrassUploadFn upload = Seam<GrassUploadFn>(g_testGrassUpload, nullptr);
    if (upload)
    {
        upload(first, data, count);
        return;
    }
    if (IDirect3DDevice9* device = RealDevice(GameFogDevice()))
        device->SetVertexShaderConstantF(first, data, count);
}

void UploadGrassFrame()
{
    UploadGrassConstants(engine::kGrassGridFirstRegister, &g_grassFrame.upload[0][0],
                         static_cast<unsigned>(kGrassUploadRegisters));
}

void UploadGrassDoodadTable(const void* slot)
{
    float table[kGrassDoodadEntries][4];
    const GrassDoodads& doodads = GlobalGrassDoodads();
    doodads.BuildTable(GlobalGrassWind().Settings().modelBend ? doodads.SlotDoodads(slot) : nullptr, table);
    UploadGrassConstants(kGrassDoodadFirstRegister, &table[0][0], kGrassDoodadEntries);
}

void ResetGrassCopyOffset()
{
    if (!g_grassCopyOffsetDirty)
        return;
    const float none[kGrassCopyRegisterCount][4] = {};
    UploadGrassConstants(kGrassCopyRegister, &none[0][0], kGrassCopyRegisterCount);
    g_grassCopyOffsetDirty = false;
}

void LearnGrassDoodads(const GrassSlotDoodads& slot)
{
    const GrassBandsFn read = kTestSeams ? g_testGrassBands : &engine::ReadGrassDoodadBands;
    if (!read)
        return;
    for (unsigned k = 0; k < slot.count; ++k)
    {
        const uint32_t id = slot.ids[k];
        ModelBands bands = {};
        if (GlobalGrassDoodads().Analyzed(id) || !read(id, bands))
            continue;
        GlobalGrassDoodads().Learn(id, bands);
        const GrassDoodadInfo* info = GlobalGrassDoodads().Info(id);
        VF_LOG_INFO("grass doodad %u: height %.2f, root v %.3f, tip v %.3f%s%s", id, bands.height, bands.rootV,
                    bands.tipV, !bands.usable ? ", unreadable, bends by its texture coordinate" : "",
                    info && info->flat ? ", flat, stays still" : "");
    }
}

extern "C" void __cdecl vf_on_grass_constants()
{
    if (g_grassWindFailed)
        return;
    const int64_t begin = CpuSpanBegin();
    __try
    {
        GrassInputs in = {};
        NearbyUnitFrame units;
        const GrassInputs* testInputs = Seam<const GrassInputs*>(g_testGrassInputs, nullptr);
        if (testInputs)
            in = *testInputs;
        else
            GatherGrassInputs(in, units);
        const DWORD now = GetTickCount();
        in.dt = g_grassLastTick ? static_cast<float>(now - g_grassLastTick) * 0.001f : -1.0f;
        g_grassLastTick = now ? now : 1;
        GlobalGrassWind().Build(in, wind::GlobalWindModel(), g_grassFrame);
        g_grassFrameReady = true;
        LogGrassStatus(in, now);
        float* destination = Seam<float*>(g_grassConstantsDestination, nullptr)
                                 ? g_grassConstantsDestination
                                 : reinterpret_cast<float*>(engine::kDetailDoodadShaderConstants) +
                                       engine::kDetailDoodadFirstFreeRegister * 4;
        std::memcpy(destination, g_grassFrame.registers, sizeof(g_grassFrame.registers));
        CpuSpanEnd(CpuSpan::GrassConstants, begin);
        if (++g_grassConstantFrames == 1)
            VF_LOG_INFO("grass wind: constants written to the first grass draw (%u shaders rewritten, %u failed)",
                        GlobalGrassWind().Shaders().Injected(), GlobalGrassWind().Shaders().Failed());
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        g_grassWindFailed = true;
        VF_LOG_ERROR("exception 0x%08X in the grass wind hook; the grass stops moving for this session",
                     static_cast<unsigned>(GetExceptionCode()));
    }
}

extern "C" void __cdecl vf_on_grass_setup(const float* world, int shaderIndex)
{
    g_grassChunkCopies = 0;
    if (g_grassWindFailed || !g_grassFrameReady || shaderIndex != 0)
        return;
    const int64_t begin = CpuSpanBegin();
    __try
    {
        UploadGrassFrame();
        ResetGrassCopyOffset();
        if (!g_grassDoodadHooksInstalled)
            UploadGrassDoodadTable(nullptr);
        else if (world)
        {
            g_grassChunkCopies = GrassExtraCopies(g_grassDensity, GrassChunkDistance(world));
            g_grassCopiedChunks += g_grassChunkCopies ? 1u : 0u;
        }
        CpuSpanEnd(CpuSpan::GrassChunkSetup, begin);
        if (++g_grassChunkUploads == 1)
            VF_LOG_INFO("grass wind: the wind grid and the nearby units reached the first grass chunk");
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        g_grassWindFailed = true;
        VF_LOG_ERROR("exception 0x%08X in the grass chunk upload; the grass stops moving for this session",
                     static_cast<unsigned>(GetExceptionCode()));
    }
}

extern "C" void __cdecl vf_on_grass_fill_before(void* slot)
{
    g_grassFillSlot = 0;
    g_grassFillTagged = false;
    if (g_grassWindFailed)
        return;
    if (!GlobalGrassWind().Settings().modelBend)
    {
        GlobalGrassDoodads().ForgetSlot(slot);
        return;
    }
    g_grassFillSlot = reinterpret_cast<uintptr_t>(slot);
    const GrassShaderRewriter& shaders = GlobalGrassWind().Shaders();
    const bool randomise = shaders.Injected() > 0 && shaders.Failed() == 0;
    g_grassFillTagged = engine::TagGrassSlot(g_grassFillSlot, g_grassFillTagging, randomise);
}

extern "C" void __cdecl vf_on_grass_fill_after()
{
    if (!g_grassFillSlot)
        return;
    const uintptr_t slot = g_grassFillSlot;
    g_grassFillSlot = 0;
    engine::UntagGrassSlot(slot, g_grassFillTagging);
    const void* key = reinterpret_cast<const void*>(slot);
    if (!g_grassFillTagged)
    {
        GlobalGrassDoodads().ForgetSlot(key);
        return;
    }
    __try
    {
        LearnGrassDoodads(g_grassFillTagging.doodads);
        GlobalGrassDoodads().RecordSlot(key, g_grassFillTagging.doodads);
        UploadGrassDoodadTable(key);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        g_grassWindFailed = true;
        VF_LOG_ERROR("exception 0x%08X in the grass doodad hook; the grass stops moving for this session",
                     static_cast<unsigned>(GetExceptionCode()));
    }
}

int64_t g_grassDrawMark = 0;
bool g_grassMarkIsOriginalDraw = false;

void OpenGrassDraw(bool original)
{
    g_grassDrawMark = CpuSpanBegin();
    g_grassMarkIsOriginalDraw = original;
}

void CloseGrassDraw()
{
    CpuSpanEnd(g_grassMarkIsOriginalDraw ? CpuSpan::GrassOriginalDraw : CpuSpan::GrassCopyDraws, g_grassDrawMark);
    g_grassDrawMark = 0;
}

extern "C" int __cdecl vf_on_grass_draw(void* slot)
{
    g_grassDrawMark = 0;
    if (g_grassWindFailed)
        return 0;
    const int64_t begin = CpuSpanBegin();
    __try
    {
        UploadGrassDoodadTable(slot);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        g_grassWindFailed = true;
        VF_LOG_ERROR("exception 0x%08X in the grass draw hook; the grass stops moving for this session",
                     static_cast<unsigned>(GetExceptionCode()));
        return 0;
    }
    CpuSpanEnd(CpuSpan::GrassHooks, begin);
    OpenGrassDraw(true);
    return static_cast<int>(g_grassChunkCopies);
}

extern "C" void __cdecl vf_on_grass_copy(int copy)
{
    CloseGrassDraw();
    const int64_t begin = CpuSpanBegin();
    __try
    {
        const GrassCopyOffset offset = GrassCopyOffsetFor(g_grassDensity, static_cast<unsigned>(copy));
        const GrassCopyWindow window = GrassCopyWindowFor(g_grassDensity, static_cast<unsigned>(copy));
        const float registers[kGrassCopyRegisterCount][4] = {
            {offset.x, offset.y, window.outerDistance, window.width},
            {window.inverseShare, window.inverseFade, 0.0f, 1.0f}};
        UploadGrassConstants(kGrassCopyRegister, &registers[0][0], kGrassCopyRegisterCount);
        g_grassCopyOffsetDirty = true;
        CpuSpanEnd(CpuSpan::GrassHooks, begin);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        g_grassWindFailed = true;
        VF_LOG_ERROR("exception 0x%08X in the grass copy hook; the grass stops moving for this session",
                     static_cast<unsigned>(GetExceptionCode()));
    }
    OpenGrassDraw(false);
}

extern "C" void __cdecl vf_on_grass_copies_end()
{
    CloseGrassDraw();
    const int64_t begin = CpuSpanBegin();
    __try
    {
        ResetGrassCopyOffset();
        CpuSpanEnd(CpuSpan::GrassHooks, begin);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        g_grassWindFailed = true;
        VF_LOG_ERROR("exception 0x%08X in the grass copy end hook; the grass stops moving for this session",
                     static_cast<unsigned>(GetExceptionCode()));
    }
}

extern "C" void __cdecl vf_on_grass_pass_end()
{
    if (!g_grassConstantsDirty)
        return;
    g_grassConstantsDirty = false;
    __try
    {
        ResetGrassCopyOffset();
        float restored[kGrassUploadedCount][4];
        const GrassShadowFn read = kTestSeams ? g_testGrassShadow : &engine::ReadVertexShadowConstants;
        if (read && read(engine::kGrassGridFirstRegister, kGrassUploadedCount, &restored[0][0]))
            UploadGrassConstants(engine::kGrassGridFirstRegister, &restored[0][0], kGrassUploadedCount);
        g_grassConstantsDirty = false;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        g_grassWindFailed = true;
        VF_LOG_ERROR("exception 0x%08X in the grass pass end hook; the grass stops moving for this session",
                     static_cast<unsigned>(GetExceptionCode()));
    }
}

extern "C" void __cdecl vf_on_liquid_begin()
{
    __try
    {
        OnLiquidSurfaceBegin();
    }
    __except (GuardFilter(GetExceptionCode(), "liquid begin hook"))
    {
        g_failed = true;
    }
}

extern "C" void __cdecl vf_on_liquid_end()
{
    __try
    {
        OnLiquidSurfaceEnd();
    }
    __except (GuardFilter(GetExceptionCode(), "liquid end hook"))
    {
        g_failed = true;
    }
}

extern "C" void __cdecl vf_on_transparents_begin()
{
    EarlyCompositePlan plan = {};
    bool ready = false;
    __try
    {
        ready = PrepareEarlyComposite(plan);
    }
    __except (GuardFilter(GetExceptionCode(), "transparent fog hook"))
    {
        g_failed = true;
        DisarmTransparentFog();
    }
    if (!ready)
        return;
    DrawGlareBeforeTheFog();
    __try
    {
        RenderEarlyComposite(plan);
    }
    __except (GuardFilter(GetExceptionCode(), "transparent fog hook"))
    {
        g_failed = true;
        DisarmTransparentFog();
    }
}

extern "C" void __cdecl vf_on_m2_batch_fog(const void* batch, M2BatchFogArgs* args)
{
    __try
    {
        OnM2BatchFog(batch, *args);
    }
    __except (TransparentFogGuardFilter(GetExceptionCode(), "M2 batch fog hook"))
    {
        FailTransparentFog();
    }
}

extern "C" void __cdecl vf_on_m2_unfogged_batch(const void* batch, int* fogOn)
{
    __try
    {
        OnM2UnfoggedBatch(batch, *fogOn);
    }
    __except (TransparentFogGuardFilter(GetExceptionCode(), "unfogged M2 batch hook"))
    {
        FailTransparentFog();
    }
}

extern "C" void __cdecl vf_on_opaque_done()
{
    __try
    {
        OnOpaqueDone();
    }
    __except (GuardFilter(GetExceptionCode(), "opaque hook"))
    {
        g_failed = true;
    }
}

extern "C" void __cdecl vf_on_world_done()
{
    ForeverLookAtWorldDone();
    ImageQualityAtWorldDone();
    __try
    {
        OnWorldDone();
    }
    __except (GuardFilter(GetExceptionCode(), "world hook"))
    {
        g_failed = true;
    }
}

__declspec(naked) static void WorldRenderThunk()
{
    __asm {
        push ecx
        call vf_on_frame_begin
        pop ecx
        call dword ptr [g_worldRenderTarget]
        pushad
        call vf_on_frame_end
        popad
        ret
    }
}

__declspec(naked) static void OpaqueM2PassThunk()
{
    __asm {
        push dword ptr [esp + 4]
        call dword ptr [g_opaqueM2PassTarget]
        pushad
        call vf_on_opaque_done
        popad
        ret 4
    }
}

__declspec(naked) static void LiquidSurfaceThunk()
{
    __asm {
        pushad
        call vf_on_liquid_begin
        popad
        call dword ptr [g_liquidSurfaceTarget]
        pushad
        call vf_on_liquid_end
        call vf_on_transparents_begin
        popad
        ret
    }
}

__declspec(naked) static void M2BatchFogThunk()
{
    __asm {
        cmp dword ptr [g_m2BatchFogObserved], 0
        je forward
        pushad
        lea eax, [esp + 0x24]
        push eax
        push dword ptr [esp + 0x8]
        call vf_on_m2_batch_fog
        add esp, 8
        popad
    forward:
        jmp dword ptr [g_m2BatchFogTarget]
    }
}

__declspec(naked) static void M2UnfoggedBatchThunk()
{
    __asm {
        cmp dword ptr [g_m2BatchFogObserved], 0
        je forward
        pushad
        lea eax, [esp + 0x24]
        push eax
        push dword ptr [esp + 0x8]
        call vf_on_m2_unfogged_batch
        add esp, 8
        popad
    forward:
        jmp dword ptr [g_m2FogUploadTarget]
    }
}

void CallGlarePassUnlessDrawn()
{
    if (g_transparentFog.glareDrawn)
    {
        ++g_transparentFogStats.glareCallsSkipped;
        return;
    }
    ++g_transparentFogStats.glareCallsPassed;
    reinterpret_cast<void(__cdecl*)()>(g_glarePassTarget)();
}

static void __cdecl GlarePassThunk()
{
    CallGlarePassUnlessDrawn();
    g_transparentFog.glareReturned = true;
    __try
    {
        DrawFogBeforeWorldText();
    }
    __except (GuardFilter(GetExceptionCode(), "fog after the glare"))
    {
        g_failed = true;
    }
}

const void* RetargetM2BatchFogThunk(uintptr_t target)
{
    g_m2BatchFogTarget = target;
    return reinterpret_cast<const void*>(&M2BatchFogThunk);
}

const void* RetargetM2UnfoggedBatchThunk(uintptr_t target)
{
    g_m2FogUploadTarget = target;
    return reinterpret_cast<const void*>(&M2UnfoggedBatchThunk);
}

const void* RetargetGlarePassThunk(uintptr_t target)
{
    g_glarePassTarget = target;
    return reinterpret_cast<const void*>(&GlarePassThunk);
}

__declspec(naked) static void SingleParticleRenderThunk()
{
    __asm {
        push ecx
        push dword ptr [esp + 0x10]
        push dword ptr [esp + 0x10]
        push dword ptr [esp + 0x10]
        call dword ptr [g_particleRenderTarget]
        pop ecx
        cmp dword ptr [g_spellLightsObserved], 0
        je rendered
        pushad
        push esi
        push ecx
        call vf_on_single_particle_render
        add esp, 8
        popad
    rendered:
        ret 0xC
    }
}

__declspec(naked) static void BatchedParticleRenderThunk()
{
    __asm {
        push ecx
        push dword ptr [esp + 0x10]
        push dword ptr [esp + 0x10]
        push dword ptr [esp + 0x10]
        call dword ptr [g_particleRenderTarget]
        pop ecx
        cmp dword ptr [g_spellLightsObserved], 0
        je rendered
        pushad
        push ebp
        push ecx
        call vf_on_batched_particle_render
        add esp, 8
        popad
    rendered:
        ret 0xC
    }
}

__declspec(naked) static void MeshBatchDrawThunk()
{
    __asm {
        push ecx
        call dword ptr [g_meshBatchDrawTarget]
        pop ecx
        cmp dword ptr [g_spellLightsObserved], 0
        je drawn
        pushad
        push ecx
        call vf_on_mesh_batch_drawn
        add esp, 4
        popad
    drawn:
        ret
    }
}

__declspec(naked) static void GrassConstantsThunk()
{
    __asm {
        call dword ptr [g_grassConstantsTarget]
        pushad
        call vf_on_grass_constants
        popad
        ret
    }
}

__declspec(naked) static void GrassSetupThunk()
{
    __asm {
        push dword ptr [esp + 8]
        push dword ptr [esp + 8]
        call dword ptr [g_grassSetupTarget]
        add esp, 8
        pushad
        push dword ptr [esp + 0x28]
        push dword ptr [esp + 0x28]
        call vf_on_grass_setup
        add esp, 8
        popad
        ret
    }
}

__declspec(naked) static void GrassFillThunk()
{
    __asm {
        push ecx
        push ecx
        call vf_on_grass_fill_before
        add esp, 4
        pop ecx
        call dword ptr [g_grassFillTarget]
        pushad
        call vf_on_grass_fill_after
        popad
        ret
    }
}

__declspec(naked) static void GrassDrawThunk()
{
    __asm {
        push esi
        push edi
        mov esi, ecx
        push ecx
        call vf_on_grass_draw
        add esp, 4
        mov edi, eax
        mov ecx, esi
        call dword ptr [g_grassDrawTarget]
        test edi, edi
        jz finished
    more:
        push edi
        call vf_on_grass_copy
        add esp, 4
        mov ecx, esi
        call dword ptr [g_grassDrawTarget]
        dec edi
        jnz more
        call vf_on_grass_copies_end
    finished:
        pop edi
        pop esi
        ret
    }
}

__declspec(naked) static void GrassPassEndThunk()
{
    __asm {
        pushad
        call vf_on_grass_pass_end
        popad
        jmp dword ptr [g_grassPassEndTarget]
    }
}

extern "C" void __cdecl vf_on_decal_build_begin(uintptr_t batch)
{
    if (g_snowFailed || !(GlobalSnowFrame().vertex.registers[2][1] > 0.0f) ||
        !GlobalSnowShaders().VertexInjected())
        return;
    if (engine::LiftDecalBatch(batch, &DecalSnowLift))
        ++g_decalBatchesLifted;
}

extern "C" void __cdecl vf_on_decal_build_end()
{
    engine::RestoreDecalBatch();
}

__declspec(naked) static void DecalNormalBuildThunk()
{
    __asm {
        pushad
        push esi
        call vf_on_decal_build_begin
        add esp, 4
        popad
        push dword ptr [esp + 8]
        push dword ptr [esp + 8]
        call dword ptr [g_decalNormalBuildTarget]
        add esp, 8
        pushad
        call vf_on_decal_build_end
        popad
        ret
    }
}

__declspec(naked) static void DecalColourBuildThunk()
{
    __asm {
        pushad
        push eax
        call vf_on_decal_build_begin
        add esp, 4
        popad
        push dword ptr [esp + 12]
        push dword ptr [esp + 12]
        push dword ptr [esp + 12]
        call dword ptr [g_decalColourBuildTarget]
        add esp, 12
        pushad
        call vf_on_decal_build_end
        popad
        ret
    }
}

const void* RetargetGrassDoodadThunks(uintptr_t fillTarget, uintptr_t drawTarget, uintptr_t passEndTarget,
                                      GrassBandsFn bands, GrassShadowFn shadow, bool modelBend,
                                      const void*& drawThunk, const void*& passEndThunk)
{
    g_grassFillTarget = fillTarget;
    g_grassDrawTarget = drawTarget;
    g_grassPassEndTarget = passEndTarget;
    g_testGrassBands = bands;
    g_testGrassShadow = shadow;
    g_grassFillSlot = 0;
    g_grassFillTagged = false;
    g_grassConstantsDirty = false;
    g_grassDoodadHooksInstalled = true;
    g_grassWindFailed = false;
    GlobalGrassDoodads().Clear();
    GrassWindSettings settings = GrassWindSettingsFrom(GlobalConfig().Get());
    settings.modelBend = modelBend;
    GlobalGrassWind().Configure(settings);
    drawThunk = reinterpret_cast<const void*>(&GrassDrawThunk);
    passEndThunk = reinterpret_cast<const void*>(&GrassPassEndThunk);
    return reinterpret_cast<const void*>(&GrassFillThunk);
}

void SetGrassDensityForTest(float multiplier, float radius, float spread)
{
    g_grassDensity = {multiplier, radius, spread};
}

const void* RetargetGrassThunks(uintptr_t constantsTarget, uintptr_t setupTarget, float* destination,
                                const GrassInputs* inputs, GrassUploadFn upload, const void*& setupThunk)
{
    g_grassConstantsTarget = constantsTarget;
    g_grassSetupTarget = setupTarget;
    g_grassConstantsDestination = destination;
    g_testGrassInputs = inputs;
    g_testGrassUpload = upload;
    g_grassWindFailed = false;
    g_grassConstantFrames = 0;
    g_grassChunkUploads = 0;
    g_grassChunkUploadsLogged = 0;
    g_grassLastTick = 0;
    g_grassLastStatus = 0;
    g_grassFrameReady = false;
    g_grassDoodadHooksInstalled = false;
    g_grassChunkCopies = 0;
    g_grassCopyOffsetDirty = false;
    g_grassCopiedChunks = 0;
    g_grassCopiedChunksLogged = 0;
    GlobalGrassWind().Configure(LiveGrassSettings(GlobalConfig().Get()));
    setupThunk = reinterpret_cast<const void*>(&GrassSetupThunk);
    return reinterpret_cast<const void*>(&GrassConstantsThunk);
}

__declspec(naked) static void ModelAnimateFullThunk()
{
    __asm {
        push ecx
        push ecx
        call vf_on_model_animate
        add esp, 4
        pop ecx
        jmp dword ptr [g_modelAnimateFullTarget]
    }
}

__declspec(naked) static void ModelAnimateSimpleThunk()
{
    __asm {
        push ecx
        push ecx
        call vf_on_model_animate
        add esp, 4
        pop ecx
        jmp dword ptr [g_modelAnimateSimpleTarget]
    }
}

void RetargetModelAnimateThunks(uintptr_t full, uintptr_t simple, const float* camera, const void*& fullThunk,
                                const void*& simpleThunk)
{
    g_modelAnimateFullTarget = full;
    g_modelAnimateSimpleTarget = simple;
    g_testTreeWindCamera = camera;
    g_treeWindFailed = false;
    GlobalTreeWind().Configure(TreeWindSettingsFrom(GlobalConfig().Get()));
    fullThunk = reinterpret_cast<const void*>(&ModelAnimateFullThunk);
    simpleThunk = reinterpret_cast<const void*>(&ModelAnimateSimpleThunk);
}

const void* RetargetMeshBatchDrawThunk(uintptr_t target)
{
    g_meshBatchDrawTarget = target;
    return reinterpret_cast<const void*>(&MeshBatchDrawThunk);
}

void RetargetParticleRenderThunks(uintptr_t target, uintptr_t worldSceneSlot, const void*& single,
                                  const void*& batched)
{
    g_particleRenderTarget = target;
    g_worldSceneSlot = worldSceneSlot;
    g_spellLightsObserved = 1;
    GlobalSpellLights().UseTextureTints(&engine::TextureTint);
    single = reinterpret_cast<const void*>(&SingleParticleRenderThunk);
    batched = reinterpret_cast<const void*>(&BatchedParticleRenderThunk);
}

__declspec(naked) static void ScreenEffectsThunk()
{
    __asm {
        pushad
        call vf_on_world_done
        popad
        jmp dword ptr [g_screenEffectsTarget]
    }
}

__declspec(naked) static void WaterPassThunk()
{
    __asm {
        push ecx
        push ecx
        call vf_on_water_pass_begin
        add esp, 4
        pop ecx
        push dword ptr [esp + 8]
        push dword ptr [esp + 8]
        call dword ptr [g_waterPassTarget]
        pushad
        call vf_on_water_pass_end
        popad
        ret 8
    }
}

const void* RetargetWaterPassThunk(uintptr_t target)
{
    g_waterPassTarget = target;
    return reinterpret_cast<const void*>(&WaterPassThunk);
}

#ifdef VF_TESTING
void ReuseWaterPassBeginArgumentSlot(bool reuse)
{
    g_waterPassBeginReusesArgumentSlot = reuse;
}
#endif

template <uintptr_t Render>
static void __fastcall WaterMaterialRenderHook(void* material, void*, void* environment, void* geometry, void* aux,
                                               const float* cameraPosition, const float* world, const float* bounds,
                                               void* liquidSettings)
{
    const bool tagged = TagArmedWaterDraw(liquidSettings);
    __try
    {
        reinterpret_cast<WaterMaterialRenderFn>(Render)(material, environment, geometry, aux, cameraPosition, world,
                                                        bounds, liquidSettings);
    }
    __finally
    {
        if (tagged)
            UntagArmedWaterDraw();
    }
}

static void DrawFogBeforeWorldTextAfterTheGlare()
{
    if (g_transparentFogHooksInstalled && !g_transparentFog.glareReturned)
    {
        ++g_transparentFogStats.worldTextBeforeGlare;
        return;
    }
    DrawFogBeforeWorldText();
}

static void __cdecl WorldTextDrawThunk(void* batch)
{
    __try
    {
        DrawFogBeforeWorldTextAfterTheGlare();
    }
    __except (GuardFilter(GetExceptionCode(), "world text fog hook"))
    {
        g_failed = true;
    }
    FogDevice* device = nullptr;
    __try
    {
        if (!g_failed && GlobalConfig().Get().enable)
            device = g_worldClient->device();
        SuppressDepthWrite(device, true);
    }
    __except (GuardFilter(GetExceptionCode(), "world text depth hook"))
    {
        g_failed = true;
    }
    __try
    {
        reinterpret_cast<void(__cdecl*)(void*)>(g_worldTextDrawTarget)(batch);
    }
    __finally
    {
        SuppressDepthWrite(device, false);
    }
}

const void* RetargetWorldTextDrawThunk(uintptr_t target)
{
    g_worldTextDrawTarget = target;
    return reinterpret_cast<const void*>(&WorldTextDrawThunk);
}

namespace
{
uintptr_t g_projectedTextureRenderTarget = engine::kProjectedTextureRender;
uintptr_t g_unitRenderFacingTarget = engine::kUnitRenderFacing;
FogDevice* (*g_targetArrowDevice)() = &GameFogDevice;
bool g_targetArrowFailed = false;

void RenderProjectedTexture(const ProjectedTextureArgs& args, const float* box, const float* rotation)
{
    reinterpret_cast<ProjectedTextureRenderFn>(g_projectedTextureRenderTarget)(
        box, args.color, rotation, args.fade, args.triangleFlags, args.flags, args.polygonOffset);
}

void DrawTargetArrow(const ProjectedTextureArgs& args, uintptr_t unit)
{
    const Config& cfg = GlobalConfig().Get();
    if (g_targetArrowFailed || !cfg.enable || !cfg.targetArrow)
        return;
    const float facing = reinterpret_cast<UnitRenderFacingFn>(g_unitRenderFacingTarget)(unit);
    if (!std::isfinite(facing))
        return;
    float box[kAabbFloats];
    float rotation[kMatrixFloats];
    TargetArrowBox(args.box, box);
    TargetArrowRotation(facing, rotation);
    FogDevice* device = g_targetArrowDevice();
    if (!BeginTargetArrow(device))
        return;
    __try
    {
        RenderProjectedTexture(args, box, rotation);
    }
    __finally
    {
        EndTargetArrow(device);
    }
}

int TargetArrowGuardFilter(unsigned code)
{
    VF_LOG_ERROR("exception 0x%08X in the target arrow; the target circle has no arrow for this session", code);
    return EXCEPTION_EXECUTE_HANDLER;
}
}

extern "C" void __cdecl vf_on_target_circle(const ProjectedTextureArgs* args, uintptr_t unit)
{
    RenderProjectedTexture(*args, args->box, args->rotation);
    __try
    {
        DrawTargetArrow(*args, unit);
    }
    __except (TargetArrowGuardFilter(GetExceptionCode()))
    {
        g_targetArrowFailed = true;
    }
}

__declspec(naked) static void TargetCircleThunk()
{
    __asm {
        push esi
        lea eax, [esp + 8]
        push eax
        call vf_on_target_circle
        add esp, 8
        ret
    }
}

const void* RetargetTargetCircleThunk(uintptr_t render, uintptr_t renderFacing)
{
    g_projectedTextureRenderTarget = render;
    g_unitRenderFacingTarget = renderFacing;
    g_targetArrowDevice = &LatestFogDevice;
    g_targetArrowFailed = false;
    return reinterpret_cast<const void*>(&TargetCircleThunk);
}

namespace
{
struct CallSite
{
    uintptr_t site;
    uintptr_t originalTarget;
    const void* thunk;
};

struct PointerSlot
{
    uintptr_t slot;
    uintptr_t original;
    const void* hook;
};

uintptr_t SlotValue(uintptr_t slot)
{
    return *reinterpret_cast<const uintptr_t*>(slot);
}

bool ExchangeSlot(uintptr_t slot, uintptr_t expected, uintptr_t replacement)
{
    DWORD old;
    if (!VirtualProtect(reinterpret_cast<void*>(slot), sizeof(uintptr_t), PAGE_READWRITE, &old))
        return false;
    const LONG previous = InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(slot),
                                                     static_cast<LONG>(replacement), static_cast<LONG>(expected));
    VirtualProtect(reinterpret_cast<void*>(slot), sizeof(uintptr_t), old, &old);
    return static_cast<uintptr_t>(previous) == expected;
}

void RestoreSlots(const PointerSlot* slots, int count)
{
    for (int i = 0; i < count; ++i)
        ExchangeSlot(slots[i].slot, reinterpret_cast<uintptr_t>(slots[i].hook), slots[i].original);
}

template <size_t N>
bool SitesHoldTheClientCalls(const CallSite (&sites)[N], const char* what)
{
    for (const CallSite& s : sites)
        if (!SiteMatches(s.site, s.originalTarget))
        {
            VF_LOG_ERROR("%s call site 0x%08X differs from the 12340 client; hooks not installed", what,
                         static_cast<unsigned>(s.site));
            return false;
        }
    return true;
}

template <size_t N>
void RestoreCallSites(const CallSite (&sites)[N])
{
    for (const CallSite& s : sites)
        PatchCallSite(s.site, reinterpret_cast<uintptr_t>(s.thunk), reinterpret_cast<const void*>(s.originalTarget));
}

template <size_t N>
bool PatchCallSites(const CallSite (&sites)[N])
{
    int patched = 0;
    for (const CallSite& s : sites)
    {
        if (!PatchCallSite(s.site, s.originalTarget, s.thunk))
        {
            while (patched-- > 0)
                PatchCallSite(sites[patched].site, reinterpret_cast<uintptr_t>(sites[patched].thunk),
                              reinterpret_cast<const void*>(sites[patched].originalTarget));
            return false;
        }
        ++patched;
    }
    return true;
}

template <size_t N>
bool SlotsHoldTheClientRenders(const PointerSlot (&slots)[N])
{
    for (const PointerSlot& s : slots)
        if (SlotValue(s.slot) != s.original)
        {
            VF_LOG_ERROR("water material slot 0x%08X holds 0x%08X (expected 0x%08X); water hooks not installed",
                         static_cast<unsigned>(s.slot), static_cast<unsigned>(SlotValue(s.slot)),
                         static_cast<unsigned>(s.original));
            return false;
        }
    return true;
}

template <size_t N>
bool ReplaceSlots(const PointerSlot (&slots)[N])
{
    int replaced = 0;
    for (const PointerSlot& s : slots)
    {
        if (!ExchangeSlot(s.slot, s.original, reinterpret_cast<uintptr_t>(s.hook)))
        {
            RestoreSlots(slots, replaced);
            VF_LOG_ERROR("water material slot 0x%08X could not be replaced; water hooks not installed",
                         static_cast<unsigned>(s.slot));
            return false;
        }
        ++replaced;
    }
    return true;
}
}

bool InstallEngineHooks()
{
    auto* slot = reinterpret_cast<GetProcAddressFn*>(engine::kGetProcAddressSlot);
    uintptr_t current = reinterpret_cast<uintptr_t>(*slot);
    if (current != engine::kGetProcAddressThunk)
    {
        VF_LOG_ERROR("GetProcAddress slot holds 0x%08X (expected the loader thunk 0x%08X); hooks not installed",
                     static_cast<unsigned>(current), static_cast<unsigned>(engine::kGetProcAddressThunk));
        return false;
    }
    const CallSite sites[] = {
        {engine::kWorldRenderSite, engine::kWorldRenderTarget, &WorldRenderThunk},
        {engine::kOpaqueM2PassSite, engine::kOpaqueM2PassTarget, &OpaqueM2PassThunk},
        {engine::kLiquidSurfaceSite, engine::kLiquidSurfaceTarget, &LiquidSurfaceThunk},
        {engine::kWorldTextDrawSite, engine::kWorldTextDrawTarget, &WorldTextDrawThunk},
        {engine::kScreenEffectsSite, engine::kScreenEffectsTarget, &ScreenEffectsThunk},
    };
    if (!SitesHoldTheClientCalls(sites, "world render") || !PatchCallSites(sites))
        return false;
    if (!ExchangeSlot(engine::kGetProcAddressSlot, engine::kGetProcAddressThunk,
                      reinterpret_cast<uintptr_t>(&GetProcAddressFilter)))
    {
        VF_LOG_ERROR("GetProcAddress slot 0x%08X could not be replaced; hooks not installed",
                     static_cast<unsigned>(engine::kGetProcAddressSlot));
        RestoreCallSites(sites);
        return false;
    }
    VF_LOG_INFO("engine hooks installed: GetProcAddress filter, world render 0x%08X, opaque 0x%08X, liquid 0x%08X, "
                "world done 0x%08X, world text 0x%08X",
                static_cast<unsigned>(engine::kWorldRenderSite), static_cast<unsigned>(engine::kOpaqueM2PassSite),
                static_cast<unsigned>(engine::kLiquidSurfaceSite),
                static_cast<unsigned>(engine::kScreenEffectsSite), static_cast<unsigned>(engine::kWorldTextDrawSite));
    return true;
}

void EnableForeverLookOnHookedClient()
{
    const bool worldDoneHooked =
        SiteMatches(engine::kScreenEffectsSite, reinterpret_cast<uintptr_t>(&ScreenEffectsThunk));
    const bool frameEndHooked = SiteMatches(engine::kWorldRenderSite, reinterpret_cast<uintptr_t>(&WorldRenderThunk));
    if (!worldDoneHooked || !frameEndHooked)
        VF_LOG_ERROR("the world render (0x%08X) or world done (0x%08X) call no longer reaches the DLL; Forever glow "
                     "and colour grading unavailable",
                     static_cast<unsigned>(engine::kWorldRenderSite),
                     static_cast<unsigned>(engine::kScreenEffectsSite));
    const bool glow = worldDoneHooked && frameEndHooked && engine::GlowPassColourLayoutMatches();
    const bool grading = worldDoneHooked && frameEndHooked && engine::GradingPlacementMatches();
    EnableForeverLook(&GameFogDevice, glow, grading);
}

void InstallUnfoggedM2BatchHook()
{
    if (!engine::UnfoggedM2BatchLayoutMatches() ||
        !SiteMatches(engine::kM2UnfoggedBatchSite, engine::kM2FogUploadTarget) ||
        !PatchCallSite(engine::kM2UnfoggedBatchSite, engine::kM2FogUploadTarget,
                       reinterpret_cast<const void*>(&M2UnfoggedBatchThunk)))
    {
        VF_LOG_ERROR("unfogged M2 batch hook not installed: the client's call at 0x%08X differs from the 12340 "
                     "client; effects the client draws unfogged stay unfogged after the early fog",
                     static_cast<unsigned>(engine::kM2UnfoggedBatchSite));
        return;
    }
    VF_LOG_INFO("unfogged M2 batch hook installed at 0x%08X", static_cast<unsigned>(engine::kM2UnfoggedBatchSite));
}

bool InstallTransparentFogHooks()
{
    const CallSite sites[] = {
        {engine::kM2BatchFogSite, engine::kM2BatchFogTarget, &M2BatchFogThunk},
        {engine::kGlarePassSite, engine::kGlarePassTarget, &GlarePassThunk},
    };
    if (!engine::TransparentFogClientLayoutMatches())
    {
        VF_LOG_ERROR("transparent fog hooks not installed: the client's M2 fog or glare code differs from the 12340 "
                     "client; the fog is drawn after the world");
        return false;
    }
    if (!SitesHoldTheClientCalls(sites, "transparent fog") || !PatchCallSites(sites))
        return false;
    g_transparentFogHooksInstalled = true;
    g_objectFogPlacement = engine::M2ModelPlacementLayoutMatches();
    VF_LOG_INFO("transparent fog hooks installed: M2 batch fog 0x%08X, glare pass 0x%08X (TransparentFog=%d); "
                "see-through models fogged %s",
                static_cast<unsigned>(engine::kM2BatchFogSite), static_cast<unsigned>(engine::kGlarePassSite),
                GlobalConfig().Get().transparentFog ? 1 : 0,
                g_objectFogPlacement ? "at their own position" : "by one line for the screen");
    InstallUnfoggedM2BatchHook();
    return true;
}

void InstallGrassDoodadHooks()
{
    const CallSite sites[] = {
        {engine::kFillGrassVerticesSite, engine::kFillGrassVertices, reinterpret_cast<const void*>(&GrassFillThunk)},
        {engine::kDrawGrassBatchSite, engine::kDrawGrassBatch, reinterpret_cast<const void*>(&GrassDrawThunk)},
        {engine::kGrassPassEndSite, engine::kGrassPassEnd, reinterpret_cast<const void*>(&GrassPassEndThunk)},
    };
    if (!engine::GrassDoodadCodeMatches(ClientCodeView()))
        return;
    if (!SitesHoldTheClientCalls(sites, "grass doodads") || !PatchCallSites(sites))
        return;
    g_grassDoodadHooksInstalled = true;
    VF_LOG_INFO("grass doodad hooks installed at 0x%08X, 0x%08X and 0x%08X (GrassModelBend=%d)",
                static_cast<unsigned>(engine::kFillGrassVerticesSite),
                static_cast<unsigned>(engine::kDrawGrassBatchSite), static_cast<unsigned>(engine::kGrassPassEndSite),
                GlobalConfig().Get().grassModelBend ? 1 : 0);
}

bool InstallGrassWindHooks()
{
    const Config& cfg = GlobalConfig().Get();
    if (!cfg.grassWind && !cfg.grassParting && !(cfg.grassDensity > 1.0f))
    {
        VF_LOG_INFO("grass wind not installed (GrassWind=0, GrassParting=0 and GrassDensity=1)");
        return false;
    }
    const CallSite sites[] = {
        {engine::kInitializeShaderConstantsSite, engine::kInitializeShaderConstants,
         reinterpret_cast<const void*>(&GrassConstantsThunk)},
        {engine::kSetupGrassShaderSite, engine::kSetupGrassShader, reinterpret_cast<const void*>(&GrassSetupThunk)},
    };
    if (!engine::GrassWindCodeMatches(ClientCodeView()))
        return false;
    if (!SitesHoldTheClientCalls(sites, "grass wind") || !PatchCallSites(sites))
        return false;
    g_grassWindHooksInstalled = true;
    InstallGrassDoodadHooks();
    GlobalGrassWind().Configure(LiveGrassSettings(cfg));
    ConfigureGrassDensity(cfg);
    GlobalGrassWind().Shaders().Enable(true);
    const bool copiesLost = !g_grassDoodadHooksInstalled && cfg.grassDensity > 1.0f;
    VF_LOG_INFO("grass wind hooks installed at 0x%08X and 0x%08X (GrassWind=%d, GrassParting=%d, GrassDensity=%.1f"
                "%s)",
                static_cast<unsigned>(engine::kInitializeShaderConstantsSite),
                static_cast<unsigned>(engine::kSetupGrassShaderSite), cfg.grassWind ? 1 : 0, cfg.grassParting ? 1 : 0,
                cfg.grassDensity, copiesLost ? ", no copies without the doodad hooks" : "");
    return true;
}

void InstallDecalLift()
{
    const CallSite sites[] = {
        {engine::kProjectedNormalBuildSites[0], engine::kProjectedNormalBuild,
         reinterpret_cast<const void*>(&DecalNormalBuildThunk)},
        {engine::kProjectedNormalBuildSites[1], engine::kProjectedNormalBuild,
         reinterpret_cast<const void*>(&DecalNormalBuildThunk)},
        {engine::kProjectedColourBuildSites[0], engine::kProjectedColourBuild,
         reinterpret_cast<const void*>(&DecalColourBuildThunk)},
        {engine::kProjectedColourBuildSites[1], engine::kProjectedColourBuild,
         reinterpret_cast<const void*>(&DecalColourBuildThunk)},
    };
    if (!engine::DecalLiftCodeMatches(ClientCodeView()))
        return;
    if (!SitesHoldTheClientCalls(sites, "ground circle lift") || !PatchCallSites(sites))
        return;
    g_decalLiftInstalled = true;
}

bool InstallSnow()
{
    const Config& cfg = GlobalConfig().Get();
    if (!cfg.snow)
    {
        VF_LOG_INFO("snow not installed (Snow=0 at start)");
        return false;
    }
    if (!engine::SnowCodeMatches(ClientCodeView()))
        return false;
    GlobalSnowMap().Configure(SnowSettingsFrom(cfg));
    GlobalSnowShaders().Enable(true);
    g_snowInstalled = true;
    InstallDecalLift();
    VF_LOG_INFO("snow installed: terrain shaders are rewritten as the client creates them (SnowDepth=%.2f, "
                "SnowEdges=%.2f); ground circles %s",
                cfg.snowDepth, cfg.snowEdges, g_decalLiftInstalled ? "are lifted onto the snow" : "stay under it");
    return true;
}

bool InstallTreeWindHooks()
{
    CallSite sites[sizeof(engine::kModelAnimateFullSites) / sizeof(uintptr_t) +
                   sizeof(engine::kModelAnimateSimpleSites) / sizeof(uintptr_t)];
    size_t count = 0;
    for (uintptr_t site : engine::kModelAnimateFullSites)
        sites[count++] = {site, engine::kModelAnimateFull, reinterpret_cast<const void*>(&ModelAnimateFullThunk)};
    for (uintptr_t site : engine::kModelAnimateSimpleSites)
        sites[count++] = {site, engine::kModelAnimateSimple, reinterpret_cast<const void*>(&ModelAnimateSimpleThunk)};
    if (!engine::TreeWindCodeMatches(ClientCodeView()))
        return false;
    if (!SitesHoldTheClientCalls(sites, "tree wind") || !PatchCallSites(sites))
        return false;
    g_treeWindHooksInstalled = true;
    VF_LOG_INFO("tree wind hooks installed at %u model animate call sites (TreeWind=%d, BushWind=%d)",
                static_cast<unsigned>(count), GlobalConfig().Get().treeWind ? 1 : 0,
                GlobalConfig().Get().bushWind ? 1 : 0);
    return true;
}

bool InstallSpellLightHooks()
{
    const CallSite sites[] = {
        {engine::kSingleParticleRenderSite, engine::kParticleEmitterRender, &SingleParticleRenderThunk},
        {engine::kBatchedParticleRenderSite, engine::kParticleEmitterRender, &BatchedParticleRenderThunk},
        {engine::kM2BatchDrawSite, engine::kM2BatchDraw, &MeshBatchDrawThunk},
    };
    if (!engine::SpellLightCodeMatches(ClientCodeView()))
        return false;
    if (!SitesHoldTheClientCalls(sites, "spell light") || !PatchCallSites(sites))
        return false;
    GlobalSpellLights().UseTextureTints(&engine::TextureTint);
    g_spellLightHooksInstalled = true;
    VF_LOG_INFO("spell light hooks installed: particle render 0x%08X and 0x%08X, mesh batch 0x%08X (SpellLights=%d)",
                static_cast<unsigned>(engine::kSingleParticleRenderSite),
                static_cast<unsigned>(engine::kBatchedParticleRenderSite),
                static_cast<unsigned>(engine::kM2BatchDrawSite), GlobalConfig().Get().spellLights ? 1 : 0);
    return true;
}

bool InstallTargetArrowHooks()
{
    const CallSite sites[] = {
        {engine::kTargetCircleRenderSite, engine::kProjectedTextureRender,
         reinterpret_cast<const void*>(&TargetCircleThunk)},
    };
    if (!engine::TargetFacingCodeMatches(ClientCodeView()))
        return false;
    if (!SitesHoldTheClientCalls(sites, "target arrow") || !PatchCallSites(sites))
        return false;
    VF_LOG_INFO("target arrow hook installed at 0x%08X (TargetArrow=%d)",
                static_cast<unsigned>(engine::kTargetCircleRenderSite), GlobalConfig().Get().targetArrow ? 1 : 0);
    return true;
}

FogFrameStatus LastFogFrameStatus()
{
    if (g_failed)
        return {false, "stopped after an exception, see CoAGraphics.log"};
    if (g_renderedLastFrame)
        return {true, ""};
    return {false, *g_fogNotDrawnReason ? g_fogNotDrawnReason : "waiting for the world to render"};
}

void InstallFarClipHooks()
{
    if (GlobalConfig().Get().farClipMax <= kFarClipMaxKeepsClientCap)
    {
        VF_LOG_INFO("far clip hooks not installed (FarClipMax=0)");
        return;
    }
    const uintptr_t sites[] = {engine::kFarClipCVarSetSite, engine::kFarClipMapLoadSite};
    for (uintptr_t site : sites)
        if (!SiteMatches(site, engine::kFarClipClamp))
        {
            VF_LOG_ERROR("far clip call site 0x%08X differs from the 12340 client; far clip left alone",
                         static_cast<unsigned>(site));
            return;
        }
    if (!PatchCallSite(sites[0], engine::kFarClipClamp, reinterpret_cast<const void*>(&vf_far_clip_clamp)))
        return;
    if (!PatchCallSite(sites[1], engine::kFarClipClamp, reinterpret_cast<const void*>(&vf_far_clip_clamp)))
    {
        PatchCallSite(sites[0], reinterpret_cast<uintptr_t>(&vf_far_clip_clamp),
                      reinterpret_cast<const void*>(engine::kFarClipClamp));
        return;
    }
    VF_LOG_INFO("far clip hooks installed at 0x%08X and 0x%08X (FarClipMax %.0f)", static_cast<unsigned>(sites[0]),
                static_cast<unsigned>(sites[1]), GlobalConfig().Get().farClipMax);
}

bool InstallWaterHooks()
{
    const PointerSlot slots[] = {
        {engine::kWaterMaterialRenderSlot, engine::kWaterMaterialRender,
         reinterpret_cast<const void*>(&WaterMaterialRenderHook<engine::kWaterMaterialRender>)},
        {engine::kWaterNoSpecMaterialRenderSlot, engine::kWaterNoSpecMaterialRender,
         reinterpret_cast<const void*>(&WaterMaterialRenderHook<engine::kWaterNoSpecMaterialRender>)},
    };
    if (!engine::WaterClientLayoutMatches())
    {
        VF_LOG_ERROR("water hooks not installed: the client's liquid code differs from the 12340 client");
        return false;
    }
    if (!SiteMatches(engine::kWaterPassSite, engine::kWaterPassTarget))
    {
        VF_LOG_ERROR("water pass call site 0x%08X differs from the 12340 client; water hooks not installed",
                     static_cast<unsigned>(engine::kWaterPassSite));
        return false;
    }
    if (!SlotsHoldTheClientRenders(slots) || !ReplaceSlots(slots))
        return false;
    if (!PatchCallSite(engine::kWaterPassSite, engine::kWaterPassTarget,
                       reinterpret_cast<const void*>(&WaterPassThunk)))
    {
        RestoreSlots(slots, static_cast<int>(sizeof(slots) / sizeof(slots[0])));
        VF_LOG_ERROR("water pass call site 0x%08X could not be patched; water hooks not installed",
                     static_cast<unsigned>(engine::kWaterPassSite));
        return false;
    }
    g_waterHooksInstalled = true;
    VF_LOG_INFO("water hooks installed: water pass 0x%08X, material render slots 0x%08X and 0x%08X",
                static_cast<unsigned>(engine::kWaterPassSite), static_cast<unsigned>(engine::kWaterMaterialRenderSlot),
                static_cast<unsigned>(engine::kWaterNoSpecMaterialRenderSlot));
    GlobalClientRippleSprites().Bind(reinterpret_cast<volatile int32_t*>(engine::kWaterRipplesCommandValue),
                                     ClientCodeView());
    return true;
}

void RecordHookedFogFrame(bool rendered, bool cameraUnderLiquid, const char* skip)
{
    RecordFogFrame(rendered, cameraUnderLiquid, skip);
}

void UseTestWorldClient(const FrameInputs& in, bool glowScreenEffectRuns)
{
    g_testWorldFrame = in;
    g_testGlowScreenEffectRuns = glowScreenEffectRuns;
    g_worldClient = &kTestOpaqueCaptureClient;
}

void SimulateFogHookFailure(bool failed)
{
    g_failed = failed;
}

void UseTestFogClient(const FrameInputs& in)
{
    g_testWorldFrame = in;
    g_testGlowScreenEffectRuns = true;
    g_worldClient = &kTestFogClient;
    g_transparentFogHooksInstalled = true;
}

engine::StockFog TestClientStockFog()
{
    return g_testStockFog;
}

void LogTransparentFogStatsAtFrameEnd()
{
    g_transparentFogStatsDue = true;
}

void ClearTransparentFogFailure()
{
    g_transparentFogFailed = false;
}

void SetTestClientStockFog(const engine::StockFog& fog)
{
    g_testStockFog = fog;
}

void UseTestWaterClient(const FrameInputs& in, const WaterInputs& water)
{
    std::memcpy(&g_testWaterFrame, &in, sizeof(in));
    g_testWaterInputs = water;
    g_waterClient = &kTestWaterClient;
    g_waterHooksInstalled = true;
}

unsigned TestWaterContactReads()
{
    return g_testWaterContactReads;
}

void UseTestSpellShadowUnits(const WaterContact* units, unsigned count)
{
    g_testSpellShadowUnits = {};
    g_testSpellShadowUnits.count = std::min<uint32_t>(count, kMaxShadowUnits);
    std::copy(units, units + g_testSpellShadowUnits.count, g_testSpellShadowUnits.contacts);
}

unsigned TestSpellShadowUnitReads()
{
    return g_testSpellShadowUnitReads;
}

void RefuseTestWaterContacts(bool refused)
{
    g_testWaterContactsRefused = refused;
}

bool TagHookedWaterDraw(const void* liquidSettings)
{
    return TagArmedWaterDraw(liquidSettings);
}

void UntagHookedWaterDraw()
{
    UntagArmedWaterDraw();
}

WaterFrameStatus LastWaterFrameStatus()
{
    if (!g_waterHooksInstalled)
        return {false, "hooks not installed"};
    if (g_waterFailed)
        return {false, "stopped after an exception, see CoAGraphics.log"};
    if (!GlobalConfig().Get().water)
        return {false, "off"};
    return g_waterStatus;
}
