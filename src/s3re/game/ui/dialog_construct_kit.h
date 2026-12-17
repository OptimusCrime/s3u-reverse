#pragma once

// Helpers for the reimplemented dialog constructors and handlers of
// Dirk\netdialogs.cpp: thiscall calls of S3.EXE functions, the
// virtual-base element of a control that may be null, the inlined Watcom
// vector constructors and the exception unwinding of a constructor as its
// EH map (funcinfo) describes it. The access by offset is for the tests'
// scenes only.

#include "game/call.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"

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

// A stdcall function (no `this`).
template <typename F, typename... A>
inline std::uint32_t CallStd(F fn, A... args) {
    using Fn = std::uint32_t(__stdcall*)(decltype(Arg(args))...);
    return reinterpret_cast<Fn>(fn)(Arg(args)...);
}

// A cdecl function.
template <typename F, typename... A>
inline std::uint32_t CallCdecl(F fn, A... args) {
    using Fn = std::uint32_t(__cdecl*)(decltype(Arg(args))...);
    return reinterpret_cast<Fn>(fn)(Arg(args)...);
}

// Virtual slot `slot` (index, not byte offset) of the object at `object`.
template <typename... A>
inline std::uint32_t CallVirtual(std::uintptr_t object, int slot, A... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, decltype(Arg(args))...);
    const auto* vtable = *reinterpret_cast<const Fn* const*>(object);
    return vtable[slot](object, nullptr, Arg(args)...);
}

// The element of a control that may be null.
template <typename Control>
inline ui::CScreenElement* ElementOf(const Control* control) {
    return control == nullptr ? nullptr : control->Element();
}

// The game's operator new 0x61efb9 / operator delete 0x61e4ef.
S3RE_CODE_CONSTANT std::uintptr_t kOperatorNew = S3RE_CODE(0x0061efb9, Crt_OperatorNew);
S3RE_CODE_CONSTANT std::uintptr_t kOperatorDelete = S3RE_CODE(0x0061e4ef, Crt_OperatorDelete);

// An inlined Watcom vector constructor (WCBareVectorBase<T>(capacity) then
// the derived class's length 0 / grow / vtable): +4 = 0, the bare vtable,
// capacity, filled 0, a block of capacity * elementSize from operator new
// (capacity 0 when it fails), length 0, grow, the class's vtable.
// `inProgress` is called before the allocation (the EH state of a vector
// under construction).
inline void ConstructVectorAt(watcom::VectorBase& vector, std::uint32_t capacity, std::uint32_t elementSize,
                              std::uint32_t grow, std::uint32_t bareVtable, std::uint32_t vtable) {
    vector.unk04 = 0;
    vector.vtable = bareVtable;
    vector.capacity = capacity;
    vector.filled = 0;
    vector.data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(capacity * elementSize)));
    if (vector.data == 0) {
        vector.capacity = 0;
    }
    vector.length = 0;
    vector.grow = grow;
    vector.vtable = vtable;
}

// One entry of a constructor's unwind map (funcinfo): from this state the
// unwinding goes to `toState` after calling `destroy` (thiscall, no
// arguments) on self + offset; `ifBase` entries run only when the virtual
// base was built (the most derived constructor's flag).
struct UnwindEntry {
    int toState;
    std::uintptr_t destroy;
    std::size_t offset;
    bool ifBase;
};

// Runs the unwind actions from `state` down to -1, as __CxxFrameHandler
// does for an exception thrown in that state.
template <std::size_t N>
inline void Unwind(std::uintptr_t self, int state, bool builtBase, const UnwindEntry (&map)[N]) {
    while (state >= 0 && static_cast<std::size_t>(state) < N) {
        const UnwindEntry& entry = map[state];
        if (entry.destroy != 0 && (!entry.ifBase || builtBase)) {
            CallThis(entry.destroy, self + entry.offset);
        }
        state = entry.toState;
    }
}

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
