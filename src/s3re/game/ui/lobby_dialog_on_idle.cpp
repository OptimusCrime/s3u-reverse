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
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
void __cdecl Crt_sprintf();
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace oi {
// The dialog's fields.
constexpr std::uint32_t kElementVbPtr = 0x4;
constexpr std::uint32_t kGraphics = 0xc4;      // CGraphicsData*
constexpr std::uint32_t kSharedData = 0xc8;    // CMenuSharedData*
constexpr std::uint32_t kSharedClient = 0x160;   // LobbyClient::CLobbyClient*
constexpr std::uint32_t kSharedManager = 0x164;  // CLobbyManager*
constexpr std::uint32_t kZoneList = 0x12b8;    // CListView
constexpr std::uint32_t kChannelList = 0x1878;  // CListView
constexpr std::uint32_t kGameList = 0x46d8;
constexpr std::uint32_t kGroupList = 0x52d0;
constexpr std::uint32_t kInfoView = 0x5738;    // CTextView
constexpr std::uint32_t kZones = 0x5d8c;       // WCValOrderedVector<CGroup> (count +0x5da0)
constexpr std::uint32_t kChannels = 0x5da8;    // WCValOrderedVector<CGroup> (count +0x5dbc)
constexpr std::uint32_t kGames = 0x5dc4;       // WCValOrderedVector<CGroup>
constexpr std::uint32_t kGroups = 0x5de0;      // WCValOrderedVector<CGroup>
constexpr std::uint32_t kPlayers = 0x5dfc;     // WCValOrderedVector<CPlayer>
constexpr std::uint32_t kPrivateChats = 0x5e18;  // WCValOrderedVector<CPrivateChat>
constexpr std::uint32_t kSelectionPosition = 0x5e34;
constexpr std::uint32_t kDialogGroupName = 0x5e38;  // string

// Watcom vectors.
constexpr std::uint32_t kVectorBytes = 0x1c;
constexpr std::uint32_t kVectorData = 8;
constexpr std::uint32_t kVectorCapacity = 0x10;  // the inlined destructor's loop bound
constexpr std::uint32_t kVectorCount = 0x14;
constexpr std::uint32_t kFindSlot = 0xc;  // vtable slot 3: find(const T&, n, unsigned* index)
constexpr std::uint32_t kStringBytes = 0x10;
constexpr Dword kInitialCapacity = 10;
constexpr Dword kGrowBy = 5;
constexpr std::uint32_t kElementRedrawSlot = 0x1c;  // vtable slot 7 of the element

// The lobby manager's states.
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
S3RE_CODE_CONSTANT std::uint32_t kChatVectorConstruct = S3RE_CODE(0x0044ce90, VectorConstructor_44ce90);
S3RE_CODE_CONSTANT std::uint32_t kChatVectorDestroy = S3RE_CODE(0x0044dd10, ElementVectorDestructor_44dd10);
S3RE_CODE_CONSTANT std::uint32_t kStringVectorConstruct = S3RE_CODE(0x00414510, VectorConstructor_414510);
S3RE_CODE_CONSTANT std::uint32_t kZeroSixDwords = S3RE_CODE(0x005ec1e0, Lobby_ZeroSixDwords_5ec1e0);
S3RE_CODE_CONSTANT std::uint32_t kBannerConstruct = S3RE_CODE(0x005ebfb0, Lobby_Init_5ebfb0);
S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);
S3RE_CODE_CONSTANT std::uint32_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);
S3RE_CODE_CONSTANT std::uint32_t kManagerUpdate = S3RE_CODE(0x004532f0, CLobbyManager_Update);
S3RE_CODE_CONSTANT std::uint32_t kManagerState = S3RE_CODE(0x00601270, Lobby_MemoryBlock_Size);     // Lobby::CMemoryBlock::Size (folded: +0xc)
S3RE_CODE_CONSTANT std::uint32_t kTakeSelectionChanged = S3RE_CODE(0x00457930, CLobbyManager_TakeSelectionChanged);
S3RE_CODE_CONSTANT std::uint32_t kFindSelectedEntry = S3RE_CODE(0x00457940, CLobbyManager_FindSelectedEntry);
S3RE_CODE_CONSTANT std::uint32_t kGetSelectedText = S3RE_CODE(0x004575f0, CLobbyManager_GetSelectedText);
S3RE_CODE_CONSTANT std::uint32_t kGetSelectedStrings = S3RE_CODE(0x00457790, CLobbyManager_GetSelectedStrings);
S3RE_CODE_CONSTANT std::uint32_t kGetSelectionPosition = S3RE_CODE(0x00457570, CLobbyManager_GetSelectionPosition);
S3RE_CODE_CONSTANT std::uint32_t kGetSelection = S3RE_CODE(0x004579f0, CLobbyManager_GetSelection);
S3RE_CODE_CONSTANT std::uint32_t kGetStateGroup = S3RE_CODE(0x00452390, CLobbyManager_GetStateGroup);
S3RE_CODE_CONSTANT std::uint32_t kTakeChatMessages = S3RE_CODE(0x00454170, CLobbyManager_TakeChatMessages);
S3RE_CODE_CONSTANT std::uint32_t kMergeGroupLists = S3RE_CODE(0x004570f0, CLobbyManager_MergeGroupLists);
S3RE_CODE_CONSTANT std::uint32_t kClearSuspended = S3RE_CODE(0x00451110, CLobbyManager_ClearSuspended);
S3RE_CODE_CONSTANT std::uint32_t kGetPrivateChats = S3RE_CODE(0x005dd690, LobbyClient_CLobbyClient_GetPrivateChats);
S3RE_CODE_CONSTANT std::uint32_t kGroupBlock84 = S3RE_CODE(0x005db500, LobbyClient_CGroup_GetBlock84);
S3RE_CODE_CONSTANT std::uint32_t kGroupVector100 = S3RE_CODE(0x005db560, LobbyClient_CGroup_GetVector100);
S3RE_CODE_CONSTANT std::uint32_t kGroupVectorB8 = S3RE_CODE(0x005db540, LobbyClient_CGroup_GetVectorB8);
S3RE_CODE_CONSTANT std::uint32_t kGroupVector9c = S3RE_CODE(0x005db530, LobbyClient_CGroup_GetVector9c);
S3RE_CODE_CONSTANT std::uint32_t kGroupName = S3RE_CODE(0x005db130, LobbyClient_CGroup_GetName);
S3RE_CODE_CONSTANT std::uint32_t kGroupText = S3RE_CODE(0x005db260, LobbyClient_CGroup_GetText);
S3RE_CODE_CONSTANT std::uint32_t kGroupMemberCount = S3RE_CODE(0x005db4f0, LobbyClient_CGroup_GetCountOr78);  // GetCountOr78
S3RE_CODE_CONSTANT std::uint32_t kGroupFlag80 = S3RE_CODE(0x005db520, LobbyClient_CGroup_GetFlag80);
S3RE_CODE_CONSTANT std::uint32_t kRecordLast = S3RE_CODE(0x0044c620, LobbyRecord18Vector_Last);       // WCValOrderedVector<LobbyRecord18>::last
S3RE_CODE_CONSTANT std::uint32_t kGroupIndex = S3RE_CODE(0x0044d600, LobbyGroupVector_FixIndex);       // base_index_check of a CGroup vector
S3RE_CODE_CONSTANT std::uint32_t kStringsResize = S3RE_CODE(0x0044e340, LobbyStringVector_Resize_44e340);
S3RE_CODE_CONSTANT std::uint32_t kStringsAssign = S3RE_CODE(0x0044cf10, LobbyStringVector_Assign_44cf10);
S3RE_CODE_CONSTANT std::uint32_t kStringsDestroy = S3RE_CODE(0x0044cf50, StringVectorDestructor_44cf50);   // WCBareVectorBase<String> (ordered)
S3RE_CODE_CONSTANT std::uint32_t kStringsDestroyBase = S3RE_CODE(0x00414770, StringVectorDestructor_414770);
S3RE_CODE_CONSTANT std::uint32_t kStringsCopy = S3RE_CODE(0x00409c40, StringVector_CopyConstruct);
S3RE_CODE_CONSTANT std::uint32_t kStringsInsertAt = S3RE_CODE(0x004148a0, StringVector_InsertAt);
S3RE_CODE_CONSTANT std::uint32_t kStringsIndex = S3RE_CODE(0x00428c80, WCValOrderedVector_String_IndexCheck);
S3RE_CODE_CONSTANT std::uint32_t kStringDelete = S3RE_CODE(0x0044e300, ScalarDeletingDestructor_44e300);     // String's scalar deleting destructor
S3RE_CODE_CONSTANT std::uint32_t kGroupsResize = S3RE_CODE(0x0044e400, LobbyGroupVector_Resize);
S3RE_CODE_CONSTANT std::uint32_t kGroupsAssign = S3RE_CODE(0x0044e3c0, LobbyGroupVector_Assign);
S3RE_CODE_CONSTANT std::uint32_t kGroupsDestroy = S3RE_CODE(0x0044d690, ElementVectorDestructor_44d690);
S3RE_CODE_CONSTANT std::uint32_t kPlayersResize = S3RE_CODE(0x0044e3a0, LobbyPlayerVector_Resize);
S3RE_CODE_CONSTANT std::uint32_t kPlayersAssign = S3RE_CODE(0x0044e360, LobbyPlayerVector_Assign);
S3RE_CODE_CONSTANT std::uint32_t kChatsResize = S3RE_CODE(0x0044e460, LobbyPrivateChatVector_Resize);
S3RE_CODE_CONSTANT std::uint32_t kChatsAssign = S3RE_CODE(0x0044e420, LobbyPrivateChatVector_Assign);
S3RE_CODE_CONSTANT std::uint32_t kChatsDestroy = S3RE_CODE(0x0044db90, ElementVectorDestructor_44db90);
S3RE_CODE_CONSTANT std::uint32_t kMessagesResize = S3RE_CODE(0x0044e4c0, LobbyChatMessageVector_Resize);
S3RE_CODE_CONSTANT std::uint32_t kMessagesAssign = S3RE_CODE(0x0044e480, LobbyChatMessageVector_Assign);
S3RE_CODE_CONSTANT std::uint32_t kMessagesDestroy = S3RE_CODE(0x0044de40, ElementVectorDestructor_44de40);
S3RE_CODE_CONSTANT std::uint32_t kCompareChars = S3RE_CODE(0x0040a140, String_CompareChars);     // std::string::compare(pos, n, s, count)
constexpr std::uint32_t kSprintf = 0x0061f27e;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
S3RE_CODE_CONSTANT std::uint32_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);
S3RE_CODE_CONSTANT std::uint32_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);
constexpr std::uint32_t kSetStaticText = 0x0041c810;    // CStaticText::SetText (string by value)
S3RE_CODE_CONSTANT std::uint32_t kClearView = S3RE_CODE(0x00420730, CTextView_Clear);        // CTextView::Clear
S3RE_CODE_CONSTANT std::uint32_t kAppendLine = S3RE_CODE(0x00420a40, CTextView_AppendLine);       // CTextView::AppendLine
S3RE_CODE_CONSTANT std::uint32_t kScrollView = S3RE_CODE(0x00420d60, CTextView_ScrollTo);       // CTextView::ScrollTo
S3RE_CODE_CONSTANT std::uint32_t kRemoveAllLines = S3RE_CODE(0x00423a70, CListView_RemoveAllLines);
S3RE_CODE_CONSTANT std::uint32_t kAddLine = S3RE_CODE(0x004240f0, CListView_AddLine);
S3RE_CODE_CONSTANT std::uint32_t kSetCellText = S3RE_CODE(0x004245c0, CListView_SetCellText);
S3RE_CODE_CONSTANT std::uint32_t kSetCellTextColor = S3RE_CODE(0x00424780, CListView_SetCellTextColor);
S3RE_CODE_CONSTANT std::uint32_t kSelectLine = S3RE_CODE(0x00425090, CListView_SelectLine);
S3RE_CODE_CONSTANT std::uint32_t kSetZone = S3RE_CODE(0x00447f00, CLobbyDialog_SetZone);
S3RE_CODE_CONSTANT std::uint32_t kProcessStatusMessages = S3RE_CODE(0x004482d0, CLobbyDialog_ProcessStatusMessages);
S3RE_CODE_CONSTANT std::uint32_t kCloseDownloadDialog = S3RE_CODE(0x00448960, CLobbyDialog_CloseDownloadDialog);
S3RE_CODE_CONSTANT std::uint32_t kShowServerInfo = S3RE_CODE(0x00448d20, CLobbyDialog_ShowServerInfo);
S3RE_CODE_CONSTANT std::uint32_t kFillGroupList = S3RE_CODE(0x00447c80, CLobbyDialog_FillGroupList);
S3RE_CODE_CONSTANT std::uint32_t kRefresh = S3RE_CODE(0x00449b40, CLobbyDialog_Refresh);
S3RE_CODE_CONSTANT std::uint32_t kFillGameList = S3RE_CODE(0x0044aeb0, CLobbyDialog_FillGameList);
}  // namespace oi

