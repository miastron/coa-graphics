#include "settings_panel.h"

#include "engine_lights.h"
#include "imgui.h"
#include "time_of_day.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <iterator>

namespace
{
constexpr float kMultiplierSliderMax = 4.0f;
constexpr float kLayerSliderMax = 2.0f;
constexpr float kPanelWidthInLines = 30.0f;
constexpr float kPanelHeightInLines = 42.0f;
constexpr float kMinPanelWidthInLines = 20.0f;
constexpr float kMinPanelHeightInLines = 16.0f;
constexpr float kPanelMarginInLines = 2.0f;
constexpr float kLabelWidthInLines = 11.0f;
constexpr float kLabelShareOfWidth = 0.45f;
constexpr float kFirstFooterLines = 4.0f;
constexpr float kHoursPerDay = 24.0f;
constexpr float kNoTextWrap = -1.0f;
constexpr size_t kStatusTextSize = 512;
const ImVec4 kDrawnColour = {0.45f, 0.85f, 0.45f, 1.0f};
const ImVec4 kSkippedColour = {0.95f, 0.75f, 0.35f, 1.0f};
const ImVec4 kErrorColour = {1.0f, 0.4f, 0.4f, 1.0f};

const char* const kQualityNames[] = {"Low: quarter resolution, 16 steps", "Medium: half resolution, 24 steps",
                                     "High: half resolution, 32 steps"};
const char* const kDebugViewNames[] = {"Off", "Fog radiance", "Transmittance", "Linear depth",
                                       "Upsample path"};
const char* const kLogLevelNames[] = {"Errors", "Info", "Debug"};
const char* const kWaterQualityNames[] = {"Low: 128 waves, sky reflections only",
                                          "Medium: 256 waves, scene reflections",
                                          "High: 256 waves, finer scene reflections"};
const char* const kWaveRateNames[] = {"Every frame", "60 per second", "30 per second", "20 per second",
                                      "15 per second"};
const int kWaveRates[] = {0, 60, 30, 20, 15};
const char* const kAnisotropyNames[] = {"Off: the game's filtering", "2x", "4x", "8x", "16x"};
const int kAnisotropyLevels[] = {0, 2, 4, 8, 16};
const char* const kWaterDebugViewNames[] = {"Off",        "Normals",      "Foam",   "Transmittance",
                                           "Reflection", "Liquid class", "Ripples"};

template <int N>
bool Choice(const char* label, int& value, int first, const char* const (&names)[N], const char* help)
{
    int index = value - first;
    const bool changed = ImGui::Combo(label, &index, names, N);
    ImGui::SetItemTooltip("%s", help);
    if (changed)
        value = index + first;
    return changed;
}

class Section
{
public:
    explicit Section(const char* title, ImGuiTreeNodeFlags flags = 0)
        : m_title(title), m_open(ImGui::CollapsingHeader(title, flags))
    {
        if (m_open)
            ImGui::PushID(m_title);
    }
    ~Section()
    {
        if (m_open)
            ImGui::PopID();
    }
    Section(const Section&) = delete;
    Section& operator=(const Section&) = delete;
    explicit operator bool() const { return m_open; }

private:
    const char* m_title;
    bool m_open;
};

bool Slider(const char* label, float& value, float lo, float hi, const char* format, const char* help,
            ImGuiSliderFlags flags = ImGuiSliderFlags_None)
{
    const bool changed = ImGui::SliderFloat(label, &value, lo, hi, format, flags);
    ImGui::SetItemTooltip("%s", help);
    return changed;
}

bool Slider(Config& c, float Config::*member, const char* label, const char* format, const char* help,
            ImGuiSliderFlags flags = ImGuiSliderFlags_None)
{
    const SettingRange range = FloatSettingRange(member);
    return Slider(label, c.*member, range.lo, range.hi, format, help, flags);
}

bool Slider(const char* label, int& value, int lo, int hi, const char* help)
{
    const bool changed = ImGui::SliderInt(label, &value, lo, hi);
    ImGui::SetItemTooltip("%s", help);
    return changed;
}

bool Multiplier(const char* label, float& value, const char* help)
{
    return Slider(label, value, 0.0f, kMultiplierSliderMax, "%.2f", help);
}

bool LayerMultiplier(const char* label, float& value, const char* help)
{
    return Slider(label, value, 0.0f, kLayerSliderMax, "%.3f", help);
}

bool Toggle(const char* label, bool& value, const char* help)
{
    const bool changed = ImGui::Checkbox(label, &value);
    ImGui::SetItemTooltip("%s", help);
    return changed;
}

bool Toggle(const char* label, int& value, const char* help)
{
    bool on = value != 0;
    const bool changed = Toggle(label, on, help);
    if (changed)
        value = on ? 1 : 0;
    return changed;
}

void DrawStatus(const FogFrameStatus& status)
{
    if (status.drawn)
    {
        ImGui::TextColored(kDrawnColour, "Fog: Drawing");
        if (status.reason && *status.reason)
            ImGui::TextWrapped("%s", status.reason);
    }
    else
        ImGui::TextColored(kSkippedColour, "Fog: Not drawing (%s)", status.reason);
}

void StatusLine(const ImVec4& colour, const char* format, ...)
{
    char text[kStatusTextSize];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ImGui::PushTextWrapPos(kNoTextWrap);
    ImGui::TextColored(colour, "%s", text);
    ImGui::PopTextWrapPos();
    ImGui::SetItemTooltip("%s", text);
}

void DrawWaterStatus(const WaterFrameStatus& status)
{
    const bool named = status.reason && *status.reason;
    if (status.drawn && named)
        StatusLine(kDrawnColour, "Water: Drawing (%s)", status.reason);
    else if (status.drawn)
        StatusLine(kDrawnColour, "Water: Drawing");
    else
        StatusLine(kSkippedColour, "Water: Not drawing (%s)", named ? status.reason : "no reason given");
}

void DrawMultisamplingStatus(const MultisamplingStatus& status)
{
    if (status.method && *status.method)
        StatusLine(kDrawnColour, "Antialiasing: multisampling %dx kept (depth copied by %s)", status.samples,
                   status.method);
    else
        StatusLine(ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled), "Antialiasing: multisampling off (%s)",
                   status.off);
}

