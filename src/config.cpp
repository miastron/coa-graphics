#include "config.h"

#include "engine_lights.h"
#include "ini_section.h"
#include "log.h"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
constexpr const char* kSection = "CoAGraphics";
constexpr unsigned kMaxFunctionKey = 24;

struct IntSetting
{
    const char* key;
    int Config::*value;
    int lo;
    int hi;
};

struct FloatSetting
{
    const char* key;
    float Config::*value;
    float lo;
    float hi;
};

struct BoolSetting
{
    const char* key;
    bool Config::*value;
};

const IntSetting kIntSettings[] = {
    {"Quality", &Config::quality, 1, 3},     {"StockFog", &Config::stockFog, 0, 1},
    {"DataMode", &Config::dataMode, 0, 1},   {"ColorSpace", &Config::colorSpace, 0, 1},
    {"DebugView", &Config::debugView, 0, 4}, {"LogLevel", &Config::logLevel, 0, 2},
    {"ClassicPhase", &Config::classicPhase, 0, 1},
    {"OutlandClassicFog", &Config::outlandClassicFog, 0, 1},
    {"NorthrendClassicFog", &Config::northrendClassicFog, 0, 1},
    {"SpellLightSlots", &Config::spellLightSlots, 0, static_cast<int>(kMaxSpellLights)},
    {"SpellShadowPixelSteps", &Config::spellShadowPixelSteps, 0, 64},
    {"SpellShadowSpacedTaps", &Config::spellShadowSpacedTaps, 1, 12},
};

const IntSetting kLookIntSettings[] = {
    {"ForeverGlow", &Config::foreverGlow, 0, 1},
};

const FloatSetting kLookFloatSettings[] = {
    {"ColorGrading", &Config::colorGrading, 0.0f, 1.0f},
};

const IntSetting kImageIntSettings[] = {
    {"AnisotropicFiltering", &Config::anisotropicFiltering, 0, 16},
};

const FloatSetting kImageFloatSettings[] = {
    {"Sharpening", &Config::sharpening, 0.0f, 1.0f},
    {"Bloom", &Config::bloom, 0.0f, 1.0f},
};

const IntSetting kWaterIntSettings[] = {
    {"WaterQuality", &Config::waterQuality, 1, 3},
    {"WaterWaveRate", &Config::waterWaveRate, 0, 120},
    {"WaterDebugView", &Config::waterDebugView, 0, 6},
};