#pragma pack(push, 1)
struct Banner {  // CImageDescription (and LobbyRecord18)
    Dword id;
    Dword second;
    String name;
};
static_assert(sizeof(Banner) == 0x18);

struct ServerInfoArgs {  // ShowServerInfo's arguments (ui/lobby_dialog_server_info.cpp)
    Dword received;
    Dword showMotd;
    const String* title;
    std::uint8_t lines[oi::kVectorBytes];
    Dword stats[6];
    Banner banner;
};
static_assert(sizeof(ServerInfoArgs) == 0x58);
#pragma pack(pop)

// OnIdle's locals that live across the two switches.
struct Locals {
    alignas(4) std::uint8_t messages[oi::kVectorBytes];       // frame +0xc8
    alignas(4) std::uint8_t zoneToSelect[kGroupBytes];        // frame +0x1a0
    alignas(4) std::uint8_t channelToSelect[kGroupBytes];     // frame +0x2bc (never assigned)
    String text;                                              // frame +0x30
    alignas(4) std::uint8_t strings[oi::kVectorBytes];        // frame +0x58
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

using Lock = std::uint8_t[0x10];

std::uintptr_t Shared(std::uintptr_t self) { return Field<Dword>(self, oi::kSharedData); }
std::uintptr_t Manager(std::uintptr_t self) { return Field<Dword>(Shared(self), oi::kSharedManager); }

void TakeLock(CLobbyDialog* self, Lock& lock) {
    CallThis(oi::kLockConstruct, Addr(lock), CallThis(oi::kGetLock, Shared(reinterpret_cast<std::uintptr_t>(self))));
}
void ReleaseLock(Lock& lock) { reinterpret_cast<framework::CLock*>(lock)->Unlock(); }

// dst = src (a Watcom vector's resize(0) and assign) unless the same object.
void AssignVector(std::uintptr_t dst, Dword src, std::uint32_t resize, std::uint32_t assign) {
    if (dst != src) {
        CallThis(resize, dst, 0);
        CallThis(assign, dst, src);
    }
}

// A vector returned by value into `temp`, destroyed with its base vtable.
void DestroyTemp(std::uint8_t* temp, std::uint32_t vtable, std::uint32_t destructor) {
    Field<Dword>(Addr(temp), 0) = vtable;
    CallThis(destructor, Addr(temp));
}

// A copy of the manager's state group `which` handed to `use`, then destroyed.
template <typename Use>
void WithStateGroup(CLobbyDialog* self, Dword which, Use use) {
    Group group;
    const Group* const copy =
        reinterpret_cast<CLobbyManager*>(Manager(reinterpret_cast<std::uintptr_t>(self)))->GetStateGroup(&group, which);
    use(Addr(copy));
    group.Destroy();
}

// The vector +0xb8 of state group `which` into the dialog's group vector.
void CopyGroupVector(std::uintptr_t self, Dword which, std::uint32_t field) {
    WithStateGroup(reinterpret_cast<CLobbyDialog*>(self), which, [&](Dword group) {
        AssignVector(self + field, CallThis(oi::kGroupVectorB8, group), oi::kGroupsResize, oi::kGroupsAssign);
    });
}

// text = the selected text (GetSelectedText into a temporary).
void TakeSelectedText(CLobbyDialog* self, Locals& l) {
    String selected;
    const Dword got = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(reinterpret_cast<CLobbyManager*>(Manager(reinterpret_cast<std::uintptr_t>(self)))->GetSelectedText(&selected)));
    msvc6::String_AssignSubstr(&l.text, nullptr, reinterpret_cast<const String*>(static_cast<std::uintptr_t>(got)), 0,
                               msvc6::detail::Npos());
    EraseAndTidy(&selected);
}