bool DrawQuality(Config& c)
{
    const Section section("Quality", ImGuiTreeNodeFlags_DefaultOpen);
    if (!section)
        return false;
    bool changed = Choice("Quality", c.quality, 1, kQualityNames, "Resolution and ray-march steps of the fog pass");
    changed |= Slider(c, &Config::temporal, "Temporal filter", "%.2f",
                      "History weight of the temporal filter, 0 = off");
    return changed;
}

bool DrawDensity(Config& c)
{
    const Section section("Density", ImGuiTreeNodeFlags_DefaultOpen);
    if (!section)
        return false;
    bool changed = Multiplier("Density", c.density,
                              "Fog thickness affects visibility and scattered light. Use Sun scatter for the halo.");
    changed |= LayerMultiplier("Haze", c.haze, "Distance haze; with Classic data its first layer, the haze");
    changed |= LayerMultiplier(
        "Ground fog", c.groundFog,
        "Low ground mist; with Classic data its third layer, the ground fog (0.6 keeps it as authored)");
    changed |= LayerMultiplier(
        "Distance fog", c.farFog,
        "The distance fog that replaces the stock fog; with Classic data also its far wall layer");
    changed |= Toggle("Replace the stock fog", c.stockFog,
                      "On: the volumetric distance fog replaces the client's linear fog. Off: keep the stock fog");
    changed |= Toggle("Classic fog layers", c.dataMode,
                      "Use the Classic client's fog layers where its lights cover the map. Off: derived layers "
                      "everywhere");
    changed |= Slider(c, &Config::maxDistance, "Fog range", "%.0f yd",
                      "How far sky rays are integrated and the scale of the Classic distance curves");
    changed |= Slider(c, &Config::noiseAmount, "Density variation", "%.2f",
                      "Spatial variation in haze and ground fog; 0 keeps the authored density smooth");
    changed |= Slider(c, &Config::noiseScale, "Variation scale", "%.3f",
                      "Larger values make smaller mist patches", ImGuiSliderFlags_Logarithmic);
    changed |= Slider(c, &Config::noiseWindSpeed, "Mist drift", "%.2f yd/s",
                      "Speed of drifting mist; 0 keeps it stationary");
    changed |= Toggle("Classic fog noise", c.classicNoise,
                      "Drifting fog banks where the Classic layers carry the modern client's noise, mostly in storms; "
                      "it thins those layers to about half their density on average. Off: the density variation "
                      "above applies to them instead");
    return changed;
}

bool SkyColour(const char* label, float& value, const char* region)
{
    char help[kStatusTextSize];
    std::snprintf(help, sizeof(help),
                  "How much the fog in %s takes the hue of the client's current fog colour, which blends the land "
                  "into the sky and follows the weather, at the fog's own brightness: 1 = that hue, 0 = the colours "
                  "in fogdata.bin",
                  region);
    return Slider(label, value, 0.0f, 1.0f, "%.2f", help);
}

bool RegionLocalLights(Config& c, float Config::*member, const char* label, const char* region)
{
    char help[kStatusTextSize];
    std::snprintf(help, sizeof(help),
                  "Local light intensity in %s, on top of Local light intensity; the region's density does not "
                  "change the lamps' glow, and a higher value lets each lamp's glow reach further",
                  region);
    return Slider(label, c.*member, 0.0f, kRegionLocalLightsSliderMax, "%.2f", help, ImGuiSliderFlags_Logarithmic);
}

bool DrawRegions(Config& c)
{
    const Section section("Regions", ImGuiTreeNodeFlags_DefaultOpen);
    if (!section)
        return false;
    bool changed = Toggle("Outland fog data", c.outlandClassicFog,
                          "On: Outland's fog layers come from its own client lights, converted into fogdata.bin with "
                          "the layers of the most alike Classic light. Off: derived layers, with the client's glow and "
                          "no colour grading. The Burning Crusade starting zones keep their converted lights");
    changed |= Toggle("Northrend fog data", c.northrendClassicFog,
                      "On: Northrend's fog layers come from its own client lights, converted into fogdata.bin with "
                      "the layers of the most alike Classic light. Off: derived layers, with the client's glow and no "
                      "colour grading");
    changed |= Multiplier("Azeroth density", c.azerothDensity,
                          "Fog thickness on the old continents, in their dungeons and on every other map, on top "
                          "of Density");
    changed |= SkyColour("Azeroth sky colour", c.azerothSkyColor, "Azeroth and on every other map");
    changed |= RegionLocalLights(c, &Config::azerothLocalLights, "Azeroth local lights",
                                 "Azeroth and on every other map");
    changed |= Multiplier("Outland density", c.outlandDensity, "Fog thickness in Outland, on top of Density");
    changed |= SkyColour("Outland sky colour", c.outlandSkyColor, "Outland");
    changed |= RegionLocalLights(c, &Config::outlandLocalLights, "Outland local lights", "Outland");
    changed |= Multiplier("Northrend density", c.northrendDensity, "Fog thickness in Northrend, on top of Density");
    changed |= SkyColour("Northrend sky colour", c.northrendSkyColor, "Northrend");
    changed |= RegionLocalLights(c, &Config::northrendLocalLights, "Northrend local lights", "Northrend");
    changed |= Multiplier("TBC start density", c.tbcStartDensity,
                          "Fog thickness in the Burning Crusade starting zones (Eversong Woods, the Ghostlands, "
                          "Silvermoon, Quel'Danas, the Azuremyst and Bloodmyst isles, the Exodar), on top of Density");
    changed |= SkyColour("TBC start sky colour", c.tbcStartSkyColor, "the Burning Crusade starting zones");
    changed |= RegionLocalLights(c, &Config::tbcStartLocalLights, "TBC start local lights",
                                 "the Burning Crusade starting zones");
    return changed;
}

