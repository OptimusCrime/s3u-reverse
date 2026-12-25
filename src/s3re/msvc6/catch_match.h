#pragma once

// Matching a game C++ exception (thrown by S3.EXE's MSVC 6.0 runtime,
// _CxxThrowException 0x61f027) against a catch clause of pointer type, as
// MSVC's frame handler does it, so that a replacement can implement the
// original's `catch (T* e)` with SEH (__try / __except). The thrown
// object's catchable types are compared with the clause's type descriptor
// (by address, or by decorated name for descriptors of other modules, as
// MSVC does), and the pointer is adjusted to the clause's type
// (__AdjustPointer).
//
// Written as
//
//     S3RE_TRY_CATCH {
//         ...
//     } S3RE_CATCH(Filter(S3RE_THROWN, &caught)) {
//         ...                       // the exceptions `Filter` takes (not 0)
//     } S3RE_CATCH_END
//
// with `int Filter(msvc6::Thrown thrown, ...)`. In the 64-bit build it is
// standard C++, a catch (...) that throws on what the filter doesn't take:
// the filter runs after the inner frames are gone, not before, and an access
// violation is never caught.

#include "common/word_size.h"

#include <cstddef>
#include <cstdint>
#include <exception>

#if !S3RE_64BIT()
#include <excpt.h>
struct _EXCEPTION_RECORD;
#endif

namespace s3re::game::framework {
struct CException;  // game/framework/exceptions.h: the base of all the classes caught here
}

namespace s3re::thirdparty {
struct CTextException;  // thirdparty/paintlib_layout.h
}
namespace s3re::game::credits {
struct CreditsError;  // game/ui/credits_text.h
}

namespace s3re::msvc6 {

namespace rtti {
struct TypeDescriptor;  // msvc6/rtti.h
}

struct ThrowInfo;  // msvc6/exception_data.h

// What a filter answers: its catch block takes the exception, or the next one is asked.
constexpr int kNotCaught = 0;
constexpr int kCaught = 1;

#if S3RE_64BIT()

// The exception being handled: the framework's are thrown as pointers, two
// other classes by value. All null: something else.
struct ThrownException {
    game::framework::CException* pointer = nullptr;
    thirdparty::CTextException* text = nullptr;
    game::credits::CreditsError* credits = nullptr;
};
using Thrown = const ThrownException*;

// Purpose: what the innermost catch block is handling.
ThrownException CurrentException();

#define S3RE_TRY_CATCH try
#define S3RE_CATCH(filter)                                                                     \
    catch (...) {                                                                              \
        [[maybe_unused]] const ::s3re::msvc6::ThrownException s3re_thrown = ::s3re::msvc6::CurrentException(); \
        if ((filter) == ::s3re::msvc6::kNotCaught) {                                           \
            throw;                                                                             \
        }
#define S3RE_CATCH_END }
#define S3RE_THROWN (&s3re_thrown)

#else

using Thrown = const _EXCEPTION_RECORD*;  // Windows' record, only passed on

#define S3RE_TRY_CATCH __try
#define S3RE_CATCH(filter) __except (filter)
#define S3RE_CATCH_END
#define S3RE_THROWN (*static_cast<_EXCEPTION_RECORD* const*>(_exception_info()))

#endif

struct CatchMatch {
    bool matched = false;
    game::framework::CException* object = nullptr;  // the caught pointer, adjusted to the clause's type
    void* thrown = nullptr;                         // the thrown pointer and its throw info, to throw it again
    const ThrowInfo* info = nullptr;
};

// `descriptor`: the type descriptor (game::type_descriptor); `decoratedName`:
// its name (".PAVCHResult@Win32@@").
CatchMatch MatchPointerCatch(Thrown thrown, const rtti::TypeDescriptor* descriptor, const char* decoratedName);

// Deletes a caught framework exception the way the original catch blocks
// do: its vtable slot 0 (scalar deleting destructor) with 1.
void DeleteCaughtException(game::framework::CException* object);

// `catch (...) { cleanup; throw; }` with SEH, in the original's order: the
// frames inside the try block unwind first (their __finally blocks / EH
// states), then the cleanup runs, then the same exception goes on. The
// filter saves the exception record and moves the thrown C++ object out of
// the dead throw frame (MSVC keeps it in _CxxThrowException's frame); the
// handler raises it again from there (RaiseException with the saved
// parameters, the object pointer pointing at the copy). A thrown object
// bigger than kRethrowObjectBytes (none of the game's: they throw
// pointers) falls back to running the cleanup in the filter.
#if S3RE_64BIT()
struct SavedException {
    std::exception_ptr exception;
    bool saved = false;
};
#else
constexpr std::size_t kRethrowObjectBytes = 256;
constexpr std::size_t kExceptionRecordBytes = 80;
struct SavedException {
    alignas(4) std::uint8_t record[kExceptionRecordBytes];
    alignas(8) std::uint8_t object[kRethrowObjectBytes];
    bool saved;
};
#endif
// The filter: true when the exception was saved (handle it, then Rethrow).
bool SaveForRethrow(Thrown thrown, SavedException* out);
[[noreturn]] void Rethrow(SavedException* saved);

template <typename Body, typename Cleanup>
void CatchAllCleanUpRethrow(Body body, Cleanup cleanup) {
#if S3RE_64BIT()
    // What the original's source says. (A Windows exception, an access violation
    // say, passes without the cleanup here: the program ends with it.)
    try {
        body();
    } catch (...) {
        cleanup();
        throw;
    }
#else
    SavedException saved;
    saved.saved = false;
    __try {
        body();
    } __except (SaveForRethrow(S3RE_THROWN, &saved) ? kCaught
                                                                  : (cleanup(), kNotCaught)) {
        cleanup();
        Rethrow(&saved);
    }
#endif
}

}  // namespace s3re::msvc6
