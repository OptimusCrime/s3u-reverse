// Two helpers of Bruce Dawson's public ExceptionHandler.cpp (1998), the
// crash report (errorlog.txt) compiled into S3.EXE as Win32::priv
// (re/functions.csv; the rest of it, hprintf, PrintTime, RecordModuleList,
// ShowModuleInfo, RecordSystemInformation and RecordExceptionInfo, is in
// exception_report.cpp).
//
// GetFilePart (0x0061c4a0): fastcall (const char* path): the text after the
//   last backslash (CRT strrchr 0x622aa0), or the whole path.
// GetExceptionDescription (0x0061c2c0): fastcall (DWORD code): the text of
//   one of 24 exception codes (a table the original builds on its stack),
//   else "Unknown exception type".

#include "game/call.h"
#include "game/texts.h"
#include "hooks.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
char* __cdecl Crt_strrchr(const char* s, int c);  // msvc6/crt_strings.cpp
}  // namespace s3re::msvc6

namespace s3re::thirdparty {

const char* __fastcall Win32_GetFilePart(const char* path, void* edx);
const char* __fastcall Win32_GetExceptionDescription(std::uint32_t code, void* edx);

using GetFilePartFn = decltype(&Win32_GetFilePart);
S3RE_HOOK(0x0061c4a0, Win32_GetFilePart, GetFilePartFn, Original_Win32_GetFilePart, Win32_GetFilePart);
using GetExceptionDescriptionFn = decltype(&Win32_GetExceptionDescription);
S3RE_HOOK(0x0061c2c0, Win32_GetExceptionDescription, GetExceptionDescriptionFn, Original_Win32_GetExceptionDescription,
          Win32_GetExceptionDescription);

namespace {

constexpr std::uintptr_t kStrrchr = 0x00622aa0;  // CRT strrchr, cdecl
constexpr int kBackslash = '\\';

struct ExceptionName {
    std::uint32_t code;
    const game::GameText& text;
};

}  // namespace

// Purpose: The file name part of a module's path for the crash report.
const char* __fastcall Win32_GetFilePart(const char* path, void* /*edx*/) {
    const char* const last = S3RE_CALL(kStrrchr, msvc6::Crt_strrchr)(path, kBackslash);
    return last != nullptr ? last + 1 : path;
}

// Purpose: The crash report's words for an exception code ("an Access
// Violation", ...).
const char* __fastcall Win32_GetExceptionDescription(std::uint32_t code, void* /*edx*/) {
    namespace t = game::texts;
    // The original's table, in its order (EXCEPTION_* codes, then the
    // Microsoft C++ exception 0xE06D7363).
    const ExceptionName names[] = {
        {0x40010005, t::kExceptionControlC},          {0x40010008, t::kExceptionControlBreak},
        {0x80000002, t::kExceptionMisalignment},      {0x80000003, t::kExceptionBreakpoint},
        {0xC0000005, t::kExceptionAccessViolation},   {0xC0000006, t::kExceptionInPageError},
        {0xC0000017, t::kExceptionNoMemory},          {0xC000001D, t::kExceptionIllegalInstruction},
        {0xC0000025, t::kExceptionNoncontinuable},    {0xC0000026, t::kExceptionInvalidDisposition},
        {0xC000008C, t::kExceptionArrayBounds},       {0xC000008D, t::kExceptionFloatDenormal},
        {0xC000008E, t::kExceptionFloatDivideByZero}, {0xC000008F, t::kExceptionFloatInexact},
        {0xC0000090, t::kExceptionFloatInvalid},      {0xC0000091, t::kExceptionFloatOverflow},
        {0xC0000092, t::kExceptionFloatStackCheck},   {0xC0000093, t::kExceptionFloatUnderflow},
        {0xC0000094, t::kExceptionIntegerDivideByZero}, {0xC0000095, t::kExceptionIntegerOverflow},
        {0xC0000096, t::kExceptionPrivileged},        {0xC00000FD, t::kExceptionStackOverflow},
        {0xC0000142, t::kExceptionDllInitFailed},     {0xE06D7363, t::kExceptionCpp},
    };
    for (const ExceptionName& name : names) {
        if (name.code == code) {
            return name.text.c_str();
        }
    }
    return t::kExceptionUnknown.c_str();
}

}  // namespace s3re::thirdparty
