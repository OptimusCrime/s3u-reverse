// The lobby screens' small members (lobbydialogs-r15): the lobby manager
// (Menus::priv::CLobbyManager, Dirk\LobbyManager.cpp; constructor 0x4506c0)
// and helpers of the lobby dialogs (Dirk\LobbyDialogs.cpp). All thiscall
// unless noted.
//
// The lobby manager's fields used here (re/ui_classes.md):
//   +0x004 LobbyClient::CLobbyClient*        +0x008 dword: nonzero = suspended
//   +0x00c state (1..6)                      +0x020 CGroup (state 1)
//   +0x13c, +0x258 CGroups (state 2)          +0x490 CGroup (states 2, 3; the chat target)
//   +0x5ac CGroup (states 4, 6)               +0x6c8 WCValOrderedVector<CGroup> (state 4)
//   +0x6e4 option mask                        +0x6e8 CGroup: the game (state 5)
//   +0x804 WCValOrderedVector<CGroup>         +0x820, +0x821 bytes (game flags)
//   +0x824, +0x940, +0xa5c CGroups (state 6)  +0xb78 start mode
//   +0xb7c, +0xc98 CGroups (saved copies)     +0xdc4 WCValOrderedVector<CChatMessage>
//   +0xde4 a vector of dwords (the entries)   +0xe00 selected index (-1 none)
//   +0xe04 a skip list (its search key +0xe7c) +0xf28 selected key (-1 none)
//   +0xf2c byte: selection changed
//
// CLobbyManager:
//   0x00451110 ClearSuspended                  () +0x8 = 0
//   0x00451120 SetGroup                        (group, newGroup, flag) ret 0xc: group =
//              newGroup (CGroup::operator= 0x5db590) unless equal (0x606ac0); then,
//              if the group is valid (0x5da3a0), client->JoinGroup(group, flag)
//   0x00451eb0 ReleaseGroup                    (group) ret 4: client->LeaveGroup when
//              valid, then group->Clear (0x5dadf0)
//   0x00451ee0 LeaveState                      (state) ret 4: releases the state's
//              groups (switch on state 1..6)
//   0x004520e0 ChangeState                     (state, a, b) ret 0xc: unless suspended
//              or already in it: LeaveState(current), EnterState 0x451160(state, a, b)
//   0x00452120 SwitchGroup                     (newGroup, group, flag) ret 0xc
//   0x00452390 GetStateGroup                   (result, which) ret 8: a copy of the
//              state's group (CGroup copy constructor 0x5daa50; default 0x5da750)
//   0x00454140 SendGroupChat                   (text) ret 4
//   0x00454170 TakeChatMessages                (result) ret 4: moves the chat
//              message vector into *result, emptying it
//   0x00454d80 SendGameStatus                  (a, b, c, d, e) ret 0x14
//   0x00455280 CanToggleGameFlag               () -> bool
//   0x004552c0 CanStartGame                    () -> bool
//   0x00457030 SetOptionMask                   (mask) ret 4: in state 4, nine
//              option bits through 0x4564a0 (bit k -> option 30 + k)
//   0x00457570 GetSelectionPosition            () -> flags: 1 not the first entry,
//              2 not the last, 4 index + 1 != count
//   0x00454c20 UnlinkGameGroups                (unused) ret 4 (lobbydialogs-r16): for
//              each group of the vector +0x804 (index checked twice, inline):
//              DebugLog("LOB: Unlink %i %i", group id, game id; the ids are
//              Folded_GetMember4 0x618250), client->RemoveGroup(group, game
//              +0x6e8); then client->Forward(600000), its EAX
//   0x004575f0 GetSelectedText                 (result) ret 4 (lobbydialogs-r16): hidden
//              result string: a local string (allocator byte the low byte of
//              `result`), when an entry is selected (+0xe00 != -1) the text of
//              its record in the skip list (index through the out-of-line
//              check 0x428ee0, key -> search key +0xe7c, base_find 0x60bab0
//              twice; the found pointer - 0x10 is the text), *result a copy
//              of the local, the local destroyed. EAX = result
//   0x00452160 JoinStateGroup                  (unused, group, flag) ret 0xc
//              (lobbydialogs-r16): unless suspended: state 2 -> SwitchGroup(group,
//              +0x258, flag); state 6 -> SwitchGroup(group, +0xa5c, &name) with
//              an empty local string `name` (built from "" through two
//              temporaries, all empty: no calls that matter), then the entry
//              vector +0xde4 emptied (its block freed, +0x10 kept only when
//              negative) and the selection reset; other states: the assertion
//              "Invalid zone" (LobbyManager.cpp line 0x161). Callers ignore EAX
//   0x00457930 TakeSelectionChanged            () -> byte +0xf2c, cleared
//   0x00457940 FindSelectedEntry               () -> bool: the selected entry's key
//              looked up in the skip list (0x60bab0)
//   0x004579f0 GetSelection                    (index*, count*) ret 8
//
// Dialog helpers:
//   0x0043c440 CCreatePlayerDialog::SetNameText (text) ret 4: the edit control
//              at +0xc8 (CEditControl::SetText 0x418b40)
//   0x0043d1a0 CDownloadDialog::Cancel          (unused) ret 4: closes the FTP
//              handle (0x4653c0 / 0x4653d0) of the object at +0xcc, posts
//              command (1, 0) to the dialog's element (virtual base via +4)
//   0x00444b00 Lobby_SetFlagBits                stdcall (flags*, bits, set): sets or
//              clears `bits` when they change, EAX the new or old value
//   0x00447ec0 Lobby_SetButtonPressed           stdcall (a, b, button): the image
//              button's images 0x2002b, pressed when a == b (0x41acc0)
//   0x00448960 CLobbyDialog::CloseDownloadDialog (): when the download dialog at
//              +0x5e6c is done (FTP closed, 0x412360 == 0), saves the lobby pair
//              +0x5e54/+0x5e58 in the game config, deletes it, continues 0x4489d0
//   0x0045ae60 CSiedlerMainWindow::SetActiveMode (mode, active) ret 8
//
// The entry list's record (lobbydialogs-r16):
//   0x00458060 LobbyKeyedText::LobbyKeyedText (const dword* key, const string* text)
//              ret 8: {dword key; std::string text}, the pair the lobby manager's
//              Update 0x4532f0 inserts into the skip list +0xe04: the key copied,
//              the text constructed as a copy (inline string(x, 0, npos); its
//              allocator byte the low byte of `key`'s address, the empty
//              allocator argument shares that stack slot). EAX = this.
//
//   0x00451100 Folded_GetMember8 () -> the dword at +8 (`mov eax,[ecx+8]`,
//              nop padding after it): 26 call sites in the lobby code, also
//              slot 2 of CTextException's vtable (its text)

#include "game/net/lobby_client_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "watcom/ptr_vector.h"
#include "game/call.h"
#include "game/net/ftp_thread_layout.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/framework/main_window_layout.h"
#include "game/ui/member_test_kit.h"
#include "msvc6/string.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// The functions called here.
namespace s3re::game {
struct CSiedlerMainWindowFields;
void __fastcall CSiedlerMainWindow_ReleaseCursorClip(s3re::game::CSiedlerMainWindowFields* self, void*);  // 0x45d2a0
void __cdecl NoOp();  // 0x59f200
std::uint32_t __fastcall DirectX_CGameMainWindow_OnClose(void*, void*, void* window);  // 0x5b5dc0
}  // namespace s3re::game
namespace s3re::msvc6 {
std::uintptr_t __fastcall ScalarDeletingDestructor_44e300(std::uintptr_t self, void*, std::uint32_t flags);  // 0x44e300
}  // namespace s3re::msvc6
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall StringVectorDestructor_409d50(s3re::watcom::VectorBase* self, void*);  // 0x409d50
std::uint32_t __fastcall StringVectorDestructor_40a280(s3re::watcom::VectorBase* self, void*);  // 0x40a280
void __fastcall StringVector_BaseCopy(s3re::watcom::VectorBase* self, void*, const s3re::watcom::VectorBase* from);  // 0x40a380
s3re::watcom::VectorBase* __fastcall VectorConstructor_414510(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // 0x414510
void __fastcall WCSkipNonTempBase_Destroy(std::uint32_t* self, void*);  // 0x423a10
s3re::watcom::VectorBase* __fastcall BareVectorConstructor_428c10(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity);  // 0x428c10
std::uint32_t __fastcall ElementVectorDestructor_44c580(s3re::watcom::VectorBase* self, void*);  // 0x44c580
std::uint32_t __fastcall LobbyStringVector_Assign_44cf10(s3re::watcom::VectorBase* self, void*, s3re::watcom::VectorBase* from);  // 0x44cf10
std::uint32_t __fastcall LobbyGroupVector_CopyPart(s3re::watcom::VectorBase* self, void*, s3re::watcom::VectorBase* from);  // 0x44e5b0
s3re::watcom::VectorBase* __fastcall VectorConstructor_458500(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // 0x458500
s3re::watcom::VectorBase* __fastcall BareVectorConstructor_4586f0(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity);  // 0x4586f0
std::uint32_t __fastcall ElementVectorDestructor_458980(s3re::watcom::VectorBase* self, void*);  // 0x458980
s3re::watcom::VectorBase* __fastcall BareVectorConstructor_458a60(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity);  // 0x458a60
}  // namespace s3re::watcom

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/host_crt_locale.cpp
unsigned char* __cdecl HostCrt_Mbsupr(unsigned char* text);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

// A cdecl callee of S3.EXE with one argument.
std::uint32_t CallCdecl(std::uint32_t address, std::uint32_t argument) {
    return reinterpret_cast<std::uint32_t(__cdecl*)(std::uint32_t)>(address)(argument);
}

// A thiscall callee of S3.EXE.
template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

namespace callee {
S3RE_CODE_CONSTANT std::uint32_t kGroupAssign = S3RE_CODE(0x005db590, LobbyClient_CGroup_Assign);        // CGroup::operator=
S3RE_CODE_CONSTANT std::uint32_t kGroupCopy = S3RE_CODE(0x005daa50, LobbyClient_CGroup_Copy);          // CGroup::CGroup(const CGroup&)
S3RE_CODE_CONSTANT std::uint32_t kGroupDefault = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);       // CGroup::CGroup()
S3RE_CODE_CONSTANT std::uint32_t kGroupIsValid = S3RE_CODE(0x005da3a0, Lobby_HasField4_5da3a0);       // Lobby_HasField4
S3RE_CODE_CONSTANT std::uint32_t kGroupClear = S3RE_CODE(0x005dadf0, LobbyClient_CGroup_Clear);
S3RE_CODE_CONSTANT std::uint32_t kGroupEquals = S3RE_CODE(0x00606ac0, Lobby_EqualField4);        // Lobby::EqualField4
S3RE_CODE_CONSTANT std::uint32_t kGroupFlags = S3RE_CODE(0x0049d8f0, GetMemberDword2C);         // dword +0x2c
S3RE_CODE_CONSTANT std::uint32_t kGroupFind = S3RE_CODE(0x00458810, LobbyGroupVector_Find);          // WCValSortedVector<CGroup>::find
S3RE_CODE_CONSTANT std::uint32_t kGroupBareResize = S3RE_CODE(0x0044d4e0, LobbyGroupVector_BareResize);
S3RE_CODE_CONSTANT std::uint32_t kJoinGroup = S3RE_CODE(0x005dd500, LobbyClient_CLobbyClient_JoinGroup);          // CLobbyClient::JoinGroup
S3RE_CODE_CONSTANT std::uint32_t kLeaveGroup = S3RE_CODE(0x005dd520, LobbyClient_CLobbyClient_LeaveGroup);         // CLobbyClient::LeaveGroup
S3RE_CODE_CONSTANT std::uint32_t kSendChatMessage = S3RE_CODE(0x005dd4e0, LobbyClient_CLobbyClient_SendChatMessage);    // CLobbyClient::SendChatMessage
S3RE_CODE_CONSTANT std::uint32_t kSendGameStatus = S3RE_CODE(0x005dd700, LobbyClient_CLobbyClient_SendGameStatus);     // CLobbyClient::SendGameStatus
S3RE_CODE_CONSTANT std::uint32_t kClientForward = S3RE_CODE(0x005dd730, LobbyClient_CLobbyClient_Forward_5cba60);      // CLobbyClient::Forward_5cba60
S3RE_CODE_CONSTANT std::uint32_t kRemoveGroup = S3RE_CODE(0x005dd630, LobbyClient_CLobbyClient_RemoveGroup);        // CLobbyClient::RemoveGroup
S3RE_CODE_CONSTANT std::uint32_t kGetMember4 = S3RE_CODE(0x00618250, Folded_GetMember4);         // Folded_GetMember4 (a group's id)
constexpr std::uint32_t kDebugLog = 0x00428720;
S3RE_CODE_CONSTANT std::uint32_t kIndexCheck = S3RE_CODE(0x00428ee0, PtrVector_Index);         // watcom::PtrVector::IndexCheck
S3RE_CODE_CONSTANT std::uint32_t kNoOp = S3RE_CODE(0x0059f200, NoOp);
S3RE_CODE_CONSTANT std::uint32_t kSwitchGroup = S3RE_CODE(0x00452120, CLobbyManager_SwitchGroup);
constexpr std::uint32_t kThrowAssert = 0x006119b0;        // Win32::ThrowAssertmentFailed
S3RE_CODE_CONSTANT std::uint32_t kEnterState = S3RE_CODE(0x00451160, CLobbyManager_EnterState);
S3RE_CODE_CONSTANT std::uint32_t kLeaveState = S3RE_CODE(0x00451ee0, CLobbyManager_LeaveState);
S3RE_CODE_CONSTANT std::uint32_t kReleaseGroup = S3RE_CODE(0x00451eb0, CLobbyManager_ReleaseGroup);
S3RE_CODE_CONSTANT std::uint32_t kSetGroup = S3RE_CODE(0x00451120, CLobbyManager_SetGroup);
S3RE_CODE_CONSTANT std::uint32_t kSetOption = S3RE_CODE(0x004564a0, CLobbyManager_SetOption);
S3RE_CODE_CONSTANT std::uint32_t kIsSet = S3RE_CODE(0x004373c0, GameSettings_IsSavegame);              // byte getter (GameSettings::IsSavegame)
S3RE_CODE_CONSTANT std::uint32_t kChatBaseConstruct = S3RE_CODE(0x00458a60, BareVectorConstructor_458a60);  // WCBareVectorBase<CChatMessage>(n)
S3RE_CODE_CONSTANT std::uint32_t kChatCopyPart = S3RE_CODE(0x0044e750, LobbyChatMessageVector_CopyPart);
S3RE_CODE_CONSTANT std::uint32_t kChatBareResize = S3RE_CODE(0x0044e980, LobbyChatMessageVector_BareResize);
S3RE_CODE_CONSTANT std::uint32_t kOperatorDelete = S3RE_CODE(0x0061e4ef, Crt_OperatorDelete);
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
S3RE_CODE_CONSTANT std::uint32_t kPtrVectorResize = S3RE_CODE(0x00429a00, PtrVector_Resize);    // the entries' bare resize
S3RE_CODE_CONSTANT std::uint32_t kSkipListFind = S3RE_CODE(0x0060bab0, WCSkipNonTempBase_BaseFind);       // WCSkipNonTempBase::base_find
S3RE_CODE_CONSTANT std::uint32_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);        // CEditControl::SetText
S3RE_CODE_CONSTANT std::uint32_t kFtpIsClosed = S3RE_CODE(0x004653c0, Menu_FtpByte8C);        // Menu_FtpByte8C
S3RE_CODE_CONSTANT std::uint32_t kFtpClose = S3RE_CODE(0x004653d0, Menu_FtpCloseHandle);           // Menu_FtpCloseHandle
S3RE_CODE_CONSTANT std::uint32_t kPostCommand = S3RE_CODE(0x00416140, CScreenElement_PostCommand);        // CScreenElement::PostCommand
S3RE_CODE_CONSTANT std::uint32_t kSetImages = S3RE_CODE(0x0041acc0, CImageButton_SetImages);          // CImageButton::SetImages
S3RE_CODE_CONSTANT std::uint32_t kDownloadResult = S3RE_CODE(0x00412360, GetMemberDword90);     // GetMemberDword90
S3RE_CODE_CONSTANT std::uint32_t kSetLobbyPair = S3RE_CODE(0x00413ba0, GameConfig_SetLobbyPair148);       // GameConfig::SetLobbyPair148
S3RE_CODE_CONSTANT std::uint32_t kAfterDownload = S3RE_CODE(0x004489d0, CLobbyDialog_LoadBanner);
S3RE_CODE_CONSTANT std::uint32_t kReleaseCursorClip = S3RE_CODE(0x0045d2a0, CSiedlerMainWindow_ReleaseCursorClip);  // CSiedlerMainWindow::ReleaseCursorClip
S3RE_CODE_CONSTANT std::uint32_t kOnClose = S3RE_CODE(0x005b5dc0, DirectX_CGameMainWindow_OnClose);            // DirectX::CGameMainWindow::OnClose
}  // namespace callee

