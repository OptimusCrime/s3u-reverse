// Writing to the old (pre-standard) iostreams of the statically linked
// MSVCIRT: `stream << text`, `<< endl` and `<< hex` as the game's code
// inlines them. Layouts and the host's versions: msvc6/host_crt_iostream.h.
#pragma once

#include "game/call.h"
#include "game/globals.h"
#include "msvc6/host_crt_iostream.h"

#include <cstdint>

namespace s3re::msvc6 {
std::uint32_t __cdecl Ios_Lock(old_ios::Ios* stream);    // msvc6/old_iostream.cpp
std::uint32_t __cdecl Ios_Unlock(old_ios::Ios* stream);  // msvc6/old_iostream.cpp
std::uint32_t __fastcall Ios_Setf(old_ios::Ios* self, void*, std::uint32_t flags,
                                  std::uint32_t mask);  // msvc6/old_iostream.cpp
}  // namespace s3re::msvc6

namespace s3re::msvc6::old_ios {
Ostream* __fastcall Host_Ostream_PutText(Ostream* self, void*, const char* text);  // msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutChar(Ostream* self, void*, std::uint32_t c);   // msvc6/host_crt_iostream.cpp

// The ios of a stream; null for a null stream (the compiler's check).
inline Ios* NullableIosOf(Ostream* stream) { return stream == nullptr ? nullptr : IosOf(stream); }

inline Ostream* PutText(Ostream* stream, const char* text) {
    return S3RE_CALL(0x0061c6b2, Host_Ostream_PutText)(stream, nullptr, text);
}

}  // namespace s3re::msvc6::old_ios

namespace s3re::game {

using StreamManipulator = msvc6::old_ios::Ostream*(__cdecl*)(msvc6::old_ios::Ostream* stream);

// framework/console_thread_small.cpp
msvc6::old_ios::Ostream* __fastcall ostream_ApplyManipulator(msvc6::old_ios::Ostream* self, void*,
                                                            StreamManipulator manipulator);
msvc6::old_ios::Ostream* __cdecl ostream_Flush(msvc6::old_ios::Ostream* stream);

// "<< endl" as the original writes it: put('\n'), then the flush manipulator.
inline void EndLine(msvc6::old_ios::Ostream* stream) {
    msvc6::old_ios::Ostream* const afterNewline =
        S3RE_CALL(0x0061c4f0, msvc6::old_ios::Host_Ostream_PutChar)(stream, nullptr, '\n');
    S3RE_CALL(0x004063f0, ostream_ApplyManipulator)(afterNewline, nullptr, S3RE_CALL(0x00406410, ostream_Flush));
}

}  // namespace s3re::game