const FloatSetting kFloatSettings[] = {
    {"Density", &Config::density, 0.0f, 10.0f},
    {"AzerothDensity", &Config::azerothDensity, 0.0f, 10.0f},
    {"OutlandDensity", &Config::outlandDensity, 0.0f, 10.0f},
    {"NorthrendDensity", &Config::northrendDensity, 0.0f, 10.0f},
    {"TBCStartDensity", &Config::tbcStartDensity, 0.0f, 10.0f},
    {"AzerothSkyColor", &Config::azerothSkyColor, 0.0f, 1.0f},
    {"OutlandSkyColor", &Config::outlandSkyColor, 0.0f, 1.0f},
    {"NorthrendSkyColor", &Config::northrendSkyColor, 0.0f, 1.0f},
    {"TBCStartSkyColor", &Config::tbcStartSkyColor, 0.0f, 1.0f},
    {"AzerothLocalLights", &Config::azerothLocalLights, 0.0f, kRegionLocalLightsMax},
    {"OutlandLocalLights", &Config::outlandLocalLights, 0.0f, kRegionLocalLightsMax},
    {"NorthrendLocalLights", &Config::northrendLocalLights, 0.0f, kRegionLocalLightsMax},
    {"TBCStartLocalLights", &Config::tbcStartLocalLights, 0.0f, kRegionLocalLightsMax},
    {"Haze", &Config::haze, 0.0f, 10.0f},
    {"GroundFog", &Config::groundFog, 0.0f, 10.0f},
    {"FarFog", &Config::farFog, 0.0f, 10.0f},
    {"SunScatter", &Config::sunScatter, 0.0f, 10.0f},
    {"MoonScatter", &Config::moonScatter, 0.0f, 10.0f},
    {"Ambient", &Config::ambient, 0.0f, 10.0f},
    {"Exposure", &Config::exposure, 0.0f, 10.0f},
    {"ClassicExposure", &Config::classicExposure, 0.0f, 10.0f},
    {"LocalLightIntensity", &Config::localLightIntensity, 0.0f, 8.0f},
    {"LocalLightPhase", &Config::localLightPhase, -0.9f, 0.9f},
    {"SpellLightIntensity", &Config::spellLightIntensity, 0.0f, 8.0f},
    {"SurfaceLights", &Config::surfaceLights, 0.0f, 2.0f},
    {"SpellSurfaceLights", &Config::spellSurfaceLights, 0.0f, 2.0f},
    {"InteriorDensity", &Config::interiorDensity, 0.0f, 1.0f},
    {"InteriorFarFog", &Config::interiorFarFog, 0.0f, 1.0f},
    {"NoiseAmount", &Config::noiseAmount, 0.0f, 1.0f},
    {"NoiseScale", &Config::noiseScale, 0.001f, 1.0f},
    {"NoiseWindSpeed", &Config::noiseWindSpeed, 0.0f, 10.0f},
    {"GodRays", &Config::godRays, 0.0f, 4.0f},
    {"FarClipMax", &Config::farClipMax, 0.0f, kEngineFarClipMax},
    {"MaxDistance", &Config::maxDistance, 200.0f, 5000.0f},
    {"Temporal", &Config::temporal, 0.0f, 0.97f},
};

const FloatSetting kWaterFloatSettings[] = {
    {"WaterWaves", &Config::waterWaves, 0.0f, 2.0f},
    {"WaterWind", &Config::waterWind, 0.5f, 10.0f},
    {"WaterFoam", &Config::waterFoam, 0.0f, 2.0f},
    {"WaterShoreFoam", &Config::waterShoreFoam, 0.0f, 2.0f},
    {"WaterShoreWaves", &Config::waterShoreWaves, 0.0f, 2.0f},
    {"WaterReflections", &Config::waterReflections, 0.0f, 2.0f},
    {"WaterReflectionWaviness", &Config::waterReflectionWaviness, 0.0f, 1.0f},
    {"WaterSpecular", &Config::waterSpecular, 0.0f, 4.0f},
    {"WaterMoonGlint", &Config::waterMoonGlint, 0.0f, 10.0f},
    {"WaterGlintWidth", &Config::waterGlintWidth, 0.0f, 10.0f},
    {"WaterClarity", &Config::waterClarity, 0.25f, 4.0f},
    {"WaterZoneColors", &Config::waterZoneColors, 0.0f, 1.0f},
    {"WaterRipples", &Config::waterRipples, 0.0f, 2.0f},
};

const BoolSetting kBoolSettings[] = {
    {"GlowCompensation", &Config::glowCompensation}, {"LocalLights", &Config::localLights},
    {"InteriorAware", &Config::interiorAware},       {"Underwater", &Config::underwater},
    {"LiquidDepth", &Config::liquidDepth},           {"SunMarker", &Config::sunMarker},
    {"Water", &Config::water},                       {"Multisampling", &Config::multisampling},
    {"DxvkAmdVendor", &Config::dxvkAmdVendor},
    {"ClassicNoise", &Config::classicNoise},       {"TransparentFog", &Config::transparentFog},
    {"SpellLights", &Config::spellLights},           {"LightsFollowObjects", &Config::lightsFollowObjects},
    {"DecodeLightColours", &Config::decodeLightColours}, {"SpellLightsInFog", &Config::spellLightsInFog},
    {"SpellLightShadows", &Config::spellLightShadows},
    {"LightShafts", &Config::lightShafts},           {"WorldShadows", &Config::worldShadows},
};

const BoolSetting kImageBoolSettings[] = {
    {"Antialiasing", &Config::antialiasing},
    {"TargetArrow", &Config::targetArrow},
};

