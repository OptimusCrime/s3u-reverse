#pragma once

// The lobby's exceptions: a Win32::CRunTimeError with a code.

#include <cstddef>
#include <cstdint>

#include "msvc6/string.h"

namespace s3re::game::lobby {

#pragma pack(push, 1)

// CLobbyClientError (a Win32::CRunTimeError): the vbtable pointer at +4,
// the text at +8, the code at +0x18.
struct CLobbyClientError {
    std::uint32_t vtable;  // +0x00
    std::uint32_t vbtable; // +0x04
    msvc6::String text;           // +0x08
    std::uint32_t code;    // +0x18
};
static_assert(offsetof(CLobbyClientError, code) == 0x18);

// Lobby::CSocketError: the code is the WinSock error.
struct CSocketError {
    std::uint32_t vtable;  // +0x00
    std::uint32_t vbase;   // +0x04
    msvc6::String message;        // +0x08
    std::int32_t code;     // +0x18
};
static_assert(sizeof(CSocketError) == 0x1c);

#pragma pack(pop)

}  // namespace s3re::game::lobby
