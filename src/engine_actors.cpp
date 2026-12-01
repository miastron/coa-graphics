#include "engine_actors.h"

#include "client_memory.h"
#include "cpu_timing.h"
#include "log.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <iterator>

namespace
{
constexpr uintptr_t kClientImageBase = 0x00400000;
constexpr uint32_t kClientTimestamp = 0x4C2452FE;
constexpr uintptr_t kClientConnection = 0x00C79CE0;
constexpr uintptr_t kConnectionObjectManager = 0x2ED0;
constexpr uintptr_t kObjectManagerSize = 0xD8;
constexpr uintptr_t kManagerVisibleLinkOffset = 0xA4;
constexpr uintptr_t kManagerVisibleHead = 0xA8;
constexpr uintptr_t kManagerVisibleFirst = 0xAC;
constexpr uint32_t kVisibleListLinkOffset = 0x38;
constexpr uintptr_t kListEndMarker = 1;
constexpr uint32_t kMaxVisibleObjects = 4096;
constexpr uintptr_t kObjectDescriptors = 0x08;
constexpr uintptr_t kObjectGuid = 0x30;
constexpr uintptr_t kObjectPreviousLink = kVisibleListLinkOffset;
constexpr uintptr_t kObjectNext = kVisibleListLinkOffset + sizeof(uintptr_t);
constexpr uintptr_t kObjectWorldEntity = 0xB8;
constexpr uintptr_t kDescriptorTypeMask = 0x08;
constexpr uint32_t kUnitTypeBit = 0x8;
constexpr uintptr_t kUnitMovement = 0xD8;
constexpr uintptr_t kUnitMovementBlock = 0x788;
constexpr uintptr_t kUnitTransportGuid = 0x790;
constexpr uintptr_t kUnitPosition = 0x798;
constexpr uintptr_t kUnitFacing = 0x7A8;
constexpr uintptr_t kUnitMovementFlags = 0x7CC;
constexpr uintptr_t kUnitCollisionRadius = 0x850;
constexpr uintptr_t kUnitCollisionHeight = 0x854;
constexpr uintptr_t kUnitFields = 0xD0;
constexpr uintptr_t kUnitFieldShapeshiftForm = 0x1D3;
constexpr uintptr_t kUnitCreatureCache = 0x964;
constexpr uintptr_t kCreatureCacheType = 0x10;
constexpr uintptr_t kCreatureCacheFamily = 0x14;
constexpr uintptr_t kUnitShapeshiftSuppressed = 0x9F4;
constexpr uintptr_t kShapeshiftFormMaxId = 0x00AD4A00;
constexpr uintptr_t kShapeshiftFormMinId = 0x00AD4A04;
constexpr uintptr_t kShapeshiftFormRecords = 0x00AD4A14;
constexpr uintptr_t kShapeshiftFormCreatureType = 0x10;
constexpr uintptr_t kUnitMountState = 0x9C0;
constexpr uintptr_t kUnitClientFlags = 0xA30;
constexpr uint32_t kUnitSuppressedMountFlag = 0x10000000;
constexpr uintptr_t kUnitSize = kUnitCollisionHeight + sizeof(float);
constexpr uint32_t kSwimmingMovementFlag = 0x200000;
constexpr uintptr_t kEntityWorldPosition = 0x6C;
constexpr uintptr_t kEntityLiquidFlags = 0x7C;
constexpr uintptr_t kEntityLiquidSurface = 0x80;
constexpr uintptr_t kEntitySize = 0xC0;
constexpr uint32_t kEntityLiquidFound = 0x20;
constexpr uint32_t kEntitySurfaceCrossesBody = 0x100;
constexpr float kMaxWorldCoordinate = 100000.0f;
constexpr float kMaxCollisionRadius = 50.0f;
constexpr float kMaxCollisionHeight = 100.0f;
constexpr float kMinClientRippleDepthLimit = 1.0f;
constexpr float kClientRippleDepthLimitPerHeight = 2.0f;
constexpr size_t kMaxGuardBytes = 20;
constexpr uintptr_t kDayNightPlayerPosition = 0x00D38B0C;

struct GuardBytes
{
    const char* name;
    uintptr_t address;
    size_t size;
    unsigned char bytes[kMaxGuardBytes];
};

const GuardBytes kWaterContactLayout[] = {
    {"object manager store", 0x004D77A9, 12, {0x8B, 0x0D, 0xE0, 0x9C, 0xC7, 0x00, 0x89, 0x81, 0xD0, 0x2E, 0x00, 0x00}},
    {"visible list first object", 0x004D4B44, 14,
     {0x8B, 0x86, 0x08, 0x00, 0x00, 0x00, 0x05, 0xA8, 0x00, 0x00, 0x00, 0x8B, 0x40, 0x04}},
    {"visible list next object", 0x004D4B80, 18,
     {0x8B, 0x86, 0x08, 0x00, 0x00, 0x00, 0x05, 0xA4, 0x00, 0x00, 0x00, 0x8B, 0x00, 0x03, 0xC3, 0x8B, 0x58, 0x04}},
    {"visible list link offset", 0x004D6193, 5, {0xBA, 0x38, 0x00, 0x00, 0x00}},
    {"visible list link offset store", 0x004D6233, 6, {0x89, 0x96, 0xA4, 0x00, 0x00, 0x00}},
    {"object guid", 0x004D4B6D, 6, {0x8B, 0x4B, 0x34, 0x8B, 0x43, 0x30}},
    {"object type mask", 0x004D4DF1, 9, {0x8B, 0x48, 0x08, 0x8B, 0x55, 0x10, 0x85, 0x51, 0x08}},
    {"unit movement block", 0x0073F67A, 12, {0x8D, 0x86, 0x88, 0x07, 0x00, 0x00, 0x89, 0x86, 0xD8, 0x00, 0x00, 0x00}},
    {"unit position", 0x006E6F13, 9, {0x8B, 0x89, 0xD8, 0x00, 0x00, 0x00, 0x8B, 0x51, 0x10}},
    {"unit transport guid", 0x006E6F70, 12, {0x8B, 0x81, 0x90, 0x07, 0x00, 0x00, 0x8B, 0x91, 0x94, 0x07, 0x00, 0x00}},
    {"unit swimming flag", 0x00730DA2, 8, {0x8B, 0x40, 0x44, 0xA9, 0x00, 0x00, 0x20, 0x00}},
    {"unit collision radius store", 0x006E95AF, 6, {0xD9, 0x9E, 0xC8, 0x00, 0x00, 0x00}},
    {"unit collision height store", 0x006E95CE, 6, {0xD9, 0x9E, 0xCC, 0x00, 0x00, 0x00}},
    {"unit ripple depth limit", 0x0071CC28, 10, {0xD9, 0x86, 0x54, 0x08, 0x00, 0x00, 0xDC, 0xC0, 0xD9, 0xE8}},
    {"object world entity store", 0x007438B0, 6, {0x89, 0x86, 0xB8, 0x00, 0x00, 0x00}},
    {"entity liquid surface", 0x0077F1EA, 12, {0xF6, 0x40, 0x7C, 0x20, 0x74, 0x27, 0xD9, 0x80, 0x80, 0x00, 0x00, 0x00}},
    {"entity liquid body crossing", 0x0077F230, 12,
     {0x8B, 0x48, 0x7C, 0x8B, 0x55, 0x0C, 0xC1, 0xE9, 0x08, 0x83, 0xE1, 0x01}},
    {"entity world position store", 0x007803BD, 12,
     {0x89, 0x79, 0x6C, 0xD8, 0x65, 0xBC, 0x89, 0x59, 0x70, 0x89, 0x51, 0x74}},
};

const GuardBytes kMountedLayout[] = {
    {"unit mount state", 0x0051A230, 19,
     {0x83, 0xB9, 0xC0, 0x09, 0x00, 0x00, 0x00, 0x7E, 0x12, 0xF7, 0x81, 0x30, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00,
      0x10}},
};

const GuardBytes kCreatureLayout[] = {
    {"unit raw facing", 0x006E6F60, 10, {0x8B, 0x81, 0xD8, 0x00, 0x00, 0x00, 0xD9, 0x40, 0x20, 0xC3}},
    {"creature type shapeshift form", 0x0071F300, 19,
     {0x80, 0xB9, 0xF4, 0x09, 0x00, 0x00, 0x00, 0x74, 0x04, 0x33, 0xC0, 0xEB, 0x0D, 0x8B, 0x81, 0xD0, 0x00, 0x00,
      0x00}},
    {"creature type form table", 0x0071F313, 15,
     {0x0F, 0xB6, 0x80, 0xD3, 0x01, 0x00, 0x00, 0x8B, 0x15, 0x04, 0x4A, 0xAD, 0x00, 0x3B, 0xC2}},
    {"creature type form record", 0x0071F324, 19,
     {0x3B, 0x05, 0x00, 0x4A, 0xAD, 0x00, 0x7F, 0x16, 0x2B, 0xC2, 0x8B, 0x15, 0x14, 0x4A, 0xAD, 0x00, 0x8B, 0x04,
      0x82}},
    {"creature type cache entry", 0x0071F337, 19,
     {0x85, 0xC0, 0x74, 0x07, 0x8B, 0x40, 0x10, 0x85, 0xC0, 0x7F, 0x42, 0x8B, 0x81, 0x64, 0x09, 0x00, 0x00, 0x85,
      0xC0}},
    {"creature type cache type", 0x0071F34A, 6, {0x74, 0x04, 0x8B, 0x40, 0x10, 0xC3}},
    {"creature family", 0x007153E0, 14,
     {0x8B, 0x81, 0x64, 0x09, 0x00, 0x00, 0x85, 0xC0, 0x74, 0x04, 0x8B, 0x40, 0x14, 0xC3}},
};

constexpr uint32_t kTwoLeggedFamilies[] = {7, 11, 12, 26, 30, 39};

const GuardBytes kActivePlayerLayout[] = {
    {"day and night info address", 0x007ECEF0, 5, {0xB8, 0x00, 0x8B, 0xD3, 0x00}},
    {"day and night player position store", 0x004F8555, 17,
     {0x8B, 0x08, 0x89, 0x4E, 0x0C, 0x8B, 0x50, 0x04, 0x89, 0x56, 0x10, 0x8B, 0x40, 0x08, 0x89, 0x46, 0x14}},
};

bool FiniteWithin(float value, float minimum, float maximum)
{
    return std::isfinite(value) && value >= minimum && value <= maximum;
}

bool PlausibleContact(const WaterContact& c)
{
    for (float axis : c.position)
        if (!FiniteWithin(axis, -kMaxWorldCoordinate, kMaxWorldCoordinate))
            return false;
    return FiniteWithin(c.surface, -kMaxWorldCoordinate, kMaxWorldCoordinate) && c.radius > 0.0f &&
           FiniteWithin(c.radius, 0.0f, kMaxCollisionRadius) && c.height > 0.0f &&
           FiniteWithin(c.height, 0.0f, kMaxCollisionHeight) && WaterContactDepth(c) < ClientRippleDepthLimit(c.height);
}

double SquaredGroundDistance(const WaterContact& c, const float centre[3])
{
    const double dx = static_cast<double>(c.position[0]) - centre[0];
    const double dy = static_cast<double>(c.position[1]) - centre[1];
    return dx * dx + dy * dy;
}

bool Precedes(const WaterContact& a, const WaterContact& b, const float centre[3])
{
    const double aDistance = SquaredGroundDistance(a, centre);
    const double bDistance = SquaredGroundDistance(b, centre);
    if (aDistance != bDistance)
        return aDistance < bDistance;
    return a.guid < b.guid;
}

bool ClientImageMatches()
{
    const auto* base = reinterpret_cast<const unsigned char*>(GetModuleHandleA(nullptr));
    if (reinterpret_cast<uintptr_t>(base) != kClientImageBase)
        return false;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0 || dos->e_lfanew > 0x1000)
        return false;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    return nt->Signature == IMAGE_NT_SIGNATURE && nt->FileHeader.TimeDateStamp == kClientTimestamp &&
           nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC;
}

