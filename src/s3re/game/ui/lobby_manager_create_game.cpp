// CLobbyManager::CreateChatGroup (Dirk\LobbyManager.cpp; r19-part3).
//
//   0x004542c0 CLobbyManager::CreateChatGroup       thiscall (const
//              std::string* name, const std::string* description, const
//              std::string* password) ret 0xc,
//              EAX unused: opens a chat group in the lobby. A local title
//              string (_Tidy(0); allocator byte an uninitialized frame
//              byte).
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
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace callee {
S3RE_CODE_CONSTANT std::uintptr_t kGroupDefault = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);     // LobbyClient::CGroup::CGroup
S3RE_CODE_CONSTANT std::uintptr_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);     // LobbyClient::CGroup::~CGroup
constexpr std::uint32_t kSwitchGroup = 0x00452120;      // CLobbyManager::SwitchGroup
S3RE_CODE_CONSTANT std::uintptr_t kChangeState = S3RE_CODE(0x004520e0, CLobbyManager_ChangeState);      // CLobbyManager::ChangeState
S3RE_CODE_CONSTANT std::uintptr_t kCreateGameGroup = S3RE_CODE(0x005dd570, LobbyClient_CLobbyClient_CreateGameGroup);  // CLobbyClient::CreateGameGroup
}  // namespace callee

constexpr std::uint32_t kGroupBytes = 0x11c;      // sizeof(LobbyClient::CGroup)
constexpr std::uint32_t kNewGroupKind = 5;        // CGroup_full's first argument
constexpr std::uint32_t kFlagsOpen = 0x300073;    // CreateGameGroup's flags without a password  // raw-ok: flag bits, not an offset
constexpr std::uint32_t kFlagsPassword = 0x301073;  // with a password  // raw-ok: flag bits
constexpr std::uint32_t kStateGame = 3;           // the state ChangeState enters
constexpr std::uint32_t kAllChars = 0xffffffffu;

using Dword = std::uint32_t;

// string s(alloc); s = string(string(""), 0, npos) (0x454327..0x4543b8).
void BuildEmpty(msvc6::String* s) {
    const std::uint8_t allocator = 0;  // an uninitialized frame byte in the original
    msvc6::String_Default(s, nullptr, &allocator);
    const char* empty = texts::kEmpty.c_str();
    if (empty != nullptr) {
        msvc6::String whole;
        msvc6::String_FromText(&whole, nullptr, empty, &allocator);
        msvc6::String part;
        msvc6::String_FromSubstr(&part, nullptr, &whole, 0, kAllChars, &allocator);
        msvc6::String_AssignSubstr(s, nullptr, &part, 0, g_stringNpos.get());
        msvc6::String_Tidy(&part, nullptr, 1);
        msvc6::String_Tidy(&whole, nullptr, 1);
    }
}

void EraseAndTidy(msvc6::String* s) {
    msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(s, nullptr, 1);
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
    msvc6::ObjectBytes<lobby::Group> group;
    const lobby::GroupRecord* const builtEntry = entry.ConstructEntry();
    group->ConstructFull(kNewGroupKind, 0, &c, &b, 0, builtEntry, 0, 0);
    self->SwitchGroup(group.get(), self->group258.get(), &a);
    group->Destroy();
    msvc6::String_Destroy(&entry.address->host, nullptr);
    EraseAndTidy(&c);
    EraseAndTidy(&b);
    EraseAndTidy(&a);

    msvc6::String withUser;
    msvc6::String_ConcatCharsLeft(&withUser, texts::kOpenParenthesisOnly.c_str(),
                                  &self->player_name);
    msvc6::String closed;
    msvc6::String_ConcatChars(&closed, &withUser, texts::kCloseParenthesisSpace.c_str());
    msvc6::String full;
    msvc6::String_ConcatString(&full, &closed, description);
    msvc6::String_AssignSubstr(title, nullptr, &full, 0, g_stringNpos.get());
    msvc6::String_Destroy(&full, nullptr);
    msvc6::String_Destroy(&closed, nullptr);
    msvc6::String_Destroy(&withUser, nullptr);
}

}  // namespace

