// A debug dump of a world table when the players' worlds disagree (execute_commands_net.cpp).

#include "game/call.h"
#include "game/framework/game_file.h"
#include "game/layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/format.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::size_t kPathBytes = 100;
constexpr std::size_t kTextBytes = 200;
constexpr std::uint32_t kWorldDump = 0;
constexpr std::uint32_t kPlayersDumped = 20;

template <typename... Args>
void Format(char* buffer, const char* format, Args... args) {
    msvc6::Sprintf(buffer, format, args...);
}

// The file name, the header line and the record size of a kind; false for an unknown kind.
bool PrepareHeader(const CGameData* world, std::uint32_t kind, char* path, char* text, std::uint32_t* recordSize) {
    struct Table {
        const GameText* file;
        const GameText* header;
        std::uint32_t recordSize;
    };
    static const Table kTables[] = {
        {&texts::kDumpWorldFile, &texts::kDumpWorldHeader, 0x18},
        {&texts::kDumpEconomyFile, &texts::kDumpEconomyHeader, 0x2e0},
        {&texts::kDumpTradeFile, &texts::kDumpTradeHeader, 0x5a},
        {&texts::kDumpPlayerFile, &texts::kDumpPlayerHeader, 0x148},
        {&texts::kDumpPileFile, &texts::kDumpPileHeader, 0x0e},
        {&texts::kDumpSettlerFile, &texts::kDumpSettlerHeader, 0x40},
        {&texts::kDumpBuildingFile, &texts::kDumpBuildingHeader, 0x3a},
    };
    if (kind >= sizeof(kTables) / sizeof(kTables[0])) {
        return false;
    }
    const std::uint32_t counts[] = {
        world->map_size,        world->area_high_water,    world->trade_high_water,   kPlayersDumped,
        world->pile_high_water, world->settler_high_water, world->building_high_water};
    Format(path, texts::kPercentS.c_str(), kTables[kind].file->c_str());
    *recordSize = kTables[kind].recordSize;
    Format(text, kTables[kind].header->c_str(), counts[kind]);
    return true;
}

// Every tile of the map_size square, outer index first (0x4ff944).
void DumpTiles(const CGameData* world, std::string* file, char* text) {
    for (std::uint32_t a = 0; a < world->map_size; ++a) {
        for (std::uint32_t b = 0; b < world->map_size; ++b) {
            const layout::Tile& t = world->tiles[a][b];
            Format(text, texts::kDumpTileLine.c_str(), a, b, static_cast<std::uint32_t>(t.settler),
                   static_cast<std::uint32_t>(t.object_number), static_cast<std::uint32_t>(t.height),
                   static_cast<std::uint32_t>(t.terrain), static_cast<std::uint32_t>(t.object),
                   static_cast<std::uint32_t>(t.owner), static_cast<std::uint32_t>(t.flags),
                   static_cast<std::uint32_t>(t.walk_region), static_cast<std::uint32_t>(t.resources),
                   static_cast<std::uint32_t>(t.traffic), static_cast<std::uint32_t>(t.area),
                   static_cast<std::uint32_t>(t.wide_region));
            *file += text;
        }
    }
}

// The bytes of a table, a line per record, numbered from the table's start (0x4ff89f).
void DumpBytes(std::string* file, char* text, const std::uint8_t* start, const std::uint8_t* end,
               std::uint32_t recordSize) {
    const auto count = static_cast<std::uint32_t>(end - start);
    Format(text, texts::kDumpFirstByte.c_str(), 0u, static_cast<std::uint32_t>(start[0]));
    *file += text;
    for (std::uint32_t i = 1; i < count; ++i) {
        if (i % recordSize == 0) {
            Format(text, texts::kDumpRecordStart.c_str(), i);
            *file += text;
        }
        Format(text, texts::kDumpByte.c_str(), static_cast<std::uint32_t>(start[i]));
        *file += text;
    }
}

}  // namespace

S3RE_METHOD(0x004ff6d0, CGameData::DumpTableToFile);

// Writes one of the world's tables (tiles, areas, trade, players, piles, settlers, buildings) as text to a debug file
// on drive D:, to find out why the players' games went out of sync.
void CGameData::DumpTableToFile(const std::uint8_t* start, const std::uint8_t* end, std::uint32_t kind) {
    char text[kTextBytes];
    char path[kPathBytes];
    std::memset(text, 0, sizeof(text));
    std::memset(path, 0, sizeof(path));
    std::uint32_t recordSize = 0;
    const std::uint32_t table = kind & 0xffff;
    PrepareHeader(this, table, path, text, &recordSize);
    framework::GameFile file;
    if (!file.Open(path, framework::GameFile::Mode::kWrite, true)) {
        return;
    }
    std::string lines = text;
    if (table != kWorldDump) {
        DumpBytes(&lines, text, start, end, recordSize);
    } else {
        DumpTiles(this, &lines, text);
    }
    file.Write(lines.data(), static_cast<std::uint32_t>(lines.size()));
}

}  // namespace s3re::game
