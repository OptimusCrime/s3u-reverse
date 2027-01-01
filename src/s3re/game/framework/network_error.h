#pragma once

// What can go wrong in a network game, and the exception that says so.

#include "game/framework/exceptions.h"
#include "game/global_access.h"

#include <cstdint>
#include <string>

namespace s3re::game::framework {

// The numbers are DirectPlay's (DPERR_*): the player sees their names or, for one without a name, the number
// ("DirectPlay error: ..."), and a host tells a computer that wants to join with them why it can't.
enum class NetworkError : std::uint32_t {
    kNone = 0,

    // Why the waiting room closed (the game's own; CNetSession::ReceiveSetupMessage).
    kThrownOut = 3,
    kSetupRefused = 4,
    kKicked = 5,
    kPlayersDiffer = 6,
    kSavegameRefused = 8,

    kInvalidParameters = 0x80070057,
    kAlreadyOpen = 0x88770005,
    kAccessDenied = 0x8877000a,
    kBufferTooSmall = 0x8877001e,
    kSessionFull = 0x8877003c,
    kUnknownPlayer = 0x88770096,
    kNoConnection = 0x887700aa,
    kNoSessions = 0x887700dc,
    kTimeout = 0x887700f0,
    kUnavailable = 0x887700fa,
    kCancelled = 0x88770118,
    kSessionLost = 0x88770136,
    kNotConnected = 0x88770140,
    kClosedToNewPlayers = 0x8877014a,
    kInvalidPassword = 0x88770154,
};

// The name ("DPERR_TIMEOUT"), or "Unknown Error Code #<hex>" (0x5c0430).
std::string NameOf(NetworkError error);

// DirectX::CDirectPlayException. Thrown as a pointer, as all the game's exceptions.
struct NetworkException : CRunTimeError {
    NetworkException(NetworkError error, const char* where);  // 0x5bfdb0
    std::string Describe() override;                          // 0x5c0110

    NetworkError error;
    const char* where;  // the call's name
};

[[noreturn]] void ThrowNetworkError(NetworkError error, const GameText& where);

// Takes an exception that was caught: its error.
NetworkError TakeError(NetworkException* caught);

}  // namespace s3re::game::framework
