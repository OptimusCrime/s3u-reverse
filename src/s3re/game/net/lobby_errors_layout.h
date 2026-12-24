#pragma once

// The lobby's exceptions, each a Win32::CRunTimeError.

#include <cstddef>
#include <cstdint>

#include "game/framework/exceptions.h"
#include "msvc6/string.h"

namespace s3re::game::lobby {

#pragma pack(push, 1)

// Lobby::priv::CDataError: malformed data files or lobby messages.
struct CDataError : framework::CRunTimeError {
    explicit CDataError(const msvc6::String* message);        // 0x6003b0
    msvc6::String* Describe(msvc6::String* result) override;  // 0x600500
};
static_assert(sizeof(void*) != 4 || sizeof(CDataError) == 0x18);

// Lobby::priv::CSyncError: lobby data that is invalid or out of sync.
struct CSyncError : framework::CRunTimeError {
    explicit CSyncError(const msvc6::String* message);        // 0x600720
    msvc6::String* Describe(msvc6::String* result) override;  // 0x600870
};
static_assert(sizeof(void*) != 4 || sizeof(CSyncError) == 0x18);

// Lobby::priv::CReparseError: the message is to be read again.
struct CReparseError : framework::CRunTimeError {
    explicit CReparseError(const msvc6::String* message);     // 0x600a90
    msvc6::String* Describe(msvc6::String* result) override;  // 0x600be0
};
static_assert(sizeof(void*) != 4 || sizeof(CReparseError) == 0x18);

// LobbyClient::CLobbyClientError.
struct CLobbyClientError : framework::CRunTimeError {
    CLobbyClientError(const msvc6::String* text, std::uint32_t code);  // 0x5d9a30
    msvc6::String* Describe(msvc6::String* result) override;           // 0x5d9cc0

    std::uint32_t code;  // +0x18
};
static_assert(sizeof(void*) != 4 || sizeof(CLobbyClientError) == 0x1c);

// Lobby::CSocketError: a failed WinSock call.
struct CSocketError : framework::CRunTimeError {
    CSocketError(const msvc6::String* message, std::int32_t code);  // 0x5ed800
    msvc6::String* Describe(msvc6::String* result) override;        // 0x5eda90

    std::int32_t code;  // +0x18 the WinSock error
};
static_assert(sizeof(void*) != 4 || sizeof(CSocketError) == 0x1c);

#pragma pack(pop)

}  // namespace s3re::game::lobby
