// CLobbyDialog::OnIdle (0x004465e0, Dirk\LobbyDialogs.cpp; b3-part5). The
// lobby dialog's idle functor: thiscall (unused) ret 4; EAX is what the
// last destructor (0x44dd10) left (the caller ignores it). Frame 0x12e0
// bytes (_chkstk), EH funcinfo of 0x6363b3.
//
// Locals (frame offsets): the chat messages +0xc8 (WCValOrderedVector
// <CChatMessage>, 0x44ce90(10, 5)), two CGroups +0x1a0 / +0x2bc (the zone
// and the channel to select; CGroup() 0x5da750), the selected text +0x30
// (a string, _Tidy(false)), the selected strings +0x58
// (WCValOrderedVector<String>, 0x414510(10, 5)), the server numbers +0x150
// (six dwords, 0x5ec1e0) and the banner +0x78 ({id, second, string name},
// 0x5ebfb0).
//
//   under the shared data's lock (+0xc8: GetLock 0x4672d0, CLock
//   0x60da00 / 0x60da20): CLobbyManager::Update(1) 0x4532f0 on the manager
//   (shared +0x164);
//   under a second lock: the error code (manager +8, 0x451100) and the
//   state (manager +0xc, 0x601270), then by state (jump table 0x447c4c):
//     1 the server page: selection changed / found (0x457930 / 0x457940),
//       the selected text (0x4575f0) and strings (0x457790), the state
//       group's numbers (0x452390(0), GetBlock84 0x5db500) and its last
//       banner record (GetVector100 0x5db560, last 0x44c620);
//     2 the zones: the zone to select = state group 2 (operator= 0x5db590),
//       the zones +0x5d8c = group 1's vector +0xb8, the channels +0x5da8 =
//       group 2's (resize(0) 0x44e400 + assign 0x44e3c0 unless the same);
//     3 the chat: TakeChatMessages 0x454170 into the local vector, the
//       players +0x5dfc (group 0's +0x9c), the games +0x5dc4 (+0xb8), the
//       group name +0x5e38, the private chats +0x5e18 (client +0x160,
//       0x5dd690);
//     4 the games +0x5dc4 = MergeGroupLists 0x4570f0;
//     5 nothing;
//     6 the group page: the groups +0x5de0 (group 1's +0xb8), whether
//       group 2 is valid (0x5da3a0), found / changed, the selection
//       position +0x5e34 (0x457570), the selected text and strings, the
//       selection (index, count) (0x4579f0);
//   an error code: "Lobbyfehler #%i" in a message box (the menu thread
//   +0xc0, ShowMessageBox 0x496d50), then ClearSuspended 0x451110 under the
//   lock;
//   SetZone(state) 0x447f00; ProcessStatusMessages 0x4482d0: false (the
//   lobby was left): the locals destroyed and back; otherwise
//   CloseDownloadDialog 0x448960 and by state (jump table 0x447c64):
//     1 ShowServerInfo 0x448d20 (found, changed, &text, strings by value,
//       numbers, banner by value);
//     2 the zone list +0x12b8 (name, text) and the channel list +0x1878
//       (name, member count "%i", text; colour 0xff when GetFlag80), each
//       selecting the local group's line (the vector's find, vtable slot
//       3) or none;
//     3 Refresh 0x449b40 (&messages); 4 FillGameList 0x44aeb0 (+0x46d8);
//     6 FillGroupList 0x447c80 (+0x52d0, +0x5de0), then the info text
//       +0x5738 / caption +0x5d48: text 0x90059 (no group), 0x9005a (no
//       selection), or when the selection changed: 0x9005b (nothing
//       selected), else "%s %i %s %i %s" (0x9005c, index + 1, 0x9005d,
//       count, 0x9005e) and the text and "" inserted in front of the
//       strings, which are appended to the view (ScrollTo(0));
//   the element's vtable slot 7 (virtual base +4); the locals destroyed
//   (the strings vector inline: elements 0x44e300 up to +0x10, operator
//   delete).
// Every temporary string is destroyed as erase(0, npos) + _Tidy(true).
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0); the flags read in states that don't set them (ours 0).
// Not mirrored: the unwinding (funcinfo of 0x6363b3), but for ~CLock of
// the shared data's three locks (EH states 6, 7 and 36).
// Evidence (t7): the in-process tests LobbyOnIdle_* below and the emulator
// spec CLobbyDialog_OnIdle (specs/ui.py).

#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menus_layout.h"
#include "game/call.h"
#include "msvc6/string.h"
#include "game/texts.h"
#include "game/ui/lobby_server_info.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/lobby_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/try_finally.h"
#include "watcom/vector_lifetime.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

