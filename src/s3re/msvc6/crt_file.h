#pragma once

// The MSVC 6 C runtime's FILE (_iob entries such as stdout 0x7a5a70 and
// stderr 0x7a5a90, game/globals.h; the host's stdio, host_crt_stdio.cpp).

#include <cstdint>

namespace s3re::msvc6 {

#pragma pack(push, 1)
struct Msvc6File {
    char* ptr;            // +0x00 _ptr
    std::int32_t cnt;     // +0x04 _cnt
    char* base;           // +0x08 _base
    std::int32_t flag;    // +0x0c _flag
    std::int32_t file;    // +0x10 _file
    char charbuf[4];      // +0x14 _charbuf: the buffer of an unbuffered file (an int; two bytes used)
    std::int32_t bufsiz;  // +0x18 _bufsiz
    char* tmpfname;       // +0x1c _tmpfname
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(Msvc6File) == 0x20);

}  // namespace s3re::msvc6