// strings = the selected strings; the temporary vector's destruction
// differs between states 1 and 6.
void TakeSelectedStrings(CLobbyDialog* self, Locals& l, std::uint32_t vtable, std::uint32_t destructor) {
    alignas(4) std::uint8_t temp[oi::kVectorBytes];
    const Dword got = CallThis(oi::kGetSelectedStrings, Manager(reinterpret_cast<std::uintptr_t>(self)), Addr(temp));
    AssignVector(Addr(l.strings), got, oi::kStringsResize, oi::kStringsAssign);
    DestroyTemp(temp, vtable, destructor);
}

// ---------------------------------------------------------------------------
// Under the lock: the manager's news by state (0x446744..0x446e4c)
// ---------------------------------------------------------------------------

void TakeServerState(std::uintptr_t self, Locals& l) {  // 0x446744
    l.selectionChanged = (reinterpret_cast<CLobbyManager*>(Manager(self))->TakeSelectionChanged() & 0xff) != 0;
    l.found = (reinterpret_cast<CLobbyManager*>(Manager(self))->FindSelectedEntry() & 0xff) != 0;
    TakeSelectedText(reinterpret_cast<CLobbyDialog*>(self), l);
    TakeSelectedStrings(reinterpret_cast<CLobbyDialog*>(self), l, vtables::kWCOrderedVectorBase_String, oi::kStringsDestroy);
    WithStateGroup(reinterpret_cast<CLobbyDialog*>(self), oi::kGroupMain, [&](Dword group) {
        alignas(4) Dword block[6];
        const auto* numbers = reinterpret_cast<const Dword*>(
            static_cast<std::uintptr_t>(CallThis(oi::kGroupBlock84, group, Addr(block))));
        std::memcpy(l.stats, numbers, sizeof(l.stats));
    });
    WithStateGroup(reinterpret_cast<CLobbyDialog*>(self), oi::kGroupMain, [&](Dword group) {
        Banner record;
        const Dword records = CallThis(oi::kGroupVector100, group);
        const auto* last = reinterpret_cast<const Banner*>(
            static_cast<std::uintptr_t>(CallThis(oi::kRecordLast, records, Addr(&record))));
        l.banner.id = last->id;
        l.banner.second = last->second;
        msvc6::String_AssignSubstr(&l.banner.name, nullptr, &last->name, 0, msvc6::detail::Npos());
        EraseAndTidy(&record.name);
    });
}

void TakeZonesState(std::uintptr_t self, Locals& l) {  // 0x446935
    WithStateGroup(reinterpret_cast<CLobbyDialog*>(self), oi::kGroupSecond,
                   [&](Dword group) { CallThis(fn::kGroupAssign, Addr(l.zoneToSelect), group); });
    CopyGroupVector(self, oi::kGroupFirst, oi::kZones);
    CopyGroupVector(self, oi::kGroupSecond, oi::kChannels);
}

void TakeChatState(std::uintptr_t self, Locals& l) {  // 0x446a31
    {
        ChatMessageVector temp;
        const ChatMessageVector* const got = reinterpret_cast<CLobbyManager*>(Manager(self))->TakeChatMessages(&temp);
        AssignVector(Addr(l.messages), Addr(got), oi::kMessagesResize, oi::kMessagesAssign);
        DestroyTemp(reinterpret_cast<std::uint8_t*>(&temp), vtables::kWCOrderedVectorBase_CChatMessage, oi::kMessagesDestroy);
    }
    WithStateGroup(reinterpret_cast<CLobbyDialog*>(self), oi::kGroupMain, [&](Dword group) {
        AssignVector(self + oi::kPlayers, CallThis(oi::kGroupVector9c, group), oi::kPlayersResize,
                     oi::kPlayersAssign);
    });
    CopyGroupVector(self, oi::kGroupMain, oi::kGames);
    WithStateGroup(reinterpret_cast<CLobbyDialog*>(self), oi::kGroupMain, [&](Dword group) {
        String name;
        const Dword got = CallThis(oi::kGroupName, group, Addr(&name));
        msvc6::String_AssignSubstr(&Field<String>(self, oi::kDialogGroupName), nullptr,
                                   reinterpret_cast<const String*>(static_cast<std::uintptr_t>(got)), 0,
                                   msvc6::detail::Npos());
        EraseAndTidy(&name);
    });
    {
        alignas(4) std::uint8_t temp[oi::kVectorBytes];
        const Dword client = Field<Dword>(Shared(self), oi::kSharedClient);
        const Dword got = CallThis(oi::kGetPrivateChats, client, Addr(temp));
        AssignVector(self + oi::kPrivateChats, got, oi::kChatsResize, oi::kChatsAssign);
        DestroyTemp(temp, vtables::kWCOrderedVectorBase_CPrivateChat, oi::kChatsDestroy);
    }
}