// The functions called here.
namespace s3re::game::ui {
std::uint32_t __fastcall CLobbyManager_IsSuspended(const CLobbyManager* self, void*);  // 0x451100
}  // namespace s3re::game::ui
namespace s3re::game {
::s3re::game::lobby::ImageDescription* __fastcall Lobby_CImageDescription_Construct(::s3re::game::lobby::ImageDescription* self, void*);  // 0x5ebfb0
std::uint32_t* __fastcall Lobby_CGamePlayerStatus_Construct(std::uint32_t* self, void*);  // 0x5ec1e0
}  // namespace s3re::game
namespace s3re::msvc6 {
s3re::msvc6::String* __fastcall ScalarDeletingDestructor_44e300(s3re::msvc6::String* self, void*, std::uint32_t flags);  // 0x44e300
}  // namespace s3re::msvc6
namespace s3re::watcom {
struct VectorBase;
s3re::watcom::VectorBase* __fastcall StringVector_CopyConstruct(s3re::watcom::VectorBase* self, void*, const s3re::watcom::VectorBase* from);  // 0x409c40
s3re::watcom::VectorBase* __fastcall VectorConstructor_414510(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // 0x414510
s3re::game::lobby::ImageDescription* __fastcall LobbyImageDescriptionVector_Last(s3re::watcom::VectorBase* self, void*, s3re::game::lobby::ImageDescription* result);  // 0x44c620
s3re::watcom::VectorBase* __fastcall VectorConstructor_44ce90(s3re::watcom::VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);  // 0x44ce90
void* __fastcall LobbyStringVector_Assign_44cf10(s3re::watcom::VectorBase* self, void*, const s3re::watcom::VectorBase* from);  // 0x44cf10
std::uint32_t __fastcall StringVectorDestructor_44cf50(s3re::watcom::VectorBase* self, void*);  // 0x44cf50
std::uint32_t __fastcall ElementVectorDestructor_44dd10(s3re::watcom::VectorBase* self, void*);  // 0x44dd10
std::uint32_t __fastcall LobbyStringVector_Resize_44e340(s3re::watcom::VectorBase* self, void*, std::uint32_t n);  // 0x44e340
}  // namespace s3re::watcom

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_static_text.cpp
void __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
std::int32_t __cdecl Crt_sprintf(char* buffer, const char* format, ...);
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace oi {
constexpr Dword kInitialCapacity = 10;
constexpr Dword kGrowBy = 5;

// The lobby manager's states.
constexpr auto kFindExact = static_cast<watcom::FindMode>(1);
constexpr Dword kStateServer = 1;
constexpr Dword kStateZones = 2;
constexpr Dword kStateChat = 3;
constexpr Dword kStateGameList = 4;
constexpr Dword kStateGroupInfo = 6;
// GetStateGroup's `which`.
constexpr Dword kGroupMain = 0;
constexpr Dword kGroupFirst = 1;
constexpr Dword kGroupSecond = 2;

constexpr Dword kNoGroupText = 0x90059;      // raw-ok: a text id
constexpr Dword kNoSelectionText = 0x9005a;  // raw-ok: a text id
constexpr Dword kNothingSelectedText = 0x9005b;  // raw-ok: a text id
constexpr Dword kSelectionText1 = 0x9005c;   // raw-ok: a text id
constexpr Dword kSelectionText2 = 0x9005d;   // raw-ok: a text id
constexpr Dword kSelectionText3 = 0x9005e;   // raw-ok: a text id
constexpr Dword kFlaggedColour = 0xff;       // raw-ok: a colour
constexpr Dword kNone = 0xffffffffu;
constexpr Dword kMessageBoxOk = 1;
constexpr Dword kUpdateArgument = 1;
constexpr Dword kSelectAndShow = 1;
constexpr std::uint32_t kBufferBytes = 0x400;

// Callees.
S3RE_CODE_CONSTANT std::uintptr_t kChatVectorConstruct = S3RE_CODE(0x0044ce90, VectorConstructor_44ce90);
S3RE_CODE_CONSTANT std::uintptr_t kChatVectorDestroy = S3RE_CODE(0x0044dd10, ElementVectorDestructor_44dd10);
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorConstruct = S3RE_CODE(0x00414510, VectorConstructor_414510);
S3RE_CODE_CONSTANT std::uintptr_t kZeroSixDwords = S3RE_CODE(0x005ec1e0, Lobby_CGamePlayerStatus_Construct);
S3RE_CODE_CONSTANT std::uintptr_t kBannerConstruct = S3RE_CODE(0x005ebfb0, Lobby_CImageDescription_Construct);
S3RE_CODE_CONSTANT std::uintptr_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);
S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kManagerUpdate = S3RE_CODE(0x004532f0, CLobbyManager_Update);
S3RE_CODE_CONSTANT std::uintptr_t kManagerState = S3RE_CODE(0x00601270, Lobby_MemoryBlock_Size);     // Lobby::CMemoryBlock::Size (folded: +0xc)
S3RE_CODE_CONSTANT std::uintptr_t kTakeSelectionChanged = S3RE_CODE(0x00457930, CLobbyManager_TakeSelectionChanged);
S3RE_CODE_CONSTANT std::uintptr_t kFindSelectedEntry = S3RE_CODE(0x00457940, CLobbyManager_FindSelectedEntry);
S3RE_CODE_CONSTANT std::uintptr_t kGetSelectedText = S3RE_CODE(0x004575f0, CLobbyManager_GetSelectedText);
S3RE_CODE_CONSTANT std::uintptr_t kGetSelectedStrings = S3RE_CODE(0x00457790, CLobbyManager_GetSelectedStrings);
S3RE_CODE_CONSTANT std::uintptr_t kGetSelectionPosition = S3RE_CODE(0x00457570, CLobbyManager_GetSelectionPosition);
S3RE_CODE_CONSTANT std::uintptr_t kGetSelection = S3RE_CODE(0x004579f0, CLobbyManager_GetSelection);
S3RE_CODE_CONSTANT std::uintptr_t kGetStateGroup = S3RE_CODE(0x00452390, CLobbyManager_GetStateGroup);
S3RE_CODE_CONSTANT std::uintptr_t kTakeChatMessages = S3RE_CODE(0x00454170, CLobbyManager_TakeChatMessages);
S3RE_CODE_CONSTANT std::uintptr_t kMergeGroupLists = S3RE_CODE(0x004570f0, CLobbyManager_MergeGroupLists);
S3RE_CODE_CONSTANT std::uintptr_t kClearSuspended = S3RE_CODE(0x00451110, CLobbyManager_ClearSuspended);
S3RE_CODE_CONSTANT std::uintptr_t kGetPrivateChats = S3RE_CODE(0x005dd690, LobbyClient_CLobbyClient_GetPrivateChats);
S3RE_CODE_CONSTANT std::uintptr_t kGroupBlock84 = S3RE_CODE(0x005db500, LobbyClient_CGroup_GetServerNumbers);
S3RE_CODE_CONSTANT std::uintptr_t kGroupVector100 = S3RE_CODE(0x005db560, LobbyClient_CGroup_GetImages);
S3RE_CODE_CONSTANT std::uintptr_t kGroupVectorB8 = S3RE_CODE(0x005db540, LobbyClient_CGroup_GetGroups);
S3RE_CODE_CONSTANT std::uintptr_t kGroupVector9c = S3RE_CODE(0x005db530, LobbyClient_CGroup_GetPlayers);
S3RE_CODE_CONSTANT std::uintptr_t kGroupName = S3RE_CODE(0x005db130, LobbyClient_CGroup_GetName);
S3RE_CODE_CONSTANT std::uintptr_t kGroupText = S3RE_CODE(0x005db260, LobbyClient_CGroup_GetText);
S3RE_CODE_CONSTANT std::uintptr_t kGroupMemberCount = S3RE_CODE(0x005db4f0, LobbyClient_CGroup_GetPlayerCount);  // GetCountOr78
S3RE_CODE_CONSTANT std::uintptr_t kGroupFlag80 = S3RE_CODE(0x005db520, LobbyClient_CGroup_GetFlag80);
S3RE_CODE_CONSTANT std::uintptr_t kRecordLast = S3RE_CODE(0x0044c620, LobbyImageDescriptionVector_Last);       // WCValOrderedVector<CImageDescription>::last
S3RE_CODE_CONSTANT std::uintptr_t kGroupIndex = S3RE_CODE(0x0044d600, LobbyGroupVector_FixIndex);       // base_index_check of a CGroup vector
S3RE_CODE_CONSTANT std::uintptr_t kStringsResize = S3RE_CODE(0x0044e340, LobbyStringVector_Resize_44e340);
S3RE_CODE_CONSTANT std::uintptr_t kStringsAssign = S3RE_CODE(0x0044cf10, LobbyStringVector_Assign_44cf10);
S3RE_CODE_CONSTANT std::uintptr_t kStringsDestroy = S3RE_CODE(0x0044cf50, StringVectorDestructor_44cf50);   // WCBareVectorBase<String> (ordered)
S3RE_CODE_CONSTANT std::uintptr_t kStringsDestroyBase = S3RE_CODE(0x00414770, StringVectorDestructor_414770);
S3RE_CODE_CONSTANT std::uintptr_t kStringsCopy = S3RE_CODE(0x00409c40, StringVector_CopyConstruct);
S3RE_CODE_CONSTANT std::uintptr_t kStringsInsertAt = S3RE_CODE(0x004148a0, StringVector_InsertAt);
S3RE_CODE_CONSTANT std::uintptr_t kStringsIndex = S3RE_CODE(0x00428c80, WCValOrderedVector_String_IndexCheck);
S3RE_CODE_CONSTANT std::uintptr_t kStringDelete = S3RE_CODE(0x0044e300, ScalarDeletingDestructor_44e300);     // String's scalar deleting destructor
S3RE_CODE_CONSTANT std::uintptr_t kGroupsResize = S3RE_CODE(0x0044e400, LobbyGroupVector_Resize);
S3RE_CODE_CONSTANT std::uintptr_t kGroupsAssign = S3RE_CODE(0x0044e3c0, LobbyGroupVector_Assign);
S3RE_CODE_CONSTANT std::uintptr_t kGroupsDestroy = S3RE_CODE(0x0044d690, ElementVectorDestructor_44d690);
S3RE_CODE_CONSTANT std::uintptr_t kPlayersResize = S3RE_CODE(0x0044e3a0, LobbyPlayerVector_Resize);
S3RE_CODE_CONSTANT std::uintptr_t kPlayersAssign = S3RE_CODE(0x0044e360, LobbyPlayerVector_Assign);
S3RE_CODE_CONSTANT std::uintptr_t kChatsResize = S3RE_CODE(0x0044e460, LobbyPrivateChatVector_Resize);
S3RE_CODE_CONSTANT std::uintptr_t kChatsAssign = S3RE_CODE(0x0044e420, LobbyPrivateChatVector_Assign);
S3RE_CODE_CONSTANT std::uintptr_t kChatsDestroy = S3RE_CODE(0x0044db90, ElementVectorDestructor_44db90);
S3RE_CODE_CONSTANT std::uintptr_t kMessagesResize = S3RE_CODE(0x0044e4c0, LobbyChatMessageVector_Resize);
S3RE_CODE_CONSTANT std::uintptr_t kMessagesAssign = S3RE_CODE(0x0044e480, LobbyChatMessageVector_Assign);
S3RE_CODE_CONSTANT std::uintptr_t kMessagesDestroy = S3RE_CODE(0x0044de40, ElementVectorDestructor_44de40);
S3RE_CODE_CONSTANT std::uintptr_t kCompareChars = S3RE_CODE(0x0040a140, String_CompareChars);     // std::string::compare(pos, n, s, count)
constexpr std::uint32_t kSprintf = 0x0061f27e;
S3RE_CODE_CONSTANT std::uintptr_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);
S3RE_CODE_CONSTANT std::uintptr_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);
constexpr std::uint32_t kSetStaticText = 0x0041c810;    // CStaticText::SetText (string by value)
S3RE_CODE_CONSTANT std::uintptr_t kClearView = S3RE_CODE(0x00420730, CTextView_Clear);        // CTextView::Clear
S3RE_CODE_CONSTANT std::uintptr_t kAppendLine = S3RE_CODE(0x00420a40, CTextView_AppendLine);       // CTextView::AppendLine
S3RE_CODE_CONSTANT std::uintptr_t kScrollView = S3RE_CODE(0x00420d60, CTextView_ScrollTo);       // CTextView::ScrollTo
S3RE_CODE_CONSTANT std::uintptr_t kRemoveAllLines = S3RE_CODE(0x00423a70, CListView_RemoveAllLines);
S3RE_CODE_CONSTANT std::uintptr_t kAddLine = S3RE_CODE(0x004240f0, CListView_AddLine);
S3RE_CODE_CONSTANT std::uintptr_t kSetCellText = S3RE_CODE(0x004245c0, CListView_SetCellText);
S3RE_CODE_CONSTANT std::uintptr_t kSetCellTextColor = S3RE_CODE(0x00424780, CListView_SetCellTextColor);
S3RE_CODE_CONSTANT std::uintptr_t kSelectLine = S3RE_CODE(0x00425090, CListView_SelectLine);
S3RE_CODE_CONSTANT std::uintptr_t kSetZone = S3RE_CODE(0x00447f00, CLobbyDialog_SetZone);
S3RE_CODE_CONSTANT std::uintptr_t kProcessStatusMessages = S3RE_CODE(0x004482d0, CLobbyDialog_ProcessStatusMessages);
S3RE_CODE_CONSTANT std::uintptr_t kCloseDownloadDialog = S3RE_CODE(0x00448960, CLobbyDialog_CloseDownloadDialog);
S3RE_CODE_CONSTANT std::uintptr_t kShowServerInfo = S3RE_CODE(0x00448d20, CLobbyDialog_ShowServerInfo);
S3RE_CODE_CONSTANT std::uintptr_t kFillGroupList = S3RE_CODE(0x00447c80, CLobbyDialog_FillGroupList);
S3RE_CODE_CONSTANT std::uintptr_t kRefresh = S3RE_CODE(0x00449b40, CLobbyDialog_Refresh);
S3RE_CODE_CONSTANT std::uintptr_t kFillGameList = S3RE_CODE(0x0044aeb0, CLobbyDialog_FillGameList);
}  // namespace oi

