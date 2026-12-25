#pragma once

// What our C runtime (msvc6/host_crt_*.cpp) takes from the system: errors,
// folders, threads and the error box. Locks, the threads' own data and the heap
// are the C++ library's.

#include "system/clock.h"
#include "system/files.h"

#include <cstdint>
#include <string>
#include <vector>

namespace s3re {

// The calling thread's last error, in Windows' numbers.
std::uint32_t LastSystemError();
void SetLastSystemError(std::uint32_t error);
constexpr std::uint32_t kErrorFileNotFound = 2;
constexpr std::uint32_t kErrorPathNotFound = 3;
constexpr std::uint32_t kErrorAccessDenied = 5;
constexpr std::uint32_t kErrorNotEnoughMemory = 8;
constexpr std::uint32_t kErrorNoMoreFiles = 18;

// Files and folders. False (kNoAttributes, NoFile()): see LastSystemError.
bool RenameFile(const char* oldName, const char* newName);
bool MakeFolder(const char* path);
constexpr std::uint32_t kNoAttributes = 0xffffffff;
constexpr std::uint32_t kFileReadOnly = 1;
std::uint32_t FileAttributes(const char* path);
void* FindFirstFileLike(const char* pattern, FoundFile* found);
bool FindNextFileLike(void* search, FoundFile* found);
bool EndFileSearch(void* search);
// All of a file; empty: there is none, or nothing in it.
std::vector<std::uint8_t> ReadWholeFile(const std::string& path);
// A file's time as the clock on the wall shows it; false if it is none.
bool WallClockTime(const FileTime& time, CalendarTime* calendar);

// Purpose: gives a handle back (a program we started and don't wait for).
void CloseSystemHandle(void* handle);

// Threads.
std::uint32_t CurrentThreadNumber();
using ThreadBody = std::uint32_t(__stdcall*)(void* argument);
// Null: see LastSystemError. `flags`: 4 = it waits until it is resumed.
void* StartThread(void* security, std::uint32_t stackBytes, ThreadBody body, void* argument, std::uint32_t flags,
                  std::uint32_t* threadNumber);
// Runs a thread's work; a fault the system wants to end the program for goes to `onFault`.
std::uint32_t RunThreadBody(ThreadBody body, void* argument, void (*onFault)(std::uint32_t code));

// The program: its command line (with its own name in front), and its end, at once.
char* ProgramCommandLine();
// How its first window is to be shown (Windows' SW_* numbers), as whoever started it wishes.
int FirstWindowShow();
[[noreturn]] void EndProgram(std::uint32_t code);
[[noreturn]] void KillProgram(std::uint32_t code);  // without the libraries' own ends

// The C runtime's last words.
bool ProgramPath(char* path, std::uint32_t bytes);
void WriteToErrorOutput(const char* text);
constexpr std::uint32_t kErrorBoxStyle = 0x12010;  // OK, the stop sign, in front of everything of ours
int ShowErrorBox(const char* text, const char* caption, std::uint32_t style);

}  // namespace s3re
