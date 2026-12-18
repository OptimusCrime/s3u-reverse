#pragma once

// CEventFile (Dirk\nethelp.cpp): the file of -record and -play.

#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::net {

#pragma pack(push, 1)

// CEventFile (Dirk\nethelp.cpp).
struct CEventFile {
    std::uint32_t vtable;              // +0x00
    std::uint32_t istream_vbtable;     // +0x04 the istream part's vbtable (entry 1: the ios offset)
    std::uint32_t istream_getline;     // +0x08
    std::uint32_t istream_gcount;      // +0x0c bytes of the last read, probably
    std::uint8_t ostream[0x68 - 0x10];  // +0x10 the ostream part, then the ios
    std::uint32_t mode;                // +0x68 1: writing (-record), 0: reading (-play)
    std::uint32_t header[2];           // +0x6c the file header: a magic number and the last step (SetHeaderValue)
    std::uint32_t buffer;              // +0x74 the whole file when reading
    std::int32_t size;                 // +0x78 its size
    std::int32_t position;             // +0x7c the read position

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Close();
    s3re::game::net::CEventFile* Construct();
    void Destroy();
    std::uint32_t Open(const s3re::msvc6::String* path, std::uint32_t mode);
    std::uint8_t* ReadEvent();
    void SetHeaderValue(std::uint32_t value);
    std::uint32_t WriteEvent(const std::uint8_t* packet);
    std::uint32_t GetLastStep() const;
    // </generated methods>
};
static_assert(offsetof(CEventFile, istream_gcount) == 0x0c);
static_assert(offsetof(CEventFile, mode) == 0x68);
static_assert(offsetof(CEventFile, header) == 0x6c);
static_assert(offsetof(CEventFile, position) == 0x7c);

#pragma pack(pop)

}  // namespace s3re::game::net

#include "game/net/event_file_methods.h"
