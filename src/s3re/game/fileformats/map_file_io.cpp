// Opening and closing a map or savegame file, and writing chunks (format in re/file_formats.md, layouts in map_file.h).

#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "system/files.h"

#include "game/debug_log.h"
#include "game/texts.h"
#include "registration.h"

#include <cstring>
#include <new>
#include <string>
#include <vector>

namespace s3re::game {

using fileformats::ChunkHeader;
using fileformats::CMapFileStream;

namespace fileformats {

void EncodeChunkData(std::uint8_t* data, std::uint32_t begin, std::uint32_t end, std::uint8_t key,
                     std::uint32_t counter) {
    // The inverse of DecodeChunkData (0x4a659b).
    for (std::uint32_t i = begin; i < end; ++i) {
        const std::uint8_t plain = data[i];
        data[i] = static_cast<std::uint8_t>(plain ^ key);
        const std::uint8_t carry = (counter & 0x80000000u) != 0 ? 0xff : 0;
        key = static_cast<std::uint8_t>((key << 1 ^ plain) | carry);
        counter += 0xc5;
    }
}

}  // namespace fileformats

namespace {

constexpr std::uint32_t kInvalidArgument = 0x80070057;  // E_INVALIDARG
constexpr std::uint32_t kStreamModeReadWrite = 3;
constexpr std::uint32_t kChecksumStart = 8;           // after the checksum and the file type
constexpr std::uint32_t kChecksumBlock = 256 * 1024;  // 0x40000 bytes per read
constexpr std::uint32_t kEncodeCounter = 0x628;       // as GetChunk's decoding
constexpr std::uint32_t kDataEncodeCounter = 0x18a;   // WriteChunkData: counted from the payload

std::int32_t StreamRead(CMapFileStream* stream, void* buffer, std::uint32_t size) { return stream->Read(buffer, size); }

void StreamWrite(CMapFileStream* stream, const void* buffer, std::uint32_t size) { stream->Write(buffer, size); }

void StreamSeek(CMapFileStream* stream, std::int32_t offset, std::uint32_t origin) { stream->Seek(offset, origin); }

void StreamClose(CMapFileStream* stream) { stream->Close(); }

std::int32_t StreamGetSize(CMapFileStream* stream) { return static_cast<std::int32_t>(stream->GetSize()); }

void SetStreamError(CMapFileStream* stream, std::uint32_t error) { stream->error = error; }

// 0x4a5e4c..0x4a5ebe (Open) and 0x4a6003..0x4a6073 (Close): the checksum
// of the file from offset 8, read in blocks of 0x40000 bytes; seeks back
// to the start afterwards. `buffer` holds kChecksumBlock bytes.
std::uint32_t ChecksumFile(CMapFileStream* stream, std::uint32_t* buffer) {
    const std::int32_t size = StreamGetSize(stream);
    StreamSeek(stream, static_cast<std::int32_t>(kChecksumStart), kSeekFromStart);
    std::uint32_t checksum = 0;
    for (std::int32_t position = kChecksumStart; position < size;) {
        std::uint32_t block = static_cast<std::uint32_t>(size - position);
        if (block >= kChecksumBlock) {
            block = kChecksumBlock;
        }
        StreamRead(stream, buffer, kChecksumBlock);  // always a whole block
        position += static_cast<std::int32_t>(block);
        for (std::uint32_t i = 0; i < block / 4; ++i) {
            checksum = fileformats::ChecksumStep(checksum, buffer[i]);
        }
    }
    StreamSeek(stream, 0, kSeekFromStart);
    return checksum;
}

}  // namespace

namespace fileformats {

// The constructor (0x4a5a70).
CMapFile::CMapFile(std::uint32_t rethrow) : memory_only(0), open(0), stream(rethrow), checksum(0) {}

// The destructor (0x4a5b50).
CMapFile::~CMapFile() noexcept(false) {
    if (open != 0) {
        Close();
    }
}

}  // namespace fileformats

// Opens a map or savegame for reading (checking its file type and, without kOpenNoChecksum, its checksum) or creates a
// savegame for writing (checksum and type first, the checksum filled in by Close). What is wrong with the file shows in
// GetError. A wrong file type closes the stream, but the checksum is still tried, as in the original.
void fileformats::CMapFile::Open(const std::string* path, std::uint32_t mode) {
    this->path = *path;
    open = 1;
    this->mode = mode;
    CMapFileStream* stream = &this->stream;
    if ((mode & fileformats::kOpenRead) != 0) {
        stream->Open(path, mode);
        StreamRead(stream, &checksum, 4);
        std::uint32_t fileType = 0;
        StreamRead(stream, &fileType, 4);
        if (fileType != fileformats::kFileTypeMap && fileType != fileformats::kFileTypeSaveGame) {
            DebugLog(texts::kInvalidFileType, fileType, fileformats::kFileTypeSaveGame);
            StreamClose(stream);
            SetStreamError(stream, kInvalidArgument);
        }
        if ((mode & fileformats::kOpenNoChecksum) != 0) {
            return;
        }
        static_assert(kChecksumBlock % 4 == 0);
        std::uint32_t buffer[kChecksumBlock / 4] = {};
        if (ChecksumFile(stream, buffer) != checksum) {
            StreamClose(stream);
            SetStreamError(stream, kInvalidArgument);
        }
        return;
    }
    if ((mode & fileformats::kOpenWrite) != 0) {
        stream->Open(path, kStreamModeReadWrite);
        const std::uint32_t fileType = fileformats::kFileTypeSaveGame;
        StreamWrite(stream, &checksum, 4);
        StreamWrite(stream, &fileType, 4);
    }
}

// Closes a map or savegame file: drops the cached chunks and, for a savegame being written, stores its checksum.
void fileformats::CMapFile::Close() {
    // Free every cached chunk buffer (0x4a5f94).
    chunks.Clear();
    references.Clear();
    if (mode == fileformats::kOpenWrite) {
        std::uint32_t buffer[kChecksumBlock / 4] = {};
        const std::uint32_t checksum = ChecksumFile(&stream, buffer);
        StreamWrite(&stream, &checksum, 4);
    }
    StreamClose(&stream);
    memory_only = 0;
    this->checksum = 0;
    open = 0;
}

// Appends a chunk the caller built (header included) to a savegame being written.
void fileformats::CMapFile::WriteChunk(std::uint32_t type, std::uint32_t /*subIndex*/, const ChunkHeader* chunk) {
    const std::uint32_t size = chunk->size;
    std::vector<std::uint8_t> buffer(size);
    std::memcpy(buffer.data(), chunk, size);
    fileformats::EncodeChunkData(buffer.data(), sizeof(ChunkHeader), size, static_cast<std::uint8_t>(type),
                                 kEncodeCounter);
    StreamSeek(&stream, 0, kSeekFromEnd);
    StreamWrite(&stream, buffer.data(), size);
}

// Appends a chunk made of a header part and a separate tail (probably for chunks whose last part lives elsewhere) to a
// savegame.
void fileformats::CMapFile::WriteChunkWithTail(std::uint32_t type, std::uint32_t /*subIndex*/, const ChunkHeader* chunk,
                                               std::uint32_t tailSize, const std::uint8_t* tail) {
    const std::uint32_t size = chunk->size;
    StreamSeek(&stream, 0, kSeekFromEnd);
    std::vector<std::uint8_t> buffer(size);
    const std::uint32_t head = size - tailSize;
    std::memcpy(buffer.data(), chunk, head);
    std::memcpy(buffer.data() + head, tail, tailSize);
    fileformats::EncodeChunkData(buffer.data(), sizeof(ChunkHeader), size, static_cast<std::uint8_t>(type),
                                 kEncodeCounter);
    StreamWrite(&stream, buffer.data(), size);
}

// Appends raw data as a chunk to a savegame (the tile rows and the computer players' state are saved this way).
void fileformats::CMapFile::WriteChunkData(std::uint32_t type, std::uint32_t subIndex, std::uint32_t size,
                                           const std::uint8_t* data) {
    const ChunkHeader header{fileformats::ChunkKey(type, subIndex),
                             size + static_cast<std::uint32_t>(sizeof(ChunkHeader))};
    StreamSeek(&stream, 0, kSeekFromEnd);
    StreamWrite(&stream, &header.key, 4);
    StreamWrite(&stream, &header.size, 4);
    std::vector<std::uint8_t> buffer(size);
    std::memcpy(buffer.data(), data, size);
    fileformats::EncodeChunkData(buffer.data(), 0, size, static_cast<std::uint8_t>(type), kDataEncodeCounter);
    StreamWrite(&stream, buffer.data(), size);
}

S3RE_METHOD(0x004a5a70, fileformats::CMapFile::CMapFile);
S3RE_METHOD(0x004a5c80, fileformats::CMapFile::Open);
S3RE_METHOD(0x004a5b50, fileformats::CMapFile::~CMapFile);
S3RE_METHOD(0x004a5f40, fileformats::CMapFile::Close);
S3RE_METHOD(0x004a6540, fileformats::CMapFile::WriteChunk);
S3RE_METHOD(0x004a6600, fileformats::CMapFile::WriteChunkWithTail);
S3RE_METHOD(0x004a66d0, fileformats::CMapFile::WriteChunkData);

}  // namespace s3re::game
