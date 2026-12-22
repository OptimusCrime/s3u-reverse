#pragma once

// CEventFile (Dirk\nethelp.cpp): the file of -record and -play.

#include "game/framework/thread_layout.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::net {

#pragma pack(push, 1)

// CEventFile (Dirk\nethelp.cpp).
struct CEventFile : framework::CObject {  // RTTI base Win32::CObject (re/classes.json)
    CEventFile();                           // 0x49da20
    CEventFile(const CEventFile&) = delete;
    virtual ~CEventFile() noexcept(false);  // 0x49dab0; slot 0: 0x49da90

    // vptr +0x00 (CObject's; vtable 0x658578)
    msvc6::old_ios::Istream istream;   // +0x04 the fstream's istream part (vbtable entry 1: the ios offset; gcount: bytes of the last read)
    msvc6::old_ios::Ostream ostream;   // +0x10 its ostream part
    msvc6::old_ios::Ios ios;           // +0x18 its ios, the virtual base
    std::uint32_t mode;                // +0x68 1: writing (-record), 0: reading (-play)
    std::uint32_t header[2];           // +0x6c the file header: a magic number and the last step (SetHeaderValue)
    std::uint8_t* buffer;              // +0x74 the whole file when reading (operator new)
    std::int32_t size;                 // +0x78 its size
    std::int32_t position;             // +0x7c the read position

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Close();
    s3re::game::net::CEventFile* Construct();
    void Destroy();
    std::uint32_t Open(const s3re::msvc6::String* path, std::uint32_t mode);
    std::uint8_t* ReadEvent();
    void SetHeaderValue(std::uint32_t value);
    s3re::msvc6::old_ios::Ostream* WriteEvent(const std::uint8_t* packet);
    std::uint32_t GetLastStep() const;
    // </generated methods>
};
static_assert(offsetof(CEventFile, istream) == 0x04);
static_assert(offsetof(CEventFile, ostream) == 0x10);
static_assert(offsetof(CEventFile, ios) == 0x18);
static_assert(offsetof(CEventFile, buffer) == 0x74);
static_assert(offsetof(CEventFile, mode) == 0x68);
static_assert(offsetof(CEventFile, header) == 0x6c);
static_assert(offsetof(CEventFile, position) == 0x7c);

#pragma pack(pop)

}  // namespace s3re::game::net

#include "game/net/event_file_methods.h"
