#pragma once

// Helpers for replacements of the lobby code (Dirk\lobbyclient.cpp,
// Dirk\Lobby.cpp, Dirk\protocol.cpp) whose original functions have large
// MSVC 6 exception frames (round 20).
//
// - Cleanups: the original's EH unwind map as a stack. MSVC 6 numbers the
//   states of a function's frame and keeps, for each state, the destructor
//   of the newest live object and the state below it; that is a stack of
//   (destructor, object) pairs, and the code changes it only at its top
//   (an object constructed: push; destroyed: pop first, then the
//   destructor runs; finished construction or a temporary moved into it:
//   the top's destructor changes, e.g. _Tidy(true) 0x401d20 while a string
//   is being built, ~string 0x401b60 afterwards). Guarded(cleanups, body)
//   runs the body and, when a game C++ exception leaves it, calls the live
//   destructors newest first, as __CxxFrameHandler does. An entry may be
//   conditional on a flag word (bit 0), as the hidden result object of a
//   function returning a class by value ("constructed" flag in the frame).
//   Each entry's destructor is one of our typed declarations named with
//   S3RE_CALL, so the compiler checks it against the object.
// - The string members (MSVC 6 std::string out of line): their addresses,
//   for S3RE_CALL.
// - AssertFailed: an inlined ASSERT: the file and condition strings, each
//   made in one of the ways the compiler used, and the thrower
//   (Lobby::ThrowDataError 0x5ffcc0 / ThrowSyncError 0x600170, fastcall
//   (condition, file), line). The throwers never return.
//
// Calls of S3.EXE functions are typed: S3RE_CALL with our declaration, or
// the generated methods (msvc6::String, CLMGeneric, CMemoryBlock).
//
// Allocator bytes: the original passes uninitialized bytes of its own frame
// as the strings' allocator objects almost everywhere here; ours pass 0
// (docs/reimplementation_notes.md, "Uninitialized stack data"); each
// function says where such a byte can be seen.

#include "game/call.h"
#include "game/class_types.h"
#include "game/framework/memory_block_methods.h"
#include "game/net/lobby_generic_message_methods.h"
#include "msvc6/string.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <type_traits>

// The throwers (framework/win32_exceptions.cpp; fastcall (condition, file),
// line; they never return).
namespace s3re::msvc6 {
void __cdecl JmpThunk_434680();  // msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
void __fastcall Lobby_ThrowDataError(const msvc6::String* text, const msvc6::String* file, std::int32_t line);
void __fastcall Lobby_ThrowSyncError(const msvc6::String* text, const msvc6::String* file, std::int32_t line);
}  // namespace s3re::game

namespace s3re::game::lobby_frames {

using msvc6::String;

// Addresses as numbers and calls through them, left for the users not yet
// typed (the chat log's stream in lobby_chat_log.cpp, GetPatchInfos' result
// vectors in lobby_patch_infos.cpp, CLobbyServer::GetSecond's result, the
// generic insertAt's value in logic_lobby.cpp, a skip list node's key) and
// for the tests' scenes. New code uses typed calls.
inline std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
inline void* Pointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

template <class... Args>
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(fn)(self, nullptr, static_cast<std::uint32_t>(args)...);
}
template <class... Args>
std::uint32_t Call(std::uintptr_t fn, const void* self, Args... args) {
    return Call(fn, Address(self), args...);
}

// The string members.
inline S3RE_CODE_CONSTANT std::uintptr_t kStringTidy = S3RE_CODE(0x00402170, String_Tidy);          // _Tidy(bool)
inline S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);      // _Tidy(true), out of line
inline S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);       // ~string
inline S3RE_CODE_CONSTANT std::uintptr_t kStringDefault = S3RE_CODE(0x00407880, String_Default);       // string(const allocator&)
inline S3RE_CODE_CONSTANT std::uintptr_t kStringFromText = S3RE_CODE(0x00407a50, String_FromText);      // string(const char*, const allocator&)
inline S3RE_CODE_CONSTANT std::uintptr_t kStringFromChars = S3RE_CODE(0x00401a10, String_FromChars);     // string(const char*, n)
inline S3RE_CODE_CONSTANT std::uintptr_t kStringSubstr = S3RE_CODE(0x004078a0, String_FromSubstr);        // string(const string&, pos, n, alloc)
inline S3RE_CODE_CONSTANT std::uintptr_t kStringAssignSubstr = S3RE_CODE(0x00401d60, String_AssignSubstr);  // assign(const string&, pos, n)
inline S3RE_CODE_CONSTANT std::uintptr_t kStringAssignChars = S3RE_CODE(0x004021c0, String_AssignChars);   // assign(const char*, n)
inline S3RE_CODE_CONSTANT std::uintptr_t kStringErase = S3RE_CODE(0x00407b10, String_Erase);         // erase(pos, n)

