#pragma once

// Calls a function at the register level, for differential tests of tiny
// functions whose whole behaviour is a register result and a `ret N`
// (constant-returning virtual slots, empty virtual functions, this-adjusting
// thunks). RawInvoke sets ECX, EDX and EAX, pushes the stack arguments,
// calls, and records EAX afterwards and how many bytes the callee popped,
// so a test sees exactly what a caller in the game sees, including a wrong
// `ret N` (which a typed call through a function pointer might hide or turn
// into a crash).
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
};
static_assert(offsetof(RawCall, resultEax) == 0x18);

// Performs the call described by `call` (see RawCall) and fills resultEax
// and popped.
void __fastcall RawInvoke(RawCall* call);

// One tiny function: the original (read through the address of its
// Original_ pointer, so a table built before the hooks are installed still
// sees the trampoline), ours, its stack argument count (ret 4 * N) and the
// part of EAX its callers use (0: none, a void function; 0xff: a bool in
// AL; 0xffff: a 16-bit result in AX).
struct TinyFunction {
    const char* name;
    const void* const* original;
    const void* ours;
    std::uint32_t stackArgs;
    std::uint32_t eaxMask;
};

// Calls both versions `rounds` times with the same random ECX, EDX, EAX and
// stack arguments; compares the masked EAX and the bytes popped. Returns
// false at the first difference.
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
// EAX and the bytes popped.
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
                  ctx.rng().Next32(), ctx.rng().Next32(), args, static_cast<std::uint32_t>(StackArgs), 0, 0};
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