bool DrawLight(Config& c)
{
    const Section section("Light", ImGuiTreeNodeFlags_DefaultOpen);
    if (!section)
        return false;
    bool changed = Multiplier("Sun scatter", c.sunScatter, "In-scattered sun light by day: the halo around it");
    changed |= Multiplier("Moon scatter", c.moonScatter,
                          "In-scattered moon light at night, on its own: Sun scatter does not change it. 1 = as "
                          "bright as the sun's halo");
    changed |= Multiplier("Ambient", c.ambient, "Ambient fog brightness");
    changed |= Multiplier("Exposure", c.exposure, "Brightness of the layers used where no Classic data exists");
    changed |= Multiplier("Classic exposure", c.classicExposure, "Brightness of the Classic layers, 1 = default");
    changed |= Toggle("Energy-normalised Classic phase", c.classicPhase,
                      "Scatter the sun and moon into the Classic layers with an energy-normalised phase, as their "
                      "authored intensities suggest the modern client does: dimmer horizon bands, a larger and "
                      "brighter halo around the sun. Off: the phase peaks at 1 toward the light");
    changed |= Toggle("Linear light", c.colorSpace,
                      "Scatter and blend in linear light like the modern client, with a soft highlight roll-off. "
                      "Off: gamma");
    changed |= Toggle("Local lights", c.localLights, "Scatter point lights in view from the world into the fog");
    changed |= Slider(c, &Config::localLightIntensity, "Local light intensity", "%.2f",
                      "Brightness of the point lights in the fog");
    changed |= Slider(c, &Config::localLightPhase, "Local light phase", "%.2f",
                      "How every point light scatters in the fog: 0 evenly in all directions; toward 0.9 mostly in "
                      "the fog between you and the light; below 0 the fog behind the light, steeply brighter toward "
                      "-0.9. The modern client uses one such value for all its lights; 0.3 is a calibration");
    changed |= Toggle("Decode light colours", c.decodeLightColours,
                      "Decode the point and spell light colours with a gamma of 2.2 before they scatter (needs Linear "
                      "light). Off: the colours are used as they are, so warm lights are less saturated");
    changed |= Toggle("Lights follow objects", c.lightsFollowObjects,
                      "A light whose lamp or fire the game no longer draws in view, because it is too far away or "
                      "hidden, fades out with it");
    changed |= Toggle("Spell lights", c.spellLights,
                      "Glowing spell effects and shields light the fog around them, in their own colour");
    changed |= Slider(c, &Config::spellLightIntensity, "Spell light intensity", "%.2f",
                      "Brightness and reach of the spell lights. The local light intensity and the region sliders "
                      "are for the world's lamps only. A larger glow reaches further, not brighter");
    changed |= Slider("Spell light slots", c.spellLightSlots, 0, static_cast<int>(kMaxSpellLights),
                      "How many spell lights shine at once, on top of the world's eight lamps, which keep their "
                      "slots whatever the value. The spells with the most light on your character win; a glow "
                      "reaching under 1.5 yd at full spell light intensity gets no slot. 0 = no spell lights");
    changed |= Toggle("Spell lights in the fog", c.spellLightsInFog,
                      "Spell lights glow in the fog around them. Off: they keep their pools of light on the ground, "
                      "walls, models and grass but drop the glow in the air, which saves most of their cost");
    changed |= Slider(c, &Config::surfaceLights, "Lights on surfaces", "%.2f",
                      "The world's lamps also light the ground, walls and models around them, without shadows, "
                      "from the same eight lights as the fog (needs Local lights). Strongest at night, where the "
                      "world's own light is dim. 0 = off");
    changed |= Slider(c, &Config::spellSurfaceLights, "Spell lights on surfaces", "%.2f",
                      "Spell lights also light the ground, walls and models around them, as the lamps do with "
                      "Lights on surfaces. 0 = off");
    changed |= Toggle("Spell light shadows", c.spellLightShadows,
                      "The spell light with the most light on your character casts shadows in its pool: a wall or a "
                      "blade of grass between a surface and the spell keeps most of its light off, and grass shadows "
                      "sway with the grass. Only things on screen cast them. About 0.2 ms with a small spell light, "
                      "up to about 1 ms with one that fills the screen");
    changed |= Toggle("Light shafts", c.lightShafts,
                      "Shadowed in-scattering: terrain, buildings and trees block the sun or moon light in the fog, "
                      "so it shines through only where the light reaches");
    changed |= Toggle("World shadows", c.worldShadows,
                      "Use the client's shadow maps when available, so casters outside the view block the light too; "
                      "needs Light shafts and the client's shadows. Lights on surfaces read them too, to fill the "
                      "shadows on the ground");
    changed |= Slider(c, &Config::godRays, "God rays", "%.2f",
                      "Shafts of light through gaps in trees, buildings and terrain in front of the sun, 0 = off. An "
                      "open sky, its clouds included, gets none; the glow around the sun is Sun scatter's");
    changed |= Toggle("Glow compensation", c.glowCompensation,
                      "Pre-compensate the fog for the client's full-screen glow, which otherwise bleaches bright fog "
                      "around the sun to white. The fog itself only with linear light, while it blends over a copy "
                      "of the scene; otherwise only the god rays are compensated");
    return changed;
}