// WCValOrderedVector<String>.
using StringVector = watcom::VectorBase;

using Banner = game::lobby::ImageDescription;

// OnIdle's locals that live across the two switches.
struct Locals {
    ChatMessageVector messages;                               // frame +0xc8
    msvc6::ObjectBytes<Group> zoneToSelect;                                       // frame +0x1a0
    msvc6::ObjectBytes<Group> channelToSelect;                                    // frame +0x2bc (never assigned)
    String text;                                              // frame +0x30
    StringVector strings;                                     // frame +0x58
    Dword stats[6];                                           // frame +0x150
    Banner banner;                                            // frame +0x78
    Dword error = 0;                                          // frame +0x44
    Dword state = 0;                                          // frame +0xc4
    bool selectionChanged = false;                            // frame +0x18
    bool found = false;                                       // frame +0x40
    bool groupValid = false;                                  // frame +0x13
    Dword selectionIndex = 0;                                 // frame +0xb8
    Dword selectionCount = 0;                                 // frame +0xbc
};

using Lock = framework::CLock;

CLobbyManager* Manager(CLobbyDialog* self) { return self->shared->lobby_manager; }

void TakeLock(CLobbyDialog* self, Lock& lock) {
    lock.Lock(self->shared->GetLock());
}

// dst = src (a Watcom vector's resize(0) and assign) unless the same object.
template <typename Vector>
void AssignVector(Vector& dst, const std::type_identity_t<Vector>* src) {
    if (&dst != src) {
        dst.Resize(0);
        dst.Assign(src);
    }
}

