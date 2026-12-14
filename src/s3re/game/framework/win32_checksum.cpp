// The code checksum of the executable (Win32\Detach.cpp; console-r11):
// CConsoleThread::OnStart stores it (through the forwarder 0x60eff0) in the
// build information at 0x7a8000, probably to tell builds apart in
// multiplayer and crash reports.
//
// Win32::priv::ChecksumBlock (0x0061b6a0): fastcall (const DWORD* data in
//   ECX, size in bytes in EDX, 64-bit seed on the stack) ret 8 -> EDX:EAX.
//   The seed's low half is an xor accumulator, its high half a sum. With
//   size >= 4, for i = 0 .. size / 4 (inclusive: one dword more than the
//   block holds, a quirk kept) the value data[i] + i is added to the sum
//   and xor-ed into the other. Result: (sum << 32) + xor, computed with
//   __allmul (0x622a60) as sum * 2^32 (the carry added to EDX is 0).
//   Hooked in every mode (S3RE_HOOK_ALWAYS): a block in S3.EXE's code
//   section is read from the copy made before the hooks were installed
//   (pristine_code.h), in original mode for the original too, so the
//   checksum is the unmodified game's and not changed by the hooks' jumps
//   (which differ from instance to instance: two instances on one machine
//   saw different "versions" and refused each other's LAN game).
// Win32::ChecksumModuleCode (0x0061b6e0): fastcall (HMODULE in ECX) ->
//   EDX:EAX. A module <= 0 (signed) throws ThrowHResult("error check",
//   "Win32\Detach.cpp", line 475, E_INVALIDARG, location ""). Otherwise
//   the checksum starts at 0 and every section (NT headers + 0x18 +
//   SizeOfOptionalHeader + i * 0x28, the count re-read each time) whose
//   GetSectionDetachFlag (0x61b130) has the code bit 0x100 and whose
//   VirtualSize is above 2,000,000 bytes is run through ChecksumBlock (at
//   module + VirtualAddress), chaining the result. In the game that is
//   S3.EXE's .text alone.
//
// The location string gets an allocator byte from an uninitialized local in
// the original, 0 in ours (as in DetachModule); the code after the thrower,
// which would destroy it, is not reached.

#include "game/framework/exception_strings.h"
#include "game/texts.h"
#include "hooks.h"
#include "pristine_code.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"
#include "game/call.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowHResult(const char* text, const char* file, std::int32_t line, std::uint32_t hr,
                                   const msvc6::String* location);  // framework/win32_throwers.cpp
std::uint32_t __fastcall Win32_GetSectionDetachFlag(const std::uint8_t* section,
                                                    const std::uint8_t* ntHeaders);  // framework/win32_detach.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kThrowHResult = 0x00611050;
constexpr std::uintptr_t kGetSectionDetachFlag = 0x0061b130;  // Win32::priv::GetSectionDetachFlag
constexpr std::uintptr_t kChecksumBlock = 0x0061b6a0;

constexpr std::uint32_t kInvalidArg = 0x80070057;  // E_INVALIDARG
constexpr std::uint32_t kLineNullModule = 475;     // Win32\Detach.cpp
constexpr std::uint32_t kDetachExecutable = 0x100;  // GetSectionDetachFlag: a code section
constexpr std::uint32_t kMinimumCodeSize = 2000000;  // smaller code sections are left out

// The parts of the PE headers read.
constexpr std::uint32_t kLfanew = 0x3c;        // IMAGE_DOS_HEADER::e_lfanew
constexpr std::uint32_t kSectionCount = 0x06;  // IMAGE_NT_HEADERS::FileHeader.NumberOfSections
constexpr std::uint32_t kOptionalSize = 0x14;  // FileHeader.SizeOfOptionalHeader
constexpr std::uint32_t kFirstSection = 0x18;  // the optional header's start
constexpr std::uint32_t kSectionSize = 0x28;   // IMAGE_SECTION_HEADER
constexpr std::uint32_t kSectionVirtualSize = 0x08;
constexpr std::uint32_t kSectionAddress = 0x0c;

using ThrowLocationFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                          std::uint32_t code, const String* location);
using SectionFlagFn = std::uint32_t(__fastcall*)(const void* section, const void* ntHeaders);