const BoolSetting kWaterBoolSettings[] = {
    {"WaterClientSplashes", &Config::waterClientSplashes},
};

const FloatSetting kTreeWindFloatSettings[] = {
    {"TreeWindDirection", &Config::treeWindDirection, 0.0f, 360.0f},
    {"TreeWindSpeed", &Config::treeWindSpeed, 0.0f, 12.0f},
    {"TreeWindAmplitude", &Config::treeWindAmplitude, 0.0f, 6.0f},
    {"TreeWindWavelength", &Config::treeWindWavelength, 2.0f, 80.0f},
    {"TreeWindCrossAmplitude", &Config::treeWindCrossAmplitude, 0.0f, 3.0f},
    {"TreeWindCrossWavelength", &Config::treeWindCrossWavelength, 2.0f, 40.0f},
    {"TreeWindCrossAngle", &Config::treeWindCrossAngle, 0.0f, 180.0f},
    {"TreeWindLean", &Config::treeWindLean, 0.0f, 4.0f},
    {"TreeWindVariance", &Config::treeWindVariance, 0.0f, 1.0f},
    {"TreeWindGust", &Config::treeWindGust, 0.0f, 1.0f},
    {"TreeWindDistanceFade", &Config::treeWindDistanceFade, 0.0f, 0.05f},
    {"TreeMinHeight", &Config::treeMinHeight, 0.0f, 40.0f},
    {"TreeMinAspect", &Config::treeMinAspect, 0.5f, 6.0f},
    {"TreeMaxHeight", &Config::treeMaxHeight, 0.0f, 300.0f},
    {"TreeMaxDistance", &Config::treeMaxDistance, 0.0f, 500.0f},
    {"BushWindDirection", &Config::bushWindDirection, 0.0f, 360.0f},
    {"BushWindSpeed", &Config::bushWindSpeed, 0.0f, 12.0f},
    {"BushWindAmplitude", &Config::bushWindAmplitude, 0.0f, 6.0f},
    {"BushWindWavelength", &Config::bushWindWavelength, 2.0f, 80.0f},
    {"BushWindCrossAmplitude", &Config::bushWindCrossAmplitude, 0.0f, 3.0f},
    {"BushWindCrossWavelength", &Config::bushWindCrossWavelength, 2.0f, 40.0f},
    {"BushWindCrossAngle", &Config::bushWindCrossAngle, 0.0f, 180.0f},
    {"BushWindLean", &Config::bushWindLean, 0.0f, 4.0f},
    {"BushWindVariance", &Config::bushWindVariance, 0.0f, 1.0f},
    {"BushWindGust", &Config::bushWindGust, 0.0f, 1.0f},
    {"BushWindDistanceFade", &Config::bushWindDistanceFade, 0.0f, 0.05f},
    {"BushMaxDistance", &Config::bushMaxDistance, 0.0f, 500.0f},
};

const FloatSetting kGrassWindFloatSettings[] = {
    {"WindStrength", &Config::windStrength, 0.0f, 4.0f},
    {"GrassWindAmplitude", &Config::grassWindAmplitude, 0.0f, 2.0f},
    {"GrassWindFlutter", &Config::grassWindFlutter, 0.0f, 1.0f},
    {"GrassWindFlutterSpeed", &Config::grassWindFlutterSpeed, 0.0f, 20.0f},
    {"GrassWindAnchor", &Config::grassWindAnchor, 0.0f, 0.9f},
    {"GrassPartingForce", &Config::grassPartingForce, 0.0f, 2.0f},
    {"GrassPartingRadiusScale", &Config::grassPartingRadiusScale, 0.5f, 6.0f},
    {"GrassPartingMinRadius", &Config::grassPartingMinRadius, 0.1f, 3.0f},
    {"GrassPartingMountedScale", &Config::grassPartingMountedScale, 1.0f, 4.0f},
    {"GrassDensity", &Config::grassDensity, 1.0f, 4.0f},
    {"GrassDensityRadius", &Config::grassDensityRadius, 10.0f, 250.0f},
    {"GrassDensitySpread", &Config::grassDensitySpread, 0.25f, 3.0f},
    {"GrassDensityFade", &Config::grassDensityFade, 1.0f, 40.0f},
};

