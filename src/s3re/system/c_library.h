#pragma once

// More of what the game takes from the system: files, starting threads, the command line and the end of the
// program, the error box.

#include "system/clock.h"
#include "system/files.h"
#include "system/program.h"
#include "system/threads.h"

#include <cstdint>
#include <string>
#include <vector>

namespace s3re {

// Of LastSystemError (system/program.h).
constexpr std::uint32_t kErrorFileNotFound = 2;
constexpr std::uint32_t kErrorPathNotFound = 3;
constexpr std::uint32_t kErrorAccessDenied = 5;
constexpr std::uint32_t kErrorNotEnoughMemory = 8;
constexpr std::uint32_t kErrorNoMoreFiles = 18;

// Files and folders. False, kNoAttributes: see LastSystemError.
constexpr std::uint32_t kNoAttributes = 0xffffffff;
constexpr std::uint32_t kFileReadOnly = 1;
std::uint32_t FileAttributes(const char* path);
bool FindNextFileLike(void* search, FoundFile* found);
// All of a file; empty: there is none, or nothing in it.
std::vector<std::uint8_t> ReadWholeFile(const std::string& path);

// Threads.
using ThreadBody = std::uint32_t (*)(void* argument);
// Null: see LastSystemError. `flags`: 4 = it waits until it is resumed.
void* StartThread(void* security, std::uint32_t stackBytes, ThreadBody body, void* argument, std::uint32_t flags,
                  std::uint32_t* threadNumber);

// The program: its command line (with its own name in front), and its end, at once.
char* ProgramCommandLine();
// How its first window is to be shown (Windows' SW_* numbers), as whoever started it wishes.
int FirstWindowShow();
[[noreturn]] void EndProgram(std::uint32_t code);
[[noreturn]] void KillProgram(std::uint32_t code);  // without the libraries' own ends

// Its file, and a message in front of everything.
bool ProgramPath(char* path, std::uint32_t bytes);
constexpr std::uint32_t kErrorBoxStyle = 0x12010;  // OK, the stop sign, in front of everything of ours
int ShowErrorBox(const char* text, const char* caption, std::uint32_t style);

}  // namespace s3re
