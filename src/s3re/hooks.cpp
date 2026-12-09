#include "hooks.h"

#include "log.h"

#include <windows.h>
#include <detours.h>

#include <cstring>
#include <string>
#include <vector>

namespace s3re::hooks {
namespace {

struct Hook {
    const char* name;
    std::uintptr_t address;
    HookKind kind;
    void** original;
    void* replacement;
    CallStats* stats;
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

}  // namespace

HookRegistrar::HookRegistrar(const char* name, std::uintptr_t address, HookKind kind,
                             void** original, void* replacement,
                             CallStats* stats) {
    Registry().push_back({name, address, kind, original, replacement, stats});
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

void LogCallCounts() {
    if (!g_installed) {
        return;
    }
    for (const Hook& hook : Registry()) {
        if (hook.stats == nullptr || !Installed(hook)) {
            continue;  // not counted, or not installed
        }
        S3RE_LOG("calls %s %lu", hook.name, hook.stats->calls.load(std::memory_order_relaxed));
    }
    for (const Hook& hook : Registry()) {
        if (hook.stats == nullptr || !Installed(hook)) {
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

bool InstallAll() {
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
    return true;
}

void UninstallAll() {
    if (!g_installed) {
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

}  // namespace s3re::hooks
