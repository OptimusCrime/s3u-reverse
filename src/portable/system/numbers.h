#pragma once

// Numbers of LastSystemError (system/program.h) and of the functions' parameters that
// only this program's own functions need: the game's are in the headers of
// s3re/system. All are Windows', because the game reads and logs them.

#include <cstdint>

namespace s3re::portable {

constexpr std::uint32_t kErrorNone = 0;
constexpr std::uint32_t kErrorInvalidHandle = 6;
constexpr std::uint32_t kErrorInUse = 32;  // another has the file open
constexpr std::uint32_t kErrorFileExists = 80;
constexpr std::uint32_t kErrorInvalidParameter = 87;
constexpr std::uint32_t kErrorRoomTooSmall = 122;
constexpr std::uint32_t kErrorLibraryNotFound = 126;
constexpr std::uint32_t kErrorFunctionNotFound = 127;
constexpr std::uint32_t kErrorNegativePlace = 131;
constexpr std::uint32_t kErrorAlreadyExists = 183;
constexpr std::uint32_t kErrorNoSuchOption = 203;
constexpr std::uint32_t kErrorNoErrorText = 317;
constexpr std::uint32_t kErrorInvalidAddress = 487;
constexpr std::uint32_t kErrorEmptyFile = 1006;

// OpenFileHandle: whether the file has to be there (the other two: system/files.h).
constexpr std::uint32_t kFileCreateNew = 1;
constexpr std::uint32_t kFileOpenAlways = 4;
constexpr std::uint32_t kFileEmptyExisting = 5;

// Waiting.
constexpr std::uint32_t kWaitForever = 0xffffffff;
constexpr std::uint32_t kWaitTimeIsOver = 0x102;
constexpr std::uint32_t kWaitFailed = 0xffffffff;

}  // namespace s3re::portable
