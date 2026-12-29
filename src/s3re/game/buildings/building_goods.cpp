// Per-building counters for the goods a building takes in.
//
// Building records: 0x3a bytes at world+0x1499e64 (+0x6 type, +0x21 a byte
// that is non-zero while the building is a construction site). A finished
// building takes up to three input goods, listed per building type in the
// table at 0x006a6824 in S3.EXE's data (3 int32 per type, e.g. type 31,
// the catapult workshop: goods 1, 11, 2); a construction site takes goods 1
// and 2 (boards and stones). Each input slot has two uint16 counters: +0x24/+0x26/
// +0x28 ("word 24") and +0x2a/+0x2c/+0x2e ("word 2A"); their meaning is not
// settled (stock and requested amount are likely).
//
// The slot of goods g in building b: on a construction site slot 0 if g == 1,
// slot 1 if g == 2; otherwise slot i if g == table[type][i] (first match).
// No slot: DebugLog("TROUBLE: illegal goodcheck N at building %u %u", g,
// type). Goods are compared as full 32-bit values.
//
// CGameData::BuildingInputWord2A (0x004df150): (building, goods) -> the
//   slot's word 2A, zero-extended; 0 if there is no slot. ret 8.
// CGameData::BuildingInputWord24 (0x004df220): the same for word 24.
//   ret 8.
// CGameData::SetBuildingInputWord2A (0x004df2f0): (building, goods, value):
//   sets the slot's word 2A to the low word of value; nothing if no slot.
//   ret 0xc (EAX = world + building*0x3a, which no caller reads).
// CGameData::SetBuildingInputWord24 (0x004df3c0): the same for word 24.
//   ret 0xc.
//
// Requests: area records (0x2e0 bytes at world+0xe145e8) keep, per goods
// type (36), the head of a list of buildings that want those goods (uint16
// at area +0x52 + goods*2); word 2A of the building's input slot links to
// the next building, word 24 holds the requested amount. The area is the
// one of the building's tile B (+0xa/+0xc, area word at tile +0x14).
//
// CGameData::AddBuildingGoodsRequest (0x004ddf30): (building, goods,
//   amount, condition): unless condition != 0 and the area's byte +0x245 +
//   condition is 0, or amount is 0: puts the building at the head of the
//   area's list for the goods (SetBuildingInputWord2A(building, goods, old
//   head); head = building) and sets the amount (SetBuildingInputWord24).
//   No caller reads EAX. ret 0x10.
// CGameData::RemoveBuildingFromAreaRequests (0x004def80): (building): for
//   finished harbours (0x21) and marketplaces (0x22), clears the 2 x 36 words at
//   area +0x9a and +0xe2 that equal the building; for all others, unlinks
//   the building from the area's 36 request lists (head or via the word 2A
//   of its predecessor, BuildingInputWord2A/SetBuildingInputWord2A; the
//   whole list is walked). EAX is a leftover: two callers (0x4dee20,
//   0x4deec0) tail-return it, and none of theirs reads it. ret 4.
// All thiscall (ECX = world).

#include "game/debug_log.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>

namespace s3re::game {

namespace {

using layout::Area;
using layout::Building;
using layout::kGoodsTypes;

constexpr int kNoSlot = -1;
constexpr int kInputSlots = 3;
constexpr std::uint32_t kBoards = Value(Good::Board);
constexpr std::uint32_t kStones = Value(Good::Stone);

// One of the two per-slot word arrays: "word 24" (input_amount) or "word 2A"
// (input_next).
using InputWords = std::uint16_t (Building::*)[3];
constexpr InputWords kWord24 = &Building::input_amount;
constexpr InputWords kWord2A = &Building::input_next;

// The input slot of `goods` (compared as 32-bit values): a construction site takes boards in slot 0 and
// stones in slot 1; a finished building the goods of its type's table (S3.EXE 0x6a6824), first match.
int InputSlot(const Building& record, std::uint32_t goods) {
    if (record.buildup != 0) {
        return goods == kBoards ? 0 : goods == kStones ? 1 : kNoSlot;
    }
    const std::int32_t* inputs = g_buildingInputGoods[Value(record.art)];
    for (int slot = 0; slot < kInputSlots; ++slot) {
        if (goods == static_cast<std::uint32_t>(inputs[slot])) {
            return slot;
        }
    }
    return kNoSlot;
}

std::uint32_t GetWord(CGameData* world, std::uint32_t building, std::uint32_t goods, InputWords words,
                      const GameText& trouble) {
    Building& record = world->buildings[building];
    const int slot = InputSlot(record, goods);
    if (slot == kNoSlot) {
        GameDebugLog(trouble, goods, static_cast<std::uint32_t>(record.art));
        return 0;
    }
    return (record.*words)[slot];
}

void SetWord(CGameData* world, std::uint32_t building, std::uint32_t goods, std::uint32_t value, InputWords words,
             const GameText& trouble) {
    Building& record = world->buildings[building];
    const int slot = InputSlot(record, goods);
    if (slot == kNoSlot) {
        GameDebugLog(trouble, goods, static_cast<std::uint32_t>(record.art));
    } else {
        (record.*words)[slot] = static_cast<std::uint16_t>(value);
    }
}

}  // namespace

using GetInputFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t building,
                                              std::uint32_t goods);