template <size_t N>
bool GuardsMatch(const GuardBytes (&guards)[N], const char* feature, const char* effect)
{
    for (const GuardBytes& guard : guards)
        if (std::memcmp(reinterpret_cast<const void*>(guard.address), guard.bytes, guard.size) != 0)
        {
            VF_LOG_ERROR("%s: the client's %s at 0x%08X differs from the 12340 client; %s", feature, guard.name,
                         static_cast<unsigned>(guard.address), effect);
            return false;
        }
    return true;
}

bool LayoutMatchesUnsafe()
{
    return ClientImageMatches() &&
           GuardsMatch(kWaterContactLayout, "water contacts",
                       "ripples get no contacts and the client's splash and wake sprites stay");
}

bool ActivePlayerLayoutMatchesUnsafe()
{
    return LayoutMatchesUnsafe() &&
           GuardsMatch(kActivePlayerLayout, "active player", "the grass is not parted around the player");
}

bool ActivePlayerLayoutMatches()
{
    __try
    {
        return ActivePlayerLayoutMatchesUnsafe();
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
}

bool LayoutMatches()
{
    __try
    {
        return LayoutMatchesUnsafe();
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
}

bool IsUnit(uintptr_t object)
{
    const uintptr_t descriptors = Read<uintptr_t>(object + kObjectDescriptors);
    return ValidPointer(descriptors, kDescriptorTypeMask + sizeof(uint32_t)) &&
           (Read<uint32_t>(descriptors + kDescriptorTypeMask) & kUnitTypeBit) && ValidPointer(object, kUnitSize) &&
           Read<uintptr_t>(object + kUnitMovement) == object + kUnitMovementBlock;
}

bool ReadWaterContactUnsafe(uintptr_t object, WaterContact& contact)
{
    if (!IsUnit(object))
        return false;
    const uintptr_t entity = Read<uintptr_t>(object + kObjectWorldEntity);
    if (!ValidPointer(entity, kEntitySize))
        return false;
    const uint32_t liquid = Read<uint32_t>(entity + kEntityLiquidFlags);
    if (!(liquid & kEntityLiquidFound) || !(liquid & kEntitySurfaceCrossesBody))
        return false;
    contact.guid = Read<uint64_t>(object + kObjectGuid);
    contact.onTransport = Read<uint64_t>(object + kUnitTransportGuid) != 0;
    const uintptr_t position = contact.onTransport ? entity + kEntityWorldPosition : object + kUnitPosition;
    std::memcpy(contact.position, reinterpret_cast<const void*>(position), sizeof(contact.position));
    contact.surface = Read<float>(entity + kEntityLiquidSurface);
    contact.radius = Read<float>(object + kUnitCollisionRadius);
    contact.height = Read<float>(object + kUnitCollisionHeight);
    contact.swimming = (Read<uint32_t>(object + kUnitMovementFlags) & kSwimmingMovementFlag) != 0;
    return true;
}

template <typename Visit>
bool WalkVisibleObjectsUnsafe(uintptr_t manager, bool& truncated, Visit visit)
{
    if (!ValidPointer(manager, kObjectManagerSize) ||
        Read<uint32_t>(manager + kManagerVisibleLinkOffset) != kVisibleListLinkOffset)
        return false;
    uintptr_t previousLink = manager + kManagerVisibleHead;
    uintptr_t object = Read<uintptr_t>(manager + kManagerVisibleFirst);
    for (uint32_t visited = 0; object && !(object & kListEndMarker); ++visited)
    {
        if (visited == kMaxVisibleObjects)
        {
            truncated = true;
            return true;
        }
        if (!ValidPointer(object, kObjectNext + sizeof(uintptr_t)) ||
            Read<uintptr_t>(object + kObjectPreviousLink) != previousLink)
            return false;
        if (visit(object))
            return true;
        previousLink = object + kObjectPreviousLink;
        object = Read<uintptr_t>(object + kObjectNext);
    }
    return true;
}

bool WalkVisibleUnitsUnsafe(uintptr_t manager, const float centre[3], WaterContactFrame& out)
{
    return WalkVisibleObjectsUnsafe(manager, out.truncated, [&](uintptr_t object) {
        WaterContact contact;
        if (ReadWaterContactUnsafe(object, contact))
            engine::SelectWaterContact(out, contact, centre);
        return false;
    });
}

bool WalkVisibleUnits(uintptr_t manager, const float centre[3], WaterContactFrame& out)
{
    __try
    {
        return WalkVisibleUnitsUnsafe(manager, centre, out);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
}

bool ReadShadowUnitUnsafe(uintptr_t object, WaterContact& unit)
{
    if (!IsUnit(object))
        return false;
    unit.guid = Read<uint64_t>(object + kObjectGuid);
    unit.onTransport = Read<uint64_t>(object + kUnitTransportGuid) != 0;
    uintptr_t position = object + kUnitPosition;
    if (unit.onTransport)
    {
        const uintptr_t entity = Read<uintptr_t>(object + kObjectWorldEntity);
        if (!ValidPointer(entity, kEntitySize))
            return false;
        position = entity + kEntityWorldPosition;
    }
    std::memcpy(unit.position, reinterpret_cast<const void*>(position), sizeof(unit.position));
    unit.radius = Read<float>(object + kUnitCollisionRadius);
    unit.height = Read<float>(object + kUnitCollisionHeight);
    return true;
}

bool WalkShadowUnitsUnsafe(uintptr_t manager, const float centre[3], WaterContactFrame& out)
{
    return WalkVisibleObjectsUnsafe(manager, out.truncated, [&](uintptr_t object) {
        WaterContact unit;
        if (ReadShadowUnitUnsafe(object, unit))
            engine::SelectShadowUnit(out, unit, centre);
        return false;
    });
}

bool WalkShadowUnits(uintptr_t manager, const float centre[3], WaterContactFrame& out)
{
    __try
    {
        return WalkShadowUnitsUnsafe(manager, centre, out);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
}

bool PlausibleShadowUnit(const WaterContact& unit)
{
    for (float axis : unit.position)
        if (!FiniteWithin(axis, -kMaxWorldCoordinate, kMaxWorldCoordinate))
            return false;
    return unit.radius > 0.0f && FiniteWithin(unit.radius, 0.0f, kMaxShadowUnitSize) && unit.height > 0.0f &&
           FiniteWithin(unit.height, 0.0f, kMaxShadowUnitSize);
}

bool UnitIsMounted(uintptr_t object)
{
    return Read<int32_t>(object + kUnitMountState) > 0 &&
           !(Read<uint32_t>(object + kUnitClientFlags) & kUnitSuppressedMountFlag);
}

int ShapeshiftCreatureTypeUnsafe(uintptr_t object)
{
    if (Read<uint8_t>(object + kUnitShapeshiftSuppressed))
        return 0;
    const uintptr_t fields = Read<uintptr_t>(object + kUnitFields);
    if (!ValidPointer(fields, kUnitFieldShapeshiftForm + 1))
        return 0;
    const int form = Read<uint8_t>(fields + kUnitFieldShapeshiftForm);
    if (!form || form < Read<int32_t>(kShapeshiftFormMinId) || form > Read<int32_t>(kShapeshiftFormMaxId))
        return 0;
    const uintptr_t records = Read<uintptr_t>(kShapeshiftFormRecords);
    const uintptr_t record =
        Read<uintptr_t>(records + (form - Read<int32_t>(kShapeshiftFormMinId)) * sizeof(uintptr_t));
    return ValidPointer(record, kShapeshiftFormCreatureType + sizeof(int32_t))
               ? Read<int32_t>(record + kShapeshiftFormCreatureType)
               : 0;
}

bool UnitFourLeggedUnsafe(uintptr_t object)
{
    const uintptr_t cache = Read<uintptr_t>(object + kUnitCreatureCache);
    const bool cached = ValidPointer(cache, kCreatureCacheFamily + sizeof(uint32_t));
    const uint32_t family = cached ? Read<uint32_t>(cache + kCreatureCacheFamily) : 0;
    const int shapeshifted = ShapeshiftCreatureTypeUnsafe(object);
    if (shapeshifted > 0)
        return FourLeggedCreature(shapeshifted, 0);
    return cached && FourLeggedCreature(Read<int32_t>(cache + kCreatureCacheType), family);
}

bool UnitFourLegged(uintptr_t object)
{
    __try
    {
        return UnitFourLeggedUnsafe(object);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
}

bool ReadNearbyUnitUnsafe(uintptr_t object, NearbyUnit& unit)
{
    if (!IsUnit(object) || !ValidPointer(object, kUnitClientFlags + sizeof(uint32_t)))
        return false;
    const uintptr_t entity = Read<uintptr_t>(object + kObjectWorldEntity);
    const bool onTransport = Read<uint64_t>(object + kUnitTransportGuid) != 0;
    if (onTransport && !ValidPointer(entity, kEntitySize))
        return false;
    unit.guid = Read<uint64_t>(object + kObjectGuid);
    const uintptr_t position = onTransport ? entity + kEntityWorldPosition : object + kUnitPosition;
    std::memcpy(unit.position, reinterpret_cast<const void*>(position), sizeof(unit.position));
    unit.radius = Read<float>(object + kUnitCollisionRadius);
    unit.mounted = UnitIsMounted(object);
    unit.facing = Read<float>(object + kUnitFacing);
    if (!std::isfinite(unit.facing))
        unit.facing = 0.0f;
    unit.fourLegged = UnitFourLegged(object);
    return true;
}

bool WalkNearbyUnitsUnsafe(uintptr_t manager, const float centre[3], float range, NearbyUnitFrame& out)
{
    return WalkVisibleObjectsUnsafe(manager, out.truncated, [&](uintptr_t object) {
        NearbyUnit unit;
        if (ReadNearbyUnitUnsafe(object, unit))
            engine::SelectNearbyUnit(out, unit, centre, range);
        return false;
    });
}

bool WalkNearbyUnits(uintptr_t manager, const float centre[3], float range, NearbyUnitFrame& out)
{
    __try
    {
        return WalkNearbyUnitsUnsafe(manager, centre, range, out);
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
}

bool NearbyUnitLayoutMatches()
{
    __try
    {
        return LayoutMatchesUnsafe() &&
               GuardsMatch(kMountedLayout, "nearby units", "the grass is not parted around other units") &&
               GuardsMatch(kCreatureLayout, "nearby units",
                           "the grass is not parted around other units and they leave no footprints");
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
}

bool PlausibleUnit(const NearbyUnit& unit)
{
    for (float axis : unit.position)
        if (!FiniteWithin(axis, -kMaxWorldCoordinate, kMaxWorldCoordinate))
            return false;
    return unit.radius > 0.0f && FiniteWithin(unit.radius, 0.0f, kMaxCollisionRadius);
}

double SquaredGroundDistance(const NearbyUnit& unit, const float centre[3])
{
    const double dx = static_cast<double>(unit.position[0]) - centre[0];
    const double dy = static_cast<double>(unit.position[1]) - centre[1];
    return dx * dx + dy * dy;
}

bool Precedes(const NearbyUnit& a, const NearbyUnit& b, const float centre[3])
{
    const double aDistance = SquaredGroundDistance(a, centre);
    const double bDistance = SquaredGroundDistance(b, centre);
    if (aDistance != bDistance)
        return aDistance < bDistance;
    return a.guid < b.guid;
}

bool ReadObjectManager(uintptr_t& manager)
{
    __try
    {
        manager = 0;
        const uintptr_t connection = Read<uintptr_t>(kClientConnection);
        if (!connection)
            return true;
        if (!ValidPointer(connection, kConnectionObjectManager + sizeof(uintptr_t)))
            return false;
        manager = Read<uintptr_t>(connection + kConnectionObjectManager);
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
}

bool ReadActivePlayerPositionGuarded(float out[3])
{
    __try
    {
        ReadFloats(kDayNightPlayerPosition, out, 3);
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
}

bool ValidCentre(const float centre[3])
{
    for (int i = 0; i < 3; ++i)
        if (!FiniteWithin(centre[i], -kMaxWorldCoordinate, kMaxWorldCoordinate))
            return false;
    return true;
}
}

bool FourLeggedCreature(int creatureType, uint32_t creatureFamily)
{
    if (creatureType != kCreatureTypeBeast && creatureType != kCreatureTypeCritter)
        return false;
    return std::find(std::begin(kTwoLeggedFamilies), std::end(kTwoLeggedFamilies), creatureFamily) ==
           std::end(kTwoLeggedFamilies);
}

float WaterContactDepth(const WaterContact& contact)
{
    return contact.surface - contact.position[2];
}

float ClientRippleDepthLimit(float height)
{
    return std::max(kMinClientRippleDepthLimit, kClientRippleDepthLimitPerHeight * height);
}

namespace engine
{
bool SelectWaterContact(WaterContactFrame& frame, const WaterContact& contact, const float centre[3])
{
    if (frame.count > kMaxWaterContacts || !ValidCentre(centre) || !PlausibleContact(contact) ||
        SquaredGroundDistance(contact, centre) > static_cast<double>(kWaterContactRange) * kWaterContactRange)
        return false;
    uint32_t index = 0;
    while (index < frame.count && !Precedes(contact, frame.contacts[index], centre))
        ++index;
    if (index == kMaxWaterContacts)
        return false;
    const uint32_t count = std::min(frame.count + 1, kMaxWaterContacts);
    for (uint32_t i = count - 1; i > index; --i)
        frame.contacts[i] = frame.contacts[i - 1];
    frame.contacts[index] = contact;
    frame.count = count;
    return true;
}

bool CaptureWaterContactsFrom(uintptr_t objectManager, const float centre[3], WaterContactFrame& out)
{
    out = {};
    if (!ValidCentre(centre))
        return false;
    if (!objectManager)
        return true;
    WaterContactFrame captured;
    const bool valid = WalkVisibleUnits(objectManager, centre, captured);
    if (valid)
        out = captured;
    return valid;
}

bool SelectShadowUnit(WaterContactFrame& frame, const WaterContact& unit, const float centre[3])
{
    if (frame.count > kMaxShadowUnits || !ValidCentre(centre) || !PlausibleShadowUnit(unit) ||
        SquaredGroundDistance(unit, centre) > static_cast<double>(kShadowUnitRange) * kShadowUnitRange)
        return false;
    uint32_t index = 0;
    while (index < frame.count && !Precedes(unit, frame.contacts[index], centre))
        ++index;
    if (index == kMaxShadowUnits)
        return false;
    const uint32_t count = std::min(frame.count + 1, kMaxShadowUnits);
    for (uint32_t i = count - 1; i > index; --i)
        frame.contacts[i] = frame.contacts[i - 1];
    frame.contacts[index] = unit;
    frame.count = count;
    return true;
}

bool CaptureShadowUnitsFrom(uintptr_t objectManager, const float centre[3], WaterContactFrame& out)
{
    out = {};
    if (!ValidCentre(centre))
        return false;
    if (!objectManager)
        return true;
    WaterContactFrame captured;
    const bool valid = WalkShadowUnits(objectManager, centre, captured);
    if (valid)
        out = captured;
    return valid;
}

bool CaptureShadowUnits(const float centre[3], WaterContactFrame& out)
{
    out = {};
    uintptr_t manager = 0;
    if (!WaterContactsSupported() || !ValidCentre(centre) || !ReadObjectManager(manager))
        return false;
    if (!CaptureShadowUnitsFrom(manager, centre, out))
        return false;
    uintptr_t after = 0;
    if (ReadObjectManager(after) && after == manager)
        return true;
    out = {};
    return false;
}

bool SelectNearbyUnit(NearbyUnitFrame& frame, const NearbyUnit& unit, const float centre[3], float range)
{
    if (frame.count > kMaxNearbyUnits || !ValidCentre(centre) || !PlausibleUnit(unit) ||
        SquaredGroundDistance(unit, centre) > static_cast<double>(range) * range)
        return false;
    uint32_t index = 0;
    while (index < frame.count && !Precedes(unit, frame.units[index], centre))
        ++index;
    if (index == kMaxNearbyUnits)
        return false;
    const uint32_t count = std::min(frame.count + 1, kMaxNearbyUnits);
    for (uint32_t i = count - 1; i > index; --i)
        frame.units[i] = frame.units[i - 1];
    frame.units[index] = unit;
    frame.count = count;
    return true;
}

bool CaptureNearbyUnitsFrom(uintptr_t objectManager, const float centre[3], float range, NearbyUnitFrame& out)
{
    out = {};
    if (!ValidCentre(centre))
        return false;
    if (!objectManager)
        return true;
    NearbyUnitFrame captured;
    const bool valid = WalkNearbyUnits(objectManager, centre, range, captured);
    if (valid)
        out = captured;
    return valid;
}

bool NearbyUnitsSupported()
{
    static const bool supported = NearbyUnitLayoutMatches();
    return supported;
}

bool CaptureNearbyUnits(const float centre[3], float range, NearbyUnitFrame& out)
{
    const CpuScope timed(CpuSpan::UnitWalk);
    out = {};
    uintptr_t manager = 0;
    if (!NearbyUnitsSupported() || !ValidCentre(centre) || !ReadObjectManager(manager))
        return false;
    if (!CaptureNearbyUnitsFrom(manager, centre, range, out))
        return false;
    uintptr_t after = 0;
    if (ReadObjectManager(after) && after == manager)
        return true;
    out = {};
    return false;
}

bool ActivePlayerSupported()
{
    static const bool supported = ActivePlayerLayoutMatches();
    return supported;
}

bool ReadActivePlayerPosition(float out[3])
{
    float position[3];
    if (!ActivePlayerSupported() || !ReadActivePlayerPositionGuarded(position) || !ValidCentre(position))
        return false;
    std::memcpy(out, position, sizeof(position));
    return true;
}

bool WaterContactsSupported()
{
    static const bool supported = LayoutMatches();
    return supported;
}

bool CaptureWaterContacts(const float centre[3], WaterContactFrame& out)
{
    out = {};
    uintptr_t manager = 0;
    if (!WaterContactsSupported() || !ValidCentre(centre) || !ReadObjectManager(manager))
        return false;
    if (!CaptureWaterContactsFrom(manager, centre, out))
        return false;
    uintptr_t after = 0;
    if (ReadObjectManager(after) && after == manager)
        return true;
    out = {};
    return false;
}
}