enum LobbyState : std::uint32_t {
    kStateLobby = 1,
    kStateGroups = 2,
    kStateChat = 3,
    kStateGroupList = 4,
    kStateGame = 5,
    kStateGameSetup = 6,
};

constexpr std::uint32_t kGroupFlagToggle = 0x400;  // CGroup dword +0x2c
constexpr std::uint32_t kGroupFlagReady = 0x1000;
constexpr std::uint32_t kStartModeDefault = 3;
constexpr std::uint32_t kFirstOption = 30;  // SetOptionMask: bit k -> option 30 + k
constexpr int kOptionBits = 9;
constexpr std::uint32_t kNone = 0xffffffffu;

// The inline WCValOrderedVector index check (as 0x44d600): an index outside
// 0..length-1 becomes 0 or length-1; an empty vector first gets one
// default element (bare resize to 1 when it has no block, then slot 1).
std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

template <typename Vector>
std::uint32_t CheckIndex(Vector& vector, std::int32_t index, std::uint32_t bareResize) {
    const std::uint32_t length = vector.length;
    const auto last = static_cast<std::int32_t>(length - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (length != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    const auto address = reinterpret_cast<std::uintptr_t>(&vector);
    if (vector.capacity == 0) {
        if (CallThis(bareResize, address, 1u) == 0) {
            return 0;
        }
        if (vector.length > 1) {
            vector.length = 1;
        }
    }
    watcom::VectorAt(address).LengthChanged(0);
    vector.length = 1;
    return 0;
}

lobby::Group* GroupAt(lobby::GroupVector& groups, std::uint32_t index) {
    const std::uint32_t checked = CheckIndex(groups, static_cast<std::int32_t>(index), callee::kGroupBareResize);
    return groups.Elements() + checked;
}

void ResetSelection(CLobbyManager* self) {
    self->selected_index = -1;
    self->selected_key = -1;
    self->selection_changed = 1;
}

}  // namespace

// ---- CLobbyManager

// Purpose: Clears the lobby manager's suspended flag (probably set while a
// dialog of its own is open).
void __fastcall CLobbyManager_ClearSuspended(CLobbyManager* self, void*) {
    self->suspended = 0;
}

// Purpose: Makes one of the manager's group records the given group and
// joins it on the lobby server.
std::uint32_t __fastcall CLobbyManager_SetGroup(CLobbyManager* self, void*, lobby::Group* group,
                                                const lobby::Group* newGroup, const msvc6::String* password) {
    if (!group->IsSame(newGroup)) {
        group->Assign(newGroup);
    }
    const std::uint32_t valid = group->IsValidEax();
    return (valid & 0xff) != 0 ? self->client->JoinGroup(group, password) : valid;
}

// Purpose: Leaves a group on the lobby server and clears the record.
void __fastcall CLobbyManager_ReleaseGroup(CLobbyManager* self, void*, lobby::Group* group) {
    if (group->IsValid()) {
        self->client->LeaveGroup(group);
    }
    group->Clear();
}

// Purpose: Leaves a lobby state (lobby, group list, chat, game...):
// releases the groups that state joined and resets its selection.
void __fastcall CLobbyManager_LeaveState(CLobbyManager* self, void*, std::uint32_t state) {
    switch (state) {
    case kStateLobby:
        ResetSelection(self);
        self->ReleaseGroup(&self->lobby_group);
        return;
    case kStateGroups:
        self->saved_group_b7c.Assign(&self->group258);
        self->ReleaseGroup(&self->group258);
        self->ReleaseGroup(&self->group13c);
        return;
    case kStateChat: {
        self->last_chat_group.Assign(&self->chat_group);
        self->ReleaseGroup(&self->chat_group);
        self->start_mode = state;
        return;
    }
    case kStateGroupList: {
        for (std::uint32_t i = 0; i < self->zone_groups.length; ++i) {
            self->ReleaseGroup(GroupAt(self->zone_groups, i));
        }
        self->zone_groups.BareResize(0);
        self->zone_groups.length = 0;
        self->ReleaseGroup(&self->group5ac);
        self->start_mode = state;
        return;
    }
    case kStateGame: {
        self->ReleaseGroup(&self->game_group);
        self->game_groups.BareResize(0);
        self->game_groups.length = 0;
        constexpr std::uint32_t kStatusDelay = 60000;
        self->client->Forward_5cba60(kStatusDelay);
        return;
    }
    case kStateGameSetup:
        ResetSelection(self);
        self->ReleaseGroup(&self->group_a5c);
        self->ReleaseGroup(&self->group940);
        self->ReleaseGroup(&self->group824);
        return;
    default:
        return;
    }
}

// Purpose: Switches the lobby screen to another state (unless suspended
// or already there).
void __fastcall CLobbyManager_ChangeState(CLobbyManager* self, void*, std::uint32_t state,
                                                   const lobby::Group* group, const msvc6::String* password) {
    if (self->suspended != 0) {
        return;
    }
    const std::uint32_t current = self->state;
    if (state == current) {
        return;
    }
    self->LeaveState(current);
    self->EnterState(state, group, password);
}

// Purpose: Moves a group record to another group: leaves the old one and
// joins the new one, unless they are the same.
void __fastcall CLobbyManager_SwitchGroup(CLobbyManager* self, void*, const lobby::Group* newGroup,
                                                   lobby::Group* group, const msvc6::String* password) {
    const std::uint32_t same = group->IsSameEax(newGroup);
    if ((same & 0xff) != 0) {
        return;
    }
    self->ReleaseGroup(group);
    self->SetGroup(group, newGroup, password);
}

// Purpose: Returns a copy of the group the current lobby state shows
// (`which` picks one of two in the states with two).
lobby::Group* __fastcall CLobbyManager_GetStateGroup(CLobbyManager* self, void*, lobby::Group* result,
                                                     std::uint32_t which) {
    const lobby::Group* group = nullptr;
    switch (self->state) {
    case kStateLobby: group = &self->lobby_group; break;
    case kStateGroups: group = which == 1 ? &self->group13c : which == 2 ? &self->group258 : &self->chat_group; break;
    case kStateChat: group = &self->chat_group; break;
    case kStateGroupList: group = &self->group5ac; break;
    case kStateGame: group = &self->game_group; break;
    case kStateGameSetup: group = which == 1 ? &self->group940 : which == 2 ? &self->group_a5c : &self->group5ac; break;
    default: break;
    }
    if (group == nullptr) {
        result->Construct();
    } else {
        result->Copy(group);
    }
    return result;
}

// Purpose: Sends a chat line to the current chat group, unless suspended.
void __fastcall CLobbyManager_SendGroupChat(CLobbyManager* self, void*, const msvc6::String* text) {
    if (self->suspended != 0) {
        return;
    }
    const std::uint32_t eax = CallThis(callee::kIsSet, reinterpret_cast<std::uintptr_t>(&self->chat_group));
    (eax & 0xff) != 0 ? self->client->SendChatMessage(&self->chat_group, text) : eax;
}

// Purpose: Hands the chat messages received since the last call to the
// lobby screen: moves the message vector into *result and empties it.
lobby::ChatMessageVector* __fastcall CLobbyManager_TakeChatMessages(CLobbyManager* self, void*,
                                                                    lobby::ChatMessageVector* result) {
    lobby::ChatMessageVector& messages = self->chat_messages;
    // The vector's copy constructor, inlined.
    auto copyInto = [](lobby::ChatMessageVector* target, const lobby::ChatMessageVector* source) {
        S3RE_CALL(callee::kChatBaseConstruct, watcom::BareVectorConstructor_458a60)(target, nullptr, 0u);
        target->length = 0;
        target->grow = 0;
        target->vtable = vtables::kWCValOrderedVector_CChatMessage;
        target->CopyPart(source);
        target->grow = source->grow;
        target->length = target->data != 0 ? source->length : 0;
    };
    lobby::ChatMessageVector temporary;
    copyInto(&temporary, &messages);
    messages.BareResize(0);
    messages.length = 0;
    copyInto(result, &temporary);
    // The temporary's destructor (WCBareVectorBase<CChatMessage>).
    temporary.vtable = vtables::kWCBareVectorBase_CChatMessage;
    if (temporary.data != 0) {
        using DestructorFn = std::uint32_t(__fastcall*)(lobby::ChatMessage*, void*, std::uint32_t);
        lobby::ChatMessage* const elements = temporary.Elements();
        for (std::int32_t i = 0; i < static_cast<std::int32_t>(temporary.length); ++i) {
            (*reinterpret_cast<DestructorFn*>(elements[i].vtable))(&elements[i], nullptr, 0);
        }
        using DeleteFn = void(__cdecl*)(void*);
        msvc6::GameOperatorDelete(elements);
    }
    return result;
}

// Purpose: Sends the game's status (players, map...) to the lobby server
// for the game group.
void __fastcall CLobbyManager_SendGameStatus(CLobbyManager* self, void*, std::uint32_t a, std::uint32_t b,
                                                      std::uint32_t c, std::uint32_t d, std::uint32_t e) {
    self->client->SendGameStatus(&self->game_group, a, b, c, d, e);
}

// Purpose: Whether the game flag 0x400 of the game group can be toggled
// (probably: in a game, flag +0x820 set, the group valid).
std::uint32_t __fastcall CLobbyManager_CanToggleGameFlag(CLobbyManager* self, void*) {
    std::uint32_t eax = self->state;
    if (eax != kStateGame) {
        return eax & 0xffffff00u;
    }
    eax = (eax & 0xffffff00u) | self->game_flag820;
    if (static_cast<std::uint8_t>(eax) == 0) {
        return eax;
    }
    eax = self->game_group.GetFlags();
    if ((eax & kGroupFlagToggle) == 0) {
        return eax & 0xffffff00u;
    }
    eax = self->game_group.IsValidEax();
    return (eax & 0xffffff00u) | (static_cast<std::uint8_t>(eax) != 0 ? 1u : 0u);
}

// Purpose: Whether the game can be started (probably: in a game, flags
// +0x820 set and +0x821 clear, the game group valid with flag 0x400, and
// either flag 0x1000 or start mode 3).
std::uint32_t __fastcall CLobbyManager_CanStartGame(CLobbyManager* self, void*) {
    // EAX's upper bytes are undefined where the original only sets AL.
    if (self->state != kStateGame) {
        return 0;
    }
    std::uint32_t eax = self->game_flag820;
    if (static_cast<std::uint8_t>(eax) == 0) {
        return eax;
    }
    eax = (eax & 0xffffff00u) | self->game_flag821;
    if (static_cast<std::uint8_t>(eax) != 0) {
        return eax & 0xffffff00u;
    }
    eax = self->game_group.IsValidEax();
    if (static_cast<std::uint8_t>(eax) == 0) {
        return eax;
    }
    eax = self->game_group.GetFlags();
    if ((eax & kGroupFlagToggle) == 0) {
        return eax & 0xffffff00u;
    }
    eax = self->game_group.GetFlags();
    if ((eax & kGroupFlagReady) != 0) {
        return (eax & 0xffffff00u) | 1u;
    }
    eax = self->start_mode;
    return (eax & 0xffffff00u) | (eax == kStartModeDefault ? 1u : 0u);
}

// Purpose: Sets the game options mask; in the group list state each of
// the nine option bits is also applied to its control.
void __fastcall CLobbyManager_SetOptionMask(CLobbyManager* self, void*, std::uint32_t mask) {
    if (self->state != kStateGroupList) {
        self->option_mask = mask;
        return;
    }
    for (int bit = 0; bit < kOptionBits; ++bit) {
        self->SetOption(mask & (1u << bit), kFirstOption + static_cast<std::uint32_t>(bit));
    }
    self->option_mask = mask;
}

// Purpose: Where the selected entry lies in the list, for the scroll
// buttons: 1 = not the first, 2 = before the last, 4 = index + 1 is not
// the count (0 without a selection).
std::uint32_t __fastcall CLobbyManager_GetSelectionPosition(CLobbyManager* self, void*) {
    std::uint32_t flags = 0;
    std::int32_t index;
    if (static_cast<std::uint32_t>(self->selected_key) != kNone) {
        if (self->entries.length == 0) {
            return 0;
        }
        std::int32_t found = 0;
        if (watcom::VectorAt(self->entries).Find(&self->selected_key, 1, &found) == 0) {
            return 0;
        }
        index = found;
    } else {
        index = self->selected_index;
    }
    if (index == -1) {
        return flags;
    }
    if (index > 0) {
        flags = 1;
    }
    const std::int32_t count = static_cast<std::int32_t>(self->entries.length);
    if (index + 1 < count) {
        flags |= 2;
    }
    if (index + 1 != count) {
        flags |= 4;
    }
    return flags;
}

// Purpose: Whether the selection changed since the last call (clears the
// flag).
std::uint32_t __fastcall CLobbyManager_TakeSelectionChanged(CLobbyManager* self, void*) {
    const std::uint8_t changed = self->selection_changed;
    self->selection_changed = 0;
    return changed;
}

// Purpose: Looks the selected entry up in the entry list (by its key);
// true without a selection.
std::uint32_t __fastcall CLobbyManager_FindSelectedEntry(CLobbyManager* self, void*) {
    const std::int32_t index = self->selected_index;
    if (index == -1) {
        return 1;  // AL only
    }
    self->texts.lookup_key = self->entries.data[CheckIndex(self->entries, index, callee::kPtrVectorResize)];
    const std::uint32_t eax = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(watcom::SkipListOf(&self->texts)->BaseFind(&self->texts.lookup_key)));
    return (eax & 0xffffff00u) | (eax != 0 ? 1u : 0u);
}

// Purpose: Returns the selected index and the number of entries.
std::uint32_t __fastcall CLobbyManager_GetSelection(CLobbyManager* self, void*, std::uint32_t* index,
                                                    std::uint32_t* count) {
    *index = static_cast<std::uint32_t>(self->selected_index);
    *count = self->entries.length;
    return *count;
}

// Purpose: Refreshes a group record from a sorted group vector (the
// vector's copy of the same group), if it is in there.
std::uint32_t __stdcall Lobby_RefreshGroupFromVector(lobby::GroupVector* groups, lobby::Group* group) {
    std::uint32_t eax = group->IsValidEax();
    if ((eax & 0xff) == 0) {
        return eax;
    }
    if (groups->length == 0) {
        return 0;
    }
    std::int32_t index = 0;
    eax = groups->Virtual().Find(group, 0, &index);
    return eax != 0 ? groups->CopyFound(group, group) : eax;
}

// ---- the dialogs' helpers

constexpr std::uint32_t kCommandCancel = 1;
constexpr std::uint32_t kButtonImages = 0x2002b;

// Purpose: Puts a text into the "create player" dialog's name field.
void __fastcall CCreatePlayerDialog_SetNameText(CCreatePlayerDialog* self, void*, const s3re::msvc6::String* text) {
    self->name_edit.SetText(text);
}

// Purpose: Cancels the download dialog: closes the FTP transfer if it is
// still open and posts the cancel command to the dialog.
std::uint32_t __fastcall CDownloadDialog_Cancel(CDownloadDialog* self, void*, std::uint32_t) {
    if (static_cast<std::uint8_t>(S3RE_CALL(callee::kFtpIsClosed, Menu_FtpByte8C)(reinterpret_cast<std::uintptr_t>(self->thread), nullptr)) ==
        0) {
        self->thread->CloseConnection();
    }
    return self->Element()->PostCommand(kCommandCancel, 0u);
}

// Purpose: Sets or clears bits in a flag word (only when they change);
// returns the new value, or the old one when nothing changed (the bits
// when clearing bits that were clear).
std::uint32_t __stdcall Lobby_SetFlagBits(std::uint32_t* flags, std::uint32_t bits, std::uint32_t set) {
    if (set != 0) {
        const std::uint32_t old = *flags;
        if ((bits & old) != 0) {
            return old;
        }
        *flags = old | bits;
        return *flags;
    }
    const std::uint32_t old = *flags;
    if ((bits & old) == 0) {
        return bits;
    }
    *flags = ~bits & old;
    return *flags;
}