void TakeGameListState(std::uintptr_t self) {  // 0x446c39
    GroupVector temp;
    const GroupVector* const got = reinterpret_cast<CLobbyManager*>(Manager(self))->MergeGroupLists(&temp);
    AssignVector(self + oi::kGames, Addr(got), oi::kGroupsResize, oi::kGroupsAssign);
    DestroyTemp(reinterpret_cast<std::uint8_t*>(&temp), vtables::kWCSortedVectorBase_CGroup, oi::kGroupsDestroy);
}

void TakeGroupInfoState(std::uintptr_t self, Locals& l) {  // 0x446c9a
    CopyGroupVector(self, oi::kGroupFirst, oi::kGroups);
    WithStateGroup(reinterpret_cast<CLobbyDialog*>(self), oi::kGroupSecond,
                   [&](Dword group) { l.groupValid = (CallThis(fn::kGroupIsValid, group) & 0xff) != 0; });
    l.found = (reinterpret_cast<CLobbyManager*>(Manager(self))->FindSelectedEntry() & 0xff) != 0;
    l.selectionChanged = (reinterpret_cast<CLobbyManager*>(Manager(self))->TakeSelectionChanged() & 0xff) != 0;
    Field<Dword>(self, oi::kSelectionPosition) =
        reinterpret_cast<CLobbyManager*>(Manager(self))->GetSelectionPosition();
    TakeSelectedText(reinterpret_cast<CLobbyDialog*>(self), l);
    TakeSelectedStrings(reinterpret_cast<CLobbyDialog*>(self), l, vtables::kWCVectorBase_String, oi::kStringsDestroyBase);
    reinterpret_cast<CLobbyManager*>(Manager(self))->GetSelection(&l.selectionIndex, &l.selectionCount);
}

void TakeManagerState(CLobbyDialog* self, Locals& l) {
    Lock lock;
    TakeLock(self, lock);
    __try {
        l.error = CallThis(fn::kGetMember8, Manager(reinterpret_cast<std::uintptr_t>(self)));
        l.state = reinterpret_cast<framework::CMemoryBlock*>(Manager(reinterpret_cast<std::uintptr_t>(self)))->Size();
        switch (l.state) {
        case oi::kStateServer: TakeServerState(reinterpret_cast<std::uintptr_t>(self), l); break;
        case oi::kStateZones: TakeZonesState(reinterpret_cast<std::uintptr_t>(self), l); break;
        case oi::kStateChat: TakeChatState(reinterpret_cast<std::uintptr_t>(self), l); break;
        case oi::kStateGameList: TakeGameListState(reinterpret_cast<std::uintptr_t>(self)); break;
        case oi::kStateGroupInfo: TakeGroupInfoState(reinterpret_cast<std::uintptr_t>(self), l); break;
        default: break;  // 5 (hosting) and anything else: nothing
        }
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 7
            ReleaseLock(lock);
        }
    }
    ReleaseLock(lock);
}

// "Lobbyfehler #%i" in a message box, then the manager's error cleared
// (0x446e65).
void ShowLobbyError(CLobbyDialog* self, Dword error) {
    char buffer[oi::kBufferBytes];
    using SprintfFn = int(__cdecl*)(char*, const char*, ...);
    S3RE_CALL_AS(oi::kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, texts::kLobbyErrorFormat.c_str(), error);
    String message;
    BuildText(&message, buffer, EmptyStart::kTidy, TextTemp::kConstruct);
    self->menu_thread
        ->ShowMessageBox(Addr(&message), oi::kMessageBoxOk);
    EraseAndTidy(&message);
    Lock lock;
    TakeLock(self, lock);
    __try {
        reinterpret_cast<CLobbyManager*>(Manager(reinterpret_cast<std::uintptr_t>(self)))->ClearSuspended();
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 36
            ReleaseLock(lock);
        }
    }
    ReleaseLock(lock);
}

// ---------------------------------------------------------------------------
// The pages (0x447043..0x447a8a)
// ---------------------------------------------------------------------------

void ShowServerPage(std::uintptr_t self, Locals& l) {  // 0x447043
    ServerInfoArgs args;
    args.banner.id = l.banner.id;
    args.banner.second = l.banner.second;
    const std::uint8_t allocator = 0;
    msvc6::String_FromSubstr(&args.banner.name, nullptr, &l.banner.name, 0, kAllChars, &allocator);
    std::memcpy(args.stats, l.stats, sizeof(args.stats));
    CallThis(oi::kStringsCopy, Addr(args.lines), Addr(l.strings));
    args.received = l.found ? 1 : 0;
    args.showMotd = l.selectionChanged ? 1 : 0;
    args.title = &l.text;
    using ShowFn = Dword(__fastcall*)(std::uintptr_t, void*, ServerInfoArgs);
    reinterpret_cast<ShowFn>(oi::kShowServerInfo)(self, nullptr, args);
}

std::uintptr_t GroupAt(std::uintptr_t vector, Dword i) {
    const Dword index = CallThis(oi::kGroupIndex, vector, i);
    return Field<Dword>(vector, oi::kVectorData) + index * kGroupBytes;
}

// A list cell from a CGroup string getter (name or text).
void SetGroupCell(std::uintptr_t list, std::uintptr_t vector, Dword line, Dword column, std::uint32_t getter) {
    String cell;
    CallThis(oi::kSetCellText, list, line, column, CallThis(getter, GroupAt(vector, line), Addr(&cell)));
    EraseAndTidy(&cell);
}

// Selects the line of `group` in `vector` (its find, vtable slot 3), or none.
void SelectGroup(std::uintptr_t list, std::uintptr_t vector, std::uint8_t* group) {
    Dword line = 0;
    Dword selected = oi::kNone;
    if (Field<Dword>(vector, oi::kVectorCount) != 0) {
        const Dword find = Field<Dword>(Field<Dword>(vector, 0), oi::kFindSlot);
        if (CallThis(find, vector, Addr(group), 1, Addr(&line)) != 0) {
            selected = line;
        }
    }
    reinterpret_cast<ui::CListView*>(list)->SelectLine(selected, oi::kSelectAndShow);
}

void FillZoneList(std::uintptr_t self, Locals& l) {  // 0x4470d1
    const std::uintptr_t list = self + oi::kZoneList;
    const std::uintptr_t zones = self + oi::kZones;
    reinterpret_cast<ui::CListView*>(list)->RemoveAllLines();
    for (Dword i = 0; i < Field<Dword>(zones, oi::kVectorCount); ++i) {
        reinterpret_cast<ui::CListView*>(list)->AddLine(oi::kNone, 0);
        SetGroupCell(list, zones, i, 0, oi::kGroupName);
        SetGroupCell(list, zones, i, 1, oi::kGroupText);
    }
    SelectGroup(list, zones, l.zoneToSelect);
}