// Purpose: Creates a chat group in the lobby's current channel: asks the
// lobby server to create it (one with a password gets the description
// "(user) description"), then switches the lobby screen to the chat state.
void __fastcall CLobbyManager_CreateChatGroup(CLobbyManager* self, void* /*edx*/, const msvc6::String* name,
                                              const msvc6::String* description, const msvc6::String* password) {
    msvc6::String title;
    title.allocator = 0;  // an uninitialized frame byte in the original
    msvc6::String_Tidy(&title, nullptr, 0);
    Dword flags = kFlagsOpen;
    const bool hasPassword = password->CompareText(texts::kEmpty.c_str()) != 0;
    if (hasPassword) {
        PreparePasswordGame(self, description, &title);
        flags = kFlagsPassword;
    } else {
        msvc6::String_AssignSubstr(&title, nullptr, description, 0, g_stringNpos.get());
    }
    self->client->CreateGameGroup(self->group258.get(), name, &title, flags, password, kAllChars,
                                  &g_guidNull.get(), 0, 0, 0, 0, 0, 0, 0);
    msvc6::String empty;
    msvc6::String_FromChars(&empty, nullptr, texts::kEmpty.c_str(), kAllChars);
    msvc6::ObjectBytes<lobby::Group> group;
    const game::lobby::Group* const made = group->ConstructDefault();
    self->ChangeState(kStateGame, made, &empty);
    group->Destroy();
    msvc6::String_Destroy(&empty, nullptr);
    msvc6::String_Destroy(&title, nullptr);
}

S3RE_HOOK(0x004542c0, CLobbyManager_CreateChatGroup, decltype(&CLobbyManager_CreateChatGroup), Original_CLobbyManager_CreateChatGroup,
          CLobbyManager_CreateChatGroup);

}  // namespace s3re::game::ui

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
// The strings' allocator bytes are uninitialized frame bytes in the
// original (they never leave the frame).

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// game/net/lobby_game_description.cpp
framework::CLMGeneric* __fastcall CLMGameDescription_Construct(framework::CLMGeneric* self, void* edx,
                                                               const msvc6::String* name, std::uint32_t a,
                                                               std::uint32_t b, std::uint32_t c);
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

namespace hostcallee {
S3RE_CODE_CONSTANT std::uintptr_t kDescription = S3RE_CODE(0x004504e0, CLMGameDescription_Construct);     // CLMGameDescription(name, a, b, c)
S3RE_CODE_CONSTANT std::uintptr_t kGroupAssign = S3RE_CODE(0x005db590, LobbyClient_CGroup_Assign);     // CGroup::operator=
S3RE_CODE_CONSTANT std::uintptr_t kSetOptionMask = S3RE_CODE(0x00457030, CLobbyManager_SetOptionMask);   // CLobbyManager::SetOptionMask
S3RE_CODE_CONSTANT std::uintptr_t kGroupIndex = S3RE_CODE(0x0044d600, LobbyGroupVector_FixIndex);      // WCValOrderedVector<CGroup>::base_index_check
S3RE_CODE_CONSTANT std::uintptr_t kThrowAssert = S3RE_CODE(0x006119b0, Win32_ThrowAssertmentFailed);     // Win32::ThrowAssertmentFailed
S3RE_CODE_CONSTANT std::uintptr_t kBareResize = S3RE_CODE(0x0044d4e0, LobbyGroupVector_BareResize);      // WCValVector<CGroup>::bare_resize
S3RE_CODE_CONSTANT std::uintptr_t kInsertAt = S3RE_CODE(0x004591f0, LobbyGroupVector_InsertAt);        // WCValOrderedVector<CGroup>::insertAt
}  // namespace hostcallee

constexpr std::uint32_t kStateZoneChat = 3;
constexpr std::uint32_t kStateZoneList = 4;
constexpr std::uint32_t kStateHosting = 5;
constexpr std::int32_t kInvalidZoneLine = 740;
constexpr std::uint32_t kHostFlags = 0x840401;  // raw-ok: flag bits, not an offset

struct HostFrame {
    msvc6::ObjectBytes<framework::CLMGeneric> description;  // a CLMGameDescription
    msvc6::ObjectBytes<lobby::Group> group;
    msvc6::ObjectBytes<lobby::Group> newGroup;
    msvc6::String a;
    msvc6::String b;
};

// HostGame's arguments, as the game's net thread passes them (0x461872).
struct HostGameArgs {
    std::uint32_t optionMask;        // a1: the team layout kind
    const msvc6::String* name;       // a2: the game's name
    const framework::Guid* guid;     // a3: the DirectPlay session's instance
    const msvc6::String* map;        // a4: the map's name
    std::uint32_t humans;            // a5
    std::uint32_t computers;         // a6
    std::uint32_t teams;             // a7
    std::uint32_t mode;              // a8: 0, or 1/2 (by clan) with teams
    std::uint32_t amazons;           // a9: only the low byte counts
};

// s = "" through string(string(""), 0, npos) after _Tidy(0) (0x45486c..0x4548f9).
void EmptyThroughTemporaries(msvc6::String* s) {
    const std::uint8_t allocator = 0;  // an uninitialized frame byte in the original
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
    const char* empty = texts::kEmpty.c_str();
    if (empty != nullptr) {
        msvc6::String whole;
        msvc6::String_FromText(&whole, nullptr, empty, &allocator);
        msvc6::String part;
        msvc6::String_FromSubstr(&part, nullptr, &whole, 0, kAllChars, &allocator);
        msvc6::String_AssignSubstr(s, nullptr, &part, 0, g_stringNpos.get());
        msvc6::String_Tidy(&part, nullptr, 1);
        msvc6::String_Tidy(&whole, nullptr, 1);
    }
}

