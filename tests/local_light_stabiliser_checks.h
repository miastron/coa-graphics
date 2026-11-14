#pragma once

namespace local_light_stabiliser_checks
{
constexpr double kStabiliserFrameSeconds = 1.0 / 60.0;
constexpr float kStabiliserNear = 1.0f;
constexpr float kStabiliserFar = 1000.0f;
constexpr int kStabiliserMap = 1;
constexpr int kFadeFrames = static_cast<int>(kLocalLightFadeSeconds / kStabiliserFrameSeconds + 0.5);
constexpr int kHalfSecondFrames = 30;
constexpr int kSpellFadeOutFrames = static_cast<int>(kSpellLightFadeSeconds / kStabiliserFrameSeconds + 0.5) + 1;
constexpr float kPassedLightReachShare = 0.75f;

LocalLightCamera ForwardCamera()
{
    return ForwardViewCamera(kStabiliserNear, kStabiliserFar);
}

LocalLightCamera TurnedCamera(float yaw)
{
    LocalLightCamera camera = ForwardCamera();
    camera.cameraRelativeView[0] = std::cos(yaw);
    camera.cameraRelativeView[2] = std::sin(yaw);
    camera.cameraRelativeView[8] = -std::sin(yaw);
    camera.cameraRelativeView[10] = std::cos(yaw);
    return camera;
}

void SetPeak(LocalPointLight& light, float peak)
{
    light.color[0] = peak;
    light.color[1] = peak * 0.5f;
    light.color[2] = peak * 0.25f;
}

LocalPointLight StabiliserLight(uintptr_t id, float x, float y, float z, float peak)
{
    LocalPointLight light;
    light.position[0] = x;
    light.position[1] = y;
    light.position[2] = z;
    SetPeak(light, peak);
    light.attenuation[0] = 1.0f;
    light.attenuation[2] = 0.01f;
    light.nativeId = id;
    return light;
}

void StepFrame(LocalLightStabiliser& stabiliser, const LocalLightCamera& camera, double seconds,
               LocalLightInputs& inputs, int mapId = kStabiliserMap, uint32_t spellSlots = kDefaultSpellLightSlots)
{
    static uint32_t frame = 0;
    stabiliser.Step(camera, mapId, ++frame, seconds, inputs, spellSlots);
}

const LocalPointLight* UploadedLight(const LocalLightInputs& inputs, uintptr_t id)
{
    for (uint32_t i = 0; i < inputs.pointLightCount; ++i)
        if (inputs.pointLights[i].nativeId == id)
            return &inputs.pointLights[i];
    return nullptr;
}

LocalLightInputs CaptureOf(const std::vector<LocalPointLight>& lights, const LocalLightCamera& camera)
{
    LocalLightInputs inputs;
    for (const LocalPointLight& light : lights)
        engine::SelectLocalPointLight(inputs, light, camera.position, {false, 1.0f});
    return inputs;
}

LocalLightInputs CaptureInView(const std::vector<LocalPointLight>& lights, const LocalLightCamera& camera)
{
    LocalLightInputs inputs;
    for (const LocalPointLight& light : lights)
        engine::SelectLocalPointLightInView(inputs, light, camera, {false, 1.0f});
    return inputs;
}

bool Uploads(const LocalLightInputs& inputs, uintptr_t id, float* weight = nullptr)
{
    for (uint32_t i = 0; i < inputs.pointLightCount; ++i)
        if (inputs.pointLights[i].nativeId == id)
        {
            if (weight)
                *weight = inputs.pointLights[i].uploadedColor[0] / inputs.pointLights[i].color[0];
            return true;
        }
    return false;
}

bool SameUploadedSet(const LocalLightInputs& a, const LocalLightInputs& b)
{
    if (a.pointLightCount != b.pointLightCount)
        return false;
    for (uint32_t i = 0; i < a.pointLightCount; ++i)
        if (!Uploads(b, a.pointLights[i].nativeId))
            return false;
    return true;
}

std::vector<LocalPointLight> NineLightsAhead()
{
    std::vector<LocalPointLight> lights;
    for (uintptr_t i = 1; i <= 9; ++i)
        lights.push_back(StabiliserLight(i, 0.0f, 0.0f, 20.0f + 2.0f * static_cast<float>(i), 1.0f));
    return lights;
}

void CheckBoundaryChurnIsAbsorbed()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = NineLightsAhead();
    LocalLightInputs first = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, 0.0, first);
    bool instantaneousChurns = false;
    bool stabilisedSteady = true;
    LocalLightInputs previousInstant = CaptureOf(lights, camera);
    for (int frame = 1; frame <= 60; ++frame)
    {
        lights[8].color[0] = frame % 2 ? 1.3f : 0.7f;
        lights[7].color[0] = frame % 2 ? 0.7f : 1.3f;
        LocalLightInputs instant = CaptureOf(lights, camera);
        instantaneousChurns = instantaneousChurns || !SameUploadedSet(instant, previousInstant);
        previousInstant = instant;
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, instant);
        stabilisedSteady = stabilisedSteady && SameUploadedSet(instant, first) && instant.pointLightCount == 8;
    }
    Check(instantaneousChurns && stabilisedSteady,
          "two lights trading rank 8 and 9 every frame swap the instantaneous eight-light set but not the "
          "stabilised one");
}

void CheckRemovedLightFadesOut()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = {StabiliserLight(1, 0.0f, 0.0f, 20.0f, 1.0f),
                                           StabiliserLight(2, 5.0f, 0.0f, 30.0f, 1.0f)};
    LocalLightInputs inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    lights.pop_back();
    float weight = 0.0f;
    bool fading = true;
    for (int frame = 1; frame <= 6; ++frame)
    {
        inputs = CaptureOf(lights, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        fading = fading && Uploads(inputs, 2, &weight) && weight > 0.0f && weight < 1.0f &&
                 inputs.pointLights[0].nativeId == 1;
    }
    bool halfwayVisible = false;
    for (int frame = 7; frame <= kFadeFrames + 1; ++frame)
    {
        inputs = CaptureOf(lights, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        if (frame == kHalfSecondFrames)
            halfwayVisible = Uploads(inputs, 2, &weight) && weight > 0.4f;
    }
    Check(fading && halfwayVisible && !Uploads(inputs, 2) && inputs.pointLightCount == 1,
          "a light that leaves the client's table is still uploaded at more than 0.4 strength half a second later "
          "and is gone once the fade time has passed");
}

void CheckLightsFadeInOnceTheSceneRuns()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = {StabiliserLight(1, 0.0f, 0.0f, 20.0f, 1.0f)};
    LocalLightInputs inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    float weight = 0.0f;
    const bool sceneLightAtOnce = Uploads(inputs, 1, &weight) && weight == 1.0f;
    lights.push_back(StabiliserLight(2, 5.0f, 0.0f, 30.0f, 1.0f));
    bool risesGradually = true;
    float previous = 0.0f;
    for (int frame = 1; frame <= kFadeFrames + 2; ++frame)
    {
        inputs = CaptureOf(lights, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        risesGradually = risesGradually && Uploads(inputs, 2, &weight) && weight >= previous &&
                         weight - previous <= 2.0f / kFadeFrames && (frame > 1 || weight == 0.0f);
        previous = weight;
    }
    const bool fadedIn = weight == 1.0f;
    lights.push_back(StabiliserLight(3, -5.0f, 0.0f, 40.0f, 1.0f));
    inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, (kFadeFrames + 3) * kStabiliserFrameSeconds, inputs, kStabiliserMap + 1);
    const bool newMapAtOnce = Uploads(inputs, 3, &weight) && weight == 1.0f;
    Check(sceneLightAtOnce && risesGradually && fadedIn && newMapAtOnce,
          "the lights of the first capture after a reset, at start or on a new map, shine at once, and a light that "
          "appears inside the view later fades in over the fade time without a jump");
}