bool DrawGlowAndGrading(Config& c)
{
    const Section section("Glow and colour grading");
    if (!section)
        return false;
    bool changed = Toggle("Forever glow", c.foreverGlow,
                          "Use the modern client's glow amount where Classic lights cover the camera: 0 on most "
                          "continent lights, so the full-screen glow mostly disappears there. It replaces the client's "
                          "own amount, Ascension's ambientGlow included, and fades back to it at the edge of Classic "
                          "coverage. Off: the client's glow");
    changed |= Slider(c, &Config::colorGrading, "Colour grading", "%.2f",
                      "Strength of the modern client's colour curve for the lights around the camera: brighter "
                      "midtones, and the brightest highlights clipped to white. It grades the 3D view after the glow, "
                      "names drawn in the world included; the interface, the ghost view and the view under water are "
                      "not graded. 0 = off");
    changed |= Slider(c, &Config::bloom, "Bloom", "%.2f",
                      "A soft halo of light around the brightest parts of the 3D view (the sun, bright sky, spells "
                      "and lamps) at the end of the world render, names drawn in the world included, before the "
                      "interface. It adds to the client's own glow. 0 = off");
    return changed;
}

bool DrawViewDistance(Config& c)
{
    bool lifted = c.farClipMax > kFarClipMaxKeepsClientCap;
    bool changed = Toggle("Lift the continent view distance", lifted,
                          "Ascension caps the continents at 791 yd; the engine allows 1583. Costs about four times "
                          "the loaded terrain. Turning it on when it was off at start-up needs a client restart");
    if (changed)
        c.farClipMax = lifted ? kEngineFarClipMax : kFarClipMaxKeepsClientCap;
    if (lifted)
        changed |= Slider("View distance", c.farClipMax, std::ceil(kEngineFarClipMin), kEngineFarClipMax, "%.0f yd",
                          "Continent view distance, within the client's own farclip setting",
                          ImGuiSliderFlags_AlwaysClamp);
    ImGui::TextDisabled("Applies at the next farclip change, map load or zone change.");
    return changed;
}

bool DrawAnisotropicFiltering(Config& c)
{
    int index = 0;
    for (int i = 0; i < static_cast<int>(std::size(kAnisotropyLevels)); ++i)
        if (kAnisotropyLevels[i] <= c.anisotropicFiltering)
            index = i;
    const bool changed =
        ImGui::Combo("Anisotropic filtering", &index, kAnisotropyNames, static_cast<int>(std::size(kAnisotropyNames)));
    ImGui::SetItemTooltip("%s", "Sharp ground, roads and walls at grazing angles. The game's Texture Filtering option "
                                "never reaches the ground, buildings or grass, which stay trilinear; this filters "
                                "every mipmapped texture the game draws at least this much. Off: the game's own");
    if (changed)
        c.anisotropicFiltering = kAnisotropyLevels[index];
    return changed;
}

bool DrawWorld(Config& c)
{
    const Section section("World");
    if (!section)
        return false;
    bool changed = DrawAnisotropicFiltering(c);
    changed |= Toggle("Fog under water", c.underwater, "Keep the effect while the camera is under water");
    changed |= Toggle("Fog effects at their own distance", c.transparentFog,
                      "On by default. Particles, spell effects and other see-through models are fogged by their own "
                      "distance, as the stock client does, with a linear fog fitted to the volumetric fog within "
                      "100 yd, or in thin fog over a longer range up to where the fog halves the light, never past "
                      "the far clip; the fog is drawn before them, after the water. Beyond the fitted range the line "
                      "is extended, so distant effects and fading models can be fogged more or less than the scene "
                      "around them, and past its end distant glows vanish. Off, the fallback if distant effects look "
                      "wrongly fogged: the fog is drawn once after the world, before the names, and they take the "
                      "fog of the scene behind them");
    changed |= Toggle("Water writes depth", c.liquidDepth,
                      "Let water surfaces write depth so water is fogged by its own distance; always on while Modern "
                      "water is drawn");
    changed |= Toggle("Interior-aware fog", c.interiorAware,
                      "Fade outdoor fog and direct sunlight as the camera enters a building or cave");
    changed |= Slider(c, &Config::interiorDensity, "Interior density", "%.2f",
                      "Outdoor fog density retained indoors");
    changed |= Slider(c, &Config::interiorFarFog, "Interior far fog", "%.2f",
                      "Native distance-fog density retained indoors; outdoor distance fog is unchanged");
    changed |= Toggle("Target facing arrow", c.targetArrow,
                      "A small arrow on the rim of your target's ground circle points the way the target faces, in "
                      "the circle's colour");
    changed |= DrawViewDistance(c);
    return changed;
}

