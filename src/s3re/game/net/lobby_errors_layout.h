#pragma once

// The lobby's exceptions.

#include <cstddef>
#include <cstdint>
#include <string>

#include "game/framework/exceptions.h"

namespace s3re::game::lobby {

// Malformed data files or lobby messages.
struct CDataError : framework::CRunTimeError {
    explicit CDataError(const std::string& message);  // 0x6003b0
    std::string Describe() const override;            // 0x600500
};

// Lobby data that is invalid or out of sync.
struct CSyncError : framework::CRunTimeError {
    explicit CSyncError(const std::string& message);  // 0x600720
    std::string Describe() const override;            // 0x600870
};

// The message is to be read again.
struct CReparseError : framework::CRunTimeError {
    explicit CReparseError(const std::string& message);  // 0x600a90
    std::string Describe() const override;               // 0x600be0
};

// An error of the lobby client, with a code.
struct CLobbyClientError : framework::CRunTimeError {
    CLobbyClientError(const std::string& text, std::uint32_t code);  // 0x5d9a30
    std::string Describe() const override;                           // 0x5d9cc0
    std::uint32_t GetCode() const override { return code; }

    std::uint32_t code;
};

// A failed socket call.
struct CSocketError : framework::CRunTimeError {
    CSocketError(const std::string& message, std::int32_t code);  // 0x5ed800
    std::string Describe() const override;                        // 0x5eda90
    std::uint32_t GetCode() const override { return static_cast<std::uint32_t>(code); }

    std::int32_t code;  // the WinSock error
};

}  // namespace s3re::game::lobby