// Purpose: Shows a radio-style image button as pressed when its value is
// the selected one.
std::uint32_t __stdcall Lobby_SetButtonPressed(std::uint32_t value, std::uint32_t selected, std::uintptr_t button) {
    constexpr std::uint32_t kAllFrames = 0xffffffffu;
    return reinterpret_cast<ui::CImageButton*>(button)->SetImages(kButtonImages, value == selected ? 1u : 0u, 1u,
                                                                  kAllFrames);
}

// Purpose: When the lobby's download dialog has finished (its FTP transfer
// closed without error), saves the lobby pair in the game config, deletes
// the dialog and continues (0x4489d0).
void __fastcall CLobbyDialog_CloseDownloadDialog(CLobbyDialog* self, void*) {
    if (self->download == nullptr) {
        return;
    }
    std::uint32_t eax = CallThis(callee::kFtpIsClosed, reinterpret_cast<std::uintptr_t>(self->download));
    if (static_cast<std::uint8_t>(eax) == 0) {
        return;
    }
    eax = self->download->GetError();
    if (eax != 0) {
        return;
    }
    g_config.get().SetLobbyPair148(self->banner_image.id, self->banner_image.second);
    if (self->download != nullptr) {
        self->download->Delete();
    }
    self->download = nullptr;
    S3RE_CALL(callee::kAfterDownload, CLobbyDialog_LoadBanner)(self, nullptr);
}

// Purpose: The main window's activation: releases the cursor clip, stores
// the mode and the active flag, closes the window when asked to on
// activation, and marks it inactive unless the mode is 1.
std::uint32_t __fastcall CSiedlerMainWindow_SetActiveMode(CSiedlerMainWindowFields* self, void*, std::uint32_t mode,
                                                          std::uint32_t active) {
    const auto address = reinterpret_cast<std::uintptr_t>(self);
    S3RE_CALL(callee::kReleaseCursorClip, CSiedlerMainWindow_ReleaseCursorClip)(reinterpret_cast<CSiedlerMainWindowFields*>(address), nullptr);
    const auto activeByte = static_cast<std::uint8_t>(active);
    self->active = activeByte;
    self->mouse_mode = mode;
    std::uint32_t eax = mode;
    if (mode == 1 && activeByte != 0) {
        eax = (eax & 0xffffff00u) | self->close_pending;
        if (self->close_pending != 0) {
            self->close_pending = 0;
            eax = CallThis(callee::kOnClose, address, self->hwnd);
        }
    }
    self->signal_queue = self->mouse_mode == 1 ? 0 : 1;
    return eax;
}

// Purpose: Leaves the game's groups on the lobby server (the groups linked
// to the game record +0x6e8), logging each, then probably re-arms the
// client's status timer (10 minutes).
void __fastcall CLobbyManager_UnlinkGameGroups(CLobbyManager* self, void*, std::uint32_t /*unused*/) {
    constexpr std::uint32_t kStatusDelay = 600000;
    // 0x454c45..0x454d61; the length is read again after every group.
    for (std::uint32_t i = 0; i < self->game_groups.length; ++i) {
        const lobby::Group* const logged = GroupAt(self->game_groups, i);
        const std::uint32_t gameId = self->game_group.GetId();
        const std::uint32_t groupId = logged->GetId();
        GameDebugLog(texts::kLobUnlink, groupId, gameId);
        self->client->RemoveGroup(GroupAt(self->game_groups, i), &self->game_group);
    }
    self->client->Forward_5cba60(kStatusDelay);
}

// Purpose: Gives the text of the selected entry of the lobby's list (empty
// when nothing is selected).
msvc6::String* __fastcall CLobbyManager_GetSelectedText(CLobbyManager* self, void*, msvc6::String* result) {
    constexpr std::int32_t kTextBeforeFound = 0x10;  // the found pointer - 0x10 is the record's text
    constexpr std::uint32_t kAll = 0xffffffffu;
    const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(result));
    msvc6::String text;
    text.allocator = allocator;
    msvc6::String_Tidy(&text, nullptr, 0);
    if (self->selected_index != -1) {
        auto findSelected = [&] {
            const std::uint32_t index = self->entries.Index(self->selected_index);
            self->texts.lookup_key = self->entries.data[index];
            return watcom::SkipListOf(&self->texts)->BaseFind(&self->texts.lookup_key);
        };
        if (findSelected() != nullptr) {
            const auto found = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(findSelected()));
            std::uint32_t source = 0;
            if (found != 0) {
                source = found - kTextBeforeFound;
            } else {
                CallThis(callee::kNoOp, reinterpret_cast<std::uintptr_t>(&self->texts));
            }
            msvc6::String_AssignSubstr(&text, nullptr, reinterpret_cast<const msvc6::String*>(source), 0,
                                       g_stringNpos.get());
        }
    }
    result->allocator = allocator;
    msvc6::detail::Clear(result);
    msvc6::String_AssignSubstr(result, nullptr, &text, 0, kAll);
    msvc6::String_Destroy(&text, nullptr);
    return result;
}

// Purpose: Joins a group in the lobby's current zone: the group list's
// selected group (state 2) or the game setup's group (state 6, which also
// clears the entry list and the selection).
void __fastcall CLobbyManager_JoinStateGroup(CLobbyManager* self, void*, std::uint32_t /*unused*/,
                                                      const lobby::Group* group, const msvc6::String* password) {
    constexpr std::int32_t kInvalidZoneLine = 0x161;
    std::uint32_t eax = self->suspended;
    if (eax != 0) {
        return;
    }
    switch (self->state) {
    case kStateGroups:
        self->SwitchGroup(group, &self->group258, password);
        return;
    case kStateGameSetup:
        break;
    default: {
        using AssertFn = std::uint32_t(__fastcall*)(const char* expression, const char* file, std::int32_t line);
        S3RE_CALL(callee::kThrowAssert, Win32_ThrowAssertmentFailed)(texts::kInvalidZone, texts::kLobbyManagerFile, kInvalidZoneLine);
        return;
    }
    }
    // 0x4521bf..0x452276: the name, built from "" (two empty temporaries in
    // between: no allocations).
    msvc6::String name;
    name.allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(group));
    msvc6::detail::Clear(&name);
    self->SwitchGroup(group, &self->group_a5c, &name);
    msvc6::String_Destroy(&name, nullptr);
    // 0x452301..0x452347: the entry vector emptied, the selection reset.
    watcom::PtrVector& entries = self->entries;
    const std::int32_t filled = entries.filled;
    eax = CallCdecl(callee::kOperatorDelete, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(entries.data)));
    entries.filled = filled < 0 ? filled : 0;
    entries.data = nullptr;
    entries.capacity = 0;
    entries.length = 0;
    ResetSelection(self);
}

// ---- the entry list's record

struct LobbyKeyedText {
    std::uint32_t key;
    msvc6::String text;
};
static_assert(sizeof(LobbyKeyedText) == 0x14);

// Purpose: Builds an entry of the lobby manager's entry list (a key and a
// copy of its text) before it is inserted.
LobbyKeyedText* __fastcall LobbyKeyedText_Construct(LobbyKeyedText* self, void*, const std::uint32_t* key,
                                                    const msvc6::String* text) {
    constexpr std::uint32_t kAll = 0xffffffffu;  // npos as a literal (the inlined copy)
    self->key = *key;
    self->text.allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(key));
    msvc6::detail::Clear(&self->text);
    msvc6::String_AssignSubstr(&self->text, nullptr, text, 0, kAll);
    return self;
}

using SelectedTextFn = msvc6::String*(__fastcall*)(CLobbyManager* self, void* edx, msvc6::String* result);

using Fn0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Fn3 = std::uint32_t(__fastcall*)(CLobbyManager* self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c);
using RefreshGroupFn = decltype(&Lobby_RefreshGroupFromVector);
using FlagBitsFn = std::uint32_t(__stdcall*)(std::uint32_t* flags, std::uint32_t bits, std::uint32_t set);

S3RE_HOOK(0x00451110, CLobbyManager_ClearSuspended,decltype(&CLobbyManager_ClearSuspended), Original_CLobbyManager_ClearSuspended,
          CLobbyManager_ClearSuspended);
S3RE_HOOK(0x00451120, CLobbyManager_SetGroup, decltype(&CLobbyManager_SetGroup), Original_CLobbyManager_SetGroup, CLobbyManager_SetGroup);
S3RE_HOOK(0x00451eb0, CLobbyManager_ReleaseGroup,decltype(&CLobbyManager_ReleaseGroup), Original_CLobbyManager_ReleaseGroup,
          CLobbyManager_ReleaseGroup);
S3RE_HOOK(0x00451ee0, CLobbyManager_LeaveState,decltype(&CLobbyManager_LeaveState), Original_CLobbyManager_LeaveState, CLobbyManager_LeaveState);
S3RE_HOOK(0x004520e0, CLobbyManager_ChangeState,decltype(&CLobbyManager_ChangeState), Original_CLobbyManager_ChangeState, CLobbyManager_ChangeState);
S3RE_HOOK(0x00452120, CLobbyManager_SwitchGroup,decltype(&CLobbyManager_SwitchGroup), Original_CLobbyManager_SwitchGroup,
          CLobbyManager_SwitchGroup);
S3RE_HOOK(0x00452390, CLobbyManager_GetStateGroup, decltype(&CLobbyManager_GetStateGroup), Original_CLobbyManager_GetStateGroup,
          CLobbyManager_GetStateGroup);
S3RE_HOOK(0x00454140, CLobbyManager_SendGroupChat,decltype(&CLobbyManager_SendGroupChat), Original_CLobbyManager_SendGroupChat,
          CLobbyManager_SendGroupChat);
S3RE_HOOK(0x00454170, CLobbyManager_TakeChatMessages, decltype(&CLobbyManager_TakeChatMessages), Original_CLobbyManager_TakeChatMessages,
          CLobbyManager_TakeChatMessages);
S3RE_HOOK(0x00454d80, CLobbyManager_SendGameStatus,decltype(&CLobbyManager_SendGameStatus), Original_CLobbyManager_SendGameStatus,
          CLobbyManager_SendGameStatus);
S3RE_HOOK(0x00455280, CLobbyManager_CanToggleGameFlag, decltype(&CLobbyManager_CanToggleGameFlag), Original_CLobbyManager_CanToggleGameFlag,
          CLobbyManager_CanToggleGameFlag);
S3RE_HOOK(0x004552c0, CLobbyManager_CanStartGame, decltype(&CLobbyManager_CanStartGame), Original_CLobbyManager_CanStartGame,
          CLobbyManager_CanStartGame);
S3RE_HOOK(0x00457030, CLobbyManager_SetOptionMask,decltype(&CLobbyManager_SetOptionMask), Original_CLobbyManager_SetOptionMask,
          CLobbyManager_SetOptionMask);
S3RE_HOOK(0x00457570, CLobbyManager_GetSelectionPosition, decltype(&CLobbyManager_GetSelectionPosition), Original_CLobbyManager_GetSelectionPosition,
          CLobbyManager_GetSelectionPosition);
S3RE_HOOK(0x00454c20, CLobbyManager_UnlinkGameGroups,decltype(&CLobbyManager_UnlinkGameGroups), Original_CLobbyManager_UnlinkGameGroups,
          CLobbyManager_UnlinkGameGroups);
S3RE_HOOK(0x004575f0, CLobbyManager_GetSelectedText, decltype(&CLobbyManager_GetSelectedText), Original_CLobbyManager_GetSelectedText,
          CLobbyManager_GetSelectedText);
S3RE_HOOK(0x00452160, CLobbyManager_JoinStateGroup,decltype(&CLobbyManager_JoinStateGroup), Original_CLobbyManager_JoinStateGroup,
          CLobbyManager_JoinStateGroup);
using KeyedTextFn = decltype(&LobbyKeyedText_Construct);
S3RE_HOOK(0x00458060, LobbyKeyedText_Construct, KeyedTextFn, Original_LobbyKeyedText_Construct,
          LobbyKeyedText_Construct);
S3RE_HOOK(0x00457930, CLobbyManager_TakeSelectionChanged, decltype(&CLobbyManager_TakeSelectionChanged), Original_CLobbyManager_TakeSelectionChanged,
          CLobbyManager_TakeSelectionChanged);
S3RE_HOOK(0x00457940, CLobbyManager_FindSelectedEntry, decltype(&CLobbyManager_FindSelectedEntry), Original_CLobbyManager_FindSelectedEntry,
          CLobbyManager_FindSelectedEntry);
S3RE_HOOK(0x004579f0, CLobbyManager_GetSelection, decltype(&CLobbyManager_GetSelection), Original_CLobbyManager_GetSelection,
          CLobbyManager_GetSelection);
S3RE_HOOK(0x004524c0, Lobby_RefreshGroupFromVector, RefreshGroupFn, Original_Lobby_RefreshGroupFromVector,
          Lobby_RefreshGroupFromVector);
S3RE_HOOK(0x0043c440, CCreatePlayerDialog_SetNameText,decltype(&CCreatePlayerDialog_SetNameText), Original_CCreatePlayerDialog_SetNameText,
          CCreatePlayerDialog_SetNameText);
S3RE_HOOK(0x0043d1a0, CDownloadDialog_Cancel, decltype(&CDownloadDialog_Cancel), Original_CDownloadDialog_Cancel, CDownloadDialog_Cancel);
S3RE_HOOK(0x00444b00, Lobby_SetFlagBits,decltype(&Lobby_SetFlagBits), Original_Lobby_SetFlagBits, Lobby_SetFlagBits);
using Std3Fn = decltype(&Lobby_SetButtonPressed);
S3RE_HOOK(0x00447ec0, Lobby_SetButtonPressed, Std3Fn, Original_Lobby_SetButtonPressed, Lobby_SetButtonPressed);
S3RE_HOOK(0x00448960, CLobbyDialog_CloseDownloadDialog,decltype(&CLobbyDialog_CloseDownloadDialog), Original_CLobbyDialog_CloseDownloadDialog,
          CLobbyDialog_CloseDownloadDialog);
S3RE_HOOK(0x0045ae60, CSiedlerMainWindow_SetActiveMode, decltype(&CSiedlerMainWindow_SetActiveMode), Original_CSiedlerMainWindow_SetActiveMode,
          CSiedlerMainWindow_SetActiveMode);

#if S3RE_WITH_TESTS
// ---- tests

namespace {

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: the test buffers
    return *reinterpret_cast<T*>(self + offset);
}

namespace lm {  // Menus::priv::CLobbyManager
constexpr std::int32_t kClient = 0x4;
constexpr std::int32_t kSuspended = 0x8;
constexpr std::int32_t kState = 0xc;
constexpr std::int32_t kGroupVector = 0x6c8;
constexpr std::int32_t kGameGroup = 0x6e8;
constexpr std::int32_t kGroupVector804 = 0x804;
constexpr std::int32_t kGameFlag820 = 0x820;
constexpr std::int32_t kGameFlag821 = 0x821;
constexpr std::int32_t kStartMode = 0xb78;
constexpr std::int32_t kChatMessages = 0xdc4;
constexpr std::int32_t kEntries = 0xde4;
constexpr std::int32_t kSelectedIndex = 0xe00;
constexpr std::int32_t kSelectedKey = 0xf28;
}  // namespace lm

// Watcom vector fields (watcom/vector_base.h).
namespace vec {
constexpr std::int32_t kVtable = 0x0;
constexpr std::int32_t kData = 0x8;
constexpr std::int32_t kCapacity = 0xc;
constexpr std::int32_t kLength = 0x14;
constexpr std::uint32_t kGroupBytes = 0x11c;
constexpr std::uint32_t kChatMessageBytes = 0x20;
constexpr int kSlotFind = 3;           // (value, mode, &index) -> found
}  // namespace vec

namespace dlg {
constexpr std::int32_t kVbPtr = 0x4;                  // the dialogs' vbptr (CScreenElement virtual base)
constexpr std::int32_t kLobbyDownloadDialog = 0x5e6c;  // CDownloadDialog*
constexpr std::int32_t kMainWindowCloseOnActivate = 0x24;
}  // namespace dlg

namespace kit = game::ui::kit;
using kit::kThis;

