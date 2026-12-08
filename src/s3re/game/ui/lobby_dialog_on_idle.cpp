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
// Not mirrored: the unwinding (funcinfo of 0x6363b3).

#include "game/texts.h"
#include "game/ui/lobby_kit.h"
#include "game/vtables.h"
#include "hooks.h"

#include <cstring>

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace oi {
// The dialog's fields.
constexpr std::uint32_t kElementVbPtr = 0x4;
constexpr std::uint32_t kMenuThread = 0xc0;    // Menus::CDrawThread*
constexpr std::uint32_t kGraphics = 0xc4;      // CGraphicsData*
constexpr std::uint32_t kSharedData = 0xc8;    // CMenuSharedData*
constexpr std::uint32_t kSharedClient = 0x160;   // LobbyClient::CLobbyClient*
constexpr std::uint32_t kSharedManager = 0x164;  // CLobbyManager*
constexpr std::uint32_t kZoneList = 0x12b8;    // CListView
constexpr std::uint32_t kChannelList = 0x1878;  // CListView
constexpr std::uint32_t kGameList = 0x46d8;
constexpr std::uint32_t kGroupList = 0x52d0;
constexpr std::uint32_t kInfoView = 0x5738;    // CTextView
constexpr std::uint32_t kInfoCaption = 0x5d48;  // CStaticText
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
constexpr std::uint32_t kChatVectorConstruct = 0x0044ce90;
constexpr std::uint32_t kChatVectorDestroy = 0x0044dd10;
constexpr std::uint32_t kStringVectorConstruct = 0x00414510;
constexpr std::uint32_t kZeroSixDwords = 0x005ec1e0;
constexpr std::uint32_t kBannerConstruct = 0x005ebfb0;
constexpr std::uint32_t kGetLock = 0x004672d0;
constexpr std::uint32_t kLockConstruct = 0x0060da00;
constexpr std::uint32_t kLockDestroy = 0x0060da20;
constexpr std::uint32_t kManagerUpdate = 0x004532f0;
constexpr std::uint32_t kManagerState = 0x00601270;     // Lobby::CMemoryBlock::Size (folded: +0xc)
constexpr std::uint32_t kTakeSelectionChanged = 0x00457930;
constexpr std::uint32_t kFindSelectedEntry = 0x00457940;
constexpr std::uint32_t kGetSelectedText = 0x004575f0;
constexpr std::uint32_t kGetSelectedStrings = 0x00457790;
constexpr std::uint32_t kGetSelectionPosition = 0x00457570;
constexpr std::uint32_t kGetSelection = 0x004579f0;
constexpr std::uint32_t kGetStateGroup = 0x00452390;
constexpr std::uint32_t kTakeChatMessages = 0x00454170;
constexpr std::uint32_t kMergeGroupLists = 0x004570f0;
constexpr std::uint32_t kClearSuspended = 0x00451110;
constexpr std::uint32_t kGetPrivateChats = 0x005dd690;
constexpr std::uint32_t kGroupBlock84 = 0x005db500;
constexpr std::uint32_t kGroupVector100 = 0x005db560;
constexpr std::uint32_t kGroupVectorB8 = 0x005db540;
constexpr std::uint32_t kGroupVector9c = 0x005db530;
constexpr std::uint32_t kGroupName = 0x005db130;
constexpr std::uint32_t kGroupText = 0x005db260;
constexpr std::uint32_t kGroupMemberCount = 0x005db4f0;  // GetCountOr78
constexpr std::uint32_t kGroupFlag80 = 0x005db520;
constexpr std::uint32_t kRecordLast = 0x0044c620;       // WCValOrderedVector<LobbyRecord18>::last
constexpr std::uint32_t kGroupIndex = 0x0044d600;       // base_index_check of a CGroup vector
constexpr std::uint32_t kStringsResize = 0x0044e340;
constexpr std::uint32_t kStringsAssign = 0x0044cf10;
constexpr std::uint32_t kStringsDestroy = 0x0044cf50;   // WCBareVectorBase<String> (ordered)
constexpr std::uint32_t kStringsDestroyBase = 0x00414770;
constexpr std::uint32_t kStringsCopy = 0x00409c40;
constexpr std::uint32_t kStringsInsertAt = 0x004148a0;
constexpr std::uint32_t kStringsIndex = 0x00428c80;
constexpr std::uint32_t kStringDelete = 0x0044e300;     // String's scalar deleting destructor
constexpr std::uint32_t kGroupsResize = 0x0044e400;
constexpr std::uint32_t kGroupsAssign = 0x0044e3c0;
constexpr std::uint32_t kGroupsDestroy = 0x0044d690;
constexpr std::uint32_t kPlayersResize = 0x0044e3a0;
constexpr std::uint32_t kPlayersAssign = 0x0044e360;
constexpr std::uint32_t kChatsResize = 0x0044e460;
constexpr std::uint32_t kChatsAssign = 0x0044e420;
constexpr std::uint32_t kChatsDestroy = 0x0044db90;
constexpr std::uint32_t kMessagesResize = 0x0044e4c0;
constexpr std::uint32_t kMessagesAssign = 0x0044e480;
constexpr std::uint32_t kMessagesDestroy = 0x0044de40;
constexpr std::uint32_t kCompareChars = 0x0040a140;     // std::string::compare(pos, n, s, count)
constexpr std::uint32_t kSprintf = 0x0061f27e;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
constexpr std::uint32_t kShowMessageBox = 0x00496d50;
constexpr std::uint32_t kTextAddress = 0x005faaa0;
constexpr std::uint32_t kSetStaticText = 0x0041c810;    // CStaticText::SetText (string by value)
constexpr std::uint32_t kClearView = 0x00420730;        // CTextView::Clear
constexpr std::uint32_t kAppendLine = 0x00420a40;       // CTextView::AppendLine
constexpr std::uint32_t kScrollView = 0x00420d60;       // CTextView::ScrollTo
constexpr std::uint32_t kRemoveAllLines = 0x00423a70;
constexpr std::uint32_t kAddLine = 0x004240f0;
constexpr std::uint32_t kSetCellText = 0x004245c0;
constexpr std::uint32_t kSetCellTextColor = 0x00424780;
constexpr std::uint32_t kSelectLine = 0x00425090;
constexpr std::uint32_t kSetZone = 0x00447f00;
constexpr std::uint32_t kProcessStatusMessages = 0x004482d0;
constexpr std::uint32_t kCloseDownloadDialog = 0x00448960;
constexpr std::uint32_t kShowServerInfo = 0x00448d20;
constexpr std::uint32_t kFillGroupList = 0x00447c80;
constexpr std::uint32_t kRefresh = 0x00449b40;
constexpr std::uint32_t kFillGameList = 0x0044aeb0;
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

void TakeLock(std::uintptr_t self, Lock& lock) {
    CallThis(oi::kLockConstruct, Addr(lock), CallThis(oi::kGetLock, Shared(self)));
}
void ReleaseLock(Lock& lock) { CallThis(oi::kLockDestroy, Addr(lock)); }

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
void WithStateGroup(std::uintptr_t self, Dword which, Use use) {
    alignas(4) std::uint8_t group[kGroupBytes];
    const Dword copy = CallThis(oi::kGetStateGroup, Manager(self), Addr(group), which);
    use(copy);
    CallThis(fn::kGroupDestroy, Addr(group));
}

// The vector +0xb8 of state group `which` into the dialog's group vector.
void CopyGroupVector(std::uintptr_t self, Dword which, std::uint32_t field) {
    WithStateGroup(self, which, [&](Dword group) {
        AssignVector(self + field, CallThis(oi::kGroupVectorB8, group), oi::kGroupsResize, oi::kGroupsAssign);
    });
}

// text = the selected text (GetSelectedText into a temporary).
void TakeSelectedText(std::uintptr_t self, Locals& l) {
    String selected;
    const Dword got = CallThis(oi::kGetSelectedText, Manager(self), Addr(&selected));
    msvc6::String_AssignSubstr(&l.text, nullptr, reinterpret_cast<const String*>(static_cast<std::uintptr_t>(got)), 0,
                               msvc6::detail::Npos());
    EraseAndTidy(&selected);
}

// strings = the selected strings; the temporary vector's destruction
// differs between states 1 and 6.
void TakeSelectedStrings(std::uintptr_t self, Locals& l, std::uint32_t vtable, std::uint32_t destructor) {
    alignas(4) std::uint8_t temp[oi::kVectorBytes];
    const Dword got = CallThis(oi::kGetSelectedStrings, Manager(self), Addr(temp));
    AssignVector(Addr(l.strings), got, oi::kStringsResize, oi::kStringsAssign);
    DestroyTemp(temp, vtable, destructor);
}

// ---------------------------------------------------------------------------
// Under the lock: the manager's news by state (0x446744..0x446e4c)
// ---------------------------------------------------------------------------

void TakeServerState(std::uintptr_t self, Locals& l) {  // 0x446744
    l.selectionChanged = (CallThis(oi::kTakeSelectionChanged, Manager(self)) & 0xff) != 0;
    l.found = (CallThis(oi::kFindSelectedEntry, Manager(self)) & 0xff) != 0;
    TakeSelectedText(self, l);
    TakeSelectedStrings(self, l, vtables::kWCOrderedVectorBase_String, oi::kStringsDestroy);
    WithStateGroup(self, oi::kGroupMain, [&](Dword group) {
        alignas(4) Dword block[6];
        const auto* numbers = reinterpret_cast<const Dword*>(
            static_cast<std::uintptr_t>(CallThis(oi::kGroupBlock84, group, Addr(block))));
        std::memcpy(l.stats, numbers, sizeof(l.stats));
    });
    WithStateGroup(self, oi::kGroupMain, [&](Dword group) {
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
    WithStateGroup(self, oi::kGroupSecond,
                   [&](Dword group) { CallThis(fn::kGroupAssign, Addr(l.zoneToSelect), group); });
    CopyGroupVector(self, oi::kGroupFirst, oi::kZones);
    CopyGroupVector(self, oi::kGroupSecond, oi::kChannels);
}

void TakeChatState(std::uintptr_t self, Locals& l) {  // 0x446a31
    {
        alignas(4) std::uint8_t temp[oi::kVectorBytes];
        const Dword got = CallThis(oi::kTakeChatMessages, Manager(self), Addr(temp));
        AssignVector(Addr(l.messages), got, oi::kMessagesResize, oi::kMessagesAssign);
        DestroyTemp(temp, vtables::kWCOrderedVectorBase_CChatMessage, oi::kMessagesDestroy);
    }
    WithStateGroup(self, oi::kGroupMain, [&](Dword group) {
        AssignVector(self + oi::kPlayers, CallThis(oi::kGroupVector9c, group), oi::kPlayersResize,
                     oi::kPlayersAssign);
    });
    CopyGroupVector(self, oi::kGroupMain, oi::kGames);
    WithStateGroup(self, oi::kGroupMain, [&](Dword group) {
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
    alignas(4) std::uint8_t temp[oi::kVectorBytes];
    const Dword got = CallThis(oi::kMergeGroupLists, Manager(self), Addr(temp));
    AssignVector(self + oi::kGames, got, oi::kGroupsResize, oi::kGroupsAssign);
    DestroyTemp(temp, vtables::kWCSortedVectorBase_CGroup, oi::kGroupsDestroy);
}

void TakeGroupInfoState(std::uintptr_t self, Locals& l) {  // 0x446c9a
    CopyGroupVector(self, oi::kGroupFirst, oi::kGroups);
    WithStateGroup(self, oi::kGroupSecond,
                   [&](Dword group) { l.groupValid = (CallThis(fn::kGroupIsValid, group) & 0xff) != 0; });
    l.found = (CallThis(oi::kFindSelectedEntry, Manager(self)) & 0xff) != 0;
    l.selectionChanged = (CallThis(oi::kTakeSelectionChanged, Manager(self)) & 0xff) != 0;
    Field<Dword>(self, oi::kSelectionPosition) = CallThis(oi::kGetSelectionPosition, Manager(self));
    TakeSelectedText(self, l);
    TakeSelectedStrings(self, l, vtables::kWCVectorBase_String, oi::kStringsDestroyBase);
    CallThis(oi::kGetSelection, Manager(self), Addr(&l.selectionIndex), Addr(&l.selectionCount));
}

void TakeManagerState(std::uintptr_t self, Locals& l) {
    Lock lock;
    TakeLock(self, lock);
    l.error = CallThis(fn::kGetMember8, Manager(self));
    l.state = CallThis(oi::kManagerState, Manager(self));
    switch (l.state) {
    case oi::kStateServer: TakeServerState(self, l); break;
    case oi::kStateZones: TakeZonesState(self, l); break;
    case oi::kStateChat: TakeChatState(self, l); break;
    case oi::kStateGameList: TakeGameListState(self); break;
    case oi::kStateGroupInfo: TakeGroupInfoState(self, l); break;
    default: break;  // 5 (hosting) and anything else: nothing
    }
    ReleaseLock(lock);
}

// "Lobbyfehler #%i" in a message box, then the manager's error cleared
// (0x446e65).
void ShowLobbyError(std::uintptr_t self, Dword error) {
    char buffer[oi::kBufferBytes];
    using SprintfFn = int(__cdecl*)(char*, const char*, ...);
    reinterpret_cast<SprintfFn>(oi::kSprintf)(buffer, texts::kLobbyErrorFormat.c_str(), error);
    String message;
    BuildText(&message, buffer, EmptyStart::kTidy, TextTemp::kConstruct);
    CallThis(oi::kShowMessageBox, Field<Dword>(self, oi::kMenuThread), Addr(&message), oi::kMessageBoxOk);
    EraseAndTidy(&message);
    Lock lock;
    TakeLock(self, lock);
    CallThis(oi::kClearSuspended, Manager(self));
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
    CallThis(oi::kSelectLine, list, selected, oi::kSelectAndShow);
}

void FillZoneList(std::uintptr_t self, Locals& l) {  // 0x4470d1
    const std::uintptr_t list = self + oi::kZoneList;
    const std::uintptr_t zones = self + oi::kZones;
    CallThis(oi::kRemoveAllLines, list);
    for (Dword i = 0; i < Field<Dword>(zones, oi::kVectorCount); ++i) {
        CallThis(oi::kAddLine, list, oi::kNone, 0);
        SetGroupCell(list, zones, i, 0, oi::kGroupName);
        SetGroupCell(list, zones, i, 1, oi::kGroupText);
    }
    SelectGroup(list, zones, l.zoneToSelect);
}

void FillChannelList(std::uintptr_t self, Locals& l) {  // 0x447220
    const std::uintptr_t list = self + oi::kChannelList;
    const std::uintptr_t channels = self + oi::kChannels;
    CallThis(oi::kRemoveAllLines, list);
    for (Dword i = 0; i < Field<Dword>(channels, oi::kVectorCount); ++i) {
        char buffer[oi::kBufferBytes];
        using SprintfFn = int(__cdecl*)(char*, const char*, ...);
        reinterpret_cast<SprintfFn>(oi::kSprintf)(buffer, texts::kIntFormat.c_str(),
                                                  CallThis(oi::kGroupMemberCount, GroupAt(channels, i)));
        CallThis(oi::kAddLine, list, oi::kNone, 0);
        SetGroupCell(list, channels, i, 0, oi::kGroupName);
        {
            String members;
            BuildText(&members, buffer, EmptyStart::kTidy, TextTemp::kAssign);
            CallThis(oi::kSetCellText, list, i, 1, Addr(&members));
            EraseAndTidy(&members);
        }
        SetGroupCell(list, channels, i, 2, oi::kGroupText);
        if ((CallThis(oi::kGroupFlag80, GroupAt(channels, i)) & 0xff) != 0) {
            for (Dword column = 0; column < 3; ++column) {
                CallThis(oi::kSetCellTextColor, list, i, column, oi::kFlaggedColour);
            }
        }
    }
    SelectGroup(list, channels, l.channelToSelect);
}

// The caption +0x5d48 = text (a string by value built in the argument area).
void SetCaption(std::uintptr_t self, const char* text) {
    String argument;
    BuildText(&argument, text, EmptyStart::kTidy, TextTemp::kAssign);
    using SetTextFn = Dword(__fastcall*)(std::uintptr_t, void*, String);
    reinterpret_cast<SetTextFn>(oi::kSetStaticText)(self + oi::kInfoCaption, nullptr, argument);
}

const char* Text(std::uintptr_t self, Dword id) {
    const Dword address = CallThis(oi::kTextAddress, Field<Dword>(self, oi::kGraphics), id, kAllChars);
    return reinterpret_cast<const char*>(static_cast<std::uintptr_t>(address));
}

// The selection's line "<text> <index + 1> <text> <count> <text>" and the
// selected text and "" in front of the strings (0x447836).
void DescribeSelection(std::uintptr_t self, Locals& l) {
    // The texts in the original's order: the last argument first.
    const char* third = Text(self, oi::kSelectionText3);
    const char* second = Text(self, oi::kSelectionText2);
    const char* first = Text(self, oi::kSelectionText1);
    char buffer[oi::kBufferBytes];
    using SprintfFn = int(__cdecl*)(char*, const char*, ...);
    reinterpret_cast<SprintfFn>(oi::kSprintf)(buffer, texts::kDownloadProgressFormat.c_str(), first,
                                              l.selectionIndex + 1, second, l.selectionCount, third);
    SetCaption(self, buffer);
    CallThis(oi::kStringsInsertAt, Addr(l.strings), 0, Addr(&l.text));
    String empty;
    BuildText(&empty, texts::kEmpty.c_str(), EmptyStart::kTidy, TextTemp::kConstruct);
    CallThis(oi::kStringsInsertAt, Addr(l.strings), 1, Addr(&empty));
    EraseAndTidy(&empty);
}

void ShowGroupInfoPage(std::uintptr_t self, Locals& l) {  // 0x447527
    CallThis(oi::kFillGroupList, self, self + oi::kGroupList, self + oi::kGroups);
    const std::uintptr_t view = self + oi::kInfoView;
    if (!l.groupValid) {
        CallThis(oi::kClearView, view);
        SetCaption(self, Text(self, oi::kNoGroupText));
        return;
    }
    if (!l.found) {
        CallThis(oi::kClearView, view);
        SetCaption(self, Text(self, oi::kNoSelectionText));
        return;
    }
    if (!l.selectionChanged) {
        return;
    }
    CallThis(oi::kClearView, view);
    const bool noText = CallThis(oi::kCompareChars, Addr(&l.text), 0, l.text.len, texts::kEmpty.address(), 0) == 0;
    if (noText && Field<Dword>(Addr(l.strings), oi::kVectorCount) == 0) {
        SetCaption(self, Text(self, oi::kNothingSelectedText));
    } else {
        DescribeSelection(self, l);
    }
    for (Dword i = 0; i < Field<Dword>(Addr(l.strings), oi::kVectorCount); ++i) {
        const Dword index = CallThis(oi::kStringsIndex, Addr(l.strings), i);
        const Dword line = Field<Dword>(Addr(l.strings), oi::kVectorData) + index * oi::kStringBytes;
        CallThis(oi::kAppendLine, view, line, 1);
    }
    CallThis(oi::kScrollView, view, 0);
}

void ShowPage(std::uintptr_t self, Locals& l) {
    switch (l.state) {
    case oi::kStateServer: ShowServerPage(self, l); break;
    case oi::kStateZones:
        FillZoneList(self, l);
        FillChannelList(self, l);
        break;
    case oi::kStateChat: CallThis(oi::kRefresh, self, Addr(l.messages)); break;
    case oi::kStateGameList: CallThis(oi::kFillGameList, self, self + oi::kGameList); break;
    case oi::kStateGroupInfo: ShowGroupInfoPage(self, l); break;
    default: break;
    }
}

// The element's vtable slot 7 (through the virtual base, +4).
void RedrawElement(std::uintptr_t self) {
    const std::uintptr_t vbptr = self + oi::kElementVbPtr;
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
        reinterpret_cast<DeleteFn>(oi::kOperatorDelete)(data);
    }
    Field<Dword>(vector, 0) = vtables::kWCExcept;
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnIdle(std::uintptr_t self, void* edx, std::uint32_t unused);
using LobbyOnIdleFn = decltype(&CLobbyDialog_OnIdle);

S3RE_HOOK_UNVERIFIED(0x004465e0, CLobbyDialog_OnIdle, LobbyOnIdleFn, Original_CLobbyDialog_OnIdle,
                     CLobbyDialog_OnIdle);

// Purpose: Keeps the lobby dialog up to date while it is open: takes what
// the lobby manager collected (server info, zones and channels, chat
// messages and players, games, group details), reports a lobby error, and
// refreshes the page of the current lobby state.
std::uint32_t __fastcall CLobbyDialog_OnIdle(std::uintptr_t self, void*, std::uint32_t) {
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
        CallThis(oi::kManagerUpdate, Manager(self), oi::kUpdateArgument);
        ReleaseLock(lock);
    }
    TakeManagerState(self, l);
    if (l.error != 0) {
        ShowLobbyError(self, l.error);
    }
    CallThis(oi::kSetZone, self, l.state);
    if ((CallThis(oi::kProcessStatusMessages, self) & 0xff) == 0) {
        // The lobby was left (0x446fbb).
        EraseAndTidy(&l.banner.name);
        Field<Dword>(Addr(l.strings), 0) = vtables::kWCOrderedVectorBase_String;
        CallThis(oi::kStringsDestroy, Addr(l.strings));
    } else {
        CallThis(oi::kCloseDownloadDialog, self);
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

}  // namespace s3re::game::ui
