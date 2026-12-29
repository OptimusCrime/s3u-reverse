// The lobby manager's game update (Menus::priv::CLobbyManager,
// Dirk\LobbyManager.cpp; r18-part2). Thiscall; field map in
// lobby_manager_members.cpp and re/ui_classes.md.
//
//   0x00454db0 CLobbyManager::UpdateGameGroup (name, value, b, a, c) ret 0x14.
//              Called by CGameLaunchDialog::OnRemovePlayerCell 0x48c8b0 and
//              OnCloseSlotCell 0x48cfd0. EAX: no caller uses it.
//              - a local CLMGameDescription(name, a, b, c) (0x4504e0; the
//                arguments 1, 4, 3, 5 in that order);
//              - three empty local strings, each built from "" (0x7a7868)
//                through two temporaries (0x4021c0 / 0x407a50, then
//                0x4078a0 and assign 0x401d60; all empty, no allocations);
//              - a local CGroupInfo (0x5e2d20);
//              - client (+4)->UpdateGroup (0x5dd5d0)(game group +0x6e8, 0x50,
//                &text3, &text2, &text1, 0, value, &info,
//                GetMember4 (0x618250) of the description's data,
//                the data's Size (0x601270)) with the data from
//                CLMGeneric::GetData (0x602580; Size's first);
//              - the CGroupInfo's host name (+0x14) erased (0x407b10) and
//                freed, the three strings erased and freed in reverse order,
//                then ~CLMGeneric (0x602190) of the description.
//              Unwind states 0..0x11 (0x6384da).
//
// The local strings' allocator bytes come from uninitialized bytes of the
// original's frame ([esp+0fh]..[esp+13h]); they are freed before the function
// returns and the bytes are never read, so ours uses 0
// (docs/reimplementation_notes.md, allocator bytes (b)). UpdateGroup gets
// the strings' addresses; the test records their contents without the
// allocator byte.

#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// The functions called here.
namespace s3re::game {
s3re::game::framework::CLMGeneric* __fastcall CLMGameDescription_Construct(s3re::game::framework::CLMGeneric* self, void*, const s3re::msvc6::String* name, std::uint32_t a, std::uint32_t b, std::uint32_t c);  // 0x4504e0
}  // namespace s3re::game
namespace s3re::game::framework {
struct CLMGeneric;
}  // namespace s3re::game::framework
namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace gu {
constexpr std::uint32_t kGameUpdateKind = 0x50;  // UpdateGroup's second argument

S3RE_CODE_CONSTANT std::uintptr_t kDescriptionConstruct = S3RE_CODE(0x004504e0, CLMGameDescription_Construct);  // CLMGameDescription(name, a, b, c)
S3RE_CODE_CONSTANT std::uintptr_t kGroupInfoConstruct = S3RE_CODE(0x005e2d20, Lobby_CGroupInfo_Construct);    // Lobby::CGroupInfo::CGroupInfo
S3RE_CODE_CONSTANT std::uintptr_t kGetData = S3RE_CODE(0x00602580, Lobby_CLMGeneric_GetData);               // Lobby::CLMGeneric::GetData
S3RE_CODE_CONSTANT std::uintptr_t kBlockSize = S3RE_CODE(0x00601270, Lobby_MemoryBlock_Size);             // Lobby::CMemoryBlock::Size
S3RE_CODE_CONSTANT std::uintptr_t kGetMember4 = S3RE_CODE(0x00618250, Folded_GetMember4);            // Folded_GetMember4
S3RE_CODE_CONSTANT std::uintptr_t kUpdateGroup = S3RE_CODE(0x005dd5d0, LobbyClient_CLobbyClient_UpdateGroup);           // CLobbyClient::UpdateGroup (10 args)
S3RE_CODE_CONSTANT std::uintptr_t kGenericDestroy = S3RE_CODE(0x00602190, Lobby_CLMGeneric_Destroy);        // Lobby::CLMGeneric::~CLMGeneric
}  // namespace gu

}  // namespace

// Purpose: Sends the lobby server an update of the hosted game's group with
// a new game description (after a player was removed or a slot closed in
// the game launch dialog).
void __fastcall CLobbyManager_UpdateGameGroup(CLobbyManager* self, void*, const msvc6::String* name,
                                                       std::uint32_t value, std::uint32_t b, std::uint32_t a,
                                                       std::uint32_t c) {
    msvc6::ObjectBytes<framework::CLMGeneric> description;
    S3RE_CALL(gu::kDescriptionConstruct, CLMGameDescription_Construct)(description.get(), nullptr, name, a, b, c);
    // 0x454df9..0x455000: three empty texts (from "" through temporaries).
    msvc6::String texts[3];
    for (msvc6::String& text : texts) {
        text.allocator = 0;  // the original's are uninitialized frame bytes (see the header)
        msvc6::String_Tidy(&text, nullptr, 0);
    }
    lobby::GroupRecord info;
    const lobby::GroupRecord* const builtInfo = info.ConstructInfo();
    const std::uint32_t size =
        description->GetData()->Size();
    const void* const data = description->GetData()->GetData();
    self->client->UpdateGroup(self->game_group.get(), gu::kGameUpdateKind, &texts[2], &texts[1], &texts[0], 0, value,
                              builtInfo, data, size);
    // 0x455071..0x45512f: the info's host name, then the texts (last first).
    msvc6::String* const hostName = &info.address->host;
    msvc6::String_Erase(hostName, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(hostName, nullptr, 1);
    for (int k = 2; k >= 0; --k) {
        msvc6::String_Erase(&texts[k], nullptr, 0, g_stringNpos.get());
        msvc6::String_Tidy(&texts[k], nullptr, 1);
    }
    description->Destroy();
}

using UpdateGameGroupFn = std::uint32_t(__fastcall*)(CLobbyManager* self, void* edx, std::uint32_t name,
                                                     std::uint32_t value, std::uint32_t b, std::uint32_t a,
                                                     std::uint32_t c);

S3RE_HOOK(0x00454db0, CLobbyManager_UpdateGameGroup,decltype(&CLobbyManager_UpdateGameGroup), Original_CLobbyManager_UpdateGameGroup,
          CLobbyManager_UpdateGameGroup);

}  // namespace s3re::game::ui