inline S3RE_CODE_CONSTANT std::uintptr_t kThrowDataError = S3RE_CODE(0x005ffcc0, Lobby_ThrowDataError);  // Lobby::ThrowDataError (fastcall, line)
inline S3RE_CODE_CONSTANT std::uintptr_t kThrowSyncError = S3RE_CODE(0x00600170, Lobby_ThrowSyncError);  // Lobby::ThrowSyncError (fastcall, line)

inline std::uint32_t Npos() { return msvc6::detail::Npos(); }

// --- the unwind stack -------------------------------------------------------

class Cleanups {
public:
    // `destructor`: one of our declarations of a thiscall member (written as
    // __fastcall with the dummy EDX), named with S3RE_CALL so the original's
    // code runs; the compiler checks that it takes `object`'s class.
    template <class R, class T>
    void Push(R(__fastcall* destructor)(T*, void*), std::type_identity_t<T>* object) {
        PushIf(destructor, object, nullptr);
    }
    // A destructor still declared with its object as a number
    // (IfstreamCompleteDestructor: the stream is a byte array in its owner).
    template <class R>
    void Push(R(__fastcall* destructor)(std::uintptr_t, void*), void* object) {
        entries_[count_] = Entry{reinterpret_cast<Destructor>(destructor), object, nullptr, 1};
        count_ = count_ + 1;
    }
    // Destroyed only while (*flag & mask) is non-zero (checked when unwinding).
    template <class R, class T>
    void PushIf(R(__fastcall* destructor)(T*, void*), std::type_identity_t<T>* object,
                const volatile std::uint32_t* flag, std::uint32_t mask = 1) {
        entries_[count_] = Entry{Erased(destructor), object, flag, mask};
        count_ = count_ + 1;
    }
    void Pop() { count_ = count_ - 1; }
    // The newest object's destructor changes (a state change in place).
    template <class R, class T>
    void Retarget(R(__fastcall* destructor)(T*, void*)) {
        entries_[count_ - 1].destructor = Erased(destructor);
    }
    int Depth() const { return count_; }
    void PopTo(int depth) { count_ = depth; }

    void Unwind() { UnwindTo(0); }

    // Calls the destructors of the entries above `depth`, newest first (a
    // catch block entered: the objects of its try block are gone).
    void UnwindTo(int depth) {
        while (count_ > depth) {
            count_ = count_ - 1;
            const Entry& entry = entries_[count_];
            if (entry.flag == nullptr || (*entry.flag & entry.mask) != 0) {
                entry.destructor(entry.object, nullptr);
            }
        }
    }

private:
    // The stack keeps every entry's object as a void*: its type was checked
    // against the destructor's when it was pushed (the same thiscall, EAX
    // ignored).
    using Destructor = void(__fastcall*)(void* object, void* edx);
    template <class R, class T>
    static Destructor Erased(R(__fastcall* destructor)(T*, void*)) {
        return reinterpret_cast<Destructor>(destructor);
    }

    struct Entry {
        Destructor destructor;
        void* object;
        const volatile std::uint32_t* flag;
        std::uint32_t mask;
    };
    Entry entries_[32] = {};
    volatile int count_ = 0;
};

// The EH maps' destructor of a CLMGeneric: the thunk 0x434680 (jmp to
// ~CLMGeneric 0x602190; msvc6/thunks_adjustor.cpp, declared without
// parameters), with the type of what it forwards to.
using MessageDestructorFn = void(__fastcall*)(framework::CLMGeneric* self, void* edx);
inline MessageDestructorFn MessageUnwind() {
    return S3RE_CALL_AS(0x00434680, msvc6::JmpThunk_434680, MessageDestructorFn);
}

// Runs `body`; a game C++ exception leaving it first unwinds `cleanups`.
template <class Body>
void Guarded(Cleanups& cleanups, Body&& body) {
    __try {
        body();
    } __finally {
        if (AbnormalTermination()) {
            cleanups.Unwind();
        }
    }
}

// --- strings -------------------------------------------------------------------

// The first temporary of an assignment through two temporaries: from the C
// string (0x407a50) or by _Tidy(false) + assign(text, strlen).
enum class FirstTemp { FromText, TidyAssign };

// `target` = `text` the way the inlined assignment from a C string does it:
// a temporary from the text, a second one copied from it (0x4078a0 (first,
// 0, npos)), assign(second, 0, npos), both temporaries _Tidy(true). The
// temporaries' allocator bytes are uninitialized frame bytes in the
// original (never copied anywhere).
inline void AssignThroughTemporaries(Cleanups& c, String* target, const char* text, FirstTemp how) {
    String first{};
    String second{};
    std::uint8_t allocator = 0;
    if (how == FirstTemp::FromText) {
        first.FromText(text, &allocator);
    } else {
        first.allocator = allocator;
        first.Tidy(0);
        first.AssignChars(text, static_cast<std::uint32_t>(std::strlen(text)));
    }
    c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &first);
    second.FromSubstr(&first, 0, Npos(), &allocator);
    c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &second);
    target->AssignSubstr(&second, 0, Npos());
    c.Pop();
    second.Tidy(1);
    c.Pop();
    first.Tidy(1);
}