void FillChannelList(std::uintptr_t self, Locals& l) {  // 0x447220
    const std::uintptr_t list = self + oi::kChannelList;
    const std::uintptr_t channels = self + oi::kChannels;
    reinterpret_cast<ui::CListView*>(list)->RemoveAllLines();
    for (Dword i = 0; i < Field<Dword>(channels, oi::kVectorCount); ++i) {
        char buffer[oi::kBufferBytes];
        using SprintfFn = int(__cdecl*)(char*, const char*, ...);
        S3RE_CALL_AS(oi::kSprintf, msvc6::Crt_sprintf, SprintfFn)(
            buffer, texts::kIntFormat.c_str(), CallThis(oi::kGroupMemberCount, GroupAt(channels, i)));
        reinterpret_cast<ui::CListView*>(list)->AddLine(oi::kNone, 0);
        SetGroupCell(list, channels, i, 0, oi::kGroupName);
        {
            String members;
            BuildText(&members, buffer, EmptyStart::kTidy, TextTemp::kAssign);
            reinterpret_cast<ui::CListView*>(list)->SetCellText(i, 1, &members);
            EraseAndTidy(&members);
        }
        SetGroupCell(list, channels, i, 2, oi::kGroupText);
        if ((CallThis(oi::kGroupFlag80, GroupAt(channels, i)) & 0xff) != 0) {
            for (Dword column = 0; column < 3; ++column) {
                reinterpret_cast<ui::CListView*>(list)->SetCellTextColor(i, column, oi::kFlaggedColour);
            }
        }
    }
    SelectGroup(list, channels, l.channelToSelect);
}

// The caption +0x5d48 = text (a string by value built in the argument area).
void SetCaption(CLobbyDialog* self, const char* text) {
    String argument;
    BuildText(&argument, text, EmptyStart::kTidy, TextTemp::kAssign);
    S3RE_CALL(oi::kSetStaticText, CStaticText_SetText)(&self->info_caption, nullptr,
                                                       argument);
}

const char* Text(std::uintptr_t self, Dword id) {
    const Dword address =
        reinterpret_cast<gfx::CGraphicsData*>(Field<Dword>(self, oi::kGraphics))->TextAddress(id, kAllChars);
    return reinterpret_cast<const char*>(static_cast<std::uintptr_t>(address));
}

// The selection's line "<text> <index + 1> <text> <count> <text>" and the
// selected text and "" in front of the strings (0x447836).
void DescribeSelection(CLobbyDialog* self, Locals& l) {
    // The texts in the original's order: the last argument first.
    const char* third = Text(reinterpret_cast<std::uintptr_t>(self), oi::kSelectionText3);
    const char* second = Text(reinterpret_cast<std::uintptr_t>(self), oi::kSelectionText2);
    const char* first = Text(reinterpret_cast<std::uintptr_t>(self), oi::kSelectionText1);
    char buffer[oi::kBufferBytes];
    using SprintfFn = int(__cdecl*)(char*, const char*, ...);
    S3RE_CALL_AS(oi::kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, texts::kDownloadProgressFormat.c_str(), first,
                                                              l.selectionIndex + 1, second, l.selectionCount, third);
    SetCaption(self, buffer);
    CallThis(oi::kStringsInsertAt, Addr(l.strings), 0, Addr(&l.text));
    String empty;
    BuildText(&empty, texts::kEmpty.c_str(), EmptyStart::kTidy, TextTemp::kConstruct);
    CallThis(oi::kStringsInsertAt, Addr(l.strings), 1, Addr(&empty));
    EraseAndTidy(&empty);
}

void ShowGroupInfoPage(std::uintptr_t self, Locals& l) {  // 0x447527
    reinterpret_cast<CLobbyDialog*>(self)->FillGroupList(reinterpret_cast<CListBox*>(self + oi::kGroupList),
                                                          reinterpret_cast<GroupVector*>(self + oi::kGroups));
    const std::uintptr_t view = self + oi::kInfoView;
    if (!l.groupValid) {
        reinterpret_cast<ui::CTextView*>(view)->Clear();
        SetCaption(reinterpret_cast<CLobbyDialog*>(self), Text(self, oi::kNoGroupText));
        return;
    }
    if (!l.found) {
        reinterpret_cast<ui::CTextView*>(view)->Clear();
        SetCaption(reinterpret_cast<CLobbyDialog*>(self), Text(self, oi::kNoSelectionText));
        return;
    }
    if (!l.selectionChanged) {
        return;
    }
    reinterpret_cast<ui::CTextView*>(view)->Clear();
    const bool noText = CallThis(oi::kCompareChars, Addr(&l.text), 0, l.text.len, texts::kEmpty.address(), 0) == 0;
    if (noText && Field<Dword>(Addr(l.strings), oi::kVectorCount) == 0) {
        SetCaption(reinterpret_cast<CLobbyDialog*>(self), Text(self, oi::kNothingSelectedText));
    } else {
        DescribeSelection(reinterpret_cast<CLobbyDialog*>(self), l);
    }
    for (Dword i = 0; i < Field<Dword>(Addr(l.strings), oi::kVectorCount); ++i) {
        const Dword index = CallThis(oi::kStringsIndex, Addr(l.strings), i);
        const Dword line = Field<Dword>(Addr(l.strings), oi::kVectorData) + index * oi::kStringBytes;
        CallThis(oi::kAppendLine, view, line, 1);
    }
    reinterpret_cast<ui::CTextView*>(view)->ScrollTo(0);
}

void ShowPage(CLobbyDialog* self, Locals& l) {
    switch (l.state) {
    case oi::kStateServer: ShowServerPage(reinterpret_cast<std::uintptr_t>(self), l); break;
    case oi::kStateZones:
        FillZoneList(reinterpret_cast<std::uintptr_t>(self), l);
        FillChannelList(reinterpret_cast<std::uintptr_t>(self), l);
        break;
    case oi::kStateChat: reinterpret_cast<CLobbyDialog*>(reinterpret_cast<std::uintptr_t>(self))->Refresh(Addr(l.messages)); break;
    case oi::kStateGameList: reinterpret_cast<CLobbyDialog*>(reinterpret_cast<std::uintptr_t>(self))->FillGameList(reinterpret_cast<std::uintptr_t>(self) + oi::kGameList); break;
    case oi::kStateGroupInfo: ShowGroupInfoPage(reinterpret_cast<std::uintptr_t>(self), l); break;
    default: break;
    }
}

// The element's vtable slot 7 (through the virtual base, +4).
void RedrawElement(CLobbyDialog* self) {
    const std::uintptr_t vbptr = reinterpret_cast<std::uintptr_t>(self) + oi::kElementVbPtr;
    const std::uintptr_t element = vbptr + Field<std::int32_t>(Field<std::uintptr_t>(vbptr, 0), 4);
    CallThis(Field<Dword>(Field<Dword>(element, 0), oi::kElementRedrawSlot), element);
}

