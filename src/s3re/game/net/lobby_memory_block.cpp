// The growable byte buffer of the lobby's protocol, and the members of a protocol message (CLMGeneric: a buffer whose
// first dword is the header) that only use it (Dirk\protocol.cpp).

#include "game/framework/win32_errors.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/ui/lobby_manager_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

S3RE_METHOD(0x006011c0, framework::CMemoryBlock::AppendBytes);

// Appends n bytes to a protocol buffer (building a message).
void framework::CMemoryBlock::AppendBytes(const void* p, std::uint32_t n) {
    if (n != 0) {
        const std::size_t before = bytes.size();
        bytes.resize(before + n);
        std::memcpy(bytes.data() + before, p, n);
    }
}

S3RE_METHOD(0x00600ee0, framework::CMemoryBlock::At);

// The address of byte `index` of a protocol buffer; writing just past the end grows it by one byte.
std::uint8_t* framework::CMemoryBlock::At(std::uint32_t index) {
    if (index == Size()) {
        bytes.push_back(0);
    }
    return bytes.data() + index;
}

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
    const std::uint32_t header = (id & 0xFFu) | (4u << 16);
    this->SetHeader(header);
}

S3RE_METHOD(0x006027d0, framework::CLMGeneric::operator==);

// Compares two protocol messages byte by byte.
bool framework::CLMGeneric::operator==(const CLMGeneric& other) const { return block == other.block; }

S3RE_METHOD(0x00602190, framework::CLMGeneric::~CLMGeneric);

framework::CLMGeneric::~CLMGeneric() noexcept(false) = default;

}  // namespace s3re::game