const BoolSetting kGrassWindBoolSettings[] = {
    {"GrassWind", &Config::grassWind},
    {"GrassModelBend", &Config::grassModelBend},
    {"GrassParting", &Config::grassParting},
};

const FloatSetting kSnowFloatSettings[] = {
    {"SnowDepth", &Config::snowDepth, 0.0f, 0.6f},
    {"SnowMaxSlope", &Config::snowMaxSlope, 10.0f, 80.0f},
    {"SnowSlopeFade", &Config::snowSlopeFade, 0.0f, 40.0f},
    {"SnowDrift", &Config::snowDrift, 0.0f, 1.0f},
    {"SnowEdges", &Config::snowEdges, 0.0f, 1.0f},
    {"SnowBreakup", &Config::snowBreakup, 0.0f, 1.0f},
    {"SnowFootprintSeconds", &Config::snowFootprintSeconds, 2.0f, 300.0f},
    {"SnowFootprintRim", &Config::snowFootprintRim, 0.0f, 1.0f},
    {"SnowFootprintRadius", &Config::snowFootprintRadius, 4.0f, 32.0f},
    {"SnowFootprintFade", &Config::snowFootprintFade, 1.0f, 16.0f},
};

const BoolSetting kSnowBoolSettings[] = {
    {"Snow", &Config::snow},
    {"SnowFootprints", &Config::snowFootprints},
};

const BoolSetting kTreeWindBoolSettings[] = {
    {"TreeWind", &Config::treeWind},
    {"TreeDoodadsOnly", &Config::treeDoodadsOnly},
    {"TreeMatchNames", &Config::treeMatchNames},
    {"TreeMatchTallThin", &Config::treeMatchTallThin},
    {"TreeSkipDead", &Config::treeSkipDead},
    {"BushWind", &Config::bushWind},
    {"BushDoodadsOnly", &Config::bushDoodadsOnly},
    {"BushSkipDead", &Config::bushSkipDead},
};

template <typename Visit>
void ForEachIntSetting(Visit visit)
{
    for (const IntSetting& s : kIntSettings)
        visit(s);
    for (const IntSetting& s : kLookIntSettings)
        visit(s);
    for (const IntSetting& s : kImageIntSettings)
        visit(s);
    for (const IntSetting& s : kWaterIntSettings)
        visit(s);
}

template <typename Visit>
void ForEachFloatSetting(Visit visit)
{
    for (const FloatSetting& s : kFloatSettings)
        visit(s);
    for (const FloatSetting& s : kLookFloatSettings)
        visit(s);
    for (const FloatSetting& s : kImageFloatSettings)
        visit(s);
    for (const FloatSetting& s : kWaterFloatSettings)
        visit(s);
    for (const FloatSetting& s : kTreeWindFloatSettings)
        visit(s);
    for (const FloatSetting& s : kGrassWindFloatSettings)
        visit(s);
    for (const FloatSetting& s : kSnowFloatSettings)
        visit(s);
}

template <typename Visit>
void ForEachBoolSetting(Visit visit)
{
    for (const BoolSetting& s : kBoolSettings)
        visit(s);
    for (const BoolSetting& s : kImageBoolSettings)
        visit(s);
    for (const BoolSetting& s : kWaterBoolSettings)
        visit(s);
    for (const BoolSetting& s : kTreeWindBoolSettings)
        visit(s);
    for (const BoolSetting& s : kGrassWindBoolSettings)
        visit(s);
    for (const BoolSetting& s : kSnowBoolSettings)
        visit(s);
}

template <typename Setting, size_t N>
bool SameValues(const Setting (&settings)[N], const Config& a, const Config& b)
{
    for (const Setting& s : settings)
        if (a.*s.value != b.*s.value)
            return false;
    return true;
}