// The strings vector's destructor as the original inlines it (0x447b26):
// WCBareVectorBase<String>, every element of the capacity deleted (0x44e300),
// the buffer freed, then WCExcept. The no-op virtual 0x59f200 the original
// calls first is left out.
void DestroyStringsInline(std::uint8_t* strings) {
    const std::uintptr_t vector = Addr(strings);
    Field<Dword>(vector, 0) = vtables::kWCBareVectorBase_String;
    const Dword data = Field<Dword>(vector, oi::kVectorData);
    if (data != 0) {
        for (std::int32_t i = 0; i < Field<std::int32_t>(vector, oi::kVectorCapacity); ++i) {
            CallThis(oi::kStringDelete, data + static_cast<Dword>(i) * oi::kStringBytes, 0);
        }
        using DeleteFn = void(__cdecl*)(Dword);
        S3RE_CALL_AS(oi::kOperatorDelete, msvc6::Crt_OperatorDelete, DeleteFn)(data);
    }
    Field<Dword>(vector, 0) = vtables::kWCExcept;
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnIdle(CLobbyDialog* self, void* edx, std::uint32_t unused);
using LobbyOnIdleFn = decltype(&CLobbyDialog_OnIdle);

S3RE_HOOK(0x004465e0, CLobbyDialog_OnIdle, LobbyOnIdleFn, Original_CLobbyDialog_OnIdle, CLobbyDialog_OnIdle);

// Purpose: Keeps the lobby dialog up to date while it is open: takes what
// the lobby manager collected (server info, zones and channels, chat
// messages and players, games, group details), reports a lobby error, and
// refreshes the page of the current lobby state.
std::uint32_t __fastcall CLobbyDialog_OnIdle(CLobbyDialog* self, void*, std::uint32_t) {
    Locals l;
    CallThis(oi::kChatVectorConstruct, Addr(l.messages), oi::kInitialCapacity, oi::kGrowBy);
    Field<Dword>(Addr(l.messages), 0) = vtables::kWCValOrderedVector_CChatMessage;
    CallThis(fn::kGroupDefault, Addr(l.zoneToSelect));
    CallThis(fn::kGroupDefault, Addr(l.channelToSelect));
    l.text.allocator = 0;
    msvc6::String_Tidy(&l.text, nullptr, 0);
    CallThis(oi::kStringVectorConstruct, Addr(l.strings), oi::kInitialCapacity, oi::kGrowBy);
    Field<Dword>(Addr(l.strings), 0) = vtables::kWCValOrderedVector_String;
    CallThis(oi::kZeroSixDwords, Addr(l.stats));
    CallThis(oi::kBannerConstruct, Addr(&l.banner));
    {
        Lock lock;
        TakeLock(self, lock);
        __try {
            CallThis(oi::kManagerUpdate, Manager(reinterpret_cast<std::uintptr_t>(self)), oi::kUpdateArgument);
        } __finally {
            if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 6
                ReleaseLock(lock);
            }
        }
        ReleaseLock(lock);
    }
    TakeManagerState(self, l);
    if (l.error != 0) {
        ShowLobbyError(self, l.error);
    }
    self->SetZone(l.state);
    if ((self->ProcessStatusMessages() & 0xff) == 0) {
        // The lobby was left (0x446fbb).
        EraseAndTidy(&l.banner.name);
        Field<Dword>(Addr(l.strings), 0) = vtables::kWCOrderedVectorBase_String;
        CallThis(oi::kStringsDestroy, Addr(l.strings));
    } else {
        self->CloseDownloadDialog();
        ShowPage(self, l);
        RedrawElement(self);
        EraseAndTidy(&l.banner.name);
        DestroyStringsInline(l.strings);
    }
    EraseAndTidy(&l.text);
    CallThis(fn::kGroupDestroy, Addr(l.channelToSelect));
    CallThis(fn::kGroupDestroy, Addr(l.zoneToSelect));
    Field<Dword>(Addr(l.messages), 0) = vtables::kWCVectorBase_CChatMessage;
    return CallThis(oi::kChatVectorDestroy, Addr(l.messages));
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h), mirroring the emulator spec CLobbyDialog_OnIdle: the
// dialog in a separate buffer (vbptr +4 -> a vbtable in the scene, [1] =
// 0x40; the element +0x44, the zone and channel vectors +0x5d8c / +0x5da8
// with the scene's fake thiscall vtable: slot 7 recorded, the find, slot 3,
// answers found at 0..2 or not; 0..3 groups each), the shared data in the
// scene (client random, manager a scene address), the group name +0x5e38
// empty. Every callee is a recording stub (CalleeStubs: arguments
// normalized, stack addresses as one marker) except the strings vector's
// constructor and destructors, the string code, 0x5ec1e0, 0x5ebfb0 and the
// string compare, which run; operator new / delete are the scene's heap.
// The manager's state 0..7 and error (0 or 7), the booleans (random upper
// bytes), ProcessStatusMessages (false a quarter of the time) are random;
// the getters of strings hand out "", "BB" or "x" sharing a counted buffer
// in the scene; the vectors handed back by value are empty; the strings'
// assign hands the local vector up to four empty strings. Two callees take
// arguments with uninitialized bytes (docs/reimplementation_notes.md):
// CStaticText::SetText's string by value (its allocator byte) and
// ShowServerInfo's 22 dwords (the lines vector and the banner's allocator
// byte): fakes record their other parts, as the spec does. Compared: the
// scene, the heap, the dialog, the stub calls and the log (EAX is what the
// last destructor returned, ignored by the caller: not compared).
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

namespace ot {
constexpr std::size_t kDialogBytes = 0x5ea0;
constexpr std::size_t kVbtableAt = 0x10;
constexpr std::size_t kSharedAt = 0x100;
constexpr std::size_t kTextAt = 0x300;   // the counted buffer: "\x01BB\0\x01x\0"
constexpr std::size_t kRaumAt = 0x320;   // a text of the text table
constexpr std::size_t kManagerAt = 0x400;
constexpr std::size_t kGroupsAt = 0x800;
constexpr std::size_t kAssignedAt = 0x380;  // four empty strings
constexpr Dword kElementOffset = 0x40;  // the virtual base's offset in the vbtable
constexpr Dword kBogusVector = 0x00123450;  // raw-ok: a vector that is not the dialog's
constexpr Dword kBogusPlayers = 0x00123460;  // raw-ok: likewise
}  // namespace ot

