// CLobbyManager::StartGame (0x00455340, Dirk\LobbyManager.cpp; r20-part2;
// was Lobby_sub_455340). thiscall (mask) ret 4; EAX is what ~CGroup left
// (one caller, CGameLaunchDialog::OnWarp 0x48c820, ignores it).
//   CGroup option (CGroup() 0x5da750);
//   the lowest set bit k of the mask's 9 option bits (none: skipped):
//     option = CGroup(30 + k, 0, &second, &first, 0, CGroupEntry(), 0, 0)
//     (the types SetOptionMask 0x457030 gives the option groups), built
//     in a temporary and assigned (operator= 0x5db590);
//   client (+4)->CreateGroup(&option, &game group +0x6e8) 0x5dd610;
//   client->UpdateGroup(+0x6e8, 12, &c, &b, &a, the game group's flags
//     (GetMemberDword2C 0x49d8f0) without 0x1000, 0, CGroupInfo(), 0, 0)
//     0x5dd5d0 (a, b, c: string("", -1));
//   the started list (+0x804) gets the option (insert 0x458a20);
//   byte +0x821 = 1.
// The two strings of the option group are empty, built and destroyed per
// bit as the original does (_Tidy start or string(allocator), then from ""
// through two temporaries, or string("", -1) 0x401a10; erase + _Tidy(true)
// or ~string): bits 0, 1 _Tidy/_Tidy; 2 _Tidy/allocator; 3..6
// allocator/allocator; 7 allocator/string("") (first ~string); 8
// string("")/string("") (both ~string).
// Known differences (uninitialized stack data): the strings' allocator
// bytes and the CGroupEntry's frame leftovers (ours 0; see
// lobby_manager_status.cpp). Not mirrored: the unwinding (funcinfo of
// 0x638967; only out-of-memory can throw).

#include "game/call.h"
#include "game/ui/lobby_kit.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"

#include <cstring>

// The functions called here.
namespace s3re::game::lobby {
struct Group;
}  // namespace s3re::game::lobby
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall LobbyGroupVector_Insert(s3re::watcom::VectorBase* self, void*, const s3re::game::lobby::Group* value);  // 0x458a20
}  // namespace s3re::watcom

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace sg {
constexpr std::uint32_t kOptionBits = 9;
constexpr Dword kFirstOptionType = 30;
constexpr Dword kUpdateKind = 12;
constexpr Dword kFlagToClear = 0x1000;

S3RE_CODE_CONSTANT std::uintptr_t kCreateGroup = S3RE_CODE(0x005dd610, LobbyClient_CLobbyClient_CreateGroup);  // CLobbyClient::CreateGroup
S3RE_CODE_CONSTANT std::uintptr_t kUpdateGroup = S3RE_CODE(0x005dd5d0, LobbyClient_CLobbyClient_UpdateGroup);  // CLobbyClient::UpdateGroup
S3RE_CODE_CONSTANT std::uintptr_t kGroupFlags = S3RE_CODE(0x0049d8f0, GetMemberDword2C);   // GetMemberDword2C
S3RE_CODE_CONSTANT std::uintptr_t kGroupInfo = S3RE_CODE(0x005e2d20, Lobby_CGroupInfo_Construct);    // Lobby::CGroupInfo::CGroupInfo
S3RE_CODE_CONSTANT std::uintptr_t kListInsert = S3RE_CODE(0x00458a20, LobbyGroupVector_Insert);   // WCValSortedVector<CGroup>::insert
}  // namespace sg

struct OptionStrings {
    Make first, second;
    End firstEnd, secondEnd;
};

// Per option bit: how the two strings are built and destroyed.
constexpr OptionStrings kOptionStrings[sg::kOptionBits] = {
    {Make::kTidy, Make::kTidy, End::kErase, End::kErase},
    {Make::kTidy, Make::kTidy, End::kErase, End::kErase},
    {Make::kTidy, Make::kDefault, End::kErase, End::kErase},
    {Make::kDefault, Make::kDefault, End::kErase, End::kErase},
    {Make::kDefault, Make::kDefault, End::kErase, End::kErase},
    {Make::kDefault, Make::kDefault, End::kErase, End::kErase},
    {Make::kDefault, Make::kDefault, End::kErase, End::kErase},
    {Make::kDefault, Make::kFromChars, End::kDestructor, End::kErase},
    {Make::kFromChars, Make::kFromChars, End::kDestructor, End::kDestructor},
};

// 0x455384..0x456368: option = the group of the option bit `bit`.
void AssignOptionGroup(Group* option, std::uint32_t bit) {
    const OptionStrings& how = kOptionStrings[bit];
    String first, second;
    MakeEmpty(&first, how.first);
    MakeEmpty(&second, how.second);
    GroupRecord entry;
    msvc6::ObjectBytes<Group> group;
    BuildGroup(group.get(), &entry, sg::kFirstOptionType + bit, &second, &first);
    option->Assign(group.get());
    group->Destroy();
    Destroy(&entry.address->host);
    EndString(&second, how.secondEnd);
    EndString(&first, how.firstEnd);
}

}  // namespace

void __fastcall CLobbyManager_StartGame(CLobbyManager* self, void* edx, Dword mask);
using StartGameFn = decltype(&CLobbyManager_StartGame);

S3RE_HOOK(0x00455340, CLobbyManager_StartGame, decltype(&CLobbyManager_StartGame), Original_CLobbyManager_StartGame, CLobbyManager_StartGame);

// Purpose: Starts the lobby game: creates the group of the game's first
// chosen option in the game group, updates the game group (no longer
// flag 0x1000, probably "open") and remembers the game as started.
void __fastcall CLobbyManager_StartGame(CLobbyManager* self, void*, Dword mask) {
    msvc6::ObjectBytes<Group> option{};  // CGroup() leaves bytes unset: frame leftovers in the original
    option->Construct();
    for (std::uint32_t bit = 0; bit < sg::kOptionBits; ++bit) {
        if ((mask & (1u << bit)) != 0) {
            AssignOptionGroup(option.get(), bit);
            break;
        }
    }
    LobbyClient* const client = self->client;
    Group* const game = self->game_group.get();
    client->CreateGroup(option.get(), game);
    String a, b, c;
    FromEmptyText(&a);
    FromEmptyText(&b);
    FromEmptyText(&c);
    GroupRecord info{};  // what CGroupInfo() leaves unset is a frame leftover in the original
    const GroupRecord* const builtInfo = info.ConstructInfo();
    const Dword flags = game->GetFlags() & ~sg::kFlagToClear;
    client->UpdateGroup(game, sg::kUpdateKind, &c, &b, &a, flags, 0, builtInfo, 0, 0);
    Destroy(&info.address->host);
    Destroy(&c);
    Destroy(&b);
    Destroy(&a);
    S3RE_CALL(sg::kListInsert, watcom::LobbyGroupVector_Insert)(&self->game_groups, nullptr, option.get());
    self->game_flag821 = 1;
    option->Destroy();
}

}  // namespace s3re::game::ui
