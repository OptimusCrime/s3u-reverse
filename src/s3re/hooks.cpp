#include "hooks.h"

#include "common/word_size.h"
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

// The 64-bit program has no original code to hook: only the host's start.
bool InstallAll() {
    g_installed = host::InstallJumps({});
    return g_installed;
}

void UninstallAll() {}

}  // namespace s3re::hooks