void CheckRejectedCapturesHoldTheLastSet()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = {StabiliserLight(1, 0.0f, 0.0f, 20.0f, 1.0f),
                                           StabiliserLight(2, 5.0f, 0.0f, 30.0f, 1.0f)};
    LocalLightInputs inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    const LocalLightInputs settled = inputs;
    bool held = true;
    for (int frame = 1; frame <= 3; ++frame)
    {
        LocalLightInputs rejected;
        rejected.capture = LocalLightCapture::TableChanged;
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, rejected);
        held = held && rejected.capture == LocalLightCapture::TableChanged &&
               std::memcmp(rejected.pointLights, settled.pointLights, sizeof(settled.pointLights)) == 0 &&
               rejected.pointLightCount == settled.pointLightCount;
    }
    inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, 4 * kStabiliserFrameSeconds, inputs);
    const bool resumed = SameUploadedSet(inputs, settled) && inputs.pointLights[0].uploadedColor[0] == 1.0f;
    bool released = false;
    for (int frame = 5; frame <= 5 + static_cast<int>(kLocalLightHoldCaptures) + kFadeFrames + 1; ++frame)
    {
        LocalLightInputs rejected;
        rejected.capture = LocalLightCapture::DamagedTable;
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, rejected);
        released = rejected.pointLightCount == 0;
    }
    Check(held && resumed && released && stabiliser.Activity().heldCaptures == 3 + kLocalLightHoldCaptures,
          "a capture that walked nothing because the table changed keeps the last uploaded set unchanged for up "
          "to eight captures, then the lights fade");
}

void CheckReusedNodeAddressIsANewLight()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = {StabiliserLight(1, 0.0f, 0.0f, 20.0f, 1.0f)};
    LocalLightInputs inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    lights[0].position[0] = 10.0f;
    inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, kStabiliserFrameSeconds, inputs);
    bool twoLights = inputs.pointLightCount == 2;
    float oldWeight = 1.0f;
    float newWeight = 0.0f;
    for (uint32_t i = 0; i < inputs.pointLightCount; ++i)
        (inputs.pointLights[i].position[0] == 10.0f ? newWeight : oldWeight) =
            inputs.pointLights[i].uploadedColor[0] / inputs.pointLights[i].color[0];
    Check(twoLights && newWeight == 0.0f && oldWeight < 1.0f && stabiliser.Activity().admissions == 2,
          "the same node address 10 yd away is a new light: it takes a slot at once and fades in while the old one "
          "fades out");
}

void CheckLateCaptureMatchesTheNearestEntry()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = {StabiliserLight(1, 0.0f, 0.0f, 20.0f, 1.0f)};
    LocalLightInputs inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    lights[0].position[0] = 10.0f;
    inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, kStabiliserFrameSeconds, inputs);
    inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, kStabiliserFrameSeconds + 0.3, inputs);
    bool oldStaysBehind = false;
    bool newGoesOn = false;
    for (uint32_t i = 0; i < inputs.pointLightCount; ++i)
    {
        const float weight = inputs.pointLights[i].uploadedColor[0] / inputs.pointLights[i].color[0];
        if (inputs.pointLights[i].position[0] == 0.0f)
            oldStaysBehind = weight > 0.0f && weight < 1.0f;
        else
            newGoesOn = weight > 0.0f && weight < 1.0f;
    }
    Check(inputs.pointLightCount == 2 && oldStaysBehind && newGoesOn && stabiliser.Activity().admissions == 2,
          "a capture 0.3 s late, whose wider identity radius reaches both the faded light and the new one at a "
          "reused node address, continues the nearer one and leaves the other fading where it was");
}

void CheckLightsOutsideTheViewFreeTheirSlot()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = NineLightsAhead();
    lights.pop_back();
    lights.pop_back();
    lights.push_back(StabiliserLight(9, 0.0f, 0.0f, -250.0f, 200.0f));
    LocalLightInputs inputs = CaptureOf(lights, camera);
    const bool behindRanksFirst = inputs.pointLights[0].nativeId == 9 && inputs.pointLightCount == 8;
    StepFrame(stabiliser, camera, 0.0, inputs);
    const bool behindSkipped = !Uploads(inputs, 9) && inputs.pointLightCount == 7;
    lights.back().position[2] = 60.0f;
    inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, kStabiliserFrameSeconds, inputs);
    float weight = 0.0f;
    const bool admittedAtOnce = Uploads(inputs, 9, &weight) && weight == 0.0f && inputs.pointLightCount == 8;
    const LocalPointLight beside = StabiliserLight(10, 300.0f, 0.0f, 0.5f, 1.0f);
    Check(behindRanksFirst && behindSkipped && admittedAtOnce &&
              CaptureInView({lights.back()}, camera).candidateCount == 1 &&
              CaptureInView({beside}, camera).candidateCount == 0,
          "a light whose sphere lies wholly behind or beside the view never takes a slot, and it takes a free slot "
          "the step it enters the view and fades in from there");
}

