// Win32::DetachModule (Win32\Detach.cpp; console-r10): makes the pages of a
// loaded module private copies (Win32::DetachMemory 0x61ab60 per part), so
// that the executable no longer needs its medium (the game started from
// CD); called by Win32::CApplication::DetachFromMedium 0x60edb0.
//
// DetachModule (0x0061b190): stdcall (module, flags) ret 8 -> HRESULT:
//   a module <= 0 (signed): E_INVALIDARG. GetModuleFileNameA(module, root,
//   4) into a 4-byte buffer (0: VERIFY "retval", line 356, ThrowWin32Error);
//   the drive bit: 4 (remote) when every drive bit of flags (0x1f) is set
//   or the path starts with '\' (UNC), else root[3] = 0 and 1 <<
//   (GetDriveTypeA(root) - 2) masked to 0x1f (removable 1, fixed 2, remote
//   4, CD-ROM 8, RAM disk 16; the shift count is taken mod 32 as by `shl`).
//   No flag for the drive: 1 (S_FALSE). Then, with flag 0x1000, the module
//   header (SizeOfHeaders, NT headers +0x54) is detached, else DebugLog
//   "Not detaching the module header"; every section whose
//   GetSectionDetachFlag 0x61b130 is in flags is detached (its
//   VirtualAddress and VirtualSize), the others DebugLog "Not detaching a
//   section". A negative DetachMemory result goes to ThrowHResult("error
//   check", line 380 / 399, result). EAX: the last DetachMemory result (0
//   when none ran).
//
// Quirk kept: GetModuleFileNameA writes at most 4 bytes and the buffer is
//   not initialized, so a path shorter than 3 characters would pass stack
//   leftovers to GetDriveTypeA (module paths are never that short).
// The locations (empty strings) get an allocator byte from an
//   uninitialized local in the original, 0 in ours; the code after the
//   throwers, which destroys them, is not reached.

#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"
#include "game/call.h"
#include "game/debug_log.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_DetachMemory(std::uint32_t start, std::uint32_t size);  // framework/win32_detach.cpp
void __fastcall Win32_ThrowHResult(const char* text, const char* file, std::int32_t line, std::uint32_t hr,
                                   const msvc6::String* location);  // framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp
std::uint32_t __fastcall Win32_GetSectionDetachFlag(const std::uint8_t* section,
                                                    const std::uint8_t* ntHeaders);  // framework/win32_detach.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
constexpr std::uintptr_t kThrowHResult = 0x00611050;
constexpr std::uintptr_t kDetachMemory = 0x0061ab60;         // Win32::DetachMemory (fastcall start, size)
constexpr std::uintptr_t kGetSectionDetachFlag = 0x0061b130;  // Win32::priv::GetSectionDetachFlag
constexpr std::uintptr_t kDebugLog = 0x00428720;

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
constexpr std::uint32_t kLfanew = 0x3c;           // IMAGE_DOS_HEADER::e_lfanew
constexpr std::uint32_t kSectionCount = 0x06;     // IMAGE_NT_HEADERS::FileHeader.NumberOfSections
constexpr std::uint32_t kOptionalSize = 0x14;     // FileHeader.SizeOfOptionalHeader
constexpr std::uint32_t kSizeOfHeaders = 0x54;    // OptionalHeader.SizeOfHeaders
constexpr std::uint32_t kFirstSection = 0x18;     // the optional header's start
constexpr std::uint32_t kSectionSize = 0x28;      // IMAGE_SECTION_HEADER
constexpr std::uint32_t kSectionVirtualSize = 0x08;
constexpr std::uint32_t kSectionAddress = 0x0c;

using ThrowLocationFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                          std::uint32_t code, const String* location);
using DetachMemoryFn = std::int32_t(__fastcall*)(std::uintptr_t start, std::uint32_t size);
using SectionFlagFn = std::uint32_t(__fastcall*)(const void* section, const void* ntHeaders);
using DebugLogFn = void(__cdecl*)(const char* format, ...);