bool DrawAntialiasing(Config& c)
{
    const Section section("Antialiasing and sharpening");
    if (!section)
        return false;
    bool changed = Toggle("SMAA antialiasing", c.antialiasing,
                          "Smooth the jagged edges of the 3D view, also those multisampling misses: leaves, grass, "
                          "fences and hair. Runs at the end of the world render, names drawn in the world included, "
                          "before the interface");
    changed |= Slider(c, &Config::sharpening, "Sharpening", "%.2f",
                      "Contrast-adaptive sharpening of the 3D view at the end of the world render, names drawn in the "
                      "world included, before the interface: brings back detail that blurry textures, antialiasing "
                      "and the fog soften, more where the image is flat than at edges. 0 = off");
    changed |= Toggle("Keep the game's multisampling", c.multisampling,
                      "Keep the game's Multisampling video option (smooth edges) when the graphics driver can copy "
                      "its depth for the fog and water: NVIDIA through NVAPI, AMD and Intel through RESZ. Off: "
                      "multisampling stays off. The game lists its Multisampling choices once per start, so turning "
                      "this on takes effect after restarting the game; turning it off applies the next time the game "
                      "resets its display, for example after changing Multisampling or the resolution in its Video "
                      "options");
    changed |= Toggle("Report AMD to DXVK", c.dxvkAmdVendor,
                      "For an NVIDIA card behind DXVK: DXVK offers the RESZ depth copy only to AMD and Intel cards, so "
                      "CoAGraphics asks it to report AMD (d3d9.customVendorId = 1002) and multisampling becomes "
                      "available, as that line in dxvk.conf would do. The game and DXVK then see an AMD card. Takes "
                      "effect after restarting the game");
    return changed;
}

bool DrawWaveRate(Config& c)
{
    int index = 0;
    for (int i = 0; i < static_cast<int>(std::size(kWaveRates)); ++i)
        if (kWaveRates[i] == c.waterWaveRate)
            index = i;
    const bool changed =
        ImGui::Combo("Wave updates", &index, kWaveRateNames, static_cast<int>(std::size(kWaveRateNames)));
    ImGui::SetItemTooltip("%s", "How often the waves are recomputed; the water blends from the previous wave shape "
                                "to the latest in between, which saves GPU time. Every frame = no saving");
    if (changed)
        c.waterWaveRate = kWaveRates[index];
    return changed;
}

bool DrawWater(Config& c)
{
    const Section section("Water");
    if (!section)
        return false;
    bool changed = Toggle("Modern water", c.water,
                          "Shade lakes, rivers, the sea and indoor pools like the modern client; water surfaces write "
                          "depth while it is drawn. Off: the client's own water");
    changed |= Choice("Water quality", c.waterQuality, 1, kWaterQualityNames,
                      "Size of the wave simulation and detail of the reflections");
    changed |= DrawWaveRate(c);
    changed |= Slider(c, &Config::waterWaves, "Waves", "%.2f", "Wave height, 0 = flat water");
    changed |= Slider(c, &Config::waterWind, "Wind", "%.2f",
                      "Wind that drives the waves; stronger wind makes longer, rougher waves");
    changed |= Slider(c, &Config::waterFoam, "Foam", "%.2f", "Foam on wave crests, 0 = none");
    changed |= Slider(c, &Config::waterShoreFoam, "Shore foam", "%.2f",
                      "Foam along shores and in shallow water, 0 = none");
    changed |= Slider(c, &Config::waterShoreWaves, "Shore waves", "%.2f",
                      "Small waves washing in and out at the waterline, 0 = a still waterline");
    changed |= Slider(c, &Config::waterReflections, "Reflections", "%.2f",
                      "Reflections of the sky and the scene, 0 = none");
    changed |= Slider(c, &Config::waterReflectionWaviness, "Reflection waviness", "%.2f",
                      "How much the waves bend the reflections, without changing the waves themselves: lower is "
                      "calmer and clearer, 0 = a mirror even on rough water, 1 = every wave bends them");
    changed |= Slider(c, &Config::waterSpecular, "Sun highlight", "%.2f",
                      "Highlight of the sun or moon on the water, 0 = none");
    changed |= Slider(c, &Config::waterMoonGlint, "Moon highlight", "%.2f",
                      "The moon's highlight on the water at night, on top of Sun highlight: the night's light is "
                      "dim, while the moon's disc is bright. 1 = as dim as the night's light");
    changed |= Slider(c, &Config::waterGlintWidth, "Highlight width", "%.2f",
                      "How wide the sun's or moon's highlight spreads sideways on the water, for discs that look "
                      "larger in the sky; it leaves the streak's length alone. 1 = the disc's own width");
    changed |= Slider(c, &Config::waterClarity, "Clarity", "%.2f",
                      "How far you see into the water; larger is clearer", ImGuiSliderFlags_Logarithmic);
    changed |= Slider(c, &Config::waterZoneColors, "Zone colours", "%.2f",
                      "How much the zone's own water colours from the client's lights tint the water, 0 = the modern "
                      "colours only");
    changed |= Slider(c, &Config::waterRipples, "Ripples", "%.2f",
                      "Wakes of players, creatures, pets and mounts in the water: a thin V behind a unit that runs or "
                      "swims, one ring as it starts or stops, a calm surface while it stands. 0.5 = default, 0 = none");
    changed |= Toggle("Client splashes", c.waterClientSplashes,
                      "Keep the client's own flat splash and wake sprites while the ripples run; off hides them for "
                      "every unit, also those beyond the ripples' reach");
    changed |= Choice("Water view", c.waterDebugView, 0, kWaterDebugViewNames,
                      "Show one input of the water shading instead of the scene");
    return changed;
}