void CheckLightLeavingTheViewFreesItsSlotAtOnce()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights;
    for (uintptr_t i = 1; i <= 8; ++i)
        lights.push_back(StabiliserLight(i, 0.0f, 0.0f, 50.0f * static_cast<float>(i), 1.0f));
    LocalLightInputs inputs = CaptureInView(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    const bool eightAhead = inputs.pointLightCount == 8 && Uploads(inputs, 1);
    const float reach = engine::PointLightCutoff(lights[1].color, lights[1].attenuation);
    LocalLightCamera moved = camera;
    moved.position[2] = lights[1].position[2] + kPassedLightReachShare * reach;
    lights.push_back(StabiliserLight(9, 0.0f, 0.0f, 270.0f, 1.0f));
    inputs = CaptureInView(lights, moved);
    const bool firstLeftBehind = inputs.candidateCount == 8 && !Uploads(inputs, 1);
    StepFrame(stabiliser, moved, kStabiliserFrameSeconds, inputs);
    float weight = 0.0f;
    const bool swappedAtOnce = !Uploads(inputs, 1) && Uploads(inputs, 9, &weight) && weight == 0.0f &&
                               inputs.pointLightCount == 8;
    lights.erase(lights.begin() + 1);
    inputs = CaptureInView(lights, moved);
    StepFrame(stabiliser, moved, 2.0 * kStabiliserFrameSeconds, inputs);
    const bool removedInViewFades = Uploads(inputs, 2, &weight) && weight > 0.0f && weight < 1.0f &&
                                    inputs.pointLightCount == 8;
    Check(eightAhead && firstLeftBehind && swappedAtOnce && removedInViewFades &&
              stabiliser.Activity().fadeOuts == 0,
          "a slotted light the camera has passed, so its sphere left the view and the capture no longer carries "
          "it, frees its slot the same step for a newcomer that fades in, while a light that leaves the table "
          "inside the view fades out");
}

float StabiliserCutoff(const LocalPointLight& light)
{
    float uploaded[3];
    engine::UploadedPointLightColor(light.color, {false, 1.0f}, uploaded);
    return engine::PointLightCutoff(uploaded, light.attenuation);
}

void CheckLightJitteringAtTheViewEdgeKeepsItsSlot()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights;
    for (uintptr_t i = 1; i <= 7; ++i)
        lights.push_back(StabiliserLight(i, 0.0f, 0.0f, 50.0f * static_cast<float>(i), 1.0f));
    LocalPointLight edge = StabiliserLight(8, 0.0f, 0.0f, 120.0f, 1.0f);
    edge.position[0] = edge.position[2] + (StabiliserCutoff(edge) - 1.0f) * std::sqrt(2.0f);
    lights.push_back(edge);
    lights.push_back(StabiliserLight(9, 0.0f, 0.0f, 500.0f, 1.0f));
    LocalLightInputs inputs = CaptureInView(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    const bool edgeSlotted = inputs.pointLightCount == 8 && Uploads(inputs, 8) && !Uploads(inputs, 9);
    LocalLightCamera jittered = camera;
    jittered.position[0] = -2.0f;
    inputs = CaptureInView(lights, jittered);
    const bool edgeLeft = inputs.candidateCount == 8 && !Uploads(inputs, 8);
    StepFrame(stabiliser, jittered, kStabiliserFrameSeconds, inputs);
    float weight = 0.0f;
    const bool edgeDims = Uploads(inputs, 8, &weight) && weight > 0.0f && weight < 1.0f && !Uploads(inputs, 9) &&
                          inputs.pointLightCount == 8;
    inputs = CaptureInView(lights, camera);
    StepFrame(stabiliser, camera, 2.0 * kStabiliserFrameSeconds, inputs);
    const bool edgeReturns = Uploads(inputs, 8, &weight) && weight >= 0.99f && !Uploads(inputs, 9) &&
                             stabiliser.Activity().admissions == 8 && stabiliser.Activity().fadeOuts == 0;
    LocalLightCamera turned = camera;
    turned.position[0] = -20.0f;
    inputs = CaptureInView(lights, turned);
    StepFrame(stabiliser, turned, 3.0 * kStabiliserFrameSeconds, inputs);
    const bool edgeFreed = !Uploads(inputs, 8) && Uploads(inputs, 9, &weight) && weight == 0.0f &&
                           stabiliser.Activity().fadeOuts == 0;
    Check(edgeSlotted && edgeLeft && edgeDims && edgeReturns && edgeFreed,
          "a slotted light whose sphere jitters just outside the view's edge dims and keeps its slot until it is "
          "back, and only a sphere clearly outside the view frees the slot at once");
}

void CheckLightTurnedBackIntoViewShinesAtOnce()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    LocalPointLight lamp = StabiliserLight(1, 0.0f, 0.0f, 100.0f, 1.0f);
    lamp.attenuation[2] = 1.0f;
    lamp.cutoff = StabiliserCutoff(lamp);
    const std::vector<LocalPointLight> lights = {lamp};
    LocalLightInputs inputs = CaptureInView(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    LocalLightCamera turnedAway = camera;
    turnedAway.position[0] = -200.0f;
    inputs = CaptureInView(lights, turnedAway);
    StepFrame(stabiliser, turnedAway, kStabiliserFrameSeconds, inputs);
    const bool forgotten = inputs.pointLightCount == 0;
    LocalLightCamera edge = camera;
    edge.position[0] = -100.0f - lamp.cutoff * 0.5f * std::sqrt(2.0f);
    inputs = CaptureInView(lights, edge);
    const bool rimInView = inputs.candidateCount == 1;
    StepFrame(stabiliser, edge, 2.0 * kStabiliserFrameSeconds, inputs);
    float weight = 0.0f;
    const bool atOnce = Uploads(inputs, 1, &weight) && weight == 1.0f;
    inputs = CaptureInView(lights, camera);
    StepFrame(stabiliser, camera, 3.0 * kStabiliserFrameSeconds, inputs);
    Check(forgotten && rimInView && atOnce && Uploads(inputs, 1, &weight) && weight == 1.0f,
          "a light whose sphere comes back into the view from the edge, its centre still outside, shines at once "
          "instead of fading in again, so turning the camera away and back does not dim it");
}

