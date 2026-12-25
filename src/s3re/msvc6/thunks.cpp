// The in-process tests of the generated this-adjusting thunks
// (thunks_vtordisp.cpp, thunks_adjustor.cpp; what they are: thunks.h).
//
// A thunk only moves ECX and jumps on, so the test points its target at a
// recorder: for each thunk, the first 5 bytes of the target are
// temporarily replaced by a jump to Recorder (the target's own Detours
// hook, if any, is saved and put back), then the original thunk (its
// Detours trampoline) and ours are called with the same ECX, EDX, three
// stack arguments, from the same call site. Recorder writes down ECX, EDX,
// ESP (relative to the calling frame), the return address and the stack
// arguments it sees, returns a constant and pops the arguments like a
// thiscall function. Both records
// must be equal, and ECX must be this - [this-K] + adjustment as the
// thunk's bytes say. The tests run before the game starts its threads, so
// nothing else runs the patched target meanwhile.

#include "msvc6/thunks.h"

#include "test/difftest.h"

#if S3RE_WITH_TESTS
#include <windows.h>
#include <intrin.h>
#endif

#include <cstring>

namespace s3re::msvc6 {

#if S3RE_WITH_TESTS
namespace {

// What Recorder saw (names that are not register names: inline assembly
// reads them as members).
struct Recorded {
    std::uint32_t thisValue;
    std::uint32_t edxValue;
    std::uint32_t stackPointer;
    std::uint32_t returnAddress;
    std::uint32_t argument0;
    std::uint32_t argument1;
    std::uint32_t argument2;
    std::uint32_t result;

