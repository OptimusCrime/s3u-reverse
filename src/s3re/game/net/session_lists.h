#pragma once

// Access to the network menus' lists of connections, sessions and players
// (CMenuSharedData and the connection dialog), by index as the original's
// operator[] does: an index out of range gives the first or last entry.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/running_session.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstdint>

namespace s3re::watcom {
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall NetDialogsVector_FixIndex(VectorBase* self, void*, std::uint32_t index);
}  // namespace s3re::watcom

namespace s3re::game {

// net/menu_shared_data.cpp, net/net_small.cpp
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_IndexCheck(watcom::VectorBase* self, void*,
                                                                           std::int32_t index);
std::uint32_t __fastcall RunningSessionVector_Assign(std::uintptr_t self, void*, std::uint32_t other);
std::uint32_t __fastcall RunningSessionVector_Resize(std::uintptr_t self, void*, std::uint32_t n);

// The element block of a vector of objects.
template <typename T>
T* Elements(const watcom::VectorBase& list) {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(list.data));
}

inline framework::CConnectionShortcut& ShortcutAt(watcom::VectorBase& list, std::uint32_t index) {
    const std::uint32_t at =
        S3RE_CALL(0x004684c0, WCValOrderedVector_CConnectionShortcut_IndexCheck)(
            &list, nullptr, static_cast<std::int32_t>(index));
    return Elements<framework::CConnectionShortcut>(list)[at];
}

inline framework::CRunningSession& SessionAt(watcom::VectorBase& list, std::uint32_t index) {
    const std::uint32_t at = S3RE_CALL(0x00499700, watcom::NetDialogsVector_FixIndex)(&list, nullptr, index);
    return Elements<framework::CRunningSession>(list)[at];
}

inline framework::CPlayer* PlayerAt(watcom::VectorBase& list, std::uint32_t index) {
    const std::uint32_t at = reinterpret_cast<watcom::PtrVector*>(&list)->Index(static_cast<std::int32_t>(index));
    return Elements<framework::CPlayer*>(list)[at];
}

// The session list's operator=.
inline void AssignSessions(watcom::VectorBase* to, const watcom::VectorBase* from) {
    if (to != from) {
        S3RE_CALL(0x00463bc0, RunningSessionVector_Resize)(reinterpret_cast<std::uintptr_t>(to), nullptr, 0);
        S3RE_CALL(0x00463b80, RunningSessionVector_Assign)(
            reinterpret_cast<std::uintptr_t>(to), nullptr,
            static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(from)));
    }
}


}  // namespace s3re::game
