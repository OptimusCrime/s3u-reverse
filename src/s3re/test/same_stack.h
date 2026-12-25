#pragma once

#include "common/word_size.h"

#if !S3RE_64BIT()

// Runs the original and ours at the same place of the stack, over different
// stack contents.
//
// Some functions pass on what depends on their place: the address of a local
// or a byte of it (the allocator byte of an MSVC 6 string). In both versions
// this is the same only if both are called with the same stack pointer. What
// lies on the stack is different on purpose: a result that comes from a local
// nobody set shows as a difference, also when both versions do it. Two calls written one after the other don't
// guarantee that: the optimizer pops the arguments of several calls at once
// or inlines a test's helper twice, with its locals in different places. So
//
//   const auto [expected, actual] = test::RunBothOnSameStack(
//       Original_F, &F, [&](FFn f) { return RunCase(f, ...); });
//
// calls the one lambda twice (the locals of RunCase lie at the same addresses
// too) with the stack pointer set to one address.

#include <windows.h>
#include <intrin.h>

#include <cstdint>
#include <optional>
#include <type_traits>
#include <utility>

namespace s3re::test {

inline constexpr std::uint32_t kStackFills[2] = {0xa5a5a5a5, 0x3c3c3c3c};  // under the original, under ours
inline constexpr std::uint32_t kStackGap = 0x2000;     // between the caller and the common place: room for its helpers
inline constexpr std::uint32_t kFilledStack = 0x8000;  // bytes below it that are filled

// Calls run(context) with the stack pointer at `top` (below the caller's),
// after filling the stack from here down to kFilledStack bytes below it (in
// this order: the stack grows page by page).
__declspec(naked) inline void __cdecl CallOnStack(std::uint32_t /*top*/, void(__cdecl* /*run*/)(void*), void* /*context*/,
                                                  std::uint32_t /*fill*/) {
    __asm {
        push ebp
        mov ebp, esp
        push edi
        mov edx, [ebp + 8]
        cmp esp, edx
        ja placeIsBelow
        int 3                        // the caller needs more than kStackGap
    placeIsBelow:
        mov ecx, esp
        sub ecx, edx
        add ecx, 0x8000              // kFilledStack
        shr ecx, 2
        lea edi, [esp - 4]
        mov eax, [ebp + 20]
        std
        rep stosd
        cld
        mov esp, edx
        push dword ptr [ebp + 16]
        call dword ptr [ebp + 12]
        lea esp, [ebp - 4]
        pop edi
        pop ebp
        ret
    }
}
static_assert(kFilledStack == 0x8000);

// {run(original), run(ours)}, both at the same place of the stack.
template <typename Fn, typename Run>
auto RunBothOnSameStack(Fn original, std::type_identity_t<Fn> ours, Run run) {
    using Result = std::invoke_result_t<Run&, Fn>;
    struct Call {
        Run* run;
        Fn function;
        std::optional<Result> result;
    };
    const std::uint32_t top = (static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress())) -
                               kStackGap) & ~0xfu;
    Call calls[2] = {{&run, original, std::nullopt}, {&run, ours, std::nullopt}};
    for (int side = 0; side < 2; ++side) {
        CallOnStack(
            top,
            [](void* context) {
                auto* const both = static_cast<Call*>(context);
                both->result.emplace((*both->run)(both->function));
            },
            &calls[side], kStackFills[side]);
    }
    return std::pair<Result, Result>(std::move(*calls[0].result), std::move(*calls[1].result));
}

}  // namespace s3re::test

#endif  // !S3RE_64BIT()
