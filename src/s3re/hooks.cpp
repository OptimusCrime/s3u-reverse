#include "hooks.h"

#include "host/host_mode.h"
#include "log.h"

#include <windows.h>
#include <detours.h>

#include <algorithm>
#include <cstring>
#include <utility>
#include <string>
#include <vector>

namespace s3re::hooks {
namespace {

struct Hook {
    const char* name;
    std::uintptr_t address;
    HookKind kind;
    void** original;
    void* replacement;  // the function Detours redirects to (a counting stub once made)
    CallStats* stats;
    Counted counted;
    bool stubMade;
    void* target;  // Counted::Thunk: our replacement behind the thunk (or nullptr)
};

// Function-local static so registration from other translation units' static
// initializers is safe regardless of initialization order.
std::vector<Hook>& Registry() {
    static std::vector<Hook> hooks;
    return hooks;
}

bool g_installed = false;

// Replacements left out by name (`s3re_launcher --skip-hooks A,B`,
// S3RE_SKIP_HOOKS): for finding which replacement makes a whole game
// diverge, and for letting the original code call our replacements of its
// callees (e.g. the original GenerateRandomMap calling our ExpandTerrain, so those
// calls are counted). Only applies to Replaced and Unverified hooks.
bool SkippedByName(const char* name) {
    static const std::string list = [] {
        // (The wide version: inside S3.EXE GetEnvironmentVariableA returns
        // nothing for values of more than about 256 characters.)
        wchar_t text[4096] = {};
        const DWORD length = GetEnvironmentVariableW(L"S3RE_SKIP_HOOKS", text, 4096);
        if (length == 0 || length >= 4096) {
            return std::string();
        }
        std::string names;
        for (DWORD k = 0; k < length; ++k) {
            names += static_cast<char>(text[k]);  // hook names are ASCII
        }
        return "," + names + ",";
    }();
    if (list.empty()) {
        return false;
    }
    if (list.find("," + std::string(name) + ",") != std::string::npos) {
        return true;
    }
    // An entry ending in '*' leaves out every hook whose name starts with
    // the text before it (e.g. "StaticInit_*": the static-initializer stubs).
    for (std::size_t start = 1; start < list.size();) {
        const std::size_t end = list.find(',', start);
        if (end == std::string::npos) {
            break;
        }
        if (end > start && list[end - 1] == '*' &&
            std::strncmp(name, list.c_str() + start, end - 1 - start) == 0) {
            return true;
        }
        start = end + 1;
    }
    return false;
}

bool Installed(const Hook& hook) {
    if (!IsInstalled(hook.kind)) {
        return false;
    }
    return !((hook.kind == HookKind::Replaced || hook.kind == HookKind::Unverified) &&
             SkippedByName(hook.name));
}

#ifndef _WIN64
// Hooks on a `jmp dword ptr [slot]` (FF 25, 6 bytes: the linker's import
// thunks, e.g. 0x5b8fb0 jmp [CoUninitialize]). DetourAttach can't take
// them: it follows such a jump when the slot is in an import table
// (detour_skip_jmp) and would hook the imported function in its DLL. So
// they are patched here, the way Detours patches the others: the original
// pointer becomes a copy of the instruction in executable memory (it
// addresses the slot absolutely, so the copy behaves like the thunk, also
// when a test points the slot elsewhere), and a `jmp replacement` goes over
// the thunk's first five bytes.
constexpr std::size_t kIndirectJumpSize = 6;
constexpr std::size_t kJumpSize = 5;
constexpr std::uint8_t kGroup5Opcode = 0xFF;         // FF /4: jmp r/m32
constexpr std::uint8_t kModrmJumpAbsolute = 0x25;    // /4 with a disp32 operand: jmp dword ptr [imm32]
constexpr std::uint8_t kJumpRel32Opcode = 0xE9;      // jmp rel32

struct IndirectJumpPatch {
    std::uintptr_t address;
    void** original;
    std::uint8_t saved[kJumpSize];
};

std::vector<IndirectJumpPatch>& IndirectJumpPatches() {
    static std::vector<IndirectJumpPatch> patches;
    return patches;
}

bool IsIndirectJump(std::uintptr_t address) {
    const auto* code = reinterpret_cast<const std::uint8_t*>(address);
    return code[0] == kGroup5Opcode && code[1] == kModrmJumpAbsolute;
}

bool HasIndirectJumpPatch(std::uintptr_t address) {
    for (const IndirectJumpPatch& patch : IndirectJumpPatches()) {
        if (patch.address == address) {
            return true;
        }
    }
    return false;
}

void WriteCode(std::uintptr_t address, const void* bytes, std::size_t size) {
    DWORD old = 0;
    VirtualProtect(reinterpret_cast<void*>(address), size, PAGE_EXECUTE_READWRITE, &old);
    std::memcpy(reinterpret_cast<void*>(address), bytes, size);
    VirtualProtect(reinterpret_cast<void*>(address), size, old, &old);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(address), size);
}

void RemoveIndirectJumpHooks() {
    auto& patches = IndirectJumpPatches();
    for (auto it = patches.rbegin(); it != patches.rend(); ++it) {
        WriteCode(it->address, it->saved, kJumpSize);
        *it->original = reinterpret_cast<void*>(it->address);
    }
    patches.clear();
}

bool InstallIndirectJumpHooks(const std::vector<Hook>& hooks) {
    std::size_t count = 0;
    for (const Hook& hook : hooks) {
        count += IsIndirectJump(hook.address) ? 1 : 0;
    }
    if (count == 0) {
        return true;
    }
    // The copies of the instructions, 8 bytes apart (kept for the
    // process's lifetime).
    auto* copies = static_cast<std::uint8_t*>(
        VirtualAlloc(nullptr, count * 8, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (copies == nullptr) {
        S3RE_LOG("indirect-jump hooks: VirtualAlloc failed (error %lu)", GetLastError());
        return false;
    }
    for (const Hook& hook : hooks) {
        if (!IsIndirectJump(hook.address)) {
            continue;
        }
        std::memcpy(copies, reinterpret_cast<const void*>(hook.address), kIndirectJumpSize);
        IndirectJumpPatch patch{hook.address, hook.original, {}};
        std::memcpy(patch.saved, reinterpret_cast<const void*>(hook.address), kJumpSize);
        std::uint8_t jump[kJumpSize] = {kJumpRel32Opcode};
        const std::uint32_t rel = reinterpret_cast<std::uint32_t>(hook.replacement) -
                                  static_cast<std::uint32_t>(hook.address + kJumpSize);
        std::memcpy(jump + 1, &rel, 4);
        WriteCode(hook.address, jump, kJumpSize);
        *hook.original = copies;
        IndirectJumpPatches().push_back(patch);
        copies += 8;
    }
    FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
    return true;
}

// Counting stubs (Counted::Stub): `mov byte ptr [&stats->calls], 1`
// (C6 05 imm32 01, 7 bytes) and `jmp replacement` (E9 rel32), 16 bytes
// apart. A plain byte store: no register, flag or stack byte changes, and
// it is safe from any thread (every writer stores the same value).
constexpr std::size_t kStubSpacing = 16;
constexpr std::uint8_t kMoveByteOpcode = 0xC6;     // C6 /0: mov r/m8, imm8
constexpr std::uint8_t kModrmAbsolute = 0x05;      // /0 with a disp32 operand

bool MakeCountingStubs() {
    std::size_t count = 0;
    for (const Hook& hook : Registry()) {
        count += (hook.counted == Counted::Stub && hook.stats != nullptr && !hook.stubMade) ? 1 : 0;
    }
    if (count == 0) {
        return true;
    }
    // Kept for the process's lifetime.
    auto* stub = static_cast<std::uint8_t*>(
        VirtualAlloc(nullptr, count * kStubSpacing, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (stub == nullptr) {
        S3RE_LOG("counting stubs: VirtualAlloc failed (error %lu)", GetLastError());
        return false;
    }
    for (Hook& hook : Registry()) {
        if (hook.counted != Counted::Stub || hook.stats == nullptr || hook.stubMade) {
            continue;
        }
        std::memset(stub, 0xCC, kStubSpacing);
        stub[0] = kMoveByteOpcode;
        stub[1] = kModrmAbsolute;
        const std::uint32_t flag = reinterpret_cast<std::uint32_t>(&hook.stats->calls);  // low byte
        std::memcpy(stub + 2, &flag, 4);
        stub[6] = 1;
        stub[7] = kJumpRel32Opcode;
        const std::uint32_t rel = reinterpret_cast<std::uint32_t>(hook.replacement) -
                                  reinterpret_cast<std::uint32_t>(stub + 12);
        std::memcpy(stub + 8, &rel, 4);
        hook.replacement = stub;
        hook.stubMade = true;
        stub += kStubSpacing;
    }
    FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
    return true;
}

// Direct calls (Debug builds only): our replacements also call each other
// directly, past the counting thunk, so a thunk count of 0 can hide real
// runs. Each thunk-counted replacement gets a stub on its own entry
// (Detours on s3re.dll's code): `mov byte ptr [&stats->ran], 1` and
// `jmp dword ptr [slot]`, the slot holding the Detours trampoline. Left
// out: replacements shared by several hooks (one body, so the flag couldn't
// tell them apart) and bodies Detours can't patch. Release builds inline
// direct calls anyway, and identical-code folding there would merge
// bodies, so they keep the thunk counts only. The environment variable
// S3RE_NO_DIRECT_COUNT turns them off (for diagnosing).
constexpr std::size_t kDirectStubSpacing = 32;
constexpr std::size_t kDirectSlotOffset = 16;
constexpr std::uint8_t kModrmJumpIndirect = 0x25;  // FF /4 with a disp32 operand

void CountDirectCalls(const std::vector<Hook>& hooks) {
#ifdef NDEBUG
    (void)hooks;
#else
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    if (GetEnvironmentVariableA("S3RE_NO_DIRECT_COUNT", nullptr, 0) > 0) {
        S3RE_LOG("direct-call stubs: off (S3RE_NO_DIRECT_COUNT)");
        return;
    }
    std::vector<std::pair<void*, const Hook*>> bodies;
    for (const Hook& hook : hooks) {
        if (hook.counted == Counted::Thunk && hook.stats != nullptr && hook.target != nullptr) {
            bodies.emplace_back(DetourCodeFromPointer(hook.target, nullptr), &hook);
        }
    }
    std::sort(bodies.begin(), bodies.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    if (bodies.empty()) {
        return;  // original mode: nothing to count (VirtualAlloc(0) would fail)
    }
    auto* stub = static_cast<std::uint8_t*>(VirtualAlloc(
        nullptr, bodies.size() * kDirectStubSpacing, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (stub == nullptr) {
        S3RE_LOG("direct-call stubs: VirtualAlloc failed (error %lu)", GetLastError());
        return;
    }
    unsigned made = 0, shared = 0, failed = 0;
    for (std::size_t k = 0; k < bodies.size(); ++k) {
        const bool sameAsPrevious = k > 0 && bodies[k - 1].first == bodies[k].first;
        const bool sameAsNext = k + 1 < bodies.size() && bodies[k + 1].first == bodies[k].first;
        if (sameAsPrevious || sameAsNext) {
            ++shared;
            continue;
        }
        const Hook& hook = *bodies[k].second;
        void** slot = reinterpret_cast<void**>(stub + kDirectSlotOffset);
        *slot = bodies[k].first;
        std::memset(stub, 0xCC, kDirectSlotOffset);
        stub[0] = kMoveByteOpcode;
        stub[1] = kModrmAbsolute;
        const std::uint32_t flag = reinterpret_cast<std::uint32_t>(&hook.stats->ran);
        std::memcpy(stub + 2, &flag, 4);
        stub[6] = 1;
        stub[7] = kGroup5Opcode;
        stub[8] = kModrmJumpIndirect;
        const std::uint32_t slotAddress = reinterpret_cast<std::uint32_t>(slot);
        std::memcpy(stub + 9, &slotAddress, 4);
        DetourTransactionBegin();
        DetourUpdateThread(GetCurrentThread());
        if (DetourAttach(slot, stub) != NO_ERROR) {
            DetourTransactionAbort();
            ++failed;
            S3RE_LOG("direct-call stub for %s: DetourAttach failed", hook.name);
            continue;
        }
        if (DetourTransactionCommit() != NO_ERROR) {
            ++failed;
            S3RE_LOG("direct-call stub for %s: commit failed", hook.name);
            continue;
        }
        ++made;
        stub += kDirectStubSpacing;
    }
    FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
    S3RE_LOG("direct-call stubs: %u made, %u left out (shared bodies), %u failed", made, shared, failed);
#endif
}
#endif  // !_WIN64

}  // namespace

HookRegistrar::HookRegistrar(const char* name, std::uintptr_t address, HookKind kind,
                             void** original, void* replacement,
                             CallStats* stats, Counted counted, void* target) {
    Registry().push_back({name, address, kind, original, replacement, stats, counted, false, target});
}

bool FindHook(const char* name, std::uintptr_t* address, const void** original) {
    for (const Hook& hook : Registry()) {
        if (std::strcmp(hook.name, name) == 0) {
            *address = hook.address;
            *original = *hook.original;
            return true;
        }
    }
    return false;
}

// Whether the hook's count says something about our code: counted,
// installed, and not an S3RE_HOOK_ALWAYS hook running the original in
// original mode.
static bool Counts(const Hook& hook) {
    return hook.stats != nullptr && Installed(hook) &&
           !(hook.kind == HookKind::ReplacedAlways && OriginalMode());
}

void LogCallCounts() {
    if (!g_installed) {
        return;
    }
    for (const Hook& hook : Registry()) {
        if (!Counts(hook)) {
            continue;  // not counted, or not installed
        }
        unsigned long calls = hook.stats->calls.load(std::memory_order_relaxed);
        if (calls == 0 && hook.stats->ran != 0) {
            calls = 1;  // ran by a direct call from our own code (CountDirectCalls)
        }
        S3RE_LOG("calls %s %lu", hook.name, calls);
    }
    for (const Hook& hook : Registry()) {
        if (!Counts(hook)) {
            continue;
        }
        const std::uint32_t tick = hook.stats->firstTick.load(std::memory_order_relaxed);
        if (tick != CallStats::kNotCalled) {
            S3RE_LOG("first-call %s %lu", hook.name, static_cast<unsigned long>(tick));
        }
    }
}

bool OriginalMode() {
    static const bool value = GetEnvironmentVariableA("S3RE_ORIGINAL", nullptr, 0) > 0;
    return value;
}

bool UnverifiedMode() {
    static const bool value = GetEnvironmentVariableA("S3RE_UNVERIFIED", nullptr, 0) > 0;
    return value;
}

bool IsInstalled(HookKind kind) {
    switch (kind) {
        case HookKind::Replaced:
            return !OriginalMode();
        case HookKind::Unverified:
            return !OriginalMode() && UnverifiedMode();
        default:
            return true;
    }
}

#ifdef _WIN64
// The 64-bit program has no original code: the registrations tell the host our
// function for each of S3.EXE's addresses (the function pointers in its tables).
bool InstallAll() {
    std::vector<host::Jump> jumps;
    for (const Hook& hook : Registry()) {
        if (Installed(hook)) {
            jumps.push_back({hook.name, hook.address, hook.replacement});
        }
    }
    const std::size_t count = jumps.size();
    if (!host::InstallJumps(std::move(jumps))) {
        return false;
    }
    S3RE_LOG("%u function(s) registered", static_cast<unsigned>(count));
    g_installed = true;
    return true;
}

void UninstallAll() {}
#else
bool InstallAll() {
    if (!MakeCountingStubs()) {
        return false;
    }
    std::vector<Hook> hooks;
    unsigned unverifiedLeftOut = 0;
    for (const Hook& hook : Registry()) {
        if (Installed(hook)) {
            hooks.push_back(hook);
        } else if (IsInstalled(hook.kind)) {
            S3RE_LOG("skipped %s at 0x%08x (--skip-hooks)", hook.name,
                     static_cast<unsigned>(hook.address));
        } else if (hook.kind == HookKind::Unverified && !OriginalMode()) {
            ++unverifiedLeftOut;
        }
    }
    if (OriginalMode()) {
        S3RE_LOG("original mode: %u replacement(s) left out",
                 static_cast<unsigned>(Registry().size() - hooks.size()));
    } else if (unverifiedLeftOut > 0) {
        S3RE_LOG("%u unverified replacement(s) left out (use --unverified to install them)",
                 unverifiedLeftOut);
    }

    if (host::Active()) {
        // s3re_host.exe: no original code to keep; plain jumps over int 3.
        std::vector<host::Jump> jumps;
        for (const Hook& hook : hooks) {
            jumps.push_back({hook.name, hook.address, hook.replacement});
        }
        if (!host::InstallJumps(std::move(jumps))) {
            return false;
        }
        S3RE_LOG("%u hook(s) installed as jumps (host)", static_cast<unsigned>(hooks.size()));
        g_installed = true;
        CountDirectCalls(hooks);
        return true;
    }
    if (!InstallIndirectJumpHooks(hooks)) {
        return false;
    }
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    for (const Hook& hook : hooks) {
        if (HasIndirectJumpPatch(hook.address)) {
            continue;  // patched above
        }
        const LONG error = DetourAttach(hook.original, hook.replacement);
        if (error != NO_ERROR) {
            S3RE_LOG("hook %s at 0x%08x: DetourAttach failed (error %ld)", hook.name,
                     static_cast<unsigned>(hook.address), error);
            DetourTransactionAbort();
            RemoveIndirectJumpHooks();
            return false;
        }
    }
    const LONG error = DetourTransactionCommit();
    if (error != NO_ERROR) {
        S3RE_LOG("hook transaction commit failed (error %ld)", error);
        RemoveIndirectJumpHooks();
        return false;
    }

    for (const Hook& hook : hooks) {
        S3RE_LOG("hooked %s at 0x%08x (%s)", hook.name, static_cast<unsigned>(hook.address),
                 hook.kind == HookKind::Passthrough  ? "passthrough"
                 : hook.kind == HookKind::Unverified ? "replaced, unverified"
                 : OriginalMode()                    ? "replaced, calls the original"
                                                     : "replaced");
    }
    S3RE_LOG("%u hook(s) installed", static_cast<unsigned>(hooks.size()));
    g_installed = true;
    CountDirectCalls(hooks);
    return true;
}

void UninstallAll() {
    if (!g_installed || host::Active()) {
        return;
    }
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    for (const Hook& hook : Registry()) {
        if (Installed(hook) && !HasIndirectJumpPatch(hook.address)) {
            DetourDetach(hook.original, hook.replacement);
        }
    }
    DetourTransactionCommit();
    RemoveIndirectJumpHooks();
    g_installed = false;
}
#endif

}  // namespace s3re::hooks
