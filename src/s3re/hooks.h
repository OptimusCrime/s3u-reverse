#pragma once

// Hook registry.
//
// Each reimplemented function registers itself with S3RE_HOOK (our version
// replaces the original) or S3RE_PASSTHROUGH (a wrapper that logs and calls the
// original). At startup all registered hooks are installed in one Detours
// transaction: calls to the original address go to our function, and the
// "original" pointer is updated to a trampoline that still runs the original
// code. Tests use that pointer to compare the original against our version.
// A hook on a `jmp dword ptr [slot]` (an import thunk) is patched by hooks.cpp
// itself, because Detours would follow the jump into the DLL.
//
// S3.EXE has no relocation table, so it always loads at its preferred base
// 0x400000 and the addresses from Ghidra can be used directly.
//
// Calling conventions (MSVC 6.0):
//   - free functions: __cdecl or __stdcall (WINAPI), as in the original.
//   - member functions are __thiscall (this in ECX, arguments on the stack,
//     callee pops). Write replacements, and declare the original pointer, as
//     __fastcall with a dummy second parameter, which then lands in the unused
//     EDX register:
//       void __fastcall Foo_Bar(Foo* self, void* /*edx*/, int arg);
//
// Every hook needs a row in re/functions.csv with a matching hook column;
// `python tools/inventory.py check` enforces this.

#include "common/word_size.h"
#include "game/call.h"
#include "game/globals.h"

#include <atomic>
#include <cstdint>

namespace s3re::hooks {

// Replaced: our reimplementation runs instead of the original (verified;
// inventory status `verified`).
// Unverified: a reimplementation without verification evidence yet
// (inventory status `reimplemented`, hook `unverified`). Installed only with
// `s3re_launcher --unverified` (S3RE_UNVERIFIED), never in original mode, so
// default runs and whole-game checks use verified code only.
// Passthrough: observes and calls the original (tooling).
// ReplacedAlways: a replacement that also provides tooling (e.g. --seed), so
// it stays installed in original mode and must itself call the original
// code when OriginalMode() is true.
enum class HookKind { Replaced, Passthrough, ReplacedAlways, Unverified };

// Call statistics of a counted hook: how often it was called, and the game
// tick (g_gameTick) of its first call (kNotCalled if never).
struct CallStats {
    static constexpr std::uint32_t kNotCalled = 0xFFFFFFFFu;
    std::atomic<unsigned long> calls{0};
    std::atomic<std::uint32_t> firstTick{kNotCalled};
    // Set to 1 by the entry stub on our replacement itself (Debug builds,
    // hooks.cpp CountDirectCalls): the replacement ran, also when our own
    // code called it directly, past the counting thunk.
    volatile std::uint8_t ran = 0;
};

// How a hook's calls are counted. Thunk: the C++ counting thunk
// detail::Counting sits in front of the replacement (exact count and first
// tick). Stub: hooks that a thunk would break (S3RE_HOOK_NAKED: register
// calling conventions and exact register/flag/stack behaviour;
// S3RE_HOOK_ALWAYS: tooling that reads _ReturnAddress()) get a stub made at
// install time, `mov byte ptr [called], 1; jmp replacement`, which changes
// no register, no flag and no stack byte. It only records whether the hook
// was called: LogCallCounts writes "calls <name> 1" for a called one (not
// a count) and "calls <name> 0" otherwise.
enum class Counted { Thunk, Stub };

struct HookRegistrar {
    HookRegistrar(const char* name, std::uintptr_t address, HookKind kind, void** original,
                  void* replacement, CallStats* stats, Counted counted = Counted::Thunk,
                  void* target = nullptr);
};

// Writes how often each installed hook was called to s3re.log ("calls
// <name> <count>"), so a whole-game check can tell which replacements the
// game actually exercised (a count of 0 from the thunk becomes 1 when the
// replacement ran by a direct call from our own code; stub-counted hooks
// log 1 or 0), and for each called one the tick of its first
// call ("first-call <name> <tick>"), which shows how long a run must be.
void LogCallCounts();

namespace detail {

// The game tick counter g_gameTick.
inline std::uint32_t CurrentGameTick() {
    return game::g_gameTick;
}

inline void CountCall(CallStats& stats) {
    if (stats.calls.fetch_add(1, std::memory_order_relaxed) == 0) {
        stats.firstTick.store(CurrentGameTick(), std::memory_order_relaxed);
    }
}

#if !S3RE_64BIT()
// Installed in place of the replacement: counts the call, then calls it.
// One specialization per calling convention; the thunk has exactly the
// replacement's signature, so registers and stack are passed through.
template <typename Fn, Fn Target>
struct Counting;

template <typename R, typename... A, R(__fastcall* Target)(A...)>
struct Counting<R(__fastcall*)(A...), Target> {
    static inline CallStats stats;
    static R __fastcall Call(A... args) {
        CountCall(stats);
        return Target(args...);
    }
};

template <typename R, typename... A, R(__stdcall* Target)(A...)>
struct Counting<R(__stdcall*)(A...), Target> {
    static inline CallStats stats;
    static R __stdcall Call(A... args) {
        CountCall(stats);
        return Target(args...);
    }
};

template <typename R, typename... A, R(__cdecl* Target)(A...)>
struct Counting<R(__cdecl*)(A...), Target> {
    static inline CallStats stats;
    static R __cdecl Call(A... args) {
        CountCall(stats);
        return Target(args...);
    }
};

// A variadic cdecl replacement (e.g. CTextSurface::DrawTextF 0x4a87d0):
// the thunk can't know how many variable arguments there are, so it passes
// on the first 16 dwords after the fixed ones. The caller pops its
// arguments (cdecl), and dwords past the real ones are only read from the
// caller's frame, so the replacement's va_list sees exactly the values the
// caller pushed.
template <typename R, typename... A, R(__cdecl* Target)(A..., ...)>
struct Counting<R(__cdecl*)(A..., ...), Target> {
    static inline CallStats stats;
    using W = std::uint32_t;
    static R __cdecl Call(A... args, W v0, W v1, W v2, W v3, W v4, W v5, W v6, W v7, W v8, W v9, W v10, W v11,
                          W v12, W v13, W v14, W v15) {
        CountCall(stats);
        return Target(args..., v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15);
    }
};
#endif  // !S3RE_64BIT()

}  // namespace detail

// Installs every registered hook. Returns false if any of them failed, in which
// case none are installed. In original mode, Replaced hooks are skipped.
bool InstallAll();

// True when the game runs with the original code instead of our
// reimplementations (`s3re_launcher --original`, S3RE_ORIGINAL), for
// comparing whole games: replay the same recording in both modes and compare
// the determinism traces.
bool OriginalMode();

// True when unverified reimplementations are installed as well
// (`s3re_launcher --unverified`, S3RE_UNVERIFIED).
bool UnverifiedMode();

// Whether an S3RE_HOOK_UNVERIFIED_ALWAYS wrapper runs our reimplementation
// (--unverified, not original mode) rather than the original code.
inline bool RunUnverified() {
    return UnverifiedMode() && !OriginalMode();
}

// Whether a hook of this kind is installed in the current mode.
bool IsInstalled(HookKind kind);

void UninstallAll();

// The hook registered as `name`: its address and its original pointer (the
// trampoline once installed), for tests that run a chain of hooked
// functions as original code. False if there is none.
bool FindHook(const char* name, std::uintptr_t* address, const void** original);

}  // namespace s3re::hooks

