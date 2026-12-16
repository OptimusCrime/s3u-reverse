#pragma once

// Helpers for the reimplemented dialog constructors and handlers of
// Dirk\netdialogs.cpp (r20-part4): raw member access on the dialog object,
// thiscall calls of S3.EXE functions, the virtual-base element of a
// control, the inlined Watcom vector constructors and the exception
// unwinding of a constructor as its EH map (funcinfo) describes it.
//
// The dialogs are large objects only partly known; their fields are used
// by offset (named constants in each file), as in the other dialog
// constructors (briefing_dialog_construct.cpp and others).

#include "game/call.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void* __cdecl Crt_OperatorNew(std::uint32_t size);
}  // namespace s3re::msvc6

namespace s3re::game::ui::dialog {

inline std::uint32_t& Field(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::uint32_t*>(self + offset);  // raw-ok: the dialog's own fields
}
inline std::uint8_t& Byte(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::uint8_t*>(self + offset);  // raw-ok: the dialog's own fields
}
inline std::int32_t& Int(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::int32_t*>(self + offset);  // raw-ok: the dialog's own fields
}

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
    const auto* vtable = reinterpret_cast<const Fn*>(static_cast<std::uintptr_t>(Field(object, 0)));
    return vtable[slot](object, nullptr, Arg(args)...);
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

// The same for a typed control that may be null.
template <typename Control>
inline ui::CScreenElement* ElementOf(const Control* control) {
    return control == nullptr ? nullptr : control->Element();
}

// The element of an object whose vbptr is at `vbptrAt` (no null check).
inline std::uintptr_t ElementAt(std::uintptr_t vbptrAt) {
    return vbptrAt + static_cast<std::size_t>(Displacement(vbptrAt));
}

// Stores the most derived class's vtables (+0 and the group part +0x38),
// the element's vtable and the vtordisp in front of the element
// (displacement - vtordispBase), as every dialog constructor does after
// its members are built.
inline void StoreDialogVtables(std::uintptr_t self, std::uint32_t vtable, std::uint32_t groupVtable,
                               std::uint32_t elementVtable, std::int32_t vtordispBase) {
    Field(self, 0) = vtable;
    Field(self, 0x38) = groupVtable;
    Field(self, 4 + static_cast<std::size_t>(Displacement(self + 4))) = elementVtable;
    const std::int32_t displacement = Displacement(self + 4);
    Field(self, static_cast<std::size_t>(displacement)) = static_cast<std::uint32_t>(displacement - vtordispBase);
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
inline void ConstructVectorAt(std::uintptr_t vector, std::uint32_t capacity, std::uint32_t elementSize,
                              std::uint32_t grow, std::uint32_t bareVtable, std::uint32_t vtable) {
    Field(vector, 4) = 0;
    Field(vector, 0) = bareVtable;
    Field(vector, 0xc) = capacity;
    Field(vector, 0x10) = 0;
    const std::uint32_t block = CallCdecl(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew), capacity * elementSize);
    Field(vector, 8) = block;
    if (block == 0) {
        Field(vector, 0xc) = 0;
    }
    Field(vector, 0x14) = 0;
    Field(vector, 0x18) = grow;
    Field(vector, 0) = vtable;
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

}  // namespace s3re::game::ui::dialog