template <typename T>
T Read(const std::uint8_t* p, std::uint32_t offset) {
    T value;
    std::memcpy(&value, p + offset, sizeof(T));
    return value;
}

}  // namespace

std::uint64_t __fastcall Win32_ChecksumBlock(const std::uint32_t* data, std::uint32_t size, std::uint32_t seedXor,
                                             std::uint32_t seedSum);
using ChecksumBlockFn = decltype(&Win32_ChecksumBlock);

std::uint64_t __fastcall Win32_ChecksumBlockOfPristineCode(const std::uint32_t* data, std::uint32_t size,
                                                            std::uint32_t seedXor, std::uint32_t seedSum);

S3RE_HOOK_ALWAYS(0x0061b6a0, Win32_ChecksumBlock, ChecksumBlockFn, Original_Win32_ChecksumBlock,
                 Win32_ChecksumBlockOfPristineCode);

// The installed hook: the block as loaded (the copy without the hooks'
// jumps), then the original (original mode) or ours. The size argument
// counts bytes; ChecksumBlock reads one dword more than it holds.
std::uint64_t __fastcall Win32_ChecksumBlockOfPristineCode(const std::uint32_t* data, std::uint32_t size,
                                                            std::uint32_t seedXor, std::uint32_t seedSum) {
    std::uint64_t stored = 0;
    if (pristine::StoredChecksum(data, size, seedXor, seedSum, &stored)) {
        return stored;  // the host from its image data file: no code, its checksum
    }
    const auto* pristine = static_cast<const std::uint32_t*>(pristine::CodeView(data, (size & ~3u) + 4));
    if (hooks::OriginalMode()) {
        return Original_Win32_ChecksumBlock(pristine, size, seedXor, seedSum);
    }
    return Win32_ChecksumBlock(pristine, size, seedXor, seedSum);
}

// Purpose: adds one block of code to the executable's checksum (a sum and
// an xor of its dwords).
std::uint64_t __fastcall Win32_ChecksumBlock(const std::uint32_t* data, std::uint32_t size, std::uint32_t seedXor,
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

std::uint64_t __fastcall Win32_ChecksumModuleCode(const void* module);
using ChecksumModuleCodeFn = decltype(&Win32_ChecksumModuleCode);

S3RE_HOOK(0x0061b6e0, Win32_ChecksumModuleCode, ChecksumModuleCodeFn, Original_Win32_ChecksumModuleCode,
          Win32_ChecksumModuleCode);

// Purpose: computes a checksum of the executable's code section at start-up
// (kept in the build information, probably to recognize modified or
// different builds).
std::uint64_t __fastcall Win32_ChecksumModuleCode(const void* module) {
    std::uint64_t checksum = 0;
    if (static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(module)) <= 0) {
        String location;
        framework::MakeEmpty(&location, 0);
        framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), 0);
        S3RE_CALL_AS(kThrowHResult, Win32_ThrowHResult, ThrowLocationFn)(
            texts::kErrorCheck.c_str(), texts::kDetachFile.c_str(), kLineNullModule, kInvalidArg, &location);
        framework::EraseAndFree(&location);  // not reached: ThrowHResult throws
        return checksum;
    }
    const auto* base = static_cast<const std::uint8_t*>(module);
    const std::uint8_t* nt = base + Read<std::int32_t>(base, kLfanew);
    for (std::uint32_t i = 0; i < Read<std::uint16_t>(nt, kSectionCount); ++i) {
        const std::uint8_t* section = nt + kFirstSection + Read<std::uint16_t>(nt, kOptionalSize) + i * kSectionSize;
        if ((S3RE_CALL_AS(kGetSectionDetachFlag, Win32_GetSectionDetachFlag, SectionFlagFn)(section, nt) &
             kDetachExecutable) == 0) {
            continue;
        }
        const std::uint32_t size = Read<std::uint32_t>(section, kSectionVirtualSize);
        if (size <= kMinimumCodeSize) {
            continue;
        }
        const auto* code = reinterpret_cast<const std::uint32_t*>(base + Read<std::uint32_t>(section, kSectionAddress));
        checksum = S3RE_CALL_AS(kChecksumBlock, Win32_ChecksumBlockOfPristineCode, ChecksumBlockFn)(
            code, size, static_cast<std::uint32_t>(checksum), static_cast<std::uint32_t>(checksum >> 32));
    }
    return checksum;
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

