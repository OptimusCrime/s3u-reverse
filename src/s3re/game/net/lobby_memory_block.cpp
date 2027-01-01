// The growable byte buffer of the lobby's protocol, and the members of a protocol message (CLMGeneric: a buffer whose
// first dword is the header) that only use it (Dirk\protocol.cpp).

#include "game/framework/framework_helpers.h"
#include "game/framework/win32_errors.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/ui/lobby_manager_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using framework::CLMGeneric;
using framework::CMemoryBlock;

CMemoryBlock* Block(framework::CMemoryBlock* self) { return self; }

void* GameNew(std::uint32_t size) { return msvc6::GameOperatorNew(size); }

void GameDelete(void* block) { msvc6::GameOperatorDelete(block); }

void LogAndPass(const GameText& text) { DebugLog(text); }

}  // namespace

S3RE_METHOD(0x00601270, framework::CMemoryBlock::Size);

// The number of bytes in a protocol buffer.
std::uint32_t framework::CMemoryBlock::Size() { return used; }

namespace {

void ReserveBody(framework::CMemoryBlock* self, std::uint32_t n) {
    if (n == 0) {
        Lobby_FreeBlock_601250(self);
        return;
    }
    const std::uint32_t capacity = (((n - 1) >> 4) + 1) << 4;
    if (capacity == Block(self)->reserved) {
        return;
    }
    auto* block = static_cast<std::uint8_t*>(GameNew(capacity));
    if (block == nullptr) {
        Win32_ThrowOutOfMemory(texts::kNewDataName, texts::kProtocolFile, 0xc2);
    }
    auto* old = Block(self)->data;
    if (old != nullptr) {
        const std::uint32_t used = Block(self)->used;
        std::memcpy(block, old, used < n ? used : n);
        GameDelete(old);
    }
    Block(self)->data = block;
    Block(self)->reserved = n;
}

void AppendBytesBody(framework::CMemoryBlock* self, const void* p, std::uint32_t n) {
    if (n != 0) {
        self->Reserve(Block(self)->used + n);
        std::memcpy(Block(self)->data + Block(self)->used, p, n);
        Block(self)->used += n;
    }
}

}  // namespace

S3RE_METHOD(0x00601280, framework::CMemoryBlock::Reserve);

// Makes a protocol buffer big enough for n bytes (moving the data to a new block), or frees it for 0.
std::uint32_t framework::CMemoryBlock::Reserve(std::uint32_t n) {
    try {
        ReserveBody(this, n);
    } catch (...) {
        LogAndPass(texts::kDuringResize);
        throw;
    }
    return 0;
}

S3RE_METHOD(0x00601170, framework::CMemoryBlock::Append);

// Appends the bytes of another protocol buffer.
void framework::CMemoryBlock::Append(const framework::CMemoryBlock* other) {
    const std::uint32_t n = other->used;
    if (n != 0) {
        Reserve(used + n);
        std::memcpy(data + used, other->data, n);
        used += n;
    }
}

S3RE_METHOD(0x006011c0, framework::CMemoryBlock::AppendBytes);

// Appends n bytes to a protocol buffer (building a message).
std::uint32_t framework::CMemoryBlock::AppendBytes(const void* p, std::uint32_t n) {
    try {
        AppendBytesBody(this, p, n);
    } catch (...) {
        LogAndPass(texts::kDuringAppend);
        throw;
    }
    return 0;
}

S3RE_METHOD(0x00600ee0, framework::CMemoryBlock::At);

// The address of byte `index` of a protocol buffer; writing just past the end grows it by one byte.
std::uint8_t* framework::CMemoryBlock::At(std::uint32_t index) {
    const std::uint32_t used = this->used;
    if (index == used) {
        Reserve(used + 1);
        this->used = used + 1;
    }
    return data + index;
}

S3RE_METHOD(0x00600ea0, framework::CMemoryBlock::operator==);

// Compares two protocol buffers byte by byte (e.g. two messages).
bool framework::CMemoryBlock::operator==(const CMemoryBlock& other) const {
    return used == other.used && (used == 0 || std::memcmp(data, other.data, used) == 0);
}

S3RE_METHOD(0x00600e40, framework::CMemoryBlock::CMemoryBlock);

// Copy constructor of a protocol buffer.
framework::CMemoryBlock::CMemoryBlock(const CMemoryBlock& other) {
    data = nullptr;
    reserved = 0;
    used = 0;
    this->Append(&other);
}

framework::CMemoryBlock::~CMemoryBlock() noexcept(false) { Lobby_FreeBlock_601250(this); }

S3RE_METHOD(0x00603270, framework::CLMGeneric::SetHeader);

// Writes a protocol message's header dword (message id and size) at the start of its bytes.
void framework::CLMGeneric::SetHeader(std::uint32_t header) {
    framework::CMemoryBlock* block = &this->block;
    if (block->Size() == 0) {
        block->AppendBytes(&header, 4);
        return;
    }
    for (std::uint32_t i = 0; i < 4; ++i) {
        *block->At(i) = static_cast<std::uint8_t>(header >> (8 * i));
    }
}

S3RE_METHOD(0x00601e80, framework::CLMGeneric::CLMGeneric);

// Constructor of a protocol message with the given message id and an empty body (header only).
framework::CLMGeneric::CLMGeneric(std::uint32_t id) {
    Lobby_CMemoryBlock_Construct(&block);
    const std::uint32_t header = (id & 0xFFu) | (4u << 16);
    this->SetHeader(header);
}

S3RE_METHOD(0x006027d0, framework::CLMGeneric::operator==);

// Compares two protocol messages byte by byte.
bool framework::CLMGeneric::operator==(const CLMGeneric& other) const { return block == other.block; }

S3RE_METHOD(0x00602190, framework::CLMGeneric::~CLMGeneric);

framework::CLMGeneric::~CLMGeneric() noexcept(false) = default;

}  // namespace s3re::game
