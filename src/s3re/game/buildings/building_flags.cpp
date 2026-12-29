// Building "request" flags and their per-player counters.
//
// Building records (see counting.cpp): 0x3a bytes at world+0x1499e64. Byte
// +0x18 holds flags: bit 0x1 enables the four request bits 0x2, 0x4, 0x8 and
// 0x10 (meaning unknown, names provisional). Per player (records of 0x148
// bytes at world+0x11943dc), uint16 counters:
//   +0x24  buildings with at least one request bit set (capped at 10 by the
//          setters)
//   +0x20, +0x22, +0x26, +0x28  one per request bit 0x2, 0x4, 0x8, 0x10;
//          bit 7 is set the first time (setters store (n | 0x80) + 1), and a
//          clearer that brings it down to exactly 0x80 resets it to 0.
//
// Clear (bit 0x2: 0x004df490, 0x4: 0x004df510, 0x8: 0x004df590,
// 0x10: 0x004df610), argument: building index. If the bit is set: clear it;
// if no request bit is left, decrement +0x24; decrement the bit's counter,
// and if it is then 0x80 store 0.
//
// Set (0x2: 0x004df690, 0x4: 0x004df730, 0x8: 0x004df7d0,
// 0x10: 0x004df850), argument: building index. Does nothing unless
//   - bit 0x2: byte +0x19 differs from byte +0x1 of the 14-byte record
//     (world+0x123885c, a Pile: its amount) selected by word +0x10 (piles[0]);
//     bit 0x4: likewise byte +0x1a and word +0x12;
//     bit 0x10: byte +0x21 is 1;
//   - the player's +0x24 counter is below 10, and
//   - flag 0x1 is set.
// Then: if no request bit was set, increment +0x24; if the bit was clear,
// set it and store (counter | 0x80) + 1 in the bit's counter.
//
// All eight: thiscall (ECX = world), one stack argument, ret 4. Callers
// don't use EAX.

#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>

