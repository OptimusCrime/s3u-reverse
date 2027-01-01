// Settler records: creating a settler and small field resets.

#include "game/enums/races.h"
#include "game/enums/job_ids.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using layout::Settler;

constexpr std::uint32_t kLastSettler = layout::kMaxSettler + 1;  // 0x7cff, never handed out
constexpr std::uint8_t kFreeSettler = 0xff;

// The soldier classes as SettlerStartHealth tests them (signed 1..9).
constexpr std::int32_t kFirstSoldierClass = 1;
constexpr std::int32_t kLastSoldierClass = 9;
constexpr std::int32_t kAmazonSoldierHealthMalus = 20;
// A new settler's counter: Random() & 31.
constexpr std::uint32_t kCounterMask = 0x1f;

}  // namespace

// 0x510470: The health a new settler starts with, by its type (soldiers of one race start a little weaker).
std::uint32_t CGameData::SettlerStartHealth(std::uint32_t settler) {
    const Settler& record = settlers[settler];
    const std::uint32_t type = Value(record.art);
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

// 0x50c9e0: Creates a new settler (or ship) of a type for a player on a tile: takes a free settler record, fills in its
// starting values and puts it on the map.
std::uint32_t CGameData::CreateSettler(std::uint32_t x, std::uint32_t y, std::uint32_t type, std::uint32_t player) {
    std::uint32_t settler = 1;
    while (settlers[settler].owner != kFreeSettler) {
        if (settler == kLastSettler) {
            return 0;
        }
        ++settler;
    }
    if (settler == kLastSettler) {
        return 0;
    }
    if (settler > settler_high_water) {
        settler_high_water = settler;
    }
    Settler& record = settlers[settler];
    // Low byte of the int32 player race.
    record.race = players[player].race;
    record.x = static_cast<std::uint16_t>(x);
    record.y = static_cast<std::uint16_t>(y);
    record.art = Truncated<SettlerType>(type);
    record.health = static_cast<std::uint8_t>(SettlerStartHealth(settler));
    record.owner = static_cast<std::uint8_t>(player);
    record.job = SettlerJob::New;
    record.direction = RandomBelow6();
    record.counter = static_cast<std::uint16_t>(Random() & kCounterMask);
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
    TileAtOffset(this, TileOffset(x, y)).settler = static_cast<std::uint16_t>(settler);
    return settler;
}

// 0x510440: Clears what a settler is doing (its job, its counter and the building it belongs to), probably when it
// becomes idle.
void CGameData::ClearSettlerJob(std::uint32_t settler) {
    Settler& record = settlers[settler];
    record.job = SettlerJob::New;
    record.counter = 0;
    record.building = 0;
}

// 0x50e380: Gives a settler back the animation and counter it saved earlier (probably after an interruption).
void CGameData::RestoreSettlerAnimation(std::uint32_t settler) {
    Settler& record = settlers[settler];
    record.animation = record.saved_animation;
    record.counter = record.saved_counter;
}

S3RE_METHOD(0x00510470, CGameData::SettlerStartHealth);
S3RE_METHOD(0x0050c9e0, CGameData::CreateSettler);
S3RE_METHOD(0x00510440, CGameData::ClearSettlerJob);
S3RE_METHOD(0x0050e380, CGameData::RestoreSettlerAnimation);

// ---------------------------------------------------------------------------
// Job helpers
// ---------------------------------------------------------------------------

// 0x4fa6b0: Whether a settler's job is one of two (Nothing 1 or UnitIdle 55, 0x37) that are probably "standing around"
// states, which the settler update and the path finder treat specially.
std::uint32_t CGameData::IsSettlerJob01Or37(std::uint32_t job) {
    const bool idle = job == Value(SettlerJob::Nothing) || job == Value(SettlerJob::UnitIdle);
    return (job & 0xffffff00u) | (idle ? 1u : 0u);
}

// 0x4faa40: The job that follows job Nothing (StepAside) or UnitIdle (UnitWalk), probably when the settler has to make
// room; 0 for other jobs.
std::uint32_t CGameData::JobAfter01Or37(std::uint32_t job) {
    if (job == Value(SettlerJob::Nothing)) {
        return Value(SettlerJob::StepAside);
    }
    if (job == Value(SettlerJob::UnitIdle)) {
        return Value(SettlerJob::UnitWalk);
    }
    return 0;
}

S3RE_METHOD(0x004fa6b0, CGameData::IsSettlerJob01Or37);
S3RE_METHOD(0x004faa40, CGameData::JobAfter01Or37);

}  // namespace s3re::game