struct NamedKey
{
    const char* name;
    unsigned virtualKey;
};

const NamedKey kNamedKeys[] = {
    {"Insert", VK_INSERT}, {"Delete", VK_DELETE}, {"Home", VK_HOME},   {"End", VK_END},
    {"PageUp", VK_PRIOR},  {"PageDown", VK_NEXT}, {"Pause", VK_PAUSE}, {"ScrollLock", VK_SCROLL},
};

const NamedKey kReportedOnlyKeys[] = {
    {"Media Previous", VK_MEDIA_PREV_TRACK}, {"Media Next", VK_MEDIA_NEXT_TRACK},
    {"Media Play/Pause", VK_MEDIA_PLAY_PAUSE}, {"Media Stop", VK_MEDIA_STOP},
    {"Volume Mute", VK_VOLUME_MUTE},         {"Volume Down", VK_VOLUME_DOWN},
    {"Volume Up", VK_VOLUME_UP},             {"Cancel", VK_CANCEL},
};

unsigned long long FileStamp(const std::string& path)
{
    WIN32_FILE_ATTRIBUTE_DATA data;
    if (!GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &data))
        return 0;
    return (static_cast<unsigned long long>(data.ftLastWriteTime.dwHighDateTime) << 32) |
           data.ftLastWriteTime.dwLowDateTime;
}

float ClampedSetting(float v, float lo, float hi)
{
    return v >= lo ? std::min(v, hi) : lo;
}

bool IsNotANumber(float value)
{
    constexpr uint32_t kExponentMask = 0x7F800000;
    constexpr uint32_t kMantissaMask = (1u << 23) - 1;
    uint32_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return (bits & kExponentMask) == kExponentMask && (bits & kMantissaMask) != 0;
}

float ReadFloat(const IniSection& ini, const char* key, float fallback, float lo, float hi)
{
    std::string text;
    if (!ini.Find(key, text) || text.empty())
        return fallback;
    char* end = nullptr;
    float v = std::strtof(text.c_str(), &end);
    if (end == text.c_str() || IsNotANumber(v))
        return fallback;
    return std::clamp(v, lo, hi);
}

int ReadInt(const IniSection& ini, const char* key, int fallback, int lo, int hi)
{
    return std::clamp(ini.Int(key, fallback), lo, hi);
}

Hotkey ReadHotkey(const IniSection& ini, const char* key, const Hotkey& fallback)
{
    std::string text;
    ini.Find(key, text);
    Hotkey parsed = fallback;
    if (!text.empty() && !ParseHotkey(text.c_str(), parsed))
        VF_LOG_ERROR("%s=%s is not a key; using %s", key, text.c_str(), HotkeyName(fallback).c_str());
    return parsed;
}

std::string SettingText(float value)
{
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.3f", value);
    std::string text = buf;
    text.erase(text.find_last_not_of('0') + 1);
    if (text.back() == '.')
        text.pop_back();
    return text;
}

bool WriteSetting(const std::string& path, const char* key, const std::string& text)
{
    return WritePrivateProfileStringA(kSection, key, text.c_str(), path.c_str()) != FALSE;
}

void ClampLiveSettings(Config& c)
{
    ForEachIntSetting([&c](const IntSetting& s) { c.*s.value = std::clamp(c.*s.value, s.lo, s.hi); });
    ForEachFloatSetting([&c](const FloatSetting& s) { c.*s.value = ClampedSetting(c.*s.value, s.lo, s.hi); });
    if (c.farClipMax < kEngineFarClipMin)
        c.farClipMax = kFarClipMaxKeepsClientCap;
}

bool SameText(const std::string& text, const char* name)
{
    return _stricmp(text.c_str(), name) == 0;
}

bool IsLetterOrDigitKey(unsigned virtualKey)
{
    return (virtualKey >= '0' && virtualKey <= '9') || (virtualKey >= 'A' && virtualKey <= 'Z');
}

