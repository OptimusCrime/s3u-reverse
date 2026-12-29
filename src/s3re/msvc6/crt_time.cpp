// The MSVC 6.0 C runtime's strftime entry point (libs-r12), cdecl.
//
//   0x0062082c strftime(buffer, max, format, tm) -> characters stored (0 if
//              they don't fit): _Strftime(buffer, max, format, tm, 0)
//              0x620847 (the locale's time names; platform code,
//              re/crt_dependencies.md, called at its address as the
//              original does). The game formats the dates of the savegame
//              and map lists with it (FillSaveGameList, FillMapList,
//              ReadSaveSlotInfo).

#include "game/call.h"
#include "msvc6/crt_tm.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacement called here (S3RE_CALL, game/call.h; msvc6/host_crt_time.cpp,
// the host's _Strftime).
std::uint32_t __cdecl HostCrt_Strftime(char* buffer, std::uint32_t size, const char* format, const Msvc6Tm* time,
                                       const void* names);

namespace {

const auto CrtStrftimeWithNames = S3RE_CALL(0x00620847, HostCrt_Strftime);  // _Strftime

}  // namespace

std::uint32_t __cdecl Crt_strftime(char* buffer, std::uint32_t max, const char* format, const Msvc6Tm* time);

using StrftimeFn = decltype(&Crt_strftime);
S3RE_HOOK(0x0062082c, Crt_strftime, StrftimeFn, Original_Crt_strftime, Crt_strftime);

// Purpose: Formats a date and time as text (C runtime strftime; the dates of
// the savegame and map lists).
std::uint32_t __cdecl Crt_strftime(char* buffer, std::uint32_t max, const char* format, const Msvc6Tm* time) {
    return CrtStrftimeWithNames(buffer, max, format, time, nullptr);  // null: the current locale's names
}

}  // namespace s3re::msvc6
