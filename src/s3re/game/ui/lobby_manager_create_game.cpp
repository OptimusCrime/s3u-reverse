// CLobbyManager::CreateChatGroup (Dirk\LobbyManager.cpp; r19-part3).
//
//   0x004542c0 CLobbyManager::CreateChatGroup       thiscall (const
//              std::string* name, const std::string* description, const
//              std::string* password) ret 0xc,
//              EAX unused: opens a chat group in the lobby.
//              - password != "" (compare_cstr 0x40a0e0): three empty
//                strings A, B, C (each string(alloc) 0x407880, then =
//                string(string(""), 0, npos)), an entry (CGroupEntry
//                0x5e3aa0) and a group CGroup_full 0x5da8a0 (5, 0, &C, &B,
//                0, entry, 0, 0); SwitchGroup 0x452120 (&group, this+0x258,
//                &A); the group (~CGroup 0x5dac50), the entry's string +0x14
//                (0x401b60) and C, B, A (erase(0, npos), _Tidy(1))
//                destroyed. title = "(" + the user name (+0x10) + ") " +
//                name (0x408e50, 0x401c70, 0x4077f0, assign; the three
//                temporaries destroyed newest first); flags 0x301073.
//              - otherwise: title = *name; flags 0x300073.
//              this->client (+4)->CreateGameGroup 0x5dd570 (this+0x258,
//              settings, &title, flags, password, -1, the null GUID
//              0x65c0b8, 0, 0, 0, 0, 0, 0, 0); then ChangeState 0x4520e0
//              (3, a new CGroup() 0x5da750, string("", -1) 0x401a10); the
//              group, that string and the title destroyed.
//              Caller: the lobby's create-game dialog 0x44324c.
// The original's SEH frame only unwinds the locals when a callee throws;
// none of the callees here throws in the lobby (no unwinding mirrored).

#include "game/net/lobby_message_classes.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/framework/framework_layout.h"
#include "game/framework/memory_block_methods.h"
#include "game/framework/running_session.h"
#include "game/net/lobby_client_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/lobby_manager_layout.h"
#include "registration.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
using namespace ui;

namespace {

namespace callee {
}  // namespace callee

constexpr std::uint32_t kNewGroupKind = 5;        // CGroup_full's first argument
constexpr std::uint32_t kFlagsOpen = 0x300073;    // CreateGameGroup's flags without a password  // raw-ok: flag bits, not an offset
constexpr std::uint32_t kFlagsPassword = 0x301073;  // with a password  // raw-ok: flag bits
constexpr std::uint32_t kStateGame = 3;           // the state ChangeState enters
constexpr std::uint32_t kAllChars = 0xffffffffu;

using Dword = std::uint32_t;

// string s(alloc); s = string(string(""), 0, npos) (0x454327..0x4543b8).
void BuildEmpty(msvc6::String* s) {
    s->Default();
    const char* empty = texts::kEmpty.c_str();
    if (empty != nullptr) {
        *s = empty;
    }
}

void EraseAndTidy(msvc6::String* s) {
    s->Erase(0, g_stringNpos.get());
    s->Tidy(1);
}

// Leaves the current group for an empty one and builds the title of a
// password game, "(user) description" (0x454327..0x45468e).
void PreparePasswordGame(CLobbyManager* self, const msvc6::String* description, msvc6::String* title) {
    msvc6::String a;
    BuildEmpty(&a);
    msvc6::String b;
    BuildEmpty(&b);
    msvc6::String c;
    BuildEmpty(&c);
    lobby::GroupRecord entry;
    lobby::Group group;
    const lobby::GroupRecord* const builtEntry = entry.ConstructEntry();
    ::new (&group) lobby::Group(kNewGroupKind, 0, &c, &b, 0, builtEntry, nullptr, 0);
    self->SwitchGroup(&group, &self->group258, &a);
    entry.address.host.Destroy();

    msvc6::String withUser;
    msvc6::String_ConcatCharsLeft(&withUser, texts::kOpenParenthesisOnly.c_str(),
                                  &self->player_name);
    msvc6::String closed;
    msvc6::String_ConcatChars(&closed, &withUser, texts::kCloseParenthesisSpace.c_str());
    msvc6::String full;
    msvc6::String_ConcatString(&full, &closed, description);
    *title = full;
}

}  // namespace

// Purpose: Creates a chat group in the lobby's current channel: asks the
// lobby server to create it (one with a password gets the description
// "(user) description"), then switches the lobby screen to the chat state.
void CLobbyManager::CreateChatGroup(const msvc6::String* name,
                                    const msvc6::String* description, const msvc6::String* password) {
    msvc6::String title;
    Dword flags = kFlagsOpen;
    const bool hasPassword = password->CompareText(texts::kEmpty.c_str()) != 0;
    if (hasPassword) {
        PreparePasswordGame(this, description, &title);
        flags = kFlagsPassword;
    } else {
        title = *description;
    }
    client->CreateGameGroup(&group258, name, &title, flags, password, kAllChars,
                            &g_guidNull.get(), 0, 0, 0, 0, 0, 0, 0);
    msvc6::String empty(texts::kEmpty.c_str());
    lobby::Group group;
    const game::lobby::Group* const made = group.ConstructDefault();
    ChangeState(kStateGame, made, &empty);
}