// A copy of the manager's state group `which` handed to `use`, then destroyed.
template <typename Use>
void WithStateGroup(CLobbyDialog* self, Dword which, Use use) {
    msvc6::ObjectBytes<Group> group;
    use(Manager(self)->GetStateGroup(group.get(), which));
    group->Destroy();
}

// The groups inside state group `which` into one of the dialog's lists.
void CopyGroupVector(CLobbyDialog* self, Dword which, watcom::WCValSortedVector<lobby::Group>& list) {
    WithStateGroup(self, which, [&](Group* group) { AssignVector(ListOf(list), group->GetGroups()); });
}

// text = the selected text (GetSelectedText into a temporary).
void TakeSelectedText(CLobbyDialog* self, Locals& l) {
    String selected;
    const String* const got = Manager(self)->GetSelectedText(&selected);
    l.text.AssignSubstr(got, 0, msvc6::detail::Npos());
    EraseAndTidy(&selected);
}

// strings = the selected strings (through a temporary vector).
void TakeSelectedStrings(CLobbyDialog* self, Locals& l) {
    StringVector temp;
    const StringVector* const got = Manager(self)->GetSelectedStrings(&temp);
    if (&l.strings != got) {
        S3RE_CALL(oi::kStringsResize, watcom::LobbyStringVector_Resize_44e340)(&l.strings, nullptr, 0);
        S3RE_CALL(oi::kStringsAssign, watcom::LobbyStringVector_Assign_44cf10)(&l.strings, nullptr, got);
    }
    watcom::DestroyVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&temp);
}

