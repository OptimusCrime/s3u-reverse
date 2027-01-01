#pragma once

// CEventFile (Dirk\nethelp.cpp): the file of -record and -play.

#include "game/framework/game_file.h"
#include "game/framework/thread_layout.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game::net {

// CEventFile (Dirk\nethelp.cpp).
struct CEventFile : framework::CObject {  // RTTI base Win32::CObject (re/classes.json)
    CEventFile();                         // 0x49da20
    CEventFile(const CEventFile&) = delete;
    ~CEventFile() noexcept(false) override;  // 0x49dab0; slot 0: 0x49da90

    // vptr +0x00 (CObject's; vtable 0x658578)
    framework::GameFile stream;  // +0x04
    std::uint32_t mode;          // +0x68 1: writing (-record), 0: reading (-play)
    std::uint32_t header[2];     // +0x6c the file header: a magic number and the last step (SetHeaderValue)
    std::uint8_t* buffer;        // +0x74 the whole file when reading (operator new)
    std::int32_t size;           // +0x78 its size
    std::int32_t position;       // +0x7c the read position

    void Close();
    std::uint32_t Open(const std::string* path, std::uint32_t mode);
    std::uint8_t* ReadEvent();
    void SetHeaderValue(std::uint32_t value);
    void WriteEvent(const std::uint8_t* packet);

    std::uint32_t GetLastStep() const;
};

}  // namespace s3re::game::net
