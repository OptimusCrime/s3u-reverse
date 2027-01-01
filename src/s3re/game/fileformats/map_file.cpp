// The chunk container of maps and savegames (Dirk::CMapFile, map_file.h; format in re/file_formats.md): looking chunks
// up. The chunks read so far are kept in two dictionaries; every entry that is put in draws from rand()
// (containers/dictionary.h).

#include "game/framework/win32_errors.h"
#include "game/fileformats/map_file.h"
#include "system/files.h"

#include "game/debug_log.h"
#include "game/texts.h"
#include "registration.h"

#include <cstring>
#include <vector>
#include <utility>

namespace s3re::game {

using fileformats::ChunkHeader;
using fileformats::CMapFileStream;

namespace fileformats {

void DecodeChunkData(std::uint8_t* data, std::uint32_t size, std::uint8_t key) {
    // The counter's sign bit (reached after about 10.9 million bytes) is ORed into the key as 0xff (0x4a6263).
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

constexpr std::int32_t kFirstChunk = 8;  // after the checksum and the file type

std::int32_t StreamRead(CMapFileStream* stream, void* buffer, std::uint32_t size) { return stream->Read(buffer, size); }

void StreamSeek(CMapFileStream* stream, std::int32_t offset, std::uint32_t origin) { stream->Seek(offset, origin); }

bool StreamHasError(CMapFileStream* stream) { return stream->HasError(); }

ChunkHeader* HeaderOf(std::vector<std::uint8_t>& chunk) { return reinterpret_cast<ChunkHeader*>(chunk.data()); }

// Whether a chunk can have this size. The original steps on by whatever stands there: it never comes to an end with 0
// (or a step backwards), and hands out a chunk shorter than its header. Here the file ends at such a chunk.
bool IsChunkSize(std::uint32_t size) { return size >= sizeof(ChunkHeader) && size <= 0x7fffffffu; }

// Scans the file's chunks for `key` and reads the matching chunk (header included); empty if it isn't there or the read
// came up short (0x4a619d).
std::vector<std::uint8_t> ReadChunkFromFile(CMapFileStream* stream, std::uint32_t key) {
    StreamSeek(stream, kFirstChunk, kSeekFromStart);
    std::vector<std::uint8_t> buffer;
    ChunkHeader header;
    std::int32_t headerBytes = 0;
    do {
        headerBytes = StreamRead(stream, &header.key, 4);
        headerBytes += StreamRead(stream, &header.size, 4);
        StreamSeek(stream, -headerBytes, kSeekFromHere);
        if (headerBytes != sizeof(ChunkHeader)) {
            continue;  // the loop condition ends the scan
        }
        if (!IsChunkSize(header.size)) {
            break;
        }
        if (header.key != key) {
            StreamSeek(stream, static_cast<std::int32_t>(header.size), kSeekFromHere);
            continue;
        }
        if (header.size > stream->GetSize()) {
            break;
        }
        buffer.resize(header.size);
        if (static_cast<std::uint32_t>(StreamRead(stream, buffer.data(), header.size)) != header.size) {
            buffer.clear();
        }
    } while (!StreamHasError(stream) && headerBytes == sizeof(ChunkHeader) && header.key != key);
    if (!buffer.empty()) {
        fileformats::DecodeChunkData(buffer.data(), header.size, static_cast<std::uint8_t>(key));
    }
    return buffer;
}

}  // namespace

// Tells whether a read, write or seek of a map or savegame file failed (the chunk scan stops then).
bool fileformats::CMapFileStream::HasError() { return error != 0; }

// Marks a map file as living in memory only (the random map dialog builds its chunks with AddChunk), so chunk lookups
// never read a file.
void fileformats::CMapFile::SetMemoryOnly() { memory_only = 1; }

// The error code of the last file operation (0 when it worked); the menus and the loaders check it after opening a map
// or savegame.
std::uint32_t fileformats::CMapFile::GetError() {
    if (memory_only != 0) {
        return 0;
    }
    return stream.error;
}

// The checksum stored in the file, probably compared between the players of a network game to make sure everyone has
// the same map.
std::uint32_t fileformats::CMapFile::GetChecksum() { return checksum; }

// Gives the loaders one chunk of a map or savegame (terrain, settlers, buildings, ...), header included and decoded,
// from the cache (its reference count goes up) or from the file; null if it isn't there or can't be read.
ChunkHeader* fileformats::CMapFile::GetChunk(std::uint32_t type, std::uint32_t subIndex) {
    const std::uint32_t key = fileformats::ChunkKey(type, subIndex);
    if (std::int32_t* const count = references.Find(key); count != nullptr) {
        // 0x4a6132: cached: one more reference.
        ++*count;
        return HeaderOf(chunks.ValueOf(key));
    }
    if (memory_only != 0) {
        return nullptr;
    }
    // The decoding key is the low byte of the type.
    std::vector<std::uint8_t> read = ReadChunkFromFile(&stream, key);
    if (read.empty()) {
        return nullptr;
    }
    std::vector<std::uint8_t>& chunk = chunks.ValueOf(key);
    chunk = std::move(read);
    references.ValueOf(key) = 1;
    return HeaderOf(chunk);
}

std::map<std::uint32_t, std::uint32_t> fileformats::CMapFile::ChunkSizes() {
    std::map<std::uint32_t, std::uint32_t> sizes;
    if (memory_only != 0) {
        for (const auto& [key, chunk] : chunks) {
            sizes.emplace(key, static_cast<std::uint32_t>(chunk.size()));
        }
        return sizes;
    }
    const std::uint32_t fileSize = stream.GetSize();
    std::uint64_t position = kFirstChunk;
    ChunkHeader header;
    while (!stream.HasError() && position + sizeof(header) <= fileSize) {
        stream.Seek(static_cast<std::int32_t>(position), kSeekFromStart);
        if (stream.Read(&header, sizeof(header)) != sizeof(header) || !IsChunkSize(header.size)) {
            break;
        }
        position += header.size;
        if (position <= fileSize) {
            sizes.emplace(header.key, header.size);  // (of two with the same key the first one counts)
        }
    }
    return sizes;
}

std::vector<std::uint8_t> fileformats::CMapFile::CopyOfChunk(std::uint32_t type, std::uint32_t subIndex) {
    const std::uint32_t key = fileformats::ChunkKey(type, subIndex);
    if (references.Contains(key)) {
        return chunks.ValueOf(key);
    }
    return memory_only != 0 ? std::vector<std::uint8_t>() : ReadChunkFromFile(&stream, key);
}

// The loaders hand a chunk back when they are done with it; the last release frees it. The result is 0 when the chunk
// isn't cached; nobody uses it.
bool fileformats::CMapFile::ReleaseChunk(std::uint32_t type, std::uint32_t subIndex) {
    const std::uint32_t key = fileformats::ChunkKey(type, subIndex);
    std::int32_t* const count = references.Find(key);
    if (count == nullptr) {
        return false;
    }
    --*count;
    if (*count != 0) {
        return true;
    }
    chunks.Remove(key);
    return references.Remove(key);
}

// Puts a copy of a chunk that exists only in memory into the cache (the random map dialog adds its parameters this
// way); one that is cached already is replaced and its reference count goes up.
void fileformats::CMapFile::AddChunk(std::uint32_t type, std::uint32_t subIndex, const ChunkHeader* data) {
    const std::uint32_t size = data->size;
    const std::uint32_t key = fileformats::ChunkKey(type, subIndex);
    const auto* const bytes = reinterpret_cast<const std::uint8_t*>(data);
    std::vector<std::uint8_t> chunk(bytes, bytes + size);
    if (!references.Contains(key)) {
        // 0x4a6509: a new key, with one reference.
        references.Insert(key, 1);
        chunks.Insert(key, std::move(chunk));
        return;
    }
    // 0x4a6472: replace the cached buffer and add a reference.
    ++references.ValueOf(key);
    chunks.ValueOf(key) = std::move(chunk);
}

S3RE_METHOD(0x004a5a60, fileformats::CMapFileStream::HasError);
S3RE_METHOD(0x004a60c0, fileformats::CMapFile::SetMemoryOnly);
S3RE_METHOD(0x004a60d0, fileformats::CMapFile::GetError);
S3RE_METHOD(0x004a6a30, fileformats::CMapFile::GetChecksum);
S3RE_METHOD(0x004a60f0, fileformats::CMapFile::GetChunk);
S3RE_METHOD(0x004a6310, fileformats::CMapFile::ReleaseChunk);
S3RE_METHOD(0x004a63f0, fileformats::CMapFile::AddChunk);

}  // namespace s3re::game
