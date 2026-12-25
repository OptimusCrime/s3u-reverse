#ifndef S3RE_MSVC6_SYSTEM_C_H  // (no #pragma once: platform/files_check.cpp has it twice)
#define S3RE_MSVC6_SYSTEM_C_H

// The functions of today's C library that the game's own C runtime
// (msvc6/host_crt_*.cpp) stands on and that the C++ standard does not have, or
// has without what the game relies on: text mode (CR LF in the file, LF in
// memory), share modes, paths with backslashes, the time zone.
//
//   msvc6/system_c.cpp       Microsoft's C library
//   portable/system_c.cpp    our own, for the portable program (docs/portable_plan.md);
//                            compared with Microsoft's by portable_files_check.exe

#include <cstdint>
#include <cstdio>
#include <ctime>
#include <string>

namespace s3re::system_c {

// Files by number (MSVC's _open and so on; the values are its _O_ constants).
constexpr int kReadOnly = 0x0000;
constexpr int kWriteOnly = 0x0001;
constexpr int kReadWrite = 0x0002;
constexpr int kAppend = 0x0008;
constexpr int kCreate = 0x0100;
constexpr int kTruncate = 0x0200;
constexpr int kExclusive = 0x0400;
constexpr int kText = 0x4000;
constexpr int kBinary = 0x8000;
// What others may do with the file meanwhile (_SH_ constants).
constexpr int kDenyReadWrite = 0x10;
constexpr int kDenyWrite = 0x20;
constexpr int kDenyRead = 0x30;
constexpr int kDenyNone = 0x40;

int Open(const char* name, int flags, int share);  // -1: failed
int Close(int number);                             // 0, or -1
int Read(int number, void* buffer, unsigned size);
int Write(int number, const void* buffer, unsigned size);
std::int32_t Seek(int number, std::int32_t offset, int origin);  // the new place, or -1
bool IsText(int number);

// Streams (fopen and so on).
struct Stream;
Stream* StandardOutput();
Stream* StandardError();
Stream* OpenStream(const char* name, const char* mode, int* error);  // `error`: errno's value
int CloseStream(Stream* stream);                                     // 0, or EOF
int NumberOf(Stream* stream);
std::size_t ReadItems(void* buffer, std::size_t size, std::size_t count, Stream* stream);
std::size_t WriteItems(const void* buffer, std::size_t size, std::size_t count, Stream* stream);
int SeekStream(Stream* stream, std::int32_t offset, int origin, int* error);  // 0, or not
std::int32_t PlaceOf(Stream* stream, int* error);                             // -1: failed
int ReadCharacter(Stream* stream);                                            // or EOF
int WriteCharacter(int character, Stream* stream);
int PutBack(int character, Stream* stream);
bool AtEnd(Stream* stream);
bool Failed(Stream* stream);

// A file of our own tools, by the system's own path; null: failed.
std::FILE* OpenFile(const char* path, const char* mode);

int CompareIgnoringCase(const char* a, const char* b);

// Local time.
struct Zone {
    std::int32_t secondsWest;    // of UTC, in winter
    std::int32_t daylightBias;   // added to it in summer (-3600)
    bool hasDaylight;
    std::string names[2];  // winter's and summer's; empty: unknown
};
const Zone& LocalZone();
bool LocalTime(std::int64_t seconds, std::tm* fields);
std::int64_t SecondsOf(const std::tm& utc);

// Starts a program (MSVC's _spawnv; `mode` 0 waits for it). -1: failed, `error` errno's value.
std::intptr_t Spawn(int mode, const char* path, const char* const* arguments, int* error);

}  // namespace s3re::system_c

#endif