// Purpose: Every building takes in up to three kinds of goods (a construction site takes building
// materials). For one kind of goods, this reads the link to the next building in the area's 'wants
// these goods' list.
std::uint32_t __fastcall CGameData_BuildingInputWord2A(CGameData* world, void*, std::uint32_t building,
                                                       std::uint32_t goods) {
    return GetWord(world, building, goods, kWord2A, texts::kIllegalGoodCheck1);
}

// Purpose: For one kind of goods a building takes in, reads how many it has asked for.
std::uint32_t __fastcall CGameData_BuildingInputWord24(CGameData* world, void*, std::uint32_t building,
                                                       std::uint32_t goods) {
    return GetWord(world, building, goods, kWord24, texts::kIllegalGoodCheck2);
}

// Purpose: Sets the 'next building wanting these goods' link of one of a building's inputs (see
// BuildingInputWord2A).
void __fastcall CGameData_SetBuildingInputWord2A(CGameData* world, void*, std::uint32_t building,
                                                          std::uint32_t goods, std::uint32_t value) {
    SetWord(world, building, goods, value, kWord2A, texts::kIllegalGoodCheck3);
}

// Purpose: Sets how many of one kind of goods a building has asked for.
void __fastcall CGameData_SetBuildingInputWord24(CGameData* world, void*, std::uint32_t building,
                                                 std::uint32_t goods, std::uint32_t value) {
    SetWord(world, building, goods, value, kWord24, texts::kIllegalGoodCheck4);
}

S3RE_HOOK(0x004df150, CGameData_BuildingInputWord2A, decltype(&CGameData_BuildingInputWord2A), Original_CGameData_BuildingInputWord2A,
          CGameData_BuildingInputWord2A);
S3RE_HOOK(0x004df220, CGameData_BuildingInputWord24, decltype(&CGameData_BuildingInputWord24), Original_CGameData_BuildingInputWord24,
          CGameData_BuildingInputWord24);
S3RE_HOOK(0x004df2f0, CGameData_SetBuildingInputWord2A, decltype(&CGameData_SetBuildingInputWord2A), Original_CGameData_SetBuildingInputWord2A,
          CGameData_SetBuildingInputWord2A);
using SetInputFn = decltype(&CGameData_SetBuildingInputWord24);
S3RE_HOOK(0x004df3c0, CGameData_SetBuildingInputWord24, SetInputFn, Original_CGameData_SetBuildingInputWord24,
          CGameData_SetBuildingInputWord24);

namespace {

// The area of the building's tile B (door_x, door_y), with the original's
// 32-bit tile arithmetic.
std::uint32_t BuildingArea(CGameData* world, std::uint32_t building) {
    const Building& record = world->buildings[building];
    const std::uint32_t x = record.door_x;
    const std::uint32_t y = record.door_y;
    return TileAtOffset(world, TileOffset(x, y)).area;
}

// The head of the area's request list for the goods. The original computes
// its offset as 0xe145e8 + 0x52 + ((area * 0x170 + goods) * 2) in 32 bits;
// indexing gives the same address for any area and goods.
std::uint16_t& RequestHead(CGameData* world, std::uint32_t area, std::uint32_t goods) {
    return world->areas[area].requests_by_goods[goods];
}

}  // namespace

