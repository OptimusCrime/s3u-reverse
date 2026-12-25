// Win32::DetachMemory (Win32\Detach.cpp): makes every page of a memory
// range a private copy, so that a file mapped copy-on-write (the graphics
// and sound files when the game is started from CD, "detach") no longer
// needs the medium.
//
// Win32::DetachMemory (0x0061ab60): fastcall (ECX = start, EDX = size).
//   The page size comes from g_detachPageSize (GetSystemInfo on the first
//   call). Walks the range region by region with VirtualQuery (28 bytes;
//   any other result: ThrowHResult("error check", E_UNEXPECTED, line 159)).
//   A region ends at min(base + RegionSize, start + size). Committed
//   regions that are neither guard pages nor PAGE_NOACCESS: unless they
//   are already PAGE_WRITECOPY / PAGE_EXECUTE_WRITECOPY, VirtualProtect to
//   PAGE_EXECUTE_READWRITE (failure: ThrowWin32Error("false", line 123));
//   if the old protection it reports differs from VirtualQuery's, the old
//   one is put back and ThrowHResult(line 119). Then one dword per page,
//   from the region's base, is read and written back (that write makes a
//   copy-on-write page private), and the protection is restored
//   (failure: ThrowWin32Error, line 149). EAX = 0.
//   Quirk kept: a region that isn't committed doesn't advance the walk, so
//   it would loop forever (mapped views are always committed).
// Win32::priv::GetSectionDetachFlag (0x0061b130): fastcall (ECX = an
//   IMAGE_SECTION_HEADER, EDX = the module's IMAGE_NT_HEADERS) -> how
//   DetachModule 0x61b190 treats the section, by its Characteristics
//   (+0x24) in this order: executable (0x20000000) 0x100; the section that
//   holds the resource directory (NT headers +0x88 == its VirtualAddress
//   +0xc) 0x800; discardable (0x02000000) 0x1000; writable (0x80000000)
//   0x400; readable (0x40000000) 0x200; else 0x1000.
//
// The throwers (0x610de0, 0x611050; Win32\Classes.cpp) never return; the
// original's code after them leaves the function, ours returns as well.
// Both get an empty std::string as their message; the original's has an
// allocator byte from an uninitialized local, ours 0 (the string is empty
// and its allocator is never read; the exception copies it on the way to a
// fatal error report).

#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "system/memory.h"
#include "test/difftest.h"
#include "msvc6/string.h"
#include "game/call.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp
void __fastcall Win32_ThrowHResult(const char* text, const char* file, std::int32_t line, std::uint32_t hr,
                                   const msvc6::String* location);  // framework/win32_throwers.cpp

namespace {

constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
constexpr std::uintptr_t kThrowHResult = 0x00611050;

constexpr std::uint32_t kUnexpected = 0x8000ffff;  // E_UNEXPECTED

// Source lines of the checks (Win32\Detach.cpp).
constexpr std::uint32_t kLineProtectChanged = 119;
constexpr std::uint32_t kLineProtect = 123;
constexpr std::uint32_t kLineRestore = 149;
constexpr std::uint32_t kLineQuery = 159;

using ThrowWin32ErrorFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                            std::uint32_t error, const msvc6::String* message);
using ThrowHResultFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                         std::uint32_t result, const msvc6::String* message);

void ThrowWin32Error(std::uint32_t line) {
    const msvc6::String message{};
    const std::uint32_t error = g_importGetLastError.get()();
    S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kFalse, texts::kDetachFile, line,
                                                                             error, &message);
}

