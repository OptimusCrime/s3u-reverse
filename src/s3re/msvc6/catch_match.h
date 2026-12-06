#pragma once

// Matching a game C++ exception (thrown by S3.EXE's MSVC 6.0 runtime,
// _CxxThrowException 0x61f027) against a catch clause of pointer type, as
// MSVC's frame handler does it, so that a replacement can implement the
// original's `catch (T* e)` with SEH (__try / __except). The thrown
// object's catchable types are compared with the clause's type descriptor
// (by address, or by decorated name for descriptors of other modules, as
// MSVC does), and the pointer is adjusted to the clause's type
// (__AdjustPointer).

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {

struct CatchMatch {
    bool matched = false;
    void* object = nullptr;  // the caught pointer, adjusted to the clause's type
};

// `descriptor`: the TypeDescriptor's address in S3.EXE; `decoratedName`:
// its name (".PAVCHResult@Win32@@").
CatchMatch MatchPointerCatch(const EXCEPTION_RECORD* record, std::uintptr_t descriptor, const char* decoratedName);

// Deletes a caught framework exception the way the original catch blocks
// do: its vtable slot 0 (scalar deleting destructor) with 1.
void DeleteCaughtException(void* object);

// `catch (...) { cleanup; throw; }` with SEH, in the original's order: the
// frames inside the try block unwind first (their __finally blocks / EH
// states), then the cleanup runs, then the same exception goes on. The
// filter saves the exception record and moves the thrown C++ object out of
// the dead throw frame (MSVC keeps it in _CxxThrowException's frame); the
// handler raises it again from there (RaiseException with the saved
// parameters, the object pointer pointing at the copy). A thrown object
// bigger than kRethrowObjectBytes (none of the game's: they throw
// pointers) falls back to running the cleanup in the filter.
constexpr std::size_t kRethrowObjectBytes = 256;
struct SavedException {
    EXCEPTION_RECORD record;
    alignas(8) std::uint8_t object[kRethrowObjectBytes];
    bool saved;
};
// The filter: true when the exception was saved (handle it, then Rethrow).
bool SaveForRethrow(const EXCEPTION_POINTERS* info, SavedException* out);
[[noreturn]] void Rethrow(SavedException* saved);

template <typename Body, typename Cleanup>
void CatchAllCleanUpRethrow(Body body, Cleanup cleanup) {
    SavedException saved;
    saved.saved = false;
    __try {
        body();
    } __except (SaveForRethrow(GetExceptionInformation(), &saved) ? EXCEPTION_EXECUTE_HANDLER
                                                                  : (cleanup(), EXCEPTION_CONTINUE_SEARCH)) {
        cleanup();
        Rethrow(&saved);
    }
}

}  // namespace s3re::msvc6
