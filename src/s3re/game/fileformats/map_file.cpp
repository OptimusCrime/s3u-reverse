// Dirk::CMapFile, the chunk container of maps and savegames
// (Dirk\SaveGames.cpp; format in re/file_formats.md, layouts in map_file.h).
// All functions are thiscall (ECX = the CMapFile, or its stream at +8).
//
// CMapFileStream::HasError (0x004a5a60): () -> bool: error (+0x10) != 0.
// Dirk::CMapFile::SetMemoryOnly (0x004a60c0): () memory_only (+4) = 1.
// Dirk::CMapFile::GetError (0x004a60d0): () -> 0 for a memory-only file,
//   else the stream's error code (a tail jump to the folded getter
//   0x49f4d0 with ECX = the stream).
// Dirk::CMapFile::GetChecksum (0x004a6a30): () -> checksum (+0x130).
// Dirk::CMapFile::GetChunk (0x004a60f0): (type, subIndex) ret 8 -> the
//   decoded chunk (header included) or 0. A cached chunk gets its
//   reference count raised. Otherwise (unless memory-only) the chunks are
//   scanned from offset 8: read the 8-byte header, seek back over it, and
//   either read the whole chunk (operator new; "lpChunk" out of memory) or
//   seek past it; until an error, a short header read or the key. A short
//   chunk read frees the buffer and returns 0. A read chunk is decoded
//   (DecodeChunkData) and cached with reference count 1.
// Dirk::CMapFile::ReleaseChunk (0x004a6310): (type, subIndex) ret 8: lowers
//   the reference count; at 0 frees the buffer and removes the key from
//   both dictionaries. EAX: 0 if the key isn't cached, the address of the
//   count while it is above 0, else the last remove's result.
// Dirk::CMapFile::AddChunk (0x004a63f0): (type, subIndex, data) ret 12:
//   copies the chunk (size = data's header size, header included) into a
//   new buffer ("newchunk" out of memory). A cached key gets the new
//   buffer (the old one is freed) and its count raised; a new key is
//   inserted with count 1 (first into the counts, then into the buffers).
//   EAX: the address of the buffer slot, or the second insert's result.
//
// The chunk cache is two dictionaries (map_file.h); every entry that is
// put in draws from rand() (containers/dictionary.h).

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "system/files.h"

#include "game/debug_log.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstring>

