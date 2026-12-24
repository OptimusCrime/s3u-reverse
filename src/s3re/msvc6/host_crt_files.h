#pragma once

// The CRT's file search (msvc6/host_crt_files.cpp): _findfirst 0x6210de,
// _findnext 0x6211ab, _findclose 0x621273, with the MSVC 6 _finddata_t.

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {

inline constexpr std::size_t kFindNameSize = 260;  // MAX_PATH

// The MSVC 6 _finddata_t.
struct Msvc6FindData {
    std::uint32_t attrib;       // +0x00 the file's attributes (_A_SUBDIR = 0x10, ...)
    std::int32_t timeCreate;    // +0x04 time_t
    std::int32_t timeAccess;    // +0x08 time_t
    std::int32_t timeWrite;     // +0x0c time_t
    std::uint32_t size;         // +0x10 bytes
    char name[kFindNameSize];   // +0x14 the file name without its folder
};
static_assert(offsetof(Msvc6FindData, name) == 0x14);
static_assert(sizeof(Msvc6FindData) == 0x118);

std::intptr_t __cdecl HostCrt_FindFirst(const char* pattern, Msvc6FindData* data);        // the search, or -1
std::int32_t __cdecl HostCrt_FindNext(std::intptr_t handle, Msvc6FindData* data);  // 0, or -1 at the end
std::int32_t __cdecl HostCrt_FindClose(std::intptr_t handle);

}  // namespace s3re::msvc6
