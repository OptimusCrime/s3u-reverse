#pragma once

// What the hand-written constructors and destructors of the buttons share
// (button.cpp, image_button.cpp, ...), as long as those classes have none of
// their own (CControl's and CScreenGroup's are C++ ones already). A
// constructor gets the object's start and a "most derived" flag (only the
// most derived class builds the virtual base and sets the vbtable pointer);
// destructors and virtual members get the CScreenElement part (ElementPlace).
// At the end: what the hooked constructors of the groups need.

#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "msvc6/virtual_class.h"

#include <windows.h>

#include <cstdint>

namespace s3re::game {

// Stores a class's vtables: its own at the object's start, the element's in
// the virtual base, and the displacement correction just before the base
// (how far the base lies from its place in a plain object of this class).
template <typename Object>
void StoreVtables(Object* object, std::uint32_t own, std::uint32_t element) {
    msvc6::StoreVtableWord(object, own);
    msvc6::StoreVtableWord(object->Element(), element);
    reinterpret_cast<std::int32_t*>(object->Element())[-1] =
        ui::VtordispOf(object);
}

// The virtual base of a most derived object, which its constructor builds
// first: the vbtable pointer and the place of the element.
template <typename Object>
ui::CScreenElement* PlaceElement(Object* object, std::uint32_t vbtable) {
    ui::StoreVbptr(object, vbtable);
    return &ui::CompleteElement(*object);
}

// The virtual base destroyed while unwinding, when this constructor built it
// (the original's EH state 0 tests the "built" flag).
template <typename Object>
void DestroyBuiltElement(Object* object, std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        ui::CompleteElement(*object).Destroy();
    }
}

// CScreenGroup's constructor stores its vtables only after it allocated the
// children vector; a C++ constructor does first. When the allocation throws,
// these words get back what they held before, as in the original's memory
// (injected-build machinery like msvc6::ConstructKeepingVtableWordOnThrow):
// the group part's own vtable, and of a group or screen also the
// displacement correction and, when another constructor built the element
// (mostDerived 0), the element's vtable.
enum class KeptWords { kGroupVtable, kAll };

template <typename Object, typename Construct>
Object* ConstructKeepingGroupWords([[maybe_unused]] Object* object, [[maybe_unused]] std::uint32_t mostDerived,
                                   [[maybe_unused]] KeptWords kept, Construct construct) {
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    return construct();
#else
    auto* const group = static_cast<ui::CScreenGroup*>(object);
    ui::CScreenElement* const element = mostDerived != 0 ? &ui::CompleteElement(*object) : object->Element();
    std::int32_t* const vtordisp = reinterpret_cast<std::int32_t*>(element) - 1;
    const std::uint32_t groupWord = msvc6::VtableWord(group);
    const std::uint32_t elementWord = msvc6::VtableWord(element);
    const std::int32_t vtordispWord = *vtordisp;
    Object* built = nullptr;  // (a `return` inside __try would count as abnormal)
    __try {
        built = construct();
    } __finally {
        if (AbnormalTermination() && msvc6::VtableWord(group) != vtables::kCScreenGroup) {
            msvc6::StoreVtableWord(group, groupWord);
            if (kept == KeptWords::kAll) {
                *vtordisp = vtordispWord;
                if (mostDerived == 0) {
                    msvc6::StoreVtableWord(element, elementWord);
                }
            }
        }
    }
    return built;
#endif
}

}  // namespace s3re::game