namespace s3re::game {

// Our replacements called here.
void Win32_ThrowOutOfMemory(const char* text, const char* file,
                            std::int32_t line);  // framework/win32_errors.cpp

using fileformats::ChunkHeader;
using fileformats::CMapFile;
using fileformats::CMapFileStream;

namespace fileformats {

void DecodeChunkData(std::uint8_t* data, std::uint32_t size, std::uint8_t key) {
    // 0x4a6263..0x4a629b. The counter's sign bit (reached after about 10.9
    // million bytes) is ORed into the key as 0xff.
    std::uint32_t counter = 0x628;
    for (std::uint32_t i = sizeof(ChunkHeader); i < size; ++i) {
        const std::uint8_t plain = static_cast<std::uint8_t>(data[i] ^ key);
        data[i] = plain;
        const std::uint8_t carry = (counter & 0x80000000u) != 0 ? 0xff : 0;
        key = static_cast<std::uint8_t>((key << 1 ^ plain) | carry);
        counter += 0xc5;
    }
}

}  // namespace fileformats

namespace {

// The CMapFileStream members GetChunk calls.

std::int32_t StreamRead(CMapFileStream* stream, void* buffer, std::uint32_t size) { return stream->Read(buffer, size); }

void StreamSeek(CMapFileStream* stream, std::int32_t offset, std::uint32_t origin) { stream->Seek(offset, origin); }

bool StreamHasError(CMapFileStream* stream) { return stream->HasError(); }

constexpr std::int32_t kGetChunkLine = 395;  // 0x18b
constexpr std::int32_t kAddChunkLine = 465;  // 0x1d1

// 0x4a619d..0x4a6251: scans the file's chunks for `key` and reads the
// matching chunk (header included); null if it isn't there or the read
// came up short.
ChunkHeader* ReadChunkFromFile(CMapFileStream* stream, std::uint32_t key) {
    constexpr std::int32_t kFirstChunk = 8;  // after the checksum and the file type
    StreamSeek(stream, kFirstChunk, kSeekFromStart);
    void* buffer = nullptr;
    ChunkHeader header;
    std::int32_t headerBytes = 0;
    do {
        headerBytes = StreamRead(stream, &header.key, 4);
        headerBytes += StreamRead(stream, &header.size, 4);
        StreamSeek(stream, -headerBytes, kSeekFromHere);
        if (headerBytes != sizeof(ChunkHeader)) {
            continue;  // the loop condition ends the scan
        }
        if (header.key != key) {
            StreamSeek(stream, static_cast<std::int32_t>(header.size), kSeekFromHere);
            continue;
        }
        buffer = msvc6::GameOperatorNew(header.size);
        if (buffer == nullptr) {
            Win32_ThrowOutOfMemory(texts::kChunkName.c_str(), texts::kSaveGamesFile.c_str(), kGetChunkLine);
        }
        if (static_cast<std::uint32_t>(StreamRead(stream, buffer, header.size)) != header.size) {
            msvc6::GameOperatorDelete(buffer);
            buffer = nullptr;
        }
    } while (!StreamHasError(stream) && headerBytes == sizeof(ChunkHeader) && header.key != key);
    if (buffer != nullptr) {
        fileformats::DecodeChunkData(static_cast<std::uint8_t*>(buffer), header.size, static_cast<std::uint8_t>(key));
    }
    return static_cast<ChunkHeader*>(buffer);
}

}  // namespace

// Purpose: tells whether a read, write or seek of a map or savegame file
// failed (the chunk scan stops then).
bool fileformats::CMapFileStream::HasError() { return error != 0; }

// Purpose: marks a map file as living in memory only (the random map
// dialog builds its chunks with AddChunk), so chunk lookups never read a
// file.
void fileformats::CMapFile::SetMemoryOnly() { memory_only = 1; }

// Purpose: the error code of the last file operation (0 when it worked);
// the menus and the loaders check it after opening a map or savegame.
std::uint32_t fileformats::CMapFile::GetError() {
    if (memory_only != 0) {
        return 0;
    }
    return stream.error;
}

// Purpose: the checksum stored in the file, probably compared between the
// players of a network game to make sure everyone has the same map.
std::uint32_t fileformats::CMapFile::GetChecksum() { return checksum; }

// Purpose: gives the loaders one chunk of a map or savegame (terrain,
// settlers, buildings, ...), decoded, from the cache or from the file.
ChunkHeader* fileformats::CMapFile::GetChunk(std::uint32_t type, std::uint32_t subIndex) {
    const std::uint32_t key = fileformats::ChunkKey(type, subIndex);
    if (std::int32_t* const count = references.Find(key); count != nullptr) {
        // 0x4a6132: cached: one more reference.
        ++*count;
        return static_cast<ChunkHeader*>(chunks.ValueOf(key));
    }
    if (memory_only != 0) {
        return nullptr;
    }
    // The decoding key is the low byte of the type argument (0x4a625f).
    ChunkHeader* buffer = ReadChunkFromFile(&stream, key);
    if (buffer == nullptr) {
        return nullptr;
    }
    chunks.ValueOf(key) = buffer;
    references.ValueOf(key) = 1;
    return buffer;
}

// Purpose: the loaders hand a chunk back when they are done with it; the
// last release frees it.
std::uint32_t fileformats::CMapFile::ReleaseChunk(std::uint32_t type, std::uint32_t subIndex) {
    const std::uint32_t key = fileformats::ChunkKey(type, subIndex);
    std::int32_t* const count = references.Find(key);
    if (count == nullptr) {
        return 0;
    }
    --*count;
    if (*count != 0) {
        return 1;
    }
    msvc6::GameOperatorDelete(chunks.ValueOf(key));
    chunks.Remove(key);
    return references.Remove(key) ? 1 : 0;
}

// Purpose: puts a chunk that exists only in memory into the cache (the
// random map dialog adds its parameters this way).
void fileformats::CMapFile::AddChunk(std::uint32_t type, std::uint32_t subIndex, const ChunkHeader* data) {
    const std::uint32_t size = data->size;
    const std::uint32_t key = fileformats::ChunkKey(type, subIndex);
    void* const buffer = msvc6::GameOperatorNew(size);
    if (buffer == nullptr) {
        Win32_ThrowOutOfMemory(texts::kNewChunkName.c_str(), texts::kSaveGamesFile.c_str(), kAddChunkLine);
    }
    std::memcpy(buffer, data, size);
    if (!references.Contains(key)) {
        // 0x4a6509: a new key, with one reference.
        references.Insert(key, 1);
        chunks.Insert(key, buffer);
        return;
    }
    // 0x4a6472: replace the cached buffer and add a reference.
    msvc6::GameOperatorDelete(chunks.ValueOf(key));
    ++references.ValueOf(key);
    chunks.ValueOf(key) = buffer;
}

S3RE_METHOD(0x004a5a60, fileformats::CMapFileStream::HasError);
S3RE_METHOD(0x004a60c0, fileformats::CMapFile::SetMemoryOnly);
S3RE_METHOD(0x004a60d0, fileformats::CMapFile::GetError);
S3RE_METHOD(0x004a6a30, fileformats::CMapFile::GetChecksum);
S3RE_METHOD(0x004a60f0, fileformats::CMapFile::GetChunk);
S3RE_METHOD(0x004a6310, fileformats::CMapFile::ReleaseChunk);
S3RE_METHOD(0x004a63f0, fileformats::CMapFile::AddChunk);

}  // namespace s3re::game
