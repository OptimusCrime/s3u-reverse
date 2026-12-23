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

// The destructors pushed on the unwind stack here.
namespace s3re::game {
void __fastcall DestroyStringMember14_450ae0(s3re::game::lobby::GroupRecord* self, void*);  // 0x450ae0
}  // namespace s3re::game
namespace s3re::game::lobby {
struct GroupRecord;
}  // namespace s3re::game::lobby

namespace s3re::game::lobby_handlers {

struct GroupSearch {
    StringRecipe first;
    StringRecipe second;
    std::uint32_t mode;    // slot 3's mode (0: contains, 1: find the index)
    bool inlineEntryHost;  // the entry's host string destroyed by erase + _Tidy(true)
};

// The search (see above); returns whether the group is there.
template <class Found>
bool SearchGroup(Cleanups& c, LobbySession* session, s3re::game::framework::CLMGeneric* message, ReadMessageDwordFn readId,
                 const GroupSearch& how, Found&& found) {
    String first{};
    String second{};
    lobby::GroupRecord entry{};
    msvc6::ObjectBytes<lobby::Group> group{};
    const char* const empty = texts::kEmpty.c_str();
    BuildString(c, &first, empty, how.first);
    BuildString(c, &second, empty, how.second);
    const lobby::GroupRecord* const entryAddress = entry.ConstructEntry();
    c.Push(S3RE_CALL(kEntryDestroy, DestroyStringMember14_450ae0), &entry);
    const std::uint32_t id = readId(message, nullptr);
    group->ConstructFull(id, 0, &second, &first, 0, entryAddress, 0, 0);
    c.Push(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), group.get());
    VectorBase* const groups = GroupsOf(session);
    std::uint32_t index = 0;
    bool hit = false;
    if (groups->length != 0) {
        hit = groups->Find(group.get(), how.mode, &index) != 0;
    }
    found(hit, index);
    c.Pop();
    group->Destroy();
    c.Pop();
    String& host = entry.address->host;
    if (how.inlineEntryHost) {
        c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &host);
        host.Erase(0, Npos());
        c.Pop();
        host.Tidy(1);
    } else {
        host.Destroy();
    }
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    second.Erase(0, Npos());
    c.Pop();
    second.Tidy(1);
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    first.Erase(0, Npos());
    c.Pop();
    first.Tidy(1);
    return hit;
}

}  // namespace s3re::game::lobby_handlers
