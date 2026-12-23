#pragma once

// For the in-process tests that replace ~WCIsvListBase (0x60b5a0) by a stub.

#include "game/vtables.h"
#include "msvc6/virtual_class.h"
#include "watcom/isv_slist.h"

#include <cstdint>

#if S3RE_WITH_TESTS

namespace s3re::watcom {

// What the real ~WCIsvListBase leaves in the object: WCExcept's vtable (a
// C++ destructor of ours stores it after the call as well). The vtable the
// caller had left there, which that store hides, is mixed into +4, so that a
// comparison of the object still sees it.
inline void LeaveDestroyedListBase(std::uintptr_t list) {
    auto* const object = reinterpret_cast<IsvSList*>(list);
    object->exceptions ^= static_cast<std::int32_t>(msvc6::VtableWord(object));
    msvc6::StoreVtableWord(object, game::vtables::kWCExcept);
}

// The same for test::CalleeStubs' effects (the object as they get it: its
// offset from the world).
inline void LeaveDestroyedListBase(void* world, std::uint32_t self) {
    LeaveDestroyedListBase(reinterpret_cast<std::uintptr_t>(world) + self);
}

}  // namespace s3re::watcom

#endif  // S3RE_WITH_TESTS