bool DrawWindWave(Config& c, bool tree)
{
    float& direction = tree ? c.treeWindDirection : c.bushWindDirection;
    float& speed = tree ? c.treeWindSpeed : c.bushWindSpeed;
    float& amplitude = tree ? c.treeWindAmplitude : c.bushWindAmplitude;
    float& wavelength = tree ? c.treeWindWavelength : c.bushWindWavelength;
    float& lean = tree ? c.treeWindLean : c.bushWindLean;
    float& crossAmplitude = tree ? c.treeWindCrossAmplitude : c.bushWindCrossAmplitude;
    float& crossWavelength = tree ? c.treeWindCrossWavelength : c.bushWindCrossWavelength;
    float& crossAngle = tree ? c.treeWindCrossAngle : c.bushWindCrossAngle;
    float& variance = tree ? c.treeWindVariance : c.bushWindVariance;
    float& gust = tree ? c.treeWindGust : c.bushWindGust;
    float& distanceFade = tree ? c.treeWindDistanceFade : c.bushWindDistanceFade;
    bool changed = Slider("Direction", direction, 0.0f, 360.0f, "%.0f", "Wind heading in the world plane, degrees");
    changed |= Slider("Speed", speed, 0.0f, 12.0f, "%.2f", "How fast the waves travel, yards per second");
    changed |= Slider("Amplitude", amplitude, 0.0f, 6.0f, "%.2f", "Tilt of the primary wave at the crown, degrees");
    changed |= Slider("Wavelength", wavelength, 2.0f, 80.0f, "%.1f", "Length of the primary wave, yards");
    changed |= Slider("Lean", lean, 0.0f, 4.0f, "%.2f", "Constant downwind lean, degrees");
    changed |= Slider("Cross amplitude", crossAmplitude, 0.0f, 3.0f, "%.2f", "Tilt of the secondary swell, degrees");
    changed |= Slider("Cross wavelength", crossWavelength, 2.0f, 40.0f, "%.1f", "Length of the secondary swell, yards");
    changed |= Slider("Cross angle", crossAngle, 0.0f, 180.0f, "%.0f",
                      "Heading of the secondary swell relative to the primary wave, degrees");
    changed |= Slider("Variance", variance, 0.0f, 1.0f, "%.2f", "Spread of the sway between neighbours, 0 = uniform");
    changed |= Slider("Gust", gust, 0.0f, 1.0f, "%.2f", "Depth of the slow gust modulation, 0 = none");
    changed |= Slider("Distance fade", distanceFade, 0.0f, 0.05f, "%.3f",
                      "Sway attenuation per yard of distance, 0 = none");
    return changed;
}

bool DrawTreeWind(Config& c)
{
    const Section section("Tree wind");
    if (!section)
        return false;
    bool changed = Toggle("Trees sway", c.treeWind,
                          "Tilt placed trees with travelling waves of wind; takes effect on the next frame");
    changed |= DrawWindWave(c, true);
    changed |= Toggle("Placed doodads only", c.treeDoodadsOnly, "Only map-placed models, never units or spell effects");
    changed |= Toggle("Match foliage names", c.treeMatchNames, "The model name must contain a live-tree word");
    changed |= Toggle("Match tall models", c.treeMatchTallThin,
                      "The model's bounds must be tall and narrow; every enabled test must pass");
    changed |= Toggle("Skip dead trees", c.treeSkipDead, "Leave dead, bare, burnt and felled models still");
    changed |= Slider(c, &Config::treeMinHeight, "Min height", "%.1f", "Tall-model test: least height, yards");
    changed |= Slider(c, &Config::treeMinAspect, "Min aspect", "%.2f", "Tall-model test: height over width");
    changed |= Slider(c, &Config::treeMaxHeight, "Max height", "%.0f",
                      "Trees taller than this stay still, yards, 0 = no limit");
    changed |= Slider(c, &Config::treeMaxDistance, "Max distance", "%.0f",
                      "Trees farther than this stay still, yards, 0 = no limit");
    return changed;
}

bool DrawBushWind(Config& c)
{
    const Section section("Bush wind");
    if (!section)
        return false;
    bool changed = Toggle("Bushes sway", c.bushWind,
                          "Tilt placed bushes and ferns with their own wind; matched by name only");
    changed |= DrawWindWave(c, false);
    changed |= Toggle("Placed doodads only", c.bushDoodadsOnly, "Only map-placed models, never units or spell effects");
    changed |= Toggle("Skip dead bushes", c.bushSkipDead, "Leave dead and bare bushes still");
    changed |= Slider(c, &Config::bushMaxDistance, "Max distance", "%.0f",
                      "Bushes farther than this stay still, yards, 0 = no limit");
    return changed;
}