bool ParseFunctionKey(const std::string& name, unsigned& virtualKey)
{
    if (name.size() < 2 || std::toupper(static_cast<unsigned char>(name[0])) != 'F' ||
        !std::all_of(name.begin() + 1, name.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); }))
        return false;
    const unsigned number = static_cast<unsigned>(std::atoi(name.c_str() + 1));
    if (number < 1 || number > kMaxFunctionKey)
        return false;
    virtualKey = VK_F1 + number - 1;
    return true;
}

bool ParseKeyName(const std::string& name, unsigned& virtualKey)
{
    if (name.size() == 1)
    {
        const unsigned key = static_cast<unsigned>(std::toupper(static_cast<unsigned char>(name[0])));
        if (!IsLetterOrDigitKey(key))
            return false;
        virtualKey = key;
        return true;
    }
    if (ParseFunctionKey(name, virtualKey))
        return true;
    for (const NamedKey& k : kNamedKeys)
        if (SameText(name, k.name))
        {
            virtualKey = k.virtualKey;
            return true;
        }
    return false;
}

bool SameHotkey(const Hotkey& a, const Hotkey& b)
{
    return a.virtualKey == b.virtualKey && a.ctrl == b.ctrl && a.shift == b.shift && a.alt == b.alt;
}

std::string KeyName(unsigned virtualKey)
{
    if (virtualKey >= VK_F1 && virtualKey < VK_F1 + kMaxFunctionKey)
        return "F" + std::to_string(virtualKey - VK_F1 + 1);
    for (const NamedKey& k : kNamedKeys)
        if (k.virtualKey == virtualKey)
            return k.name;
    if (IsLetterOrDigitKey(virtualKey))
        return std::string(1, static_cast<char>(virtualKey));
    for (const NamedKey& k : kReportedOnlyKeys)
        if (k.virtualKey == virtualKey)
            return k.name;
    return "key " + std::to_string(virtualKey);
}
}

bool ParseHotkey(const char* text, Hotkey& out)
{
    Hotkey key = {0, false, false, false};
    std::string rest = text ? text : "";
    for (size_t plus = rest.find('+'); plus != std::string::npos; plus = rest.find('+'))
    {
        const std::string modifier = TrimmedText(rest.substr(0, plus));
        if (SameText(modifier, "Ctrl") || SameText(modifier, "Control"))
            key.ctrl = true;
        else if (SameText(modifier, "Shift"))
            key.shift = true;
        else if (SameText(modifier, "Alt"))
            key.alt = true;
        else
            return false;
        rest = rest.substr(plus + 1);
    }
    if (!ParseKeyName(TrimmedText(rest), key.virtualKey))
        return false;
    out = key;
    return true;
}

std::string HotkeyName(const Hotkey& key)
{
    std::string name;
    if (key.ctrl)
        name += "Ctrl+";
    if (key.shift)
        name += "Shift+";
    if (key.alt)
        name += "Alt+";
    return name + KeyName(key.virtualKey);
}

bool SameFogSettings(const Config& a, const Config& b)
{
    return SameValues(kIntSettings, a, b) && SameValues(kFloatSettings, a, b) && SameValues(kBoolSettings, a, b);
}

bool SameLiveSettings(const Config& a, const Config& b)
{
    return SameFogSettings(a, b) && SameValues(kLookIntSettings, a, b) && SameValues(kLookFloatSettings, a, b) &&
           SameValues(kImageIntSettings, a, b) && SameValues(kImageFloatSettings, a, b) &&
           SameValues(kImageBoolSettings, a, b) &&
           SameValues(kWaterIntSettings, a, b) && SameValues(kWaterFloatSettings, a, b) &&
           SameValues(kWaterBoolSettings, a, b) && SameValues(kTreeWindFloatSettings, a, b) &&
           SameValues(kTreeWindBoolSettings, a, b) && SameValues(kGrassWindFloatSettings, a, b) &&
           SameValues(kGrassWindBoolSettings, a, b) && SameValues(kSnowFloatSettings, a, b) &&
           SameValues(kSnowBoolSettings, a, b);
}