// ChecksumBlock: random blocks (the dword past the end is in the buffer),
// sizes around the multiples of 4 and below 4, random seeds; the whole
// 64-bit result is compared.
int CompareChecksumBlock(test::Context& ctx, ChecksumBlockFn candidate, int cases) {
    int failures = 0;
    std::vector<std::uint32_t> data(80);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(data.data(), data.size() * 4);
        const std::uint32_t size = rng.Chance(1, 8) ? rng.Below(4) : rng.Below(300);
        const std::uint32_t seedXor = rng.Next32();
        const std::uint32_t seedSum = rng.Next32();
        const std::uint64_t expected = Original_Win32_ChecksumBlock(data.data(), size, seedXor, seedSum);
        const std::uint64_t actual = candidate(data.data(), size, seedXor, seedSum);
        if (!S3RE_EXPECT_EQ(expected, actual)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: size %u", i, size);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: stops at the last whole dword (without the quirk's extra one).
std::uint64_t __fastcall WrongChecksumBlock(const std::uint32_t* data, std::uint32_t size, std::uint32_t seedXor,
                                            std::uint32_t seedSum) {
    std::uint32_t mixed = seedXor;
    std::uint32_t sum = seedSum;
    for (std::uint32_t i = 0; i < size / 4; ++i) {
        sum += data[i] + i;
        mixed ^= data[i] + i;
    }
    return (static_cast<std::uint64_t>(sum) << 32) + mixed;
}

// ChecksumModuleCode: a fake module of a few MB (sections of every kind,
// some code sections above and below the 2,000,000-byte limit) or a module
// <= 0 (the throw, caught). GetSectionDetachFlag and ChecksumBlock run
// (both verified).
struct ModuleOutcome {
    std::uint64_t result = 0;
    test::CaughtException caught;
};

std::uint64_t RunChecksumGuarded(ChecksumModuleCodeFn fn, const void* module, test::CaughtException* caught) {
    __try {
        return fn(module);
    } __except (test::CatchGameException(GetExceptionInformation(), caught)) {
        return 0xdead;
    }
}

constexpr std::uint32_t kFakeModuleSize = 0x480000;

void BuildFakeModule(test::Rng& rng, std::vector<std::uint8_t>& image) {
    const std::uint32_t lfanew = 0x80 + rng.Below(0x40);
    std::memset(image.data(), 0, 0x1000);
    std::memcpy(image.data() + kLfanew, &lfanew, 4);
    const std::uint16_t sections = static_cast<std::uint16_t>(rng.Below(7));
    const std::uint16_t optional = rng.Chance(1, 2) ? 0xe0 : 0x60;
    std::uint8_t* nt = image.data() + lfanew;
    std::memcpy(nt + kSectionCount, &sections, 2);
    std::memcpy(nt + kOptionalSize, &optional, 2);
    const std::uint32_t resources = 0x3000;
    std::memcpy(nt + 0x88, &resources, 4);
    for (std::uint32_t i = 0; i < sections; ++i) {
        std::uint8_t* section = nt + kFirstSection + optional + i * kSectionSize;
        const std::uint32_t kinds[] = {0x20000000u, 0x20000000u, 0x02000000u, 0x80000000u, 0x40000000u, 0u};
        const std::uint32_t characteristics = kinds[rng.Below(6)] | (rng.Next32() & 0x1ffffffu);
        const std::uint32_t sizes[] = {kMinimumCodeSize, kMinimumCodeSize + 1, kMinimumCodeSize + 1 + rng.Below(4096),
                                       rng.Below(kMinimumCodeSize), kMinimumCodeSize + 3};
        const std::uint32_t size = sizes[rng.Below(5)];
        const std::uint32_t address = 0x1000 + rng.Below(0x40000) * 4 + rng.Below(4);
        std::memcpy(section + kSectionVirtualSize, &size, 4);
        std::memcpy(section + kSectionAddress, rng.Chance(1, 8) ? &resources : &address, 4);
        std::memcpy(section + 0x24, &characteristics, 4);
    }
}

int CompareChecksumModule(test::Context& ctx, ChecksumModuleCodeFn candidate, int cases) {
    int failures = 0;
    std::vector<std::uint8_t> image(kFakeModuleSize);
    ctx.rng().Fill(image.data(), image.size());
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        BuildFakeModule(rng, image);
        const std::uint32_t kind = rng.Below(16);
        const void* module = image.data();
        if (kind == 0) {
            module = nullptr;
        } else if (kind == 1) {
            module = reinterpret_cast<const void*>(static_cast<std::uintptr_t>(0x80000000u | rng.Next32()));
        } else if (kind == 2) {
            module = reinterpret_cast<const void*>(static_cast<std::uintptr_t>(0x00400000));  // S3.EXE itself
        }
        ModuleOutcome expected;
        ModuleOutcome actual;
        expected.result = RunChecksumGuarded(Original_Win32_ChecksumModuleCode, module, &expected.caught);
        actual.result = RunChecksumGuarded(candidate, module, &actual.caught);
        bool same = S3RE_EXPECT_EQ(expected.result, actual.result);
        same = S3RE_EXPECT(expected.caught == actual.caught) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: kind %u", i, kind);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: takes code sections of exactly 2,000,000 bytes too.
std::uint64_t __fastcall WrongChecksumModule(const void* module) {
    if (static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(module)) <= 0) {
        return Win32_ChecksumModuleCode(module);
    }
    const auto* base = static_cast<const std::uint8_t*>(module);
    const std::uint8_t* nt = base + Read<std::int32_t>(base, kLfanew);
    std::uint64_t checksum = 0;
    for (std::uint32_t i = 0; i < Read<std::uint16_t>(nt, kSectionCount); ++i) {
        const std::uint8_t* section = nt + kFirstSection + Read<std::uint16_t>(nt, kOptionalSize) + i * kSectionSize;
        const std::uint32_t size = Read<std::uint32_t>(section, kSectionVirtualSize);
        if ((S3RE_CALL_AS(kGetSectionDetachFlag, Win32_GetSectionDetachFlag, SectionFlagFn)(section, nt) &
             kDetachExecutable) != 0 &&
            size >= kMinimumCodeSize) {
            const auto* code =
                reinterpret_cast<const std::uint32_t*>(base + Read<std::uint32_t>(section, kSectionAddress));
            checksum = Win32_ChecksumBlock(code, size, static_cast<std::uint32_t>(checksum),
                                           static_cast<std::uint32_t>(checksum >> 32));
        }
    }
    return checksum;
}

}  // namespace

S3RE_TEST(Win32Checksum_MatchOriginal) {
    CompareChecksumBlock(ctx, &Win32_ChecksumBlock, 5000);
    CompareChecksumModule(ctx, &Win32_ChecksumModuleCode, 300);
}

S3RE_TEST(Win32Checksum_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareChecksumBlock(probe, &WrongChecksumBlock, 500) > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    S3RE_EXPECT(CompareChecksumModule(probe2, &WrongChecksumModule, 300) > 0);
}

}  // namespace s3re::game

namespace s3re::game {

// The hooks' jumps in S3.EXE's code must not change the checksum: the game
// in memory, with every hook installed, reports the unmodified file's code
// checksum (computed from the GOG S3.EXE's .text with the same algorithm:
// xor 0x3c44fe57, sum 0x3d439f21), through ChecksumModuleCode called at its
// address as CConsoleThread::OnStart does (via 0x60eff0).
S3RE_TEST(Win32Checksum_UnmodifiedGameCode) {
    constexpr std::uintptr_t kChecksumModuleCode = 0x0061b6e0;  // Win32::ChecksumModuleCode (hooked)
    const std::uint64_t checksum =
        S3RE_CALL(kChecksumModuleCode, Win32_ChecksumModuleCode)(GetModuleHandleW(nullptr));
    S3RE_EXPECT_EQ(static_cast<std::uint32_t>(checksum), 0x3c44fe57u);
    S3RE_EXPECT_EQ(static_cast<std::uint32_t>(checksum >> 32), 0x3d439f21u);
}

}  // namespace s3re::game