// Purpose: A building asks for goods: it is added to its area's list of buildings that want that kind of
// goods, together with the amount. Carriers serve these lists.
void __fastcall CGameData_AddBuildingGoodsRequest(CGameData* world, void*, std::uint32_t building,
                                                  std::uint32_t goods, std::uint32_t amount, std::uint32_t condition) {
    const std::uint32_t area = BuildingArea(world, building);
    if (condition != 0 && world->areas[area].condition_enabled[condition] == 0) {
        return;
    }
    if (amount == 0) {
        return;
    }
    std::uint16_t& head = RequestHead(world, area, goods);
    CGameData_SetBuildingInputWord2A(world, nullptr, building, goods, head);
    head = static_cast<std::uint16_t>(building);
    CGameData_SetBuildingInputWord24(world, nullptr, building, goods, amount);
}

// Purpose: Takes a building off all of its area's 'wants goods' lists (a finished harbour or marketplace
// off the area's two trade lists instead). Used when a building no longer needs goods or is removed.
void __fastcall CGameData_RemoveBuildingFromAreaRequests(CGameData* world, void*, std::uint32_t building) {
    const std::uint32_t area = BuildingArea(world, building);
    const Building& record = world->buildings[building];
    const BuildingType type = record.art;
    if ((type == BuildingType::Marketplace || type == BuildingType::Harbour) && record.buildup == 0) {
        Area& areaRecord = world->areas[area];
        for (std::uint32_t k = 0; k < kGoodsTypes; ++k) {
            for (std::uint16_t* words : {areaRecord.buildings_a, areaRecord.buildings_b}) {
                std::uint16_t& word = words[k];
                if (word == building) {
                    word = 0;
                }
            }
        }
        return;
    }
    for (std::uint32_t goods = 0; goods < kGoodsTypes; ++goods) {
        std::uint16_t& head = RequestHead(world, area, goods);
        std::uint32_t other = head;
        if (other == building) {
            head = static_cast<std::uint16_t>(CGameData_BuildingInputWord2A(world, nullptr, building, goods));
        } else if (other != 0) {
            do {
                if (CGameData_BuildingInputWord2A(world, nullptr, other, goods) == building) {
                    CGameData_SetBuildingInputWord2A(world, nullptr, other, goods,
                                                     CGameData_BuildingInputWord2A(world, nullptr, building, goods));
                }
                other = CGameData_BuildingInputWord2A(world, nullptr, other, goods);
            } while (other != 0);
        }
    }
}

using AddRequestFn = decltype(&CGameData_AddBuildingGoodsRequest);
S3RE_HOOK(0x004ddf30, CGameData_AddBuildingGoodsRequest, AddRequestFn, Original_CGameData_AddBuildingGoodsRequest,
          CGameData_AddBuildingGoodsRequest);
using RemoveRequestsFn = decltype(&CGameData_RemoveBuildingFromAreaRequests);
S3RE_HOOK(0x004def80, CGameData_RemoveBuildingFromAreaRequests, RemoveRequestsFn,
          Original_CGameData_RemoveBuildingFromAreaRequests, CGameData_RemoveBuildingFromAreaRequests);

// ---------------------------------------------------------------------------
// CGameData::GoodsRequestPriority (0x004ff380): (amount, coming) -> 64000 -
// 8000 * amount - 4000 * coming (32-bit). Called three times by
// UpdateEconomy with the amount (pile +0x1) and units on the way (+0x3) of a
// building's input pile, just before AddBuildingGoodsRequest, so probably
// the request's priority: the emptier the pile, the more urgent. ECX
// unused (overwritten). ret 8.
// ---------------------------------------------------------------------------

// Purpose: How urgently a building asks for more of an input good: high when its input pile is empty and
// nothing is on the way, lower for every unit there or coming (probably the request priority).
std::uint32_t __fastcall CGameData_GoodsRequestPriority(CGameData*, void*, std::uint32_t amount, std::uint32_t coming) {
    constexpr std::uint32_t kEmptyPriority = 64000;
    constexpr std::uint32_t kPerUnitThere = 8000;
    constexpr std::uint32_t kPerUnitComing = 4000;
    return kEmptyPriority - amount * kPerUnitThere - coming * kPerUnitComing;  // 32-bit wrap as in the original
}

using PriorityFn = decltype(&CGameData_GoodsRequestPriority);
S3RE_HOOK(0x004ff380, CGameData_GoodsRequestPriority, PriorityFn, Original_CGameData_GoodsRequestPriority,
          CGameData_GoodsRequestPriority);

}  // namespace s3re::game
