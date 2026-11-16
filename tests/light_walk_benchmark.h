#pragma once

namespace light_walk_benchmark
{
constexpr uint32_t kNodes = 500;
constexpr int kWalks = 300;
constexpr int kColdWalks = 40;
constexpr size_t kCacheFlushBytes = 64u << 20;
constexpr size_t kCacheLine = 64;
constexpr uint32_t kSceneStamp = 1000;
constexpr uint32_t kStaleStamp = kSceneStamp - 10;
constexpr size_t kSceneStampOffset = 0x14;
constexpr uint32_t kBucketStride = 37;
constexpr float kNearPlane = 0.2f;
constexpr float kFarPlane = 1500.0f;
constexpr float kNearestLight = 5.0f;
constexpr float kFarthestLight = 400.0f;
constexpr float kSideShare = 0.4f;
constexpr float kBehindCamera = -300.0f;
constexpr double kNanosecondsPerSecond = 1.0e9;
constexpr double kMicrosecondsPerSecond = 1.0e6;
constexpr uint32_t kMixedHiddenShare = 3;
constexpr uint32_t kMixedOutsideShare = 7;
constexpr uint32_t kMixedShareBase = 10;

enum class NodeKind
{
    Empty,
    Hidden,
    OutsideView,
    InView,
    Mixed
};

struct BenchTable
{
    uintptr_t sceneSlot = 0;
    uintptr_t scene[kSceneBucketsWord + 1] = {};
    uintptr_t buckets[kTableBucketCount] = {};
    std::vector<TablePointLight> lights = std::vector<TablePointLight>(kNodes);
};

struct Lcg
{
    uint32_t state = 12345;

