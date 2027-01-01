// The checksum of the executable's code (Win32\Detach.cpp), kept in the build information.

#include "game/framework/win32_checksum.h"
#include "game/framework/win32_detach.h"
#include "game/framework/win32_throwers.h"
#include "game/strings.h"
#include "game/texts.h"
#include "registration.h"

#include "game/call.h"
#include "msvc6/address_number.h"
#include "game/raw.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kInvalidArg = 0x80070057;    // E_INVALIDARG
constexpr std::uint32_t kLineNullModule = 475;       // Win32\Detach.cpp
constexpr std::uint32_t kDetachExecutable = 0x100;   // GetSectionDetachFlag: a code section
constexpr std::uint32_t kMinimumCodeSize = 2000000;  // smaller code sections are left out

// The parts of the PE headers read.
constexpr std::uint32_t kLfanew = 0x3c;        // IMAGE_DOS_HEADER::e_lfanew
constexpr std::uint32_t kSectionCount = 0x06;  // IMAGE_NT_HEADERS::FileHeader.NumberOfSections
constexpr std::uint32_t kOptionalSize = 0x14;  // FileHeader.SizeOfOptionalHeader
constexpr std::uint32_t kFirstSection = 0x18;  // the optional header's start
constexpr std::uint32_t kSectionSize = 0x28;   // IMAGE_SECTION_HEADER
constexpr std::uint32_t kSectionVirtualSize = 0x08;
constexpr std::uint32_t kSectionAddress = 0x0c;

template <typename T>
T Read(const std::uint8_t* p, std::uint32_t offset) {
    T value;
    std::memcpy(&value, p + offset, sizeof(T));
    return value;
}

}  // namespace

std::uint64_t Win32_ChecksumBlock(const std::uint32_t* data, std::uint32_t size, std::uint32_t seedXor,
                                  std::uint32_t seedSum);

std::uint64_t Win32_ChecksumBlockOfPristineCode(const std::uint32_t* data, std::uint32_t size, std::uint32_t seedXor,
                                                std::uint32_t seedSum);

S3RE_FUNCTION(0x0061b6a0, Win32_ChecksumBlockOfPristineCode);

// The sum of a block of code (size in bytes).
std::uint64_t Win32_ChecksumBlockOfPristineCode(const std::uint32_t* data, std::uint32_t size, std::uint32_t seedXor,
                                                std::uint32_t seedSum) {
    return Win32_ChecksumBlock(data, size, seedXor, seedSum);
}

// Adds one block of code to the executable's checksum: the high half is the sum, the low half the xor of its dwords,
// each with its index added.
std::uint64_t Win32_ChecksumBlock(const std::uint32_t* data, std::uint32_t size, std::uint32_t seedXor,
                                  std::uint32_t seedSum) {
    std::uint32_t mixed = seedXor;
    std::uint32_t sum = seedSum;
    if (size >= 4) {
        const std::uint32_t last = size >> 2;
        for (std::uint32_t i = 0; i <= last; ++i) {  // one dword past the block (original quirk)
            const std::uint32_t value = data[i] + i;
            sum += value;
            mixed ^= value;
        }
    }
    return (static_cast<std::uint64_t>(sum) << 32) + mixed;
}

std::uint64_t Win32_ChecksumModuleCode(const void* module);

S3RE_FUNCTION(0x0061b6e0, Win32_ChecksumModuleCode);

// The checksum of the executable's code sections above 2,000,000 bytes, which is S3.EXE's .text alone (probably to
// recognize modified or different builds).
std::uint64_t Win32_ChecksumModuleCode(const void* module) {
    std::uint64_t checksum = 0;
    if (module == nullptr) {
        std::string location = texts::kEmpty.c_str();
        Win32_ThrowHResult(texts::kErrorCheck.c_str(), texts::kDetachFile.c_str(), kLineNullModule, kInvalidArg,
                           &location);
        return checksum;
    }
    const auto* base = static_cast<const std::uint8_t*>(module);
    const std::uint8_t* nt = base + Read<std::int32_t>(base, kLfanew);
    for (std::uint32_t i = 0; i < Read<std::uint16_t>(nt, kSectionCount); ++i) {
        const std::uint8_t* section = nt + kFirstSection + Read<std::uint16_t>(nt, kOptionalSize) + i * kSectionSize;
        if ((Win32_GetSectionDetachFlag(section, nt) & kDetachExecutable) == 0) {
            continue;
        }
        const std::uint32_t size = Read<std::uint32_t>(section, kSectionVirtualSize);
        if (size <= kMinimumCodeSize) {
            continue;
        }
        const auto* code = &RawAt<std::uint32_t>(module, Read<std::uint32_t>(section, kSectionAddress));
        checksum = Win32_ChecksumBlockOfPristineCode(code, static_cast<std::uint32_t>(size),
                                                     static_cast<std::uint32_t>(checksum),
                                                     static_cast<std::uint32_t>(checksum >> 32));
    }
    return checksum;
}

}  // namespace s3re::game
