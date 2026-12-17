#pragma once

// Helpers for replacements of the lobby code (Dirk\lobbyclient.cpp,
// Dirk\Lobby.cpp, Dirk\protocol.cpp) whose original functions have large
// MSVC 6 exception frames (round 20).
//
// - Call(address, this, args...): a thiscall of an S3.EXE function (written
//   as __fastcall with the dummy EDX).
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
// - The string members (MSVC 6 std::string out of line) by address.
// - AssertFailed: an inlined ASSERT: the file and condition strings, each
//   made in one of the ways the compiler used, and the thrower
//   (Lobby::ThrowDataError 0x5ffcc0 / ThrowSyncError 0x600170, fastcall
//   (condition, file), line). The throwers never return.
//
// Allocator bytes: the original passes uninitialized bytes of its own frame
// as the strings' allocator objects almost everywhere here; ours pass 0
// (docs/reimplementation_notes.md, "Uninitialized stack data"); each
// function says where such a byte can be seen.

#include "game/call.h"
#include "game/class_types.h"
#include "msvc6/string.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <type_traits>

namespace s3re::game::lobby_frames {

using msvc6::String;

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

// The same through one of our replacements, named at the call site with
// S3RE_CALL (game/call.h; standalone stage 3): the arguments become dwords
// as above, then the replacement's parameter types; EAX comes back as a
// dword (a replacement declared void gives nothing back, so a caller that
// uses EAX does not compile).
template <class T>
T FromDword(std::uint32_t value) {
    if constexpr (std::is_pointer_v<T>) {
        return reinterpret_cast<T>(static_cast<std::uintptr_t>(value));
    } else {
        return static_cast<T>(value);
    }
}
template <class R>
std::uint32_t ToDword(R value) {
    if constexpr (std::is_pointer_v<R>) {
        return Address(value);
    } else {
        return static_cast<std::uint32_t>(value);
    }
}
template <class R, class Self, class... Params, class... Args>
auto Call(R(__fastcall* fn)(Self, void*, Params...), std::uint32_t self, Args... args) {
    static_assert(sizeof...(Params) == sizeof...(Args), "the replacement's argument count");
    if constexpr (std::is_void_v<R>) {
        fn(FromDword<Self>(self), nullptr, FromDword<Params>(static_cast<std::uint32_t>(args))...);
    } else {
        static_assert(sizeof(R) == sizeof(std::uint32_t), "EAX: the replacement returns a dword");
        return ToDword(fn(FromDword<Self>(self), nullptr, FromDword<Params>(static_cast<std::uint32_t>(args))...));
    }
}
template <class R, class Self, class... Params, class... Args>
auto Call(R(__fastcall* fn)(Self, void*, Params...), const void* self, Args... args) {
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
    void Push(std::uintptr_t destructor, const void* object) { PushIf(destructor, Address(object), nullptr); }
    void Push(std::uintptr_t destructor, framework::CCriticalSection* object) { PushIf(destructor, reinterpret_cast<std::uintptr_t>(object), nullptr); }
    // Destroyed only while (*flag & mask) is non-zero (checked when unwinding).
    void PushIf(std::uintptr_t destructor, std::uint32_t object, const volatile std::uint32_t* flag,
                std::uint32_t mask = 1) {
        entries_[count_] = Entry{destructor, object, flag, mask};
        count_ = count_ + 1;
    }
    void Pop() { count_ = count_ - 1; }
    // The newest object's destructor changes (a state change in place).
    void Retarget(std::uintptr_t destructor) { entries_[count_ - 1].destructor = destructor; }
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
                Call(entry.destructor, entry.object);
            }
        }
    }

private:
    struct Entry {
        std::uintptr_t destructor;
        std::uint32_t object;
        const volatile std::uint32_t* flag;
        std::uint32_t mask;
    };
    Entry entries_[32] = {};
    volatile int count_ = 0;
};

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
        Call(kStringFromText, &first, Address(text), Address(&allocator));
    } else {
        first.allocator = allocator;
        Call(kStringTidy, &first, 0);
        Call(kStringAssignChars, &first, Address(text), static_cast<std::uint32_t>(std::strlen(text)));
    }
    c.Push(kStringTidyFree, &first);
    Call(kStringSubstr, &second, Address(&first), 0, Npos(), Address(&allocator));
    c.Push(kStringTidyFree, &second);
    Call(kStringAssignSubstr, target, Address(&second), 0, Npos());
    c.Pop();
    Call(kStringTidy, &second, 1);
    c.Pop();
    Call(kStringTidy, &first, 1);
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
        Call(kStringFromChars, s, Address(text), 0xFFFFFFFFu);
        c.Push(kStringDestroy, s);
        return;
    case Make::TidyThenTemps:
        s->allocator = allocator;
        Call(kStringTidy, s, 0);
        break;
    case Make::DefaultThenTemps:
        Call(kStringDefault, s, Address(&allocator));
        break;
    }
    c.Push(kStringTidyFree, s);
    AssignThroughTemporaries(c, s, text, recipe.temp);
    c.Retarget(kStringDestroy);
}

struct AssertSite {
    const char* file;
    StringRecipe fileRecipe;
    const char* condition;
    StringRecipe conditionRecipe;
    std::uintptr_t thrower;
    std::int32_t line;
};

using ThrowFn = void(__fastcall*)(const String* condition, const String* file, std::int32_t line);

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
        reinterpret_cast<ThrowFn>(site.thrower)(&condition, &file, site.line);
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
// body: std::uint32_t __fastcall body(std::uint32_t self (ECX),
// std::uint8_t* frame (EDX), const std::uint32_t* args).
#define S3RE_FRAME_THUNK(name, body, below, argBytes)                                              __declspec(naked) void name() {                                                                    __asm push ebp __asm mov ebp, esp __asm lea edx, [ebp + 4 - (below)]                           __asm sub esp, (below) __asm lea eax, [ebp + 8] __asm push eax __asm call body                 __asm mov esp, ebp __asm pop ebp __asm ret argBytes                                        }

// A local of the original's frame at F + offset.
template <class T>
T* FrameAt(std::uint8_t* frame, std::size_t offset) {
    return reinterpret_cast<T*>(frame + offset);
}

// --- lobby messages (Lobby::CLMGeneric) ---------------------------------------------

inline S3RE_CODE_CONSTANT std::uintptr_t kMessageGetSize = S3RE_CODE(0x006021b0, Lobby_CLMGeneric_GetSize);  // CLMGeneric::GetSize()
inline S3RE_CODE_CONSTANT std::uintptr_t kMessageGetData = S3RE_CODE(0x00602580, Lobby_CLMGeneric_GetData);  // CLMGeneric::GetData() (its CMemoryBlock)
inline S3RE_CODE_CONSTANT std::uintptr_t kBlockCheckedAt = S3RE_CODE(0x00600f10, Lobby_MemoryBlock_CheckedAt);  // CMemoryBlock::CheckedAt(offset)

inline std::uint32_t MessageSize(s3re::game::framework::CLMGeneric* message) { return Call(kMessageGetSize, message); }
// The address of the message's byte at `offset` (GetData, then CheckedAt).
inline std::uint32_t MessageAt(s3re::game::framework::CLMGeneric* message, std::uint32_t offset) {
    return Call(kBlockCheckedAt, Call(kMessageGetData, message), offset);
}

}  // namespace s3re::game::lobby_frames
