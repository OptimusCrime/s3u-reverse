// DebugLog (0x00428720): the game's printf-style debug log, compiled to a
// bare `ret` in the release build. 688 call sites pass German or English
// messages about unexpected states (e.g. "GFX: ShadowAnimation not found
// %u:%u" from the sprite lookup 0x5fabb0, whose bounds check does nothing
// else). Our replacement (s5; a passthrough before) does what the original
// does, return with every register, the flags and the thread's last error
// as they were, and as tooling writes the messages to s3re.log, at most kPerSite times
// per call site, with the first few return addresses on the stack (the
// callers of the function that logs).
//
// The same bytes are also CThread::OnExit (linker folding): those calls are
// thiscall without a format string. Only calls whose first stack argument
// points into S3.EXE's data are formatted, and formatting is guarded by SEH
// (a %s argument could be a bad pointer).
//
// Our replacements call DebugLog too, with the original's format string
// (game/debug_log.h). Those call sites lie in s3re.dll; they are logged as
// "s3re.dll+RVA", and the stack callers (return addresses in S3.EXE) tell
// which original call site reached the replacement. Their limit counts per
// site and format string.

#include "game/debug_log.h"
#include "common/word_size.h"
#include "game/texts.h"
#include "hooks.h"
#include "log.h"

#include <windows.h>
#include <intrin.h>

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uintptr_t kGameCodeBegin = 0x00401000;
constexpr std::uintptr_t kGameCodeEnd = 0x0063a000;    // raw-ok: section bound
constexpr std::uintptr_t kGameDataBegin = 0x0063a000;  // .rdata and .data; raw-ok: section bound
constexpr std::uintptr_t kGameDataEnd = 0x007ed000;
// A format string of the game's: in S3.EXE's data, or (direct build) in
// our copy of it (game/global_access.h).
bool IsGameFormat(std::uintptr_t address) {
    return (address >= kGameDataBegin && address < kGameDataEnd) || InOurData(address);
}

constexpr int kPerSite = 5;
constexpr int kSites = 1024;

SRWLOCK g_lock = SRWLOCK_INIT;

// Our own image (s3re.dll), found from an address inside it.
struct OwnImage {
    std::uintptr_t begin = 0;
    std::uintptr_t end = 0;
};

OwnImage FindOwnImage() {
    OwnImage image;
    HMODULE module = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                               GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&FindOwnImage), &module) &&
        module != nullptr) {
        const auto base = reinterpret_cast<const std::uint8_t*>(module);
        const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
        image.begin = reinterpret_cast<std::uintptr_t>(base);
        image.end = image.begin + nt->OptionalHeader.SizeOfImage;
    }
    return image;
}

const OwnImage& Own() {
    static const OwnImage image = FindOwnImage();
    return image;
}
std::uintptr_t g_siteAddress[kSites];
int g_siteCount[kSites];

// Returns how many times this site has logged before (and counts this one).
int CountSite(std::uintptr_t site) {
    AcquireSRWLockExclusive(&g_lock);
    int previous = -1;
    for (int i = (site >> 2) % kSites, probes = 0; probes < kSites; i = (i + 1) % kSites, ++probes) {
        if (g_siteAddress[i] == site || g_siteAddress[i] == 0) {
            g_siteAddress[i] = site;
            previous = g_siteCount[i]++;
            break;
        }
    }
    ReleaseSRWLockExclusive(&g_lock);
    return previous < 0 ? kPerSite : previous;  // table full: don't log
}