// ---------------------------------------------------------------------------
// Under the lock: the manager's news by state (0x446744..0x446e4c)
// ---------------------------------------------------------------------------

void TakeServerState(CLobbyDialog* self, Locals& l) {  // 0x446744
    l.selectionChanged = (Manager(self)->TakeSelectionChanged() & 0xff) != 0;
    l.found = (Manager(self)->FindSelectedEntry() & 0xff) != 0;
    TakeSelectedText(self, l);
    TakeSelectedStrings(self, l);
    WithStateGroup(self, oi::kGroupMain, [&](Group* group) {
        Dword block[6];
        const Dword* const numbers = group->GetServerNumbers(block);
        std::memcpy(l.stats, numbers, sizeof(l.stats));
    });
    WithStateGroup(self, oi::kGroupMain, [&](Group* group) {
        Banner record;
        const Banner* const last =
            S3RE_CALL(oi::kRecordLast, watcom::LobbyImageDescriptionVector_Last)(group->GetImages(), nullptr, &record);
        l.banner.id = last->id;
        l.banner.second = last->second;
        l.banner.name.AssignSubstr(&last->name, 0, msvc6::detail::Npos());
        EraseAndTidy(&record.name);
    });
}

void TakeZonesState(CLobbyDialog* self, Locals& l) {  // 0x446935
    WithStateGroup(self, oi::kGroupSecond, [&](Group* group) { l.zoneToSelect->Assign(group); });
    CopyGroupVector(self, oi::kGroupFirst, self->zones);
    CopyGroupVector(self, oi::kGroupSecond, self->channels);
}