SettingRange FloatSettingRange(float Config::*member)
{
    SettingRange range = {0.0f, 1.0f};
    ForEachFloatSetting([&](const FloatSetting& s) {
        if (s.value == member)
            range = {s.lo, s.hi};
    });
    return range;
}

std::vector<std::string> SettingKeys()
{
    std::vector<std::string> keys = {"Enable", "EngineHooks", "LightStay", "Overlay", "OverlayKey"};
    ForEachIntSetting([&](const IntSetting& s) { keys.push_back(s.key); });
    ForEachFloatSetting([&](const FloatSetting& s) { keys.push_back(s.key); });
    ForEachBoolSetting([&](const BoolSetting& s) { keys.push_back(s.key); });
    return keys;
}

std::string SettingChanges(const Config& before, const Config& after)
{
    std::string changes;
    auto add = [&changes](const char* key, const std::string& from, const std::string& to) {
        changes += (changes.empty() ? "" : ", ") + std::string(key) + " " + from + " -> " + to;
    };
    if (before.overlay != after.overlay)
        add("Overlay", before.overlay ? "1" : "0", after.overlay ? "1" : "0");
    if (!SameHotkey(before.overlayKey, after.overlayKey))
        add("OverlayKey", HotkeyName(before.overlayKey), HotkeyName(after.overlayKey));
    ForEachIntSetting([&](const IntSetting& s) {
        if (before.*s.value != after.*s.value)
            add(s.key, std::to_string(before.*s.value), std::to_string(after.*s.value));
    });
    ForEachFloatSetting([&](const FloatSetting& s) {
        if (before.*s.value == after.*s.value)
            return;
        const std::string from = SettingText(before.*s.value);
        const std::string to = SettingText(after.*s.value);
        if (from != to)
            add(s.key, from, to);
    });
    ForEachBoolSetting([&](const BoolSetting& s) {
        if (before.*s.value != after.*s.value)
            add(s.key, before.*s.value ? "1" : "0", after.*s.value ? "1" : "0");
    });
    return changes;
}

void ConfigStore::Load(const std::string& path)
{
    m_path = path;
    m_stamp = FileStamp(path);
    Read();
    m_logged = m_config;
}

void ConfigStore::Override(const Config& config)
{
    m_config = config;
    m_logged = config;
}

bool ConfigStore::LogChanges(const char* origin)
{
    const std::string changes = SettingChanges(m_logged, m_config);
    m_logged = m_config;
    if (!changes.empty())
        VF_LOG_INFO("%s: %s", origin, changes.c_str());
    return !changes.empty();
}

void ConfigStore::LogSettledEdits()
{
    LogChanges("settings");
}

bool ConfigStore::ReloadIfChanged()
{
    unsigned long long stamp = FileStamp(m_path);
    if (stamp == m_stamp)
        return false;
    m_stamp = stamp;
    LogSettledEdits();
    MergeFileKeepingEdits();
    if (!LogChanges("settings from CoAGraphics.ini"))
        VF_LOG_INFO("CoAGraphics.ini reloaded; no live setting changed");
    return true;
}

void ConfigStore::Apply(const Config& edited)
{
    Config c = edited;
    c.enable = m_config.enable;
    c.hooks = m_config.hooks;
    c.lightStay = m_config.lightStay;
    c.overlay = m_config.overlay;
    c.overlayKey = m_config.overlayKey;
    ClampLiveSettings(c);
    m_config = c;
    LogSetLevel(c.logLevel);
}