namespace s3re::game {

namespace {

using layout::Building;
using layout::Player;

// Building::request_flags (+0x18): bit 0x01 enables the four request bits; their meaning is unknown, so
// they are named after their bit.
constexpr std::uint8_t kFlagEnabled = 0x01;
constexpr std::uint8_t kRequest02 = 0x02;
constexpr std::uint8_t kRequest04 = 0x04;
constexpr std::uint8_t kRequest08 = 0x08;
constexpr std::uint8_t kRequest10 = 0x10;
constexpr std::uint8_t kRequestBits = kRequest02 | kRequest04 | kRequest08 | kRequest10;  // 0x1e

constexpr std::uint16_t kMaxRequestCount = 10;

// The player's building request counters live in Player::settler_lists:
// [2] (+0x24) the number of buildings with requests, [0], [1], [3], [4]
// (+0x20, +0x22, +0x26, +0x28) one per request bit.
constexpr std::size_t kRequestCount = 2;
constexpr std::size_t kCounter02 = 0;  // +0x20
constexpr std::size_t kCounter04 = 1;  // +0x22
constexpr std::size_t kCounter08 = 3;  // +0x26
constexpr std::size_t kCounter10 = 4;  // +0x28

// A per-bit counter gets bit 7 the first time it is set ((n | 0x80) + 1); a clear that brings it down to
// exactly the marker resets it to 0.
constexpr std::uint16_t kCounterFirstTimeMarker = 0x80;

Player& PlayerOf(CGameData* world, const Building& building) {
    return world->players[building.owner];
}

void ClearRequest(CGameData* world, std::uint32_t buildingId, std::uint8_t bit, std::size_t counter) {
    Building& building = world->buildings[buildingId];
    std::uint8_t flags = building.request_flags;
    if ((flags & bit) == 0) {
        return;
    }
    Player& player = PlayerOf(world, building);
    flags = static_cast<std::uint8_t>(flags & ~bit);
    building.request_flags = flags;
    if ((flags & kRequestBits) == 0) {
        player.settler_lists[kRequestCount] = static_cast<std::uint16_t>(player.settler_lists[kRequestCount] - 1);
    }
    const auto value = static_cast<std::uint16_t>(player.settler_lists[counter] - 1);
    player.settler_lists[counter] = value == kCounterFirstTimeMarker ? 0 : value;
}

// What a setter checks before it sets its bit.
enum class Condition {
    BoardsMissingDiffer,  // byte +0x19 differs from the amount of pile +0x10 (bit 0x02)
    StonesMissingDiffer,  // byte +0x1a differs from the amount of pile +0x12 (bit 0x04)
    None,                 // bit 0x08
    BuildupIsOne,         // byte +0x21 is 1 (bit 0x10)
};

void SetRequest(CGameData* world, std::uint32_t buildingId, std::uint8_t bit, std::size_t counter,
                Condition condition) {
    Building& building = world->buildings[buildingId];
    switch (condition) {
    case Condition::BoardsMissingDiffer:
        if (building.site.boards_missing == world->piles[building.piles[0]].amount) {
            return;
        }
        break;
    case Condition::StonesMissingDiffer:
        if (building.site.stones_missing == world->piles[building.piles[1]].amount) {
            return;
        }
        break;
    case Condition::BuildupIsOne:
        if (building.buildup != 1) {
            return;
        }
        break;
    case Condition::None:
        break;
    }
    Player& player = PlayerOf(world, building);
    const std::uint16_t requests = player.settler_lists[kRequestCount];
    if (requests >= kMaxRequestCount || (building.request_flags & kFlagEnabled) == 0) {
        return;
    }
    if ((building.request_flags & kRequestBits) == 0) {
        player.settler_lists[kRequestCount] = static_cast<std::uint16_t>(requests + 1);
    }
    if ((building.request_flags & bit) != 0) {
        return;
    }
    building.request_flags = static_cast<std::uint8_t>(building.request_flags | bit);
    player.settler_lists[counter] =
        static_cast<std::uint16_t>((player.settler_lists[counter] | kCounterFirstTimeMarker) + 1);
}

}  // namespace

using BuildingFn = void(__fastcall*)(CGameData* world, void* edx, std::uint32_t building);

// Purpose: Withdraws one kind of request a building has made (one of four request bits), keeping the
// player's request counters right. Names are provisional.
void __fastcall CGameData_ClearBuildingFlag02(CGameData* world, void*, std::uint32_t b) {
    ClearRequest(world, b, kRequest02, kCounter02);  // 0x4df490
}
// Purpose: Withdraws another kind of building request (see ClearBuildingFlag02).
void __fastcall CGameData_ClearBuildingFlag04(CGameData* world, void*, std::uint32_t b) {
    ClearRequest(world, b, kRequest04, kCounter04);  // 0x4df510
}
// Purpose: Withdraws another kind of building request (see ClearBuildingFlag02).
void __fastcall CGameData_ClearBuildingFlag08(CGameData* world, void*, std::uint32_t b) {
    ClearRequest(world, b, kRequest08, kCounter08);  // 0x4df590
}
// Purpose: Withdraws another kind of building request (see ClearBuildingFlag02).
void __fastcall CGameData_ClearBuildingFlag10(CGameData* world, void*, std::uint32_t b) {
    ClearRequest(world, b, kRequest10, kCounter10);  // 0x4df610
}
// Purpose: Makes one kind of request for a building (e.g. 'needs a worker'), if the player doesn't have too
// many open already, and counts it. Names are provisional.
void __fastcall CGameData_SetBuildingFlag02(CGameData* world, void*, std::uint32_t b) {
    SetRequest(world, b, kRequest02, kCounter02, Condition::BoardsMissingDiffer);  // 0x4df690
}
// Purpose: Makes another kind of building request (see SetBuildingFlag02).
void __fastcall CGameData_SetBuildingFlag04(CGameData* world, void*, std::uint32_t b) {
    SetRequest(world, b, kRequest04, kCounter04, Condition::StonesMissingDiffer);  // 0x4df730
}
// Purpose: Makes another kind of building request (see SetBuildingFlag02).
void __fastcall CGameData_SetBuildingFlag08(CGameData* world, void*, std::uint32_t b) {
    SetRequest(world, b, kRequest08, kCounter08, Condition::None);  // 0x4df7d0
}
// Purpose: Makes another kind of building request (see SetBuildingFlag02).
void __fastcall CGameData_SetBuildingFlag10(CGameData* world, void*, std::uint32_t b) {
    SetRequest(world, b, kRequest10, kCounter10, Condition::BuildupIsOne);  // 0x4df850
}

S3RE_HOOK(0x004df490, CGameData_ClearBuildingFlag02, decltype(&CGameData_ClearBuildingFlag02),
          Original_CGameData_ClearBuildingFlag02, CGameData_ClearBuildingFlag02);
S3RE_HOOK(0x004df510, CGameData_ClearBuildingFlag04, decltype(&CGameData_ClearBuildingFlag04),
          Original_CGameData_ClearBuildingFlag04, CGameData_ClearBuildingFlag04);
S3RE_HOOK(0x004df590, CGameData_ClearBuildingFlag08, decltype(&CGameData_ClearBuildingFlag08),
          Original_CGameData_ClearBuildingFlag08, CGameData_ClearBuildingFlag08);
S3RE_HOOK(0x004df610, CGameData_ClearBuildingFlag10, decltype(&CGameData_ClearBuildingFlag10),
          Original_CGameData_ClearBuildingFlag10, CGameData_ClearBuildingFlag10);
S3RE_HOOK(0x004df690, CGameData_SetBuildingFlag02, decltype(&CGameData_SetBuildingFlag02),
          Original_CGameData_SetBuildingFlag02, CGameData_SetBuildingFlag02);
S3RE_HOOK(0x004df730, CGameData_SetBuildingFlag04, decltype(&CGameData_SetBuildingFlag04),
          Original_CGameData_SetBuildingFlag04, CGameData_SetBuildingFlag04);
S3RE_HOOK(0x004df7d0, CGameData_SetBuildingFlag08, decltype(&CGameData_SetBuildingFlag08),
          Original_CGameData_SetBuildingFlag08, CGameData_SetBuildingFlag08);
S3RE_HOOK(0x004df850, CGameData_SetBuildingFlag10, decltype(&CGameData_SetBuildingFlag10),
          Original_CGameData_SetBuildingFlag10, CGameData_SetBuildingFlag10);

}  // namespace s3re::game