void HostGameSteps(HostFrame* frame, CLobbyManager* self, const HostGameArgs& args, volatile int* stage) {
    S3RE_CALL(hostcallee::kDescription, CLMGameDescription_Construct)(
        frame->description.get(), nullptr, args.map, args.teams, args.computers, args.mode != 0 ? 1u : 0u);
    *stage = 0;
    frame->group->Construct();
    *stage = 1;
    switch (self->state) {
    case kStateZoneChat:
        frame->group->Assign(self->chat_group.get());
        break;
    case kStateZoneList: {
        self->SetOptionMask(args.optionMask);
        const Dword index = self->zone_groups.FixIndex(0);
        frame->group->Assign(self->zone_groups.Elements() + index);
        break;
    }
    default:
        S3RE_CALL(hostcallee::kThrowAssert, Win32_ThrowAssertmentFailed)(
            texts::kInvalidZoneCapital.c_str(), texts::kLobbyManagerFile.c_str(), kInvalidZoneLine);
        break;
    }
    const Dword hostFlag = static_cast<std::uint8_t>(args.amazons) != 0 ? 1u : 0u;
    EmptyThroughTemporaries(&frame->a);
    EmptyThroughTemporaries(&frame->b);
    const Dword size = frame->description->GetData()->Size();
    const std::uint8_t* const data = frame->description->GetData()->GetData();
    self->client->CreateGameGroup(
        frame->group.get(), args.name, &frame->b, kHostFlags, &frame->a, args.humans, args.guid, args.mode,
        g_buildInfo.get()[0], g_buildInfo.get()[1], static_cast<Dword>(g_versionNumber.get()), hostFlag,
        data, size);
    EraseAndTidy(&frame->b);
    EraseAndTidy(&frame->a);
    // 0x454a68: the game list emptied, the group inserted at 0.
    self->game_groups.BareResize(0);
    self->game_groups.length = 0;
    self->game_groups.InsertAt(0, frame->group.get());
    // 0x454aad: S_c = "" (assign("", 0), then a copy through a temporary).
    msvc6::String* c = &frame->a;
    const std::uint8_t allocator = 0;  // an uninitialized frame byte in the original
    c->allocator = allocator;
    msvc6::String_Tidy(c, nullptr, 0);
    const char* empty = texts::kEmpty.c_str();
    if (empty != nullptr) {
        msvc6::String text;
        text.allocator = allocator;
        msvc6::String_Tidy(&text, nullptr, 0);
        msvc6::String_AssignChars(&text, nullptr, empty, static_cast<std::uint32_t>(std::strlen(empty)));
        msvc6::String part;
        msvc6::String_FromSubstr(&part, nullptr, &text, 0, kAllChars, &allocator);
        msvc6::String_AssignSubstr(c, nullptr, &part, 0, g_stringNpos.get());
        msvc6::String_Tidy(&part, nullptr, 1);
        msvc6::String_Tidy(&text, nullptr, 1);
    }
    const game::lobby::Group* const made = frame->newGroup->ConstructDefault();
    self->ChangeState(kStateHosting, made, c);
    frame->newGroup->Destroy();
    EraseAndTidy(c);
    self->game_flag821 = 0;
    self->game_flag820 = 1;
    *stage = 0;
    frame->group->Destroy();
    *stage = -1;
    frame->description->Destroy();
}

}  // namespace

// Purpose: Opens the lobby game group of a game the player hosts (with the
// game's description as its data) from a zone's chat or game list, and
// switches the lobby screen to the hosting state.
void __fastcall CLobbyManager_HostGame(CLobbyManager* self, void* /*edx*/, std::uint32_t optionMask,
                                       const msvc6::String* name, const framework::Guid* guid,
                                       const msvc6::String* map, std::uint32_t humans, std::uint32_t computers,
                                       std::uint32_t teams, std::uint32_t mode, std::uint32_t amazons) {
    const HostGameArgs args = {optionMask, name, guid, map, humans, computers, teams, mode, amazons};
    HostFrame frame;
    volatile int stage = -1;
    S3RE_TRY {
        HostGameSteps(&frame, self, args, &stage);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            // The EH map's states 1 and 0 (only the ASSERT throws).
            if (stage >= 1) {
                frame.group->Destroy();
            }
            if (stage >= 0) {
                frame.description->Destroy();
            }
        }
    } S3RE_END;
}

S3RE_HOOK(0x00454780, CLobbyManager_HostGame, decltype(&CLobbyManager_HostGame), Original_CLobbyManager_HostGame, CLobbyManager_HostGame);

}  // namespace s3re::game::ui