// What the `original` pointer of a hook holds before Detours makes it a
// trampoline: the original's address. The direct build (S3RE_DIRECT_CALLS,
// only run by the host) has no original code, so there it is our
// replacement (tooling calls a few functions through this pointer), and
// null for a tooling hook, which calls it only in original mode.
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
#define S3RE_DETAIL_ORIGINAL(FnType, address, replacement) reinterpret_cast<FnType>(&replacement)
#define S3RE_DETAIL_ORIGINAL_ONLY(FnType, address) nullptr
#else
#define S3RE_DETAIL_ORIGINAL(FnType, address, replacement) reinterpret_cast<FnType>(address)
#define S3RE_DETAIL_ORIGINAL_ONLY(FnType, address) reinterpret_cast<FnType>(address)
#endif

#if S3RE_64BIT()
// The 64-bit build has no original code to hook and registers nothing: each of
// these only defines the variables that say which function stands for S3.EXE's
// address (S3RE_CODE, and host/code_targets.cpp for the function pointers in the
// game's tables). The linker leaves out every function nothing uses.
#define S3RE_DETAIL_HOOK(address, name, kind, FnType, original, installed, stats)  \
    [[maybe_unused]] FnType original = S3RE_DETAIL_ORIGINAL_ONLY(FnType, address); \
    static_assert(true)
#define S3RE_DETAIL_HOOK_THUNK(address, name, kind, FnType, original, replacement)  \
    S3RE_EXPORT_CODE(address, &replacement);                                         \
    [[maybe_unused]] FnType original = S3RE_DETAIL_ORIGINAL(FnType, address, replacement); \
    static_assert(true)
#define S3RE_DETAIL_HOOK_STUB(address, name, kind, FnType, original, initial, installed) \
    S3RE_EXPORT_CODE(address, installed);                                           \
    [[maybe_unused]] FnType original = initial;                                     \
    static_assert(true)
#else
// Registers `installed` (the function Detours redirects to) for the hook;
// `stats` is its call statistics or nullptr.
#define S3RE_DETAIL_HOOK(address, name, kind, FnType, original, installed, stats)  \
    FnType original = S3RE_DETAIL_ORIGINAL_ONLY(FnType, address);                   \
    static ::s3re::hooks::HookRegistrar s3re_hook_registrar_##name{                 \
        #name, address, kind, reinterpret_cast<void**>(&original),                  \
        reinterpret_cast<void*>(installed), stats}

