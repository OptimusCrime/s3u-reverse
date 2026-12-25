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

// Functions (Windows' own names: system/files.cpp).

// Opens or makes a file; NoFile() if it can't.
void* OpenFileHandle(const char* name, std::uint32_t access, std::uint32_t share, void* security,
                     std::uint32_t disposition, std::uint32_t flags, void* templateFile);
// Reads bytes from where the file stands.
int ReadFromFile(void* file, void* buffer, std::uint32_t size, std::uint32_t* done, void* overlapped);
// Writes bytes there.
int WriteToFile(void* file, const void* buffer, std::uint32_t size, std::uint32_t* done, void* overlapped);
// How many bytes a file has.
std::uint32_t SizeOfFile(void* file, std::uint32_t* high);
// Moves the place where reading and writing goes on.
std::uint32_t MoveInFile(void* file, std::int32_t low, std::int32_t* high, std::uint32_t method);
// Makes a file (or plain memory) mappable.
void* MapFileIntoMemory(void* file, void* security, std::uint32_t protect, std::uint32_t sizeHigh,
                        std::uint32_t sizeLow, const char* name);
// Shows a part of it in memory.
void* ViewMappedFile(void* mapping, std::uint32_t access, std::uint32_t offsetHigh, std::uint32_t offsetLow,
                     std::uintptr_t size);
// Ends that.
int CloseFileView(const void* view);
// Copies a file.
int CopyFileTo(const char* existing, const char* target, int failIfExists);
// Renames or moves a file.
int MoveFileTo(const char* existing, const char* target);
// Deletes a file.
int RemoveFile(const char* path);
// Sets a file's attributes (read-only, ...).
int SetFileFlags(const char* name, std::uint32_t attributes);
// Makes a folder.
int CreateFolder(const char* path, void* security);
// The first file with a name like this, as a FoundFile; NoFile() if none.
void* FindFirst(const char* name, void* data);
// Ends the search.
int FindEnd(void* find);
// The folder that relative names start from.
std::uint32_t WorkingFolder(std::uint32_t size, char* buffer);
// Changes it.
int SetWorkingFolder(const char* path);
// The folder for files that are not kept.
std::uint32_t TemporaryFolder(std::uint32_t size, char* buffer);
// A name no file there has.
std::uint32_t TemporaryFileName(const char* folder, const char* prefix, std::uint32_t unique, char* name);
// What a drive is (5: for CDs).
std::uint32_t KindOfDrive(const char* root);

}  // namespace s3re
