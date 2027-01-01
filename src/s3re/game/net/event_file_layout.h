#pragma once

// The file of the game's -record and -play options (Dirk\nethelp.cpp, re/commands_lockstep.md).

#include "game/framework/game_file.h"
#include "game/framework/thread_layout.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace s3re::game::net {

struct CEventFile : framework::CObject {
    CEventFile();  // 0x49da20
    CEventFile(const CEventFile&) = delete;
    ~CEventFile() noexcept(false) override;  // 0x49dab0

    framework::GameFile stream;
    std::uint32_t mode;                      // 1: writing (-record), 0: reading (-play)
    std::uint32_t header[2];                 // the file header: a magic number and the last step (SetHeaderValue)
    std::unique_ptr<std::uint8_t[]> buffer;  // the whole file when reading
    std::int32_t size;                       // its size
    std::int32_t position;                   // the read position

    void Close();
    void Open(const std::string* path, std::uint32_t mode);
    std::unique_ptr<std::uint8_t[]> ReadEvent();
    void SetHeaderValue(std::uint32_t value);
    void WriteEvent(const std::uint8_t* packet);

    std::uint32_t GetLastStep() const;
};

}  // namespace s3re::game::net
