#pragma once

// Dirk::CMapFile (Dirk\SaveGames.cpp): the container of maps (.map, file
// type 10) and savegames (.sav/.mps, type 11). Format and call trees:
// re/file_formats.md.
//
//   +0 checksum   over the dwords from offset 8 to the end
//   +4 file type
//   +8 chunks:    [key = subIndex << 16 | type][size incl. this header][data]
//                 the data XORed with a rolling key (DecodeChunkData)
//
// The layouts below mirror the original objects (packed, offsets asserted).

#include "containers/dictionary.h"
#include "containers/vector.h"
#include "game/class_types.h"
#include "game/framework/framework_layout.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace s3re::game::fileformats {

// The file stream of CMapFile (CMapFile + 8; code 0x4a55e0..0x4a5a70).
struct CMapFileStream {
    explicit CMapFileStream(std::uint32_t rethrow);  // 0x4a55e0

    std::uint8_t rethrow;  // constructor argument: rethrow caught CHResult errors
    std::uint8_t pad01[3];
    framework::CFile file;
    std::uint32_t error;  // 0, or the error code of the caught exception

    void Close();
    std::uint32_t GetSize();
    bool HasError();
    void Open(const std::string* path, std::uint32_t mode);
    std::int32_t Read(void* buffer, std::uint32_t size);
    void Seek(std::int32_t offset, std::uint32_t origin);
    void Write(const void* buffer, std::uint32_t size);
};

struct ChunkHeader;  // below

struct CMapFile {
    explicit CMapFile(std::uint32_t rethrow);  // 0x4a5a70
    virtual ~CMapFile() noexcept(false);       // 0x4a5b50

    // GetChunk never reads the file (SetMemoryOnly)
    std::uint8_t memory_only;  // GetChunk never reads the file (SetMemoryOnly)
    std::uint8_t open;         // set by Open, cleared by Close
    std::uint8_t pad06[2];
    CMapFileStream stream;
    std::string path;
    std::uint32_t mode;  // kOpenRead / kOpenWrite / kOpenNoChecksum bits
    containers::Dictionary<std::uint32_t, std::vector<std::uint8_t>> chunks;  // key -> chunk (header included)
    containers::Dictionary<std::uint32_t, std::int32_t> references;           // key -> reference count
    std::uint32_t checksum;  // stored checksum (read mode) or the one written

    void Close();
    std::uint32_t GetChecksum();
    std::uint32_t GetError();
    void Open(const std::string* path, std::uint32_t mode);
    void ReadPartySetup(std::uint32_t subIndex, containers::Vector<int>& parties, containers::Vector<int>& computers,
                        std::uint8_t* hasComputer);
    void WriteChunk(std::uint32_t type, std::uint32_t subIndex, const ChunkHeader* chunk);
    void WriteChunkData(std::uint32_t type, std::uint32_t subIndex, std::uint32_t size, const std::uint8_t* data);
    void WriteChunkWithTail(std::uint32_t type, std::uint32_t subIndex, const ChunkHeader* chunk,
                            std::uint32_t tailSize, const std::uint8_t* tail);

    void AddChunk(std::uint32_t type, std::uint32_t subIndex, const ChunkHeader* data);
    ChunkHeader* GetChunk(std::uint32_t type, std::uint32_t subIndex);
    bool ReleaseChunk(std::uint32_t type, std::uint32_t subIndex);
    void SetMemoryOnly();

    // Ours, for file_check.h: they leave the cache alone.
    std::map<std::uint32_t, std::uint32_t> ChunkSizes();  // key -> size, as GetChunk finds them
    std::vector<std::uint8_t> CopyOfChunk(std::uint32_t type, std::uint32_t subIndex);  // empty: it isn't there
};

// The 8-byte header in front of every chunk.
struct ChunkHeader {
    std::uint32_t key;   // subIndex << 16 | type
    std::uint32_t size;  // whole chunk, header included
};
static_assert(sizeof(ChunkHeader) == 8);

// Whether the file has the chunk, and no shorter than `Chunk` (S3.EXE reads a shorter one past its end).
template <typename Chunk>
bool IsWholeChunk(const Chunk* chunk) {
    return chunk != nullptr && chunk->size >= sizeof(Chunk);
}