alignas(16) std::uint8_t g_dialog[ot::kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[ot::kDialogBytes];

Dword Next() { return scene::Current().rng.Next32(); }
std::uintptr_t Pointer(std::uint32_t self) { return self + scene::SceneAt(0); }

// A random boolean in AL under random upper bytes.
Dword RandomBool() { return (Next() & 0xffffff00u) | (Next() & 1); }

void LogText(Dword address) {
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(address));
    scene::Log({0x57000000u | s->len, s->ptr == nullptr ? 0u : 1u});
    for (Dword i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
}

// A string handed out by a getter: "", "BB" or "x" in the counted buffer.
void PutString(Dword at) {
    std::memcpy(scene::ScenePtr(ot::kTextAt), "\x01" "BB\0\x01x", 7);
    String& s = *reinterpret_cast<String*>(static_cast<std::uintptr_t>(at));
    std::memset(&s, 0, sizeof(s));
    switch (Next() % 3) {
    case 1:
        s.ptr = reinterpret_cast<char*>(scene::ScenePtr(ot::kTextAt + 1));
        s.len = s.res = 2;
        break;
    case 2:
        s.ptr = reinterpret_cast<char*>(scene::ScenePtr(ot::kTextAt + 5));
        s.len = s.res = 1;
        break;
    default: break;
    }
}

using A = const std::uint32_t*;

std::uint32_t Random(game::CGameData*, std::uint32_t, A) { return Next(); }
std::uint32_t Bool(game::CGameData*, std::uint32_t, A) { return RandomBool(); }
std::uint32_t This(game::CGameData*, std::uint32_t self, A) { return static_cast<std::uint32_t>(Pointer(self)); }
std::uint32_t First(game::CGameData*, std::uint32_t, A args) { return args[0]; }
std::uint32_t LogVtable(game::CGameData*, std::uint32_t self, A) {
    scene::Log({0x77000000u, Field<Dword>(Pointer(self), 0)});
    return Next();
}
std::uint32_t StringResult(game::CGameData*, std::uint32_t, A args) {
    PutString(args[0]);
    return args[0];
}
template <const Dword& Vtable>  // a reference: not a constant expression with S3RE_DIRECT_CALLS
std::uint32_t EmptyVector(game::CGameData*, std::uint32_t, A args) {
    auto* v = reinterpret_cast<Dword*>(static_cast<std::uintptr_t>(args[0]));
    v[0] = Vtable;
    for (int k = 1; k < 7; ++k) {
        v[k] = 0;
    }
    return args[0];
}

// CStaticText::SetText(string by value): the target and the text.
Dword __fastcall FakeSetText(std::uintptr_t self, void*, String text) {
    scene::Log({0x41c810u, static_cast<Dword>(self - Addr(g_dialog))});
    LogText(Addr(&text));
    return 0;
}

// ShowServerInfo(received, showMotd, &title, lines by value (7), stats (6),
// banner {id, second, name}): the flags' low bytes, the numbers, the banner
// name's length and characters.
Dword __fastcall FakeShowServerInfo(std::uintptr_t self, void*, Dword received, Dword showMotd, Dword, Dword, Dword,
                                    Dword, Dword, Dword, Dword, Dword, Dword s0, Dword s1, Dword s2, Dword s3,
                                    Dword s4, Dword s5, Dword id, Dword second, Dword, Dword namePtr,
                                    Dword nameLength, Dword) {
    scene::Log({0x448d20u, static_cast<Dword>(self - Addr(g_dialog)), received & 0xff, showMotd & 0xff, s0, s1, s2,
                s3, s4, s5, id, second, nameLength});
    const auto* chars = reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(namePtr));
    for (Dword i = 0; chars != nullptr && i < nameLength; ++i) {
        scene::Log({chars[i]});
    }
    return 0;
}

int __cdecl FakeSprintf(char* buffer, const char* format, ...) {
    scene::Log({0x61f27eu, Addr(format)});
    va_list list;
    va_start(list, format);
    const int n = std::vsnprintf(buffer, oi::kBufferBytes, format, list);
    va_end(list);
    for (const char* c = buffer; *c != 0; ++c) {
        scene::Log({static_cast<std::uint8_t>(*c)});
    }
    return n;
}

void InstallStubs(test::CalleeStubs& stubs) {
    stubs.Install<2, oi::kChatVectorConstruct>(&Random);
    stubs.Install<0, oi::kChatVectorDestroy>(&LogVtable);
    stubs.Install<0, fn::kGroupDefault>(&This);
    stubs.Install<0, fn::kGroupDestroy>(&Random);
    stubs.Install<0, oi::kGetLock>(&Random);
    stubs.Install<1, oi::kLockConstruct>(&Random);
    stubs.Install<0, oi::kLockDestroy>(&Random);
    stubs.Install<1, oi::kManagerUpdate>(&Random);
    stubs.Install<0, fn::kGetMember8>([](game::CGameData*, std::uint32_t, A) { return Next() % 4 == 0 ? 7u : 0u; });
    stubs.Install<0, oi::kManagerState>([](game::CGameData*, std::uint32_t, A) { return Next() % 8; });
    stubs.Install<0, oi::kTakeSelectionChanged>(&Bool);
    stubs.Install<0, oi::kFindSelectedEntry>(&Bool);
    stubs.Install<1, oi::kGetSelectedText>(&StringResult);
    stubs.Install<1, oi::kGetSelectedStrings>(&EmptyVector<vtables::kWCValOrderedVector_CChatMessage>);
    stubs.Install<0, oi::kGetSelectionPosition>(&Random);
    stubs.Install<2, oi::kGetSelection>([](game::CGameData*, std::uint32_t, A args) {
        Field<Dword>(args[0], 0) = Next() % 7;
        Field<Dword>(args[1], 0) = Next() % 9;
        return Next();
    });
    stubs.Install<2, oi::kGetStateGroup>(&First);
    stubs.Install<1, oi::kTakeChatMessages>(&EmptyVector<vtables::kWCValOrderedVector_CChatMessage>);
    stubs.Install<1, oi::kMergeGroupLists>(&EmptyVector<vtables::kWCSortedVectorBase_CGroup>);
    stubs.Install<0, oi::kClearSuspended>(&Random);
    stubs.Install<1, oi::kGetPrivateChats>(&EmptyVector<vtables::kWCOrderedVectorBase_CPrivateChat>);
    stubs.Install<1, oi::kGroupBlock84>([](game::CGameData*, std::uint32_t, A args) {
        for (Dword k = 0; k < 6; ++k) {
            Field<Dword>(args[0], 4 * k) = Next() & 0xff;
        }
        return args[0];
    });
    stubs.Install<0, oi::kGroupVector100>(&Random);
    stubs.Install<1, oi::kRecordLast>([](game::CGameData*, std::uint32_t, A args) {
        Field<Dword>(args[0], 0) = Next() & 0xffff;
        Field<Dword>(args[0], 4) = Next() & 0xff;
        PutString(args[0] + 8);
        return args[0];
    });
    stubs.Install<1, fn::kGroupAssign>(&Random);
    stubs.Install<0, oi::kGroupVectorB8>([](game::CGameData*, std::uint32_t, A) {
        static const Dword kFields[] = {oi::kZones, oi::kChannels, oi::kGames, oi::kGroups};
        const Dword pick = Next() % 5;
        return pick == 4 ? ot::kBogusVector : Addr(g_dialog) + kFields[pick];
    });
    stubs.Install<0, oi::kGroupVector9c>([](game::CGameData*, std::uint32_t, A) {
        return Next() % 2 == 0 ? Addr(g_dialog) + oi::kPlayers : ot::kBogusPlayers;
    });
    stubs.Install<0, fn::kGroupIsValid>(&Bool);
    stubs.Install<1, oi::kGroupName>(&StringResult);
    stubs.Install<1, oi::kGroupText>(&StringResult);
    stubs.Install<0, oi::kGroupMemberCount>([](game::CGameData*, std::uint32_t, A) { return Next() % 50; });
    stubs.Install<0, oi::kGroupFlag80>(&Bool);
    stubs.Install<1, oi::kGroupIndex>(&First);
    stubs.Install<1, oi::kStringsResize>(&Random);
    stubs.Install<1, oi::kStringsAssign>([](game::CGameData*, std::uint32_t self, A) {
        // Up to four empty strings, so the destructor's loop and the lines run.
        if (Next() % 3 != 0) {
            const Dword capacity = 1 + Next() % 4;
            Field<Dword>(Pointer(self), oi::kVectorData) = scene::SceneAt(ot::kAssignedAt);
            Field<Dword>(Pointer(self), oi::kVectorCapacity) = capacity;
            Field<Dword>(Pointer(self), oi::kVectorCount) = Next() % (capacity + 1);
        }
        return Next();
    });
    stubs.Install<1, oi::kGroupsResize>(&Random);
    stubs.Install<1, oi::kGroupsAssign>(&Random);
    stubs.Install<0, oi::kGroupsDestroy>(&LogVtable);
    stubs.Install<1, oi::kPlayersResize>(&Random);
    stubs.Install<1, oi::kPlayersAssign>(&Random);
    stubs.Install<1, oi::kChatsResize>(&Random);
    stubs.Install<1, oi::kChatsAssign>(&Random);
    stubs.Install<0, oi::kChatsDestroy>(&LogVtable);
    stubs.Install<1, oi::kMessagesResize>(&Random);
    stubs.Install<1, oi::kMessagesAssign>(&Random);
    stubs.Install<0, oi::kMessagesDestroy>(&LogVtable);
    stubs.Install<1, oi::kStringsCopy>(&This);
    stubs.Install<2, oi::kStringsInsertAt>([](game::CGameData*, std::uint32_t self, A args) {
        LogText(args[1]);
        Field<Dword>(Pointer(self), oi::kVectorCount) += 1;
        return 1u;
    });
    stubs.Install<1, oi::kStringsIndex>(&First);
    stubs.Install<2, oi::kShowMessageBox>([](game::CGameData*, std::uint32_t, A args) {
        LogText(args[0]);
        return Next();
    });
    stubs.Install<1, oi::kSetZone>(&Random);
    stubs.Install<0, oi::kProcessStatusMessages>([](game::CGameData*, std::uint32_t, A) {
        return Next() % 4 == 0 ? Next() & 0xffffff00u : RandomBool() | 1;
    });
    stubs.Install<0, oi::kCloseDownloadDialog>(&Random);
    stubs.Install<1, oi::kRefresh>(&Random);
    stubs.Install<1, oi::kFillGameList>(&Random);
    stubs.Install<2, oi::kFillGroupList>(&Random);
    stubs.Install<0, oi::kRemoveAllLines>(&Random);
    stubs.Install<2, oi::kAddLine>(&Random);
    stubs.Install<3, oi::kSetCellText>([](game::CGameData*, std::uint32_t, A args) {
        LogText(args[2]);
        return Next();
    });
    stubs.Install<3, oi::kSetCellTextColor>(&Random);
    stubs.Install<2, oi::kSelectLine>(&Random);
    stubs.Install<0, oi::kClearView>(&Random);
    stubs.Install<2, oi::kAppendLine>(&Random);
    stubs.Install<1, oi::kScrollView>(&Random);
    stubs.Install<2, oi::kTextAddress>([](game::CGameData*, std::uint32_t, A) {
        return Next() % 3 == 0 ? 0u : scene::SceneAt(ot::kRaumAt);
    });
}

