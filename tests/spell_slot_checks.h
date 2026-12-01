#pragma once

namespace spell_slot_checks
{
using local_light_stabiliser_checks::ForwardCamera;
using local_light_stabiliser_checks::kStabiliserFrameSeconds;
using local_light_stabiliser_checks::kStabiliserMap;
using local_light_stabiliser_checks::SameLamps;
using local_light_stabiliser_checks::SpellAhead;
using local_light_stabiliser_checks::StabiliserLight;
using local_light_stabiliser_checks::StepFrame;
using local_light_stabiliser_checks::Uploads;

constexpr float kCharacterDepth = 15.0f;
constexpr float kTowardTheCamera = 10.0f;
constexpr uintptr_t kOnTheCharacter = 1;
constexpr uintptr_t kTenYardsAway = 2;
constexpr float kSmallGlowReach = 1.0f;
constexpr float kLargeGlowReach = 3.0f;
constexpr float kGlowDepth = 10.0f;
constexpr float kReachTolerance = 1e-3f;
constexpr float kBrightEnoughIntensity = 0.4f;
constexpr uint32_t kSlotLamps = kMaxLampLights;
constexpr uint32_t kSlotSpells = 12;
constexpr uintptr_t kFirstSlotSpellId = 100;
constexpr uint32_t kTooManySlots = 99;
constexpr int kHalfStrengthFrames = 3;
constexpr int kFullStrengthFrames = 10;
constexpr int kSpellGoneFrames = static_cast<int>(kSpellLightFadeSeconds / kStabiliserFrameSeconds + 0.5) + 1;
constexpr int kStillFadingFrames = 6;
constexpr int kWatchedFrames = 60;
constexpr int kSeatRunFrames = 120;
constexpr float kMissedCaptureWeight = 0.9f;
constexpr uintptr_t kSeatedSpellId = 200;
constexpr uintptr_t kFirstSeatSpellId = 300;
constexpr uintptr_t kStrongSpellId = 400;
constexpr uint32_t kSeatSpells = 9;
constexpr float kSeatCharacterDepth = 10.0f;
constexpr float kStrongSpellPeak = 4.0f;
constexpr uint32_t kStreamSpells = 12;
constexpr int kStreamFrames = 40;
constexpr uintptr_t kFirstStreamSpellId = 500;
constexpr float kStreamPeakStep = 2.0f;
constexpr uint32_t kLoweredSlots = 2;
constexpr uintptr_t kFirstRisingSpellId = 600;
constexpr uintptr_t kWaitingSpellId = 700;
constexpr float kWaitingSpellDistance = 3.5f;
constexpr int kAbsentSeatLitCaptures = 4;
constexpr float kAbsentHolderLastWeight = 0.2f;
constexpr float kAbsentHolderSteepestStep = 0.2f;

PointLightUpload UploadWithSlots(uint32_t slots)
{
    PointLightUpload upload;
    upload.linear = false;
    upload.spellIntensity = 1.0f;
    upload.spellSlots = slots;
    return upload;
}

LocalLightCamera CameraWithFocus(float focusDepth)
{
    LocalLightCamera camera = ForwardCamera();
    camera.focus[2] = focusDepth;
    return camera;
}

LocalLightInputs RankedPair(const LocalLightCamera& camera, const float character[3], bool characterFirst)
{
    const LocalPointLight onCharacter = SpellAhead(kOnTheCharacter, character[0], character[2], 1.0f);
    const LocalPointLight away = SpellAhead(kTenYardsAway, character[0], character[2] - kTowardTheCamera, 1.0f);
    LocalLightInputs inputs;
    const PointLightUpload upload = UploadWithSlots(1);
    engine::SelectLocalPointLightInView(inputs, characterFirst ? onCharacter : away, camera, upload);
    engine::SelectLocalPointLightInView(inputs, characterFirst ? away : onCharacter, camera, upload);
    return inputs;
}

uintptr_t UploadedSpell(const LocalLightInputs& inputs)
{
    return inputs.spellLightCount == 1 ? inputs.pointLights[inputs.pointLightCount - 1].nativeId : 0;
}

void CheckTheLightOnTheCharacterOutranksTheSameLightTenYardsAway()
{
    const LocalLightCamera following = CameraWithFocus(kCharacterDepth - kCharacterLightHeight);
    float character[3];
    engine::CharacterLightPoint(following.focus, character);
    const LocalLightInputs forwards = RankedPair(following, character, true);
    const LocalLightInputs backwards = RankedPair(following, character, false);
    const LocalPointLight onCharacter = SpellAhead(kOnTheCharacter, character[0], character[2], 1.0f);
    const LocalPointLight away = SpellAhead(kTenYardsAway, character[0], character[2] - kTowardTheCamera, 1.0f);
    const bool pooled = forwards.spellCandidateCount == 2;
    const LocalPointLight& first = forwards.spellCandidates[0];
    const LocalPointLight& second = forwards.spellCandidates[1];
    std::printf("     rank at the character: %.4f on it, %.4f for the same light 10 yd away and nearer the camera\n",
                pooled ? first.rankPriority : 0.0, pooled ? second.rankPriority : 0.0);
    Check(UploadedSpell(forwards) == kOnTheCharacter && UploadedSpell(backwards) == kOnTheCharacter && pooled &&
              first.nativeId == kOnTheCharacter && second.nativeId == kTenYardsAway &&
              first.rankPriority == engine::SpellLightRank(first, character) &&
              first.rankPriority > second.rankPriority &&
              engine::LocalLightPriority(second, following.position) >
                  engine::LocalLightPriority(first, following.position),
          "with one spell slot, the spell light on the character takes it from the same light 10 yd away, even "
          "though that one is nearer the camera, whichever is captured first");

    const LocalLightCamera atTheCamera = CameraWithFocus(0.0f);
    const LocalLightInputs cameraForwards = RankedPair(atTheCamera, character, true);
    const LocalLightInputs cameraBackwards = RankedPair(atTheCamera, character, false);
    LocalLightInputs withoutView;
    engine::SelectLocalPointLight(withoutView, onCharacter, atTheCamera.position, UploadWithSlots(1));
    engine::SelectLocalPointLight(withoutView, away, atTheCamera.position, UploadWithSlots(1));
    Check(UploadedSpell(cameraForwards) == kTenYardsAway && UploadedSpell(cameraBackwards) == kTenYardsAway &&
              UploadedSpell(withoutView) == kTenYardsAway,
          "with the focus at the camera, or with no focus at all, the spell slot follows the camera: the light "
          "nearer the camera takes it");
}

LocalPointLight GlowAtIntensity(uintptr_t id, float unitReach, float intensity)
{
    LocalPointLight glow = SpellAhead(id, 0.0f, kGlowDepth, intensity);
    glow.attenuation[2] = (1.0f / kLocalPointLightContributionCutoff - 1.0f) / (unitReach * unitReach);
    glow.sourceIntensity = intensity;
    return glow;
}

void CheckAGlowUnderTheMinimumReachIsTooSmallAtAnyIntensity()
{
    const LocalLightCamera camera = ForwardCamera();
    bool smallRefused = true;
    bool largeSelected = true;
    bool counted = true;
    bool reachSteady = true;
    float brightestSmallReach = 0.0f;
    for (const bool linear : {false, true})
        for (const float intensity : {0.1f, 0.4f, 0.7f, 1.0f, 4.0f})
        {
            PointLightUpload upload = UploadWithSlots(kDefaultSpellLightSlots);
            upload.linear = linear;
            upload.spellIntensity = intensity;
            const LocalPointLight smallGlow = GlowAtIntensity(1, kSmallGlowReach, intensity);
            const LocalPointLight largeGlow = GlowAtIntensity(2, kLargeGlowReach, intensity);
            LocalLightInputs inputs;
            smallRefused = smallRefused && engine::SelectLocalPointLightInViewFor(inputs, smallGlow, camera, upload) ==
                                               LocalLightSelection::TooSmall;
            const LocalLightSelection largeVerdict =
                engine::SelectLocalPointLightInViewFor(inputs, largeGlow, camera, upload);
            largeSelected = largeSelected && (intensity < kBrightEnoughIntensity ||
                                              largeVerdict == LocalLightSelection::Selected);
            counted = counted && inputs.skippedSmallSpells == 1 &&
                      inputs.spellLightCount == (largeVerdict == LocalLightSelection::Selected ? 1u : 0u);
            const float smallReach = engine::SpellLightReachAtUnitIntensity(smallGlow, upload);
            const float largeReach = engine::SpellLightReachAtUnitIntensity(largeGlow, upload);
            reachSteady = reachSteady && std::fabs(smallReach - kSmallGlowReach) < kReachTolerance &&
                          std::fabs(largeReach - kLargeGlowReach) < kReachTolerance;
            if (!linear)
                brightestSmallReach =
                    std::max(brightestSmallReach, engine::PointLightCutoff(smallGlow.color, smallGlow.attenuation));
        }
    std::printf("     a glow of %.1f yd at SpellLightIntensity 1 reaches up to %.2f yd at SpellLightIntensity 4 and is "
                "still refused; minimum %.2f yd\n",
                kSmallGlowReach, brightestSmallReach, kSpellLightMinReach);
    const std::string verdict = engine::LocalLightSelectionName(LocalLightSelection::TooSmall);
    Check(smallRefused && largeSelected && counted && reachSteady && brightestSmallReach > kSpellLightMinReach &&
              verdict.find("SpellLightIntensity 1") != std::string::npos,
          "a spell glow reaching 1 yd at SpellLightIntensity 1 gets the verdict too small at every SpellLightIntensity "
          "from 0.1 to 4, with or without decoded colours, even where its reach at that intensity passes the "
          "minimum; a 3 yd glow is selected from 0.4 up; the reach measured is the one at intensity 1");
}

LocalLightInputs LampsAndSpells(uint32_t slots, const LocalLightCamera& camera)
{
    LocalLightInputs inputs;
    const PointLightUpload upload = UploadWithSlots(slots);
    std::vector<LocalPointLight> lamps = local_light_stabiliser_checks::NineLightsAhead();
    lamps.pop_back();
    for (const LocalPointLight& lamp : lamps)
        engine::SelectLocalPointLightInView(inputs, lamp, camera, upload);
    for (uint32_t i = 0; i < kSlotSpells; ++i)
        engine::SelectLocalPointLightInView(
            inputs, SpellAhead(kFirstSlotSpellId + i, 0.0f, 10.0f + static_cast<float>(i), 1.0f), camera, upload);
    return inputs;
}

bool SpellsFollowTheLamps(const LocalLightInputs& inputs, uint32_t spells)
{
    if (inputs.pointLightCount != kSlotLamps + spells || inputs.spellLightCount != spells)
        return false;
    for (uint32_t i = 0; i < inputs.pointLightCount; ++i)
    {
        const bool spell = inputs.pointLights[i].source == LocalLightSource::Spell;
        const uintptr_t expectedSpell = kFirstSlotSpellId + i - kSlotLamps;
        if (spell != (i >= kSlotLamps) || (spell && inputs.pointLights[i].nativeId != expectedSpell))
            return false;
    }
    return true;
}

void CheckSpellSlotsCapTheUploadedSpells()
{
    const LocalLightCamera camera = ForwardCamera();
    const LocalLightInputs none = LampsAndSpells(0, camera);
    LocalLightInputs lampsOnly;
    std::vector<LocalPointLight> lamps = local_light_stabiliser_checks::NineLightsAhead();
    lamps.pop_back();
    for (const LocalPointLight& lamp : lamps)
        engine::SelectLocalPointLightInView(lampsOnly, lamp, camera, UploadWithSlots(0));
    bool capped = SpellsFollowTheLamps(none, 0) && SameLamps(none, lampsOnly) &&
                  none.pointLightCount == lampsOnly.pointLightCount && none.spellCandidateCount == kSlotSpells;
    bool stabilised = true;
    for (const uint32_t slots : {2u, 4u, 8u, kTooManySlots})
    {
        const uint32_t expected = std::min(slots, kMaxSpellLights);
        LocalLightInputs inputs = LampsAndSpells(slots, camera);
        capped = capped && SpellsFollowTheLamps(inputs, expected) && SameLamps(inputs, none);
        LocalLightStabiliser stabiliser;
        StepFrame(stabiliser, camera, 0.0, inputs, kStabiliserMap, slots);
        stabilised = stabilised && SpellsFollowTheLamps(inputs, expected) && SameLamps(inputs, none);
    }
    LocalLightStabiliser stabiliser;
    LocalLightInputs stepped = none;
    StepFrame(stabiliser, camera, 0.0, stepped, kStabiliserMap, 0);
    stabilised = stabilised && SpellsFollowTheLamps(stepped, 0);
    Check(capped && stabilised,
          "eight lamps and twelve spell lights upload the eight lamps first and then the spells with most light at "
          "the character, two with SpellLightSlots 2, four with 4, eight with 8 and at most eight with 99; with 0 "
          "no spell is uploaded and the lamps are the lamp-only lamps, before and after the stabiliser");

    SpellLightCollector lights;
    lights.Add(spell_light_checks::GlowAt(1, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f));
    lights.Publish();
    LocalLightInputs off;
    LocalLightInputs on;
    const uint32_t addedOff = engine::AddSpellLights(off, lights, camera, UploadWithSlots(0));
    const uint32_t addedOn = engine::AddSpellLights(on, lights, camera, UploadWithSlots(kDefaultSpellLightSlots));
    Check(addedOff == 0 && off.spellCandidateCount == 0 && off.pointLightCount == 0 && addedOn == 1 &&
              on.spellLightCount == 1,
          "with no spell slots the spell collector adds no spell light, not even to the spell candidate pool");
}

void CheckSpellLightSlotsSetting(const std::wstring& outDir, const std::wstring& shippedIni)
{
    ConfigStore shipped;
    shipped.Load(NarrowPath(shippedIni));
    const std::string text = ReadText(shippedIni);
    const std::vector<std::string> lines = water_settings_checks::IniLines(text);
    Check(Config().spellLightSlots == static_cast<int>(kDefaultSpellLightSlots) &&
              shipped.Get().spellLightSlots == Config().spellLightSlots &&
              std::count(lines.begin(), lines.end(), std::string("SpellLightSlots=4")) == 1 &&
              text.find("; How many spell lights shine at once, 0..8, on top of the world's eight lamps") !=
                  std::string::npos &&
              text.find("They share the eight light slots") == std::string::npos,
          "SpellLightSlots is 4 in the code and in the shipped INI, which documents it and no longer says spells "
          "share the eight light slots");

    const std::wstring savedIni = FullPath(outDir + L"\\spell-light-slots.ini");
    bool clamped = true;
    const struct
    {
        const wchar_t* written;
        int loaded;
    } values[] = {{L"99", static_cast<int>(kMaxSpellLights)}, {L"-3", 0}, {L"2", 2}, {L"0", 0}};
    for (const auto& value : values)
    {
        CopyFileW(shippedIni.c_str(), savedIni.c_str(), FALSE);
        WritePrivateProfileStringW(L"CoAGraphics", L"SpellLightSlots", value.written, savedIni.c_str());
        ConfigStore store;
        store.Load(NarrowPath(savedIni));
        clamped = clamped && store.Get().spellLightSlots == value.loaded;
    }
    Check(clamped, "SpellLightSlots reads 99 as 8, -3 as 0, and 2 and 0 as written");

    Config two;
    two.spellLightSlots = 2;
    Config spellsOff;
    spellsOff.spellLights = false;
    Config unclamped;
    unclamped.spellLightSlots = static_cast<int>(kTooManySlots);
    Config lampsOff;
    lampsOff.spellLightSlots = 0;
    Check(LocalLightUpload(Config(), kEasternKingdoms).spellSlots == kDefaultSpellLightSlots &&
              LocalLightUpload(two, kEasternKingdoms).spellSlots == 2 &&
              LocalLightUpload(spellsOff, kEasternKingdoms).spellSlots == 0 &&
              LocalLightUpload(unclamped, kEasternKingdoms).spellSlots == kMaxSpellLights &&
              LocalLightUpload(lampsOff, kEasternKingdoms).intensity ==
                  LocalLightUpload(Config(), kEasternKingdoms).intensity,
          "the light upload takes its spell slots from SpellLightSlots, none with SpellLights=0 and at most eight, "
          "and the lamps' upload does not depend on it");
    Check(SettingChanges(Config(), two) == "SpellLightSlots 4 -> 2" && !SameFogSettings(Config(), two),
          "a SpellLightSlots change is logged and counts as a fog setting change");

    Config surfacesOnly;
    surfacesOnly.spellLightsInFog = false;
    Check(Config().spellLightsInFog && shipped.Get().spellLightsInFog &&
              std::count(lines.begin(), lines.end(), std::string("SpellLightsInFog=1")) == 1 &&
              text.find("; 1 = spell lights glow in the fog around them; 0 = they keep their pools of light") !=
                  std::string::npos &&
              SettingChanges(Config(), surfacesOnly) == "SpellLightsInFog 1 -> 0" &&
              !SameFogSettings(Config(), surfacesOnly),
          "SpellLightsInFog is 1 in the code and in the shipped INI, which documents it; a change is logged and "
          "counts as a fog setting change");
}

LocalLightInputs SpellCapture(const std::vector<LocalPointLight>& lights, const LocalLightCamera& camera,
                              uint32_t slots)
{
    LocalLightInputs inputs;
    const PointLightUpload upload = UploadWithSlots(slots);
    for (const LocalPointLight& light : lights)
        engine::SelectLocalPointLightInView(inputs, light, camera, upload);
    return inputs;
}

struct SeatRun
{
    LocalLightStabiliser withSpells;
    LocalLightStabiliser lampsOnly;
    LocalLightCamera camera = CameraWithFocus(kSeatCharacterDepth - kCharacterLightHeight);
    std::vector<LocalPointLight> lamps;
    uint32_t slots = kDefaultSpellLightSlots;
    int frame = 0;
    bool lampsUntouched = true;