    float Unit()
    {
        state = state * 1664525u + 1013904223u;
        return static_cast<float>(state >> 8) / static_cast<float>(1u << 24);
    }
};

void PlaceInView(TablePointLight& light, Lcg& random)
{
    const float distance = kNearestLight + random.Unit() * (kFarthestLight - kNearestLight);
    light.position[0] = (random.Unit() * 2.0f - 1.0f) * kSideShare * distance;
    light.position[1] = (random.Unit() * 2.0f - 1.0f) * kSideShare * distance;
    light.position[2] = distance;
    light.frameStamp = kSceneStamp;
}

void PlaceHidden(TablePointLight& light, Lcg& random)
{
    PlaceInView(light, random);
    light.frameStamp = kStaleStamp;
}

void PlaceBehindCamera(TablePointLight& light, Lcg& random)
{
    PlaceInView(light, random);
    light.position[2] = kBehindCamera - light.position[2];
}

void PlaceNode(TablePointLight& light, NodeKind kind, uint32_t index, Lcg& random)
{
    light = {};
    NodeKind placed = kind;
    if (kind == NodeKind::Mixed)
    {
        const uint32_t share = index % kMixedShareBase;
        placed = share < kMixedHiddenShare       ? NodeKind::Hidden
                 : share < kMixedOutsideShare    ? NodeKind::OutsideView
                                                 : NodeKind::InView;
    }
    if (placed == NodeKind::Hidden)
        PlaceHidden(light, random);
    else if (placed == NodeKind::OutsideView)
        PlaceBehindCamera(light, random);
    else
        PlaceInView(light, random);
}

void LinkNodes(BenchTable& table, NodeKind kind)
{
    table.sceneSlot = reinterpret_cast<uintptr_t>(table.scene);
    table.scene[kSceneBucketsWord] = reinterpret_cast<uintptr_t>(table.buckets);
    *reinterpret_cast<uint32_t*>(reinterpret_cast<unsigned char*>(table.scene) + kSceneStampOffset) = kSceneStamp;
    std::memset(table.buckets, 0, sizeof(table.buckets));
    uintptr_t* tails[kTableBucketCount];
    for (size_t i = 0; i < kTableBucketCount; ++i)
        tails[i] = &table.buckets[i];
    if (kind == NodeKind::Empty)
        return;
    Lcg random;
    for (uint32_t i = 0; i < kNodes; ++i)
    {
        TablePointLight& light = table.lights[i];
        PlaceNode(light, kind, i, random);
        light.scene = table.sceneSlot;
        const size_t bucket = (static_cast<size_t>(i) * kBucketStride) % kTableBucketCount;
        light.previousLink = reinterpret_cast<uintptr_t>(tails[bucket]);
        *tails[bucket] = reinterpret_cast<uintptr_t>(&light);
        tails[bucket] = &light.next;
    }
}

double SecondsNow()
{
    LARGE_INTEGER ticks;
    LARGE_INTEGER frequency;
    QueryPerformanceCounter(&ticks);
    QueryPerformanceFrequency(&frequency);
    return static_cast<double>(ticks.QuadPart) / static_cast<double>(frequency.QuadPart);
}

void FlushCaches()
{
    static std::vector<unsigned char> filler(kCacheFlushBytes);
    for (size_t i = 0; i < filler.size(); i += kCacheLine)
        filler[i] = static_cast<unsigned char>(filler[i] + 1);
}

double MedianWalkSeconds(BenchTable& table, const LocalLightCamera& camera, LocalLightInputs& last, int walks,
                         bool coldCaches)
{
    std::vector<double> seconds;
    seconds.reserve(walks);
    for (int i = 0; i < walks; ++i)
    {
        LocalLightInputs out;
        if (coldCaches)
            FlushCaches();
        const double begin = SecondsNow();
        engine::CapturePointLightTable(reinterpret_cast<uintptr_t>(&table.sceneSlot), camera, {}, out);
        seconds.push_back(SecondsNow() - begin);
        last = out;
    }
    std::sort(seconds.begin(), seconds.end());
    return coldCaches ? seconds[seconds.size() / 2] : seconds.front();
}

const char* NameOf(NodeKind kind)
{
    switch (kind)
    {
    case NodeKind::Empty:
        return "empty";
    case NodeKind::Hidden:
        return "hidden";
    case NodeKind::OutsideView:
        return "outside view";
    case NodeKind::InView:
        return "in view";
    default:
        return "mixed";
    }
}

bool ClassifiedAsPlaced(NodeKind kind, const LocalLightInputs& walked)
{
    const bool counted = walked.nodesWalked == (kind == NodeKind::Empty ? 0u : kNodes);
    switch (kind)
    {
    case NodeKind::Empty:
        return counted && walked.pointLightCount == 0;
    case NodeKind::Hidden:
        return counted && walked.skippedHidden == kNodes && walked.candidateCount == 0;
    case NodeKind::OutsideView:
        return counted && walked.skippedHidden == 0 && walked.candidateCount == 0;
    case NodeKind::InView:
        return counted && walked.skippedHidden == 0 && walked.candidateCount == kLocalLightCandidatePool;
    default:
        return counted && walked.skippedHidden > 0 && walked.candidateCount == kLocalLightCandidatePool;
    }
}

void MeasureKind(NodeKind kind, const LocalLightCamera& camera, double (&emptySeconds)[2], bool coldCaches)
{
    auto table = std::make_unique<BenchTable>();
    LinkNodes(*table, kind);
    LocalLightInputs walked;
    const double seconds =
        MedianWalkSeconds(*table, camera, walked, coldCaches ? kColdWalks : kWalks, coldCaches);
    if (kind == NodeKind::Empty)
        emptySeconds[coldCaches ? 1 : 0] = seconds;
    const double beyondEmpty = seconds - emptySeconds[coldCaches ? 1 : 0];
    const double perNode = kind == NodeKind::Empty ? 0.0 : beyondEmpty * kNanosecondsPerSecond / kNodes;
    std::printf("light walk benchmark: %-12s %4u nodes, %s caches: %8.1f us per walk, %6.0f ns per node beyond the "
                "empty walk\n",
                NameOf(kind), kind == NodeKind::Empty ? 0u : kNodes, coldCaches ? "cold" : "warm",
                seconds * kMicrosecondsPerSecond, perNode);
    Check(walked.capture == LocalLightCapture::Captured && ClassifiedAsPlaced(kind, walked),
          "the benchmark table's nodes are walked and classified as placed, so the timing measures what it names");
}

void CheckLightWalkBenchmark()
{
    const LocalLightCamera camera = ForwardViewCamera(kNearPlane, kFarPlane);
    double emptySeconds[2] = {};
    for (const NodeKind kind :
         {NodeKind::Empty, NodeKind::Hidden, NodeKind::OutsideView, NodeKind::InView, NodeKind::Mixed})
        MeasureKind(kind, camera, emptySeconds, false);
    for (const NodeKind kind : {NodeKind::Empty, NodeKind::Hidden, NodeKind::InView, NodeKind::Mixed})
        MeasureKind(kind, camera, emptySeconds, true);
}
}
