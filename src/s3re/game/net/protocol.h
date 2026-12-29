#pragma once

// Lobby protocol messages (Dirk\protocol.cpp): the members of
// Lobby::CLMGeneric and its message classes and of Lobby::CLMMessageBlock
// that are ours (protocol_messages.cpp), plus the protocol's assertion
// helpers (a failed check throws the lobby's CDataError naming the source
// file and line).

#include "game/call.h"
#include "game/global_access.h"
#include "msvc6/string.h"

#include <cstdint>

namespace s3re::game::protocol {

// Builds the two strings of a failed check in protocol.cpp (the expression
// text and the file name; each one buffer from the game's heap, as the
// original's inlined string constructors leave them) and calls
// Lobby::ThrowDataError (0x5ffcc0). Never returns; while the exception
// unwinds, the two strings are freed (message, then file), as the
// original's frames do.
[[noreturn]] void CheckFailed(const GameText& text, std::int32_t line);
// The same through another thrower of that shape, e.g. Lobby::ThrowSyncError
// 0x600170.
using DataErrorThrower = void (*)(const msvc6::String* text, const msvc6::String* file, std::int32_t line);
[[noreturn]] void CheckFailedThrowing(DataErrorThrower thrower, const GameText& text, std::int32_t line);
// The same through Lobby::ThrowDataErrorFormatted (0x5fff00), which first
// logs `format` with the values.
[[noreturn]] void CheckFailedFormatted(const GameText& text, std::int32_t line, const GameText& format,
                                       std::uint32_t a);
[[noreturn]] void CheckFailedFormatted(const GameText& text, std::int32_t line, const GameText& format,
                                       std::uint32_t a, std::uint32_t b);

// S3.EXE addresses of the members (ours where hooked).

}  // namespace s3re::game::protocol
