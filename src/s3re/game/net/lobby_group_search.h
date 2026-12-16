#pragma once

// The inlined group search of the CLobbySession handlers in its variants
// (r21-part3; the common form is lobby_session_handlers.h's FindGroup):
// two strings (`first`, `second`), each made by its recipe and assigned ""
// through two temporaries, a local Lobby::CGroupEntry (0x5e3aa0), a local
// CGroup (CGroup_full 0x5da8a0 (id, 0, &second, &first, 0, &entry, 0, 0);
// the id read after the entry is made); with groups, the vector's slot 3
// (&group, mode, &index) says whether the group is there (non-zero) and
// gives its index. `found(hit, index)` runs while the local CGroup still
// lives (some handlers copy the group there). Then the CGroup destroyed
// (0x5dac50), the entry's address host string (+0x14) destroyed (by
// ~string, or inline: erase + _Tidy(true), per handler), then both strings
// (erase + _Tidy(true)). Unwinding by stage (the entry by ~CGroupEntry
// 0x450ae0).

#include "game/net/lobby_session_handlers.h"

#include <cstdint>

namespace s3re::game::lobby_handlers {

struct GroupSearch {
    StringRecipe first;
    StringRecipe second;
    std::uint32_t mode;    // slot 3's mode (0: contains, 1: find the index)
    bool inlineEntryHost;  // the entry's host string destroyed by erase + _Tidy(true)
};

// The search (see above); returns whether the group is there.
template <class Found>
bool SearchGroup(Cleanups& c, LobbySession* session, s3re::game::framework::CLMGeneric* message, std::uintptr_t readId,
                 const GroupSearch& how, Found&& found) {
    String first{};
    String second{};
    std::uint8_t entry[0x48] = {};
    std::uint8_t group[kGroupBytes] = {};
    const char* const empty = texts::kEmpty.c_str();
    BuildString(c, &first, empty, how.first);
    BuildString(c, &second, empty, how.second);
    const std::uint32_t entryAddress = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(S3RE_CALL(kEntryConstruct, Lobby_CGroupEntry_Construct)(entry, nullptr)));
    c.Push(kEntryDestroy, entry);
    const std::uint32_t id = Call(readId, message);
    Call(kGroupConstruct, group, id, 0, Address(&second), Address(&first), 0, entryAddress, 0, 0);
    c.Push(kGroupDestroy, group);
    VectorBase* const groups = GroupsOf(session);
    std::uint32_t index = 0;
    bool hit = false;
    if (groups->length != 0) {
        const auto* const vtable = static_cast<const std::uintptr_t*>(Pointer(groups->vtable));
        hit = reinterpret_cast<FindFn>(vtable[kFindSlot])(groups, nullptr, group, how.mode, &index) != 0;
    }
    found(hit, index);
    c.Pop();
    Call(kGroupDestroy, group);
    c.Pop();
    std::uint8_t* const host = entry + kEntryHostOffset;
    if (how.inlineEntryHost) {
        c.Push(kStringTidyFree, host);
        Call(kStringErase, host, 0, Npos());
        c.Pop();
        Call(kStringTidy, host, 1);
    } else {
        Call(kStringDestroy, host);
    }
    c.Retarget(kStringTidyFree);
    Call(kStringErase, &second, 0, Npos());
    c.Pop();
    Call(kStringTidy, &second, 1);
    c.Retarget(kStringTidyFree);
    Call(kStringErase, &first, 0, Npos());
    c.Pop();
    Call(kStringTidy, &first, 1);
    return hit;
}

}  // namespace s3re::game::lobby_handlers
