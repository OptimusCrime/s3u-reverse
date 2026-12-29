// The MSVC 6.0 C runtime's string formatting and scanning entry points
// (cdecl). Each wraps the CRT's format engine in a string "FILE":
//
// vsprintf (0x00621408): (buffer, format, va_list) -> count. A FILE with
//   _ptr = _base = buffer, _cnt = INT_MAX, _flag = _IOWRT | _IOSTRG goes to
//   _output (0x624cb0); then the terminator: stored if the count is still
//   >= 0 after --_cnt, otherwise through _flsbuf (0x624b98).
// sprintf  (0x0061f27e): (buffer, format, ...): the same with the caller's
//   arguments. Ours is a naked thunk that passes their address to vsprintf
//   (any number of arguments; S3RE_HOOK_NAKED, not counted).
// sscanf   (0x00621a4c): (text, format, ...) -> fields assigned: a FILE with
//   _ptr = _base = text, _cnt = strlen(text) (0x622c50), _flag = _IOREAD |
//   _IOSTRG | _IOMYBUF, to _input (0x629011). Naked thunk as well.
//
// The format engines themselves (_output with the float conversions,
// _input) stay the original's (re/crt_dependencies.md); the FILE's other
// fields are never read for string streams and are left uninitialized as
// in the original.

#include "common/word_size.h"
#include "game/call.h"
#include "hooks.h"
#include "msvc6/argument_list.h"
#include "msvc6/crt_file.h"

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h).
std::int32_t __cdecl Crt_Output(Msvc6File* stream, const char* format, ArgumentList argptr);         // msvc6/crt_output.cpp
std::int32_t __cdecl Crt_Input(Msvc6File* stream, const char* format, ArgumentList arglist);  // msvc6/crt_input.cpp
std::int32_t __cdecl HostCrt_Flsbuf(std::uint32_t character, Msvc6File* file);  // msvc6/host_crt_stdio.cpp (_flsbuf)
std::size_t __cdecl Crt_strlen(const char* s);                                  // msvc6/crt_strings.cpp

namespace {

constexpr std::int32_t kIoRead = 0x01;
constexpr std::int32_t kIoWrite = 0x02;
constexpr std::int32_t kIoMyBuf = 0x08;
constexpr std::int32_t kIoString = 0x40;
constexpr std::int32_t kUnlimited = 0x7FFFFFFF;

const auto CrtOutput = S3RE_CALL(0x00624cb0, Crt_Output);      // _output
const auto CrtInput = S3RE_CALL(0x00629011, Crt_Input);        // _input
const auto CrtFlsbuf = S3RE_CALL(0x00624b98, HostCrt_Flsbuf);  // _flsbuf
const auto CrtStrlen = S3RE_CALL(0x00622c50, Crt_strlen);                   // strlen

}  // namespace

std::int32_t __cdecl Crt_vsprintf(char* buffer, const char* format, va_list args);
std::int32_t __cdecl Crt_vsscanf(const char* text, const char* format, va_list args);
std::int32_t __cdecl Crt_sprintf(char* buffer, const char* format, ...);
std::int32_t __cdecl Crt_sscanf(const char* text, const char* format, ...);

using VsprintfFn = decltype(&Crt_vsprintf);
S3RE_HOOK(0x00621408, Crt_vsprintf, VsprintfFn, Original_Crt_vsprintf, Crt_vsprintf);
S3RE_HOOK_NAKED(0x0061f27e, Crt_sprintf, decltype(&Crt_sprintf), Original_Crt_sprintf, Crt_sprintf);
S3RE_HOOK_NAKED(0x00621a4c, Crt_sscanf, decltype(&Crt_sscanf), Original_Crt_sscanf, Crt_sscanf);

// Purpose: Formats text into a buffer from an argument list (C runtime
// vsprintf; DrawTextF and the sound code).
std::int32_t __cdecl Crt_vsprintf(char* buffer, const char* format, va_list args) {
    Msvc6File stream;
    stream.ptr = buffer;
    stream.base = buffer;
    stream.flag = kIoWrite | kIoString;
    stream.cnt = kUnlimited;
    const std::int32_t count = CrtOutput(&stream, format, ListOf(args));
    if (--stream.cnt >= 0) {
        *stream.ptr = 0;
    } else {
        CrtFlsbuf(0, &stream);
    }
    return count;
}

// Scans fields from a text (the work of sscanf; not an S3.EXE function).
std::int32_t __cdecl Crt_vsscanf(const char* text, const char* format, va_list args) {
    Msvc6File stream;
    stream.flag = kIoRead | kIoString | kIoMyBuf;
    stream.base = const_cast<char*>(text);
    stream.ptr = const_cast<char*>(text);
    stream.cnt = static_cast<std::int32_t>(CrtStrlen(text));
    return CrtInput(&stream, format, ListOf(args));
}

// Purpose: Formats text into a buffer (C runtime sprintf: names, numbers and
// paths all over the game). The thunk hands the caller's arguments to
// Crt_vsprintf.
std::int32_t __cdecl Crt_sprintf(char* buffer, const char* format, ...) {
    va_list args;
    va_start(args, format);
    const std::int32_t count = Crt_vsprintf(buffer, format, args);
    va_end(args);
    return count;
}

// Purpose: Reads values from a text by a format (C runtime sscanf; the
// credits text's tags). The thunk hands the caller's arguments to
// Crt_vsscanf.
std::int32_t __cdecl Crt_sscanf(const char* text, const char* format, ...) {
    va_list args;
    va_start(args, format);
    const std::int32_t count = Crt_vsscanf(text, format, args);
    va_end(args);
    return count;
}

}  // namespace s3re::msvc6