void TakeChatState(CLobbyDialog* self, Locals& l) {  // 0x446a31
    {
        ChatMessageVector temp;
        AssignVector(l.messages, static_cast<const ChatMessageVector*>(Manager(self)->TakeChatMessages(&temp)));
        watcom::DestroyVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(&temp);
    }
    WithStateGroup(self, oi::kGroupMain,
                   [&](Group* group) { AssignVector(ListOf(self->players), group->GetPlayers()); });
    CopyGroupVector(self, oi::kGroupMain, self->games);
    WithStateGroup(self, oi::kGroupMain, [&](Group* group) {
        String name;
        const auto* got = group->GetName(&name);
        self->group_name.AssignSubstr(got, 0, msvc6::detail::Npos());
        EraseAndTidy(&name);
    });
    {
        PrivateChatVector temp;
        AssignVector(ListOf(self->private_chats), self->shared->lobby_client->GetPrivateChats(&temp));
        watcom::DestroyVectorOf<watcom::WCValOrderedVector<lobby::PrivateChat>>(&temp);
    }
}

void TakeGameListState(CLobbyDialog* self) {  // 0x446c39
    GroupVector temp;
    AssignVector(ListOf(self->games), static_cast<const GroupVector*>(Manager(self)->MergeGroupLists(&temp)));
    watcom::DestroyVectorOf<watcom::WCValSortedVector<lobby::Group>>(&temp);
}

void TakeGroupInfoState(CLobbyDialog* self, Locals& l) {  // 0x446c9a
    CopyGroupVector(self, oi::kGroupFirst, self->groups);
    WithStateGroup(self, oi::kGroupSecond, [&](Group* group) { l.groupValid = group->IsValid(); });
    l.found = (Manager(self)->FindSelectedEntry() & 0xff) != 0;
    l.selectionChanged = (Manager(self)->TakeSelectionChanged() & 0xff) != 0;
    self->selection_position = Manager(self)->GetSelectionPosition();
    TakeSelectedText(self, l);
    TakeSelectedStrings(self, l);
    Manager(self)->GetSelection(&l.selectionIndex, &l.selectionCount);
}

