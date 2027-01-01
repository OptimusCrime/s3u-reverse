// Makes the pages of the loaded program private copies, so that it no longer needs its medium (Win32\Detach.cpp).

#include "game/framework/win32_detach.h"
#include "game/framework/win32_detach_module.h"
#include "game/framework/win32_throwers.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/files.h"
#include "system/program.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "msvc6/address_number.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kInvalidArg = 0x80070057;  // E_INVALIDARG
constexpr std::uint32_t kFalse = 1;                // S_FALSE: not on a selected drive
constexpr std::uint32_t kDriveFlags = 0x1f;        // removable, fixed, remote, CD-ROM, RAM disk
constexpr std::uint32_t kRemoteBit = 4;
constexpr std::uint32_t kDriveRemovable = 2;  // DRIVE_REMOVABLE: the first type with a bit
constexpr std::uint32_t kDetachHeader = 0x1000;
constexpr std::uint32_t kRootSize = 4;  // "X:\" and its terminator

// Source lines (Win32\Detach.cpp).
constexpr std::uint32_t kLineFileName = 356;
constexpr std::uint32_t kLineHeader = 380;
constexpr std::uint32_t kLineSection = 399;

// The parts of the PE headers DetachModule reads.
constexpr std::uint32_t kLfanew = 0x3c;         // IMAGE_DOS_HEADER::e_lfanew
constexpr std::uint32_t kSectionCount = 0x06;   // IMAGE_NT_HEADERS::FileHeader.NumberOfSections
constexpr std::uint32_t kOptionalSize = 0x14;   // FileHeader.SizeOfOptionalHeader
constexpr std::uint32_t kSizeOfHeaders = 0x54;  // OptionalHeader.SizeOfHeaders
constexpr std::uint32_t kFirstSection = 0x18;   // the optional header's start
constexpr std::uint32_t kSectionSize = 0x28;    // IMAGE_SECTION_HEADER
constexpr std::uint32_t kSectionVirtualSize = 0x08;
constexpr std::uint32_t kSectionAddress = 0x0c;

template <typename T>
T Read(const std::uint8_t* p, std::uint32_t offset) {
    T value;
    std::memcpy(&value, p + offset, sizeof(T));
    return value;
}

// DetachMemory, with a negative result reported as ThrowHResult.
std::int32_t Detach(std::uint8_t* start, std::uint32_t size, std::uint32_t line) {
    const std::int32_t result = static_cast<std::int32_t>(Win32_DetachMemory(start, size));
    if (result < 0) {
        const std::string location;
        Win32_ThrowHResult(texts::kErrorCheck.c_str(), texts::kDetachFile.c_str(), line,
                           static_cast<std::uint32_t>(result), &location);
    }
    return result;
}

// The drive kind bit of the module's file.
std::uint32_t DriveBit(char* root, std::uint32_t flags) {
    if ((flags & kDriveFlags) == kDriveFlags || root[0] == '\\') {
        return kRemoteBit;
    }
    root[3] = 0;  // the root ("X:\")
    const std::uint32_t type = KindOfDrive(root);
    return (1u << ((type - kDriveRemovable) & 31)) & kDriveFlags;
}

}  // namespace

std::uint32_t Win32_DetachModule(void* module, std::uint32_t flags);

S3RE_FUNCTION(0x0061b190, Win32_DetachModule);

// Copies a loaded module's pages into memory, so that the game keeps running when its CD is taken out ("detach from
// medium"). `flags` choose the kinds of drive and the sections (kDetach... of win32_detach.cpp).
std::uint32_t Win32_DetachModule(void* module, std::uint32_t flags) {
    if (module == nullptr) {
        return kInvalidArg;
    }
    char root[kRootSize];
    if (FileOfLibrary(module, root, kRootSize) == 0) {
        const std::string location;
        const std::uint32_t error = LastSystemError();
        Win32_ThrowWin32Error(texts::kVerifyRetval.c_str(), texts::kDetachFile.c_str(), kLineFileName, error,
                              &location);
    }
    const std::uint32_t driveBit = DriveBit(root, flags);
    if ((flags & driveBit) == 0) {
        return kFalse;
    }
    auto* const base = static_cast<std::uint8_t*>(module);
    const std::uint8_t* nt = base + Read<std::int32_t>(base, kLfanew);
    std::int32_t result = 0;
    if ((flags & kDetachHeader) != 0) {
        result = Detach(base, Read<std::uint32_t>(nt, kSizeOfHeaders), kLineHeader);
    } else {
        DebugLog(texts::kNotDetachingHeader);
    }
    const std::uint32_t sections = Read<std::uint16_t>(nt, kSectionCount);
    for (std::uint32_t i = 0; i < sections; ++i) {
        const std::uint8_t* section = nt + kFirstSection + Read<std::uint16_t>(nt, kOptionalSize) + i * kSectionSize;
        if ((flags & Win32_GetSectionDetachFlag(section, nt)) != 0) {
            result = Detach(base + Read<std::uint32_t>(section, kSectionAddress),
                            Read<std::uint32_t>(section, kSectionVirtualSize), kLineSection);
        } else {
            DebugLog(texts::kNotDetachingSection);
        }
    }
    return static_cast<std::uint32_t>(result);
}

}  // namespace s3re::game