// Same, behind the counting thunk: `replacement` is registered too, for the
// entry stub that also counts direct calls (CallStats::ran).
#define S3RE_DETAIL_HOOK_THUNK(address, name, kind, FnType, original, replacement)  \
    S3RE_EXPORT_CODE(address, &replacement);                                         \
    FnType original = S3RE_DETAIL_ORIGINAL(FnType, address, replacement);            \
    static ::s3re::hooks::HookRegistrar s3re_hook_registrar_##name{                  \
        #name, address, kind, reinterpret_cast<void**>(&original),                   \
        reinterpret_cast<void*>(&::s3re::hooks::detail::Counting<FnType, &replacement>::Call), \
        &::s3re::hooks::detail::Counting<FnType, &replacement>::stats,               \
        ::s3re::hooks::Counted::Thunk, reinterpret_cast<void*>(&replacement)}

// Same, for a hook counted by a stub (Counted::Stub: whether it was called).
#define S3RE_DETAIL_HOOK_STUB(address, name, kind, FnType, original, initial, installed) \
    S3RE_EXPORT_CODE(address, installed);                                           \
    static ::s3re::hooks::CallStats s3re_hook_stats_##name;                         \
    FnType original = initial;                                                      \
    static ::s3re::hooks::HookRegistrar s3re_hook_registrar_##name{                 \
        #name, address, kind, reinterpret_cast<void**>(&original),                  \
        reinterpret_cast<void*>(installed), &s3re_hook_stats_##name,                \
        ::s3re::hooks::Counted::Stub}
#endif  // S3RE_64BIT()

// Declares `original` as a pointer to the original function at `address` and
// registers our `replacement` to run instead of it, behind a counting thunk
// (detail::Counting).
//   S3RE_HOOK(0x00401f60, String_Eos, EosFn, Original_String_Eos, String_Eos);
#define S3RE_HOOK(address, name, FnType, original, replacement)                    \
    S3RE_DETAIL_HOOK_THUNK(address, name, ::s3re::hooks::HookKind::Replaced, FnType, \
                           original, replacement)

// A reimplementation that has no verification evidence yet: same as
// S3RE_HOOK, but only installed with --unverified. Switch it to S3RE_HOOK
// (and the inventory row to verified) once its tests exist and pass.
#define S3RE_HOOK_UNVERIFIED(address, name, FnType, original, replacement)         \
    S3RE_DETAIL_HOOK_THUNK(address, name, ::s3re::hooks::HookKind::Unverified, FnType, \
                           original, replacement)

// A replacement that also provides tooling and therefore stays installed in
// original mode; it must call `original` itself when OriginalMode() is true.
// Counted by a stub (Counted::Stub: called or not): tooling hooks may log
// their caller with _ReturnAddress(), which a thunk would change.
#define S3RE_HOOK_ALWAYS(address, name, FnType, original, replacement)             \
    S3RE_DETAIL_HOOK_STUB(address, name, ::s3re::hooks::HookKind::ReplacedAlways, \
                          FnType, original, S3RE_DETAIL_ORIGINAL_ONLY(FnType, address), &replacement)

// An unverified reimplementation whose hook also provides tooling (c4:
// Menus::CDrawThread::Update and --load-save): installed in every mode like
// S3RE_HOOK_ALWAYS, so the tooling works with and without --unverified; the
// wrapper runs the tooling, then our version only when RunUnverified() is
// true and the original otherwise. Inventory: status reimplemented, hook
// unverified. Counted by a stub, like S3RE_HOOK_ALWAYS.
#define S3RE_HOOK_UNVERIFIED_ALWAYS(address, name, FnType, original, replacement)  \
    S3RE_DETAIL_HOOK_STUB(address, name, ::s3re::hooks::HookKind::ReplacedAlways, \
                          FnType, original, S3RE_DETAIL_ORIGINAL_ONLY(FnType, address), &replacement)

// A replacement with a register calling convention (a __declspec(naked)
// thunk: _allshl takes EDX:EAX and CL, _ftol ST(0)), which a counting thunk
// would break. Installed like S3RE_HOOK; counted by a stub (Counted::Stub:
// called or not), which leaves registers, flags and stack alone.
#define S3RE_HOOK_NAKED(address, name, FnType, original, replacement)              \
    S3RE_DETAIL_HOOK_STUB(address, name, ::s3re::hooks::HookKind::Replaced, FnType, \
                          original, S3RE_DETAIL_ORIGINAL(FnType, address, replacement), &replacement)

// Same, for a wrapper that observes the original (for example logs its
// arguments) and then calls it. Not a reimplementation. Not counted.
#define S3RE_PASSTHROUGH(address, name, FnType, original, wrapper)                 \
    S3RE_DETAIL_HOOK(address, name, ::s3re::hooks::HookKind::Passthrough, FnType,   \
                     original, &wrapper, nullptr)