void CheckStrongerNewcomerReplacesTheWeakestSlot()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = NineLightsAhead();
    lights.pop_back();
    LocalLightInputs inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    lights.push_back(StabiliserLight(9, 0.0f, 0.0f, 10.0f, 4.0f));
    bool waited = true;
    for (int frame = 1; frame <= 2; ++frame)
    {
        inputs = CaptureOf(lights, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        waited = waited && !Uploads(inputs, 9);
    }
    bool replaced = false;
    for (int frame = 3; frame <= kFadeFrames + 10 && !replaced; ++frame)
    {
        inputs = CaptureOf(lights, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        replaced = Uploads(inputs, 9) && !Uploads(inputs, 8) && inputs.pointLightCount == 8;
    }
    Check(waited && replaced && stabiliser.Activity().evictions == 1,
          "a newcomer far stronger than the weakest slot waits three captures, then takes the slot after the weakest "
          "has faded");
}

void CheckSwapsOverlap()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = NineLightsAhead();
    lights.pop_back();
    LocalLightInputs inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    lights.push_back(StabiliserLight(9, 0.0f, 0.0f, 10.0f, 4.0f));
    lights.push_back(StabiliserLight(10, -3.0f, 0.0f, 12.0f, 4.0f));
    for (int frame = 1; frame <= kFadeFrames + 10; ++frame)
    {
        inputs = CaptureOf(lights, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
    }
    Check(Uploads(inputs, 9) && Uploads(inputs, 10) && !Uploads(inputs, 7) && !Uploads(inputs, 8) &&
              inputs.pointLightCount == 8 && stabiliser.Activity().evictions == 2,
          "two strong newcomers evict the two weakest slots in overlapping fades, so both shine within one fade "
          "time instead of one after the other");
}

void CheckEvictedLightDoesNotRetakeItsSlot()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = NineLightsAhead();
    lights.pop_back();
    LocalLightInputs inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    lights.push_back(StabiliserLight(9, 3.0f, 0.0f, 36.0f, 2.6f));
    int firstStepWithoutWeakest = 0;
    bool challengerTookOver = false;
    bool weakestStayedOut = true;
    for (int frame = 1; frame <= kFadeFrames + 30; ++frame)
    {
        SetPeak(lights.back(), frame <= 10 ? 2.6f : 0.9f);
        inputs = CaptureOf(lights, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        if (!firstStepWithoutWeakest && !Uploads(inputs, 8))
        {
            firstStepWithoutWeakest = frame;
            float weight = 0.0f;
            challengerTookOver = Uploads(inputs, 9, &weight) && weight == 0.0f && inputs.pointLightCount == 8;
        }
        else if (firstStepWithoutWeakest)
            weakestStayedOut = weakestStayedOut && !Uploads(inputs, 8) && Uploads(inputs, 9);
    }
    Check(firstStepWithoutWeakest && challengerTookOver && weakestStayedOut &&
              stabiliser.Activity().evictions == 1 && stabiliser.Activity().admissions == 9,
          "an evicted light that is still captured does not take its slot back after fading, even when the "
          "challenger's priority has dropped below its own by then: the challenger takes the slot and fades in");
}

void CheckAttenuationDriftKeepsOneLight()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = {StabiliserLight(1, 0.0f, 0.0f, 20.0f, 1.0f),
                                           StabiliserLight(2, 5.0f, 0.0f, 30.0f, 1.0f)};
    LocalLightInputs inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    bool single = true;
    for (int frame = 1; frame <= 30; ++frame)
    {
        lights[0].attenuation[2] = std::nextafter(lights[0].attenuation[2], 1.0f);
        inputs = CaptureOf(lights, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        const LocalPointLight* drifting = UploadedLight(inputs, 1);
        single = single && inputs.pointLightCount == 2 && drifting && drifting->uploadedColor[0] == 1.0f &&
                 drifting->attenuation[2] == lights[0].attenuation[2];
    }
    Check(single && stabiliser.Activity().admissions == 2 && stabiliser.Activity().fadeOuts == 0,
          "a light whose attenuation drifts between captures keeps its one slot at full strength and carries the "
          "latest attenuation");
}

void CheckSameFrameStepReplaysTheOutput()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = {StabiliserLight(1, 0.0f, 0.0f, 20.0f, 1.0f),
                                           StabiliserLight(2, 5.0f, 0.0f, 30.0f, 1.0f)};
    LocalLightInputs inputs = CaptureOf(lights, camera);
    stabiliser.Step(camera, kStabiliserMap, 7, 0.0, inputs);
    const LocalLightInputs first = inputs;
    lights.pop_back();
    LocalLightInputs sameFrame = CaptureOf(lights, camera);
    stabiliser.Step(camera, kStabiliserMap, 7, 0.0001, sameFrame);
    LocalLightInputs rejectedSameFrame;
    rejectedSameFrame.capture = LocalLightCapture::TableChanged;
    stabiliser.Step(camera, kStabiliserMap, 7, 0.0002, rejectedSameFrame);
    const bool replayed = std::memcmp(sameFrame.pointLights, first.pointLights, sizeof(first.pointLights)) == 0 &&
                          sameFrame.pointLightCount == 2 && rejectedSameFrame.pointLightCount == 2 &&
                          stabiliser.Activity().heldCaptures == 0;
    inputs = CaptureOf(lights, camera);
    stabiliser.Step(camera, kStabiliserMap, 8, kStabiliserFrameSeconds, inputs);
    float weight = 1.0f;
    Check(replayed && Uploads(inputs, 2, &weight) && weight < 1.0f,
          "a second step in the same frame replays the stabilised set without counting a capture, and the next "
          "frame goes on from it");
}

void CheckNoSwapWhileASlotFadesOut()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = NineLightsAhead();
    lights.pop_back();
    LocalLightInputs inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    lights.erase(lights.begin() + 2);
    lights.push_back(StabiliserLight(9, 3.0f, 0.0f, 36.0f, 2.6f));
    bool weakestSteady = true;
    int newcomerAdmitted = 0;
    for (int frame = 1; frame <= kFadeFrames + 10; ++frame)
    {
        inputs = CaptureOf(lights, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        float weight = 0.0f;
        weakestSteady = weakestSteady && Uploads(inputs, 8, &weight) && weight == 1.0f;
        if (!newcomerAdmitted && Uploads(inputs, 9) && !Uploads(inputs, 3))
            newcomerAdmitted = frame;
    }
    Check(weakestSteady && newcomerAdmitted && stabiliser.Activity().evictions == 0 &&
              stabiliser.Activity().admissions == 9,
          "a strong newcomer that appears while another light fades out of its slot waits for that slot instead of "
          "evicting the weakest steady light");
}