bool DrawGrassWind(Config& c)
{
    const Section section("Grass");
    if (!section)
        return false;
    bool changed = Toggle("Grass sways", c.grassWind,
                          "Move the client's grass blades with the wind model: steady wind and travelling gusts from "
                          "WindProfile.cdbc, stronger in bad weather. The shader rewrite is made when the game "
                          "starts, so switching this on needs a restart if both grass switches were off");
    changed |= Slider(c, &Config::windStrength, "Wind strength", "%.2f",
                      "Scale of the whole wind, 0 = calm, 1 = as authored");
    changed |= Slider(c, &Config::grassWindAmplitude, "Amplitude", "%.2f",
                      "Sway of the blade tip at wind strength 1, yards");
    changed |= Slider(c, &Config::grassWindFlutter, "Flutter", "%.2f", "Extra shimmer of single blades, yards");
    changed |= Slider(c, &Config::grassWindFlutterSpeed, "Flutter speed", "%.1f",
                      "How fast the shimmer runs, radians per second");
    changed |= Slider(c, &Config::grassWindAnchor, "Anchor", "%.2f",
                      "Share of the blade, from the base, that never moves");
    changed |= Toggle("Bend by model", c.grassModelBend,
                      "Bend each kind of grass and flower from its own root to its own tip, measured from its model; "
                      "flat doodads such as pebbles stay still");
    changed |= Toggle("Grass parts around units", c.grassParting,
                      "Blades lean away from your character and every unit within 40 yards");
    changed |= Slider(c, &Config::grassPartingForce, "Parting force", "%.2f",
                      "How far blades lean away from a unit, yards");
    changed |= Slider(c, &Config::grassPartingRadiusScale, "Radius scale", "%.1f",
                      "Parting radius as a multiple of the unit's collision radius");
    changed |= Slider(c, &Config::grassPartingMinRadius, "Min radius", "%.2f",
                      "Smallest parting radius, yards");
    changed |= Slider(c, &Config::grassPartingMountedScale, "Mounted scale", "%.1f",
                      "Extra parting radius factor while mounted");
    changed |= Slider(c, &Config::grassDensity, "Density", "%.1f",
                      "Plants drawn per plant the client places, near you: copies of the client's own grass, drawn "
                      "again on the GPU. 1 = the client's density");
    changed |= Slider(c, &Config::grassDensityRadius, "Density radius", "%.0f",
                      "Copies thin out plant by plant from half of this distance from the camera to this distance, "
                      "yards");
    changed |= Slider(c, &Config::grassDensitySpread, "Density spread", "%.2f",
                      "How far a copy lies from its plant, yards");
    changed |= Slider(c, &Config::grassDensityFade, "Density fade", "%.1f",
                      "Distance over which a plant grows out of the ground as you approach it, yards; longer = "
                      "slower");
    return changed;
}

bool DrawSnow(Config& c)
{
    const Section section("Snow");
    if (!section)
        return false;
    bool changed = Toggle("Snow lies on snowy ground", c.snow,
                          "Raise the ground the zone paints with snow by a layer of snow, so characters sink in and "
                          "grass is buried, and let its edges spread raggedly onto the ground beside it. The terrain "
                          "shader rewrite is made when the game starts, so switching this on needs a restart if it "
                          "was off then");
    changed |= Slider(c, &Config::snowDepth, "Depth", "%.2f", "How deep the snow lies on flat ground, yards");
    changed |= Slider(c, &Config::snowMaxSlope, "Max slope", "%.0f", "Ground steeper than this holds no snow, degrees");
    changed |= Slider(c, &Config::snowSlopeFade, "Slope fade", "%.0f",
                      "Degrees below the max slope over which the snow thins out");
    changed |= Slider(c, &Config::snowDrift, "Drifts", "%.2f", "Depth variation, share of the depth");
    changed |= Slider(c, &Config::snowEdges, "Edges", "%.2f",
                      "How strongly the snow spreads past the painted snow ground with ragged edges, 0 = the "
                      "client's own snow texture alone");
    changed |= Slider(c, &Config::snowBreakup, "Edge breakup", "%.2f", "0 smooth edges .. 1 ragged, patchy ones");
    changed |= Toggle("Footprints", c.snowFootprints,
                      "Your character and the units near you leave footprints in the snow as they walk, left and "
                      "right, four tracks for mounts and four-legged beasts, with the lifted foot dragging a shallow "
                      "scuff between its prints");
    changed |= Slider(c, &Config::snowFootprintSeconds, "Footprint fill-in", "%.0f",
                      "Seconds a footprint takes to fill back in");
    changed |= Slider(c, &Config::snowFootprintRim, "Footprint rim", "%.2f",
                      "Height of the snow pushed up around a footprint, share of the snow depth");
    changed |= Slider(c, &Config::snowFootprintRadius, "Footprint distance", "%.0f",
                      "How far from the camera footprints are drawn, yards");
    changed |= Slider(c, &Config::snowFootprintFade, "Footprint fade", "%.1f",
                      "Distance over which footprints fade out one by one toward that limit, yards");
    return changed;
}

void DrawTimeOfDay()
{
    const Section section("Time of day");
    if (!section)
        return;
    const TimeOfDayStatus status = CurrentTimeOfDay();
    if (!status.available)
    {
        ImGui::TextDisabled("Needs the 12340 client with its stock game clock");
        return;
    }
    bool frozen = status.frozen;
    if (Toggle("Freeze time", frozen,
               "Hold the game clock at this hour, whatever the server sends. Not saved; off again after a restart"))
    {
        if (frozen)
            FreezeTimeOfDay(status.hours);
        else
            ResumeTimeOfDay();
    }
    float hours = status.hours;
    if (Slider("Hour", hours, 0.0f, kHoursPerDay, "%.2f",
               "Move the sun and moon, the sky and the light; dragging it freezes the clock"))
        FreezeTimeOfDay(hours);
    ImGui::BeginDisabled(!status.frozen);
    if (ImGui::Button("Back to live time"))
        RestoreLiveTimeOfDay();
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("Return the clock to the time it would show now had you not touched it, and let it run");
}

