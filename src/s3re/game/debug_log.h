#pragma once

// Calls the game's DebugLog (0x00428720, see debug_log.cpp) the way an
// original function does, so that replacements keep the original's
// diagnostics: in the release build it is a bare `ret`; with our DLL its
// passthrough writes the message to s3re.log. `format` is the address of
// the original's format string in S3.EXE (declared in game/texts.h).

#include "game/call.h"
#include "game/global_access.h"

#include <cstdint>
#include <vector>

namespace s3re::game {

// Our DebugLog (debug_log.cpp), a naked function.
void __cdecl Hooked_DebugLog(const char* format, ...);

template <typename... Args>
void GameDebugLog(const GameText& format, Args... args) {
    S3RE_CALL(0x00428720, Hooked_DebugLog)(format.c_str(), args...);
}

// A call of 0x428720 that is not a log message: the linker folded empty
// functions (destructors the Watcom containers and unwinding call with ECX
// = the object, no-ops) into DebugLog's bare `ret`.
//   S3RE_CALL_FOLDED_RET(ThisFn)(object, nullptr);
// The injected build calls it as the original does (the tests stub that
// address; our DebugLog skips such calls by their return addresses in
// S3.EXE). The direct build leaves the call out: the original does nothing
// there, and our DebugLog, called from our code, would read the caller's
// stack as a format and its arguments.
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
#define S3RE_CALL_FOLDED_RET(FnType) ([](auto&&...) {})
#else
#define S3RE_CALL_FOLDED_RET(FnType) S3RE_CALL_AS(0x00428720, Hooked_DebugLog, FnType)
#endif

// The same folded `ret` as typed aliases (S3RE_FOLDED, debug_log.cpp): an
// empty destructor (ECX = the object) and an empty cleanup the unwinding
// code calls with two stack arguments. Call them as
//   S3RE_CALL(0x00428720, EmptyDestructor)(object, nullptr);
// the injected build calls 0x428720 as the original does, the direct build
// the empty alias. (S3RE_CALL_FOLDED_RET stays for callers that still hold
// the object as a number.)
void __fastcall EmptyDestructor(const void* object, void* edx);
void __cdecl EmptyCleanup(const void* first, const void* second);

// For tests: while a capture is set, every DebugLog call with a format in
// S3.EXE's data (from original code or ours) is appended to it: the format
// address and as many argument dwords as the format has conversions. Not
// thread-safe; only for --test mode.
constexpr std::uint32_t kDebugLogCaptureArgs = 16;

struct DebugLogCall {
    std::uint32_t format;
    std::uint32_t count;
    std::uint32_t args[kDebugLogCaptureArgs];

    bool operator==(const DebugLogCall& other) const {
        if (format != other.format || count != other.count) {
            return false;
        }
        for (std::uint32_t i = 0; i < count; ++i) {
            if (args[i] != other.args[i]) {
                return false;
            }
        }
        return true;
    }
    bool operator!=(const DebugLogCall& other) const { return !(*this == other); }
};

void SetDebugLogCapture(std::vector<DebugLogCall>* calls);

// Captures the DebugLog calls made during its lifetime.
class DebugLogRecorder {
public:
    DebugLogRecorder() { SetDebugLogCapture(&calls_); }
    ~DebugLogRecorder() { SetDebugLogCapture(nullptr); }
    DebugLogRecorder(const DebugLogRecorder&) = delete;
    DebugLogRecorder& operator=(const DebugLogRecorder&) = delete;

    // The calls since the last Take.
    std::vector<DebugLogCall> Take() {
        std::vector<DebugLogCall> calls;
        calls.swap(calls_);
        return calls;
    }

private:
    std::vector<DebugLogCall> calls_;
};

}  // namespace s3re::game
