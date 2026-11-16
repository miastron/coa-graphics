#pragma once

namespace light_selection_checks
{
constexpr uint64_t kExpectedSelectionHash = 16348353048238281463ull;
constexpr uint64_t kFnvOffset = 14695981039346656037ull;
constexpr uint64_t kFnvPrime = 1099511628211ull;
constexpr uint32_t kBatchLights = 400;
constexpr uint32_t kSpellShare = 4;
constexpr float kReachOfPopulation = 300.0f;
constexpr float kMaxColourChannel = 3.0f;
constexpr float kNearPlane = 0.2f;
constexpr float kFarPlane = 1500.0f;
constexpr float kHugeIntensity = 1.0e20f;

struct Generator
{
    uint64_t state = 0x9E3779B97F4A7C15ull;

    uint32_t Next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return static_cast<uint32_t>(state >> 16);
    }

    float Unit() { return static_cast<float>(Next() & 0xFFFFFF) / static_cast<float>(1u << 24); }
    float Between(float low, float high) { return low + (high - low) * Unit(); }
    bool OneIn(uint32_t n) { return Next() % n == 0; }
};

struct Hasher
{
    uint64_t value = kFnvOffset;

    void Bytes(const void* data, size_t size)
    {
        const unsigned char* bytes = static_cast<const unsigned char*>(data);
        for (size_t i = 0; i < size; ++i)
            value = (value ^ bytes[i]) * kFnvPrime;
    }

    template <typename T>
    void Value(const T& v)
    {
        Bytes(&v, sizeof(v));
    }

    void Light(const LocalPointLight& light)
    {
        Bytes(light.position, sizeof(light.position));
        Bytes(light.color, sizeof(light.color));
        Bytes(light.attenuation, sizeof(light.attenuation));
        Bytes(light.uploadedColor, sizeof(light.uploadedColor));
        Value(light.sourceIntensity);
        Value(light.surfaceShare);
        Value(light.cutoff);
        Value(light.rankPriority);
        Value(light.enabled);
        Value(light.nativeId);
        Value(light.source);
    }

    void Lights(const LocalPointLight* lights, uint32_t count)
    {
        Value(count);
        for (uint32_t i = 0; i < count; ++i)
            Light(lights[i]);
    }

    void State(const LocalLightInputs& out)
    {
        Lights(out.pointLights, out.pointLightCount);
        Lights(out.candidates, out.candidateCount);
        Lights(out.spellCandidates, out.spellCandidateCount);
        Value(out.spellLightCount);
        Value(out.skippedSmallSpells);
    }
};

float AttenuationTerm(Generator& random, const float* choices, uint32_t count)
{
    return choices[random.Next() % count];
}

LocalPointLight RandomLight(Generator& random, uint32_t index)
{
    static const float constant[] = {0.0f, 0.5f, 1.0f};
    static const float linear[] = {0.0f, 0.1f, 0.7f};
    static const float quadratic[] = {0.0f, 0.03f, 1.0f};
    LocalPointLight light;
    for (int i = 0; i < 3; ++i)
    {
        light.position[i] = random.Between(-kReachOfPopulation, kReachOfPopulation);
        light.color[i] = random.OneIn(6) ? 0.0f : random.Between(0.0f, kMaxColourChannel);
        light.attenuation[i] = 0.0f;
    }
    light.position[2] = random.Between(-kNearPlane, kReachOfPopulation);
    light.attenuation[0] = AttenuationTerm(random, constant, 3);
    light.attenuation[1] = AttenuationTerm(random, linear, 3);
    light.attenuation[2] = AttenuationTerm(random, quadratic, 3);
    light.sourceIntensity = random.OneIn(2) ? 1.0f : random.OneIn(5) ? 0.0f : random.Between(0.2f, 4.0f);
    light.source = random.OneIn(kSpellShare) ? LocalLightSource::Spell : LocalLightSource::World;
    light.nativeId = index + 1;
    return light;
}