void CheckEvictionWithoutHeirRampsBack()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = NineLightsAhead();
    lights.pop_back();
    LocalLightInputs inputs = CaptureOf(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    lights.push_back(StabiliserLight(9, 0.0f, 0.0f, 10.0f, 4.0f));
    bool weakestKeptShining = true;
    float weight = 0.0f;
    for (int frame = 1; frame <= 2 * kFadeFrames; ++frame)
    {
        if (frame == 10)
            lights.pop_back();
        inputs = CaptureOf(lights, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        weakestKeptShining = weakestKeptShining && Uploads(inputs, 8, &weight) && weight > 0.9f;
    }
    Check(weakestKeptShining && weight == 1.0f && stabiliser.Activity().evictions == 1 &&
              stabiliser.Activity().admissions == 8 && stabiliser.Activity().fadeOuts == 0,
          "an evicted light whose challenger leaves the client's table before taking the slot ramps back to full "
          "strength instead of fading out and in again");
}

void CheckEvictionWhoseHeirTookAnotherSlotRampsBack()
{
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lights = {StabiliserLight(1, -300.0f, 0.0f, 300.0f, 8.0f)};
    lights[0].attenuation[2] = 0.0001f;
    for (uintptr_t i = 2; i <= 8; ++i)
        lights.push_back(StabiliserLight(i, 0.0f, 0.0f, 20.0f + 2.0f * static_cast<float>(i), 0.3f));
    LocalLightCamera camera = ForwardCamera();
    LocalLightInputs inputs = CaptureInView(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    const bool eightSlotted = inputs.pointLightCount == 8 && Uploads(inputs, 1);
    lights.push_back(StabiliserLight(9, 0.0f, 0.0f, 10.0f, 4.0f));
    bool weakestKeptShining = true;
    float weight = 0.0f;
    for (int frame = 1; frame <= 2 * kFadeFrames; ++frame)
    {
        if (frame == 10)
            camera = TurnedCamera(1.4f);
        inputs = CaptureInView(lights, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        weakestKeptShining = weakestKeptShining && Uploads(inputs, 8, &weight) && weight > 0.9f;
    }
    Check(eightSlotted && weakestKeptShining && weight == 1.0f && !Uploads(inputs, 1) && Uploads(inputs, 9) &&
              stabiliser.Activity().evictions == 1 && stabiliser.Activity().admissions == 9 &&
              stabiliser.Activity().fadeOuts == 0,
          "an evicted light whose challenger takes the slot of a light the camera turned away from ramps back to "
          "full strength instead of fading out and in again");
}

void CheckChallengerMissingSomeCapturesTakesTheSlot()
{
    constexpr int kMissedCaptureEvery = 7;
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lamps = NineLightsAhead();
    lamps.pop_back();
    LocalLightInputs inputs = CaptureOf(lamps, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    std::vector<LocalPointLight> withChallenger = lamps;
    withChallenger.push_back(StabiliserLight(9, 0.0f, 0.0f, 10.0f, 4.0f));
    int tookTheSlot = 0;
    int fullStrength = 0;
    for (int frame = 1; frame <= 3 * kFadeFrames && !fullStrength; ++frame)
    {
        inputs = CaptureOf(frame % kMissedCaptureEvery ? withChallenger : lamps, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        float weight = 0.0f;
        if (!tookTheSlot && Uploads(inputs, 9) && !Uploads(inputs, 8) && inputs.pointLightCount == 8)
            tookTheSlot = frame;
        if (Uploads(inputs, 9, &weight) && weight == 1.0f)
            fullStrength = frame;
    }
    Check(tookTheSlot && tookTheSlot <= kFadeFrames + 10 && fullStrength && stabiliser.Activity().evictions <= 2,
          "a strong challenger missing from every seventh capture takes the weakest slot once it has faded and then "
          "shines at full strength, instead of its eviction being called off at each miss");
}

void CheckMovingLightKeepsItsEntry()
{
    constexpr double kCaptureSeconds = 0.1;
    constexpr float kMissileYardsPerSecond = 28.0f;
    constexpr int kCaptures = 15;
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    LocalLightInputs inputs;
    StepFrame(stabiliser, camera, 0.0, inputs);
    LocalPointLight missile = StabiliserLight(1, 0.0f, 0.0f, 10.0f, 1.0f);
    bool followed = true;
    float previous = 0.0f;
    float weight = 0.0f;
    for (int capture = 1; capture <= kCaptures; ++capture)
    {
        const double seconds = capture * kCaptureSeconds;
        missile.position[2] = 10.0f + kMissileYardsPerSecond * static_cast<float>(seconds);
        inputs = CaptureOf({missile}, camera);
        StepFrame(stabiliser, camera, seconds, inputs);
        const LocalPointLight* uploaded = UploadedLight(inputs, 1);
        followed = followed && inputs.pointLightCount == 1 && uploaded &&
                   uploaded->position[2] == missile.position[2] && Uploads(inputs, 1, &weight) && weight >= previous;
        previous = weight;
    }
    Check(followed && weight == 1.0f && stabiliser.Activity().admissions == 1 &&
              stabiliser.Activity().fadeOuts == 0,
          "a light moving 28 yd/s and captured every 0.1 s stays one light: it fades in where it is and shines at "
          "full strength once the fade time has passed");
}

void CheckMovingLightKeepsItsEntryAcrossHeldCaptures()
{
    constexpr float kMissileYardsPerSecond = 28.0f;
    constexpr int kFirstHeldFrame = 30;
    constexpr int kLastHeldFrame = kFirstHeldFrame + static_cast<int>(kLocalLightHoldCaptures) - 1;
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    LocalPointLight missile = StabiliserLight(1, 0.0f, 0.0f, 10.0f, 1.0f);
    LocalLightInputs inputs = CaptureOf({missile}, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    bool followed = true;
    for (int frame = 1; frame <= kLastHeldFrame + kHalfSecondFrames; ++frame)
    {
        const double seconds = frame * kStabiliserFrameSeconds;
        missile.position[2] = 10.0f + kMissileYardsPerSecond * static_cast<float>(seconds);
        const bool held = frame >= kFirstHeldFrame && frame <= kLastHeldFrame;
        inputs = held ? LocalLightInputs{} : CaptureOf({missile}, camera);
        if (held)
            inputs.capture = LocalLightCapture::DamagedTable;
        StepFrame(stabiliser, camera, seconds, inputs);
        float weight = 0.0f;
        const LocalPointLight* uploaded = UploadedLight(inputs, 1);
        followed = followed && inputs.pointLightCount == 1 && uploaded && Uploads(inputs, 1, &weight) &&
                   weight == 1.0f && (held || uploaded->position[2] == missile.position[2]);
    }
    Check(followed && stabiliser.Activity().heldCaptures == kLocalLightHoldCaptures &&
              stabiliser.Activity().admissions == 1 && stabiliser.Activity().fadeOuts == 0,
          "a light moving 28 yd/s at 60 fps stays one light at full strength across eight held captures that walked "
          "nothing, as the identity radius grows with the time since the last capture that was matched");
}

void CheckChallengerMissingEveryFourthCaptureKeepsTheSlotLit()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lamps = NineLightsAhead();
    lamps.pop_back();
    LocalLightInputs inputs = CaptureOf(lamps, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    std::vector<LocalPointLight> withChallenger = lamps;
    withChallenger.push_back(StabiliserLight(9, 0.0f, 0.0f, 10.0f, 4.0f));
    bool lit = true;
    for (int frame = 1; frame <= 6 * kFadeFrames; ++frame)
    {
        inputs = CaptureOf(frame % 4 ? withChallenger : lamps, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        float weight = 0.0f;
        if (frame > 4 * kFadeFrames)
            lit = lit && Uploads(inputs, 9, &weight) && weight >= 0.5f;
    }
    Check(lit, "a strong challenger missing from every fourth capture shines once it has taken the slot, and a slot "
               "that faded to nothing is not handed back at the first missed capture");
}

constexpr float kOwnersSpellUploaded[3] = {0.2177f, 0.1292f, 0.429f};
constexpr float kOwnersSpellAttenuation[3] = {1.0f, 0.0f, 0.1575f};
constexpr float kOwnersSpellDistance = 14.7f;
constexpr float kOwnersLampUploaded[3] = {1.5f, 0.4026f, 0.04349f};
constexpr float kOwnersLampAttenuation[3] = {0.0f, 0.7f, 0.03f};
constexpr float kOwnersLampsNearest = 15.0f;
constexpr float kOwnersLampsFarthest = 60.0f;
constexpr float kOwnersLampsDriftYardsPerSecond = 3.0f;
constexpr float kOwnersSlottedLampsFarthest = 50.0f;
constexpr float kOwnersLampsSideShare = 0.5f;
constexpr int kOwnersLampSideColumns = 5;
constexpr int kOwnersSettlingFrames = 60;
constexpr double kOwnersSpellWaitSeconds = 3.0;
constexpr double kOwnersFrameSeconds = 1.0 / 30.0;
constexpr double kOwnersWalkSeconds = 5.0;
constexpr uintptr_t kOwnersSpellId = 100;
constexpr uint32_t kOwnersFirstLamps = kMaxLampLights - 1;
constexpr uint32_t kOwnersLamps = kLocalLightCandidatePool;

LocalPointLight OwnersSpell()
{
    LocalPointLight spell;
    spell.position[2] = kOwnersSpellDistance;
    std::memcpy(spell.color, kOwnersSpellUploaded, sizeof(spell.color));
    std::memcpy(spell.attenuation, kOwnersSpellAttenuation, sizeof(spell.attenuation));
    spell.nativeId = kOwnersSpellId;
    spell.source = LocalLightSource::Spell;
    return spell;
}

LocalPointLight OwnersLamp(uintptr_t id, float depth)
{
    LocalPointLight lamp;
    const int column = static_cast<int>(id % kOwnersLampSideColumns) - kOwnersLampSideColumns / 2;
    lamp.position[0] = kOwnersLampsSideShare * depth * static_cast<float>(column) / (kOwnersLampSideColumns / 2);
    lamp.position[2] = depth;
    std::memcpy(lamp.color, kOwnersLampUploaded, sizeof(lamp.color));
    std::memcpy(lamp.attenuation, kOwnersLampAttenuation, sizeof(lamp.attenuation));
    lamp.nativeId = id;
    return lamp;
}

std::vector<LocalPointLight> OwnersLamps(uint32_t count, float farthest, float drift)
{
    std::vector<LocalPointLight> lamps;
    for (uint32_t i = 0; i < count; ++i)
    {
        const float depth = kOwnersLampsNearest + (farthest - kOwnersLampsNearest) * static_cast<float>(i) /
                                                      static_cast<float>(count - 1);
        lamps.push_back(OwnersLamp(i + 1, std::max(depth - drift, kOwnersLampsNearest)));
    }
    return lamps;
}

bool SameLight(const LocalPointLight& a, const LocalPointLight& b)
{
    return a.nativeId == b.nativeId && a.source == b.source && a.cutoff == b.cutoff &&
           std::memcmp(a.position, b.position, sizeof(a.position)) == 0 &&
           std::memcmp(a.color, b.color, sizeof(a.color)) == 0 &&
           std::memcmp(a.attenuation, b.attenuation, sizeof(a.attenuation)) == 0 &&
           std::memcmp(a.uploadedColor, b.uploadedColor, sizeof(a.uploadedColor)) == 0;
}

bool SameLamps(const LocalLightInputs& a, const LocalLightInputs& b)
{
    const uint32_t lamps = engine::LampLightCount(a);
    if (lamps != engine::LampLightCount(b))
        return false;
    for (uint32_t i = 0; i < lamps; ++i)
        if (!SameLight(a.pointLights[i], b.pointLights[i]))
            return false;
    return true;
}

bool LampsAtFullStrength(const LocalLightInputs& inputs, const std::vector<LocalPointLight>& lamps)
{
    return std::all_of(lamps.begin(), lamps.end(), [&](const LocalPointLight& lamp) {
        float weight = 0.0f;
        return Uploads(inputs, lamp.nativeId, &weight) && weight == 1.0f;
    });
}

void CheckWeakSpellKeepsItsSlotAmongNearerLamps()
{
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser withSpell;
    LocalLightStabiliser lampsOnly;
    std::vector<LocalPointLight> lamps = OwnersLamps(kOwnersFirstLamps, kOwnersSlottedLampsFarthest, 0.0f);
    std::vector<LocalPointLight> lights = lamps;
    lights.push_back(OwnersSpell());
    LocalLightInputs inputs = CaptureInView(lights, camera);
    LocalLightInputs reference = CaptureInView(lamps, camera);
    StepFrame(withSpell, camera, 0.0, inputs);
    StepFrame(lampsOnly, camera, 0.0, reference);
    float weight = 0.0f;
    const bool slottedAtStart =
        Uploads(inputs, kOwnersSpellId, &weight) && weight == 1.0f && SameLamps(inputs, reference);
    const int frames = static_cast<int>(kOwnersWalkSeconds / kOwnersFrameSeconds + 0.5);
    int framesKept = 0;
    int framesPooled = 0;
    int firstLostFrame = 0;
    for (int frame = 1; frame <= frames; ++frame)
    {
        const double seconds = frame * kOwnersFrameSeconds;
        lamps = OwnersLamps(kOwnersLamps, kOwnersLampsFarthest,
                            kOwnersLampsDriftYardsPerSecond * static_cast<float>(seconds));
        lights = lamps;
        lights.push_back(OwnersSpell());
        inputs = CaptureInView(lights, camera);
        reference = CaptureInView(lamps, camera);
        for (uint32_t i = 0; i < inputs.spellCandidateCount; ++i)
            framesPooled += inputs.spellCandidates[i].nativeId == kOwnersSpellId ? 1 : 0;
        StepFrame(withSpell, camera, seconds, inputs);
        StepFrame(lampsOnly, camera, seconds, reference);
        if (Uploads(inputs, kOwnersSpellId, &weight) && weight == 1.0f &&
            inputs.pointLightCount == reference.pointLightCount + 1 && reference.pointLightCount == kMaxLampLights &&
            SameLamps(inputs, reference))
            ++framesKept;
        else if (!firstLostFrame)
            firstLostFrame = frame;
    }
    std::printf("     owner's spell among %u lamps drifting closer: kept full strength beside the lamp-only lamps %d "
                "of %d frames (first lost at frame %d), in the spell candidate pool %d frames\n",
                kOwnersLamps, framesKept, frames, firstLostFrame, framesPooled);
    Check(slottedAtStart && framesKept == frames && framesPooled == frames,
          "the owner's faint spell light 14.7 yd away keeps its slot at full strength every frame for 5 s at 30 fps "
          "while 24 brighter lamps drift closer, never falls out of the spell candidate pool, and the eight lamps "
          "uploaded beside it are the lamps of the run without it, light for light and weight for weight");
}

double SecondsUntilOwnersSpellShines(double frameSeconds, bool& lampsSteady)
{
    constexpr float kHalfStrength = 0.5f;
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    const std::vector<LocalPointLight> lamps = OwnersLamps(kMaxLampLights, kOwnersSlottedLampsFarthest, 0.0f);
    std::vector<LocalPointLight> lights = lamps;
    LocalLightInputs inputs = CaptureInView(lights, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    for (int frame = 1; frame <= kOwnersSettlingFrames; ++frame)
    {
        inputs = CaptureInView(lights, camera);
        StepFrame(stabiliser, camera, frame * frameSeconds, inputs);
    }
    lights.push_back(OwnersSpell());
    const int firstFrame = kOwnersSettlingFrames + 1;
    const int lastFrame = firstFrame + static_cast<int>(kOwnersSpellWaitSeconds / frameSeconds);
    lampsSteady = true;
    for (int frame = firstFrame; frame <= lastFrame; ++frame)
    {
        inputs = CaptureInView(lights, camera);
        StepFrame(stabiliser, camera, frame * frameSeconds, inputs);
        lampsSteady = lampsSteady && inputs.pointLightCount == kMaxLampLights + 1 && LampsAtFullStrength(inputs, lamps);
        const LocalPointLight* shown = UploadedLight(inputs, kOwnersSpellId);
        if (shown && shown->uploadedColor[2] >= kHalfStrength * kOwnersSpellUploaded[2])
            return (frame - firstFrame) * frameSeconds;
    }
    return kOwnersSpellWaitSeconds;
}

void CheckWeakSpellShinesQuicklyFromFullSlots()
{
    constexpr double kSpellHalfStrengthLimitSeconds = 0.1;
    bool steadyAt30 = false;
    bool steadyAt60 = false;
    const double at30 = SecondsUntilOwnersSpellShines(1.0 / 30.0, steadyAt30);
    const double at60 = SecondsUntilOwnersSpellShines(1.0 / 60.0, steadyAt60);
    std::printf("     owner's spell over eight nearer lamps: half strength %.3f s after its first capture at 30 fps, "
                "%.3f s at 60 fps\n",
                at30, at60);
    Check(at30 <= kSpellHalfStrengthLimitSeconds && at60 <= kSpellHalfStrengthLimitSeconds && steadyAt30 &&
              steadyAt60,
          "the owner's faint spell light appearing while eight brighter lamps hold every lamp slot reaches half its "
          "strength within 100 ms of its first capture at 30 and at 60 fps, uploaded as a ninth light while all "
          "eight lamps stay at full strength every frame");
}

LocalPointLight SpellAhead(uintptr_t id, float x, float depth, float peak)
{
    LocalPointLight spell = StabiliserLight(id, x, 0.0f, depth, peak);
    spell.source = LocalLightSource::Spell;
    return spell;
}

void CheckSpellsNeverDisplaceALamp()
{
    constexpr uintptr_t kFirstSpellId = 100;
    constexpr uint32_t kSpells = 2 * kMaxSpellLights;
    constexpr float kStrongSpellPeak = 4.0f;
    const LocalLightCamera camera = ForwardCamera();
    LocalLightStabiliser stabiliser;
    std::vector<LocalPointLight> lamps = NineLightsAhead();
    lamps.pop_back();
    LocalLightInputs inputs = CaptureOf(lamps, camera);
    StepFrame(stabiliser, camera, 0.0, inputs);
    std::vector<LocalPointLight> withSpells = lamps;
    for (uint32_t i = 0; i < kSpells; ++i)
        withSpells.push_back(SpellAhead(kFirstSpellId + i, 0.0f, 5.0f + static_cast<float>(i), kStrongSpellPeak));
    bool lampsStay = true;
    bool spellsCapped = true;
    bool spellsGone = true;
    int frame = 1;
    for (; frame <= 2 * kFadeFrames; ++frame)
    {
        inputs = CaptureOf(withSpells, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        lampsStay = lampsStay && LampsAtFullStrength(inputs, lamps) && engine::LampLightCount(inputs) == kMaxLampLights;
        spellsCapped = spellsCapped && inputs.spellLightCount == kDefaultSpellLightSlots &&
                       inputs.pointLightCount == kMaxLampLights + kDefaultSpellLightSlots;
    }
    const int spellsGoneFrame = frame + kSpellFadeOutFrames;
    for (const int last = frame + kHalfSecondFrames; frame <= last; ++frame)
    {
        inputs = CaptureOf(lamps, camera);
        StepFrame(stabiliser, camera, frame * kStabiliserFrameSeconds, inputs);
        lampsStay = lampsStay && LampsAtFullStrength(inputs, lamps) && engine::LampLightCount(inputs) == kMaxLampLights;
        spellsGone = spellsGone && inputs.spellLightCount <= kDefaultSpellLightSlots &&
                     (frame < spellsGoneFrame || inputs.pointLightCount == kMaxLampLights);
    }
    Check(lampsStay && spellsCapped && spellsGone && stabiliser.Activity().evictions == 0,
          "sixteen spell lights, each four times brighter and nearer than any lamp, leave the eight lamps at full "
          "strength in every frame, take only the four default spell slots after them, and go without a trace "
          "0.15 s and a frame after they leave");
}

constexpr uint32_t kGoldshireSpecks = 80;
constexpr uintptr_t kFirstSpeckId = 1000;
constexpr int kSpeckLifeCaptures = 4;
constexpr int kSpeckSpacingCaptures = 1;
constexpr float kSmallestSpeckReach = 0.2f;
constexpr float kLargestSpeckReach = 3.0f;
constexpr float kSpeckRingYards = 3.0f;

LocalPointLight Speck(uint32_t index, const float character[3])
{
    const float share = static_cast<float>(index % 15) / 14.0f;
    const float reach = kSmallestSpeckReach + (kLargestSpeckReach - kSmallestSpeckReach) * share;
    const float angle = static_cast<float>(index) * 2.39996f;
    LocalPointLight speck = SpellAhead(kFirstSpeckId + index, character[0] + kSpeckRingYards * std::cos(angle),
                                       character[2] + kSpeckRingYards * std::sin(angle), 1.0f);
    speck.position[1] = character[1];
    speck.attenuation[2] = (1.0f / kLocalPointLightContributionCutoff - 1.0f) / (reach * reach);
    return speck;
}

bool SpeckAlive(uint32_t index, int frame)
{
    const int born = static_cast<int>(index) * kSpeckSpacingCaptures;
    return frame >= born && frame < born + kSpeckLifeCaptures;
}

void CheckGoldshireSpecksLeaveTheLampsAlone()
{
    LocalLightCamera camera = ForwardCamera();
    camera.focus[2] = kOwnersSpellDistance - kCharacterLightHeight;
    float character[3];
    engine::CharacterLightPoint(camera.focus, character);
    LocalLightStabiliser withSpells;
    LocalLightStabiliser capped(false);
    LocalLightStabiliser lampsOnly;
    const int frames = static_cast<int>(kOwnersWalkSeconds / kOwnersFrameSeconds + 0.5);
    int sameFrames = 0;
    int shieldFrames = 0;
    uint32_t mostSpells = 0;
    uint32_t mostCappedSpells = 0;
    uint32_t uploadedSpells = 0;
    uint32_t uploadedCappedSpells = 0;
    uint32_t smallest = 0;
    for (int frame = 0; frame <= frames; ++frame)
    {
        const double seconds = frame * kOwnersFrameSeconds;
        const std::vector<LocalPointLight> lamps = OwnersLamps(
            kOwnersLamps, kOwnersLampsFarthest, kOwnersLampsDriftYardsPerSecond * static_cast<float>(seconds));
        std::vector<LocalPointLight> lights = lamps;
        lights.push_back(OwnersSpell());
        for (uint32_t i = 0; i < kGoldshireSpecks; ++i)
            if (SpeckAlive(i, frame))
                lights.push_back(Speck(i, character));
        LocalLightInputs inputs = CaptureInView(lights, camera);
        LocalLightInputs cappedInputs = inputs;
        LocalLightInputs reference = CaptureInView(lamps, camera);
        smallest = std::max(smallest, inputs.skippedSmallSpells);
        StepFrame(withSpells, camera, seconds, inputs);
        StepFrame(capped, camera, seconds, cappedInputs);
        StepFrame(lampsOnly, camera, seconds, reference);
        sameFrames += SameLamps(inputs, reference) && SameLamps(cappedInputs, reference) ? 1 : 0;
        shieldFrames += Uploads(inputs, kOwnersSpellId) && Uploads(cappedInputs, kOwnersSpellId) ? 1 : 0;
        mostSpells = std::max(mostSpells, inputs.spellLightCount);
        mostCappedSpells = std::max(mostCappedSpells, cappedInputs.spellLightCount);
        uploadedSpells += inputs.spellLightCount;
        uploadedCappedSpells += cappedInputs.spellLightCount;
    }
    std::printf("     Goldshire-shaped walk: lamps equal to the lamp-only run in %d of %d frames, shield uploaded in "
                "%d, spells uploaded at most %u and %.2f on average (%u and %.2f with a hard cap), %u spell "
                "seatings and %u replacements, up to %u specks too small in one capture\n",
                sameFrames, frames + 1, shieldFrames, mostSpells, static_cast<double>(uploadedSpells) / (frames + 1),
                mostCappedSpells, static_cast<double>(uploadedCappedSpells) / (frames + 1),
                withSpells.SpellActivity().admissions, withSpells.SpellActivity().evictions, smallest);
    Check(sameFrames == frames + 1 && shieldFrames == frames + 1 && mostSpells <= kMaxSpellLights &&
              mostCappedSpells <= kDefaultSpellLightSlots && smallest > 0 &&
              withSpells.Activity().evictions == lampsOnly.Activity().evictions &&
              withSpells.Activity().admissions == lampsOnly.Activity().admissions &&
              capped.Activity().evictions == lampsOnly.Activity().evictions &&
              capped.Activity().admissions == lampsOnly.Activity().admissions,
          "24 drifting lamps with a shield on the character and 80 short-lived specks of 0.2 to 3 yd around it "
          "upload exactly the lamps of the run without any spell in every frame, with the same admissions and "
          "evictions, while the shield on the character keeps a spell slot; at most the eight spell lights are "
          "uploaded while replaced specks fade, and at most the four default ones with a hard cap");
}

void CheckLocalLightStabiliser()
{
    CheckSpellsNeverDisplaceALamp();
    CheckGoldshireSpecksLeaveTheLampsAlone();
    CheckWeakSpellKeepsItsSlotAmongNearerLamps();
    CheckWeakSpellShinesQuicklyFromFullSlots();
    CheckBoundaryChurnIsAbsorbed();
    CheckRemovedLightFadesOut();
    CheckLightsFadeInOnceTheSceneRuns();
    CheckRejectedCapturesHoldTheLastSet();
    CheckReusedNodeAddressIsANewLight();
    CheckLateCaptureMatchesTheNearestEntry();
    CheckLightsOutsideTheViewFreeTheirSlot();
    CheckLightLeavingTheViewFreesItsSlotAtOnce();
    CheckLightJitteringAtTheViewEdgeKeepsItsSlot();
    CheckLightTurnedBackIntoViewShinesAtOnce();
    CheckStrongerNewcomerReplacesTheWeakestSlot();
    CheckSwapsOverlap();
    CheckEvictedLightDoesNotRetakeItsSlot();
    CheckAttenuationDriftKeepsOneLight();
    CheckSameFrameStepReplaysTheOutput();
    CheckNoSwapWhileASlotFadesOut();
    CheckEvictionWithoutHeirRampsBack();
    CheckEvictionWhoseHeirTookAnotherSlotRampsBack();
    CheckChallengerMissingSomeCapturesTakesTheSlot();
    CheckChallengerMissingEveryFourthCaptureKeepsTheSlotLit();
    CheckMovingLightKeepsItsEntry();
    CheckMovingLightKeepsItsEntryAcrossHeldCaptures();
}
}