void TakeManagerState(CLobbyDialog* self, Locals& l) {
    Lock lock;
    TakeLock(self, lock);
    S3RE_TRY {
        l.error = S3RE_CALL(fn::kGetMember8, CLobbyManager_IsSuspended)(Manager(self), nullptr);
        l.state = Manager(self)->GetState();
        switch (l.state) {
        case oi::kStateServer: TakeServerState(self, l); break;
        case oi::kStateZones: TakeZonesState(self, l); break;
        case oi::kStateChat: TakeChatState(self, l); break;
        case oi::kStateGameList: TakeGameListState(self); break;
        case oi::kStateGroupInfo: TakeGroupInfoState(self, l); break;
        default: break;  // 5 (hosting) and anything else: nothing
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 7
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

// "Lobbyfehler #%i" in a message box, then the manager's error cleared
// (0x446e65).
void ShowLobbyError(CLobbyDialog* self, Dword error) {
    char buffer[oi::kBufferBytes];
    S3RE_CALL(oi::kSprintf, msvc6::Crt_sprintf)(buffer, texts::kLobbyErrorFormat.c_str(), error);
    String message;
    BuildText(&message, buffer, EmptyStart::kTidy, TextTemp::kConstruct);
    self->menu_thread
        ->ShowMessageBox(&message, oi::kMessageBoxOk);
    EraseAndTidy(&message);
    Lock lock;
    TakeLock(self, lock);
    S3RE_TRY {
        Manager(self)->ClearSuspended();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 36
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

// ---------------------------------------------------------------------------
// The pages (0x447043..0x447a8a)
// ---------------------------------------------------------------------------

void ShowServerPage(CLobbyDialog* self, Locals& l) {  // 0x447043
    ServerInfoArgs args;
    args.banner.id = l.banner.id;
    args.banner.second = l.banner.second;
    const std::uint8_t allocator = 0;
    msvc6::String_FromSubstr(&args.banner.name, nullptr, &l.banner.name, 0, kAllChars, &allocator);
    std::memcpy(args.stats, l.stats, sizeof(args.stats));
    S3RE_CALL(oi::kStringsCopy, watcom::StringVector_CopyConstruct)(&args.lines, nullptr, &l.strings);
    args.received = l.found ? 1 : 0;
    args.showMotd = l.selectionChanged ? 1 : 0;
    args.title = &l.text;
    S3RE_CALL(oi::kShowServerInfo, CLobbyDialog_ShowServerInfo)(self, nullptr, args);
}

Group* GroupAt(GroupVector& groups, Dword i) {
    const Dword index = groups.FixIndex(i);
    return groups.Elements() + index;
}

// A list cell from a CGroup string getter (name or text).
void SetGroupCell(ui::CListView& list, GroupVector& groups, Dword line, Dword column,
                  String* (Group::*getter)(String*)) {
    String cell;
    list.SetCellText(line, column, (GroupAt(groups, line)->*getter)(&cell));
    EraseAndTidy(&cell);
}

// Selects the line of `group` in `groups`, or none.
void SelectGroup(ui::CListView& list, watcom::WCValSortedVector<lobby::Group>& groups, const Group* group) {
    std::int32_t line = 0;
    Dword selected = oi::kNone;
    if (groups.length != 0 && groups.Find(group, oi::kFindExact, &line) != 0) {
        selected = line;
    }
    list.SelectLine(selected, oi::kSelectAndShow);
}

void FillZoneList(CLobbyDialog* self, Locals& l) {  // 0x4470d1
    ui::CListView& list = self->zone_list;
    list.RemoveAllLines();
    for (Dword i = 0; i < self->zones.length; ++i) {
        list.AddLine(oi::kNone, 0);
        SetGroupCell(list, ListOf(self->zones), i, 0, &Group::GetName);
        SetGroupCell(list, ListOf(self->zones), i, 1, &Group::GetText);
    }
    SelectGroup(list, self->zones, l.zoneToSelect.get());
}

void FillChannelList(CLobbyDialog* self, Locals& l) {  // 0x447220
    ui::CListView& list = self->channel_list;
    GroupVector& channels = ListOf(self->channels);
    list.RemoveAllLines();
    for (Dword i = 0; i < channels.length; ++i) {
        char buffer[oi::kBufferBytes];
            S3RE_CALL(oi::kSprintf, msvc6::Crt_sprintf)(buffer, texts::kIntFormat.c_str(),
                                                                  GroupAt(channels, i)->GetPlayerCount());
        list.AddLine(oi::kNone, 0);
        SetGroupCell(list, channels, i, 0, &Group::GetName);
        {
            String members;
            BuildText(&members, buffer, EmptyStart::kTidy, TextTemp::kAssign);
            list.SetCellText(i, 1, &members);
            EraseAndTidy(&members);
        }
        SetGroupCell(list, channels, i, 2, &Group::GetText);
        if ((GroupAt(channels, i)->GetFlag80() & 0xff) != 0) {
            for (Dword column = 0; column < 3; ++column) {
                list.SetCellTextColor(i, column, oi::kFlaggedColour);
            }
        }
    }
    SelectGroup(list, self->channels, l.channelToSelect.get());
}

// The caption +0x5d48 = text (a string by value built in the argument area).
void SetCaption(CLobbyDialog* self, const char* text) {
    String argument;
    BuildText(&argument, text, EmptyStart::kTidy, TextTemp::kAssign);
    S3RE_CALL(oi::kSetStaticText, CStaticText_SetText)(&self->info_caption, nullptr,
                                                       argument);
}

const char* Text(CLobbyDialog* self, Dword id) {
    return self->graphics->TextAddress(id, kAllChars);
}

// The selection's line "<text> <index + 1> <text> <count> <text>" and the
// selected text and "" in front of the strings (0x447836).
void DescribeSelection(CLobbyDialog* self, Locals& l) {
    // The texts in the original's order: the last argument first.
    const char* third = Text(self, oi::kSelectionText3);
    const char* second = Text(self, oi::kSelectionText2);
    const char* first = Text(self, oi::kSelectionText1);
    char buffer[oi::kBufferBytes];
    S3RE_CALL(oi::kSprintf, msvc6::Crt_sprintf)(buffer, texts::kDownloadProgressFormat.c_str(), first,
                                                              l.selectionIndex + 1, second, l.selectionCount, third);
    SetCaption(self, buffer);
    S3RE_CALL(oi::kStringsInsertAt, watcom::StringVector_InsertAt)(&l.strings, nullptr, 0, &l.text);
    String empty;
    BuildText(&empty, texts::kEmpty.c_str(), EmptyStart::kTidy, TextTemp::kConstruct);
    S3RE_CALL(oi::kStringsInsertAt, watcom::StringVector_InsertAt)(&l.strings, nullptr, 1, &empty);
    EraseAndTidy(&empty);
}

void ShowGroupInfoPage(CLobbyDialog* self, Locals& l) {  // 0x447527
    self->FillGroupList(&self->group_list, &ListOf(self->groups));
    ui::CTextView& view = self->info_view;
    if (!l.groupValid) {
        view.Clear();
        SetCaption(self, Text(self, oi::kNoGroupText));
        return;
    }
    if (!l.found) {
        view.Clear();
        SetCaption(self, Text(self, oi::kNoSelectionText));
        return;
    }
    if (!l.selectionChanged) {
        return;
    }
    view.Clear();
    const bool noText = static_cast<std::uint32_t>(S3RE_CALL(oi::kCompareChars, msvc6::String_CompareChars)(&l.text, nullptr, 0, l.text.len, texts::kEmpty.c_str(), 0)) == 0;
    if (noText && l.strings.length == 0) {
        SetCaption(self, Text(self, oi::kNothingSelectedText));
    } else {
        DescribeSelection(self, l);
    }
    for (Dword i = 0; i < l.strings.length; ++i) {
        const Dword index = S3RE_CALL(oi::kStringsIndex, WCValOrderedVector_String_IndexCheck)(&l.strings, nullptr, i);
        view.AppendLine(static_cast<const String*>(l.strings.data) + index, 1);
    }
    view.ScrollTo(0);
}

void ShowPage(CLobbyDialog* self, Locals& l) {
    switch (l.state) {
    case oi::kStateServer: ShowServerPage(self, l); break;
    case oi::kStateZones:
        FillZoneList(self, l);
        FillChannelList(self, l);
        break;
    case oi::kStateChat: self->Refresh(&l.messages); break;
    case oi::kStateGameList: self->FillGameList(&self->game_list); break;
    case oi::kStateGroupInfo: ShowGroupInfoPage(self, l); break;
    default: break;
    }
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnIdle(CLobbyDialog* self, void* edx, std::uintptr_t unused);
using LobbyOnIdleFn = decltype(&CLobbyDialog_OnIdle);

S3RE_HOOK(0x004465e0, CLobbyDialog_OnIdle, LobbyOnIdleFn, Original_CLobbyDialog_OnIdle, CLobbyDialog_OnIdle);

// Purpose: Keeps the lobby dialog up to date while it is open: takes what
// the lobby manager collected (server info, zones and channels, chat
// messages and players, games, group details), reports a lobby error, and
// refreshes the page of the current lobby state.
std::uint32_t __fastcall CLobbyDialog_OnIdle(CLobbyDialog* self, void*, std::uintptr_t) {
    Locals l;
    watcom::ConstructVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(&l.messages, oi::kInitialCapacity, oi::kGrowBy);
    l.zoneToSelect->Construct();
    l.channelToSelect->Construct();
    l.text.allocator = 0;
    msvc6::String_Tidy(&l.text, nullptr, 0);
    watcom::ConstructVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&l.strings, oi::kInitialCapacity, oi::kGrowBy);
    S3RE_CALL(oi::kZeroSixDwords, Lobby_CGamePlayerStatus_Construct)(l.stats, nullptr);
    S3RE_CALL(oi::kBannerConstruct, Lobby_CImageDescription_Construct)(&l.banner, nullptr);
    {
        Lock lock;
        TakeLock(self, lock);
        S3RE_TRY {
            Manager(self)->Update(oi::kUpdateArgument);
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 6
                lock.Unlock();
            }
        } S3RE_END;
        lock.Unlock();
    }
    TakeManagerState(self, l);
    if (l.error != 0) {
        ShowLobbyError(self, l.error);
    }
    self->SetZone(l.state);
    if ((self->ProcessStatusMessages() & 0xff) == 0) {
        // The lobby was left (0x446fbb).
        EraseAndTidy(&l.banner.name);
        watcom::DestroyVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&l.strings);
    } else {
        self->CloseDownloadDialog();
        ShowPage(self, l);
        self->Element()->Invalidate();
        EraseAndTidy(&l.banner.name);
        watcom::DestroyVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&l.strings);
    }
    EraseAndTidy(&l.text);
    l.channelToSelect->Destroy();
    l.zoneToSelect->Destroy();
    return watcom::DestroyVectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(&l.messages);
}

}  // namespace s3re::game::ui