void ThrowUnexpected(std::uint32_t line) {
    const msvc6::String message{};
    S3RE_CALL(kThrowHResult, Win32_ThrowHResult)(texts::kErrorCheck, texts::kDetachFile, line,
                                                                    kUnexpected, &message);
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

std::uint32_t __fastcall Win32_DetachMemory(void* start, std::uint32_t size);
using DetachMemoryFn = decltype(&Win32_DetachMemory);

S3RE_HOOK(0x0061ab60, Win32_DetachMemory, DetachMemoryFn, Original_Win32_DetachMemory, Win32_DetachMemory);

// Purpose: copies a mapped file's pages into private memory, so the game
// keeps running when its CD is taken out ("detach" option of the graphics
// and sound loaders).
std::uint32_t __fastcall Win32_DetachMemory(void* start, std::uint32_t size) {
    if (g_detachPageSize.get() == 0) {
        SystemProperties info;
        g_importGetSystemInfo.get()(&info);
        g_detachPageSize.get() = info.page_bytes;
    }
    std::uint8_t* address = static_cast<std::uint8_t*>(start);
    std::uint8_t* const end = address + size;
    while (address < end) {
        MemoryRegion region;
        if (g_importVirtualQuery.get()(address, &region, sizeof(region)) !=
            sizeof(region)) {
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
                if (g_importVirtualProtect.get()(region.start, static_cast<std::uint32_t>(regionEnd - base), kPageCodeReadWrite,
                                                 &old) == 0) {
                    ThrowWin32Error(kLineProtect);
                    return 0;
                }
                if (old != region.protection) {
                    g_importVirtualProtect.get()(region.start, static_cast<std::uint32_t>(regionEnd - base), old, &old);
                    ThrowUnexpected(kLineProtectChanged);
                    return 0;
                }
            }
            TouchPages(base, regionEnd);
            if (!copyOnWrite) {
                std::uint32_t old = 0;
                if (g_importVirtualProtect.get()(region.start, static_cast<std::uint32_t>(regionEnd - base), region.protection, &old) ==
                    0) {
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

// Purpose: Decides how a section of a module is detached from its medium
// (code, resources, writable or read-only data, or left alone).
std::uint32_t __fastcall Win32_GetSectionDetachFlag(const std::uint8_t* section, const std::uint8_t* ntHeaders) {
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

using SectionFlagFn = decltype(&Win32_GetSectionDetachFlag);
S3RE_HOOK(0x0061b130, Win32_GetSectionDetachFlag, SectionFlagFn, Original_Win32_GetSectionDetachFlag,
          Win32_GetSectionDetachFlag);

#if S3RE_WITH_TESTS
namespace {

// Random section headers and NT headers (the flags' bits mostly from the
// four that matter, the addresses sometimes equal). Compared: EAX.
int CompareSectionFlags(test::Context& ctx, SectionFlagFn candidate, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        std::uint8_t section[0x28];
        std::uint8_t nt[0x90];
        ctx.rng().Fill(section, sizeof(section));
        ctx.rng().Fill(nt, sizeof(nt));
        std::uint32_t flags = ctx.rng().Chance(1, 4) ? ctx.rng().Next32() : (ctx.rng().Below(16) << 28);
        if (ctx.rng().Chance(1, 4)) {
            flags |= kSectionDiscardable;
        }
        std::memcpy(section + kSectionCharacteristics, &flags, 4);
        if (ctx.rng().Chance(1, 3)) {
            std::memcpy(nt + kResourceDirectoryAddress, section + kSectionVirtualAddress, 4);
        }
        const std::uint32_t expected = Original_Win32_GetSectionDetachFlag(section, nt);
        if (!S3RE_EXPECT_EQ(expected, candidate(section, nt))) {
            ctx.Fail(__FILE__, __LINE__, "  flags 0x%x", flags);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: tests writable before discardable.
std::uint32_t __fastcall WrongSectionFlag(const std::uint8_t* section, const std::uint8_t* ntHeaders) {
    const std::uint32_t flags = ReadDword(section, kSectionCharacteristics);
    if ((flags & kSectionCode) == 0 && (flags & kSectionWritable) != 0 &&
        ReadDword(ntHeaders, kResourceDirectoryAddress) != ReadDword(section, kSectionVirtualAddress)) {
        return kDetachWritable;
    }
    return Win32_GetSectionDetachFlag(section, ntHeaders);
}

}  // namespace

S3RE_TEST(Win32SectionDetachFlag_MatchOriginal) {
    CompareSectionFlags(ctx, &Win32_GetSectionDetachFlag, 5000);
}

S3RE_TEST(Win32SectionDetachFlag_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareSectionFlags(probe, &WrongSectionFlag, 2000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