    bool operator==(const Recorded& other) const { return std::memcmp(this, &other, sizeof other) == 0; }
};

Recorded g_recorded;

constexpr std::uint32_t kRecorderResult = 0x5EC0DE42;  // EAX Recorder returns

// The target of every thunk while it is tested: records the registers and
// the stack, then returns like a thiscall function with three arguments.
__declspec(naked) void __cdecl Recorder() {
    __asm {
        mov g_recorded.thisValue, ecx
        mov g_recorded.edxValue, edx
        mov g_recorded.stackPointer, esp
        mov eax, [esp]
        mov g_recorded.returnAddress, eax
        mov eax, [esp + 4]
        mov g_recorded.argument0, eax
        mov eax, [esp + 8]
        mov g_recorded.argument1, eax
        mov eax, [esp + 12]
        mov g_recorded.argument2, eax
        mov eax, 0x5EC0DE42  // kRecorderResult
        ret 12
    }
}

// ECX in, EDX in, three stack arguments (popped by the callee).
using ThunkCall = std::uint32_t(__fastcall*)(std::uint32_t self, std::uint32_t edx, std::uint32_t a0,
                                             std::uint32_t a1, std::uint32_t a2);

struct Input {
    std::uint32_t self;
    std::uint32_t edx;
    std::uint32_t arguments[3];
};

// One call through `thunk`; the return address Recorder sees and its ESP
// relative to this function's frame are the same for both thunks.
__declspec(noinline) Recorded CallThroughThunk(ThunkFn thunk, const Input& input) {
    std::memset(&g_recorded, 0xCD, sizeof g_recorded);
    const std::uint32_t result = reinterpret_cast<ThunkCall>(thunk)(input.self, input.edx, input.arguments[0],
                                                                     input.arguments[1], input.arguments[2]);
    Recorded out = g_recorded;
    out.result = result;
    // ESP relative to this frame: the caller's own ESP may differ between
    // the two calls (Release defers popping the arguments of cdecl calls).
    out.stackPointer -= reinterpret_cast<std::uint32_t>(_AddressOfReturnAddress());
    return out;
}

constexpr std::size_t kJumpBytes = 5;  // E9 rel32

// Points `target` at Recorder for its lifetime (the target is S3.EXE code,
// possibly hooked by us; its 5 bytes are restored).
class TargetRedirect {
public:
    explicit TargetRedirect(std::uintptr_t target) : code_(reinterpret_cast<std::uint8_t*>(target)) {
        VirtualProtect(code_, kJumpBytes, PAGE_EXECUTE_READWRITE, &protection_);
        std::memcpy(saved_, code_, kJumpBytes);
        const auto recorder = reinterpret_cast<std::uintptr_t>(&Recorder);
        const auto displacement = static_cast<std::uint32_t>(recorder - (target + kJumpBytes));
        std::uint8_t jump[kJumpBytes] = {0xE9};  // jmp rel32
        std::memcpy(jump + 1, &displacement, sizeof displacement);
        std::memcpy(code_, jump, kJumpBytes);
        FlushInstructionCache(GetCurrentProcess(), code_, kJumpBytes);
    }
    ~TargetRedirect() {
        std::memcpy(code_, saved_, kJumpBytes);
        FlushInstructionCache(GetCurrentProcess(), code_, kJumpBytes);
        DWORD unused = 0;
        VirtualProtect(code_, kJumpBytes, protection_, &unused);
    }
    TargetRedirect(const TargetRedirect&) = delete;
    TargetRedirect& operator=(const TargetRedirect&) = delete;

private:
    std::uint8_t* code_;
    std::uint8_t saved_[kJumpBytes] = {};
    DWORD protection_ = 0;
};

constexpr int kCasesPerThunk = 6;

// Each thunk of `table` on random inputs. ECX of a vtordisp thunk points
// into `memory` (any byte alignment), whose bytes are random, so [ecx-4]
// is a random displacement; other thunks never read through ECX and get
// any 32-bit value.
std::size_t CompareTable(test::Context& ctx, const ThunkTable& table, bool wrong) {
    std::size_t compared = 0;
    for (std::size_t i = 0; i < table.count; ++i) {
        const ThunkEntry& entry = table.entries[i];
        TargetRedirect redirect(entry.target);
        for (int c = 0; c < kCasesPerThunk; ++c) {
            alignas(4) std::uint8_t memory[64];
            ctx.rng().Fill(memory, sizeof memory);
            Input input{};
            if (entry.vtordispOffset != 0) {
                input.self = reinterpret_cast<std::uint32_t>(memory + 16 + ctx.rng().Below(32));
            } else {
                input.self = ctx.rng().Next32();
            }
            input.edx = ctx.rng().Next32();
            for (std::uint32_t& argument : input.arguments) {
                argument = ctx.rng().Next32();
            }
            std::uint32_t displacement = 0;
            if (entry.vtordispOffset != 0) {
                std::memcpy(&displacement, reinterpret_cast<const void*>(input.self - entry.vtordispOffset),
                            sizeof displacement);
            }
            const Recorded expected = CallThroughThunk(*entry.original, input);
            Recorded actual = CallThroughThunk(entry.ours, input);
            if (wrong) {
                actual.thisValue += 4;  // wrong: as if the adjustment were off by one dword
            }
            const std::uint32_t computed = input.self - displacement + entry.adjustment;
            ++compared;
            if (!S3RE_EXPECT(expected == actual && expected.thisValue == computed &&
                             expected.edxValue == input.edx && expected.argument0 == input.arguments[0] &&
                             expected.argument1 == input.arguments[1] && expected.argument2 == input.arguments[2] &&
                             expected.result == kRecorderResult)) {
                ctx.Fail(__FILE__, __LINE__, "  %s 0x%08x: ECX 0x%08x vs 0x%08x (bytes say 0x%08x)", entry.name,
                         static_cast<unsigned>(entry.address), expected.thisValue, actual.thisValue, computed);
                ctx.Fail(__FILE__, __LINE__, "  EDX %08x/%08x ESP %08x/%08x ret %08x/%08x args %08x/%08x result %08x/%08x",
                         expected.edxValue, actual.edxValue, expected.stackPointer, actual.stackPointer,
                         expected.returnAddress, actual.returnAddress, expected.argument0, actual.argument0,
                         expected.result, actual.result);
                return compared;
            }
        }
    }
    return compared;
}

void CompareAll(test::Context& ctx, bool wrong) {
    std::size_t compared = CompareTable(ctx, kVtordispThunks, wrong);
    compared += CompareTable(ctx, kAdjustorThunks, wrong);
    if (!wrong) {
        S3RE_EXPECT(compared == (kVtordispThunks.count + kAdjustorThunks.count) * kCasesPerThunk);
    }
}

}  // namespace

S3RE_TEST(ThunkForwarders_MatchOriginal) {
    CompareAll(ctx, false);
}

S3RE_TEST(ThunkForwarders_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, true);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
