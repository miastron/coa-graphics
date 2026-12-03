#pragma once

namespace performance_scene
{
constexpr int kWarmupFrames = 32;
constexpr int kMeasuredFrames = 60;
constexpr ULONGLONG kQueryTimeoutMs = 10000;
constexpr ULONGLONG kGpuClockWarmupMs = 1500;
constexpr int kHeaviestQuality = 3;
constexpr Vec3 kEyeAboveStreet = {0, -20, 8};
constexpr Vec3 kTargetAboveStreet = {200, 0, 8};
constexpr int kFloodLights = 8;
constexpr float kFloodLightColor[3] = {1.0f, 0.5f, 0.2f};
constexpr float kFloodLightQuadraticAttenuation = 0.015f;
constexpr float kLampHeight = 5.0f;
constexpr float kLampColor[3] = {1.0f, 0.72f, 0.4f};
constexpr float kLampPeakColor = std::max({kLampColor[0], kLampColor[1], kLampColor[2]});
constexpr float kElwynnLampColor[3] = {1.5f, 0.825f, 0.3f};
constexpr float kElwynnLampAttenuation[3] = {0.0f, 0.7f, 0.03f};
constexpr int kErrorLogLevel = 0;
constexpr float kFullStorm = 1.0f;
constexpr int kShippedLogLevel = 1;
constexpr bool kShafts = true;
constexpr bool kNoShafts = false;
constexpr float kAheadOfTheCamera = 1.0f;
constexpr float kBehindTheCamera = -1.0f;
constexpr bool kSurfacesLit = true;
constexpr bool kSurfacesUnlit = false;
constexpr int kPassMeasurementAttempts = 2;
constexpr int kNoMaps = 0;
constexpr int kCascades = kWorldShadowMapCount;
constexpr float kThicketNearestRow = 4.0f;
constexpr float kThicketFarthestRow = 160.0f;
constexpr float kThicketHalfWidth = 70.0f;
constexpr float kBladeRowSpacing = 1.5f;
constexpr float kBladeSpacing = 1.2f;
constexpr float kBladeWidth = 0.15f;
constexpr float kBladeHeight = 1.0f;
constexpr DWORD kBladeColor = 0xFF3F7A2E;
constexpr int kUpsamplePathView = 4;
constexpr int kImageQuality = 2;
constexpr unsigned char kPathChannelLit = 128;
constexpr D3DVIEWPORT9 kStreetViewport = {0, 0, 1920, 1080, 0, kClientWorldMaxZ};

enum class FogSource
{
    Derived,
    Classic,
    ClassicStorm,
};

enum class PointLights
{
    None,
    Flood,
    Lamps,
    LampsBehind,
    ElwynnLamps,
    ElwynnLampsBehind,
};

struct BenchmarkCase
{
    const char* name;
    FogSource fog;
    PointLights lights;
    int logLevel;
    bool lightShafts;
    float temporal;
};

constexpr BenchmarkCase kCases[] = {
    {"derived-none", FogSource::Derived, PointLights::None, kErrorLogLevel, kShafts, 0.85f},
    {"derived-flood8", FogSource::Derived, PointLights::Flood, kErrorLogLevel, kShafts, 0.85f},
    {"derived-lamps8", FogSource::Derived, PointLights::Lamps, kErrorLogLevel, kShafts, 0.85f},
    {"classic-none", FogSource::Classic, PointLights::None, kErrorLogLevel, kShafts, 0.85f},
    {"classic-lamps8", FogSource::Classic, PointLights::Lamps, kErrorLogLevel, kShafts, 0.85f},
    {"classic-storm", FogSource::ClassicStorm, PointLights::None, kErrorLogLevel, kShafts, 0.85f},
    {"classic-storm-lamps8", FogSource::ClassicStorm, PointLights::Lamps, kErrorLogLevel, kShafts, 0.85f},
    {"derived-none-log1", FogSource::Derived, PointLights::None, kShippedLogLevel, kShafts, 0.85f},
    {"derived-none-shafts0", FogSource::Derived, PointLights::None, kErrorLogLevel, kNoShafts, 0.85f},
    {"derived-lamps8-shafts0", FogSource::Derived, PointLights::Lamps, kErrorLogLevel, kNoShafts, 0.85f},
    {"classic-none-shafts0", FogSource::Classic, PointLights::None, kErrorLogLevel, kNoShafts, 0.85f},
    {"derived-none-temporal0", FogSource::Derived, PointLights::None, kErrorLogLevel, kShafts, 0.0f},
    {"derived-flood8-temporal0", FogSource::Derived, PointLights::Flood, kErrorLogLevel, kShafts, 0.0f},
};

enum class Ground
{
    Street,
    Thicket,
};

struct PassCase
{
    const char* name;
    FogSource fog;
    PointLights lights;
    bool surfaceLights;
    int clientShadowMaps;
    Ground ground;
};

constexpr PassCase kPassCases[] = {
    {"derived-none", FogSource::Derived, PointLights::None, kSurfacesLit, kNoMaps, Ground::Street},
    {"derived-flood8", FogSource::Derived, PointLights::Flood, kSurfacesLit, kNoMaps, Ground::Street},
    {"derived-flood8-surfaces0", FogSource::Derived, PointLights::Flood, kSurfacesUnlit, kNoMaps, Ground::Street},
    {"derived-flood8-maps4", FogSource::Derived, PointLights::Flood, kSurfacesLit, kCascades, Ground::Street},
    {"derived-lamps8", FogSource::Derived, PointLights::Lamps, kSurfacesLit, kNoMaps, Ground::Street},
    {"derived-lamps8-behind", FogSource::Derived, PointLights::LampsBehind, kSurfacesLit, kNoMaps, Ground::Street},
    {"classic-none", FogSource::Classic, PointLights::None, kSurfacesLit, kNoMaps, Ground::Street},
    {"classic-none-maps4", FogSource::Classic, PointLights::None, kSurfacesLit, kCascades, Ground::Street},
    {"classic-lamps8", FogSource::Classic, PointLights::Lamps, kSurfacesLit, kNoMaps, Ground::Street},
    {"classic-lamps8-maps4", FogSource::Classic, PointLights::Lamps, kSurfacesLit, kCascades, Ground::Street},
    {"classic-lamps8-behind", FogSource::Classic, PointLights::LampsBehind, kSurfacesLit, kNoMaps, Ground::Street},
    {"classic-lamps8-behind-maps4", FogSource::Classic, PointLights::LampsBehind, kSurfacesLit,
     kCascades, Ground::Street},
    {"classic-elwynn8", FogSource::Classic, PointLights::ElwynnLamps, kSurfacesLit, kNoMaps, Ground::Street},
    {"classic-elwynn8-behind", FogSource::Classic, PointLights::ElwynnLampsBehind, kSurfacesLit, kNoMaps,
     Ground::Street},
    {"derived-none-thicket", FogSource::Derived, PointLights::None, kSurfacesLit, kNoMaps,
     Ground::Thicket},
    {"derived-flood8-thicket", FogSource::Derived, PointLights::Flood, kSurfacesLit, kNoMaps,
     Ground::Thicket},
    {"classic-none-thicket", FogSource::Classic, PointLights::None, kSurfacesLit, kNoMaps,
     Ground::Thicket},
    {"classic-lamps8-thicket", FogSource::Classic, PointLights::Lamps, kSurfacesLit, kNoMaps,
     Ground::Thicket},
    {"classic-lamps8-behind-thicket", FogSource::Classic, PointLights::LampsBehind, kSurfacesLit,
     kNoMaps, Ground::Thicket},
};

struct StreetLamp
{
    float ahead;
    float side;
    float reach;
};

constexpr StreetLamp kStreetLamps[] = {
    {30.0f, -9.0f, 12.0f}, {45.0f, 9.0f, 16.0f}, {60.0f, -9.0f, 10.0f}, {75.0f, 9.0f, 20.0f},
    {90.0f, -9.0f, 14.0f}, {105.0f, 9.0f, 18.0f}, {120.0f, -9.0f, 11.0f}, {140.0f, 9.0f, 15.0f},
};

struct Street
{
    Vec3 ground;
    Vec3 eye;
    Vec3 at;
};

class Timer
{
public:
    ~Timer()
    {
        for (auto* query : {m_event, m_start, m_end, m_frequency, m_disjoint})
            if (query)
                query->Release();
    }