template <typename T>
T Read(const std::uint8_t* p, std::uint32_t offset) {
    T value;
    std::memcpy(&value, p + offset, sizeof(T));
    return value;
}

// The empty location, as the original builds it: _Tidy, then string(text)
// through _Tidy + assign(text, n) and the copy constructor (0x4078a0).
void MakeLocation(String* location) {
    const std::uint8_t allocator = 0;
    framework::MakeEmpty(location, allocator);
    String fromText;
    framework::MakeEmpty(&fromText, allocator);
    msvc6::String_AssignChars(&fromText, nullptr, texts::kEmpty.c_str(), msvc6::detail::Length(texts::kEmpty.c_str()));
    String copy;
    msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu, &allocator);
    msvc6::String_AssignSubstr(location, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

// DetachMemory, with a negative result reported as ThrowHResult.
std::int32_t Detach(std::uintptr_t start, std::uint32_t size, std::uint32_t line) {
    const std::int32_t result = S3RE_CALL_AS(kDetachMemory, Win32_DetachMemory, DetachMemoryFn)(start, size);
    if (result < 0) {
        String location;
        MakeLocation(&location);
        S3RE_CALL_AS(kThrowHResult, Win32_ThrowHResult, ThrowLocationFn)(texts::kErrorCheck.c_str(),
                                                                         texts::kDetachFile.c_str(), line,
                                                                         static_cast<std::uint32_t>(result), &location);
        framework::CallEraseAndFree(&location);  // not reached
    }
    return result;
}

// The drive kind bit of the module's file (see the header comment).
std::uint32_t DriveBit(char* root, std::uint32_t flags) {
    if ((flags & kDriveFlags) == kDriveFlags || root[0] == '\\') {
        return kRemoteBit;
    }
    root[3] = 0;  // the root ("X:\")
    const std::uint32_t type = g_importGetDriveTypeA.get()(root);
    return (1u << ((type - kDriveRemovable) & 31)) & kDriveFlags;
}

}  // namespace

std::uint32_t __stdcall Win32_DetachModule(void* module, std::uint32_t flags);
using DetachModuleFn = std::uint32_t(__stdcall*)(void* module, std::uint32_t flags);

S3RE_HOOK(0x0061b190, Win32_DetachModule, DetachModuleFn, Original_Win32_DetachModule, Win32_DetachModule);

// Purpose: copies a loaded module's pages into memory, so that the game
// keeps running when its CD is taken out ("detach from medium").
std::uint32_t __stdcall Win32_DetachModule(void* module, std::uint32_t flags) {
    if (static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(module)) <= 0) {
        return kInvalidArg;
    }
    char root[kRootSize];
    if (g_importGetModuleFileNameA.get()(module, root, kRootSize) == 0) {
        String location;
        MakeLocation(&location);
        const std::uint32_t error = g_importGetLastError.get()();
        framework::DestroyedOnUnwind(&location, [&] {  // (the location's EH state, b2-part4)
            S3RE_CALL_AS(kThrowWin32Error, Win32_ThrowWin32Error, ThrowLocationFn)(
                texts::kVerifyRetval.c_str(), texts::kDetachFile.c_str(), kLineFileName, error, &location);
        });
        framework::CallEraseAndFree(&location);  // not reached
    }
    const std::uint32_t driveBit = DriveBit(root, flags);
    if ((flags & driveBit) == 0) {
        return kFalse;
    }
    const auto* base = static_cast<const std::uint8_t*>(module);
    const std::uint8_t* nt = base + Read<std::int32_t>(base, kLfanew);
    std::int32_t result = 0;
    if ((flags & kDetachHeader) != 0) {
        result = Detach(reinterpret_cast<std::uintptr_t>(base), Read<std::uint32_t>(nt, kSizeOfHeaders), kLineHeader);
    } else {
        S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, DebugLogFn)(texts::kNotDetachingHeader.c_str());
    }
    const std::uint32_t sections = Read<std::uint16_t>(nt, kSectionCount);
    for (std::uint32_t i = 0; i < sections; ++i) {
        const std::uint8_t* section = nt + kFirstSection + Read<std::uint16_t>(nt, kOptionalSize) + i * kSectionSize;
        if ((flags & S3RE_CALL_AS(kGetSectionDetachFlag, Win32_GetSectionDetachFlag, SectionFlagFn)(section, nt)) !=
            0) {
            result = Detach(reinterpret_cast<std::uintptr_t>(base) + Read<std::uint32_t>(section, kSectionAddress),
                            Read<std::uint32_t>(section, kSectionVirtualSize), kLineSection);
        } else {
            S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, DebugLogFn)(texts::kNotDetachingSection.c_str());
        }
    }
    return static_cast<std::uint32_t>(result);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// A fake module (a buffer with a DOS header, NT headers and random