bool DrawDebug(Config& c)
{
    const Section section("Debug");
    if (!section)
        return false;
    bool changed = Choice("View", c.debugView, 0, kDebugViewNames, "Show one input of the fog instead of the scene");
    changed |= Toggle("Sun marker", c.sunMarker, "Red marker where the sun direction projects on screen");
    changed |= Choice("Log level", c.logLevel, 0, kLogLevelNames, "Detail written to CoAGraphics.log");
    return changed;
}
}

void SettingsPanel::PlaceWindow()
{
    const float line = ImGui::GetFontSize();
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    const float margin = kPanelMarginInLines * line;
    const ImVec2 smallest(kMinPanelWidthInLines * line, kMinPanelHeightInLines * line);
    const ImVec2 largest(std::max(display.x - margin, smallest.x), std::max(display.y - margin, smallest.y));
    const ImVec2 firstSize(kPanelWidthInLines * line,
                           std::max(smallest.y, std::min(kPanelHeightInLines * line, display.y - 2.0f * margin)));
    const PanelPlacement& p = m_placement;
    ImGui::SetNextWindowPos(p.known ? ImVec2(p.position[0], p.position[1]) : ImVec2(margin, margin),
                            ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(p.known ? ImVec2(p.size[0], p.size[1]) : firstSize, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(smallest, largest);
}

void SettingsPanel::RememberPlacement()
{
    const ImVec2 position = ImGui::GetWindowPos();
    const ImVec2 size = ImGui::GetWindowSize();
    m_placement = {true, {position.x, position.y}, {size.x, size.y}};
}

bool SettingsPanel::DrawSettings(Config& edited, const FogFrameStatus& fogStatus)
{
    const float footer =
        m_footerHeight > 0.0f ? m_footerHeight : kFirstFooterLines * ImGui::GetFrameHeightWithSpacing();
    ImGui::BeginChild("Settings", ImVec2(0.0f, -footer), ImGuiChildFlags_None, ImGuiWindowFlags_NoNavInputs);
    DrawStatus(fogStatus);
    const float labels =
        std::min(kLabelWidthInLines * ImGui::GetFontSize(), kLabelShareOfWidth * ImGui::GetContentRegionAvail().x);
    ImGui::PushItemWidth(-labels);
    bool changed = DrawQuality(edited);
    changed |= DrawDensity(edited);
    changed |= DrawRegions(edited);
    changed |= DrawLight(edited);
    DrawTimeOfDay();
    changed |= DrawGlowAndGrading(edited);
    changed |= DrawWorld(edited);
    changed |= DrawAntialiasing(edited);
    changed |= DrawWater(edited);
    changed |= DrawTreeWind(edited);
    changed |= DrawBushWind(edited);
    changed |= DrawGrassWind(edited);
    changed |= DrawSnow(edited);
    changed |= DrawDebug(edited);
    ImGui::PopItemWidth();
    ImGui::EndChild();
    return changed;
}

void SettingsPanel::DrawFooter(ConfigStore& store, const WaterFrameStatus& waterStatus,
                               const MultisamplingStatus& multisampling)
{
    const float top = ImGui::GetCursorPosY();
    ImGui::Separator();
    DrawWaterStatus(waterStatus);
    DrawMultisamplingStatus(multisampling);
    DrawSaveRow(store);
    m_footerHeight = ImGui::GetCursorPosY() - top;
}

void SettingsPanel::Draw(ConfigStore& store, const FogFrameStatus& fogStatus, const WaterFrameStatus& waterStatus,
                         const MultisamplingStatus& multisampling, bool& open)
{
    PlaceWindow();
    const bool expanded =
        ImGui::Begin("CoAGraphics", &open, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNavInputs);
    if (!expanded)
    {
        ImGui::End();
        return;
    }
    RememberPlacement();
    ImGui::PushTextWrapPos(0.0f);
    Config edited = store.Get();
    if (DrawSettings(edited, fogStatus))
        store.Apply(edited);
    if (!ImGui::IsAnyItemActive())
        store.LogSettledEdits();
    DrawFooter(store, waterStatus, multisampling);
    ImGui::PopTextWrapPos();
    ImGui::End();
}

void SettingsPanel::DrawSaveRow(ConfigStore& store)
{
    const bool unsaved = store.HasUnsavedChanges();
    ImGui::BeginDisabled(!unsaved);
    if (ImGui::Button("Save"))
        m_saveFailed = !store.Save();
    ImGui::SetItemTooltip("Write the changed settings to CoAGraphics.ini");
    ImGui::SameLine();
    if (ImGui::Button("Revert"))
    {
        store.Revert();
        m_saveFailed = false;
    }
    ImGui::SetItemTooltip("Go back to the settings in CoAGraphics.ini");
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (m_saveFailed)
        ImGui::TextColored(kErrorColour, "Could not write CoAGraphics.ini");
    else
        ImGui::TextDisabled("%s", unsaved ? "Unsaved changes" : "Matches CoAGraphics.ini");
}
