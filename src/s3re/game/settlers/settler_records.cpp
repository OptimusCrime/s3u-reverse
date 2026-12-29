// Settler records: creating a settler and small field resets.
//
// Settlers: 0x40-byte records at world+0x12a5e60 (numbers 1..0x7cfe; byte
// +0x0 player, 0xff = free), high-water mark uint32 at world+0x12a5e5c.
// Fields: +0x1 type, +0x2 race (copied from the player record), +0x3
// health, uint16 +0x4/+0x6 tile, uint32 +0x8 direction (0..5), uint16 +0xc
// a counter (random 0..31 at creation), uint16 +0xe job, uint16 +0x10 /
// +0x12 list links, uint32 +0x1c a saved direction, uint16 +0x20 a saved
// counter, uint16 +0x22 building. A tile's uint16 +0x0 (tile records at
// world+0x67444) is the number of the settler standing on it.
// Settler type tables in S3.EXE's data (int32 per type): 0x658f64 the class
// (1..9 soldiers?, see settlers.cpp), 0x6590e4 the health a new settler
// starts with (20 for most, 100..150 for some, 250 for ships).
//
// CGameData::SettlerStartHealth (0x00510470): (settler) -> the start health
//   of the settler's type (+0x1); 20 less for Amazons (race 3, +0x2) when
//   the type's class is 1..9 (signed; the soldiers). EAX: the table's dword - 20, else the table's
//   word in AX with the upper half of settler << 6 (race 3: of type * 4,
//   i.e. 0) (callers use AL/AX).
//   ret 4.
// CGameData::CreateSettler (0x0050c9e0): (x, y, type, player) -> the new
//   settler's number, or 0 if none of 1..0x7cfe is free. Raises the
//   high-water mark (unsigned compare), fills the record (race = low byte of
//   the int32 at player record +0x4, world+0x11943e0 + player*0x148; health
//   = SettlerStartHealth; direction = RandomBelow6; counter = Random & 0x1f;
//   the other fields listed above and bytes +0x14..+0x1a, +0x2c cleared)
//   and puts it on the tile (x, y). ret 0x10.
// CGameData::ClearSettlerJob (0x00510440): (settler): words +0xe, +0xc and
//   +0x22 = 0. EAX = world + settler * 0x40. ret 4.
// CGameData::RestoreSettlerAnimation (0x0050e380): (settler): animation +0x8
//   = the saved +0x1c, counter +0xc = the saved +0x20. EAX = world +
//   settler * 0x40. ret 4.
// CGameData::IsSettlerJob01Or37 (0x004fa6b0): (job) -> AL = 1 if job (a
//   settler's word +0xe, full 32-bit compare) is Nothing (1) or UnitIdle
//   (55, 0x37), else 0; the upper bits of EAX are the argument's. ECX
//   unused. ret 4.
// CGameData::JobAfter01Or37 (0x004faa40): (job) -> StepAside (2) for job
//   Nothing (1), UnitWalk (53, 0x35) for UnitIdle (55, 0x37), else 0. ECX unused. ret 4. Both are used by 0x500860 (a
//   settler update, probably movement: it calls the first and, if true,
//   saves the position in +0x24/+0x26 and sets the job to the second);
//   0x4a33d0 (Dirk\Pathing.cpp) calls the first on a tile's settler.
// All thiscall (ECX = world). Names provisional.

#include "game/enums/races.h"
#include "game/enums/job_ids.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using layout::Settler;

constexpr std::uint32_t kSettlerBytes = sizeof(Settler);
constexpr std::uint32_t kLastSettler = layout::kMaxSettler + 1;  // 0x7cff, never handed out
constexpr std::uint8_t kFreeSettler = 0xff;

// The soldier classes as SettlerStartHealth tests them (signed 1..9).
constexpr std::int32_t kFirstSoldierClass = 1;
constexpr std::int32_t kLastSoldierClass = 9;
constexpr std::int32_t kAmazonSoldierHealthMalus = 20;
// A new settler's counter: Random() & 31.
constexpr std::uint32_t kCounterMask = 0x1f;

CGameData* WorldAddress(CGameData* world) {
    return world;
}

}  // namespace

// Purpose: The health a new settler starts with, by its type (soldiers of one race start a little weaker).
std::uint32_t __fastcall CGameData_SettlerStartHealth(CGameData* world, void*, std::uint32_t settler) {
    const Settler& record = world->settlers[settler];
    const std::uint32_t type = Value(record.art);
    // The upper half of EAX: what the original's register held before the word load.
    std::uint32_t upper = (settler << 6) & 0xffff0000u;
    if (record.race == Race::Amazon) {
        const std::int32_t typeClass = Value(ClassOf(record));
        if (typeClass >= kFirstSoldierClass && typeClass <= kLastSoldierClass) {
            return static_cast<std::uint32_t>(g_settlerTypeStartHealth[type] - kAmazonSoldierHealthMalus);
        }
        upper = 0;  // type * 4
    }
    const std::uint32_t health = static_cast<std::uint16_t>(g_settlerTypeStartHealth[type]);
    return upper | health;
}