// Chunk 1: what a map is (re/file_formats.md, "Map chunks").
struct MapInfoChunk : ChunkHeader {
    std::uint32_t kind;        // 0 a map file, 1 (unknown), 2 a random map
    std::uint32_t slot_count;  // players / start positions
    std::uint32_t start_goods;
    std::uint32_t unk14[3];
};
static_assert(sizeof(MapInfoChunk) == 0x20);

// Chunk 2: the header, then one record per player slot.
#pragma pack(push, 1)
struct MapSlotRecord {
    std::uint32_t race;  // probably; 0xff: any
    std::uint32_t start_x;
    std::uint32_t start_y;
    std::uint8_t unk0c[0x2d - 0x0c];
};
#pragma pack(pop)
static_assert(sizeof(MapSlotRecord) == 0x2d);
#pragma pack(push, 1)
struct MapSlotsChunk : ChunkHeader {
    MapSlotRecord slots[1];  // variable length
};
#pragma pack(pop)

// Chunk 3 (one per sub index): a team setup made with the map.
struct TeamSetupSlot {
    std::uint8_t party;  // 0xff: the slot is not used
    std::uint8_t type;   // 2: a computer player
};
#pragma pack(push, 1)
struct MapTeamSetupChunk : ChunkHeader {
    char name[0x21];         // zero-terminated
    TeamSetupSlot slots[1];  // one per player slot (chunk 1's slot_count)
};
#pragma pack(pop)
static_assert(offsetof(MapTeamSetupChunk, name) == 0x08);
static_assert(offsetof(MapTeamSetupChunk, slots) == 0x29);

// Chunks 11 and 12: the texts of a mission's briefing.
#pragma pack(push, 1)
struct MapTextChunk : ChunkHeader {
    char text[1];  // variable length, zero-terminated
};
#pragma pack(pop)
static_assert(offsetof(MapTextChunk, text) == 0x08);

// Chunk 4: the map's preview picture.
#pragma pack(push, 1)
struct MapPreviewChunk : ChunkHeader {
    std::uint32_t width;      // 256
    std::uint16_t pixels[1];  // variable length, RGB555
};
#pragma pack(pop)
static_assert(offsetof(MapPreviewChunk, pixels) == 0x0c);

// Chunk 5: what the random map generator starts from.
struct RandomMapChunk : ChunkHeader {
    std::uint32_t map_size;
    std::uint32_t field0c;  // the map dialog's second dropdown
    std::uint32_t symmetry;
    std::uint32_t seed;
};
static_assert(sizeof(RandomMapChunk) == 0x18);

// Open modes (CMapFile::Open, CMapFileStream::Open).
inline constexpr std::uint32_t kOpenRead = 1;
inline constexpr std::uint32_t kOpenWrite = 2;
inline constexpr std::uint32_t kOpenNoChecksum = 4;

// File types (CMapFile::Open).
inline constexpr std::uint32_t kFileTypeMap = 10;
inline constexpr std::uint32_t kFileTypeSaveGame = 11;

constexpr std::uint32_t ChunkKey(std::uint32_t type, std::uint32_t subIndex) {
    return (subIndex & 0xffff) << 16 | (type & 0xffff);
}

// The rolling XOR of the chunk data (GetChunk 0x4a6263..0x4a629b): `key`
// starts at the chunk type's low byte and takes each decoded byte in.
void DecodeChunkData(std::uint8_t* data, std::uint32_t size, std::uint8_t key);

// The rolling XOR of the write path (WriteChunk 0x4a659b..0x4a65c4), the
// inverse of DecodeChunkData: bytes begin..end-1 with the key starting at
// the chunk type's low byte and the counter at `counter` (0x628 from the
// chunk start, 0x18a for WriteChunkData's payload).
void EncodeChunkData(std::uint8_t* data, std::uint32_t begin, std::uint32_t end, std::uint8_t key,
                     std::uint32_t counter);

// The file checksum step (Open 0x4a5e96..0x4a5ead): rotate left by one,
// with the XOR applied before the carried-in bit is ORed in.
constexpr std::uint32_t ChecksumStep(std::uint32_t checksum, std::uint32_t word) {
    return ((checksum << 1) ^ word) | (checksum >> 31);
}

}  // namespace s3re::game::fileformats
