#pragma once

#include "common/word_size.h"

#if !S3RE_64BIT()

// Calls a function at the register level, for differential tests of tiny
// functions whose whole behaviour is a register result and a `ret N`
// (constant-returning virtual slots, empty virtual functions, this-adjusting
// thunks). RawInvoke sets ECX, EDX, EAX and the arithmetic flags, pushes
// the stack arguments, calls, and records EAX, ECX, EDX and the flags
// afterwards and how many bytes the callee popped, so a test sees exactly
// what a caller in the game sees, including a wrong `ret N` (which a typed
// call through a function pointer might hide or turn into a crash) and
// registers a tiny original leaves as they were (callers may compute with
// leftover bits: a bool slot that only clears AL keeps the rest of EAX;
// fix wip/l3, 2026-12-09).
//
// CompareTinyFunctions runs a table of such functions, original against
// ours, on random registers and arguments; CompareForwarder does the same
// for a function that only adjusts ECX and jumps to another function, with
// that target replaced by a recording stub (test/callee_stub.h).

#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::test {

constexpr int kMaxRawArgs = 8;

struct RawCall {
    const void* function;      // +0x00
    std::uint32_t ecx;         // +0x04
    std::uint32_t edx;         // +0x08
    std::uint32_t eax;         // +0x0c: EAX at the call
    const std::uint32_t* args; // +0x10: pushed last to first
    std::uint32_t count;       // +0x14
    std::uint32_t resultEax;   // +0x18
    std::uint32_t popped;      // +0x1c: bytes the callee removed besides the return address
    std::uint32_t flags;       // +0x20: EFLAGS at the call (DF clear)
    std::uint32_t resultEcx;   // +0x24
    std::uint32_t resultEdx;   // +0x28
    std::uint32_t resultFlags; // +0x2c: EFLAGS afterwards
};
static_assert(sizeof(void*) != 4 || offsetof(RawCall, resultEax) == 0x18);
static_assert(sizeof(void*) != 4 || offsetof(RawCall, resultFlags) == 0x2c);

// The arithmetic flags (CF PF AF ZF SF OF), the ones code reads.
constexpr std::uint32_t kArithmeticFlags = 0x8d5;

// Random arithmetic flags, with the always-one bit 1 and IF.
std::uint32_t RandomFlags(Rng& rng);

// Whether two calls left the same registers a caller can see: EAX, ECX,
// EDX, the arithmetic flags and the bytes popped.
bool SameOutcome(const RawCall& a, const RawCall& b);

// Performs the call described by `call` (see RawCall) and fills resultEax
// and popped.
void __fastcall RawInvoke(RawCall* call);

// One tiny function: the original (read through the address of its
// Original_ pointer, so a table built before the hooks are installed still
// sees the trampoline), ours and its stack argument count (ret 4 * N).
struct TinyFunction {
    const char* name;
    const void* const* original;
    const void* ours;
    std::uint32_t stackArgs;
};

// Calls both versions `rounds` times with the same random ECX, EDX, EAX,
// flags and stack arguments; compares all of EAX, ECX, EDX, the arithmetic
// flags and the bytes popped (SameOutcome). Returns false at the first
// difference.
bool CompareTinyFunction(Context& ctx, const TinyFunction& function, int rounds = 200);

template <std::size_t N>
void CompareTinyFunctions(Context& ctx, const TinyFunction (&functions)[N]) {
    for (const TinyFunction& function : functions) {
        CompareTinyFunction(ctx, function);
    }
}

// A forwarding thunk: `original` / `ours` adjust ECX and pass the call on
// to the thiscall function at `Target` (StackArgs stack arguments). The
// target is replaced by a recording stub for the test, which returns a
// random EAX; ECX points into a random buffer (the vtordisp thunks read
// the dword at ECX - 8). Compared: the stub's calls (ECX and arguments),
// EAX and the bytes popped (the other registers afterwards are the stub's).
template <std::uintptr_t Target, int StackArgs>
bool CompareForwarder(Context& ctx, const char* name, const void* original, const void* ours, int rounds = 200) {
    std::vector<std::uint8_t> object(64);
    CalleeStubs stubs;
    std::uint32_t stubResult = 0;
    stubs.Install<StackArgs, Target>(
        [&stubResult](game::CGameData*, std::uint32_t, const std::uint32_t*) { return stubResult; });
    for (int round = 0; round < rounds; ++round) {
        ctx.rng().Fill(object.data(), object.size());
        std::uint32_t args[kMaxRawArgs];
        ctx.rng().Fill(args, sizeof(args));
        RawCall a{original, reinterpret_cast<std::uint32_t>(object.data() + 8 + ctx.rng().Below(32)),
                  ctx.rng().Next32(), ctx.rng().Next32(), args, static_cast<std::uint32_t>(StackArgs), 0, 0,
                  RandomFlags(ctx.rng())};
        RawCall b = a;
        b.function = ours;
        stubResult = ctx.rng().Next32();
        RawInvoke(&a);
        const std::vector<StubCall> callsA = stubs.Take();
        RawInvoke(&b);
        const std::vector<StubCall> callsB = stubs.Take();
        if (!ctx.Expect(callsA == callsB && callsA.size() == 1 && a.resultEax == b.resultEax &&
                            a.popped == b.popped,
                        name, __FILE__, __LINE__)) {
            return false;
        }
    }
    return true;
}

}  // namespace s3re::test

#endif  // !S3RE_64BIT()