constexpr std::size_t kBlock = 0x200;          // vector blocks / groups (inside the buffer)
constexpr std::size_t kSecondVector = 0x100;   // a vector argument
constexpr std::size_t kDialogThis = 0x3000;    // CLobbyDialog: this + 0x5e6c lies here
constexpr std::size_t kDownloadDialog = 0x80;  // the download dialog it points to
constexpr std::int32_t kDisplacement = 0x40;
constexpr std::size_t kTextRecord = 0x2c00;    // a record's text (GetSelectedText)
constexpr std::size_t kTextChars = 0x2c40;     // its characters (count byte before)
constexpr std::size_t kTextResult = 0x2d00;    // GetSelectedText's result
constexpr std::size_t kNewBlock = 0x3100;      // what operator new returns (GetSelectedText)

// Callees return 0 in a third of the calls, else a hash of the call; the
// find slot (3 arguments) also writes a small index through its third.
std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    std::uint32_t hash = 0x9e3779b9u ^ call.callee;
    hash = hash * 31 + call.self;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = hash * 31 + call.args[i];
    }
    hash ^= hash >> 13;
    if (call.callee == kit::kVirtual3Id + 4 * vec::kSlotFind) {
        *reinterpret_cast<std::int32_t*>(raw[2]) = static_cast<std::int32_t>(hash % 7) - 1;
    }
    if (call.callee == callee::kOperatorNew) {
        return static_cast<std::uint32_t>(kit::Current().base + kNewBlock);
    }
    if (call.callee == callee::kSkipListFind && hash % 3 != 0) {
        // The record's text lies 0x10 before the found pointer.
        return static_cast<std::uint32_t>(kit::Current().base + kTextRecord + 0x10);
    }
    return hash % 3 == 0 ? 0 : hash;
}

std::uint32_t Arg(test::Rng& rng) {
    switch (rng.Below(4)) {
    case 0: return 0;
    case 1: return rng.Below(8);
    default: return rng.Next32();
    }
}

// A small vector at `offset` (vtable `table`), its block at kBlock (or
// none, unless `block`).
void SmallVector(test::Rng& rng, std::uint8_t* b, std::size_t offset, std::size_t table, std::uint32_t elementBytes,
                 bool block = false) {
    kit::Link(b, offset + vec::kVtable, table);
    if (block || rng.Below(4) != 0) {
        kit::Link(b, offset + vec::kData, kBlock);
    } else {
        kit::Put(b, offset + vec::kData, 0);
    }
    kit::Put(b, offset + vec::kCapacity, rng.Below(3));
    kit::Put(b, offset + vec::kLength, rng.Below(4));
    for (std::uint32_t i = 0; i < 4; ++i) {
        kit::FakeObject(b, kBlock + i * elementBytes);
    }
}

void ManagerSetup(test::Rng& rng, std::uint8_t* b) {
    kit::Put(b, kThis + lm::kSuspended, rng.Below(3) == 0 ? rng.Next32() : 0);
    kit::Put(b, kThis + lm::kState, rng.Below(8));
    b[kThis + lm::kGameFlag820] = static_cast<std::uint8_t>(rng.Below(2));
    b[kThis + lm::kGameFlag821] = static_cast<std::uint8_t>(rng.Below(3) == 0);
    kit::Put(b, kThis + lm::kStartMode, rng.Below(5));
    kit::Put(b, kThis + lm::kSelectedIndex, rng.Below(3) == 0 ? kNone : rng.Below(6) - 1);
    kit::Put(b, kThis + lm::kSelectedKey, rng.Below(2) == 0 ? kNone : rng.Next32());
    SmallVector(rng, b, kThis + lm::kGroupVector, kit::kVtable, vec::kGroupBytes);
}

// The entry vector: slot 3 (find) for GetSelectionPosition, slot 1 for the
// index check of FindSelectedEntry.
template <bool Find>
void EntriesSetup(test::Rng& rng, std::uint8_t* b) {
    ManagerSetup(rng, b);
    SmallVector(rng, b, kThis + lm::kEntries, Find ? kit::kVtable3 : kit::kVtable, 4, !Find);
    if (Find && rng.Below(3) == 0) {
        kit::Put(b, kThis + lm::kEntries + vec::kLength, rng.Next32());  // signed comparisons
    }
}

void ChatSetup(test::Rng& rng, std::uint8_t* b) {
    kit::Put(b, kThis + lm::kChatMessages + vec::kLength, rng.Below(4));
}

void NoSetup(test::Rng&, std::uint8_t*) {}

void DownloadSetup(test::Rng& rng, std::uint8_t* b) {
    if (rng.Below(4) == 0) {
        kit::Put(b, kDialogThis, 0);
        return;
    }
    kit::Link(b, kDialogThis, kDownloadDialog);
    kit::Link(b, kDownloadDialog, kit::kVbTables);
    kit::Put(b, kit::kVbTables + 4, kDisplacement);
    kit::FakeObject(b, kDownloadDialog + 4 + kDisplacement);
}

void VbSetup(test::Rng&, std::uint8_t* b) {
    kit::VbPtr(b, kThis + dlg::kVbPtr, kDisplacement, 0);
}

void RefreshSetup(test::Rng& rng, std::uint8_t* b) {
    SmallVector(rng, b, kSecondVector, kit::kVtable3, vec::kGroupBytes);
}

// The entries (block at kBlock) and the record's text: no buffer, or a
// shareable one (count 0..0x7f: the result shares it, so the buffer
// compares).
void SelectedTextSetup(test::Rng& rng, std::uint8_t* b) {
    EntriesSetup<false>(rng, b);
    const std::uint32_t length = rng.Below(16);
    b[kTextRecord] = static_cast<std::uint8_t>(rng.Next32());
    if (rng.Below(5) == 0) {
        kit::Put(b, kTextRecord + 4, 0);
        kit::Put(b, kTextRecord + 8, 0);
        kit::Put(b, kTextRecord + 12, 0);
    } else {
        kit::Link(b, kTextRecord + 4, kTextChars);
        kit::Put(b, kTextRecord + 8, length);
        kit::Put(b, kTextRecord + 12, length + rng.Below(8));
        static constexpr std::uint8_t kCounts[] = {0, 1, 9, 0x7f};  // (0xfd: the result would copy)
        b[kTextChars - 1] = kCounts[rng.Below(4)];
        for (std::uint32_t k = 0; k < length; ++k) {
            b[kTextChars + k] = static_cast<std::uint8_t>('a' + rng.Below(26));
        }
        b[kTextChars + length] = 0;
    }
}

void UnlinkSetup(test::Rng& rng, std::uint8_t* b) {
    ManagerSetup(rng, b);
    SmallVector(rng, b, kThis + lm::kGroupVector804, kit::kVtable, vec::kGroupBytes);
}

void MainWindowSetup(test::Rng& rng, std::uint8_t* b) {
    b[kThis + dlg::kMainWindowCloseOnActivate] = static_cast<std::uint8_t>(rng.Below(2));
}

// The TakeChatMessages temporaries' copy part: records the call and gives
// the target a block of three chat messages (fake vtables) or none.
std::uint32_t __fastcall FakeChatCopyPart(std::uintptr_t self, void*, std::uint32_t other) {
    const std::uint32_t eax = kit::Record(callee::kChatCopyPart, static_cast<std::uint32_t>(self), &other, 1);
    const std::uintptr_t base = kit::Current().base;
    Field<std::uint32_t>(self, vec::kData) = (eax & 1) != 0 ? static_cast<std::uint32_t>(base + kBlock) : 0;
    for (std::uint32_t i = 0; i < 3; ++i) {
        kit::FakeObject(reinterpret_cast<std::uint8_t*>(base), kBlock + i * vec::kChatMessageBytes);
    }
    return eax;
}

struct Members {
    Fn1 leaveState = static_cast<Fn1>(test::AnyFunction(&CLobbyManager_LeaveState));
    Fn0 position = reinterpret_cast<Fn0>(&CLobbyManager_GetSelectionPosition);
    FlagBitsFn flagBits = &Lobby_SetFlagBits;
    Fn0 canStart = reinterpret_cast<Fn0>(&CLobbyManager_CanStartGame);
    Fn1 unlink = static_cast<Fn1>(test::AnyFunction(&CLobbyManager_UnlinkGameGroups));
    SelectedTextFn selectedText = &CLobbyManager_GetSelectedText;
    Fn3 joinStateGroup = static_cast<Fn3>(test::AnyFunction(&CLobbyManager_JoinStateGroup));
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<callee::kGroupAssign, 1>()
        .This<callee::kGroupCopy, 1>()
        .This<callee::kGroupDefault, 0>()
        .This<callee::kGroupIsValid, 0>()
        .This<callee::kGroupClear, 0>()
        .This<callee::kGroupEquals, 1>()
        .This<callee::kGroupFlags, 0>()
        .This<callee::kGroupFind, 2>()
        .This<callee::kGroupBareResize, 1>()
        .This<callee::kJoinGroup, 2>()
        .This<callee::kLeaveGroup, 1>()
        .This<callee::kSendChatMessage, 2>()
        .This<callee::kSendGameStatus, 6>()
        .This<callee::kClientForward, 1>()
        .This<callee::kEnterState, 3>()
        .This<callee::kLeaveState, 1>()
        .This<callee::kReleaseGroup, 1>()
        .This<callee::kSetGroup, 3>()
        .This<callee::kSetOption, 2>()
        .This<callee::kIsSet, 0>()
        .This<callee::kChatBareResize, 1>()
        .Cdecl<callee::kOperatorDelete, 1>()
        .This<callee::kPtrVectorResize, 1>()
        .This<callee::kSkipListFind, 1>()
        .This<callee::kEditSetText, 1>()
        .This<callee::kFtpIsClosed, 0>()
        .This<callee::kFtpClose, 0>()
        .This<callee::kPostCommand, 2>()
        .This<callee::kSetImages, 4>()
        .This<callee::kDownloadResult, 0>()
        .This<callee::kSetLobbyPair, 2>()
        .This<callee::kAfterDownload, 0>()
        .This<callee::kReleaseCursorClip, 0>()
        .This<callee::kOnClose, 1>()
        .This<callee::kRemoveGroup, 2>()
        .This<callee::kGetMember4, 0>()
        .Cdecl<callee::kDebugLog, 3>()
        .This<callee::kSwitchGroup, 3>()
        .Fast<callee::kThrowAssert, 1>();
    test::PatchJump(callee::kChatCopyPart, reinterpret_cast<const void*>(&FakeChatCopyPart));

    auto on = [&](const char* name, auto setup, auto original, auto mine, std::uint32_t mask = 0xffffffffu) {
        kit::Compare(ctx, name, cases, setup, original, mine, mask, &Effect);
    };
    auto get0 = [&](const char* name, auto setup, Fn0 original, Fn0 mine, std::uint32_t mask = 0xffffffffu) {
        // Masked before the kit normalizes EAX (a value that looks like a
        // pointer into the buffer becomes an offset).
        on(
            name, setup, [&](std::uintptr_t base, test::Rng&) { return original(base + kThis, nullptr) & mask; },
            [&](std::uintptr_t base, test::Rng&) { return mine(base + kThis, nullptr) & mask; });
    };
    auto set1 = [&](const char* name, auto setup, Fn1 original, Fn1 mine) {
        on(
            name, setup, [&](std::uintptr_t base, test::Rng& r) { return original(base + kThis, nullptr, Arg(r)); },
            [&](std::uintptr_t base, test::Rng& r) { return mine(base + kThis, nullptr, Arg(r)); });
    };

    get0("ClearSuspended", ManagerSetup, static_cast<Fn0>(test::AnyFunction(Original_CLobbyManager_ClearSuspended)), static_cast<Fn0>(test::AnyFunction(&CLobbyManager_ClearSuspended)), 0);
    for (const bool sameGroup : {false, true}) {
        on(
            sameGroup ? "SetGroupSame" : "SetGroup", ManagerSetup,
            [&](std::uintptr_t base, test::Rng& r) {
                return reinterpret_cast<Fn3>(Original_CLobbyManager_SetGroup)(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, base + kBlock,
                                                       sameGroup ? base + kBlock : base + kSecondVector, Arg(r));
            },
            [&](std::uintptr_t base, test::Rng& r) {
                return reinterpret_cast<Fn3>(&CLobbyManager_SetGroup)(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, base + kBlock,
                                              sameGroup ? base + kBlock : base + kSecondVector, Arg(r));
            });
        on(
            sameGroup ? "SwitchGroupSame" : "SwitchGroup", ManagerSetup,
            [&](std::uintptr_t base, test::Rng& r) {
                return static_cast<Fn3>(test::AnyFunction(Original_CLobbyManager_SwitchGroup))(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, base + kSecondVector, base + kBlock,
                                                          Arg(r));
            },
            [&](std::uintptr_t base, test::Rng& r) {
                return static_cast<Fn3>(test::AnyFunction(&CLobbyManager_SwitchGroup))(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, base + kSecondVector, base + kBlock, Arg(r));
            });
    }
    on(
        "ReleaseGroup", ManagerSetup,
        [&](std::uintptr_t base, test::Rng&) { return static_cast<Fn1>(test::AnyFunction(Original_CLobbyManager_ReleaseGroup))(base + kThis, nullptr, base + kBlock); },
        [&](std::uintptr_t base, test::Rng&) { return static_cast<Fn1>(test::AnyFunction(&CLobbyManager_ReleaseGroup))(base + kThis, nullptr, base + kBlock); });
    on(
        "LeaveState", ManagerSetup,
        [&](std::uintptr_t base, test::Rng& r) { return Original_CLobbyManager_LeaveState(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, r.Below(8)); },
        [&](std::uintptr_t base, test::Rng& r) { return ours.leaveState(base + kThis, nullptr, r.Below(8)); });
    on(
        "ChangeState", ManagerSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t state = r.Below(8);
            const std::uint32_t a = Arg(r);
            return static_cast<Fn3>(test::AnyFunction(Original_CLobbyManager_ChangeState))(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, state, a, Arg(r));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t state = r.Below(8);
            const std::uint32_t a = Arg(r);
            return static_cast<Fn3>(test::AnyFunction(&CLobbyManager_ChangeState))(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, state, a, Arg(r));
        });
    on(
        "GetStateGroup", ManagerSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            return reinterpret_cast<Fn2>(Original_CLobbyManager_GetStateGroup)(base + kThis, nullptr, base + kBlock, r.Below(4));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return reinterpret_cast<Fn2>(&CLobbyManager_GetStateGroup)(base + kThis, nullptr, base + kBlock, r.Below(4));
        });
    set1("UnlinkGameGroups", UnlinkSetup, static_cast<Fn1>(test::AnyFunction(Original_CLobbyManager_UnlinkGameGroups)), ours.unlink);
    on(
        "JoinStateGroup", ManagerSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = Arg(r);
            const std::uint32_t group = r.Below(2) == 0 ? static_cast<std::uint32_t>(base + kBlock) : Arg(r);
            return static_cast<Fn3>(test::AnyFunction(Original_CLobbyManager_JoinStateGroup))(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, a, group, Arg(r)) & 0;  // EAX unused
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = Arg(r);
            const std::uint32_t group = r.Below(2) == 0 ? static_cast<std::uint32_t>(base + kBlock) : Arg(r);
            return ours.joinStateGroup(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, a, group, Arg(r)) & 0;
        });
    set1("SendGroupChat", ManagerSetup, static_cast<Fn1>(test::AnyFunction(Original_CLobbyManager_SendGroupChat)), static_cast<Fn1>(test::AnyFunction(&CLobbyManager_SendGroupChat)));
    on(
        "TakeChatMessages", ChatSetup,
        [&](std::uintptr_t base, test::Rng&) {
            return reinterpret_cast<Fn1>(Original_CLobbyManager_TakeChatMessages)(base + kThis, nullptr, base + kSecondVector);
        },
        [&](std::uintptr_t base, test::Rng&) {
            return reinterpret_cast<Fn1>(&CLobbyManager_TakeChatMessages)(base + kThis, nullptr, base + kSecondVector);
        });
    on(
        "SendGameStatus", ManagerSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = Arg(r), b = Arg(r), c = Arg(r), d = Arg(r);
            return Original_CLobbyManager_SendGameStatus(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, a, b, c, d, Arg(r));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = Arg(r), b = Arg(r), c = Arg(r), d = Arg(r);
            return CLobbyManager_SendGameStatus(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, a, b, c, d, Arg(r));
        });
    get0("CanToggleGameFlag", ManagerSetup, reinterpret_cast<Fn0>(Original_CLobbyManager_CanToggleGameFlag),
         reinterpret_cast<Fn0>(&CLobbyManager_CanToggleGameFlag));
    get0("CanStartGame", ManagerSetup, reinterpret_cast<Fn0>(Original_CLobbyManager_CanStartGame), ours.canStart, 0xff);
    set1("SetOptionMask", ManagerSetup, static_cast<Fn1>(test::AnyFunction(Original_CLobbyManager_SetOptionMask)), static_cast<Fn1>(test::AnyFunction(&CLobbyManager_SetOptionMask)));
    get0("GetSelectionPosition", EntriesSetup<true>, reinterpret_cast<Fn0>(Original_CLobbyManager_GetSelectionPosition), ours.position);
    get0("TakeSelectionChanged", ManagerSetup, reinterpret_cast<Fn0>(Original_CLobbyManager_TakeSelectionChanged),
         reinterpret_cast<Fn0>(&CLobbyManager_TakeSelectionChanged), 0xff);
    get0("FindSelectedEntry", EntriesSetup<false>, reinterpret_cast<Fn0>(Original_CLobbyManager_FindSelectedEntry),
         reinterpret_cast<Fn0>(&CLobbyManager_FindSelectedEntry), 0xff);
    on(
        "GetSelection", ManagerSetup,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_CLobbyManager_GetSelection(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr,
                                                       reinterpret_cast<std::uint32_t*>(base + kBlock),
                                                       reinterpret_cast<std::uint32_t*>(base + kBlock + 4));
        },
        [&](std::uintptr_t base, test::Rng&) {
            return CLobbyManager_GetSelection(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, reinterpret_cast<std::uint32_t*>(base + kBlock),
                                              reinterpret_cast<std::uint32_t*>(base + kBlock + 4));
        });
    on(
        "RefreshGroupFromVector", RefreshSetup,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_Lobby_RefreshGroupFromVector(reinterpret_cast<lobby::GroupVector*>(base + kSecondVector),
                                                         reinterpret_cast<lobby::Group*>(base + kThis));
        },
        [&](std::uintptr_t base, test::Rng&) { return Lobby_RefreshGroupFromVector(reinterpret_cast<lobby::GroupVector*>(base + kSecondVector),
                                                reinterpret_cast<lobby::Group*>(base + kThis)); });
    set1("SetNameText", NoSetup, static_cast<Fn1>(test::AnyFunction(Original_CCreatePlayerDialog_SetNameText)), static_cast<Fn1>(test::AnyFunction(&CCreatePlayerDialog_SetNameText)));
    set1("DownloadCancel", VbSetup, reinterpret_cast<Fn1>(Original_CDownloadDialog_Cancel), reinterpret_cast<Fn1>(&CDownloadDialog_Cancel));
    on(
        "SetFlagBits", NoSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t bits = r.Below(2) == 0 ? 1u << r.Below(32) : Arg(r);
            return Original_Lobby_SetFlagBits(reinterpret_cast<std::uint32_t*>(base + kThis), bits, r.Below(3));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t bits = r.Below(2) == 0 ? 1u << r.Below(32) : Arg(r);
            return ours.flagBits(reinterpret_cast<std::uint32_t*>(base + kThis), bits, r.Below(3));
        });
    on(
        "SetButtonPressed", NoSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = r.Below(3);
            return Original_Lobby_SetButtonPressed(a, r.Below(3), base + kThis);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = r.Below(3);
            return Lobby_SetButtonPressed(a, r.Below(3), base + kThis);
        });
    on(
        "CloseDownloadDialog", DownloadSetup,
        [&](std::uintptr_t base, test::Rng&) {
            Original_CLobbyDialog_CloseDownloadDialog(reinterpret_cast<CLobbyDialog*>(base + kDialogThis - dlg::kLobbyDownloadDialog), nullptr);
            return 0;  // EAX undefined without a dialog
        },
        [&](std::uintptr_t base, test::Rng&) {
            CLobbyDialog_CloseDownloadDialog(reinterpret_cast<CLobbyDialog*>(base + kDialogThis - dlg::kLobbyDownloadDialog), nullptr);
            return 0;
        });
    on(
        "SetActiveMode", MainWindowSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t mode = r.Below(3);
            return Original_CSiedlerMainWindow_SetActiveMode(reinterpret_cast<CSiedlerMainWindowFields*>(base + kThis), nullptr, mode, Arg(r));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t mode = r.Below(3);
            return CSiedlerMainWindow_SetActiveMode(reinterpret_cast<CSiedlerMainWindowFields*>(base + kThis), nullptr, mode, Arg(r));
        });
    test::UnpatchJump(callee::kChatCopyPart);
}

