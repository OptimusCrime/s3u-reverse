#pragma once

// What the hooked constructors of CScreenGroup and the classes with a
// CScreenGroup part need.

#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "msvc6/virtual_class.h"

#include <windows.h>

#include <cstdint>

namespace s3re::msvc6 {
S3RE_INSTANCE_VTABLE(kCScreenGroup, ::s3re::game::ui::CScreenGroup);
}  // namespace s3re::msvc6

namespace s3re::game {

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
        if (AbnormalTermination() && msvc6::VtableWord(group) != msvc6::InstanceVtable<ui::CScreenGroup>::Address()) {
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