    bool Create(IDirect3DDevice9* device)
    {
        QueryPerformanceFrequency(&m_cpuFrequency);
        if (FAILED(device->CreateQuery(D3DQUERYTYPE_EVENT, &m_event)))
            return false;
        m_gpu = SUCCEEDED(device->CreateQuery(D3DQUERYTYPE_TIMESTAMP, &m_start)) &&
                SUCCEEDED(device->CreateQuery(D3DQUERYTYPE_TIMESTAMP, &m_end)) &&
                SUCCEEDED(device->CreateQuery(D3DQUERYTYPE_TIMESTAMPFREQ, &m_frequency)) &&
                SUCCEEDED(device->CreateQuery(D3DQUERYTYPE_TIMESTAMPDISJOINT, &m_disjoint));
        return true;
    }

    bool Begin()
    {
        if (m_gpu)
            return SUCCEEDED(m_disjoint->Issue(D3DISSUE_BEGIN)) && SUCCEEDED(m_start->Issue(D3DISSUE_END));
        if (FAILED(m_event->Issue(D3DISSUE_END)) || !Wait())
            return false;
        QueryPerformanceCounter(&m_cpuStart);
        return true;
    }

    bool End()
    {
        if (m_gpu && (FAILED(m_end->Issue(D3DISSUE_END)) || FAILED(m_frequency->Issue(D3DISSUE_END)) ||
                      FAILED(m_disjoint->Issue(D3DISSUE_END))))
            return false;
        return SUCCEEDED(m_event->Issue(D3DISSUE_END));
    }

    bool Resolve(double& milliseconds)
    {
        if (!Wait())
            return false;
        if (!m_gpu)
        {
            LARGE_INTEGER end;
            QueryPerformanceCounter(&end);
            milliseconds = 1000.0 * (end.QuadPart - m_cpuStart.QuadPart) / m_cpuFrequency.QuadPart;
            return true;
        }
        UINT64 start = 0;
        UINT64 end = 0;
        UINT64 frequency = 0;
        BOOL disjoint = TRUE;
        if (!Wait(m_start, &start, sizeof(start)) || !Wait(m_end, &end, sizeof(end)) ||
            !Wait(m_frequency, &frequency, sizeof(frequency)) || !Wait(m_disjoint, &disjoint, sizeof(disjoint)) ||
            disjoint || !frequency || end < start)
            return false;
        milliseconds = 1000.0 * static_cast<double>(end - start) / static_cast<double>(frequency);
        return true;
    }

    const char* Method() const { return m_gpu ? "GPU timestamps" : "event-flushed CPU/GPU elapsed time"; }

private:
    bool Wait() { return Wait(m_event, nullptr, 0); }

    static bool Wait(IDirect3DQuery9* query, void* data, DWORD size)
    {
        const ULONGLONG started = GetTickCount64();
        for (;;)
        {
            const HRESULT result = query->GetData(data, size, D3DGETDATA_FLUSH);
            if (result != S_FALSE)
                return result == S_OK;
            if (GetTickCount64() - started >= kQueryTimeoutMs)
                return false;
            Sleep(0);
        }
    }

