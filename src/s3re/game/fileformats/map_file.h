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

#include "game/class_types.h"
#include "game/framework/framework_layout.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::fileformats {

#pragma pack(push, 1)

// A WCValSkipListDict<unsigned int, V> (Watcom container library, the code
// of WCSkipNonTempBase at 0x60b9f0..0x60be60). Nodes are allocated as
// [key][value][forward pointers...] and pointed at their forward array, so
// a node's key is at node - 8 and its value at node - 4. The dictionary
// object ends with a key/value pair that the inlined find/insert code of
// the callers uses as the lookup argument.
struct SkipListDict {
    std::uint32_t vtable;            // +0x00
    std::uint32_t unk04;             // +0x04
    std::uint32_t header[20];        // +0x08 forward pointers of the header
    std::uint32_t allow_duplicates;  // +0x58
    std::uint32_t allocate;          // +0x5c allocator function or 0 (operator new)
    std::uint32_t deallocate;        // +0x60
    std::uint32_t max_levels;        // +0x64 1..20
    std::uint32_t probability_mask;  // +0x68 1 or 3
    std::int32_t top_level;          // +0x6c
    std::uint32_t header_ptr;        // +0x70 points at header
    std::uint32_t count;             // +0x74
    std::uint32_t key_slot;          // +0x78 the key/value pair passed to find and insert
    std::uint32_t value_slot;        // +0x7c
};
static_assert(offsetof(SkipListDict, header) == 0x08);
static_assert(offsetof(SkipListDict, allow_duplicates) == 0x58);
static_assert(offsetof(SkipListDict, top_level) == 0x6c);
static_assert(offsetof(SkipListDict, header_ptr) == 0x70);
static_assert(offsetof(SkipListDict, key_slot) == 0x78);
static_assert(offsetof(SkipListDict, value_slot) == 0x7c);
static_assert(sizeof(SkipListDict) == 0x80);

// The file stream of CMapFile (CMapFile + 8; code 0x4a55e0..0x4a5a70).
struct CMapFileStream {
    std::uint8_t rethrow;          // +0x00 constructor argument: rethrow caught CHResult errors
    std::uint8_t pad01[3];         // +0x01
    msvc6::ObjectBytes<framework::CWin32Handle> file;  // +0x04 Win32::CFile (vtable 0x65d9b8)
    std::uint32_t error;           // +0x10 0, or the error code of the caught exception

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Close();
    std::uint32_t GetSize();
    bool HasError();
    std::uint32_t Open(const s3re::msvc6::String* path, std::uint32_t mode);
    std::int32_t Read(void* buffer, std::uint32_t size);
    std::uint32_t Seek(std::int32_t offset, std::uint32_t origin);
    std::int32_t Write(const void* buffer, std::uint32_t size);
    // </generated methods>
};
static_assert(offsetof(CMapFileStream, file) == 0x04);
static_assert(offsetof(CMapFileStream, error) == 0x10);
static_assert(sizeof(CMapFileStream) == 0x14);

struct ChunkHeader;  // below

// Dirk::CMapFile (operator new 0x134 bytes; vtable 0x658770): a real C++
// virtual class (docs/virtual_classes_plan.md). Its vtable has one slot,
// the deleting destructor 0x4a5b20 (re/classes.json). The two Watcom
// dictionaries keep their own vtable words (SkipListDict, plain data until
// the Watcom templates convert).
struct CMapFile {
    S3RE_GAME_HEAP_OPERATORS
    explicit CMapFile(std::uint32_t rethrow);  // 0x4a5a70
    virtual ~CMapFile() noexcept(false);       // 0x4a5b50; slot 0: 0x4a5b20