S3RE_METHOD(0x004542c0, CLobbyManager::CreateChatGroup);

}  // namespace s3re::game

// ---- CLobbyManager::HostGame 0x454780 (r19-part3)
//
//   0x00454780 CLobbyManager::HostGame         thiscall (a1..a9) ret 0x24, EAX
//              unused: opens the game group of a game the player hosts. A
//              CLMGameDescription 0x4504e0 (a4, a7, a6, a8 != 0) and a group
//              G (CGroup() 0x5da750); state 3: G = the chat group +0x490
//              (CGroup::operator= 0x5db590); state 4: SetOptionMask 0x457030
//              (a1), G = the first group of the vector +0x6c8 (index check
//              0x44d600 (0)); otherwise ASSERT "Invalid Zone" line 740
//              (ThrowAssertmentFailed 0x6119b0; the unwinding destroys G and
//              the description). Two empty strings S_a, S_b (_Tidy(0), then
//              = string(string(""), 0, npos)); client->CreateGameGroup 0x5dd570
//              (&G, a2, &S_b, 0x840401, &S_a, a5, a3, a8, the two build values
//              0x7a8000 / 0x7a8004, the version 0x6970f0, a9 != 0, the
//              description's data (GetData 0x602580 -> GetMember4 0x618250)
//              and size (GetData -> CMemoryBlock::Size 0x601270; read first));
//              S_b, S_a erased and released. The game list +0x804: bare
//              resize 0x44d4e0 (0), length 0 (its find through slot 3 is dead
//              code: the length was just set to 0), insertAt 0x4591f0 (0, &G).
//              An empty string S_c (_Tidy(0), assign("", 0) 0x4021c0, then
//              = string(that, 0, npos)); ChangeState 0x4520e0 (5, a new
//              CGroup(), &S_c); that group and S_c destroyed; +0x821 = 0,
//              +0x820 = 1; G (~CGroup) and the description (~CLMGeneric
//              0x602190) destroyed. Caller: CNetThread 0x461872.

namespace s3re::game {
// Our replacements called here.
// game/net/lobby_game_description.cpp
}  // namespace s3re::game

namespace s3re::game {
using namespace ui;

namespace {

namespace hostcallee {
}  // namespace hostcallee

constexpr std::uint32_t kStateZoneChat = 3;
constexpr std::uint32_t kStateZoneList = 4;
constexpr std::uint32_t kStateHosting = 5;
constexpr std::int32_t kInvalidZoneLine = 740;
constexpr std::uint32_t kHostFlags = 0x840401;  // raw-ok: flag bits, not an offset

}  // namespace

// Purpose: Opens the lobby game group of a game the player hosts (with the
// game's description as its data) from a zone's chat or game list, and
// switches the lobby screen to the hosting state.
void CLobbyManager::HostGame(std::uint32_t optionMask,
                             const msvc6::String* name, const framework::Guid* guid,
                             const msvc6::String* map, std::uint32_t humans, std::uint32_t computers,
                             std::uint32_t teams, std::uint32_t mode, std::uint32_t amazons) {
    lobby::CLMGameDescription description(map, teams, computers, mode != 0 ? 1u : 0u);
    lobby::Group parent;
    switch (state) {
    case kStateZoneChat:
        parent = chat_group;
        break;
    case kStateZoneList:
        SetOptionMask(optionMask);
        parent = zone_groups[zone_groups.FixIndex(0)];
        break;
    default:
        Win32_ThrowAssertmentFailed(
            texts::kInvalidZoneCapital.c_str(), texts::kLobbyManagerFile.c_str(), kInvalidZoneLine);
        break;
    }
    const Dword hostFlag = static_cast<std::uint8_t>(amazons) != 0 ? 1u : 0u;
    const msvc6::String noDescription;
    const msvc6::String noPassword;
    framework::CMemoryBlock* const data = description.GetData();
    client->CreateGameGroup(&parent, name, &noDescription, kHostFlags, &noPassword, humans, guid, mode,
                            g_buildInfo.get()[0], g_buildInfo.get()[1],
                            static_cast<Dword>(g_versionNumber.get()), hostFlag, data->GetData(), data->Size());
    // The game list: only the group.
    game_groups.BareResize(0);
    game_groups.length = 0;
    game_groups.InsertAt(0, &parent);
    const lobby::Group newGroup;
    ChangeState(kStateHosting, &newGroup, &noPassword);
    game_flag821 = 0;
    game_flag820 = 1;
}

S3RE_METHOD(0x00454780, CLobbyManager::HostGame);

}  // namespace s3re::game
