#pragma once

// Helpers for the reimplemented dialog constructors and handlers of
// Dirk\netdialogs.cpp: the virtual-base element of a control that may be
// null and what the unwinding of a handler does with its strings. The calls
// by address and the access by offset are for the tests' scenes only.

#include "game/call.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void* __cdecl Crt_OperatorNew(std::uint32_t size);
}  // namespace s3re::msvc6

namespace s3re::game::ui::dialog {

template <typename T>
inline std::uint32_t Arg(T value) {
    if constexpr (std::is_pointer_v<T>) {
        return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(value));
    } else {
        return static_cast<std::uint32_t>(value);
    }
}

// A thiscall function of S3.EXE with dword arguments (written as __fastcall
// with a dummy EDX).
template <typename S, typename F, typename... A>
inline std::uint32_t CallThis(F fn, S self, A... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, decltype(Arg(args))...);
    return reinterpret_cast<Fn>(fn)(Arg(self), nullptr, Arg(args)...);
}

// A cdecl function. Still used by the map and savegame lists for _findfirst
// and _findnext, whose record type host_crt_files.cpp keeps to itself.
template <typename F, typename... A>
inline std::uint32_t CallCdecl(F fn, A... args) {
    using Fn = std::uint32_t(__cdecl*)(decltype(Arg(args))...);
    return reinterpret_cast<Fn>(fn)(Arg(args)...);
}

// What an exception does with a local string, by the state the function was
// in (its EH map): ~string 0x401b60 while the string is in use, _Tidy(true)
// 0x401d20 once its destructor's inlined erase has begun.
enum class StringUndo : std::uint8_t { kDestroy, kTidyFree };

inline void Undo(msvc6::String& string, StringUndo how) {
    if (how == StringUndo::kDestroy) {
        string.Destroy();
    } else {
        string.TidyFree();
    }
}

// The element of a control that may be null.
template <typename Control>
inline ui::CScreenElement* ElementOf(const Control* control) {
    return control == nullptr ? nullptr : control->Element();
}

// The game's operator new 0x61efb9 / operator delete 0x61e4ef.
S3RE_CODE_CONSTANT std::uintptr_t kOperatorNew = S3RE_CODE(0x0061efb9, Crt_OperatorNew);
S3RE_CODE_CONSTANT std::uintptr_t kOperatorDelete = S3RE_CODE(0x0061e4ef, Crt_OperatorDelete);

#if S3RE_WITH_TESTS
// Access by offset, for the test scenes.
inline std::uint32_t& Field(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::uint32_t*>(self + offset);  // raw-ok: the dialog's own fields
}
inline std::uint8_t& Byte(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::uint8_t*>(self + offset);  // raw-ok: the dialog's own fields
}
inline std::int32_t& Int(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::int32_t*>(self + offset);  // raw-ok: the dialog's own fields
}

// The vbtable entry [1] (the displacement of the virtual base) of the vbptr
// at `vbptrAt`.
inline std::int32_t Displacement(std::uintptr_t vbptrAt) {
    return reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(Field(vbptrAt, 0)))[1];
}

// The CScreenElement virtual base of a control at self + offset whose
// vbptr is at its +4 (0 for a null control, which the original checks for
// although it can't happen).
inline std::uintptr_t ElementOf(std::uintptr_t self, std::size_t offset) {
    const std::uintptr_t control = self + offset;
    if (control == 0) {
        return 0;
    }
    return control + 4 + static_cast<std::size_t>(Displacement(control + 4));
}

// The element of an object whose vbptr is at `vbptrAt` (no null check).
inline CScreenElement* ElementAt(std::uintptr_t vbptrAt) {
    return reinterpret_cast<game::ui::CScreenElement*>(vbptrAt + static_cast<std::size_t>(Displacement(vbptrAt)));
}
#endif

}  // namespace s3re::game::ui::dialog