    // vptr                      // +0x000
    std::uint8_t memory_only;    // +0x004 GetChunk never reads the file (SetMemoryOnly)
    std::uint8_t open;           // +0x005 set by Open, cleared by Close
    std::uint8_t pad06[2];       // +0x006
    CMapFileStream stream;       // +0x008
    msvc6::String path;          // +0x01c
    std::uint32_t mode;          // +0x02c kOpenRead / kOpenWrite / kOpenNoChecksum bits
    SkipListDict chunks;         // +0x030 key -> chunk buffer (header included)
    SkipListDict references;     // +0x0b0 key -> reference count
    std::uint32_t checksum;      // +0x130 stored checksum (read mode) or the one written

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t AddChunk(std::uint32_t type, std::uint32_t subIndex, const s3re::game::fileformats::ChunkHeader* data);
    void Close();
    s3re::game::fileformats::CMapFile* Construct(std::uint32_t rethrow);
    void Destruct();
    std::uint32_t GetChecksum();
    s3re::game::fileformats::ChunkHeader* GetChunk(std::uint32_t type, std::uint32_t subIndex);
    std::uint32_t GetError();
    void Open(const s3re::msvc6::String* path, std::uint32_t mode);
    std::uint32_t ReadPartySetup(std::uint32_t subIndex, s3re::watcom::VectorBase* parties, s3re::watcom::VectorBase* computers, std::uint8_t* hasComputer);
    std::uint32_t ReleaseChunk(std::uint32_t type, std::uint32_t subIndex);
    void SetMemoryOnly();
    void WriteChunk(std::uint32_t type, std::uint32_t subIndex, const s3re::game::fileformats::ChunkHeader* chunk);
    void WriteChunkData(std::uint32_t type, std::uint32_t subIndex, std::uint32_t size, const std::uint8_t* data);
    void WriteChunkWithTail(std::uint32_t type, std::uint32_t subIndex, const s3re::game::fileformats::ChunkHeader* chunk, std::uint32_t tailSize, const std::uint8_t* tail);
    // </generated methods>
};
static_assert(offsetof(CMapFile, memory_only) == 0x04);
static_assert(offsetof(CMapFile, stream) == 0x08);
static_assert(offsetof(CMapFile, path) == 0x1c);
static_assert(offsetof(CMapFile, mode) == 0x2c);
static_assert(offsetof(CMapFile, chunks) == 0x30);
static_assert(offsetof(CMapFile, references) == 0xb0);
static_assert(offsetof(CMapFile, checksum) == 0x130);
static_assert(sizeof(CMapFile) == 0x134);

// The 8-byte header in front of every chunk.
struct ChunkHeader {
    std::uint32_t key;   // subIndex << 16 | type
    std::uint32_t size;  // whole chunk, header included
};
static_assert(sizeof(ChunkHeader) == 8);

// Chunk 1: what a map is (re/file_formats.md, "Map chunks").
struct MapInfoChunk : ChunkHeader {
    std::uint32_t kind;         // +0x08 0 a map file, 1 (unknown), 2 a random map
    std::uint32_t slot_count;   // +0x0c players / start positions
    std::uint32_t start_goods;  // +0x10
    std::uint32_t unk14[3];
};
static_assert(sizeof(MapInfoChunk) == 0x20);

// Chunk 2: the header, then one record per player slot.
struct MapSlotRecord {
    std::uint32_t race;  // +0x00 probably; 0xff: any
    std::uint32_t start_x;
    std::uint32_t start_y;
    std::uint8_t unk0c[0x2d - 0x0c];
};
static_assert(sizeof(MapSlotRecord) == 0x2d);
struct MapSlotsChunk : ChunkHeader {
    MapSlotRecord slots[1];  // +0x08 variable length
};

// Chunk 3 (one per sub index): a team setup made with the map.
struct TeamSetupSlot {
    std::uint8_t party;  // 0xff: the slot is not used
    std::uint8_t type;   // 2: a computer player
};
struct MapTeamSetupChunk : ChunkHeader {
    char name[0x21];         // +0x08 zero-terminated
    TeamSetupSlot slots[1];  // +0x29 one per player slot (chunk 1's slot_count)
};
static_assert(offsetof(MapTeamSetupChunk, name) == 0x08);
static_assert(offsetof(MapTeamSetupChunk, slots) == 0x29);

// Chunks 11 and 12: the texts of a mission's briefing.
struct MapTextChunk : ChunkHeader {
    char text[1];  // +0x08 variable length, zero-terminated
};
static_assert(offsetof(MapTextChunk, text) == 0x08);

// Chunk 4: the map's preview picture.
struct MapPreviewChunk : ChunkHeader {
    std::uint32_t width;      // +0x08 256
    std::uint16_t pixels[1];  // +0x0c variable length, RGB555
};
static_assert(offsetof(MapPreviewChunk, pixels) == 0x0c);

// Chunk 5: what the random map generator starts from.
struct RandomMapChunk : ChunkHeader {
    std::uint32_t map_size;  // +0x08
    std::uint32_t field0c;   // +0x0c the map dialog's second dropdown
    std::uint32_t symmetry;  // +0x10
    std::uint32_t seed;      // +0x14
};
static_assert(sizeof(RandomMapChunk) == 0x18);

#pragma pack(pop)

// Open modes (CMapFile::Open, CMapFileStream::Open).
inline constexpr std::uint32_t kOpenRead = 1;
inline constexpr std::uint32_t kOpenWrite = 2;
inline constexpr std::uint32_t kOpenNoChecksum = 4;

// File types (CMapFile::Open).
inline constexpr std::uint32_t kFileTypeMap = 10;
inline constexpr std::uint32_t kFileTypeSaveGame = 11;

inline constexpr std::uint32_t ChunkKey(std::uint32_t type, std::uint32_t subIndex) {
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
inline constexpr std::uint32_t ChecksumStep(std::uint32_t checksum, std::uint32_t word) {
    return ((checksum << 1) ^ word) | (checksum >> 31);
}

}  // namespace s3re::game::fileformats

#include "game/fileformats/map_file_methods.h"

#include "game/fileformats/map_file_stream_methods.h"