// GetSelectedText: the real index check 0x428ee0 (it allocates an empty
// vector's block itself) and string code; operator new hands out one block
// of the buffer (the local's destruction copies a shared text into a block
// and frees it).
void CompareSelectedText(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<callee::kPtrVectorResize, 1>()
        .This<callee::kSkipListFind, 1>()
        .Cdecl<callee::kOperatorNew, 1>()
        .Cdecl<callee::kOperatorDelete, 1>();
    kit::Compare(
        ctx, "GetSelectedText", cases, SelectedTextSetup,
        [&](std::uintptr_t base, test::Rng&) {
            auto* result = reinterpret_cast<msvc6::String*>(base + kTextResult);
            return static_cast<std::uint32_t>(
                reinterpret_cast<std::uintptr_t>(Original_CLobbyManager_GetSelectedText(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, result)));
        },
        [&](std::uintptr_t base, test::Rng&) {
            auto* result = reinterpret_cast<msvc6::String*>(base + kTextResult);
            return static_cast<std::uint32_t>(
                reinterpret_cast<std::uintptr_t>(ours.selectedText(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, result)));
        },
        0xffffffffu, &Effect);
}

// Wrong implementations (one per harness check).
std::uint32_t __fastcall WrongLeaveState(std::uintptr_t self, void* edx, std::uint32_t state) {
    CLobbyManager_LeaveState(reinterpret_cast<CLobbyManager*>(self), edx, state == kStateChat ? kStateGroups : state);
    return 0;
}
std::uint32_t __fastcall WrongPosition(std::uintptr_t self, void* edx) {
    return CLobbyManager_GetSelectionPosition(reinterpret_cast<CLobbyManager*>(self), edx) & ~4u;
}
std::uint32_t __stdcall WrongFlagBits(std::uint32_t* flags, std::uint32_t bits, std::uint32_t set) {
    *flags = set != 0 ? *flags | bits : *flags & ~bits;  // always written, no early return value
    return *flags;
}
std::uint32_t __fastcall WrongUnlink(std::uintptr_t self, void*, std::uint32_t) {
    // The ids logged in the other order.
    const std::uintptr_t groups = self + lm::kGroupVector804;
    for (std::uint32_t i = 0; i < Field<std::uint32_t>(groups, vec::kLength); ++i) {
        const std::int32_t index = static_cast<std::int32_t>(CheckIndex(*reinterpret_cast<lobby::GroupVector*>(groups), static_cast<std::int32_t>(i), callee::kGroupBareResize));
        const std::uintptr_t group = Field<std::uintptr_t>(groups, vec::kData) + index * vec::kGroupBytes;
        const std::uint32_t groupId = CallThis(callee::kGetMember4, group);
        const std::uint32_t gameId = CallThis(callee::kGetMember4, self + lm::kGameGroup);
        GameDebugLog(texts::kLobUnlink, groupId, gameId);
        CheckIndex(*reinterpret_cast<lobby::GroupVector*>(groups), static_cast<std::int32_t>(i), callee::kGroupBareResize);
        CallThis(callee::kRemoveGroup, Field<std::uintptr_t>(self, lm::kClient), group, self + lm::kGameGroup);
    }
    return CallThis(callee::kClientForward, Field<std::uintptr_t>(self, lm::kClient), 600000u);
}
msvc6::String* __fastcall WrongSelectedText(CLobbyManager* self, void* edx, msvc6::String* result) {
    self->selected_index = -1;  // as if nothing were selected
    return CLobbyManager_GetSelectedText(self, edx, result);
}
std::uint32_t __fastcall WrongJoinStateGroup(CLobbyManager* self, void* edx, std::uint32_t a, const lobby::Group* group,
                                             const msvc6::String* flag) {
    CLobbyManager_JoinStateGroup(self, edx, a, group, flag);
    const std::uint32_t eax = 0;
    if (self->suspended == 0 && self->state == kStateGameSetup) {
        self->selection_changed = 0;  // the selection not marked changed
    }
    return eax;
}
std::uint32_t __fastcall WrongCanStart(std::uintptr_t self, void* edx) {
    Field<std::uint8_t>(self, lm::kGameFlag821) = 0;  // ignores +0x821
    return CLobbyManager_CanStartGame(reinterpret_cast<CLobbyManager*>(self), edx);
}

}  // namespace

S3RE_TEST(LobbyManagerMembers_MatchOriginal) {
    CompareAll(ctx, Members{}, 400);
    CompareSelectedText(ctx, Members{}, 400);
}

S3RE_TEST(LobbyManagerMembers_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 7; ++k) {
        Members wrong;
        switch (k) {
        case 0: wrong.leaveState = &WrongLeaveState; break;
        case 1: wrong.position = &WrongPosition; break;
        case 2: wrong.flagBits = &WrongFlagBits; break;
        case 3: wrong.unlink = &WrongUnlink; break;
        case 4: wrong.selectedText = &WrongSelectedText; break;
        case 5: wrong.joinStateGroup = reinterpret_cast<Fn3>(&WrongJoinStateGroup); break;
        default: wrong.canStart = &WrongCanStart; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 100);
        CompareSelectedText(probe, wrong, 100);
        S3RE_EXPECT(probe.failures() > 0);
    }
}

// LobbyKeyedText: texts without a buffer or with one made by the game's
// string code, its count byte 0 (unshared), 1..0xfd (shared), 0xfe (too
// many to share) or 0xff (frozen). The original builds its record first
// (the text's count afterwards remembered, the record destroyed, the count
// restored), then ours. Compared: EAX, the key, the allocator byte (the low
// byte of the key's address: the same key for both), the text's fields,
// whether it shares the buffer, its characters and the count after.
namespace {

struct KeyedOutcome {
    LobbyKeyedText* eax;
    std::uint32_t key;
    std::uint8_t allocator;
    std::uint32_t len;
    std::uint32_t res;
    bool shared;
    bool hasBuffer;
    std::uint8_t sourceCount;
    char text[40];
};

KeyedOutcome RunKeyed(KeyedTextFn fn, LobbyKeyedText* record, const std::uint32_t* key, msvc6::String* text) {
    KeyedOutcome out{};
    out.eax = fn(record, nullptr, key, text);
    out.key = record->key;
    out.allocator = record->text.allocator;
    out.len = record->text.len;
    out.res = record->text.res;
    out.shared = record->text.ptr != nullptr && record->text.ptr == text->ptr;
    out.hasBuffer = record->text.ptr != nullptr;
    out.sourceCount = text->ptr != nullptr ? static_cast<std::uint8_t>(text->ptr[-1]) : 0;
    if (record->text.ptr != nullptr) {
        std::memcpy(out.text, record->text.ptr, record->text.len + 1 < 40 ? record->text.len + 1 : 40);
    }
    msvc6::String_Destroy(&record->text, nullptr);
    return out;
}

int CompareKeyedText(test::Context& ctx, KeyedTextFn ours, int cases) {
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        char chars[32];
        const std::uint32_t length = rng.Below(30);
        for (std::uint32_t k = 0; k < length; ++k) {
            chars[k] = static_cast<char>('a' + rng.Below(26));
        }
        msvc6::String text{};
        if (rng.Below(5) != 0) {
            msvc6::String_FromChars(&text, nullptr, chars, length);
        }
        static constexpr std::uint8_t kCounts[] = {0, 1, 7, 0xfd, 0xfe, 0xff};
        const std::uint8_t count = kCounts[rng.Below(6)];
        if (text.ptr != nullptr) {
            text.ptr[-1] = static_cast<char>(count);
        }
        const std::uint32_t key = rng.Next32();
        LobbyKeyedText a{}, b{};
        rng.Fill(&a, sizeof(a));
        b = a;
        const KeyedOutcome x = RunKeyed(Original_LobbyKeyedText_Construct, &a, &key, &text);
        if (text.ptr != nullptr) {
            text.ptr[-1] = static_cast<char>(count);
        }
        const KeyedOutcome y = RunKeyed(ours, &b, &key, &text);
        bool same = S3RE_EXPECT(x.eax == &a && y.eax == &b);
        same &= S3RE_EXPECT_EQ(x.key, y.key);
        same &= S3RE_EXPECT_EQ(x.allocator, y.allocator);
        same &= S3RE_EXPECT_EQ(x.len, y.len);
        same &= S3RE_EXPECT_EQ(x.res, y.res);
        same &= S3RE_EXPECT_EQ(x.shared, y.shared);
        same &= S3RE_EXPECT_EQ(x.hasBuffer, y.hasBuffer);
        same &= S3RE_EXPECT_EQ(x.sourceCount, y.sourceCount);
        same &= S3RE_EXPECT_MEM_EQ(x.text, y.text, sizeof(x.text));
        if (text.ptr != nullptr) {
            text.ptr[-1] = 0;
        }
        msvc6::String_Destroy(&text, nullptr);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (length %u, count %u)", i, length, count);
            ++failures;
        }
    }
    return failures;
}

// Wrong: never shares the buffer.
LobbyKeyedText* __fastcall WrongKeyedText(LobbyKeyedText* self, void*, const std::uint32_t* key,
                                          const msvc6::String* text) {
    self->key = *key;
    self->text.allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(key));
    msvc6::detail::Clear(&self->text);
    msvc6::String_AssignChars(&self->text, nullptr, msvc6::detail::CStr(text), text->len);
    return self;
}

}  // namespace

S3RE_TEST(LobbyKeyedText_MatchOriginal) {
    CompareKeyedText(ctx, &LobbyKeyedText_Construct, 2000);
}