bool ConfigStore::Save()
{
    LogSettledEdits();
    const Config onDisk = ReadFile();
    Config merged = m_config;
    bool written = true;
    ForEachIntSetting([&](const IntSetting& s) {
        if (m_config.*s.value == m_saved.*s.value)
            merged.*s.value = onDisk.*s.value;
        else if (m_config.*s.value != onDisk.*s.value)
            written = WriteSetting(m_path, s.key, std::to_string(m_config.*s.value)) && written;
    });
    ForEachFloatSetting([&](const FloatSetting& s) {
        if (m_config.*s.value == m_saved.*s.value)
        {
            merged.*s.value = onDisk.*s.value;
            return;
        }
        const std::string text = SettingText(m_config.*s.value);
        merged.*s.value = std::strtof(text.c_str(), nullptr);
        if (merged.*s.value != onDisk.*s.value)
            written = WriteSetting(m_path, s.key, text) && written;
    });
    ForEachBoolSetting([&](const BoolSetting& s) {
        if (m_config.*s.value == m_saved.*s.value)
            merged.*s.value = onDisk.*s.value;
        else if (m_config.*s.value != onDisk.*s.value)
            written = WriteSetting(m_path, s.key, m_config.*s.value ? "1" : "0") && written;
    });
    m_stamp = FileStamp(m_path);
    if (!written)
    {
        VF_LOG_ERROR("settings could not be written to %s (error %lu)", m_path.c_str(), GetLastError());
        return false;
    }
    m_config = merged;
    m_saved = merged;
    LogSetLevel(merged.logLevel);
    VF_LOG_INFO("settings saved to %s", m_path.c_str());
    LogChanges("settings from CoAGraphics.ini");
    return true;
}

void ConfigStore::Revert()
{
    LogSettledEdits();
    m_stamp = FileStamp(m_path);
    ReadKeepingStartupSwitches();
    LogChanges("settings reverted to CoAGraphics.ini");
}

void ConfigStore::MergeFileKeepingEdits()
{
    const Config onDisk = ReadFile();
    Config merged = onDisk;
    merged.enable = m_config.enable;
    merged.hooks = m_config.hooks;
    merged.lightStay = m_config.lightStay;
    ForEachIntSetting([&](const IntSetting& s) {
        if (m_config.*s.value != m_saved.*s.value)
            merged.*s.value = m_config.*s.value;
    });
    ForEachFloatSetting([&](const FloatSetting& s) {
        if (m_config.*s.value != m_saved.*s.value)
            merged.*s.value = m_config.*s.value;
    });
    ForEachBoolSetting([&](const BoolSetting& s) {
        if (m_config.*s.value != m_saved.*s.value)
            merged.*s.value = m_config.*s.value;
    });
    m_config = merged;
    m_saved = onDisk;
    LogSetLevel(merged.logLevel);
}

void ConfigStore::ReadKeepingStartupSwitches()
{
    bool enable = m_config.enable;
    bool hooks = m_config.hooks;
    bool lightStay = m_config.lightStay;
    Read();
    m_config.enable = enable;
    m_config.hooks = hooks;
    m_config.lightStay = lightStay;
}

void ConfigStore::Read()
{
    const Config c = ReadFile();
    m_config = c;
    m_saved = c;
    LogSetLevel(c.logLevel);
}

Config ConfigStore::ReadFile() const
{
    Config c;
    const IniSection p(m_path, kSection);
    c.enable = ReadInt(p, "Enable", 1, 0, 1) != 0;
    c.hooks = ReadInt(p, "EngineHooks", 1, 0, 1) != 0;
    c.lightStay = ReadInt(p, "LightStay", 1, 0, 1) != 0;
    c.overlay = ReadInt(p, "Overlay", 1, 0, 1) != 0;
    c.overlayKey = ReadHotkey(p, "OverlayKey", c.overlayKey);
    ForEachIntSetting([&](const IntSetting& s) { c.*s.value = ReadInt(p, s.key, c.*s.value, s.lo, s.hi); });
    ForEachFloatSetting([&](const FloatSetting& s) { c.*s.value = ReadFloat(p, s.key, c.*s.value, s.lo, s.hi); });
    ForEachBoolSetting([&](const BoolSetting& s) { c.*s.value = ReadInt(p, s.key, c.*s.value ? 1 : 0, 0, 1) != 0; });
    ClampLiveSettings(c);
    return c;
}

ConfigStore& GlobalConfig()
{
    static ConfigStore store;
    return store;
}
