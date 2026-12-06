#pragma once

// Lobby protocol messages (Dirk\protocol.cpp): the members of
// Lobby::CLMGeneric and its message classes and of Lobby::CLMMessageBlock
// that are ours (protocol_messages.cpp), plus the protocol's assertion
// helpers (a failed check throws the lobby's CDataError naming the source
// file and line). All members are thiscall, written as __fastcall with the
// dummy EDX; callers of these go through the S3.EXE addresses where the
// original calls them (see the constants), so the tests can tell them
// apart.

#include "game/global_access.h"

#include <cstdint>

namespace s3re::game::protocol {

// Builds the two strings of a failed check in protocol.cpp (the expression
// text and the file name; each one buffer from the game's heap, as the
// original's inlined string constructors leave them) and calls
// Lobby::ThrowDataError (0x5ffcc0). Never returns; while the exception
// unwinds, the two strings are freed (message, then file), as the
// original's frames do.
[[noreturn]] void CheckFailed(const GameText& text, std::int32_t line);
// The same through another thrower of that shape (fastcall (text, file;
// line)), e.g. Lobby::ThrowSyncError 0x600170.
[[noreturn]] void CheckFailedThrowing(std::uintptr_t thrower, const GameText& text, std::int32_t line);
// The same through Lobby::ThrowDataErrorFormatted (0x5fff00), which first
// logs `format` with the values.
[[noreturn]] void CheckFailedFormatted(const GameText& text, std::int32_t line, const GameText& format,
                                       std::uint32_t a);
[[noreturn]] void CheckFailedFormatted(const GameText& text, std::int32_t line, const GameText& format,
                                       std::uint32_t a, std::uint32_t b);

// S3.EXE addresses of the members (ours where hooked).
inline constexpr std::uintptr_t kBlockCheckedAt = 0x00600f10;  // CMemoryBlock::CheckedAt(index)
inline constexpr std::uintptr_t kGetHeader = 0x00602ff0;       // CLMGeneric::GetHeader(out)
inline constexpr std::uintptr_t kGetSize = 0x006021b0;         // CLMGeneric::GetSize()
inline constexpr std::uintptr_t kGetId = 0x006021a0;           // CLMGeneric::GetId()
inline constexpr std::uintptr_t kGetData = 0x00602580;         // CLMGeneric::GetData()
inline constexpr std::uintptr_t kWrite = 0x006027f0;           // CLMGeneric::Write(p, n)
inline constexpr std::uintptr_t kRead = 0x00602850;            // CLMGeneric::Read(out, n, offset)

}  // namespace s3re::game::protocol