// The vectors' find (slot 3): found at 0..2 half the time.
std::uint32_t FindResult(int slot, std::uint32_t, std::uint32_t* args) {
    if (slot == static_cast<int>(oi::kFindSlot) && Next() % 2 == 1) {
        Field<Dword>(args[2], 0) = Next() % 3;
        return 1;
    }
    return 0;
}

using OnIdleFn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, std::uint32_t);

int CompareOnIdle(test::Context& ctx, OnIdleFn ours, int cases) {
    const test::ScopedJump setText(oi::kSetStaticText, reinterpret_cast<const void*>(&FakeSetText));
    const test::ScopedJump serverInfo(oi::kShowServerInfo, reinterpret_cast<const void*>(&FakeShowServerInfo));
    const test::ScopedJump sprintfJump(oi::kSprintf, reinterpret_cast<const void*>(&FakeSprintf));
    static std::uint8_t initial[scene::kSceneBytes];
    static std::uint8_t dialogAfter[ot::kDialogBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const auto putScene = [](std::size_t offset, Dword value) { std::memcpy(initial + offset, &value, 4); };
        const auto put = [](std::size_t offset, Dword value) { std::memcpy(g_dialogInitial + offset, &value, 4); };
        putScene(ot::kVbtableAt + 4, ot::kElementOffset);
        putScene(ot::kSharedAt + oi::kSharedManager, scene::SceneAt(ot::kManagerAt));
        std::memcpy(initial + ot::kRaumAt, "Raum", 5);
        std::memset(initial + ot::kAssignedAt, 0, 4 * sizeof(String));
        put(oi::kElementVbPtr, scene::SceneAt(ot::kVbtableAt));
        put(oi::kElementVbPtr + ot::kElementOffset, scene::ThisVtableAddress());
        put(oi::kSharedData, scene::SceneAt(ot::kSharedAt));
        for (Dword k = 0; k < 4; ++k) {
            put(oi::kDialogGroupName + 4 * k, 0);
        }
        for (std::uint32_t vector : {oi::kZones, oi::kChannels}) {
            put(vector, scene::ThisVtableAddress());
            put(vector + oi::kVectorData, scene::SceneAt(ot::kGroupsAt));
            put(vector + oi::kVectorCount, fill.Below(4));
        }
        const Dword unused = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](OnIdleFn f) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return scene::Run(
                initial, options,
                [&]() -> std::uint32_t {
                    scene::ThisSlot(oi::kFindSlot, 3);
                    scene::ThisSlot(oi::kElementRedrawSlot, 0);
                    scene::Current().thisResult = &FindResult;
                    f(Addr(g_dialog), nullptr, unused);
                    return 0;
                },
                &stubs);
        };
        const scene::Result a = run(reinterpret_cast<OnIdleFn>(Original_CLobbyDialog_OnIdle));
        std::memcpy(dialogAfter, g_dialog, sizeof(dialogAfter));
        const scene::Result b = run(ours);
        scene::Current().thisResult = nullptr;
        if (!scene::Same(ctx, a, b, 0, "LobbyOnIdle", i)) {
            ++failures;
        } else if (std::memcmp(dialogAfter, g_dialog, sizeof(dialogAfter)) != 0) {
            ctx.Fail(__FILE__, __LINE__, "LobbyOnIdle case %d: the dialog differs", i);
            ++failures;
        }
    }
    return failures;
}

// Wrong: the group name kept one character short when it is "BB".
std::uint32_t __fastcall WrongOnIdle(std::uintptr_t self, void* edx, std::uint32_t unused) {
    const std::uint32_t r = CLobbyDialog_OnIdle(reinterpret_cast<CLobbyDialog*>(self), edx, unused);
    String& name = Field<String>(self, oi::kDialogGroupName);
    if (name.len == 2) {
        name.len = 1;
    }
    return r;
}

}  // namespace

S3RE_TEST(LobbyOnIdle_MatchOriginal) { S3RE_EXPECT_EQ(CompareOnIdle(ctx, reinterpret_cast<OnIdleFn>(&CLobbyDialog_OnIdle), 3000), 0); }

S3RE_TEST(LobbyOnIdle_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareOnIdle(probe, &WrongOnIdle, 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
