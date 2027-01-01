// Makes every page of a memory range a private copy, so that a file mapped copy-on-write (the graphics and sound files
// when the game is started from CD) no longer needs the medium (Win32\Detach.cpp).

#include "game/framework/win32_detach.h"
#include "game/framework/win32_throwers.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/memory.h"
#include "system/program.h"
#include "game/call.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kUnexpected = 0x8000ffff;  // E_UNEXPECTED

// Source lines of the checks (Win32\Detach.cpp).
constexpr std::uint32_t kLineProtectChanged = 119;
constexpr std::uint32_t kLineProtect = 123;
constexpr std::uint32_t kLineRestore = 149;
constexpr std::uint32_t kLineQuery = 159;

void ThrowWin32Error(std::uint32_t line) {
    const std::string message{};
    const std::uint32_t error = LastSystemError();
    Win32_ThrowWin32Error(texts::kFalse, texts::kDetachFile, line, error, &message);
}

void ThrowUnexpected(std::uint32_t line) {
    const std::string message{};
    Win32_ThrowHResult(texts::kErrorCheck, texts::kDetachFile, line, kUnexpected, &message);
}

// A section's characteristics in the program file (IMAGE_SCN_MEM_*).
constexpr std::uint32_t kSectionDiscardable = 0x02000000;
constexpr std::uint32_t kSectionCode = 0x20000000;
constexpr std::uint32_t kSectionReadable = 0x40000000;
constexpr std::uint32_t kSectionWritable = 0x80000000;

// One read and write per page: a copy-on-write page becomes private.
void TouchPages(std::uint8_t* begin, const std::uint8_t* end) {
    for (std::uint8_t* page = begin; page < end; page += g_detachPageSize.get()) {
        void* const start = page;
        volatile std::uint32_t* const dword = static_cast<volatile std::uint32_t*>(start);
        *dword = *dword;
    }
}

}  // namespace

std::uint32_t Win32_DetachMemory(void* start, std::uint32_t size);

S3RE_FUNCTION(0x0061ab60, Win32_DetachMemory);

// Copies a mapped file's pages into private memory, so the game keeps running when its CD is taken out ("detach" option
// of the graphics and sound loaders). Pages that are not writable get another protection for the time of the copy.
std::uint32_t Win32_DetachMemory(void* start, std::uint32_t size) {
    if (g_detachPageSize.get() == 0) {
        SystemProperties info;
        DescribeComputer(&info);
        g_detachPageSize.get() = info.page_bytes;
    }
    std::uint8_t* address = static_cast<std::uint8_t*>(start);
    std::uint8_t* const end = address + size;
    while (address < end) {
        MemoryRegion region;
        if (DescribeMemory(address, &region, sizeof(region)) != sizeof(region)) {
            ThrowUnexpected(kLineQuery);
            return 0;
        }
        std::uint8_t* const base = static_cast<std::uint8_t*>(region.start);
        std::uint8_t* regionEnd = base + region.bytes;
        if (regionEnd > end) {
            regionEnd = end;
        }
        if (region.state != kPagesInUse) {
            continue;  // (original bug: the walk doesn't advance)
        }
        const std::uint32_t protect = region.protection;
        if ((protect & kPageGuard) == 0 && protect != kPageNoAccess) {
            const bool copyOnWrite = protect == kPagePrivateCopy || protect == kPageCodePrivateCopy;
            if (!copyOnWrite) {
                std::uint32_t old = 0;
                if (ChangeMemoryAccess(region.start, static_cast<std::uint32_t>(regionEnd - base), kPageCodeReadWrite,
                                       &old) == 0) {
                    ThrowWin32Error(kLineProtect);
                    return 0;
                }
                if (old != region.protection) {
                    ChangeMemoryAccess(region.start, static_cast<std::uint32_t>(regionEnd - base), old, &old);
                    ThrowUnexpected(kLineProtectChanged);
                    return 0;
                }
            }
            TouchPages(base, regionEnd);
            if (!copyOnWrite) {
                std::uint32_t old = 0;
                if (ChangeMemoryAccess(region.start, static_cast<std::uint32_t>(regionEnd - base), region.protection,
                                       &old) == 0) {
                    ThrowWin32Error(kLineRestore);
                    return 0;
                }
            }
        }
        address = regionEnd;
    }
    return 0;
}

namespace {

constexpr std::uint32_t kSectionCharacteristics = 0x24;  // IMAGE_SECTION_HEADER::Characteristics
constexpr std::uint32_t kSectionVirtualAddress = 0x0c;
constexpr std::uint32_t kResourceDirectoryAddress = 0x88;  // IMAGE_NT_HEADERS: DataDirectory[2].VirtualAddress
constexpr std::uint32_t kDetachExecutable = 0x100;
constexpr std::uint32_t kDetachReadOnly = 0x200;
constexpr std::uint32_t kDetachWritable = 0x400;
constexpr std::uint32_t kDetachResources = 0x800;
constexpr std::uint32_t kDetachSkip = 0x1000;

std::uint32_t ReadDword(const std::uint8_t* p, std::uint32_t offset) {
    std::uint32_t value;
    std::memcpy(&value, p + offset, sizeof(value));
    return value;
}

}  // namespace

// Decides how a section of a module is detached from its medium (code, resources, writable or read-only data, or left
// alone).
std::uint32_t Win32_GetSectionDetachFlag(const std::uint8_t* section, const std::uint8_t* ntHeaders) {
    const std::uint32_t flags = ReadDword(section, kSectionCharacteristics);
    if ((flags & kSectionCode) != 0) {
        return kDetachExecutable;
    }
    if (ReadDword(ntHeaders, kResourceDirectoryAddress) == ReadDword(section, kSectionVirtualAddress)) {
        return kDetachResources;
    }
    if ((flags & kSectionDiscardable) != 0) {
        return kDetachSkip;
    }
    if ((flags & kSectionWritable) != 0) {
        return kDetachWritable;
    }
    return (flags & kSectionReadable) != 0 ? kDetachReadOnly : kDetachSkip;
}

S3RE_FUNCTION(0x0061b130, Win32_GetSectionDetachFlag);

}  // namespace s3re::game
