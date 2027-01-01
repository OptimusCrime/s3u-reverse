// Per-building counters for the goods a building takes in. A finished building takes up to three input goods, listed per
// building type in a table; a construction site takes boards and stones. Each input slot has two words: input_amount (the
// requested amount) and input_next.
//
// Requests: areas keep, per goods type, the head of a list of buildings that want those goods; input_next links to the next
// building. The area is the one of the building's door tile.

#include "game/debug_log.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/world.h"
#include "registration.h"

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

// The input slot of `goods`: a construction site takes boards in slot 0 and stones in slot 1; a finished building the goods of
// its type's table, first match.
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
        DebugLog(trouble, goods, static_cast<std::uint32_t>(record.art));
        return 0;
    }
    return (record.*words)[slot];
}

void SetWord(CGameData* world, std::uint32_t building, std::uint32_t goods, std::uint32_t value, InputWords words,
             const GameText& trouble) {
    Building& record = world->buildings[building];
    const int slot = InputSlot(record, goods);
    if (slot == kNoSlot) {
        DebugLog(trouble, goods, static_cast<std::uint32_t>(record.art));
    } else {
        (record.*words)[slot] = static_cast<std::uint16_t>(value);
    }
}

}  // namespace

// 0x4df150: Every building takes in up to three kinds of goods (a construction site takes building materials). For one
// kind of goods, this reads the link to the next building in the area's 'wants these goods' list.
std::uint32_t CGameData::BuildingInputWord2A(std::uint32_t building, std::uint32_t goods) {
    return GetWord(this, building, goods, kWord2A, texts::kIllegalGoodCheck1);
}

// 0x4df220: For one kind of goods a building takes in, reads how many it has asked for.
std::uint32_t CGameData::BuildingInputWord24(std::uint32_t building, std::uint32_t goods) {
    return GetWord(this, building, goods, kWord24, texts::kIllegalGoodCheck2);
}

// 0x4df2f0: Sets the 'next building wanting these goods' link of one of a building's inputs (see BuildingInputWord2A).
void CGameData::SetBuildingInputWord2A(std::uint32_t building, std::uint32_t goods, std::uint32_t value) {
    SetWord(this, building, goods, value, kWord2A, texts::kIllegalGoodCheck3);
}

// 0x4df3c0: Sets how many of one kind of goods a building has asked for.
void CGameData::SetBuildingInputWord24(std::uint32_t building, std::uint32_t goods, std::uint32_t value) {
    SetWord(this, building, goods, value, kWord24, texts::kIllegalGoodCheck4);
}

S3RE_METHOD(0x004df150, CGameData::BuildingInputWord2A);
S3RE_METHOD(0x004df220, CGameData::BuildingInputWord24);
S3RE_METHOD(0x004df2f0, CGameData::SetBuildingInputWord2A);
S3RE_METHOD(0x004df3c0, CGameData::SetBuildingInputWord24);

namespace {

// The area of the building's door tile.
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

// 0x4ddf30: A building asks for goods: it is added to its area's list of buildings that want that kind of goods,
// together with the amount. Carriers serve these lists.
void CGameData::AddBuildingGoodsRequest(std::uint32_t building, std::uint32_t goods, std::uint32_t amount,
                                        std::uint32_t condition) {
    const std::uint32_t area = BuildingArea(this, building);
    if (condition != 0 && areas[area].condition_enabled[condition] == 0) {
        return;
    }
    if (amount == 0) {
        return;
    }
    std::uint16_t& head = RequestHead(this, area, goods);
    SetBuildingInputWord2A(building, goods, head);
    head = static_cast<std::uint16_t>(building);
    SetBuildingInputWord24(building, goods, amount);
}

// 0x4def80: Takes a building off all of its area's 'wants goods' lists (a finished harbour or marketplace off the
// area's two trade lists instead). Used when a building no longer needs goods or is removed.
void CGameData::RemoveBuildingFromAreaRequests(std::uint32_t building) {
    const std::uint32_t area = BuildingArea(this, building);
    const Building& record = buildings[building];
    const BuildingType type = record.art;
    if ((type == BuildingType::Marketplace || type == BuildingType::Harbour) && record.buildup == 0) {
        Area& areaRecord = areas[area];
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
        std::uint16_t& head = RequestHead(this, area, goods);
        std::uint32_t other = head;
        if (other == building) {
            head = static_cast<std::uint16_t>(BuildingInputWord2A(building, goods));
        } else if (other != 0) {
            do {
                if (BuildingInputWord2A(other, goods) == building) {
                    SetBuildingInputWord2A(other, goods, BuildingInputWord2A(building, goods));
                }
                other = BuildingInputWord2A(other, goods);
            } while (other != 0);
        }
    }
}

S3RE_METHOD(0x004ddf30, CGameData::AddBuildingGoodsRequest);
S3RE_METHOD(0x004def80, CGameData::RemoveBuildingFromAreaRequests);

// The priority of a building's request for goods, by the units on its input pile and on the way there: the emptier the pile,
// the more urgent.

// 0x4ff380: How urgently a building asks for more of an input good: high when its input pile is empty and nothing is on
// the way, lower for every unit there or coming (probably the request priority).
std::uint32_t CGameData::GoodsRequestPriority(std::uint32_t amount, std::uint32_t coming) {
    constexpr std::uint32_t kEmptyPriority = 64000;
    constexpr std::uint32_t kPerUnitThere = 8000;
    constexpr std::uint32_t kPerUnitComing = 4000;
    return kEmptyPriority - amount * kPerUnitThere - coming * kPerUnitComing;  // (wraps)
}

S3RE_METHOD(0x004ff380, CGameData::GoodsRequestPriority);

}  // namespace s3re::game