    explicit SeatRun(bool seatsOverFadingLights = kSpellLightsSeatOverFadingLights, bool withLamps = false)
        : withSpells(seatsOverFadingLights)
    {
        if (withLamps)
        {
            lamps = local_light_stabiliser_checks::NineLightsAhead();
            lamps.pop_back();
        }
    }

    LocalLightInputs Step(const std::vector<LocalPointLight>& spells)
    {
        const double seconds = frame++ * kStabiliserFrameSeconds;
        std::vector<LocalPointLight> lights = lamps;
        lights.insert(lights.end(), spells.begin(), spells.end());
        LocalLightInputs inputs = SpellCapture(lights, camera, slots);
        LocalLightInputs reference = SpellCapture(lamps, camera, slots);
        StepFrame(withSpells, camera, seconds, inputs, kStabiliserMap, slots);
        StepFrame(lampsOnly, camera, seconds, reference, kStabiliserMap, slots);
        lampsUntouched = lampsUntouched && SameLamps(inputs, reference) &&
                         engine::LampLightCount(inputs) == engine::LampLightCount(reference) &&
                         withSpells.Activity().admissions == lampsOnly.Activity().admissions &&
                         withSpells.Activity().evictions == lampsOnly.Activity().evictions;
        return inputs;
    }
};

float WeightOf(const LocalLightInputs& inputs, uintptr_t id)
{
    float weight = 0.0f;
    return Uploads(inputs, id, &weight) ? weight : -1.0f;
}

LocalPointLight SeatSpell(uintptr_t id, float fromTheCharacter, float peak = 1.0f)
{
    return SpellAhead(id, 0.0f, kSeatCharacterDepth + fromTheCharacter, peak);
}

std::vector<LocalPointLight> SeatSpells(uint32_t count)
{
    std::vector<LocalPointLight> spells;
    for (uint32_t i = 0; i < count; ++i)
        spells.push_back(SeatSpell(kFirstSeatSpellId + i, static_cast<float>(i)));
    return spells;
}

void CheckASpellInAFreeSeatShinesAtOnceAndFadesOutIn015Seconds()
{
    SeatRun run(kSpellLightsSeatOverFadingLights, true);
    run.Step({});
    const LocalPointLight spell = SeatSpell(kSeatedSpellId, 0.0f);
    float rising[kHalfStrengthFrames] = {};
    bool uploadedAtOnce = true;
    for (float& weight : rising)
    {
        weight = WeightOf(run.Step({spell}), kSeatedSpellId);
        uploadedAtOnce = uploadedAtOnce && weight >= 0.0f;
    }
    float full = 0.0f;
    for (int i = 0; i < kFullStrengthFrames; ++i)
        full = WeightOf(run.Step({spell}), kSeatedSpellId);
    float stillFading = 0.0f;
    int lastUploaded = 0;
    for (int i = 1; i <= kWatchedFrames; ++i)
    {
        const float weight = WeightOf(run.Step({}), kSeatedSpellId);
        if (weight >= 0.0f)
            lastUploaded = i;
        if (i == kStillFadingFrames)
            stillFading = weight;
    }
    std::printf("     spell in a free seat at 60 fps: weight %.3f %.3f %.3f in its first three frames; once gone, "
                "%.3f after 0.1 s, last uploaded %d frames after its last capture\n",
                rising[0], rising[1], rising[2], stillFading, lastUploaded);
    Check(uploadedAtOnce && rising[kHalfStrengthFrames - 1] >= 0.5f && full == 1.0f && stillFading > 0.0f &&
              stillFading < 1.0f && lastUploaded < kSpellGoneFrames && run.lampsUntouched,
          "a spell light taking a free spell seat is uploaded on its first capture and reaches half strength within "
          "three frames at 60 fps; once it leaves it fades, still lit 0.1 s later and gone 0.15 s and a frame after "
          "its last capture, and the eight lamps are those of the run without it");
}

void CheckASpellMissingOneCaptureKeepsShining()
{
    SeatRun run(kSpellLightsSeatOverFadingLights, true);
    const LocalPointLight spell = SeatSpell(kSeatedSpellId, 0.0f);
    float full = 0.0f;
    for (int i = 0; i < kFullStrengthFrames; ++i)
        full = WeightOf(run.Step({spell}), kSeatedSpellId);
    const float missed = WeightOf(run.Step({}), kSeatedSpellId);
    const float back = WeightOf(run.Step({spell}), kSeatedSpellId);
    std::printf("     spell missing one capture at 60 fps: weight %.3f before, %.3f in the missed capture, %.3f the "
                "capture after\n",
                full, missed, back);
    Check(full == 1.0f && missed >= kMissedCaptureWeight && back == 1.0f && run.lampsUntouched,
          "a spell light missing from one capture stays uploaded at 90% or more of its strength and is back at full "
          "strength the capture after");
}

bool UploadsExactly(const LocalLightInputs& inputs, uintptr_t firstId, uint32_t count)
{
    uint32_t found = 0;
    for (uint32_t i = engine::LampLightCount(inputs); i < inputs.pointLightCount; ++i)
    {
        const uintptr_t id = inputs.pointLights[i].nativeId;
        found += id >= firstId && id < firstId + count ? 1 : 0;
    }
    return found == count && inputs.spellLightCount == count;
}

void CheckNineSpellsOverFourSeats()
{
    SeatRun run(kSpellLightsSeatOverFadingLights, true);
    run.Step({});
    const std::vector<LocalPointLight> spells = SeatSpells(kSeatSpells);
    int framesRight = 0;
    float weakestSeated = 0.0f;
    for (int i = 0; i < kSeatRunFrames; ++i)
    {
        const LocalLightInputs inputs = run.Step(spells);
        const bool right = UploadsExactly(inputs, kFirstSeatSpellId, kDefaultSpellLightSlots) &&
                           inputs.pointLightCount == kMaxLampLights + kDefaultSpellLightSlots;
        framesRight += right ? 1 : 0;
        weakestSeated = WeightOf(inputs, kFirstSeatSpellId + kDefaultSpellLightSlots - 1);
    }
    std::printf("     nine spell lights over four seats: the four nearest the character uploaded alone in %d of %d "
                "frames, the fourth at weight %.3f at the end\n",
                framesRight, kSeatRunFrames, weakestSeated);
    Check(framesRight == kSeatRunFrames && weakestSeated == 1.0f && run.lampsUntouched &&
              run.withSpells.SpellActivity().evictions == 0,
          "nine spell lights appearing beside eight lamps: the four with most light at the character take the four "
          "seats and shine, the other five wait without a swap, and the lamps are those of the run without spells "
          "in every frame");
}

struct OverFadingLight
{
    int newcomerUploaded = -1;
    int newcomerHalf = -1;
    int replacedGone = -1;
    bool replacedLitWhileNewcomerRises = false;
    bool replacedCameBack = false;
    uint32_t mostSpells = 0;
    uint32_t steadySpells = 0;
    bool lampsUntouched = false;
};

OverFadingLight SeatAStrongerSpell(bool seatsOverFadingLights, uint32_t slots)
{
    SeatRun run(seatsOverFadingLights, true);
    run.slots = slots;
    std::vector<LocalPointLight> spells = SeatSpells(slots);
    for (int i = 0; i < kFullStrengthFrames; ++i)
        run.Step(spells);
    const uintptr_t replacedId = kFirstSeatSpellId + slots - 1;
    spells.push_back(SeatSpell(kStrongSpellId, 0.0f, kStrongSpellPeak));
    OverFadingLight result;
    for (int i = 0; i < kWatchedFrames; ++i)
    {
        const LocalLightInputs inputs = run.Step(spells);
        const float newcomer = WeightOf(inputs, kStrongSpellId);
        const float replaced = WeightOf(inputs, replacedId);
        if (newcomer >= 0.0f && result.newcomerUploaded < 0)
        {
            result.newcomerUploaded = i;
            result.replacedLitWhileNewcomerRises = replaced > 0.0f;
        }
        if (newcomer >= 0.5f && result.newcomerHalf < 0)
            result.newcomerHalf = i;
        if (replaced < 0.0f && result.replacedGone < 0)
            result.replacedGone = i;
        result.replacedCameBack = result.replacedCameBack || (result.replacedGone >= 0 && replaced >= 0.0f);
        result.mostSpells = std::max(result.mostSpells, inputs.spellLightCount);
        result.steadySpells = inputs.spellLightCount;
    }
    result.lampsUntouched = run.lampsUntouched;
    return result;
}

void PrintOverFadingLight(const char* name, const OverFadingLight& result)
{
    std::printf("     %s: stronger spell uploaded %d and at half strength %d captures after it appears, replaced light "
                "gone after %d, at most %u spells uploaded, %u at the end\n",
                name, result.newcomerUploaded, result.newcomerHalf, result.replacedGone, result.mostSpells,
                result.steadySpells);
}

void CheckAStrongerSpellTakesASeatOverAFadingLight()
{
    const OverFadingLight riding = SeatAStrongerSpell(true, kDefaultSpellLightSlots);
    PrintOverFadingLight("four seats full", riding);
    Check(riding.newcomerUploaded == 1 && riding.replacedLitWhileNewcomerRises &&
              riding.newcomerHalf <= riding.newcomerUploaded + kHalfStrengthFrames - 1 &&
              riding.replacedGone > 0 && riding.replacedGone <= kSpellGoneFrames && !riding.replacedCameBack &&
              riding.mostSpells == kDefaultSpellLightSlots + 1 && riding.mostSpells <= kMaxSpellLights &&
              riding.steadySpells == kDefaultSpellLightSlots && riding.lampsUntouched,
          "with the four spell seats full, a spell light 1.5 times stronger than the weakest is uploaded on the next "
          "capture and at half strength two frames later while the one it replaces fades out beside it, a fifth "
          "uploaded spell within the eight spell lights; the replaced light is gone 0.15 s and a frame after the "
          "newcomer appeared and does not come back, four spells shine once it is gone, and the lamps are untouched");

    const OverFadingLight capped = SeatAStrongerSpell(false, kDefaultSpellLightSlots);
    const OverFadingLight full = SeatAStrongerSpell(true, kMaxSpellLights);
    PrintOverFadingLight("hard cap", capped);
    PrintOverFadingLight("eight seats full", full);
    Check(capped.mostSpells == kDefaultSpellLightSlots && capped.replacedGone > 0 &&
              capped.replacedGone <= kSpellGoneFrames && capped.newcomerUploaded == capped.replacedGone &&
              !capped.replacedCameBack && capped.steadySpells == kDefaultSpellLightSlots && capped.lampsUntouched &&
              full.mostSpells == kMaxSpellLights && full.newcomerUploaded == full.replacedGone &&
              full.steadySpells == kMaxSpellLights && full.lampsUntouched,
          "without seating over a fading light, and with all eight spell seats full, the stronger spell light waits "
          "for the replaced one to fade out and takes its seat in the capture it goes, never one spell more");
}

using SpellWeights = std::vector<std::pair<uintptr_t, float>>;

uint32_t SpellsLitOrRising(const LocalLightInputs& inputs, SpellWeights& previous)
{
    SpellWeights now;
    uint32_t lit = 0;
    for (uint32_t i = engine::LampLightCount(inputs); i < inputs.pointLightCount; ++i)
    {
        const LocalPointLight& light = inputs.pointLights[i];
        const float weight = light.uploadedColor[0] / light.color[0];
        const auto before = std::find_if(previous.begin(), previous.end(),
                                         [&](const auto& seen) { return seen.first == light.nativeId; });
        lit += weight == 1.0f || before == previous.end() || weight > before->second ? 1 : 0;
        now.emplace_back(light.nativeId, weight);
    }
    previous = now;
    return lit;
}

void CheckAStreamOfStrongerSpellsSwapsOneForOne()
{
    SeatRun run(kSpellLightsSeatOverFadingLights, true);
    std::vector<LocalPointLight> spells = SeatSpells(kDefaultSpellLightSlots);
    SpellWeights previous;
    for (int i = 0; i < kFullStrengthFrames; ++i)
        SpellsLitOrRising(run.Step(spells), previous);
    uint32_t fewestLit = kMaxSpellLights;
    uint32_t mostUploaded = 0;
    float peak = kStrongSpellPeak;
    LocalLightInputs inputs;
    for (int frame = 0; frame < kStreamFrames; ++frame)
    {
        if (frame < static_cast<int>(kStreamSpells))
        {
            spells.push_back(SeatSpell(kFirstStreamSpellId + frame, 0.0f, peak));
            peak *= kStreamPeakStep;
        }
        inputs = run.Step(spells);
        fewestLit = std::min(fewestLit, SpellsLitOrRising(inputs, previous));
        mostUploaded = std::max(mostUploaded, inputs.spellLightCount);
    }
    const uintptr_t firstOfTheStrongest = kFirstStreamSpellId + kStreamSpells - kDefaultSpellLightSlots;
    const bool strongestShine = UploadsExactly(inputs, firstOfTheStrongest, kDefaultSpellLightSlots) &&
                                WeightOf(inputs, kFirstStreamSpellId + kStreamSpells - 1) == 1.0f;
    std::printf("     a new spell light twice as strong every frame for 12 frames over four full seats: at least %u "
                "spells lit or rising in every frame, at most %u uploaded, the four strongest alone at the end: %s\n",
                fewestLit, mostUploaded, strongestShine ? "yes" : "no");
    Check(fewestLit >= kDefaultSpellLightSlots && mostUploaded <= kMaxSpellLights && strongestShine &&
              run.lampsUntouched,
          "a stream of ever stronger spell lights over four full seats swaps one for one: every frame keeps four "
          "spells lit or rising while the replaced ones fade, a challenge waits while the eight spell lights are in "
          "use and its replacement could not be seated, and the four strongest shine alone in the end");
}

void CheckLoweredSlotsKeepTheStrongestSeatedSpells()
{
    SeatRun run(false, true);
    std::vector<LocalPointLight> spells;
    for (uint32_t i = 0; i < kDefaultSpellLightSlots; ++i)
    {
        spells.push_back(SeatSpell(kFirstRisingSpellId + i, 0.0f, kStrongSpellPeak * static_cast<float>(i + 1)));
        run.Step(spells);
    }
    for (int i = 0; i < kFullStrengthFrames; ++i)
        run.Step(spells);
    run.slots = kLoweredSlots;
    const uintptr_t strongest = kFirstRisingSpellId + kDefaultSpellLightSlots - 1;
    int framesRight = 0;
    for (int i = 0; i < kWatchedFrames; ++i)
    {
        const LocalLightInputs inputs = run.Step(spells);
        const bool right = inputs.spellLightCount == kLoweredSlots && WeightOf(inputs, strongest) == 1.0f &&
                           WeightOf(inputs, strongest - 1) == 1.0f;
        framesRight += right ? 1 : 0;
    }
    std::printf("     SpellLightSlots 4 -> 2 with a hard cap: the two strongest spells uploaded alone at full strength "
                "in %d of %d frames\n",
                framesRight, kWatchedFrames);
    Check(framesRight == kWatchedFrames && run.lampsUntouched,
          "with a hard cap, lowering SpellLightSlots from 4 to 2 keeps the two strongest seated spell lights "
          "uploaded at full strength in every frame, whatever order the spells first appeared in");
}

struct AbsentHolder
{
    int newcomerLit = -1;
    int holderGone = -1;
    float holderLastWeight = -1.0f;
    float steepestStep = 0.0f;
    bool holderCameBack = false;
    uint32_t mostSpells = 0;
};

AbsentHolder SeatAWaitingSpellAfterAnAbsence()
{
    SeatRun run(kSpellLightsSeatOverFadingLights, true);
    std::vector<LocalPointLight> spells = SeatSpells(kDefaultSpellLightSlots);
    spells.push_back(SeatSpell(kWaitingSpellId, kWaitingSpellDistance));
    for (int i = 0; i < kFullStrengthFrames; ++i)
        run.Step(spells);
    const uintptr_t holderId = kFirstSeatSpellId + 1;
    spells.erase(spells.begin() + 1);
    AbsentHolder result;
    float previous = 1.0f;
    for (int capture = 1; capture <= kWatchedFrames; ++capture)
    {
        const LocalLightInputs inputs = run.Step(spells);
        const float newcomer = WeightOf(inputs, kWaitingSpellId);
        const float holder = WeightOf(inputs, holderId);
        if (newcomer > 0.0f && result.newcomerLit < 0)
            result.newcomerLit = capture;
        if (holder >= 0.0f)
        {
            result.holderCameBack = result.holderCameBack || result.holderGone >= 0;
            result.steepestStep = std::max(result.steepestStep, previous - holder);
            result.holderLastWeight = holder;
            previous = holder;
        }
        else if (result.holderGone < 0)
            result.holderGone = capture;
        result.mostSpells = std::max(result.mostSpells, inputs.spellLightCount);
    }
    return result;
}

void CheckAnAbsentSpellFreesItsSeatAfterItsBriefMiss()
{
    const AbsentHolder absent = SeatAWaitingSpellAfterAnAbsence();
    std::printf("     a seat holder absent with a weaker spell waiting: the waiting spell lit %d captures after the "
                "holder's last, the holder last uploaded at weight %.3f, gone after %d, steepest fade step %.3f, at "
                "most %u spells uploaded\n",
                absent.newcomerLit, absent.holderLastWeight, absent.holderGone, absent.steepestStep,
                absent.mostSpells);
    Check(absent.newcomerLit > 0 && absent.newcomerLit <= kAbsentSeatLitCaptures && absent.holderGone > 0 &&
              absent.holderGone <= kSpellGoneFrames && absent.holderLastWeight < kAbsentHolderLastWeight &&
              absent.steepestStep < kAbsentHolderSteepestStep && !absent.holderCameBack &&
              absent.mostSpells == kDefaultSpellLightSlots + 1,
          "a seated spell light absent past its brief miss frees its seat: a weaker spell waiting for a seat is lit "
          "within four captures of the holder's last, while the absent light fades out smoothly in a spare slot");
}

void CheckSpellSlots()
{
    CheckTheLightOnTheCharacterOutranksTheSameLightTenYardsAway();
    CheckAGlowUnderTheMinimumReachIsTooSmallAtAnyIntensity();
    CheckSpellSlotsCapTheUploadedSpells();
    CheckASpellInAFreeSeatShinesAtOnceAndFadesOutIn015Seconds();
    CheckASpellMissingOneCaptureKeepsShining();
    CheckNineSpellsOverFourSeats();
    CheckAStrongerSpellTakesASeatOverAFadingLight();
    CheckAStreamOfStrongerSpellsSwapsOneForOne();
    CheckLoweredSlotsKeepTheStrongestSeatedSpells();
    CheckAnAbsentSpellFreesItsSeatAfterItsBriefMiss();
}
}