bool Format(char* buffer, std::size_t size, const char* format, va_list args) {
    __try {
        _vsnprintf_s(buffer, size, _TRUNCATE, format, args);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Return-address candidates above our frame (dword before is a call rel32).
// Stops at the end of the committed stack (a new thread's stack is short).
// The direct build has no original code, so no such callers either.
void LogCallers([[maybe_unused]] const std::uintptr_t* stack) {
}

}  // namespace

using DebugLogFn = void(__cdecl*)(const char* format, ...);

namespace {

std::vector<DebugLogCall>* g_capture = nullptr;

// How many arguments a printf format consumes (conversions other than %%).
std::uint32_t CountConversions(const char* format) {
    std::uint32_t count = 0;
    for (const char* p = format; *p != 0; ++p) {
        if (*p != '%') {
            continue;
        }
        ++p;
        while (*p != 0 && std::strchr("-+ #0123456789.*hlL", *p) != nullptr) {
            ++p;
        }
        if (*p == 0) {
            break;
        }
        if (*p != '%') {
            ++count;
        }
    }
    return count;
}

// Calls of the folded `ret` that are not DebugLog: the Watcom containers'
// element destroyers call an empty destructor (thiscall, ECX = the
// element) that the linker folded into DebugLog's bytes; their first stack
// slot is a saved register that may point into S3.EXE's data (e.g. the
// chunk cache's node deallocator 0x4a8f10, reached from
// CLogicThread::LoadSaveGame with EDI = 0x7ad4fc). Return addresses.
constexpr std::uintptr_t kFoldedDestructorSites[] = {
    0x00428310, 0x00429013, 0x00472ec6, 0x004a8f26, 0x005b8003, 0x005dfe53,
};

bool IsFoldedDestructorCall(std::uintptr_t site) {
    for (const std::uintptr_t folded : kFoldedDestructorSites) {
        if (site == folded) {
            return true;
        }
    }
    return false;
}

void LogMessageGuarded(const std::uintptr_t* stack);

// `stack` is ESP at entry: [0] return address, [1] format, [2...] arguments.
// The original changes nothing, so the thread's last error (which the file
// writes of the log could change) is kept as well.
void __stdcall LogMessage(const std::uintptr_t* stack) {
    const DWORD lastError = GetLastError();
    LogMessageGuarded(stack);
    SetLastError(lastError);
}

void LogMessageGuarded(const std::uintptr_t* stack) {
    const std::uintptr_t site = stack[0];
    const std::uintptr_t formatAddress = stack[1];
    if (IsFoldedDestructorCall(site)) {
        return;
    }
    if (g_capture != nullptr && IsGameFormat(formatAddress)) {
        DebugLogCall call{};
        call.format = static_cast<std::uint32_t>(formatAddress);
        call.count = CountConversions(reinterpret_cast<const char*>(formatAddress));
        if (call.count > kDebugLogCaptureArgs) {
            call.count = kDebugLogCaptureArgs;
        }
        for (std::uint32_t i = 0; i < call.count; ++i) {
            call.args[i] = static_cast<std::uint32_t>(stack[2 + i]);
        }
        g_capture->push_back(call);
    }
    const bool fromGame = site >= kGameCodeBegin && site < kGameCodeEnd;
    const bool fromOurs = site >= Own().begin && site < Own().end;
    if ((!fromGame && !fromOurs) || !IsGameFormat(formatAddress)) {
        return;
    }
    // Replacements reach DebugLog through GameDebugLog's few template
    // instances, so one site in s3re.dll serves many messages: count those
    // per site and format string (else e.g. "NET: CloseSession" was never
    // logged once five other messages had used the same instance).
    const std::uintptr_t key = fromOurs ? (site ^ (formatAddress * 2654435761u)) | 1u : site;
    const int previous = CountSite(key);
    if (previous >= kPerSite) {
        return;
    }
    const char* format = reinterpret_cast<const char*>(formatAddress);
    char message[512];
    const bool ok = Format(message, sizeof(message), format,
                           reinterpret_cast<va_list>(const_cast<std::uintptr_t*>(stack + 2)));
    if (fromGame) {
        S3RE_LOG("DebugLog from %08x: %s%s", static_cast<unsigned>(site),
                 ok ? message : "(could not format) ", ok ? "" : format);
    } else {
        S3RE_LOG("DebugLog from s3re.dll+%x (replacement): %s%s",
                 static_cast<unsigned>(site - Own().begin), ok ? message : "(could not format) ",
                 ok ? "" : format);
    }
    // A replacement is reached from many original call sites: log the
    // callers every time (the per-site limit still applies).
    if (previous == 0 || fromOurs) {
        LogCallers(stack + 1);
    }
}

}  // namespace

// Purpose: The game's debug log: does nothing in the release build (a bare
// `ret`); ours keeps everything as it was and writes the message to
// s3re.log.
// The original is a bare `ret` that leaves every register as it was; ours
// does the same (saves and restores all registers and flags, and the last
// error), so no caller can notice it, whatever it assumes. It stays
// installed in original mode (S3RE_HOOK_ALWAYS) for the log; since the
// original's whole effect is returning, ours needs no call of it there.
// (In 64 bits a variadic function keeps its first four arguments in the slots
// its caller leaves above the return address, so the stack reads the same.)
void __cdecl Hooked_DebugLog(const char* format, ...) {
    va_list arguments;
    va_start(arguments, format);
    std::uintptr_t* const stack = reinterpret_cast<std::uintptr_t*>(arguments) - 2;
    stack[1] = reinterpret_cast<std::uintptr_t>(format);
    LogMessage(stack);
    va_end(arguments);
}

S3RE_HOOK_ALWAYS(0x00428720, DebugLog, DebugLogFn, Original_DebugLog, Hooked_DebugLog);

// Purpose: The empty destructors and cleanups the linker folded into
// DebugLog's bare `ret` (debug_log.h): typed aliases of 0x428720.
void __fastcall EmptyDestructor(const void* /*object*/, void* /*edx*/) {}
void __cdecl EmptyCleanup(const void* /*first*/, const void* /*second*/) {}
S3RE_FOLDED(0x00428720, Hooked_DebugLog, EmptyDestructor);
S3RE_FOLDED(0x00428720, Hooked_DebugLog, EmptyCleanup);

void SetDebugLogCapture(std::vector<DebugLogCall>* calls) {
    g_capture = calls;
}

}  // namespace s3re::game