    IDirect3DQuery9* m_event = nullptr;
    IDirect3DQuery9* m_start = nullptr;
    IDirect3DQuery9* m_end = nullptr;
    IDirect3DQuery9* m_frequency = nullptr;
    IDirect3DQuery9* m_disjoint = nullptr;
    LARGE_INTEGER m_cpuFrequency = {};
    LARGE_INTEGER m_cpuStart = {};
    bool m_gpu = false;
};

Vec3 Scaled(Vec3 v, float s)
{
    return {v.x * s, v.y * s, v.z * s};
}

Street StreetOn(Vec3 ground)
{
    return {ground, Add(kEyeAboveStreet, ground), Add(kTargetAboveStreet, ground)};
}

void AddThicket(std::vector<SceneVertex>& scene)
{
    int row = 0;
    for (float x = kThicketNearestRow; x < kThicketFarthestRow; x += kBladeRowSpacing, ++row)
    {
        const float stagger = (row % 2) * kBladeSpacing * 0.5f;
        for (float y = kEyeAboveStreet.y - kThicketHalfWidth + stagger; y < kEyeAboveStreet.y + kThicketHalfWidth;
             y += kBladeSpacing)
            AddQuad(scene, {x, y, 0}, {x, y + kBladeWidth, 0}, {x, y + kBladeWidth, kBladeHeight},
                    {x, y, kBladeHeight}, kBladeColor);
    }
}

std::vector<SceneVertex> SceneOn(Ground ground)
{
    std::vector<SceneVertex> scene = BuildScene();
    if (ground == Ground::Thicket)
        AddThicket(scene);
    return scene;
}

std::vector<SceneVertex> SceneAlong(const Street& street, Ground ground = Ground::Street)
{
    std::vector<SceneVertex> scene = SceneOn(ground);
    const Vec3 shift = Sub(street.ground, kGameLikeWorldOffset);
    for (SceneVertex& vertex : scene)
    {
        vertex.x += shift.x;
        vertex.y += shift.y;
        vertex.z += shift.z;
    }
    return scene;
}

void UseHarbourSunset(FrameInputs& inputs)
{
    const FrameInputs harbour =
        ContinentFrame(kEasternKingdoms, kHarbourEye, kHarbourDayFraction, kHarbourToLight, false);
    inputs.mapId = harbour.mapId;
    inputs.dayFraction = harbour.dayFraction;
    std::memcpy(inputs.toLight, harbour.toLight, sizeof(inputs.toLight));
    inputs.lightIsMoon = harbour.lightIsMoon;
    inputs.fogStart = harbour.fogStart;
    inputs.fogEnd = harbour.fogEnd;
    inputs.zoneFogDistance = harbour.zoneFogDistance;
}

FrameInputs StreetInputs(const Street& street, FogSource fog, const float* projection, const D3DVIEWPORT9& viewport)
{
    float view[16];
    CameraRelativeLookAt(street.eye, street.at, view);
    FrameInputs inputs = MakeInputs(view, projection, street.eye, street.at, viewport);
    if (fog != FogSource::Derived)
        UseHarbourSunset(inputs);
    if (fog == FogSource::ClassicStorm)
        inputs.lightParams.stormBlend = kFullStorm;
    return inputs;
}

bool AddPointLight(FrameInputs& inputs, Vec3 position, const float* color, const float* attenuation)
{
    LocalPointLight light = {};
    light.position[0] = position.x;
    light.position[1] = position.y;
    light.position[2] = position.z;
    std::memcpy(light.color, color, sizeof(light.color));
    std::memcpy(light.attenuation, attenuation, sizeof(light.attenuation));
    const PointLightUpload upload = LocalLightUpload(Config{}, inputs.mapId);
    return engine::SelectLocalPointLight(inputs.localLights, light, inputs.camPos, upload);
}

bool AddPointLight(FrameInputs& inputs, Vec3 position, const float* color, float quadraticAttenuation)
{
    const float attenuation[3] = {1.0f, 0.0f, quadraticAttenuation};
    return AddPointLight(inputs, position, color, attenuation);
}

bool AddFloodLights(FrameInputs& inputs, const Street& street)
{
    for (int index = 0; index < kFloodLights; ++index)
    {
        const Vec3 position = {street.ground.x + 25.0f + 65.0f * (index / 4),
                               street.ground.y - 45.0f + 30.0f * (index % 4), street.ground.z + 12.0f};
        if (!AddPointLight(inputs, position, kFloodLightColor, kFloodLightQuadraticAttenuation))
            return false;
    }
    return true;
}

float QuadraticAttenuationReaching(float reach)
{
    return (kLampPeakColor / kLocalPointLightContributionCutoff - 1.0f) / (reach * reach);
}

Vec3 StreetLampPosition(const Street& street, const StreetLamp& lamp, float alongTheView)
{
    const Vec3 forward = Norm(Sub(street.at, street.eye));
    const Vec3 right = Norm(Cross(forward, kWorldUp));
    const Vec3 alongStreet =
        Add(street.eye, Add(Scaled(forward, alongTheView * lamp.ahead), Scaled(right, lamp.side)));
    return {alongStreet.x, alongStreet.y, street.ground.z + kLampHeight};
}

bool AddStreetLamps(FrameInputs& inputs, const Street& street, float alongTheView)
{
    for (const StreetLamp& lamp : kStreetLamps)
    {
        const Vec3 position = StreetLampPosition(street, lamp, alongTheView);
        if (!AddPointLight(inputs, position, kLampColor, QuadraticAttenuationReaching(lamp.reach)))
            return false;
    }
    return true;
}

bool AddElwynnLamps(FrameInputs& inputs, const Street& street, float alongTheView)
{
    for (const StreetLamp& lamp : kStreetLamps)
    {
        const Vec3 position = StreetLampPosition(street, lamp, alongTheView);
        if (!AddPointLight(inputs, position, kElwynnLampColor, kElwynnLampAttenuation))
            return false;
    }
    return true;
}

bool AddPointLights(FrameInputs& inputs, PointLights lights, const Street& street)
{
    if (lights == PointLights::Flood)
        return AddFloodLights(inputs, street);
    if (lights == PointLights::Lamps)
        return AddStreetLamps(inputs, street, kAheadOfTheCamera);
    if (lights == PointLights::LampsBehind)
        return AddStreetLamps(inputs, street, kBehindTheCamera);
    if (lights == PointLights::ElwynnLamps)
        return AddElwynnLamps(inputs, street, kAheadOfTheCamera);
    if (lights == PointLights::ElwynnLampsBehind)
        return AddElwynnLamps(inputs, street, kBehindTheCamera);
    return true;
}

void DescribeLights(const char* name, const FrameInputs& inputs)
{
    const LocalLightInputs& lights = inputs.localLights;
    float nearest = std::numeric_limits<float>::infinity();
    float farthest = 0.0f;
    float shortestReach = kMaxLocalPointLightRadius;
    float longestReach = 0.0f;
    for (uint32_t i = 0; i < lights.pointLightCount; ++i)
    {
        const LocalPointLight& light = lights.pointLights[i];
        const Vec3 offset = Sub({light.position[0], light.position[1], light.position[2]},
                                {inputs.camPos[0], inputs.camPos[1], inputs.camPos[2]});
        const float distance = std::sqrt(Dot(offset, offset));
        nearest = std::fmin(nearest, distance);
        farthest = std::fmax(farthest, distance);
        shortestReach = std::fmin(shortestReach, light.cutoff);
        longestReach = std::fmax(longestReach, light.cutoff);
    }
    std::printf("%s: %u point lights reaching %.1f-%.1f yd, %.0f-%.0f yd from the camera\n", name,
                lights.pointLightCount, shortestReach, longestReach, nearest, farthest);
}

std::string FogDataBesideTheFogDll()
{
    char path[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameA(GetModuleHandleA("CoAGraphicsTest.dll"), path, MAX_PATH);
    const std::string module(path, length);
    return module.substr(0, module.find_last_of("\\/") + 1) + "fogdata.bin";
}

bool ClassicFogResolves(const FrameInputs& inputs, int& layers, int& noisyLayers)
{
    FogData data;
    AuthoredFog fog = {};
    const bool resolved = data.Load(FogDataBesideTheFogDll()) &&
                          data.Resolve(inputs.mapId, inputs.camPos, inputs.dayFraction, inputs.lightParams, fog);
    layers = fog.layerCount;
    noisyLayers = 0;
    for (int i = 0; i < fog.layerCount; ++i)
        noisyLayers += fog.layers[i].noise.presence > 0.0f ? 1 : 0;
    return resolved;
}

bool Measure(Harness& h, Timer& timer, const Config& config, const FrameInputs& inputs, Vec3 eye,
             std::vector<double>& samples)
{
    vf_test_set_config(&config);
    for (int frame = 0; frame < kWarmupFrames + kMeasuredFrames; ++frame)
    {
        h.BeginFrame();
        h.DrawScene(eye, inputs.cameraRelativeView, inputs.glProjection, inputs.viewport);
        const bool started = timer.Begin();
        const char* reason = "";
        const bool rendered = started && vf_test_render(&inputs, &reason);
        const bool ended = timer.End();
        h.dev->EndScene();
        double milliseconds = 0;
        if (!rendered || !ended || !timer.Resolve(milliseconds))
        {
            std::printf("performance measurement failed: %s\n", reason);
            return false;
        }
        if (frame >= kWarmupFrames)
            samples.push_back(milliseconds);
        if (FAILED(h.dev->Present(nullptr, nullptr, nullptr, nullptr)))
            return false;
    }
    return true;
}

void PrintTiming(int quality, const char* name, uint32_t pointLights, std::vector<double>& samples)
{
    std::sort(samples.begin(), samples.end());
    const double median = (samples[kMeasuredFrames / 2 - 1] + samples[kMeasuredFrames / 2]) * 0.5;
    const double p95 = samples[(kMeasuredFrames * 95 + 99) / 100 - 1];
    std::printf("%d,%s,%u,%.3f,%.3f\n", quality, name, pointLights, median, p95);
    std::fflush(stdout);
}

bool RenderUntimed(Harness& h, const FrameInputs& inputs, Vec3 eye, int frames)
{
    for (int frame = 0; frame < frames; ++frame)
    {
        h.BeginFrame();
        h.DrawScene(eye, inputs.cameraRelativeView, inputs.glProjection, inputs.viewport);
        const char* reason = "";
        const bool rendered = vf_test_render(&inputs, &reason) != 0;
        h.dev->EndScene();
        if (!rendered)
        {
            std::printf("pass measurement failed: %s\n", reason);
            return false;
        }
        if (FAILED(h.dev->Present(nullptr, nullptr, nullptr, nullptr)))
            return false;
    }
    return true;
}

bool MeasurePasses(Harness& h, const Config& config, const FrameInputs& inputs, Vec3 eye, FogPassTimes& times)
{
    vf_test_set_config(&config);
    for (int attempt = 0; attempt < kPassMeasurementAttempts; ++attempt)
    {
        if (!RenderUntimed(h, inputs, eye, kWarmupFrames))
            return false;
        vf_test_take_fog_pass_times(&times);
        if (!RenderUntimed(h, inputs, eye, kMeasuredFrames))
            return false;
        vf_test_take_fog_pass_times(&times);
        if (times.fog.frames >= kMeasuredFrames / 2)
            return true;
    }
    std::printf("pass measurement failed: the fog timer gave %u samples over %d frames\n", times.fog.frames,
                kMeasuredFrames);
    return false;
}

void PrintPassTimes(int quality, const char* name, uint32_t pointLights, const FogPassTimes& times)
{
    std::printf("%d,%s,%u", quality, name, pointLights);
    for (const GpuTime* time :
         {&times.fog, &times.march, &times.temporal, &times.sceneCopy, &times.surfaceLights, &times.composite})
    {
        if (time->frames > 0)
            std::printf(",%.3f", time->medianMs);
        else
            std::printf(",-");
    }
    std::printf(",%u\n", times.fog.frames);
    std::fflush(stdout);
}

Config ConfigFor(const PassCase& passCase, int quality)
{
    Config config;
    config.quality = quality;
    config.logLevel = kShippedLogLevel;
    config.overlay = false;
    config.dataMode = passCase.fog != FogSource::Derived ? 1 : 0;
    if (!passCase.surfaceLights)
    {
        config.surfaceLights = 0.0f;
        config.spellSurfaceLights = 0.0f;
    }
    return config;
}

void StreetProjection(float* projection)
{
    EngineGlDepthProjection(1.0f / std::tan(kFovY * 0.5f), 1920.0f / 1080.0f, kNear, kFar, projection);
}

struct UpsamplePaths
{
    size_t matchingTaps = 0;
    size_t betweenTaps = 0;
    size_t surroundingTaps = 0;
    size_t marchedAgain = 0;
    size_t pixels = 0;
};

UpsamplePaths CountUpsamplePaths(const Image& view)
{
    UpsamplePaths paths;
    for (UINT y = 0; y < view.h; ++y)
    {
        for (UINT x = 0; x < view.w; ++x)
        {
            const unsigned char* bgr = view.At(x, y);
            const bool blue = bgr[0] >= kPathChannelLit;
            const bool green = bgr[1] >= kPathChannelLit;
            paths.matchingTaps += blue && !green ? 1 : 0;
            paths.betweenTaps += green && !blue ? 1 : 0;
            paths.surroundingTaps += blue && green ? 1 : 0;
            paths.marchedAgain += bgr[2] >= kPathChannelLit ? 1 : 0;
        }
    }
    paths.pixels = static_cast<size_t>(view.w) * view.h;
    return paths;
}

bool RenderAndCapture(Harness& h, const Config& config, const FrameInputs& inputs, Vec3 eye, int settleFrames,
                      Image& image)
{
    vf_test_set_config(&config);
    if (!RenderUntimed(h, inputs, eye, settleFrames))
        return false;
    h.BeginFrame();
    h.DrawScene(eye, inputs.cameraRelativeView, inputs.glProjection, inputs.viewport);
    const char* reason = "";
    const bool rendered = vf_test_render(&inputs, &reason) != 0;
    if (rendered)
        image = Capture(h.dev);
    h.dev->EndScene();
    if (!rendered)
        std::printf("capture failed: %s\n", reason);
    return rendered && SUCCEEDED(h.dev->Present(nullptr, nullptr, nullptr, nullptr));
}

bool ShowUpsamplePathsWithImages(Harness& h, const std::wstring& outDir)
{
    CreateDirectoryW(outDir.c_str(), nullptr);
    float projection[16];
    StreetProjection(projection);
    const Street derivedStreet = StreetOn(kGameLikeWorldOffset);
    const Street harbourStreet = StreetOn(Sub(kHarbourEye, kEyeAboveStreet));
    int layers = 0;
    int noisyLayers = 0;
    const bool classic = ClassicFogResolves(
        StreetInputs(harbourStreet, FogSource::Classic, projection, kStreetViewport), layers, noisyLayers);
    std::printf("where the composite takes each pixel's fog from at 1920x1080 (DebugView=%d), percent of the "
                "viewport; images of the quality %d thicket cases in %ls\n",
                kUpsamplePathView, kImageQuality, outDir.c_str());
    std::printf("quality,case,point_lights,matching_taps,between_taps,surrounding_taps,marched_again\n");
    for (int quality = 1; quality <= 3; ++quality)
    {
        for (const PassCase& passCase : kPassCases)
        {
            const bool classicCase = passCase.fog != FogSource::Derived;
            if ((classicCase && !classic) || passCase.clientShadowMaps != kNoMaps || !passCase.surfaceLights)
                continue;
            const Street& street = classicCase ? harbourStreet : derivedStreet;
            FrameInputs inputs = StreetInputs(street, passCase.fog, projection, kStreetViewport);
            if (!AddPointLights(inputs, passCase.lights, street))
                return false;
            h.scene = SceneAlong(street, passCase.ground);
            Config config = ConfigFor(passCase, quality);
            Image composited;
            Image pathView;
            if (!RenderAndCapture(h, config, inputs, street.eye, kWarmupFrames, composited))
                return false;
            config.debugView = kUpsamplePathView;
            if (!RenderAndCapture(h, config, inputs, street.eye, 1, pathView))
                return false;
            const UpsamplePaths paths = CountUpsamplePaths(pathView);
            const double percent = 100.0 / static_cast<double>(paths.pixels);
            std::printf("%d,%s,%u,%.2f,%.2f,%.2f,%.2f\n", quality, passCase.name, inputs.localLights.pointLightCount,
                        paths.matchingTaps * percent, paths.betweenTaps * percent, paths.surroundingTaps * percent,
                        paths.marchedAgain * percent);
            std::fflush(stdout);
            if (quality == kImageQuality && passCase.ground == Ground::Thicket)
            {
                const std::string narrow = passCase.name;
                const std::wstring stem = outDir + L"\\" + std::wstring(narrow.begin(), narrow.end());
                if (!SavePng(stem + L".png", composited.w, composited.h, composited.bgra) ||
                    !SavePng(stem + L"-paths.png", pathView.w, pathView.h, pathView.bgra))
                {
                    std::printf("could not save %ls.png\n", stem.c_str());
                    return false;
                }
            }
        }
    }
    return true;
}

bool ShowUpsamplePaths(Harness& h, const std::wstring& outDir)
{
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool shown = ShowUpsamplePathsWithImages(h, outDir);
    CoUninitialize();
    return shown;
}

bool MeasurePassCases(Harness& h, const Street& derivedStreet, const Street& harbourStreet, bool classic,
                      const float* projection, const D3DVIEWPORT9& viewport, IDirect3DTexture9* clientShadowMap)
{
    std::printf("fog passes at LogLevel %d, the timers the game logs; the scene copy is the composite's, surface "
                "lights include the copy of their rectangle; maps4 cases have four open client shadow cascades "
                "of %u px; thicket cases stand blades %.2f yd wide and %.0f yd tall every %.1f yd across the "
                "street\n",
                kShippedLogLevel, surface_light_checks::kShadowMapSize, kBladeWidth, kBladeHeight, kBladeSpacing);
    std::printf("quality,case,point_lights,fog_ms,march_ms,temporal_ms,scene_copy_ms,surface_lights_ms,composite_ms,"
                "samples\n");
    for (int quality = 1; quality <= 3; ++quality)
    {
        for (const PassCase& passCase : kPassCases)
        {
            const bool classicCase = passCase.fog != FogSource::Derived;
            if (classicCase && !classic)
                continue;
            const Street& street = classicCase ? harbourStreet : derivedStreet;
            const Config config = ConfigFor(passCase, quality);
            FrameInputs inputs = StreetInputs(street, passCase.fog, projection, viewport);
            if (!AddPointLights(inputs, passCase.lights, street))
                return false;
            h.scene = SceneAlong(street, passCase.ground);
            const WorldShadowInputs clientShadows = surface_light_checks::ClientShadows(
                clientShadowMap, passCase.clientShadowMaps, surface_light_checks::kNoShadowingMap);
            vf_test_override_world_shadows(&clientShadows);
            FogPassTimes times;
            const bool measured = MeasurePasses(h, config, inputs, street.eye, times);
            vf_test_override_world_shadows(nullptr);
            if (!measured)
                return false;
            PrintPassTimes(quality, passCase.name, inputs.localLights.pointLightCount, times);
        }
    }
    return true;
}

bool MeasureGrading(Harness& h, Timer& timer, const Street& street, const float* projection,
                    const D3DVIEWPORT9& viewport)
{
    float curve[kGradingCurveEntries];
    forever_look_checks::SyntheticCurve(curve);
    const ForeverLookFrame look = forever_look_checks::GradingFrame(1.0f, curve);
    Config config;
    config.overlay = false;
    config.logLevel = kErrorLogLevel;
    config.colorGrading = 1.0f;
    vf_test_set_config(&config);
    vf_test_use_forever_look_frame(&look);
    const FrameInputs inputs = StreetInputs(street, FogSource::Derived, projection, viewport);
    h.scene = SceneAlong(street);
    std::vector<double> samples;
    for (int frame = 0; frame < kWarmupFrames + kMeasuredFrames; ++frame)
    {
        GradingStats before;
        GradingStats after;
        h.BeginFrame();
        h.DrawScene(street.eye, inputs.cameraRelativeView, inputs.glProjection, inputs.viewport);
        forever_look_checks::CaptureWorldViewport(h.dev, inputs.viewport);
        vf_test_forever_look_world_done();
        vf_test_grading_stats(&before);
        const bool started = timer.Begin();
        vf_test_hook_frame_end();
        const bool ended = timer.End();
        vf_test_grading_stats(&after);
        h.dev->EndScene();
        double milliseconds = 0;
        if (after.grades != before.grades + 1 || !started || !ended || !timer.Resolve(milliseconds))
        {
            std::printf("colour grading measurement failed\n");
            return false;
        }
        if (frame >= kWarmupFrames)
            samples.push_back(milliseconds);
        if (FAILED(h.dev->Present(nullptr, nullptr, nullptr, nullptr)))
            return false;
    }
    Config off = config;
    off.colorGrading = 0.0f;
    vf_test_set_config(&off);
    PrintTiming(0, "colour-grading", 0, samples);
    return true;
}

bool WarmUpGpuClocks(Harness& h, Timer& timer, const Street& street, const float* projection,
                     const D3DVIEWPORT9& viewport)
{
    Config config;
    config.quality = kHeaviestQuality;
    config.logLevel = kErrorLogLevel;
    config.overlay = false;
    config.dataMode = 0;
    FrameInputs inputs = StreetInputs(street, FogSource::Derived, projection, viewport);
    if (!AddFloodLights(inputs, street))
        return false;
    h.scene = SceneAlong(street);
    const ULONGLONG started = GetTickCount64();
    int frames = 0;
    do
    {
        std::vector<double> untimed;
        if (!Measure(h, timer, config, inputs, street.eye, untimed))
            return false;
        frames += kWarmupFrames + kMeasuredFrames;
    } while (GetTickCount64() - started < kGpuClockWarmupMs);
    std::printf("GPU clock warm-up: %d untimed frames of quality %d with flood8\n", frames, kHeaviestQuality);
    return true;
}

bool MeasureCases(Harness& h)
{
    Timer timer;
    if (!timer.Create(h.dev))
        return false;
    D3DADAPTER_IDENTIFIER9 adapter = {};
    D3DCAPS9 caps = {};
    h.d3d->GetAdapterIdentifier(0, 0, &adapter);
    h.dev->GetDeviceCaps(&caps);
    MultisamplingStatus multisampling;
    vf_test_multisampling(&multisampling);
    std::printf("1080p fog benchmark: %s; %s\n", adapter.Description, timer.Method());
    if (multisampling.method && *multisampling.method)
        std::printf("multisampling %dx kept, depth copied by %s\n", multisampling.samples, multisampling.method);
    else
        std::printf("multisampling off: %s\n", multisampling.off);
    std::printf("pixel shader slots %lu, executed instructions %lu; %d warmup and %d measured frames\n",
                caps.MaxPixelShader30InstructionSlots, caps.MaxPShaderInstructionsExecuted,
                kWarmupFrames, kMeasuredFrames);
    float projection[16];
    StreetProjection(projection);
    const D3DVIEWPORT9 viewport = kStreetViewport;
    const Street derivedStreet = StreetOn(kGameLikeWorldOffset);
    const Street harbourStreet = StreetOn(Sub(kHarbourEye, kEyeAboveStreet));

    FrameInputs described = StreetInputs(derivedStreet, FogSource::Derived, projection, viewport);
    if (!AddFloodLights(described, derivedStreet))
        return false;
    DescribeLights("flood8", described);
    described = StreetInputs(derivedStreet, FogSource::Derived, projection, viewport);
    if (!AddStreetLamps(described, derivedStreet, kAheadOfTheCamera))
        return false;
    DescribeLights("lamps8", described);
    described = StreetInputs(derivedStreet, FogSource::Derived, projection, viewport);
    if (!AddStreetLamps(described, derivedStreet, kBehindTheCamera))
        return false;
    DescribeLights("lamps8-behind", described);
    int classicLayers = 0;
    int noisyLayers = 0;
    const bool classic = ClassicFogResolves(StreetInputs(harbourStreet, FogSource::Classic, projection, viewport),
                                            classicLayers, noisyLayers);
    int stormLayers = 0;
    int noisyStormLayers = 0;
    ClassicFogResolves(StreetInputs(harbourStreet, FogSource::ClassicStorm, projection, viewport), stormLayers,
                       noisyStormLayers);
    if (classic)
        std::printf("classic: the street moved to the Stormwind harbour at 18:43, %d Classic fog layers (%d with "
                    "authored noise); in a full storm %d layers (%d with authored noise)\n",
                    classicLayers, noisyLayers, stormLayers, noisyStormLayers);
    else
        std::printf("classic cases skipped: fogdata.bin beside CoAGraphicsTest.dll does not resolve the harbour\n");

    if (!WarmUpGpuClocks(h, timer, derivedStreet, projection, viewport))
        return false;
    std::printf("quality,case,point_lights,median_ms,p95_ms\n");
    for (int quality = 1; quality <= 3; ++quality)
    {
        for (const BenchmarkCase& benchmark : kCases)
        {
            const bool classicCase = benchmark.fog != FogSource::Derived;
            if (classicCase && !classic)
                continue;
            const Street& street = classicCase ? harbourStreet : derivedStreet;
            Config config;
            config.quality = quality;
            config.logLevel = benchmark.logLevel;
            config.overlay = false;
            config.dataMode = classicCase ? 1 : 0;
            config.lightShafts = benchmark.lightShafts;
            config.temporal = benchmark.temporal;
            FrameInputs inputs = StreetInputs(street, benchmark.fog, projection, viewport);
            if (!AddPointLights(inputs, benchmark.lights, street))
                return false;
            h.scene = SceneAlong(street);
            std::vector<double> samples;
            if (!Measure(h, timer, config, inputs, street.eye, samples))
                return false;
            PrintTiming(quality, benchmark.name, inputs.localLights.pointLightCount, samples);
        }
    }
    IDirect3DTexture9* const clientShadowMap = surface_light_checks::CreateClientShadowMap(h.dev);
    const bool passesMeasured =
        clientShadowMap &&
        MeasurePassCases(h, derivedStreet, harbourStreet, classic, projection, viewport, clientShadowMap);
    if (clientShadowMap)
        clientShadowMap->Release();
    return passesMeasured && MeasureGrading(h, timer, derivedStreet, projection, viewport);
}

constexpr uint32_t kNightAmbient = 0xFF122636;
constexpr uint32_t kNightDirect = 0xFF40546A;
constexpr float kCharacterAhead = 14.7f;
constexpr float kSpellColor[3] = {0.66f, 0.52f, 0.9f};
constexpr float kSpellCutoffShare = 1.0f / kLocalPointLightContributionCutoff - 1.0f;
constexpr float kShieldReach = 8.0f;
constexpr float kSpellRingRadius = 4.0f;
constexpr float kSpellHeight = 1.0f;
constexpr float kSpreadNearest = 15.0f;
constexpr float kSpreadFarthest = 40.0f;
constexpr float kSpreadSide = 5.0f;
constexpr uint32_t kSpellCounts[] = {0, 2, 4, 6, 8};
constexpr uint32_t kMostSpellsMeasured = 8;
constexpr uint32_t kCostLampCounts[] = {0, 8};

enum class SpellPlacement
{
    Stacked,
    Spread,
};

struct SpellSize
{
    const char* name;
    float reach;
};

constexpr SpellSize kSpellSizes[] = {{"shield", kShieldReach}, {"large", kSpellLightMaxReach}};
constexpr SpellPlacement kSpellPlacements[] = {SpellPlacement::Stacked, SpellPlacement::Spread};

const char* PlacementName(SpellPlacement placement)
{
    return placement == SpellPlacement::Stacked ? "stacked" : "spread";
}

Vec3 CharacterPoint(const Street& street)
{
    const Vec3 forward = Norm(Sub(street.at, street.eye));
    const Vec3 ahead = Add(street.eye, Scaled(forward, kCharacterAhead));
    return {ahead.x, ahead.y, street.ground.z};
}

Vec3 SpellPosition(const Street& street, SpellPlacement placement, uint32_t index)
{
    const Vec3 forward = Norm(Sub(street.at, street.eye));
    const Vec3 right = Norm(Cross(forward, kWorldUp));
    const Vec3 lift = {0, 0, kSpellHeight};
    if (placement == SpellPlacement::Stacked)
    {
        const Vec3 character = Add(CharacterPoint(street), lift);
        if (index == 0)
            return character;
        const float angle = 2.0f * kPi * (index - 1) / (kMostSpellsMeasured - 1);
        return Add(character, Add(Scaled(forward, kSpellRingRadius * std::cos(angle)),
                                  Scaled(right, kSpellRingRadius * std::sin(angle))));
    }
    const float ahead = kSpreadNearest + (kSpreadFarthest - kSpreadNearest) * index / (kMostSpellsMeasured - 1);
    const float side = (index % 2 == 0) ? -kSpreadSide : kSpreadSide;
    const Vec3 onGround = Add(street.eye, Add(Scaled(forward, ahead), Scaled(right, side)));
    return {onGround.x, onGround.y, street.ground.z + kSpellHeight};
}

bool BoundSpellLight(const FrameInputs& inputs, const Config& config, Vec3 position, float reach,
                     LocalPointLight& bound)
{
    LocalPointLight light = {};
    light.position[0] = position.x;
    light.position[1] = position.y;
    light.position[2] = position.z;
    std::memcpy(light.color, kSpellColor, sizeof(light.color));
    light.attenuation[0] = 1.0f;
    light.attenuation[2] = kSpellCutoffShare / (reach * reach);
    light.source = LocalLightSource::Spell;
    LocalLightInputs alone;
    if (!engine::SelectLocalPointLight(alone, light, inputs.camPos, LocalLightUpload(config, inputs.mapId)) ||
        alone.pointLightCount != 1)
        return false;
    bound = alone.pointLights[0];
    return true;
}

bool SpellCostInputs(const Street& street, const float* projection, const D3DVIEWPORT9& viewport,
                     const Config& config, uint32_t lamps, const SpellSize& size, SpellPlacement placement,
                     uint32_t spells, FrameInputs& inputs)
{
    inputs = StreetInputs(street, FogSource::Derived, projection, viewport);
    inputs.ambientColor = kNightAmbient;
    inputs.directColor = kNightDirect;
    const Vec3 character = CharacterPoint(street);
    inputs.cameraFocus[0] = character.x;
    inputs.cameraFocus[1] = character.y;
    inputs.cameraFocus[2] = character.z;
    if (lamps > 0 && !AddElwynnLamps(inputs, street, kAheadOfTheCamera))
        return false;
    if (inputs.localLights.pointLightCount != lamps)
        return false;
    for (uint32_t i = 0; i < spells; ++i)
    {
        LocalPointLight bound;
        if (inputs.localLights.pointLightCount >= kMaxUploadedLights ||
            !BoundSpellLight(inputs, config, SpellPosition(street, placement, i), size.reach, bound))
            return false;
        inputs.localLights.pointLights[inputs.localLights.pointLightCount++] = bound;
    }
    return true;
}

Config SpellCostConfig(int quality)
{
    Config config;
    config.quality = quality;
    config.logLevel = kShippedLogLevel;
    config.overlay = false;
    config.dataMode = 0;
    config.spellLights = true;
    return config;
}

float Milliseconds(const GpuTime& time)
{
    return time.frames > 0 ? time.medianMs : 0.0f;
}

float FogShare(const FogPassTimes& times)
{
    return Milliseconds(times.march) + Milliseconds(times.temporal) + Milliseconds(times.composite);
}

float SurfaceShare(const FogPassTimes& times)
{
    return Milliseconds(times.surfaceLights) + Milliseconds(times.sceneCopy);
}

struct SpellCostRow
{
    uint32_t spells;
    bool inFog;
    uint32_t pointLights;
};

void PrintSpellCostRow(int quality, uint32_t lamps, const SpellSize& size, SpellPlacement placement,
                       const SpellCostRow& row, const FogPassTimes& times, const FogPassTimes& base, float noise)
{
    const uint32_t spells = row.spells;
    std::printf("%d,%u,%u,%s,%s,%d,%u", quality, lamps, spells, size.name, PlacementName(placement), row.inFog ? 1 : 0,
                row.pointLights);
    for (const GpuTime* time :
         {&times.fog, &times.march, &times.temporal, &times.sceneCopy, &times.surfaceLights, &times.composite})
    {
        if (time->frames > 0)
            std::printf(",%.3f", time->medianMs);
        else
            std::printf(",-");
    }
    const float added = Milliseconds(times.fog) - Milliseconds(base.fog);
    if (spells == 0)
        std::printf(",0,-");
    else if (std::fabs(added) <= noise)
        std::printf(",within noise,within noise");
    else
        std::printf(",%.3f,%.3f", added, added / spells);
    std::printf(",%.3f,%.3f,%u\n", FogShare(times) - FogShare(base), SurfaceShare(times) - SurfaceShare(base),
                times.fog.frames);
    std::fflush(stdout);
}

void DescribeSpellLightSets(const Street& street, const float* projection, const D3DVIEWPORT9& viewport)
{
    const Config config = SpellCostConfig(Config{}.quality);
    std::printf("night light: ambient %08X, direct %08X; character %.1f yd ahead of the eye on the ground; spell "
                "colour %.2f %.2f %.2f at SpellLightIntensity %.2f\n",
                kNightAmbient, kNightDirect, kCharacterAhead, kSpellColor[0], kSpellColor[1], kSpellColor[2],
                config.spellLightIntensity);
    for (const SpellSize& size : kSpellSizes)
        for (SpellPlacement placement : kSpellPlacements)
        {
            FrameInputs inputs;
            if (!SpellCostInputs(street, projection, viewport, config, 0, size, placement, kMostSpellsMeasured,
                                 inputs))
                continue;
            char name[64];
            std::snprintf(name, sizeof(name), "%s %s, nominal reach %.0f yd", size.name, PlacementName(placement),
                          size.reach);
            DescribeLights(name, inputs);
        }
    FrameInputs lamps = StreetInputs(street, FogSource::Derived, projection, viewport);
    if (AddElwynnLamps(lamps, street, kAheadOfTheCamera))
        DescribeLights("lamps8 (Elwynn)", lamps);
}

std::string LoadedD3d9()
{
    char path[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameA(GetModuleHandleA("d3d9.dll"), path, MAX_PATH);
    return std::string(path, length);
}

struct SpellCostKey
{
    int quality;
    uint32_t lamps;
    const SpellSize* size;
    SpellPlacement placement;
};

struct SpellCostSeries
{
    float added[std::size(kSpellCounts)] = {};
    float surfacesOnly[std::size(kSpellCounts)] = {};
    float noise = 0.0f;
};

bool MeasureSpellCostSeries(Harness& h, const Street& street, const float* projection, const D3DVIEWPORT9& viewport,
                            const SpellCostKey& key, SpellCostSeries& series)
{
    const Config config = SpellCostConfig(key.quality);
    Config outOfTheFog = config;
    outOfTheFog.spellLightsInFog = false;
    FogPassTimes base;
    FogPassTimes again;
    FrameInputs inputs;
    if (!SpellCostInputs(street, projection, viewport, config, key.lamps, *key.size, key.placement, 0, inputs) ||
        !MeasurePasses(h, config, inputs, street.eye, base) || !MeasurePasses(h, config, inputs, street.eye, again))
        return false;
    series.noise = std::fabs(Milliseconds(base.fog) - Milliseconds(again.fog));
    const SpellCostRow none = {0, true, inputs.localLights.pointLightCount};
    PrintSpellCostRow(key.quality, key.lamps, *key.size, key.placement, none, base, base, series.noise);
    PrintSpellCostRow(key.quality, key.lamps, *key.size, key.placement, none, again, base, series.noise);
    for (size_t i = 0; i < std::size(kSpellCounts); ++i)
    {
        const uint32_t spells = kSpellCounts[i];
        if (spells == 0)
            continue;
        FogPassTimes times;
        FogPassTimes surfaceTimes;
        if (!SpellCostInputs(street, projection, viewport, config, key.lamps, *key.size, key.placement, spells,
                             inputs) ||
            !MeasurePasses(h, config, inputs, street.eye, times) ||
            !MeasurePasses(h, outOfTheFog, inputs, street.eye, surfaceTimes))
            return false;
        const uint32_t pointLights = inputs.localLights.pointLightCount;
        PrintSpellCostRow(key.quality, key.lamps, *key.size, key.placement, {spells, true, pointLights}, times, base,
                          series.noise);
        PrintSpellCostRow(key.quality, key.lamps, *key.size, key.placement, {spells, false, pointLights},
                          surfaceTimes, base, series.noise);
        series.added[i] = Milliseconds(times.fog) - Milliseconds(base.fog);
        series.surfacesOnly[i] = Milliseconds(surfaceTimes.fog) - Milliseconds(base.fog);
    }
    return true;
}

bool MeasureSpellLightCost(Harness& h)
{
    Timer timer;
    if (!timer.Create(h.dev))
        return false;
    D3DADAPTER_IDENTIFIER9 adapter = {};
    D3DCAPS9 caps = {};
    h.d3d->GetAdapterIdentifier(0, 0, &adapter);
    h.dev->GetDeviceCaps(&caps);
    std::printf("1080p spell light cost: %s; d3d9.dll %s; %s\n", adapter.Description, LoadedD3d9().c_str(),
                timer.Method());
    std::printf("pixel shader slots %lu, executed instructions %lu; %d warmup and %d measured frames per case\n",
                caps.MaxPixelShader30InstructionSlots, caps.MaxPShaderInstructionsExecuted, kWarmupFrames,
                kMeasuredFrames);
    float projection[16];
    StreetProjection(projection);
    const D3DVIEWPORT9 viewport = kStreetViewport;
    const Street street = StreetOn(kGameLikeWorldOffset);
    DescribeSpellLightSets(street, projection, viewport);
    h.scene = SceneAlong(street);
    if (!WarmUpGpuClocks(h, timer, street, projection, viewport))
        return false;
    h.scene = SceneAlong(street);
    std::printf("quality,lamps,spells,size,placement,spells_in_fog,point_lights,fog_ms,march_ms,temporal_ms,"
                "scene_copy_ms,"
                "surface_lights_ms,composite_ms,added_ms,added_per_spell_ms,fog_share_added_ms,"
                "surface_share_added_ms,samples\n");
    const int defaultQuality = Config{}.quality;
    std::string summary;
    for (int quality = 1; quality <= 3; ++quality)
        for (uint32_t lamps : kCostLampCounts)
            for (const SpellSize& size : kSpellSizes)
                for (SpellPlacement placement : kSpellPlacements)
                {
                    SpellCostSeries series;
                    if (!MeasureSpellCostSeries(h, street, projection, viewport, {quality, lamps, &size, placement},
                                                series))
                        return false;
                    if (quality != defaultQuality || lamps != kMaxLampLights || placement != SpellPlacement::Stacked)
                        continue;
                    const float* added = series.added;
                    const float* surfacesOnly = series.surfacesOnly;
                    char line[384];
                    std::snprintf(line, sizeof(line),
                                  "  lamps8 %s stacked: +%.3f / +%.3f / +%.3f / +%.3f ms at 2 / 4 / 6 / 8 spells, "
                                  "SpellLightsInFog=0 +%.3f / +%.3f / +%.3f / +%.3f ms (noise %.3f ms)\n",
                                  size.name, added[1], added[2], added[3], added[4], surfacesOnly[1],
                                  surfacesOnly[2], surfacesOnly[3], surfacesOnly[4], series.noise);
                    summary += line;
                }
    std::printf("quality %d (default), fog pass time added by spell lights:\n%s", defaultQuality, summary.c_str());
    return true;
}

constexpr uint32_t kShadowCostSpells = 4;
constexpr UINT kGrassMapSizes[] = {512, 1024};
constexpr int kMapPixelSteps[] = {0, 8, 16};
constexpr int kTracePixelSteps = 64;
constexpr int kTraceGateDivisors[] = {1024, 256, 128, 64, 32, 16};
constexpr float kDensePatchHalfSide = 6.5f;
constexpr float kDensePatchSpacing = 0.25f;
constexpr float kDenseBladeWidth = 0.12f;
constexpr float kDenseBladeHeight = 0.6f;
constexpr int kSplitPairs = 16;
constexpr Vec3 kAbsolute = {0, 0, 0};
constexpr float kSpellShadowClearYards = 1.5f;
constexpr uint32_t kShadowCostUnits[] = {0, 4, 8};
constexpr float kNearestCostUnit = 2.5f;
constexpr float kCostUnitSpacing = 0.5f;
constexpr float kCostUnitRadius = 0.4f;
constexpr float kCostUnitHeight = 2.0f;

enum class ShadowGround
{
    Street,
    Thicket,
    Dense,
};

constexpr ShadowGround kShadowCostGrounds[] = {ShadowGround::Street, ShadowGround::Thicket, ShadowGround::Dense};

const char* ShadowGroundName(ShadowGround ground)
{
    return ground == ShadowGround::Street ? "street" : (ground == ShadowGround::Thicket ? "thicket" : "dense");
}

void AddDensePatch(std::vector<SceneVertex>& scene, Vec3 centre)
{
    for (float x = -kDensePatchHalfSide; x < kDensePatchHalfSide; x += kDensePatchSpacing)
        for (float y = -kDensePatchHalfSide; y < kDensePatchHalfSide; y += kDensePatchSpacing)
        {
            const Vec3 root = {centre.x + x, centre.y + y, centre.z};
            AddQuad(scene, root, {root.x, root.y + kDenseBladeWidth, root.z},
                    {root.x, root.y + kDenseBladeWidth, root.z + kDenseBladeHeight},
                    {root.x, root.y, root.z + kDenseBladeHeight}, kBladeColor, kAbsolute);
        }
}

std::vector<SceneVertex> ShadowCostScene(const Street& street, ShadowGround ground)
{
    const Ground under = ground == ShadowGround::Street ? Ground::Street : Ground::Thicket;
    std::vector<SceneVertex> scene = SceneAlong(street, under);
    if (ground == ShadowGround::Dense)
        AddDensePatch(scene, CharacterPoint(street));
    return scene;
}

std::vector<float> CastersNear(const std::vector<SceneVertex>& scene, size_t firstCaster, Vec3 centre, float reach)
{
    std::vector<float> positions;
    for (size_t i = firstCaster; i + 2 < scene.size(); i += 3)
    {
        const float dx = scene[i].x - centre.x;
        const float dy = scene[i].y - centre.y;
        if (dx * dx + dy * dy > reach * reach)
            continue;
        for (size_t corner = i; corner < i + 3; ++corner)
            positions.insert(positions.end(), {scene[corner].x, scene[corner].y, scene[corner].z});
    }
    return positions;
}

Config SpellShadowConfig(bool shadows, int pixelSteps, bool grassMap)
{
    Config config = SpellCostConfig(Config{}.quality);
    config.spellLightShadows = shadows;
    config.spellShadowPixelSteps = pixelSteps;
    config.spellGrassShadowMap = grassMap;
    return config;
}

constexpr int kShadowMeasurementRetries = 3;

bool MeasureShadowPasses(Harness& h, const Config& config, const FrameInputs& inputs, Vec3 eye, FogPassTimes& times)
{
    for (int retry = 0; retry < kShadowMeasurementRetries; ++retry)
        if (MeasurePasses(h, config, inputs, eye, times))
            return true;
    return false;
}

std::vector<WaterContact> UnitsAround(Vec3 centre, uint32_t count)
{
    std::vector<WaterContact> units(count);
    for (uint32_t i = 0; i < count; ++i)
    {
        const float angle = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(std::max(count, 1u));
        const float distance = kNearestCostUnit + kCostUnitSpacing * static_cast<float>(i);
        units[i].guid = i + 1;
        units[i].position[0] = centre.x + distance * std::cos(angle);
        units[i].position[1] = centre.y + distance * std::sin(angle);
        units[i].position[2] = centre.z;
        units[i].radius = kCostUnitRadius;
        units[i].height = kCostUnitHeight;
    }
    return units;
}

struct ShadowCostRow
{
    ShadowGround ground;
    const SpellSize* size;
    const char* mode;
    UINT mapSize;
    size_t casterVertices;
};

void PrintSpellShadowRow(const ShadowCostRow& row, const FogPassTimes& times)
{
    std::printf("%s,%s,%s,%u,%zu,%.3f,%.3f,%.3f,%u\n", ShadowGroundName(row.ground), row.size->name, row.mode,
                row.mapSize, row.casterVertices, Milliseconds(times.fog), Milliseconds(times.surfaceLights),
                Milliseconds(times.grassMap), times.fog.frames);
    std::fflush(stdout);
}

bool MeasureSpellShadowModes(Harness& h, const Street& street, const float* projection, const D3DVIEWPORT9& viewport,
                             ShadowGround ground, size_t firstCaster, const SpellSize& size)
{
    FrameInputs inputs;
    if (!SpellCostInputs(street, projection, viewport, SpellShadowConfig(false, 0, false), kMaxLampLights, size,
                         SpellPlacement::Stacked, kShadowCostSpells, inputs))
        return false;
    const std::vector<float> casters = CastersNear(h.scene, firstCaster, CharacterPoint(street), size.reach);
    const unsigned casterVertices = static_cast<unsigned>(casters.size() / 3);
    vf_test_spell_grass_casters(casters.data(), casterVertices);
    FogPassTimes times;
    if (!MeasureShadowPasses(h, SpellShadowConfig(false, 0, false), inputs, street.eye, times))
        return false;
    PrintSpellShadowRow({ground, &size, "off", 0, casterVertices}, times);
    for (int divisor : kTraceGateDivisors)
    {
        Config config = SpellShadowConfig(true, kTracePixelSteps, false);
        config.spellShadowFaintestLight = 1.0f / static_cast<float>(divisor);
        if (!MeasureShadowPasses(h, config, inputs, street.eye, times))
            return false;
        const std::string mode = "trace64/" + std::to_string(divisor);
        PrintSpellShadowRow({ground, &size, mode.c_str(), 0, casterVertices}, times);
    }
    for (uint32_t units : kShadowCostUnits)
    {
        const std::vector<WaterContact> ring = UnitsAround(CharacterPoint(street), units);
        FrameInputs among = inputs;
        among.shadowUnits = {};
        among.shadowUnits.count = units;
        std::copy(ring.begin(), ring.end(), among.shadowUnits.contacts);
        const bool measured =
            MeasureShadowPasses(h, SpellShadowConfig(true, kTracePixelSteps, false), among, street.eye, times);
        if (!measured)
            return false;
        const std::string mode = "trace64+" + std::to_string(units) + "units";
        PrintSpellShadowRow({ground, &size, mode.c_str(), 0, casterVertices}, times);
    }
    for (UINT mapSize : kGrassMapSizes)
    {
        const UINT shipped = vf_test_spell_grass_map_size(mapSize);
        for (int steps : kMapPixelSteps)
        {
            const Config config = SpellShadowConfig(true, steps, true);
            const bool measured = MeasureShadowPasses(h, config, inputs, street.eye, times);
            if (!measured)
            {
                vf_test_spell_grass_map_size(shipped);
                return false;
            }
            const std::string mode = "map+" + std::to_string(steps);
            PrintSpellShadowRow({ground, &size, mode.c_str(), mapSize, casterVertices}, times);
        }
        vf_test_spell_grass_map_size(shipped);
    }
    vf_test_spell_grass_casters(nullptr, 0);
    return true;
}

std::vector<std::vector<SceneVertex>> SceneSlices(const std::vector<SceneVertex>& scene, int slices)
{
    std::vector<std::vector<SceneVertex>> sliced(slices);
    const size_t triangles = scene.size() / 3;
    for (int slice = 0; slice < slices; ++slice)
        sliced[slice].assign(scene.begin() + triangles * slice / slices * 3,
                             scene.begin() + triangles * (slice + 1) / slices * 3);
    return sliced;
}

bool MeasureSplitFrame(Harness& h, Timer& timer, const FrameInputs& inputs, Vec3 eye, SpellGrassShadowMap& map,
                       const SpellGrassLight& light, const std::vector<float>& casters, int pairs, double& median)
{
    const std::vector<SceneVertex> whole = h.scene;
    const std::vector<std::vector<SceneVertex>> slices = SceneSlices(whole, kSplitPairs);
    const size_t triangles = casters.size() / 9;
    std::vector<std::vector<float>> parts(pairs);
    for (int part = 0; part < pairs; ++part)
        parts[part].assign(casters.begin() + triangles * part / pairs * 9,
                           casters.begin() + triangles * (part + 1) / pairs * 9);
    std::vector<double> samples;
    bool ok = true;
    for (int frame = 0; ok && frame < kWarmupFrames + kMeasuredFrames; ++frame)
    {
        h.BeginFrame();
        ok = timer.Begin();
        for (int slice = 0; ok && slice < kSplitPairs; ++slice)
        {
            if (slice < pairs)
            {
                ok = map.Begin(h.dev, light, static_cast<unsigned>(frame));
                map.DrawCasters(h.dev, parts[slice]);
                map.End(h.dev);
            }
            h.scene = slices[slice];
            h.DrawScene(eye, inputs.cameraRelativeView, inputs.glProjection, inputs.viewport);
        }
        ok = ok && timer.End();
        h.dev->EndScene();
        double milliseconds = 0.0;
        ok = ok && timer.Resolve(milliseconds) && SUCCEEDED(h.dev->Present(nullptr, nullptr, nullptr, nullptr));
        if (ok && frame >= kWarmupFrames)
            samples.push_back(milliseconds);
    }
    h.scene = whole;
    if (!ok)
        return false;
    std::sort(samples.begin(), samples.end());
    median = (samples[kMeasuredFrames / 2 - 1] + samples[kMeasuredFrames / 2]) * 0.5;
    return true;
}

bool MeasureGrassMapSwitches(Harness& h, Timer& timer, const Street& street, const float* projection,
                             const D3DVIEWPORT9& viewport, size_t firstCaster)
{
    const SpellSize& large = kSpellSizes[1];
    FrameInputs inputs;
    if (!SpellCostInputs(street, projection, viewport, SpellShadowConfig(false, 0, false), kMaxLampLights, large,
                         SpellPlacement::Stacked, kShadowCostSpells, inputs))
        return false;
    const Vec3 character = CharacterPoint(street);
    const SpellGrassLight light = {{character.x, character.y, character.z + kSpellHeight}, large.reach,
                                   kSpellShadowClearYards};
    const std::vector<float> casters = CastersNear(h.scene, firstCaster, character, large.reach);
    SpellGrassShadowMap map;
    double together = 0.0;
    double split = 0.0;
    double togetherAgain = 0.0;
    if (!MeasureSplitFrame(h, timer, inputs, street.eye, map, light, casters, 1, together) ||
        !MeasureSplitFrame(h, timer, inputs, street.eye, map, light, casters, kSplitPairs, split) ||
        !MeasureSplitFrame(h, timer, inputs, street.eye, map, light, casters, 1, togetherAgain))
        return false;
    std::printf("split: dense ground scene drawn in %d slices, %zu caster vertices into a %u map; frame median %.3f / "
                "%.3f ms with the casters in 1 Begin/End pair, %.3f ms in %d pairs interleaved: %.4f ms per extra "
                "pair\n",
                kSplitPairs, casters.size() / 3, map.Size(), together, togetherAgain, split, kSplitPairs,
                (split - 0.5 * (together + togetherAgain)) / (kSplitPairs - 1));
    return true;
}

bool MeasureSpellShadowCost(Harness& h)
{
    Timer timer;
    if (!timer.Create(h.dev))
        return false;
    D3DADAPTER_IDENTIFIER9 adapter = {};
    h.d3d->GetAdapterIdentifier(0, 0, &adapter);
    std::printf("1080p spell shadow cost: %s; d3d9.dll %s; %s; %u lamps and %u stacked spells, quality %d, spell "
                "reach cap %.0f yd; dense patch %.1f yd square at %.2f yd spacing\n",
                adapter.Description, LoadedD3d9().c_str(), timer.Method(), kMaxLampLights, kShadowCostSpells,
                Config{}.quality, kSpellLightMaxReach, 2.0f * kDensePatchHalfSide, kDensePatchSpacing);
    float projection[16];
    StreetProjection(projection);
    const D3DVIEWPORT9 viewport = kStreetViewport;
    const Street street = StreetOn(kGameLikeWorldOffset);
    const size_t firstCaster = BuildScene().size();
    h.scene = SceneAlong(street);
    if (!WarmUpGpuClocks(h, timer, street, projection, viewport))
        return false;
    std::printf("ground,size,mode,map_size,caster_vertices,fog_ms,surface_lights_ms,map_ms,samples\n");
    for (ShadowGround ground : kShadowCostGrounds)
    {
        h.scene = ShadowCostScene(street, ground);
        for (const SpellSize& size : kSpellSizes)
            if (!MeasureSpellShadowModes(h, street, projection, viewport, ground, firstCaster, size))
                return false;
    }
    h.scene = ShadowCostScene(street, ShadowGround::Dense);
    return MeasureGrassMapSwitches(h, timer, street, projection, viewport, firstCaster);
}
}

int RunPerformance(D3DMULTISAMPLE_TYPE samples, const std::function<bool(Harness&)>& measure)
{
    WNDCLASSW windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcW;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = L"vfog_performance";
    RegisterClassW(&windowClass);
    Harness h;
    h.window = CreateWindowW(windowClass.lpszClassName, L"vfog performance", WS_OVERLAPPEDWINDOW,
                             0, 0, 1920, 1080, nullptr, nullptr, windowClass.hInstance, nullptr);
    HMODULE module = LoadLibraryA("d3d9.dll");
    const auto create = module ?
        reinterpret_cast<IDirect3D9*(WINAPI*)(UINT)>(GetProcAddress(module, "Direct3DCreate9")) : nullptr;
    Config initial;
    initial.overlay = false;
    initial.logLevel = performance_scene::kErrorLogLevel;
    vf_test_set_config(&initial);
    if (h.window && create)
        h.d3d = vf_test_wrap_direct3d9(create, D3D_SDK_VERSION);
    h.pp.Windowed = TRUE;
    h.pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    h.pp.BackBufferWidth = 1920;
    h.pp.BackBufferHeight = 1080;
    h.pp.BackBufferFormat = D3DFMT_X8R8G8B8;
    h.pp.EnableAutoDepthStencil = TRUE;
    h.pp.AutoDepthStencilFormat = kClientDepthFormat;
    h.pp.MultiSampleType = samples;
    h.pp.hDeviceWindow = h.window;
    h.pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    const DWORD flags = D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_PUREDEVICE | D3DCREATE_FPU_PRESERVE;
    bool completed = false;
    if (h.d3d && SUCCEEDED(h.d3d->CreateDevice(0, D3DDEVTYPE_HAL, h.window, flags, &h.pp, &h.dev)) && h.dev)
        completed = measure(h);
    if (h.dev)
        h.dev->Release();
    if (h.d3d)
        h.d3d->Release();
    if (module)
        FreeLibrary(module);
    if (h.window)
        DestroyWindow(h.window);
    UnregisterClassW(windowClass.lpszClassName, windowClass.hInstance);
    return completed ? 0 : 1;
}
