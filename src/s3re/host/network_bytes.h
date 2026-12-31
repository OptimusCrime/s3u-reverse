#pragma once

// Numbers, texts and blocks one after the other, as our own network messages hold them
// (own_transport.cpp) and as the parts of a DirectPlay address lie in memory (direct_play.cpp).

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "game/framework/guid.h"

namespace s3re::host {

using game::framework::Guid;

// Writes numbers (low byte first), texts and blocks one after the other.
class Writer {
public:
    void U8(std::uint32_t value) { bytes_.push_back(static_cast<std::uint8_t>(value)); }
    void U16(std::uint32_t value) {
        U8(value & 0xff);
        U8(value >> 8 & 0xff);
    }
    void U32(std::uint32_t value) {
        U16(value & 0xffff);
        U16(value >> 16);
    }
    void Raw(const void* data, std::size_t size) {
        if (size == 0) {
            return;
        }
        const auto* const first = static_cast<const std::uint8_t*>(data);
        bytes_.insert(bytes_.end(), first, first + size);
    }
    void Block(const void* data, std::size_t size) {
        U32(static_cast<std::uint32_t>(size));
        Raw(data, size);
    }
    void Text(const std::string& text) { Block(text.data(), text.size()); }
    void Id(const Guid& guid) { Raw(&guid, sizeof(guid)); }
    const std::vector<std::uint8_t>& bytes() const { return bytes_; }

private:
    std::vector<std::uint8_t> bytes_;
};

// Reads the same back. Whatever came over the network can be wrong: reading
// past the end gives zeros and makes ok() false.
class Reader {
public:
    Reader(const std::uint8_t* data, std::size_t size) : data_(data), left_(size) {}
    std::uint8_t U8() {
        std::uint8_t value = 0;
        Raw(&value, 1);
        return value;
    }
    std::uint16_t U16() {
        const std::uint32_t low = U8();
        return static_cast<std::uint16_t>(low | U8() << 8);
    }
    std::uint32_t U32() {
        const std::uint32_t low = U16();
        return low | static_cast<std::uint32_t>(U16()) << 16;
    }
    void Raw(void* out, std::size_t size) {
        if (size > left_) {
            ok_ = false;
            left_ = 0;
            std::memset(out, 0, size);
            return;
        }
        std::memcpy(out, data_, size);
        data_ += size;
        left_ -= size;
    }
    std::vector<std::uint8_t> Block() {
        const std::uint32_t size = U32();
        if (size > left_) {
            ok_ = false;
            left_ = 0;
            return {};
        }
        std::vector<std::uint8_t> block(data_, data_ + size);
        data_ += size;
        left_ -= size;
        return block;
    }
    std::string Text() {
        const std::vector<std::uint8_t> block = Block();
        return std::string(block.begin(), std::find(block.begin(), block.end(), 0));
    }
    Guid Id() {
        Guid guid{};
        Raw(&guid, sizeof(guid));
        return guid;
    }
    bool ok() const { return ok_; }

private:
    const std::uint8_t* data_;
    std::size_t left_;
    bool ok_ = true;
};

inline bool operator==(const Guid& a, const Guid& b) { return std::memcmp(&a, &b, sizeof(Guid)) == 0; }

}  // namespace s3re::host