// sections); GetModuleFileNameA, GetDriveTypeA and GetLastError are
// scripted fakes, DetachMemory and DebugLog are redirected to recording
// fakes (DetachMemory sometimes fails, so ThrowHResult throws, caught with
// CatchGameException). GetSectionDetachFlag runs (verified).

namespace {

struct DetachScript {
    test::Rng rng{1};
    std::vector<std::uint32_t> log;
    std::uintptr_t base = 0;
};
DetachScript* g_detachScript = nullptr;

std::uint32_t __stdcall FakeModuleFileName(const void* module, char* buffer, std::uint32_t size) {
    g_detachScript->log.insert(g_detachScript->log.end(),
                               {0xf11u, reinterpret_cast<std::uintptr_t>(module) == g_detachScript->base, size});
    if (g_detachScript->rng.Chance(1, 8)) {
        return 0;
    }
    const char* path = g_detachScript->rng.Chance(1, 4) ? "\\\\srv\\s3\\S3.EXE" : "D:\\S3\\S3.EXE";
    std::memcpy(buffer, path, size);
    return size;
}

std::uint32_t __stdcall FakeDriveType(const char* root) {
    std::uint32_t bytes;
    std::memcpy(&bytes, root, 4);
    g_detachScript->log.insert(g_detachScript->log.end(), {0xd71u, bytes});
    return g_detachScript->rng.Chance(1, 8) ? g_detachScript->rng.Next32() : g_detachScript->rng.Below(7);
}

std::uint32_t __stdcall FakeDetachLastError() {
    g_detachScript->log.push_back(0x1a5u);
    return 21;
}

std::int32_t __fastcall FakeDetachMemory(std::uintptr_t start, std::uint32_t size) {
    g_detachScript->log.insert(g_detachScript->log.end(),
                               {0xde7u, static_cast<std::uint32_t>(start - g_detachScript->base), size});
    return g_detachScript->rng.Chance(1, 10) ? static_cast<std::int32_t>(0x80004005u)
                                             : static_cast<std::int32_t>(g_detachScript->rng.Below(3));
}

void __cdecl FakeDetachLog(const char* format, ...) {
    g_detachScript->log.insert(g_detachScript->log.end(), {0x109u, static_cast<std::uint32_t>(format[13])});
}

struct DetachOutcome {
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> log;
    test::CaughtException caught;
};

std::uint32_t RunDetachGuarded(DetachModuleFn fn, void* module, std::uint32_t flags, test::CaughtException* caught) {
    __try {
        return fn(module, flags);
    } __except (test::CatchGameException(GetExceptionInformation(), caught)) {
        return 0xdead;
    }
}

DetachOutcome RunDetach(std::vector<std::uint8_t>& image, bool invalid, std::uint32_t flags, std::uint64_t seed,
                        DetachModuleFn fn) {
    DetachOutcome out;
    DetachScript script;
    script.rng = test::Rng(seed);
    script.base = reinterpret_cast<std::uintptr_t>(image.data());
    g_detachScript = &script;
    const GetModuleFileNameAImport nameFake = &FakeModuleFileName;
    const GetDriveTypeAImport driveFake = &FakeDriveType;
    const GetLastErrorImport errorFake = &FakeDetachLastError;
    test::PatchBytes(g_importGetModuleFileNameA.address(), &nameFake, sizeof(nameFake));
    test::PatchBytes(g_importGetDriveTypeA.address(), &driveFake, sizeof(driveFake));
    test::PatchBytes(g_importGetLastError.address(), &errorFake, sizeof(errorFake));
    {
        test::ScopedJump detach(kDetachMemory, reinterpret_cast<const void*>(&FakeDetachMemory));
        test::ScopedJump log(kDebugLog, reinterpret_cast<const void*>(&FakeDetachLog));
        void* module = invalid ? reinterpret_cast<void*>(static_cast<std::uintptr_t>(script.rng.Chance(1, 2) ? 0 : 0x80001000u))
                               : image.data();
        out.eax = RunDetachGuarded(fn, module, flags, &out.caught);
    }
    test::UnpatchBytes(g_importGetLastError.address());
    test::UnpatchBytes(g_importGetDriveTypeA.address());
    test::UnpatchBytes(g_importGetModuleFileNameA.address());
    out.log = std::move(script.log);
    g_detachScript = nullptr;
    return out;
}

std::vector<std::uint8_t> FakeModule(test::Rng& rng) {
    std::vector<std::uint8_t> image(0x1000);
    rng.Fill(image.data(), image.size());
    const std::uint32_t lfanew = 0x80 + rng.Below(0x40);
    std::memcpy(image.data() + kLfanew, &lfanew, 4);
    const std::uint16_t sections = static_cast<std::uint16_t>(rng.Below(9));
    const std::uint16_t optional = 0xe0;
    std::memcpy(image.data() + lfanew + kSectionCount, &sections, 2);
    std::memcpy(image.data() + lfanew + kOptionalSize, &optional, 2);
    std::uint8_t* nt = image.data() + lfanew;
    for (std::uint32_t i = 0; i < sections; ++i) {
        std::uint8_t* section = nt + kFirstSection + optional + i * kSectionSize;
        const std::uint32_t kinds[] = {0x20000000u, 0x02000000u, 0x80000000u, 0x40000000u, 0u};
        const std::uint32_t characteristics = kinds[rng.Below(5)] | (rng.Next32() & 0x1ffffffu);
        std::memcpy(section + 0x24, &characteristics, 4);
        if (rng.Chance(1, 6)) {
            std::memcpy(nt + 0x88, section + kSectionAddress, 4);  // the resource section
        }
    }
    return image;
}

int CompareDetach(test::Context& ctx, DetachModuleFn fn, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        std::vector<std::uint8_t> image = FakeModule(rng);
        const bool invalid = rng.Chance(1, 16);
        std::uint32_t flags = rng.Next32();
        if (rng.Chance(1, 3)) {
            flags |= kDriveFlags;
        }
        const std::uint64_t seed = rng.Next64();
        const DetachOutcome expected = RunDetach(image, invalid, flags, seed, Original_Win32_DetachModule);
        const DetachOutcome actual = RunDetach(image, invalid, flags, seed, fn);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        same = S3RE_EXPECT(expected.caught == actual.caught) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: flags %08x", i, flags);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the header is detached without its flag.
std::uint32_t __stdcall WrongDetachModule(void* module, std::uint32_t flags) {
    return Win32_DetachModule(module, flags | kDetachHeader);
}

}  // namespace

S3RE_TEST(DetachModule_MatchOriginal) {
    CompareDetach(ctx, &Win32_DetachModule, 2000);
}

S3RE_TEST(DetachModule_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareDetach(probe, &WrongDetachModule, 400) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
