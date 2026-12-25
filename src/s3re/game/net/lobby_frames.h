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

#include "common/word_size.h"
#include "game/call.h"
#include "game/class_types.h"
#include "game/framework/memory_block_methods.h"
#include "game/net/lobby_generic_message_methods.h"
#include "msvc6/string.h"
#include "game/net/message_bytes.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <new>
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

#if S3RE_WITH_TESTS
// Addresses as numbers, for the tests' scenes.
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
#endif  // S3RE_WITH_TESTS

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
    // Destroyed only while (*flag & mask) is non-zero (checked when unwinding).
    template <class R, class T>
    void PushIf(R(__fastcall* destructor)(T*, void*), std::type_identity_t<T>* object,
                const volatile std::uint32_t* flag, std::uint32_t mask = 1) {
        entries_[count_].Set(destructor, object, flag, mask);
        count_ = count_ + 1;
    }
    void Pop() { count_ = count_ - 1; }
    // The newest object's destructor changes (a state change in place).
    template <class R, class T>
    void Retarget(R(__fastcall* destructor)(T*, void*)) {
        Entry& entry = entries_[count_ - 1];
        entry.Set(destructor, static_cast<T*>(entry.object), entry.flag, entry.mask);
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
                entry.Destroy();
            }
        }
    }

private:
    // Destroys an object of the class the destructor takes (EAX ignored).
    struct Destroyer {
        virtual void Destroy(void* object) const = 0;
    };
    template <class R, class T>
    struct DestroyerOf final : Destroyer {
        using Destructor = R(__fastcall*)(T*, void*);
        explicit DestroyerOf(Destructor function) : destructor(function) {}
        void Destroy(void* object) const override { destructor(static_cast<T*>(object), nullptr); }
        Destructor destructor;
    };

    struct Entry {
        template <class R, class T>
        void Set(R(__fastcall* destructor)(T*, void*), T* destroyed, const volatile std::uint32_t* when,
                 std::uint32_t bits) {
            static_assert(sizeof(DestroyerOf<R, T>) <= sizeof(storage) && std::is_trivially_destructible_v<DestroyerOf<R, T>>);
            destroyer = ::new (static_cast<void*>(storage)) DestroyerOf<R, T>(destructor);
            object = destroyed;
            flag = when;
            mask = bits;
        }
        void Destroy() const { destroyer->Destroy(object); }

        alignas(void*) unsigned char storage[2 * sizeof(void*)];  // the Destroyer: its vtable and the function
        const Destroyer* destroyer;                               // in `storage`
        void* object;
        const volatile std::uint32_t* flag;
        std::uint32_t mask;
    };
    Entry entries_[32] = {};
    volatile int count_ = 0;
};

// The EH maps' destructor of a CLMGeneric: the thunk 0x434680 (jmp to
// ~CLMGeneric 0x602190; msvc6/thunks_adjustor.cpp registers that as its
// type).
inline auto MessageUnwind() { return S3RE_CALL(0x00434680, Lobby_CLMGeneric_Destroy); }

// Runs `body`; a game C++ exception leaving it first unwinds `cleanups`.
template <class Body>
void Guarded(Cleanups& cleanups, Body&& body) {
    S3RE_TRY {
        body();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            cleanups.Unwind();
        }
    } S3RE_END;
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
// a pointer to a packed struct of the frame (EDX), const NameArgs* args), NameArgs a struct of the
// stack arguments in their order (argBytes of them).
//
// In 64 bits there is no original frame to mirror: the replacement is an
// ordinary function that gives the body a frame of zeros (RunInFrame), so
// every byte the original reads without having written it is 0.
#if S3RE_64BIT()
template <std::size_t kFrameBytes = 0, class R, class Self, class Frame, class Args>
R RunInFrame(R(__fastcall* body)(Self*, Frame*, const Args*), Self* self, std::type_identity_t<Args> args) {
    static_assert(sizeof(Frame) > 1 || kFrameBytes > 1, "a frame of bytes: say how many");
    if constexpr (kFrameBytes != 0) {
        alignas(16) std::uint8_t bytes[kFrameBytes] = {};
        return body(self, bytes, &args);
    } else {
        alignas(16) msvc6::ObjectBytes<Frame> frame{};
        return body(self, frame.get(), &args);
    }
}
#else
#define S3RE_FRAME_THUNK(body, below, argBytes)                                                    \
    {                                                                                              \
        __asm push ebp __asm mov ebp, esp __asm lea edx, [ebp + 4 - (below)]                       \
        __asm sub esp, (below) __asm lea eax, [ebp + 8] __asm push eax __asm call body             \
        __asm mov esp, ebp __asm pop ebp __asm ret argBytes                                        \
    }
#endif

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
    return MessageAs<char>(MessageAt(message, offset));
}
// The dword there (unaligned).
inline std::uint32_t MessageDword(framework::CLMGeneric* message, std::uint32_t offset) {
    std::uint32_t value;
    std::memcpy(&value, MessageAt(message, offset), sizeof(value));
    return value;
}

}  // namespace s3re::game::lobby_frames