// How one of an ASSERT's two strings is made.
enum class Make {
    TidyThenTemps,     // _Tidy(false) (allocator byte set), then through two temporaries
    DefaultThenTemps,  // the default constructor 0x407880, then through two temporaries
    FromChars,         // string(text, -1) 0x401a10 directly
};

struct StringRecipe {
    Make make;
    FirstTemp temp = FirstTemp::FromText;
};

// Builds `s` from `text` by `recipe`; afterwards `s` is the top entry of
// `c` with ~string as its destructor.
inline void BuildString(Cleanups& c, String* s, const char* text, const StringRecipe& recipe,
                        std::uint8_t allocator = 0) {
    switch (recipe.make) {
    case Make::FromChars:
        s->FromChars(text, 0xFFFFFFFFu);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), s);
        return;
    case Make::TidyThenTemps:
        s->allocator = allocator;
        s->Tidy(0);
        break;
    case Make::DefaultThenTemps:
        s->Default(&allocator);
        break;
    }
    c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), s);
    AssignThroughTemporaries(c, s, text, recipe.temp);
    c.Retarget(S3RE_CALL(kStringDestroy, msvc6::String_Destroy));
}

// The throwers: S3RE_CALL(kThrowDataError, Lobby_ThrowDataError) or
// S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError).
using ThrowFn = void(__fastcall*)(const String* condition, const String* file, std::int32_t line);

struct AssertSite {
    const char* file;
    StringRecipe fileRecipe;
    const char* condition;
    StringRecipe conditionRecipe;
    ThrowFn thrower;
    std::int32_t line;
};

// A failed ASSERT: the file string, then the condition string, then the
// thrower (never returns). `allocator`: the strings' allocator byte (0: the
// original's is an uninitialized frame byte).
inline void AssertFailed(const AssertSite& site, std::uint8_t allocator = 0) {
    Cleanups c;
    String file{};
    String condition{};
    Guarded(c, [&] {
        BuildString(c, &file, site.file, site.fileRecipe, allocator);
        BuildString(c, &condition, site.condition, site.conditionRecipe, allocator);
        site.thrower(&condition, &file, site.line);
    });
}

// --- the original's frame ----------------------------------------------------------
//
// Several string and vector copies of this code take the allocator byte of
// a copied string from the low byte of a pointer argument (the address of
// the source object, e.g. CServerData's insertAt 0x5f40f0), so the
// addresses of the original's locals end up in the data. Such a
// replacement keeps those locals at the original's places: a naked entry
// thunk (S3RE_FRAME_THUNK, installed with S3RE_HOOK_NAKED, since a counting
// thunk would add a frame) reserves the room the original's frame takes
// below the return address and passes its base F (= return address slot -
// `below`, the original's ESP after its prologue) to the body, which puts
// those locals at F + their offsets in the disassembly. The uninitialized
// bytes the original reads there are then the same bytes too.
//
// The thunk is the replacement, a naked function declared with the
// original's signature, so the hook and the callers use its real type:
//   __declspec(naked) R __fastcall Name(Self* self, void* edx, ...)
//       S3RE_FRAME_THUNK(NameBody, below, argBytes)
// body: R __fastcall NameBody(Self* self (ECX, passed through),
// std::uint8_t* frame (EDX), const NameArgs* args), NameArgs a struct of the
// stack arguments in their order (argBytes of them).
#define S3RE_FRAME_THUNK(body, below, argBytes)                                                    \
    {                                                                                              \
        __asm push ebp __asm mov ebp, esp __asm lea edx, [ebp + 4 - (below)]                       \
        __asm sub esp, (below) __asm lea eax, [ebp + 8] __asm push eax __asm call body             \
        __asm mov esp, ebp __asm pop ebp __asm ret argBytes                                        \
    }

// A local of the original's frame at F + offset.
template <class T>
T* FrameAt(std::uint8_t* frame, std::size_t offset) {
    return reinterpret_cast<T*>(frame + offset);
}

// --- lobby messages (Lobby::CLMGeneric) ---------------------------------------------

// CLMGeneric::GetSize() (0x6021b0).
inline std::uint32_t MessageSize(framework::CLMGeneric* message) { return message->GetSize(); }
// The message's byte at `offset`: GetData (0x602580), then its CMemoryBlock's
// CheckedAt (0x600f10).
inline std::uint8_t* MessageAt(framework::CLMGeneric* message, std::uint32_t offset) {
    return message->GetData()->CheckedAt(offset);
}
// The zero-terminated text there.
inline const char* MessageText(framework::CLMGeneric* message, std::uint32_t offset) {
    return reinterpret_cast<const char*>(MessageAt(message, offset));
}
// The dword there (unaligned).
inline std::uint32_t MessageDword(framework::CLMGeneric* message, std::uint32_t offset) {
    std::uint32_t value;
    std::memcpy(&value, MessageAt(message, offset), sizeof(value));
    return value;
}

}  // namespace s3re::game::lobby_frames
