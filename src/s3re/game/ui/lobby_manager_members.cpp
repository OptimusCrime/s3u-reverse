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
#include "msvc6/allocator_byte.h"
#include "watcom/ptr_vector.h"
#include "game/call.h"
#include "game/net/ftp_thread_layout.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/lobby_keyed_text.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/framework/main_window_layout.h"
#include "msvc6/string.h"
#include "game/vtables.h"
#include "hooks.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"
#include "watcom/skip_list.h"
#include "watcom/vector_lifetime.h"
#include "msvc6/leftover_register.h"
#include "watcom/except.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// The functions called here.
namespace s3re::game {
struct CSiedlerMainWindow;
void __fastcall CSiedlerMainWindow_ReleaseCursorClip(s3re::game::CSiedlerMainWindow* self, void*);  // 0x45d2a0
void __cdecl NoOp();  // 0x59f200
std::uint32_t __fastcall DirectX_CGameMainWindow_OnClose(s3re::game::framework::CGameMainWindow*, void*, SystemWindow* window);  // 0x5b5dc0
}  // namespace s3re::game
namespace s3re::msvc6 {
s3re::msvc6::String* __fastcall ScalarDeletingDestructor_44e300(s3re::msvc6::String* self, void*, std::uint32_t flags);  // 0x44e300
}  // namespace s3re::msvc6
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall StringVectorDestructor_409d50(s3re::watcom::VectorBase* self, void*);  // 0x409d50
std::uint32_t __fastcall StringVectorDestructor_40a280(s3re::watcom::VectorBase* self, void*);  // 0x40a280
void __fastcall StringVector_BaseCopy(s3re::watcom::VectorBase* self, void*, const s3re::watcom::VectorBase* from);  // 0x40a380
s3re::watcom::VectorBase* __fastcall VectorConstructor_414510(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // 0x414510
void __fastcall WCSkipNonTempBase_Destroy(::s3re::watcom::WCExcept* self, void*);  // 0x423a10
s3re::watcom::VectorBase* __fastcall BareVectorConstructor_428c10(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity);  // 0x428c10
std::uint32_t __fastcall ElementVectorDestructor_44c580(s3re::watcom::VectorBase* self, void*);  // 0x44c580
void* __fastcall LobbyStringVector_Assign_44cf10(s3re::watcom::VectorBase* self, void*, const s3re::watcom::VectorBase* from);  // 0x44cf10
std::uint32_t __fastcall LobbyGroupVector_CopyPart(s3re::watcom::VectorBase* self, void*, const s3re::watcom::VectorBase* from);  // 0x44e5b0
std::uint32_t __fastcall ElementVectorDestructor_458980(s3re::watcom::VectorBase* self, void*);  // 0x458980
}  // namespace s3re::watcom

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
// msvc6/host_crt_locale.cpp
unsigned char* __cdecl HostCrt_Mbsupr(unsigned char* text);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace callee {
S3RE_CODE_CONSTANT std::uintptr_t kGroupAssign = S3RE_CODE(0x005db590, LobbyClient_CGroup_Assign);        // CGroup::operator=
S3RE_CODE_CONSTANT std::uintptr_t kGroupCopy = S3RE_CODE(0x005daa50, LobbyClient_CGroup_Copy);          // CGroup::CGroup(const CGroup&)
S3RE_CODE_CONSTANT std::uintptr_t kGroupDefault = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);       // CGroup::CGroup()
S3RE_CODE_CONSTANT std::uintptr_t kGroupIsValid = S3RE_CODE(0x005da3a0, Lobby_HasField4_5da3a0);       // Lobby_HasField4
S3RE_CODE_CONSTANT std::uintptr_t kGroupClear = S3RE_CODE(0x005dadf0, LobbyClient_CGroup_Clear);
S3RE_CODE_CONSTANT std::uintptr_t kGroupEquals = S3RE_CODE(0x00606ac0, Lobby_EqualField4);        // Lobby::EqualField4
S3RE_CODE_CONSTANT std::uintptr_t kGroupFlags = S3RE_CODE(0x0049d8f0, GetMemberDword2C);         // dword +0x2c
S3RE_CODE_CONSTANT std::uintptr_t kGroupFind = S3RE_CODE(0x00458810, LobbyGroupVector_Find);          // WCValSortedVector<CGroup>::find
S3RE_CODE_CONSTANT std::uintptr_t kGroupBareResize = S3RE_CODE(0x0044d4e0, LobbyGroupVector_BareResize);
S3RE_CODE_CONSTANT std::uintptr_t kJoinGroup = S3RE_CODE(0x005dd500, LobbyClient_CLobbyClient_JoinGroup);          // CLobbyClient::JoinGroup
S3RE_CODE_CONSTANT std::uintptr_t kLeaveGroup = S3RE_CODE(0x005dd520, LobbyClient_CLobbyClient_LeaveGroup);         // CLobbyClient::LeaveGroup
S3RE_CODE_CONSTANT std::uintptr_t kSendChatMessage = S3RE_CODE(0x005dd4e0, LobbyClient_CLobbyClient_SendChatMessage);    // CLobbyClient::SendChatMessage
S3RE_CODE_CONSTANT std::uintptr_t kSendGameStatus = S3RE_CODE(0x005dd700, LobbyClient_CLobbyClient_SendGameStatus);     // CLobbyClient::SendGameStatus
S3RE_CODE_CONSTANT std::uintptr_t kClientForward = S3RE_CODE(0x005dd730, LobbyClient_CLobbyClient_Forward_5cba60);      // CLobbyClient::Forward_5cba60
S3RE_CODE_CONSTANT std::uintptr_t kRemoveGroup = S3RE_CODE(0x005dd630, LobbyClient_CLobbyClient_RemoveGroup);        // CLobbyClient::RemoveGroup
S3RE_CODE_CONSTANT std::uintptr_t kGetMember4 = S3RE_CODE(0x00618250, Folded_GetMember4);         // Folded_GetMember4 (a group's id)
constexpr std::uint32_t kDebugLog = 0x00428720;
S3RE_CODE_CONSTANT std::uintptr_t kIndexCheck = S3RE_CODE(0x00428ee0, PtrVector_Index);         // watcom::PtrVector::IndexCheck
S3RE_CODE_CONSTANT std::uintptr_t kNoOp = S3RE_CODE(0x0059f200, NoOp);
S3RE_CODE_CONSTANT std::uintptr_t kSwitchGroup = S3RE_CODE(0x00452120, CLobbyManager_SwitchGroup);
constexpr std::uint32_t kThrowAssert = 0x006119b0;        // Win32::ThrowAssertmentFailed
S3RE_CODE_CONSTANT std::uintptr_t kEnterState = S3RE_CODE(0x00451160, CLobbyManager_EnterState);
S3RE_CODE_CONSTANT std::uintptr_t kLeaveState = S3RE_CODE(0x00451ee0, CLobbyManager_LeaveState);
S3RE_CODE_CONSTANT std::uintptr_t kReleaseGroup = S3RE_CODE(0x00451eb0, CLobbyManager_ReleaseGroup);
S3RE_CODE_CONSTANT std::uintptr_t kSetGroup = S3RE_CODE(0x00451120, CLobbyManager_SetGroup);
S3RE_CODE_CONSTANT std::uintptr_t kSetOption = S3RE_CODE(0x004564a0, CLobbyManager_SetOption);
S3RE_CODE_CONSTANT std::uintptr_t kIsSet = S3RE_CODE(0x004373c0, GameSettings_IsSavegame);              // byte getter (GameSettings::IsSavegame)
S3RE_CODE_CONSTANT std::uintptr_t kChatCopyPart = S3RE_CODE(0x0044e750, LobbyChatMessageVector_CopyPart);
S3RE_CODE_CONSTANT std::uintptr_t kChatBareResize = S3RE_CODE(0x0044e980, LobbyChatMessageVector_BareResize);
S3RE_CODE_CONSTANT std::uintptr_t kOperatorDelete = S3RE_CODE(0x0061e4ef, Crt_OperatorDelete);
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
S3RE_CODE_CONSTANT std::uintptr_t kPtrVectorResize = S3RE_CODE(0x00429a00, PtrVector_Resize);    // the entries' bare resize
S3RE_CODE_CONSTANT std::uintptr_t kSkipListFind = S3RE_CODE(0x0060bab0, WCSkipNonTempBase_BaseFind);       // WCSkipNonTempBase::base_find
S3RE_CODE_CONSTANT std::uintptr_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);        // CEditControl::SetText
S3RE_CODE_CONSTANT std::uintptr_t kFtpIsClosed = S3RE_CODE(0x004653c0, Menu_FtpByte8C);        // Menu_FtpByte8C
S3RE_CODE_CONSTANT std::uintptr_t kFtpClose = S3RE_CODE(0x004653d0, Menu_FtpCloseHandle);           // Menu_FtpCloseHandle
S3RE_CODE_CONSTANT std::uintptr_t kPostCommand = S3RE_CODE(0x00416140, CScreenElement_PostCommand);        // CScreenElement::PostCommand
S3RE_CODE_CONSTANT std::uintptr_t kSetImages = S3RE_CODE(0x0041acc0, CImageButton_SetImages);          // CImageButton::SetImages
S3RE_CODE_CONSTANT std::uintptr_t kDownloadResult = S3RE_CODE(0x00412360, GetMemberDword90);     // GetMemberDword90
S3RE_CODE_CONSTANT std::uintptr_t kSetLobbyPair = S3RE_CODE(0x00413ba0, GameConfig_SetLobbyPair148);       // GameConfig::SetLobbyPair148
S3RE_CODE_CONSTANT std::uintptr_t kAfterDownload = S3RE_CODE(0x004489d0, CLobbyDialog_LoadBanner);
S3RE_CODE_CONSTANT std::uintptr_t kReleaseCursorClip = S3RE_CODE(0x0045d2a0, CSiedlerMainWindow_ReleaseCursorClip);  // CSiedlerMainWindow::ReleaseCursorClip
S3RE_CODE_CONSTANT std::uintptr_t kOnClose = S3RE_CODE(0x005b5dc0, DirectX_CGameMainWindow_OnClose);            // DirectX::CGameMainWindow::OnClose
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
template <typename Vector, typename Resize>
std::uint32_t CheckIndex(Vector& vector, std::int32_t index, Resize* bareResize) {
    const std::uint32_t length = vector.length;
    const auto last = static_cast<std::int32_t>(length - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (length != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (vector.capacity == 0) {
        if (bareResize(&vector, nullptr, 1u) == 0) {
            return 0;
        }
        if (vector.length > 1) {
            vector.length = 1;
        }
    }
    vector.Virtual().LengthChanged(0);
    vector.length = 1;
    return 0;
}

lobby::Group* GroupAt(lobby::GroupVector& groups, std::uint32_t index) {
    const std::uint32_t checked = CheckIndex(groups, static_cast<std::int32_t>(index),
                                             S3RE_CALL(callee::kGroupBareResize, watcom::LobbyGroupVector_BareResize));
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
        self->ReleaseGroup(self->lobby_group.get());
        return;
    case kStateGroups:
        self->saved_group_b7c->Assign(self->group258.get());
        self->ReleaseGroup(self->group258.get());
        self->ReleaseGroup(self->group13c.get());
        return;
    case kStateChat: {
        self->last_chat_group->Assign(self->chat_group.get());
        self->ReleaseGroup(self->chat_group.get());
        self->start_mode = state;
        return;
    }
    case kStateGroupList: {
        for (std::uint32_t i = 0; i < self->zone_groups.length; ++i) {
            self->ReleaseGroup(GroupAt(self->zone_groups, i));
        }
        self->zone_groups.BareResize(0);
        self->zone_groups.length = 0;
        self->ReleaseGroup(self->group5ac.get());
        self->start_mode = state;
        return;
    }
    case kStateGame: {
        self->ReleaseGroup(self->game_group.get());
        self->game_groups.BareResize(0);
        self->game_groups.length = 0;
        constexpr std::uint32_t kStatusDelay = 60000;
        self->client->Forward_5cba60(kStatusDelay);
        return;
    }
    case kStateGameSetup:
        ResetSelection(self);
        self->ReleaseGroup(self->group_a5c.get());
        self->ReleaseGroup(self->group940.get());
        self->ReleaseGroup(self->group824.get());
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
    case kStateLobby: group = self->lobby_group.get(); break;
    case kStateGroups:
        group = which == 1 ? self->group13c.get() : which == 2 ? self->group258.get() : self->chat_group.get();
        break;
    case kStateChat: group = self->chat_group.get(); break;
    case kStateGroupList: group = self->group5ac.get(); break;
    case kStateGame: group = self->game_group.get(); break;
    case kStateGameSetup:
        group = which == 1 ? self->group940.get() : which == 2 ? self->group_a5c.get() : self->group5ac.get();
        break;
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
    if (self->chat_group->IsJoined()) {
        self->client->SendChatMessage(self->chat_group.get(), text);
    }
}

// Purpose: Hands the chat messages received since the last call to the
// lobby screen: moves the message vector into *result and empties it.
lobby::ChatMessageVector* __fastcall CLobbyManager_TakeChatMessages(CLobbyManager* self, void*,
                                                                    lobby::ChatMessageVector* result) {
    lobby::ChatMessageVector& messages = self->chat_messages;
    // The vector's copy constructor, inlined.
    auto copyInto = [](lobby::ChatMessageVector* target, const lobby::ChatMessageVector* source) {
        watcom::ConstructVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(target, 0, 0);
        target->CopyPart(source);
        target->grow = source->grow;
        target->length = target->data != 0 ? source->length : 0;
    };
    lobby::ChatMessageVector temporary;
    copyInto(&temporary, &messages);
    messages.BareResize(0);
    messages.length = 0;
    copyInto(result, &temporary);
    watcom::DestroyVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(&temporary);
    return result;
}

// Purpose: Sends the game's status (players, map...) to the lobby server
// for the game group.
void __fastcall CLobbyManager_SendGameStatus(CLobbyManager* self, void*, const msvc6::String* a, s3re::watcom::VectorBase* b,
                                                      std::uint32_t c, std::uint32_t d, std::uint32_t e) {
    self->client->SendGameStatus(self->game_group.get(), a, b, c, d, e);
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
    eax = self->game_group->GetFlags();
    if ((eax & kGroupFlagToggle) == 0) {
        return eax & 0xffffff00u;
    }
    eax = self->game_group->IsValidEax();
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
    eax = self->game_group->IsValidEax();
    if (static_cast<std::uint8_t>(eax) == 0) {
        return eax;
    }
    eax = self->game_group->GetFlags();
    if ((eax & kGroupFlagToggle) == 0) {
        return eax & 0xffffff00u;
    }
    eax = self->game_group->GetFlags();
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
    const auto resize = S3RE_CALL(callee::kPtrVectorResize, watcom::PtrVector_Resize);
    self->texts.lookup_key = self->entries.Words()[CheckIndex(self->entries, index, resize)];
    const watcom::SkipLinks* const found = watcom::SkipListOf(&self->texts)->BaseFind(&self->texts.lookup_key);
    return msvc6::ByteOverLeftover(found, found != nullptr ? 1 : 0);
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
std::uint32_t __fastcall CLobbyManager_RefreshGroupFromVector(CLobbyManager* /*self*/, void*, lobby::GroupVector* groups, lobby::Group* group) {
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
std::uint32_t __fastcall CDownloadDialog_Cancel(CDownloadDialog* self, void*, std::uintptr_t) {
    if (static_cast<std::uint8_t>(self->thread->IsDone()) == 0) {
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
std::uint32_t __stdcall Lobby_SetButtonPressed(std::uint32_t value, std::uint32_t selected, CImageButton* button) {
    constexpr std::uint32_t kAllFrames = 0xffffffffu;
    return button->SetImages(kButtonImages, value == selected ? 1u : 0u, 1u, kAllFrames);
}

// Purpose: When the lobby's download dialog has finished (its FTP transfer
// closed without error), saves the lobby pair in the game config, deletes
// the dialog and continues (0x4489d0).
void __fastcall CLobbyDialog_CloseDownloadDialog(CLobbyDialog* self, void*) {
    if (self->download == nullptr) {
        return;
    }
    if (self->download->IsDone() == 0) {
        return;
    }
    if (self->download->GetError() != 0) {
        return;
    }
    g_config.get().SetLobbyPair148(self->banner_image.id, self->banner_image.second);
    if (self->download != nullptr) {
        self->download->Delete();
    }
    self->download = nullptr;
    self->LoadBanner();
}

// Purpose: The main window's activation: releases the cursor clip, stores
// the mode and the active flag, closes the window when asked to on
// activation, and marks it inactive unless the mode is 1.
std::uint32_t __fastcall CSiedlerMainWindow_SetActiveMode(CSiedlerMainWindow* self, void*, std::uint32_t mode,
                                                          std::uint32_t active) {
    S3RE_CALL(callee::kReleaseCursorClip, CSiedlerMainWindow_ReleaseCursorClip)(self, nullptr);
    const auto activeByte = static_cast<std::uint8_t>(active);
    self->active = activeByte;
    self->mouse_mode = mode;
    std::uint32_t eax = mode;
    if (mode == 1 && activeByte != 0) {
        eax = (eax & 0xffffff00u) | self->close_pending;
        if (self->close_pending != 0) {
            self->close_pending = 0;
            eax = S3RE_CALL(callee::kOnClose, DirectX_CGameMainWindow_OnClose)(
                self, nullptr, self->window);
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
        const std::uint32_t gameId = self->game_group->GetId();
        const std::uint32_t groupId = logged->GetId();
        GameDebugLog(texts::kLobUnlink, groupId, gameId);
        self->client->RemoveGroup(GroupAt(self->game_groups, i), self->game_group.get());
    }
    self->client->Forward_5cba60(kStatusDelay);
}

// Purpose: Gives the text of the selected entry of the lobby's list (empty
// when nothing is selected).
msvc6::String* __fastcall CLobbyManager_GetSelectedText(CLobbyManager* self, void*, msvc6::String* result) {
    constexpr std::uint32_t kAll = 0xffffffffu;
    const auto allocator = msvc6::AllocatorByteFrom(result);
    msvc6::String text;
    text.allocator = allocator;
    msvc6::String_Tidy(&text, nullptr, 0);
    if (self->selected_index != -1) {
        auto findSelected = [&] {
            const std::uint32_t index = self->entries.Index(self->selected_index);
            self->texts.lookup_key = self->entries.Words()[index];
            return watcom::SkipListOf(&self->texts)->BaseFind(&self->texts.lookup_key);
        };
        if (findSelected() != nullptr) {
            const msvc6::String* const source = watcom::ValueOfNode<msvc6::String>(findSelected());
            if (source == nullptr) {
                watcom::ErrorHook(&self->texts);
            }
            msvc6::String_AssignSubstr(&text, nullptr, source, 0,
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
        self->SwitchGroup(group, self->group258.get(), password);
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
    name.allocator = msvc6::AllocatorByteFrom(group);
    msvc6::detail::Clear(&name);
    self->SwitchGroup(group, self->group_a5c.get(), &name);
    msvc6::String_Destroy(&name, nullptr);
    // 0x452301..0x452347: the entry vector emptied, the selection reset.
    watcom::PtrVector& entries = self->entries;
    const std::int32_t filled = entries.filled;
    msvc6::GameOperatorDelete(entries.data);
    entries.filled = filled < 0 ? filled : 0;
    entries.data = 0;
    entries.capacity = 0;
    entries.length = 0;
    ResetSelection(self);
}

// ---- the entry list's record

// Purpose: Builds an entry of the lobby manager's entry list (a key and a
// copy of its text) before it is inserted.
LobbyKeyedText* __fastcall LobbyKeyedText_Construct(LobbyKeyedText* self, void*, const std::uint32_t* key,
                                                    const msvc6::String* text) {
    constexpr std::uint32_t kAll = 0xffffffffu;  // npos as a literal (the inlined copy)
    self->key = *key;
    self->text.allocator = msvc6::AllocatorByteFrom(key);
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
using RefreshGroupFn = decltype(&CLobbyManager_RefreshGroupFromVector);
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
S3RE_HOOK(0x004524c0, CLobbyManager_RefreshGroupFromVector, RefreshGroupFn, Original_CLobbyManager_RefreshGroupFromVector,
          CLobbyManager_RefreshGroupFromVector);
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

}  // namespace s3re::game::ui

namespace s3re::game::ui {

// Purpose: Reads the dword at +8 of an object (the same code serves several
// classes): a lobby player's clan.
std::uint32_t __fastcall Folded_GetMember8(const lobby::Player* self, void*) {
    return self->clan;
}

// The same function under its other callers' types (S3RE_FOLDED, game/call.h):
// Purpose: The id in a lobby status message (a group, or an error code).
std::uint32_t __fastcall StatusMessage_GetId(const lobby::StatusMessage* self, void*) {
    return self->id;
}
S3RE_FOLDED(0x00451100, Folded_GetMember8, StatusMessage_GetId);

// Purpose: A chat message's second number (its sender, 0 = the server).
std::uint32_t __fastcall ChatMessage_GetMember8(const lobby::ChatMessage* self, void*) {
    return self->unk08;
}
S3RE_FOLDED(0x00451100, Folded_GetMember8, ChatMessage_GetMember8);

// Purpose: Whether the lobby manager's state changes are suspended.
std::uint32_t __fastcall CLobbyManager_IsSuspended(const CLobbyManager* self, void*) {
    return self->suspended;
}
S3RE_FOLDED(0x00451100, Folded_GetMember8, CLobbyManager_IsSuspended);

using GetMember8Fn = decltype(&Folded_GetMember8);
S3RE_HOOK(0x00451100, Folded_GetMember8, GetMember8Fn, Original_Folded_GetMember8, Folded_GetMember8);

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
S3RE_CODE_CONSTANT std::uintptr_t kEntriesBareResize = S3RE_CODE(0x00437fe0, PtrVector_ResizeClampLength);  // watcom::PtrVector::resize_437fe0

std::uint32_t FindEntry(watcom::PtrVector& entries, const void* value, std::int32_t* index) {
    return entries.Virtual().Find(value, 1, index);
}

// The inline index check of MoveSelection (0x4573f6.., 0x45748c..): an
// index outside 0..length-1 becomes 0 or length-1 (with a call of the empty
// function 0x59f200); an empty vector gets a block of one element (bare
// resize 0x437fe0 when it has none; if that fails, index 0 as it is) and
// one default element (slot 1, length 1).
template <typename Vector, typename Resize>
std::int32_t ClampedIndex(Vector& vector, std::int32_t index, Resize* bareResize) {
    const auto last = static_cast<std::int32_t>(vector.length - 1);
    if (index >= 0 && index <= last) {
        return index;
    }
    if (vector.length != 0) {
        watcom::ErrorHook(&vector);
        return index < 0 ? 0 : last;
    }
    watcom::ErrorHook(&vector);
    watcom::ErrorHook(&vector);
    if (vector.capacity == 0 && bareResize(&vector, nullptr, 1u) == 0) {
        return 0;
    }
    vector.Virtual().LengthChanged(0);
    vector.length = 1;
    return 0;
}

}  // namespace

// Purpose: Moves the lobby list's selection one entry up, one down or to
// the last entry (the list's scroll buttons, probably also the arrow keys).
void __fastcall CLobbyManager_MoveSelection(CLobbyManager* self, void*, std::uint32_t direction) {
    watcom::PtrVector& entries = self->entries;
    const auto bareResize = S3RE_CALL(kEntriesBareResize, watcom::PtrVector_ResizeClampLength);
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
            key = entries.Words()[index];
        }
        break;
    case kMoveUp:
        if (current > 0) {
            const std::uint32_t index = entries.Index(current - 1);
            key = entries.Words()[index];
        }
        break;
    case kMoveToLast: {
        const std::int32_t index =
            ClampedIndex(entries, static_cast<std::int32_t>(entries.length - 1), bareResize);
        key = entries.Words()[index];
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
    const std::int32_t selected = ClampedIndex(entries, self->selected_index, bareResize);
    self->texts.lookup_key = entries.Words()[selected];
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
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorConstruct = S3RE_CODE(0x00414510, VectorConstructor_414510);  // WCVectorBase<String>(capacity, grow)
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorResize = S3RE_CODE(0x0040a580, StringVector_Resize);     // WCValVector<String>::resize
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorCopy = S3RE_CODE(0x0040a380, StringVector_BaseCopy);       // WCBareVectorBase<String>::base_copy
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorBare = S3RE_CODE(0x00428c10, BareVectorConstructor_428c10);       // WCBareVectorBase<String>(capacity)
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorAssign = S3RE_CODE(0x0044cf10, LobbyStringVector_Assign_44cf10);     // WCValVector<String>::assign
S3RE_CODE_CONSTANT std::uintptr_t kStringDelete = S3RE_CODE(0x0044e300, ScalarDeletingDestructor_44e300);           // String scalar deleting destructor
S3RE_CODE_CONSTANT std::uintptr_t kOrderedStringsDestroy = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);  // ~WCValOrderedVector<String> (unwinding)
S3RE_CODE_CONSTANT std::uintptr_t kBareStringsDestroy = S3RE_CODE(0x0040a280, StringVectorDestructor_40a280);     // ~WCBareVectorBase<String> (unwinding)
S3RE_CODE_CONSTANT std::uintptr_t kVectorBaseDestroy = S3RE_CODE(0x00423a10, WCSkipNonTempBase_Destroy);      // the vectors' empty base destructor (unwinding)
constexpr std::uint32_t kLocalCapacity = 10;
constexpr std::uint32_t kLocalGrow = 5;

// The selected entry's key looked up in the skip list +0xe90.
watcom::SkipLinks* FindSelectedStrings(CLobbyManager* self) {
    const std::uint32_t index = self->entries.Index(self->selected_index);
    self->text_lists.last.key = self->entries.Words()[index];
    return watcom::SkipListOf(&self->text_lists)->BaseFind(&self->text_lists.last.key);
}

}  // namespace

// Purpose: Gives a copy of the string list stored for the lobby list's
// selected entry (probably the selected group's or player's details),
// empty when nothing is selected.
watcom::VectorBase* __fastcall CLobbyManager_GetSelectedStrings(CLobbyManager* self, void*,
                                                                watcom::VectorBase* result) {
    watcom::VectorBase local{};
    watcom::ConstructVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&local, kLocalCapacity, kLocalGrow);
    framework::UndoOnUnwind(  // state 1
        [&] {
            if (self->selected_index != -1 && FindSelectedStrings(self) != nullptr) {
                const watcom::VectorBase* const source =
                    watcom::ValueOfNode<watcom::VectorBase>(FindSelectedStrings(self));
                if (source == nullptr) {
                    watcom::ErrorHook(&self->text_lists);
                }
                // 0x457844: the inline operator= (its self check never holds).
                if (&local != source) {
                    if (S3RE_CALL(kStringVectorResize, watcom::StringVector_Resize)(&local, nullptr, 0u) != 0 && local.length != 0) {
                        local.length = 0;
                    }
                    S3RE_CALL(kStringVectorCopy, watcom::StringVector_BaseCopy)(&local, nullptr, source);
                    const auto* from = source;
                    local.grow = from->grow;
                    local.length = local.data != 0 ? from->length : 0;
                }
            }
            // 0x45788a: the result.
            watcom::ConstructVectorOf<watcom::WCValOrderedVector<msvc6::String>>(result, 0, 0);
            framework::UndoOnUnwind(  // state 2
                [&] {
                    S3RE_CALL(kStringVectorAssign, watcom::LobbyStringVector_Assign_44cf10)(result, nullptr, &local);
                },
                [&] { S3RE_CALL(kBareStringsDestroy, watcom::StringVectorDestructor_40a280)(result, nullptr); });
        },
        [&] { S3RE_CALL(kOrderedStringsDestroy, watcom::StringVectorDestructor_409d50)(&local, nullptr); });
    framework::UndoOnUnwind(  // state 0 (the result built)
        [&] {
            framework::UndoOnUnwind(  // state 3
                [&] {
                    watcom::DestroyVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&local);  // 0x4578bb
                },
                [&] { S3RE_CALL(kVectorBaseDestroy, watcom::WCSkipNonTempBase_Destroy)(watcom::VectorOf<watcom::WCExcept>(&local), nullptr); });
        },
        [&] { S3RE_CALL(kOrderedStringsDestroy, watcom::StringVectorDestructor_409d50)(result, nullptr); });
    return result;
}

using StringsFn = watcom::VectorBase*(__fastcall*)(CLobbyManager* self, void* edx, watcom::VectorBase* result);
S3RE_HOOK(0x00457790, CLobbyManager_GetSelectedStrings, decltype(&CLobbyManager_GetSelectedStrings), Original_CLobbyManager_GetSelectedStrings,
          CLobbyManager_GetSelectedStrings);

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

S3RE_CODE_CONSTANT std::uintptr_t kGroupIndexCheck = S3RE_CODE(0x0044d600, LobbyGroupVector_FixIndex);       // WCValOrderedVector<CGroup>::base_index_check
S3RE_CODE_CONSTANT std::uintptr_t kGroupGetVectorB8 = S3RE_CODE(0x005db540, LobbyClient_CGroup_GetGroups);      // CGroup::GetGroups
S3RE_CODE_CONSTANT std::uintptr_t kGroupResize = S3RE_CODE(0x0044e400, LobbyGroupVector_Resize);           // WCValVector<CGroup>::resize
S3RE_CODE_CONSTANT std::uintptr_t kGroupInsertAt = S3RE_CODE(0x004591f0, LobbyGroupVector_InsertAt);         // WCValOrderedVector<CGroup>::insertAt
S3RE_CODE_CONSTANT std::uintptr_t kGroupCopyPart = S3RE_CODE(0x0044e5b0, LobbyGroupVector_CopyPart);         // WCValVector<CGroup>::base_construct
constexpr std::uint32_t kGroupSortedFind = 0x0044d730;       // slot 3 of the sorted vector: base_find_with_index
constexpr std::uint32_t kFindInsertPlace = 3;
S3RE_CODE_CONSTANT std::uintptr_t kSortedGroupsDestroy = S3RE_CODE(0x0044c580, ElementVectorDestructor_44c580);  // ~WCValSortedVector<CGroup> (unwinding)
S3RE_CODE_CONSTANT std::uintptr_t kBareGroupsDestroy = S3RE_CODE(0x00458980, ElementVectorDestructor_458980);    // ~WCBareVectorBase<CGroup> (unwinding)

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
    watcom::ConstructVectorOf<watcom::WCValSortedVector<lobby::Group>>(&local, kLocalCapacity, kLocalGrow);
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
                    const std::int32_t k = ClampedIndex(sub, static_cast<std::int32_t>(j),
                                                        S3RE_CALL(kGroupResize, watcom::LobbyGroupVector_Resize));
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
            watcom::ConstructVectorOf<watcom::WCValSortedVector<lobby::Group>>(result, 0, 0);
            framework::UndoOnUnwind(  // state 2
                [&] {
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
                    watcom::DestroyVectorOf<watcom::WCValSortedVector<lobby::Group>>(&local);  // 0x4572c2
                },
                [&] { S3RE_CALL(kVectorBaseDestroy, watcom::WCSkipNonTempBase_Destroy)(watcom::VectorOf<watcom::WCExcept>(&local), nullptr); });
        },
        [&] { S3RE_CALL(kSortedGroupsDestroy, watcom::ElementVectorDestructor_44c580)(result, nullptr); });
    return result;
}

S3RE_HOOK(0x004570f0, CLobbyManager_MergeGroupLists, decltype(&CLobbyManager_MergeGroupLists), Original_CLobbyManager_MergeGroupLists,
          CLobbyManager_MergeGroupLists);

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
    unsigned char text[2];
    text[1] = 0;
    for (std::uint32_t i = 0; i < local.len; ++i) {
        // 0x4445e5: the read through _Freeze (operator[]).
        const char* from = g_stringNullBuffer.get();
        if (local.ptr != nullptr) {
            msvc6::String_Freeze(&local, nullptr);
            from = local.ptr + i;
        }
        text[0] = static_cast<unsigned char>(*from);
        S3RE_CALL(kMbsUpr, msvc6::HostCrt_Mbsupr)(text);
        *WritableAt(&local, i) = static_cast<char>(text[0]);
    }
    result->allocator = msvc6::AllocatorByteFrom(result);
    msvc6::detail::Clear(result);
    msvc6::String_AssignSubstr(result, nullptr, &local, 0, 0xffffffffu);
    msvc6::detail::Erase(&local, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&local, nullptr, 1);
    return result;
}

using ToUpperFn = decltype(&Lobby_ToUpperCopy);
S3RE_HOOK(0x00444580, Lobby_ToUpperCopy, ToUpperFn, Original_Lobby_ToUpperCopy, Lobby_ToUpperCopy);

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

S3RE_CODE_CONSTANT std::uintptr_t kListGetSelection = S3RE_CODE(0x0041f3a0, CListBox_GetSelection);  // CListBox::GetSelection
S3RE_CODE_CONSTANT std::uintptr_t kListGetItems = S3RE_CODE(0x0041f240, CListBox_GetItems);      // CListBox::GetItems
S3RE_CODE_CONSTANT std::uintptr_t kListClear = S3RE_CODE(0x0041f1e0, CListBox_Clear);         // CListBox::Clear
S3RE_CODE_CONSTANT std::uintptr_t kListAddItem = S3RE_CODE(0x0041f250, CListBox_AddItem);       // CListBox::AddItem(text, data)
S3RE_CODE_CONSTANT std::uintptr_t kListSetSelection = S3RE_CODE(0x0041f3b0, CListBox_SetSelection);  // CListBox::SetSelection(index, notify)
S3RE_CODE_CONSTANT std::uintptr_t kGroupGetName = S3RE_CODE(0x005db130, LobbyClient_CGroup_GetName);      // LobbyClient::CGroup::GetName(result)
S3RE_CODE_CONSTANT std::uintptr_t kItemIndexCheck = S3RE_CODE(0x00428c80, WCValOrderedVector_String_IndexCheck);    // WCValOrderedVector<String>::IndexCheck

}  // namespace

// Purpose: Refills one of the lobby dialog's list boxes with the names of a
// group list (probably the channels or games), keeping the selected name
// selected.
void __fastcall CLobbyDialog_FillGroupList(CLobbyDialog* /*self*/, void*, CListBox* listBox,
                                                    lobby::GroupVector* groups) {
    msvc6::String selected;
    selected.allocator = msvc6::AllocatorByteFrom(listBox);
    msvc6::String_Tidy(&selected, nullptr, 0);
    if (listBox->GetSelection() != kNone) {
        const std::uint32_t index = listBox->GetSelection();
        msvc6::String_AssignSubstr(&selected, nullptr, listBox->GetItems()->At(index), 0, g_stringNpos.get());
    }
    listBox->Clear();
    for (std::uint32_t b = 0; b < groups->length; ++b) {
        const std::int32_t k = ClampedIndex(*groups, static_cast<std::int32_t>(b),
                                            S3RE_CALL(kGroupResize, watcom::LobbyGroupVector_Resize));
        msvc6::String name;  // constructed by GetName
        const msvc6::String* const text = (groups->Elements() + k)->GetName(&name);
        listBox->AddItem(text, 0u);
        msvc6::detail::Erase(&name, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&name, nullptr, 1);
    }
    // 0x447e05: select the old text again.
    watcom::StringVector& items = *listBox->GetItems();
    std::int32_t found = 0;
    std::int32_t index = -1;
    if (items.length != 0 && items.Find(&selected, 1, &found) != 0) {
        index = found;
    }
    listBox->SetSelection(static_cast<std::uint32_t>(index), 1u);
    msvc6::detail::Erase(&selected, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&selected, nullptr, 1);
}

S3RE_HOOK(0x00447c80, CLobbyDialog_FillGroupList,decltype(&CLobbyDialog_FillGroupList), Original_CLobbyDialog_FillGroupList,
          CLobbyDialog_FillGroupList);

}  // namespace s3re::game::ui
