// Writing to the old (pre-standard) iostreams of the statically linked
// MSVCIRT: `stream << text`, `<< endl` and `<< hex` as the game's code
// inlines them. Layouts and the host's versions: msvc6/host_crt_iostream.h.
#pragma once

#include "game/call.h"
#include "game/globals.h"
#include "msvc6/host_crt_iostream.h"

#include <cstdint>

namespace s3re::msvc6 {
void Ios_Lock(old_ios::Ios* stream);    // msvc6/old_iostream.cpp
void Ios_Unlock(old_ios::Ios* stream);  // msvc6/old_iostream.cpp
std::uint32_t Ios_Setf(old_ios::Ios* self, std::uint32_t flags,
                       std::uint32_t mask);  // msvc6/old_iostream.cpp
}  // namespace s3re::msvc6

namespace s3re::msvc6::old_ios {
Ostream* Host_Ostream_PutText(Ostream* self, const char* text);  // msvc6/host_crt_iostream.cpp
Ostream* Host_Ostream_PutChar(Ostream* self, std::uint32_t c);   // msvc6/host_crt_iostream.cpp

inline Ostream* PutText(Ostream* stream, const char* text) {
    return Host_Ostream_PutText(stream, text);
}

}  // namespace s3re::msvc6::old_ios

namespace s3re::game {

using StreamManipulator = msvc6::old_ios::Ostream* (*)(msvc6::old_ios::Ostream* stream);

// framework/console_thread_small.cpp
msvc6::old_ios::Ostream* ostream_ApplyManipulator(msvc6::old_ios::Ostream* self,
                                                            StreamManipulator manipulator);
msvc6::old_ios::Ostream* ostream_Flush(msvc6::old_ios::Ostream* stream);

// "<< endl" as the original writes it: put('\n'), then the flush manipulator.
inline void EndLine(msvc6::old_ios::Ostream* stream) {
    msvc6::old_ios::Ostream* const afterNewline =
        msvc6::old_ios::Host_Ostream_PutChar(stream, '\n');
    ostream_ApplyManipulator(afterNewline, &ostream_Flush);
}

}  // namespace s3re::game