PointLightUpload UploadFor(uint32_t scenario)
{
    PointLightUpload upload;
    switch (scenario % 5)
    {
    case 0:
        break;
    case 1:
        upload.linear = false;
        upload.intensity = 0.7f;
        upload.reach = 1.5f;
        upload.spellSlots = 8;
        break;
    case 2:
        upload.intensity = 2.5f;
        upload.reach = 0.5f;
        upload.spellSlots = 0;
        break;
    case 3:
        upload.intensity = 0.0f;
        break;
    default:
        upload.intensity = kHugeIntensity;
        break;
    }
    return upload;
}

LocalLightCamera CameraFor(uint32_t scenario)
{
    LocalLightCamera camera = ForwardViewCamera(kNearPlane, kFarPlane);
    if (scenario % 2)
    {
        camera.position[0] = 50.0f;
        camera.position[1] = -20.0f;
        camera.position[2] = 3.0f;
        camera.focus[0] = 50.0f;
        camera.focus[1] = -20.0f;
        camera.focus[2] = 1.0f;
    }
    return camera;
}

constexpr size_t kVerdictCount = 7;

uint64_t SelectionHash(uint32_t (&verdicts)[kVerdictCount])
{
    Generator random;
    Hasher hash;
    uint32_t index = 0;
    for (uint32_t scenario = 0; scenario < 10; ++scenario)
    {
        const PointLightUpload upload = UploadFor(scenario);
        const LocalLightCamera camera = CameraFor(scenario);
        auto out = std::make_unique<LocalLightInputs>();
        for (uint32_t i = 0; i < kBatchLights; ++i)
        {
            const LocalPointLight light = RandomLight(random, index++);
            const LocalLightSelection verdict = engine::SelectLocalPointLightInViewFor(*out, light, camera, upload);
            ++verdicts[static_cast<size_t>(verdict)];
            hash.Value(verdict);
        }
        hash.State(*out);
    }
    return hash.value;
}

constexpr uint32_t kPeakColours = 400000;

float RandomChannel(Generator& random, float ceiling)
{
    if (random.OneIn(8))
        return 0.0f;
    return random.Between(0.0f, random.OneIn(3) ? ceiling : 1.0f);
}

void CheckUploadedPeakMatchesTheUploadedColour()
{
    Generator random;
    uint32_t mismatches = 0;
    for (uint32_t i = 0; i < kPeakColours; ++i)
    {
        float captured[3];
        const float ceiling = random.Between(1.0f, 40.0f);
        for (float& channel : captured)
            channel = RandomChannel(random, ceiling);
        if (random.OneIn(5))
            captured[1] = captured[0];
        if (random.OneIn(7))
            captured[2] = captured[0] = captured[1];
        const PointLightUpload upload = UploadFor(i);
        float uploaded[3];
        engine::UploadedPointLightColor(captured, upload, uploaded);
        const float peak = std::max(uploaded[0], std::max(uploaded[1], uploaded[2]));
        mismatches += engine::UploadedPointLightPeak(captured, upload) == peak ? 0 : 1;
    }
    Check(mismatches == 0,
          "the peak of an uploaded colour found from the captured peak alone equals the peak of the full uploaded "
          "colour, bit for bit, over random colours, equal channels and every upload setting");
}

void CheckSelectionIsUnchanged()
{
    CheckUploadedPeakMatchesTheUploadedColour();
    uint32_t verdicts[kVerdictCount] = {};
    const uint64_t hash = SelectionHash(verdicts);
    const auto seen = [&](LocalLightSelection verdict) { return verdicts[static_cast<size_t>(verdict)] > 0; };
    Check(seen(LocalLightSelection::Selected) && seen(LocalLightSelection::PooledOnly) &&
              seen(LocalLightSelection::TooFaint) && seen(LocalLightSelection::TooSmall) &&
              seen(LocalLightSelection::OutsideView) && seen(LocalLightSelection::OutsidePool),
          "the seeded population reaches every verdict the selection can give, so its hash covers every branch");
    if (hash != kExpectedSelectionHash)
        std::printf("light selection hash: %llu\n", static_cast<unsigned long long>(hash));
    Check(hash == kExpectedSelectionHash,
          "a seeded population of world and spell lights, with five upload settings and two cameras, selects, ranks "
          "and bounds exactly as it did before the selection was made cheaper");
}
}
