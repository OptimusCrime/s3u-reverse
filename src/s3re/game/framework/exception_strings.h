#pragma once

// The string idioms the framework's exception code (Win32\Classes.cpp)
// inlines again and again, as small helpers (session 58,
// wip/framework-errors). Each calls the MSVC 6.0 string members in the
// original's order, so allocations, shared buffers and count bytes come out
// the same. The older files (win32_errors.cpp, directx_sound_files.cpp)
// still have their own copies of some of these.

#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"
#include "system/compiler.h"

#include <cstdint>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game::framework {

using msvc6::String;

// The empty string the compiler builds in place: the allocator byte, then
// _Tidy(false).
inline void MakeEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
}

// `target` = string(text) through two constructed temporaries:
// string(text, al) (0x407a50), string(that, 0, -1, al) (0x4078a0),
// target.assign(copy, 0, npos) (0x401d60), then both freed.
inline void AssignThroughConstructors(String* target, const char* text, const std::uint8_t* allocator) {
    String fromText;
    String copy;
    msvc6::String_FromText(&fromText, nullptr, text, allocator);
    msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu, allocator);
    msvc6::String_AssignSubstr(target, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

// The same with the temporaries built by _Tidy + assign: assign(text, n)
// (0x4021c0) and assign(that, 0, -1) (0x401d60).
inline void AssignThroughAssigns(String* target, const char* text, std::uint8_t allocator) {
    String fromText;
    MakeEmpty(&fromText, allocator);
    msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
    String copy;
    MakeEmpty(&copy, allocator);
    msvc6::String_AssignSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu);
    msvc6::String_AssignSubstr(target, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

// A string constructed empty (0x407880), then given `text` as above (the
// `string s = "..."` of the exception code).
inline void ConstructFromText(String* s, const char* text, const std::uint8_t* allocator) {
    msvc6::String_Default(s, nullptr, allocator);
    AssignThroughConstructors(s, text, allocator);
}

// The inlined "erase(0, npos), then free" of a string going out of scope
// (erase splits a shared buffer first).
inline void EraseAndFree(String* s) {
    msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// The same with the out-of-line erase (0x407b10).
inline void CallEraseAndFree(String* s) {
    msvc6::String_Erase(s, nullptr, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// The destructor of a string member: erased and freed; when that throws, only
// freed (the original's EH state for the member).
inline void DestroyMember(String* s) {
    S3RE_TRY {
        EraseAndFree(s);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::String_Tidy(s, nullptr, 1);
        }
    } S3RE_END;
}

// string(text) for one expression: the message an exception's constructor
// builds for its base class.
class TextMessage {
public:
    explicit TextMessage(const char* text) {
        MakeEmpty(&string_, 0);
        AssignThroughAssigns(&string_, text, 0);
    }
    ~TextMessage() noexcept(false) { EraseAndFree(&string_); }
    TextMessage(const TextMessage&) = delete;
    TextMessage& operator=(const TextMessage&) = delete;
    const String* get() const { return &string_; }

private:
    String string_;
};

// The end of most of the exceptions' constructors: the description made by
// the class's own Describe and thrown away (what is left of a log call).
template <class Exception>
void DropDescription(Exception* exception, String*(__fastcall* describe)(Exception* self, void* edx, String* result)) {
    String description;  // built by Describe
    describe(exception, nullptr, &description);
    EraseAndFree(&description);
}

// The thrown object of the framework's throwers: `construct(block)` on a
// block of `bytes` from operator new (null when that fails). If the
// constructor throws, the block is freed with operator delete while that
// exception unwinds, after the constructor's own frames, as the throwers'
// EH frames do (their state around the constructor call).
template <typename Construct>
void* ConstructThrownObject(std::uint32_t bytes, Construct construct) {
    void* const block = msvc6::GameOperatorNew(bytes);
    if (block == nullptr) {
        return nullptr;
    }
    void* object = nullptr;
    bool constructed = false;
    S3RE_TRY {
        object = construct(block);
        constructed = true;
    } S3RE_FINALLY {
        if (!constructed) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return object;
}

// `call` (a thrower such as ThrowWin32Error, given `s` by reference) with
// `s` destroyed (~string 0x401b60) while the exception it throws unwinds,
// as the original's EH state around the VERIFY macro's location string:
// after the thrower's own frames, before the caller's older states. When
// `call` returns (a test stub), `s` is left to the caller.
template <typename Call>
void DestroyedOnUnwind(String* s, Call call) {
    S3RE_TRY {
        call();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::String_Destroy(s, nullptr);
        }
    } S3RE_END;
}

// `body`, with `undo` run while an exception from it unwinds (one EH state
// of the original: the part built before `body` is destroyed again). Nests
// for consecutive states, the newest innermost.
template <typename Body, typename Undo>
void UndoOnUnwind(Body body, Undo undo) {
    S3RE_TRY {
        body();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            undo();
        }
    } S3RE_END;
}

// The game's throw (_CxxThrowException 0x61f027) of a pointer.
[[noreturn]] inline void ThrowPointer(void* object, const msvc6::ThrowInfo* info) {
    msvc6::ThrowObject(&object, info);
    S3RE_UNREACHABLE();
}

// The end of ThrowOutOfMemory, ThrowWin32Error, ThrowHResult, ThrowTimeout,
// ThrowMMError and ThrowMCIError (0x610960..0x6119a1): the exception object
// built (ConstructThrownObject) and thrown; while the exception unwinds,
// their local message string is destroyed (~string 0x401b60, EH state 3 of
// each), after a failed constructor's block is freed.
template <typename Construct>
[[noreturn]] void ThrowWithMessage(String* message, std::uint32_t bytes, Construct construct, const msvc6::ThrowInfo* info) {
    S3RE_TRY {
        ThrowPointer(ConstructThrownObject(bytes, construct), info);
    } S3RE_FINALLY {
        msvc6::String_Destroy(message, nullptr);
    } S3RE_END;
    S3RE_UNREACHABLE();
}

}  // namespace s3re::game::framework
