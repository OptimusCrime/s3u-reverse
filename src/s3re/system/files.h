#pragma once

// Files and mapped files as the system's file functions (g_importCreateFileA
// and its relatives, game/globals.h) take them: the values of the flags and
// the record of a found file. framework/windows_layouts.cpp compares all of
// them with Windows' own.

#include "system/clock.h"

#include <cstdint>

namespace s3re {

// What a file is opened for, and what others may do with it meanwhile.
constexpr std::uint32_t kFileReadAccess = 0x80000000;
constexpr std::uint32_t kFileWriteAccess = 0x40000000;
constexpr std::uint32_t kFileShareRead = 1;

// Whether the file has to be there.
constexpr std::uint32_t kFileCreateAlways = 2;
constexpr std::uint32_t kFileOpenExisting = 3;

constexpr std::uint32_t kFileNormal = 0x80;                  // no special attribute
constexpr std::uint32_t kFileSequentialRead = 0x08000000;    // a hint: read from start to end

// Where a file position is counted from.
constexpr std::int32_t kSeekFromStart = 0;
constexpr std::int32_t kSeekFromHere = 1;
constexpr std::int32_t kSeekFromEnd = 2;

// Views of a mapped file.
constexpr std::uint32_t kViewPrivateCopy = 1;  // written pages are the program's own
constexpr std::uint32_t kViewRead = 4;

// The answer of the functions that open or search files when they fail.
__forceinline void* NoFile() { return reinterpret_cast<void*>(static_cast<std::intptr_t>(-1)); }

// A file found by its name pattern.
struct FoundFile {
    std::uint32_t attributes;
    FileTime created;
    FileTime last_read;
    FileTime last_written;
    std::uint32_t size_high;
    std::uint32_t size_low;
    std::uint32_t reserved[2];
    char name[260];
    char short_name[14];
};
static_assert(sizeof(FoundFile) == 0x140);

}  // namespace s3re