S3RE_TEST(LobbyKeyedText_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareKeyedText(probe, &WrongKeyedText, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

namespace s3re::game::ui {

// Purpose: Reads the dword at +8 of an object (the same code serves several
// classes), e.g. the lobby code's list counts and an exception's text.
std::uint32_t __fastcall Folded_GetMember8(const void* self, void*) {
    std::uint32_t value;
    std::memcpy(&value, static_cast<const std::uint8_t*>(self) + 8, sizeof(value));  // raw-ok: folded getter
    return value;
}

using GetMember8Fn = decltype(&Folded_GetMember8);
S3RE_HOOK(0x00451100, Folded_GetMember8, GetMember8Fn, Original_Folded_GetMember8, Folded_GetMember8);

#if S3RE_WITH_TESTS
namespace {

int CompareGetMember8(test::Context& ctx, GetMember8Fn ours, int cases) {
    int failures = 0;
    std::uint8_t object[16];
    for (int i = 0; i < cases && failures < 3; ++i) {
        ctx.rng().Fill(object, sizeof(object));
        if (!S3RE_EXPECT_EQ(Original_Folded_GetMember8(object, nullptr), ours(object, nullptr))) {
            ++failures;
        }
    }
    return failures;
}

std::uint32_t __fastcall WrongGetMember8(const void* self, void*) {
    std::uint32_t value;
    std::memcpy(&value, static_cast<const std::uint8_t*>(self) + 4, sizeof(value));  // raw-ok: wrong on purpose
    return value;
}

}  // namespace

S3RE_TEST(FoldedGetMember8_MatchOriginal) {
    CompareGetMember8(ctx, &Folded_GetMember8, 1000);
}

S3RE_TEST(FoldedGetMember8_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareGetMember8(probe, &WrongGetMember8, 50) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

namespace s3re::game::ui {

// ---- CLobbyManager::MoveSelection 0x457330 (lobbydialogs-r17)
//
//   0x00457330 MoveSelection                   (direction) ret 4: moves the
//              selection in the entry list (+0xde4) one entry up (1), down
//              (2) or to the last entry (4); other values: the assertion
//              "Invalid direction" (LobbyManager.cpp line 0x3b8). The current
//              position is the selected key's (+0xf28) index in the entries
//              (vector find, -1 when missing or empty) or, without a key, the
//              selected index +0xe00. Then the entry at the selected index
//              (inline index check) is looked up in the skip list +0xe04:
//              missing -> the new key is stored in +0xf28 (EAX the key);
//              found -> +0xe00 = the new key's index in the entries (-1 when
//              missing), +0xf2c = 1 (EAX the index). Callers ignore EAX.
//
// Known difference (docs/reimplementation_notes.md, "Uninitialized stack
// data in general"): when the move is impossible (up at the first entry,
// down at the last, or after the assertion's stub returned), the original
// never writes its local `key` and then stores that stack dword into +0xf28
// or searches the entries for it. Ours uses 0 there. The lobby dialog's
// scroll buttons call it only when GetSelectionPosition 0x457570 says the
// move is possible (flags 1 / 2 / 4), so the garbage path is not reached in
// practice; even then it only changes the lobby list's selection (UI state,
// not the simulation). The in-process test scrubs the stack and the emulator
// starts with a zeroed stack, so both compare that path too.

namespace {

enum MoveDirection : std::uint32_t {
    kMoveUp = 1,
    kMoveDown = 2,
    kMoveToLast = 4,
};
constexpr std::int32_t kInvalidDirectionLine = 0x3b8;
S3RE_CODE_CONSTANT std::uint32_t kEntriesBareResize = S3RE_CODE(0x00437fe0, PtrVector_ResizeClampLength);  // watcom::PtrVector::resize_437fe0

std::uint32_t FindEntry(watcom::PtrVector& entries, const void* value, std::int32_t* index) {
    return watcom::VectorAt(Address(&entries)).Find(value, 1, index);
}

// The inline index check of MoveSelection (0x4573f6.., 0x45748c..): an
// index outside 0..length-1 becomes 0 or length-1 (with a call of the empty
// function 0x59f200); an empty vector gets a block of one element (bare
// resize 0x437fe0 when it has none; if that fails, index 0 as it is) and
// one default element (slot 1, length 1).
template <typename Vector>
std::int32_t ClampedIndex(Vector& vector, std::int32_t index, std::uint32_t bareResize) {
    const auto last = static_cast<std::int32_t>(vector.length - 1);
    if (index >= 0 && index <= last) {
        return index;
    }
    const std::uint32_t address = Address(&vector);
    if (vector.length != 0) {
        CallThis(callee::kNoOp, address);
        return index < 0 ? 0 : last;
    }
    CallThis(callee::kNoOp, address);
    CallThis(callee::kNoOp, address);
    if (vector.capacity == 0 && CallThis(bareResize, address, 1u) == 0) {
        return 0;
    }
    watcom::VectorAt(address).LengthChanged(0);
    vector.length = 1;
    return 0;
}

}  // namespace

// Purpose: Moves the lobby list's selection one entry up, one down or to
// the last entry (the list's scroll buttons, probably also the arrow keys).
void __fastcall CLobbyManager_MoveSelection(CLobbyManager* self, void*, std::uint32_t direction) {
    watcom::PtrVector& entries = self->entries;
    std::uint32_t key = 0;  // uninitialized in the original (see above)

    // 0x457336..0x457386: the current position.
    std::int32_t current;
    if (self->selected_key != -1) {
        std::int32_t found = 0;
        if (entries.length != 0 &&
            FindEntry(entries, &self->selected_key, &found) != 0) {
            current = found;
        } else {
            current = -1;
        }
    } else {
        current = self->selected_index;
    }

    // 0x45738b..0x457487: the new entry's key.
    switch (direction) {
    case kMoveDown:
        if (static_cast<std::uint32_t>(current + 1) < entries.length) {
            const std::uint32_t index = entries.Index(current + 1);
            key = entries.data[index];
        }
        break;
    case kMoveUp:
        if (current > 0) {
            const std::uint32_t index = entries.Index(current - 1);
            key = entries.data[index];
        }
        break;
    case kMoveToLast: {
        const std::int32_t index =
            ClampedIndex(entries, static_cast<std::int32_t>(entries.length - 1), kEntriesBareResize);
        key = entries.data[index];
        break;
    }
    default: {
        using AssertFn = std::uint32_t(__fastcall*)(const char* expression, const char* file, std::int32_t line);
        S3RE_CALL(callee::kThrowAssert, Win32_ThrowAssertmentFailed)(texts::kInvalidDirection, texts::kLobbyManagerFile,
                                                                     kInvalidDirectionLine);
        break;
    }
    }

    // 0x45748c..0x45750f: is the selected entry in the skip list?
    const std::int32_t selected = ClampedIndex(entries, self->selected_index, kEntriesBareResize);
    self->texts.lookup_key = entries.data[selected];
    if (watcom::SkipListOf(&self->texts)->BaseFind(&self->texts.lookup_key) == nullptr) {
        self->selected_key = key;
        return;
    }
    // 0x457526..0x457567: select the new key's index.
    std::int32_t found = 0;
    std::int32_t index = -1;
    if (entries.length != 0 && FindEntry(entries, &key, &found) != 0) {
        index = found;
    }
    self->selected_index = index;
    self->selection_changed = 1;
}

S3RE_HOOK(0x00457330, CLobbyManager_MoveSelection,decltype(&CLobbyManager_MoveSelection), Original_CLobbyManager_MoveSelection,
          CLobbyManager_MoveSelection);

#if S3RE_WITH_TESTS
namespace {

constexpr std::size_t kEntryVtable = 0x3b00;  // slot 1 the kit's, slot 3 FakeEntryFind

// The entries' find (value*, mode, index*): recorded with the value by
// contents (it lies in the caller's frame), effect as the kit's slot 3.
std::uint32_t __fastcall FakeEntryFind(std::uintptr_t self, void*, const std::uint32_t* value, std::uint32_t mode,
                                       std::int32_t* index) {
    const std::uint32_t args[4] = {reinterpret_cast<std::uint32_t>(value), mode, reinterpret_cast<std::uint32_t>(index),
                                   *value};
    return kit::Record(kit::kVirtual3Id + 4 * vec::kSlotFind, static_cast<std::uint32_t>(self), args, 4, false);
}

void MoveSelectionSetup(test::Rng& rng, std::uint8_t* b) {
    ManagerSetup(rng, b);
    SmallVector(rng, b, kThis + lm::kEntries, kEntryVtable, 4, true);
    std::uint32_t slot1;
    std::memcpy(&slot1, b + kit::kVtable + 4, 4);
    kit::Put(b, kEntryVtable + 4, slot1);
    kit::Put(b, kEntryVtable + 4 * vec::kSlotFind, reinterpret_cast<std::uint32_t>(&FakeEntryFind));
    // At most 4 entries: the real index check 0x428ee0 clamps to the length
    // and the keys are read from the block.
    kit::Put(b, kThis + lm::kEntries + vec::kLength, rng.Below(5));
    for (std::uint32_t i = 0; i < 4; ++i) {
        kit::Put(b, kBlock + 4 * i, rng.Below(3) == 0 ? i : rng.Next32());  // the entry keys
    }
}

// Clears the stack below the caller, so that the original's uninitialized
// key is 0 as ours.
__declspec(noinline) void ScrubMoveStack() {
    volatile std::uint8_t area[4096];
    for (std::size_t i = 0; i < sizeof(area); ++i) {
        area[i] = 0;
    }
}

std::uint32_t Direction(test::Rng& rng) {
    static constexpr std::uint32_t kDirections[] = {1, 2, 4, 1, 2, 4, 0, 3};
    return kDirections[rng.Below(8)];
}

int CompareMoveSelection(test::Context& ctx, Fn1 ours, int cases) {
    kit::Stubs stubs;
    stubs.This<callee::kPtrVectorResize, 1>()
        .This<kEntriesBareResize, 1>()
        .This<callee::kSkipListFind, 1>()
        .This<callee::kNoOp, 0>()
        .Cdecl<callee::kOperatorNew, 1>()
        .Cdecl<callee::kOperatorDelete, 1>()
        .Fast<callee::kThrowAssert, 1>();
    const bool ok = kit::Compare(
        ctx, "MoveSelection", cases, MoveSelectionSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t direction = Direction(r);
            ScrubMoveStack();
            return (Original_CLobbyManager_MoveSelection(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, direction), 0u);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t direction = Direction(r);
            ScrubMoveStack();
            return ours(base + kThis, nullptr, direction);
        },
        0xffffffffu, &Effect);
    return ok ? 0 : 1;
}

// Wrong: "down" stops one entry early.
std::uint32_t __fastcall WrongMoveSelection(CLobbyManager* self, void* edx, std::uint32_t direction) {
    if (direction == kMoveDown &&
        self->selected_index + 2 == static_cast<std::int32_t>(self->entries.length)) {
        direction = 0;
    }
    CLobbyManager_MoveSelection(self, edx, direction);
    return 0;
}

}  // namespace

S3RE_TEST(LobbyMoveSelection_MatchOriginal) {
    CompareMoveSelection(ctx, static_cast<Fn1>(test::AnyFunction(&CLobbyManager_MoveSelection)), 3000);
}

S3RE_TEST(LobbyMoveSelection_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareMoveSelection(probe, reinterpret_cast<Fn1>(&WrongMoveSelection), 3000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

namespace s3re::game::ui {

// ---- CLobbyManager::GetSelectedStrings 0x457790 (lobbydialogs-r17)
//
//   0x00457790 GetSelectedStrings              (result) ret 4: hidden result
//              WCValOrderedVector<String>. A local string vector (0x414510,
//              capacity 10, grow 5); when an entry is selected (+0xe00 != -1)
//              and its key (index through 0x428ee0) is in the skip list
//              +0xe90 (search key +0xe90+0x78, base_find 0x60bab0, done
//              twice), the local becomes a copy of the found record's string
//              vector (found pointer - 0x1c; the inline operator=: resize(0)
//              0x40a580, base copy 0x40a380, grow and length). *result is
//              built from it (0x428c10 capacity 0, assign 0x44cf10), then the
//              local destroyed inline (bare-base vtable, the strings' deleting
//              destructors 0x44e300(0) over `filled`, operator delete). EAX =
//              result. Unwinding (EH map 0x6738d0, handler 0x638cdf): the
//              local (state 1, ~WCValOrderedVector<String> 0x409d50), the
//              result while assigned (2, 0x40a280), the local's base part
//              while it is destroyed inline (3, 0x423a10) and then the
//              built result (0, 0x409d50); ours: framework::UndoOnUnwind
//              per state (c5).

namespace {

constexpr std::int32_t kStringsBeforeFound = 0x1c;
S3RE_CODE_CONSTANT std::uint32_t kStringVectorConstruct = S3RE_CODE(0x00414510, VectorConstructor_414510);  // WCVectorBase<String>(capacity, grow)
S3RE_CODE_CONSTANT std::uint32_t kStringVectorResize = S3RE_CODE(0x0040a580, StringVector_Resize);     // WCValVector<String>::resize
S3RE_CODE_CONSTANT std::uint32_t kStringVectorCopy = S3RE_CODE(0x0040a380, StringVector_BaseCopy);       // WCBareVectorBase<String>::base_copy
S3RE_CODE_CONSTANT std::uint32_t kStringVectorBare = S3RE_CODE(0x00428c10, BareVectorConstructor_428c10);       // WCBareVectorBase<String>(capacity)
S3RE_CODE_CONSTANT std::uint32_t kStringVectorAssign = S3RE_CODE(0x0044cf10, LobbyStringVector_Assign_44cf10);     // WCValVector<String>::assign
S3RE_CODE_CONSTANT std::uint32_t kStringDelete = S3RE_CODE(0x0044e300, ScalarDeletingDestructor_44e300);           // String scalar deleting destructor
S3RE_CODE_CONSTANT std::uint32_t kOrderedStringsDestroy = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);  // ~WCValOrderedVector<String> (unwinding)
S3RE_CODE_CONSTANT std::uint32_t kBareStringsDestroy = S3RE_CODE(0x0040a280, StringVectorDestructor_40a280);     // ~WCBareVectorBase<String> (unwinding)
S3RE_CODE_CONSTANT std::uint32_t kVectorBaseDestroy = S3RE_CODE(0x00423a10, WCSkipNonTempBase_Destroy);      // the vectors' empty base destructor (unwinding)
constexpr std::uint32_t kStringBytes = 16;
constexpr std::uint32_t kLocalCapacity = 10;
constexpr std::uint32_t kLocalGrow = 5;

// The selected entry's key looked up in the skip list +0xe90.
std::uint32_t FindSelectedStrings(CLobbyManager* self) {
    const std::uint32_t index = self->entries.Index(self->selected_index);
    self->text_lists.lookup_key = self->entries.data[index];
    return static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(watcom::SkipListOf(&self->text_lists)->BaseFind(&self->text_lists.lookup_key)));
}

}  // namespace

// Purpose: Gives a copy of the string list stored for the lobby list's
// selected entry (probably the selected group's or player's details),
// empty when nothing is selected.
watcom::VectorBase* __fastcall CLobbyManager_GetSelectedStrings(CLobbyManager* self, void*,
                                                                watcom::VectorBase* result) {
    watcom::VectorBase local{};
    S3RE_CALL(kStringVectorConstruct, watcom::VectorConstructor_414510)(&local, nullptr, kLocalCapacity, kLocalGrow);
    local.vtable = vtables::kWCValOrderedVector_String;
    framework::UndoOnUnwind(  // state 1
        [&] {
            if (self->selected_index != -1 && FindSelectedStrings(self) != 0) {
                const std::uint32_t found = FindSelectedStrings(self);
                std::uint32_t source = 0;
                if (found != 0) {
                    source = found - kStringsBeforeFound;
                } else {
                    CallThis(callee::kNoOp, Address(&self->text_lists));
                }
                // 0x457844: the inline operator= (its self check never holds).
                if (Address(&local) != source) {
                    if (S3RE_CALL(kStringVectorResize, watcom::StringVector_Resize)(reinterpret_cast<s3re::watcom::PtrVector*>(&local), nullptr, 0u) != 0 && local.length != 0) {
                        local.length = 0;
                    }
                    S3RE_CALL(kStringVectorCopy, watcom::StringVector_BaseCopy)(&local, nullptr, reinterpret_cast<const s3re::watcom::VectorBase*>(source));
                    const auto* from = reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(source));
                    local.grow = from->grow;
                    local.length = local.data != 0 ? from->length : 0;
                }
            }
            // 0x45788a: the result.
            S3RE_CALL(kStringVectorBare, watcom::BareVectorConstructor_428c10)(result, nullptr, 0u);
            result->length = 0;
            result->grow = 0;
            framework::UndoOnUnwind(  // state 2
                [&] {
                    result->vtable = vtables::kWCValOrderedVector_String;
                    S3RE_CALL(kStringVectorAssign, watcom::LobbyStringVector_Assign_44cf10)(result, nullptr, &local);
                },
                [&] { S3RE_CALL(kBareStringsDestroy, watcom::StringVectorDestructor_40a280)(result, nullptr); });
        },
        [&] { S3RE_CALL(kOrderedStringsDestroy, watcom::StringVectorDestructor_409d50)(&local, nullptr); });
    framework::UndoOnUnwind(  // state 0 (the result built)
        [&] {
            framework::UndoOnUnwind(  // state 3
                [&] {
                    // 0x4578bb: the local's destructor, inline.
                    local.vtable = vtables::kWCBareVectorBase_String;
                    if (local.data != 0) {
                        CallThis(callee::kNoOp, Address(&local));
                        for (std::int32_t i = 0; i < local.filled; ++i) {
                            S3RE_CALL(kStringDelete, msvc6::ScalarDeletingDestructor_44e300)(local.data + static_cast<std::uint32_t>(i) * kStringBytes, nullptr, 0u);
                        }
                        CallCdecl(callee::kOperatorDelete, local.data);
                    }
                },
                [&] { S3RE_CALL(kVectorBaseDestroy, watcom::WCSkipNonTempBase_Destroy)(reinterpret_cast<std::uint32_t*>(&local), nullptr); });
        },
        [&] { S3RE_CALL(kOrderedStringsDestroy, watcom::StringVectorDestructor_409d50)(result, nullptr); });
    return result;
}

using StringsFn = watcom::VectorBase*(__fastcall*)(CLobbyManager* self, void* edx, watcom::VectorBase* result);
S3RE_HOOK(0x00457790, CLobbyManager_GetSelectedStrings, decltype(&CLobbyManager_GetSelectedStrings), Original_CLobbyManager_GetSelectedStrings,
          CLobbyManager_GetSelectedStrings);

#if S3RE_WITH_TESTS
namespace {

constexpr std::size_t kStringsResult = 0x2d00;   // the result vector
constexpr std::size_t kStringsRecord = 0x2c00;   // found - 0x1c: the record's string vector

// The local's constructor: records the call and gives the vector a block
// of strings (at kBlock, `filled` 0..3) or none.
std::uint32_t __fastcall FakeStringVectorConstruct(watcom::VectorBase* self, void*, std::uint32_t capacity,
                                                   std::uint32_t grow) {
    const std::uint32_t args[2] = {capacity, grow};
    const std::uint32_t eax = kit::Record(kStringVectorConstruct, reinterpret_cast<std::uintptr_t>(self), args, 2);
    auto* vector = self;
    vector->data = (eax & 1) != 0 ? static_cast<std::uint32_t>(kit::Current().base + kBlock) : 0;
    vector->filled = static_cast<std::int32_t>(eax >> 1) % 4;
    return eax;
}

// The base copy: gives the local a block or none (as a real copy would).
std::uint32_t __fastcall FakeStringVectorCopy(watcom::VectorBase* self, void*, std::uint32_t other) {
    const std::uint32_t eax = kit::Record(kStringVectorCopy, reinterpret_cast<std::uintptr_t>(self), &other, 1);
    auto* vector = self;
    vector->data = (eax & 2) != 0 ? static_cast<std::uint32_t>(kit::Current().base + kBlock) : 0;
    return eax;
}

// The skip list's find: null in a third of the calls, else the record
// (its string vector 0x1c before the found pointer).
std::uint32_t StringsEffect(const kit::Call& call, const std::uint32_t* raw) {
    if (call.callee == callee::kSkipListFind) {
        // Both finds of one run search the same key: the same answer (a
        // second null would crash the original as ours).
        std::uint32_t hash = 0x9e3779b9u ^ call.args[0];
        hash = hash * 31 + *reinterpret_cast<const std::uint32_t*>(raw[0]);
        if (hash % 3 == 0) {
            return 0;
        }
        return static_cast<std::uint32_t>(kit::Current().base + kStringsRecord + kStringsBeforeFound);
    }
    return Effect(call, raw);
}

void StringsSetup(test::Rng& rng, std::uint8_t* b) {
    EntriesSetup<false>(rng, b);
    kit::Put(b, kStringsRecord + 0x14, rng.Below(5));     // length
    kit::Put(b, kStringsRecord + 0x18, rng.Below(9));     // grow
}

int CompareSelectedStrings(test::Context& ctx, StringsFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<callee::kPtrVectorResize, 1>()
        .This<callee::kSkipListFind, 1>()
        .This<callee::kNoOp, 0>()
        .This<kStringVectorResize, 1>()
        .This<kStringVectorBare, 1>()
        .This<kStringVectorAssign, 1>()
        .This<kStringDelete, 1>()
        .Cdecl<callee::kOperatorNew, 1>()
        .Cdecl<callee::kOperatorDelete, 1>();
    test::PatchJump(kStringVectorConstruct, reinterpret_cast<const void*>(&FakeStringVectorConstruct));
    test::PatchJump(kStringVectorCopy, reinterpret_cast<const void*>(&FakeStringVectorCopy));
    const bool ok = kit::Compare(
        ctx, "GetSelectedStrings", cases, StringsSetup,
        [&](std::uintptr_t base, test::Rng&) {
            auto* result = reinterpret_cast<watcom::VectorBase*>(base + kStringsResult);
            ScrubMoveStack();
            return Address(Original_CLobbyManager_GetSelectedStrings(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, result));
        },
        [&](std::uintptr_t base, test::Rng&) {
            auto* result = reinterpret_cast<watcom::VectorBase*>(base + kStringsResult);
            ScrubMoveStack();
            return Address(ours(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, result));
        },
        0xffffffffu, &StringsEffect);
    test::UnpatchJump(kStringVectorConstruct);
    test::UnpatchJump(kStringVectorCopy);
    return ok ? 0 : 1;
}

// Wrong: the copy keeps the local's grow.
watcom::VectorBase* __fastcall WrongSelectedStrings(CLobbyManager* self, void* edx, watcom::VectorBase* result) {
    watcom::VectorBase* r = CLobbyManager_GetSelectedStrings(self, edx, result);
    if (self->selected_index != -1) {
        r->grow ^= 1;
    }
    return r;
}

}  // namespace

S3RE_TEST(LobbySelectedStrings_MatchOriginal) {
    CompareSelectedStrings(ctx, &CLobbyManager_GetSelectedStrings, 3000);
}

S3RE_TEST(LobbySelectedStrings_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareSelectedStrings(probe, &WrongSelectedStrings, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

namespace s3re::game::ui {

// ---- CLobbyManager::MergeGroupLists 0x4570f0 (lobbydialogs-r17)
//
//   0x004570f0 MergeGroupLists                 (result) ret 4: hidden result
//              WCValSortedVector<CGroup>. A local sorted group vector
//              (0x458500, capacity 10, grow 5); for each group of the vector
//              +0x6c8 (index check 0x44d600) every element of its vector +0xb8
//              (CGroup::GetGroups 0x5db540, re-read per element; inline
//              index check with the bare resize 0x44e400) is inserted into the
//              local at its sorted place (the local's find slot 3 with mode 3
//              when it is not empty, then insertAt 0x4591f0). *result is built
//              from the local (0x4586f0 capacity 0, copy part 0x44e5b0, grow
//              and length), then the local destroyed inline (bare-base vtable,
//              the groups' virtual deleting destructors (0) over `filled`,
//              operator delete). EAX = result. Unwinding (EH map 0x673858,
//              handler 0x638c5f), as GetSelectedStrings: the local (state
//              1, ~WCValSortedVector<CGroup> 0x44c580), the result while
//              copied (2, 0x458980), the local's base part while destroyed
//              inline (3, 0x423a10), then the built result (0, 0x44c580);
//              ours: framework::UndoOnUnwind per state (c5).

namespace {

S3RE_CODE_CONSTANT std::uint32_t kGroupVectorConstruct = S3RE_CODE(0x00458500, VectorConstructor_458500);  // WCVectorBase<CGroup>(capacity, grow)
S3RE_CODE_CONSTANT std::uint32_t kGroupIndexCheck = S3RE_CODE(0x0044d600, LobbyGroupVector_FixIndex);       // WCValOrderedVector<CGroup>::base_index_check
S3RE_CODE_CONSTANT std::uint32_t kGroupGetVectorB8 = S3RE_CODE(0x005db540, LobbyClient_CGroup_GetGroups);      // CGroup::GetGroups
S3RE_CODE_CONSTANT std::uint32_t kGroupResize = S3RE_CODE(0x0044e400, LobbyGroupVector_Resize);           // WCValVector<CGroup>::resize
S3RE_CODE_CONSTANT std::uint32_t kGroupInsertAt = S3RE_CODE(0x004591f0, LobbyGroupVector_InsertAt);         // WCValOrderedVector<CGroup>::insertAt
S3RE_CODE_CONSTANT std::uint32_t kGroupBareVector = S3RE_CODE(0x004586f0, BareVectorConstructor_4586f0);       // WCBareVectorBase<CGroup>(capacity)
S3RE_CODE_CONSTANT std::uint32_t kGroupCopyPart = S3RE_CODE(0x0044e5b0, LobbyGroupVector_CopyPart);         // WCValVector<CGroup>::base_construct
constexpr std::uint32_t kGroupSortedFind = 0x0044d730;       // slot 3 of the sorted vector: base_find_with_index
constexpr std::uint32_t kFindInsertPlace = 3;
S3RE_CODE_CONSTANT std::uint32_t kSortedGroupsDestroy = S3RE_CODE(0x0044c580, ElementVectorDestructor_44c580);  // ~WCValSortedVector<CGroup> (unwinding)
S3RE_CODE_CONSTANT std::uint32_t kBareGroupsDestroy = S3RE_CODE(0x00458980, ElementVectorDestructor_458980);    // ~WCBareVectorBase<CGroup> (unwinding)

// Group i's own group vector (+0xb8).
lobby::GroupVector& GroupSubList(lobby::GroupVector& groups, std::uint32_t i) {
    const std::uint32_t index = groups.FixIndex(i);
    return *(groups.Elements() + index)->GetGroups();
}

}  // namespace

// Purpose: Gives one sorted list of the groups listed under all groups of
// the lobby's group list (probably the games or players of every channel).
lobby::GroupVector* __fastcall CLobbyManager_MergeGroupLists(CLobbyManager* self, void*, lobby::GroupVector* result) {
    lobby::GroupVector local{};
    S3RE_CALL(kGroupVectorConstruct, watcom::VectorConstructor_458500)(&local, nullptr, kLocalCapacity, kLocalGrow);
    local.vtable = vtables::kWCValSortedVector_CGroup;
    framework::UndoOnUnwind(  // state 1
        [&] {
            lobby::GroupVector& groups = self->zone_groups;
            for (std::uint32_t i = 0; i < groups.length; ++i) {
                if (GroupSubList(groups, i).length == 0) {
                    continue;
                }
                std::uint32_t j = 0;
                do {
                    lobby::GroupVector& sub = GroupSubList(groups, i);
                    const std::int32_t k = ClampedIndex(sub, static_cast<std::int32_t>(j), kGroupResize);
                    const lobby::Group* const element = sub.Elements() + k;
                    std::int32_t place = 0;
                    if (local.length != 0) {
                        local.Virtual().Find(element, kFindInsertPlace, &place);
                    }
                    local.InsertAt(place, element);
                    ++j;
                } while (j < GroupSubList(groups, i).length);
            }
            // 0x457278: the result.
            S3RE_CALL(kGroupBareVector, watcom::BareVectorConstructor_4586f0)(result, nullptr, 0u);
            result->length = 0;
            result->grow = 0;
            framework::UndoOnUnwind(  // state 2
                [&] {
                    result->vtable = vtables::kWCValSortedVector_CGroup;
                    S3RE_CALL(kGroupCopyPart, watcom::LobbyGroupVector_CopyPart)(result, nullptr, &local);
                },
                [&] { S3RE_CALL(kBareGroupsDestroy, watcom::ElementVectorDestructor_458980)(result, nullptr); });
            result->grow = local.grow;
            result->length = result->data != 0 ? local.length : 0;
        },
        [&] { S3RE_CALL(kSortedGroupsDestroy, watcom::ElementVectorDestructor_44c580)(&local, nullptr); });
    framework::UndoOnUnwind(  // state 0 (the result built)
        [&] {
            framework::UndoOnUnwind(  // state 3
                [&] {
                    // 0x4572c2: the local's destructor, inline.
                    local.vtable = vtables::kWCBareVectorBase_CGroup;
                    if (local.data != 0) {
                        CallThis(callee::kNoOp, Address(&local));
                        for (std::int32_t b = 0; b < local.filled; ++b) {
                            using DeleteFn = std::uint32_t(__fastcall*)(lobby::Group*, void*, std::uint32_t);
                            lobby::Group* const group = local.Elements() + b;
                            (*reinterpret_cast<DeleteFn*>(group->vtable))(group, nullptr, 0);
                        }
                        CallCdecl(callee::kOperatorDelete, local.data);
                    }
                },
                [&] { S3RE_CALL(kVectorBaseDestroy, watcom::WCSkipNonTempBase_Destroy)(reinterpret_cast<std::uint32_t*>(&local), nullptr); });
        },
        [&] { S3RE_CALL(kSortedGroupsDestroy, watcom::ElementVectorDestructor_44c580)(result, nullptr); });
    return result;
}

S3RE_HOOK(0x004570f0, CLobbyManager_MergeGroupLists, decltype(&CLobbyManager_MergeGroupLists), Original_CLobbyManager_MergeGroupLists,
          CLobbyManager_MergeGroupLists);

#if S3RE_WITH_TESTS
namespace {

constexpr std::size_t kSubList = 0x2e00;    // the vector GetVectorB8 returns
constexpr std::size_t kSubBlock = 0x700;    // its block (elements only addressed)

std::uint32_t __fastcall FakeGroupVectorConstruct(watcom::VectorBase* self, void*, std::uint32_t capacity,
                                                  std::uint32_t grow) {
    const std::uint32_t args[2] = {capacity, grow};
    const std::uint32_t eax = kit::Record(kGroupVectorConstruct, reinterpret_cast<std::uintptr_t>(self), args, 2);
    auto* vector = self;
    vector->data = (eax & 1) != 0 ? static_cast<std::uint32_t>(kit::Current().base + kBlock) : 0;
    vector->filled = static_cast<std::int32_t>(eax >> 1) % 4;
    vector->length = (eax >> 3) % 3;
    vector->grow = eax >> 5;
    return eax;
}

std::uint32_t MergeEffect(const kit::Call& call, const std::uint32_t* raw) {
    std::uint32_t hash = 0x9e3779b9u ^ call.callee;
    hash = hash * 31 + call.self;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = hash * 31 + call.args[i];
    }
    hash = hash * 31 + static_cast<std::uint32_t>(kit::Current().log->size());
    hash ^= hash >> 13;
    switch (call.callee) {
    case kGroupIndexCheck: return hash % 3;
    case kGroupGetVectorB8: return static_cast<std::uint32_t>(kit::Current().base + kSubList);
    case kGroupSortedFind:
        *reinterpret_cast<std::int32_t*>(raw[2]) = static_cast<std::int32_t>(hash % 5);
        return hash & 1;
    default: return hash % 3 == 0 ? 0 : hash;
    }
}

void MergeSetup(test::Rng& rng, std::uint8_t* b) {
    ManagerSetup(rng, b);
    SmallVector(rng, b, kSubList, kit::kVtable, vec::kGroupBytes, true);
    kit::Link(b, kSubList + vec::kData, kSubBlock);
    for (std::uint32_t i = 0; i < 4; ++i) {
        kit::FakeObject(b, kBlock + i * vec::kGroupBytes);
    }
}

int CompareMergeGroupLists(test::Context& ctx, StringsFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kGroupIndexCheck, 1>()
        .This<kGroupGetVectorB8, 0>()
        .This<kGroupResize, 1>()
        .This<kGroupSortedFind, 3>()
        .This<kGroupInsertAt, 2>()
        .This<kGroupBareVector, 1>()
        .This<kGroupCopyPart, 1>()
        .This<callee::kNoOp, 0>()
        .Cdecl<callee::kOperatorDelete, 1>();
    test::PatchJump(kGroupVectorConstruct, reinterpret_cast<const void*>(&FakeGroupVectorConstruct));
    const bool ok = kit::Compare(
        ctx, "MergeGroupLists", cases, MergeSetup,
        [&](std::uintptr_t base, test::Rng&) {
            auto* result = reinterpret_cast<watcom::VectorBase*>(base + kStringsResult);
            ScrubMoveStack();
            return Address(reinterpret_cast<StringsFn>(Original_CLobbyManager_MergeGroupLists)(
                reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, result));
        },
        [&](std::uintptr_t base, test::Rng&) {
            auto* result = reinterpret_cast<watcom::VectorBase*>(base + kStringsResult);
            ScrubMoveStack();
            return Address(ours(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, result));
        },
        0xffffffffu, &MergeEffect);
    test::UnpatchJump(kGroupVectorConstruct);
    return ok ? 0 : 1;
}

// Wrong: inserts at the place + 1.
watcom::VectorBase* __fastcall WrongMergeGroupLists(CLobbyManager* self, void* edx, watcom::VectorBase* result) {
    CLobbyManager_MergeGroupLists(self, edx, reinterpret_cast<lobby::GroupVector*>(result));
    result->length += self->zone_groups.length != 0 ? 1 : 0;
    return result;
}

}  // namespace

S3RE_TEST(LobbyMergeGroupLists_MatchOriginal) {
    CompareMergeGroupLists(ctx, reinterpret_cast<StringsFn>(&CLobbyManager_MergeGroupLists), 3000);
}

S3RE_TEST(LobbyMergeGroupLists_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareMergeGroupLists(probe, &WrongMergeGroupLists, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

namespace s3re::game::ui {

// ---- Lobby_ToUpperCopy 0x444580 (lobbydialogs-r17)
//
//   0x00444580 Lobby_ToUpperCopy               thiscall (this = source string,
//              result) ret 4: an upper-case copy of the string. A local string
//              (allocator byte the source's) = source (_Tidy(0), assign(x, 0,
//              npos)); each character through a two-byte text and the CRT's
//              _mbsupr 0x61febf (read through _Freeze 0x414490, written back
//              through the inline non-const operator[]: _Grow(len, 0) when
//              shared, count 0xff; a null buffer reads and writes the static
//              empty string 0x6553a0); *result (allocator byte the low byte of
//              `result`) = the local; the local erased inline (erase(0,
//              npos)) and released (_Tidy(1)). EAX = result. Callers: the
//              lobby (CPlayer::operator<, CLobbySession::SendChatMessage, the
//              map checksum check 0x45dff0, ...). (No unwinding: the
//              original's SEH frame only destroys the local when a callee
//              throws.)

namespace {

constexpr std::uint32_t kMbsUpr = 0x0061febf;  // the CRT's _mbsupr (platform)
constexpr std::uint8_t kFrozenCount = 0xff;

// The non-const operator[] as the compiler inlines it (0x444612..0x444655).
char* WritableAt(msvc6::String* s, std::uint32_t i) {
    if (s->len < i || s->ptr == nullptr) {
        return g_stringNullBuffer.get();
    }
    const auto count = static_cast<std::uint8_t>(s->ptr[-1]);
    if (count != 0 && count != kFrozenCount) {
        msvc6::String_Grow(s, nullptr, s->len, 0);
    }
    if (s->ptr != nullptr) {
        s->ptr[-1] = static_cast<char>(kFrozenCount);
    }
    return s->ptr + i;
}

}  // namespace

// Purpose: Gives an upper-case copy of a string (the lobby compares player
// names and map names case-insensitively through it).
msvc6::String* __fastcall Lobby_ToUpperCopy(const msvc6::String* self, void*, msvc6::String* result) {
    msvc6::String local;
    local.allocator = self->allocator;
    msvc6::String_Tidy(&local, nullptr, 0);
    msvc6::String_AssignSubstr(&local, nullptr, self, 0, g_stringNpos.get());
    char text[2];
    text[1] = 0;
    for (std::uint32_t i = 0; i < local.len; ++i) {
        // 0x4445e5: the read through _Freeze (operator[]).
        const char* from = g_stringNullBuffer.get();
        if (local.ptr != nullptr) {
            msvc6::String_Freeze(&local, nullptr);
            from = local.ptr + i;
        }
        text[0] = *from;
        S3RE_CALL(kMbsUpr, msvc6::HostCrt_Mbsupr)(reinterpret_cast<unsigned char*>(text));
        *WritableAt(&local, i) = text[0];
    }
    result->allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(result));
    msvc6::detail::Clear(result);
    msvc6::String_AssignSubstr(result, nullptr, &local, 0, 0xffffffffu);
    msvc6::detail::Erase(&local, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&local, nullptr, 1);
    return result;
}

using ToUpperFn = decltype(&Lobby_ToUpperCopy);
S3RE_HOOK(0x00444580, Lobby_ToUpperCopy, ToUpperFn, Original_Lobby_ToUpperCopy, Lobby_ToUpperCopy);

#if S3RE_WITH_TESTS
namespace {

constexpr std::size_t kUpperSource = 0x100;
constexpr std::size_t kUpperSourceBuffer = 0x200;
constexpr std::size_t kUpperResult = 0x400;

int CompareToUpper(test::Context& ctx, ToUpperFn ours, int cases) {
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        test::scene::PutRandomString(rng, kUpperSource, kUpperSourceBuffer);
        // (A null buffer with a length is not tested: both would write the
        // read-only static empty string 0x6553a0.)
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const auto run = [&](ToUpperFn f) {
            return test::scene::Run(initial.data(), options, [&] {
                auto* source = reinterpret_cast<const msvc6::String*>(test::scene::ScenePtr(kUpperSource));
                auto* result = reinterpret_cast<msvc6::String*>(test::scene::ScenePtr(kUpperResult));
                return test::scene::Address(f(source, nullptr, result));
            });
        };
        const test::scene::Result a = run(Original_Lobby_ToUpperCopy);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "ToUpperCopy", i)) {
            ++failures;
        }
    }
    return failures;
}

// Wrong: lower-case characters stay.
msvc6::String* __fastcall WrongToUpper(const msvc6::String* self, void*, msvc6::String* result) {
    result->allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(result));
    msvc6::detail::Clear(result);
    msvc6::String_AssignSubstr(result, nullptr, self, 0, 0xffffffffu);
    return result;
}

}  // namespace

S3RE_TEST(LobbyToUpperCopy_MatchOriginal) {
    CompareToUpper(ctx, &Lobby_ToUpperCopy, 3000);
}

S3RE_TEST(LobbyToUpperCopy_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareToUpper(probe, &WrongToUpper, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

namespace s3re::game::ui {

// ---- CLobbyDialog::FillGroupList 0x447c80 (lobbydialogs-r17)
//
//   0x00447c80 CLobbyDialog::FillGroupList     thiscall (this unused; list
//              box, WCValOrderedVector<CGroup>*) ret 8: refills the list box
//              with the groups' names, keeping the selection: the selected
//              item's text (a local string, allocator byte the low byte of
//              the list box pointer; CListBox::GetSelection 0x41f3a0 twice,
//              GetItems 0x41f240, the items' index check 0x428c80,
//              assign(x, 0, npos)); CListBox::Clear 0x41f1e0; for each group
//              (inline index check, bare resize 0x44e400) its name
//              (CGroup::GetName 0x5db130 into a local) added (AddItem
//              0x41f250(name, 0)), the name erased inline (erase(0, npos))
//              and released; then the old text searched in the items (slot 3
//              (&text, 1, &index), -1 when missing or no items) and selected
//              (SetSelection 0x41f3b0(index, 1)); the text erased and
//              released. Only caller OnChatCommandButton 0x446270, which
//              ignores EAX. (No unwinding, as above.)

namespace {

S3RE_CODE_CONSTANT std::uint32_t kListGetSelection = S3RE_CODE(0x0041f3a0, CListBox_GetSelection);  // CListBox::GetSelection
S3RE_CODE_CONSTANT std::uint32_t kListGetItems = S3RE_CODE(0x0041f240, CListBox_GetItems);      // CListBox::GetItems
S3RE_CODE_CONSTANT std::uint32_t kListClear = S3RE_CODE(0x0041f1e0, CListBox_Clear);         // CListBox::Clear
S3RE_CODE_CONSTANT std::uint32_t kListAddItem = S3RE_CODE(0x0041f250, CListBox_AddItem);       // CListBox::AddItem(text, data)
S3RE_CODE_CONSTANT std::uint32_t kListSetSelection = S3RE_CODE(0x0041f3b0, CListBox_SetSelection);  // CListBox::SetSelection(index, notify)
S3RE_CODE_CONSTANT std::uint32_t kGroupGetName = S3RE_CODE(0x005db130, LobbyClient_CGroup_GetName);      // LobbyClient::CGroup::GetName(result)
S3RE_CODE_CONSTANT std::uint32_t kItemIndexCheck = S3RE_CODE(0x00428c80, WCValOrderedVector_String_IndexCheck);    // WCValOrderedVector<String>::IndexCheck

const watcom::VectorBase& ItemsOf(CListBox* listBox) {
    return *reinterpret_cast<const watcom::VectorBase*>(
        static_cast<std::uintptr_t>(S3RE_CALL(kListGetItems, CListBox_GetItems)(listBox, nullptr)));
}

}  // namespace

// Purpose: Refills one of the lobby dialog's list boxes with the names of a
// group list (probably the channels or games), keeping the selected name
// selected.
void __fastcall CLobbyDialog_FillGroupList(std::uintptr_t /*self*/, void*, CListBox* listBox,
                                                    lobby::GroupVector* groups) {
    msvc6::String selected;
    selected.allocator = static_cast<std::uint8_t>(Address(listBox));
    msvc6::String_Tidy(&selected, nullptr, 0);
    if (S3RE_CALL(kListGetSelection, CListBox_GetSelection)(listBox, nullptr) != kNone) {
        const std::uint32_t index = S3RE_CALL(kListGetSelection, CListBox_GetSelection)(listBox, nullptr);
        const watcom::VectorBase& items = ItemsOf(listBox);
        const std::uint32_t i = CallThis(kItemIndexCheck, Address(&items), index);
        const auto* const texts = reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(items.data));
        msvc6::String_AssignSubstr(&selected, nullptr, texts + i, 0, g_stringNpos.get());
    }
    S3RE_CALL(kListClear, CListBox_Clear)(listBox, nullptr);
    for (std::uint32_t b = 0; b < groups->length; ++b) {
        const std::int32_t k = ClampedIndex(*groups, static_cast<std::int32_t>(b), kGroupResize);
        msvc6::String name;  // constructed by GetName
        const std::uint32_t text = (groups->Elements() + k)->GetName(Address(&name));
        S3RE_CALL(kListAddItem, CListBox_AddItem)(listBox, nullptr, reinterpret_cast<const s3re::msvc6::String*>(text), 0u);
        msvc6::detail::Erase(&name, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&name, nullptr, 1);
    }
    // 0x447e05: select the old text again.
    const watcom::VectorBase& items = ItemsOf(listBox);
    std::int32_t found = 0;
    std::int32_t index = -1;
    if (items.length != 0 && watcom::VectorAt(Address(&items)).Find(&selected, 1, &found) != 0) {
        index = found;
    }
    S3RE_CALL(kListSetSelection, CListBox_SetSelection)(listBox, nullptr, static_cast<std::uint32_t>(index), 1u);
    msvc6::detail::Erase(&selected, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&selected, nullptr, 1);
}

S3RE_HOOK(0x00447c80, CLobbyDialog_FillGroupList,decltype(&CLobbyDialog_FillGroupList), Original_CLobbyDialog_FillGroupList,
          CLobbyDialog_FillGroupList);

#if S3RE_WITH_TESTS
using FillGroupListFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t listBox,
                                                   std::uintptr_t groups);

namespace {

constexpr std::size_t kFillListBox = 0x100;    // the list box (only addressed)
constexpr std::size_t kFillGroups = 0x2e00;    // the group vector
constexpr std::size_t kFillItems = 0x2e40;     // the list box's items (strings at kFillStrings)
constexpr std::size_t kFillStrings = 0x2c00;   // 4 strings
constexpr std::size_t kFillChars = 0x2c80;     // their characters (0x20 each, count byte first)
constexpr std::size_t kFillNameChars = 0x2d80; // GetName's text (count byte first)
constexpr std::size_t kFillVtable = 0x3b00;    // slot 1 the kit's, slot 3 FakeStringFind

// The items' find (&text, mode, &index): recorded with the text's buffer and
// length (the string lies in the caller's frame).
std::uint32_t __fastcall FakeStringFind(std::uintptr_t self, void*, const msvc6::String* text, std::uint32_t mode,
                                        std::int32_t* index) {
    const std::uint32_t args[5] = {Address(text), mode, Address(index), Address(text->ptr), text->len};
    return kit::Record(kit::kVirtual3Id + 4 * vec::kSlotFind, static_cast<std::uint32_t>(self), args, 5, false);
}

// GetName: the result an empty string or a short text in the buffer (count
// byte 0: the erase moves it, the release frees it).
std::uint32_t __fastcall FakeGroupGetName(std::uintptr_t self, void*, msvc6::String* result) {
    const std::uint32_t raw = Address(result);
    const std::uint32_t eax = kit::Record(kGroupGetName, static_cast<std::uint32_t>(self), &raw, 1, false);
    std::uint8_t* base = reinterpret_cast<std::uint8_t*>(kit::Current().base);
    std::memset(result, 0, sizeof(*result));  // (the real one leaves the padding: frame bytes)
    if ((eax & 3) != 0) {
        const std::uint32_t length = eax % 7;
        base[kFillNameChars] = 0;
        for (std::uint32_t k = 0; k < length; ++k) {
            base[kFillNameChars + 1 + k] = static_cast<std::uint8_t>('A' + (eax >> (k + 3)) % 26);
        }
        base[kFillNameChars + 1 + length] = 0;
        result->ptr = reinterpret_cast<char*>(base + kFillNameChars + 1);
        result->len = length;
        result->res = length;
    }
    return raw;
}

std::uint32_t FillEffect(const kit::Call& call, const std::uint32_t* raw) {
    std::uint32_t hash = 0x9e3779b9u ^ call.callee;
    hash = hash * 31 + call.self;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = hash * 31 + call.args[i];
    }
    hash = hash * 31 + static_cast<std::uint32_t>(kit::Current().log->size());
    hash ^= hash >> 13;
    switch (call.callee) {
    case kItemIndexCheck: return hash % 4;
    case kListGetItems: return static_cast<std::uint32_t>(kit::Current().base + kFillItems);
    case kListGetSelection: return hash % 4 == 0 ? kNone : hash % 5;
    case kit::kVirtual3Id + 4 * vec::kSlotFind:
        *reinterpret_cast<std::int32_t*>(raw[2]) = static_cast<std::int32_t>(hash % 6);
        return hash & 1;
    case callee::kOperatorNew: return static_cast<std::uint32_t>(kit::Current().base + kNewBlock);
    default: return hash % 3 == 0 ? 0 : hash;
    }
}

void FillSetup(test::Rng& rng, std::uint8_t* b) {
    SmallVector(rng, b, kFillGroups, kit::kVtable, vec::kGroupBytes, true);
    SmallVector(rng, b, kFillItems, kFillVtable, sizeof(msvc6::String), true);
    kit::Link(b, kFillItems + vec::kData, kFillStrings);
    std::uint32_t slot1;
    std::memcpy(&slot1, b + kit::kVtable + 4, 4);
    kit::Put(b, kFillVtable + 4, slot1);
    kit::Put(b, kFillVtable + 4 * vec::kSlotFind, reinterpret_cast<std::uint32_t>(&FakeStringFind));
    static constexpr std::uint8_t kCounts[] = {0, 1, 5, 0xfe, 0xff};
    for (std::uint32_t i = 0; i < 4; ++i) {
        const std::size_t s = kFillStrings + i * sizeof(msvc6::String);
        const std::size_t chars = kFillChars + i * 0x20;
        b[s] = static_cast<std::uint8_t>(rng.Next32());
        if (rng.Below(4) == 0) {
            kit::Put(b, s + 4, 0);
            kit::Put(b, s + 8, 0);
            kit::Put(b, s + 12, 0);
            continue;
        }
        const std::uint32_t length = rng.Below(12);
        b[chars] = kCounts[rng.Below(5)];
        for (std::uint32_t k = 0; k < length; ++k) {
            b[chars + 1 + k] = static_cast<std::uint8_t>('a' + rng.Below(26));
        }
        b[chars + 1 + length] = 0;
        kit::Link(b, s + 4, chars + 1);
        kit::Put(b, s + 8, length);
        kit::Put(b, s + 12, length + rng.Below(4));
    }
}

int CompareFillGroupList(test::Context& ctx, FillGroupListFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kListGetSelection, 0>()
        .This<kListGetItems, 0>()
        .This<kListClear, 0>()
        .This<kListAddItem, 2>()
        .This<kListSetSelection, 2>()
        .This<kItemIndexCheck, 1>()
        .This<kGroupResize, 1>()
        .This<callee::kNoOp, 0>()
        .Cdecl<callee::kOperatorNew, 1>()
        .Cdecl<callee::kOperatorDelete, 1>();
    test::PatchJump(kGroupGetName, reinterpret_cast<const void*>(&FakeGroupGetName));
    const bool ok = kit::Compare(
        ctx, "FillGroupList", cases, FillSetup,
        [&](std::uintptr_t base, test::Rng&) {
            ScrubMoveStack();
            return static_cast<FillGroupListFn>(test::AnyFunction(Original_CLobbyDialog_FillGroupList))(base + kThis, nullptr, base + kFillListBox, base + kFillGroups);
        },
        [&](std::uintptr_t base, test::Rng&) {
            ScrubMoveStack();
            return ours(base + kThis, nullptr, base + kFillListBox, base + kFillGroups);
        },
        0, &FillEffect);
    test::UnpatchJump(kGroupGetName);
    return ok ? 0 : 1;
}

// Wrong: selects without notifying.
std::uint32_t __fastcall WrongFillGroupList(CLobbyManager* self, void* edx, std::uintptr_t listBox,
                                            std::uintptr_t groups) {
    static_cast<FillGroupListFn>(test::AnyFunction(&CLobbyDialog_FillGroupList))(reinterpret_cast<std::uintptr_t>(self), edx, listBox,
                                                                   groups);
    CallThis(kListSetSelection, listBox, 0u, 0u);
    return 0;
}

}  // namespace

S3RE_TEST(LobbyFillGroupList_MatchOriginal) {
    CompareFillGroupList(ctx, static_cast<FillGroupListFn>(test::AnyFunction(&CLobbyDialog_FillGroupList)), 3000);
}

S3RE_TEST(LobbyFillGroupList_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareFillGroupList(probe, reinterpret_cast<FillGroupListFn>(&WrongFillGroupList), 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
