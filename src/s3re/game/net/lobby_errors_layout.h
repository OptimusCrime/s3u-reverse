#pragma once

// The lobby's exceptions: a Win32::CRunTimeError with a code.

#include <cstddef>
#include <cstdint>

#include "game/framework/framework_layout.h"
#include "msvc6/string.h"

namespace s3re::game::lobby {

#pragma pack(push, 1)

// CLobbyClientError (a Win32::CRunTimeError, the exception base with its
// vbtable pointer at +4 and text at +8): the code at +0x18.
struct CLobbyClientError : framework::CException {
    std::uint32_t code;    // +0x18
};
static_assert(offsetof(CLobbyClientError, code) == 0x18);

// Lobby::CSocketError (a Win32::CRunTimeError like CLobbyClientError): the
// code is the WinSock error.
struct CSocketError : framework::CException {
    std::int32_t code;     // +0x18
};
static_assert(sizeof(CSocketError) == 0x1c);

#pragma pack(pop)

}  // namespace s3re::game::lobby