// Purpose: Creates a new settler (or ship) of a type for a player on a tile: takes a free settler record,
// fills in its starting values and puts it on the map.
std::uint32_t __fastcall CGameData_CreateSettler(CGameData* world, void*, std::uint32_t x, std::uint32_t y,
                                                 std::uint32_t type, std::uint32_t player) {
    std::uint32_t settler = 1;
    while (world->settlers[settler].owner != kFreeSettler) {
        if (settler == kLastSettler) {
            return 0;
        }
        ++settler;
    }
    if (settler == kLastSettler) {
        return 0;
    }
    if (settler > world->settler_high_water) {
        world->settler_high_water = settler;
    }
    Settler& record = world->settlers[settler];
    // Low byte of the int32 player race.
    record.race = world->players[player].race;
    record.x = static_cast<std::uint16_t>(x);
    record.y = static_cast<std::uint16_t>(y);
    record.art = Truncated<SettlerType>(type);
    record.health = static_cast<std::uint8_t>(CGameData_SettlerStartHealth(world, nullptr, settler));
    record.owner = static_cast<std::uint8_t>(player);
    record.job = SettlerJob::New;
    record.direction = CGameData_RandomBelow6(world, nullptr);
    record.counter = static_cast<std::uint16_t>(CGameData_Random(world, nullptr) & kCounterMask);
    record.next = 0;
    record.prev = 0;
    // Bytes +0x15..+0x1a, in this order.
    record.slot = 0;
    record.frame = 0;
    record.second_unit = 0;
    record.tool_type = 0;
    record.step_time = 0;
    record.good = static_cast<Good>(0);
    record.saved_animation = 0;
    record.saved_counter = 0;
    record.building = 0;
    record.flags = 0;
    record.path_mode = 0;
    // The original's 32-bit tile arithmetic (x, y are not range-checked).
    TileAtOffset(world, TileOffset(x, y)).settler = static_cast<std::uint16_t>(settler);
    return settler;
}

// Purpose: Clears what a settler is doing (its job, its counter and the building it belongs to), probably
// when it becomes idle.
void __fastcall CGameData_ClearSettlerJob(CGameData* world, void*, std::uint32_t settler) {
    Settler& record = world->settlers[settler];
    record.job = SettlerJob::New;
    record.counter = 0;
    record.building = 0;
}

// Purpose: Gives a settler back the animation and counter it saved earlier (probably after an
// interruption).
void __fastcall CGameData_RestoreSettlerAnimation(CGameData* world, void*, std::uint32_t settler) {
    Settler& record = world->settlers[settler];
    record.animation = record.saved_animation;
    record.counter = record.saved_counter;
}

using SettlerFn = decltype(&CGameData_SettlerStartHealth);
S3RE_HOOK(0x00510470, CGameData_SettlerStartHealth, SettlerFn, Original_CGameData_SettlerStartHealth,
          CGameData_SettlerStartHealth);
using CreateSettlerFn = decltype(&CGameData_CreateSettler);
S3RE_HOOK(0x0050c9e0, CGameData_CreateSettler, CreateSettlerFn, Original_CGameData_CreateSettler,
          CGameData_CreateSettler);
S3RE_HOOK(0x00510440, CGameData_ClearSettlerJob, decltype(&CGameData_ClearSettlerJob), Original_CGameData_ClearSettlerJob,
          CGameData_ClearSettlerJob);
S3RE_HOOK(0x0050e380, CGameData_RestoreSettlerAnimation, decltype(&CGameData_RestoreSettlerAnimation), Original_CGameData_RestoreSettlerAnimation,
          CGameData_RestoreSettlerAnimation);

// ---------------------------------------------------------------------------
// Job helpers
// ---------------------------------------------------------------------------

using JobFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t job);

// Purpose: Whether a settler's job is one of two (Nothing 1 or UnitIdle 55, 0x37) that are probably
// "standing around" states, which the settler update and the path finder treat specially.
std::uint32_t __fastcall CGameData_IsSettlerJob01Or37(CGameData*, void*, std::uint32_t job) {
    // Full 32-bit compares; AL holds the result, the rest of EAX is the argument's.
    const bool idle = job == Value(SettlerJob::Nothing) || job == Value(SettlerJob::UnitIdle);
    return (job & 0xffffff00u) | (idle ? 1u : 0u);
}

// Purpose: The job that follows job Nothing (StepAside) or UnitIdle (UnitWalk), probably when the settler
// has to make room; 0 for other jobs.
std::uint32_t __fastcall CGameData_JobAfter01Or37(CGameData*, void*, std::uint32_t job) {
    if (job == Value(SettlerJob::Nothing)) {
        return Value(SettlerJob::StepAside);
    }
    if (job == Value(SettlerJob::UnitIdle)) {
        return Value(SettlerJob::UnitWalk);
    }
    return 0;
}

S3RE_HOOK(0x004fa6b0, CGameData_IsSettlerJob01Or37, decltype(&CGameData_IsSettlerJob01Or37), Original_CGameData_IsSettlerJob01Or37,
          CGameData_IsSettlerJob01Or37);
S3RE_HOOK(0x004faa40, CGameData_JobAfter01Or37, decltype(&CGameData_JobAfter01Or37), Original_CGameData_JobAfter01Or37, CGameData_JobAfter01Or37);

}  // namespace s3re::game
