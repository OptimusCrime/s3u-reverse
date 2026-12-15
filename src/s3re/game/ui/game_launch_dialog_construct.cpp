// Menus::priv::CGameLaunchDialog::CGameLaunchDialog (0x0048b8d0;
// Dirk\netdialogs.cpp, r20-part4). thiscall (graphicsData, drawThread,
// sharedData, inLobby, mostDerived) ret 0x14. EAX = this.
//
//   most derived: vbptrs +4 = 0x6581cc, +0x3c = 0x6581c4, the virtual base
//     CScreenElement() 0x415610 at +0xcfc (EH state 0 with the base flag);
//   CDialog({0, 0, 800, 600}, background, 0) 0x427850, the background
//     GuiImagePointer 0x5fac70 (0x2000e) on graphicsData; +0xc0 =
//     drawThread, +0xc4 = sharedData (CMenuSharedData), +0xc8 =
//     graphicsData, byte +0xcc = inLobby, byte +0xcd = 0 (state 1);
//   the line height: Dialog::GetLineHeight(1) 0x4168d0 on the element, at
//     least 16 (called a second time when it is);
//   CListView +0xd0 (ScaleBy4(5, 22, 195, 129), 5, line height, 1) 0x423540
//     (2); five CImageButtons 0x41abe0 +0x68c, +0x70c, +0x78c, +0x80c,
//     +0x88c (ScaleBy4(5 + 15 * i, 5, 17 + 15 * i, 17), 0, picture, 0, 1,
//     -1, 1; pictures 0x2001c..0x2001f, 0x300001; 3..7); three CTextButtons
//     0x41b640 +0x90c (0x90050), +0x9a0 (0x90052), +0xa34 (0x90051) (8..10);
//     CStaticText (text id) 0x41c680 +0xac8 (ScaleBy4(5, 139, 90, 145),
//     0x90014, 0x24) (11);
//   two CStaticTexts 0x41c3e0 +0xb0c (ScaleBy4(125, 5, 195, 11)) and +0xb50
//     (ScaleBy4(125, 11, 195, 17)) with an empty string (font 0x24), the
//     string built as string(string("")) (_Tidy 0x402170, assign(chars)
//     0x4021c0, assign(substr) 0x401d60, _Tidy(true) called for one
//     temporary, inlined for the other) and destroyed by an inlined
//     erase(0, npos) (_Split 0x4020a0, memmove, _Grow 0x401f80) and
//     _Tidy(true); CStaticText (text id) +0xb94 (ScaleBy4(5, 129, 90, 135),
//     0x90169, 0x24) (26);
//   twelve functors {vtable, this, member, 0, 0}: CDefaultFunctor 0x6581c0
//     +0xbd8 OnCancel 0x48c550, +0xbf0 OnStartGame 0x48c590, +0xc08 OnWarp
//     0x48c820, +0xc20 OnIdle 0x48e180; CListViewFunctor 0x6581b8 +0xc38
//     OnReadyCell 0x48d930, +0xc50 OnChatCell 0x48d620, +0xc68 OnRemovePlayerCell
//     0x48c8b0, +0xc80 OnCloseSlotCell 0x48cfd0, +0xc98 OnTeamCell 0x48d9e0;
//     CDefaultFunctor +0xcb0 OnRaceButton 0x48ddf0, +0xcc8 OnHoverOn 0x48c530 (byte +0xcd = 1),
//     +0xce0 OnHoverOff 0x48c540 (byte +0xcd = 0);
//   the vtables (+0 0x6581b0, +0x38 0x6581a4, element 0x658120), vtordisp
//     displacement - 0xcf8; the list's element slot 6 (+0x18) with 1;
//   the columns: AddColumnWithTextId 0x423d30 (0x900f5, 0, 120, 32, 0);
//     in the lobby AddColumn 0x423ab0 (0, 60, 32, 0), else
//     AddColumnWithTextId (0x90168, 0, 60, 32, 0); (0x900f6, 0, 80, 32, 0);
//     AddColumn (3, 24, 0, lobby ? 0 : +0xc98), SetColumnTooltip 0x423fe0
//     (3, 0x900f8); AddColumn (5, 24, 0, 0), tooltip (4, 0x900f9); in the
//     lobby AddColumn (2, 380, 0, 0), else AddColumnWithTextId (0x900f7, 2,
//     380, 0, +0xc50); outside the lobby AddColumn (3, 24, 0, +0xc38) and
//     tooltip (6, 0x900fa), and for the host (GameSettings::IsHost 0x4318a0)
//     AddColumn (3, 24, 0, +0xc68), tooltip (7, 0x900fb), and unless a
//     savegame (GameSettings::IsSavegame 0x4373c0) AddColumn (3, 24, 0,
//     +0xc80), tooltip (8, 0x900fc);
//   the image buttons' +0x38 = +0xcb0, their tooltips SetTooltipTextId
//     0x418330 (0x900fd..0x90100, 0x90154); +0x944 = +0xbd8, +0xa6c = +0xbf0,
//     +0x9d8 = +0xc08; the image and text buttons' +0x3c / +0x40 = +0xcc8 /
//     +0xce0; the tooltip of +0x9a0 (0x90101);
//   AddChild 0x416f10: the elements of the list and of +0x90c, the static
//     texts +0xb0c, +0xb50, +0xac8, the elements of the image buttons
//     +0x68c..+0x80c; ShowChild 0x417090 (GameSettings::RandomRaceAmazons
//     0x437450 & 0xff, the element of +0x88c); AddChild +0xb94;
//     for the host while sharedData's +0x15c is clear, the element of
//     +0xa34;
//   the list's +8 (its idle functor) = +0xc20; UpdatePlayerList 0x48fb30.
// The strings' allocator bytes are inLobby's argument byte (the original
// passes its slot), as ours.
// The original tests the constant "" 0x7a7868 for null before building the
// strings (never taken); ours leaves it out.
// Unwinding (funcinfo 0x6795b8, 27 states): the members (0..11, 16, 17,
// 23, 24, 26) and the local strings (text, its two temporaries) by
// ~string 0x401b60 or _Tidy_free 0x401d20; ours the same table in a
// __finally.

#include "game/call.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, std::uint32_t out, std::uint32_t id);
std::uint32_t __stdcall Lobby_ScaleBy4_44c450(std::uint32_t* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// ui/controls.cpp
std::uintptr_t __fastcall CImageButton_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t toggle,
                                                 std::uint32_t file, std::uint32_t normal, std::uint32_t pressed,
                                                 std::uint32_t hover, std::uint32_t mostDerived);
std::uintptr_t __fastcall CStaticText_ConstructTextId(std::uintptr_t self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t font);
std::uintptr_t __fastcall CTextButton_ConstructTextId(std::uintptr_t self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t toggle, std::uint32_t file,
                                                      std::uint32_t mostDerived);
// ui/game_launch_player_list.cpp
std::uint32_t __fastcall CGameLaunchDialog_UpdatePlayerList(std::uintptr_t self, void*);
// ui/game_settings_access.cpp
std::uint8_t __fastcall GameSettings_IsSavegame(const GameSettings* self, void*);
std::uint8_t __fastcall GameSettings_RandomRaceAmazons(const GameSettings* self, void*);
// ui/game_settings_load.cpp
std::uint32_t __fastcall GameSettings_IsHost(GameSettings* self, void*);
// ui/screen_element.cpp
void* __fastcall CScreenElement_Construct(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
std::uintptr_t __fastcall CListView_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t flags,
                                              std::uint32_t lineHeight, std::uint32_t mostDerived);
// ui/ui_control_members.cpp
std::uint32_t __fastcall CControl_SetTooltipTextId(ui::CControl* self, void*, std::uint32_t textId);
// ui/ui_dialog_fonts.cpp
std::int32_t __fastcall Dialog_GetLineHeight(void*, void*, std::uint32_t);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenGroup_AddChild(ui::CScreenGroup* self, void*, std::uint32_t child);
// ui/ui_group_members.cpp
std::uint32_t __fastcall CScreenGroup_ShowChild(ui::CScreenGroup* self, void*, std::uint32_t show, std::uint32_t child);
// ui/ui_list_view_cells.cpp
void __fastcall CListView_SetColumnTooltip(std::uintptr_t self, void*, std::uint32_t column, std::uint32_t textId);
// ui/ui_list_view_columns.cpp
void __fastcall CListView_AddColumn(std::uintptr_t self, void*, std::uint32_t type, std::uint32_t width,
                                    std::uint32_t a, std::uint32_t listener);
void __fastcall CListView_AddColumnWithTextId(std::uintptr_t self, void*, std::uint32_t textId, std::uint32_t type,
                                              std::uint32_t width, std::uint32_t a, std::uint32_t listener);
// ui/ui_static_text.cpp
void* __fastcall CStaticText_Construct(void* self, void*, const RECT* rect, const msvc6::String* text,
                                       std::uint32_t font);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kElementConstruct = 0x00415610;     // CScreenElement::CScreenElement()
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);       // CScreenElement::~CScreenElement
constexpr std::uintptr_t kDialogConstruct = 0x00427850;      // CDialog::CDialog
S3RE_CODE_CONSTANT std::uintptr_t kDialogDestroy = S3RE_CODE(0x0042a0a0, CDialog_Destroy);        // CDialog::~CDialog
constexpr std::uintptr_t kGuiImage = 0x005fac70;             // CGraphicsData::GuiImagePointer
constexpr std::uintptr_t kScaleBy4 = 0x0044c450;             // Lobby_ScaleBy4
constexpr std::uintptr_t kLineHeight = 0x004168d0;           // Dialog::GetLineHeight
constexpr std::uintptr_t kListViewConstruct = 0x00423540;    // CListView::CListView
S3RE_CODE_CONSTANT std::uintptr_t kListViewDestroy = S3RE_CODE(0x00441700, CompleteDestructor_441700);      // CListView's destructor
constexpr std::uintptr_t kImageButtonConstruct = 0x0041abe0;  // CImageButton::CImageButton
S3RE_CODE_CONSTANT std::uintptr_t kImageButtonDestroy = S3RE_CODE(0x0041e270, CompleteDestructor_41e270);   // CImageButton's destructor
constexpr std::uintptr_t kTextButtonConstruct = 0x0041b640;  // CTextButton::CTextButton (text id)
S3RE_CODE_CONSTANT std::uintptr_t kTextButtonDestroy = S3RE_CODE(0x00439520, CompleteDestructor_439520);    // ~CTextButton
constexpr std::uintptr_t kStaticTextId = 0x0041c680;         // CStaticText::CStaticText (text id)
constexpr std::uintptr_t kStaticText = 0x0041c3e0;           // CStaticText::CStaticText (string)
S3RE_CODE_CONSTANT std::uintptr_t kStaticTextDestroy = S3RE_CODE(0x0041c580, CStaticText_Destroy);    // CStaticText::~CStaticText
constexpr std::uintptr_t kAddColumn = 0x00423ab0;            // CListView::AddColumn
constexpr std::uintptr_t kAddColumnWithTextId = 0x00423d30;  // CListView::AddColumnWithTextId
constexpr std::uintptr_t kSetColumnTooltip = 0x00423fe0;     // CListView::SetColumnTooltip
constexpr std::uintptr_t kIsHost = 0x004318a0;               // GameSettings::IsHost
constexpr std::uintptr_t kIsSavegame = 0x004373c0;           // GameSettings::IsSavegame
constexpr std::uintptr_t kRandomRaceAmazons = 0x00437450;    // GameSettings::RandomRaceAmazons
constexpr std::uintptr_t kSetTooltipTextId = 0x00418330;     // CControl::SetTooltipTextId
constexpr std::uintptr_t kGroupAddChild = 0x00416f10;        // CScreenGroup::AddChild
constexpr std::uintptr_t kGroupShowChild = 0x00417090;       // CScreenGroup::ShowChild
constexpr std::uintptr_t kUpdatePlayerList = 0x0048fb30;     // CGameLaunchDialog::UpdatePlayerList
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);        // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);       // std::string::_Tidy(true)

// The functors' members.
S3RE_CODE_CONSTANT std::uint32_t kOnCancel = S3RE_CODE(0x0048c550, GameLaunchDialog_OnCancel);
S3RE_CODE_CONSTANT std::uint32_t kOnStartGame = S3RE_CODE(0x0048c590, CGameLaunchDialog_OnStartGame);
S3RE_CODE_CONSTANT std::uint32_t kOnWarp = S3RE_CODE(0x0048c820, GameLaunchDialog_OnWarp);
S3RE_CODE_CONSTANT std::uint32_t kOnIdle = S3RE_CODE(0x0048e180, CGameLaunchDialog_OnIdle);
S3RE_CODE_CONSTANT std::uint32_t kOnReadyCell = S3RE_CODE(0x0048d930, CGameLaunchDialog_OnReadyCell);
S3RE_CODE_CONSTANT std::uint32_t kOnChatCell = S3RE_CODE(0x0048d620, CGameLaunchDialog_OnChatCell);
S3RE_CODE_CONSTANT std::uint32_t kOnRemovePlayerCell = S3RE_CODE(0x0048c8b0, CGameLaunchDialog_OnRemovePlayerCell);
S3RE_CODE_CONSTANT std::uint32_t kOnCloseSlotCell = S3RE_CODE(0x0048cfd0, CGameLaunchDialog_OnCloseSlotCell);
S3RE_CODE_CONSTANT std::uint32_t kOnTeamCell = S3RE_CODE(0x0048d9e0, CGameLaunchDialog_OnTeamCell);
S3RE_CODE_CONSTANT std::uint32_t kOnRaceButton = S3RE_CODE(0x0048ddf0, CGameLaunchDialog_OnRaceButton);
S3RE_CODE_CONSTANT std::uint32_t kOnHoverOn = S3RE_CODE(0x0048c530, CGameLaunchDialog_OnHoverOn);   // byte +0xcd = 1
S3RE_CODE_CONSTANT std::uint32_t kOnHoverOff = S3RE_CODE(0x0048c540, CGameLaunchDialog_OnHoverOff);  // byte +0xcd = 0

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kGroupPart = 0x38;
constexpr std::size_t kGroupVbPtr = 0x3c;
constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kDialogEnd = 0xc4;  // ~CDialog's `this`
constexpr std::size_t kSharedData = 0xc4;
constexpr std::size_t kGraphicsData = 0xc8;
constexpr std::size_t kInLobby = 0xcc;
constexpr std::size_t kHover = 0xcd;
constexpr std::size_t kPlayerList = 0xd0;  // CListView
constexpr std::size_t kListIdleFunctor = 0xd8;
constexpr std::size_t kImageButtons[] = {0x68c, 0x70c, 0x78c, 0x80c, 0x88c};
constexpr std::size_t kCancelButton = 0x90c;  // CTextButton 0x90050
constexpr std::size_t kWarpButton = 0x9a0;    // 0x90052
constexpr std::size_t kStartButton = 0xa34;   // 0x90051
constexpr std::size_t kCaption = 0xac8;       // CStaticText (text id)
constexpr std::size_t kTextA = 0xb0c;         // CStaticText
constexpr std::size_t kTextB = 0xb50;         // CStaticText
constexpr std::size_t kCaption2 = 0xb94;      // CStaticText (text id)
constexpr std::size_t kFunctorCancel = 0xbd8;
constexpr std::size_t kFunctorStart = 0xbf0;
constexpr std::size_t kFunctorWarp = 0xc08;
constexpr std::size_t kFunctorIdle = 0xc20;
constexpr std::size_t kFunctorReady = 0xc38;
constexpr std::size_t kFunctorChat = 0xc50;
constexpr std::size_t kFunctorRemove = 0xc68;
constexpr std::size_t kFunctorClose = 0xc80;
constexpr std::size_t kFunctorTeam = 0xc98;
constexpr std::size_t kFunctorRace = 0xcb0;
constexpr std::size_t kFunctorHoverOn = 0xcc8;
constexpr std::size_t kFunctorHoverOff = 0xce0;
constexpr std::size_t kElement = 0xcfc;
constexpr std::int32_t kVtorDispBase = 0xcf8;
constexpr std::size_t kSharedLobbyFlag = 0x15c;  // CMenuSharedData's lobby flag
// A button's functor fields.
constexpr std::size_t kButtonClick = 0x38;
constexpr std::size_t kButtonHoverOn = 0x3c;
constexpr std::size_t kButtonHoverOff = 0x40;

constexpr std::uint32_t kBackgroundImage = 0x2000e;
constexpr std::uint32_t kImagePictures[] = {0x2001c, 0x2001d, 0x2001e, 0x2001f, 0x300001};  // raw-ok: picture ids
constexpr std::uint32_t kImageTooltips[] = {0x900fd, 0x900fe, 0x900ff, 0x90100, 0x90154};  // raw-ok: text ids
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kFont = 0x24;
constexpr std::int32_t kMinLineHeight = 16;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1 of the inlined copy
constexpr std::uint32_t kSlotShow = 6;
constexpr LONG kScreenWidth = 800;
constexpr LONG kScreenHeight = 600;

// The original's three local strings (ebp-0x4c, -0x3c, -0x2c).
struct Frame {
    String text;
    String chars;  // string(chars)
    String copy;   // string(string(chars))
};

enum Slot : std::uint8_t { kText, kChars, kCopy, kObject };
struct FrameUnwind {
    int toState;
    Slot slot;
    std::uintptr_t destroy;
    std::size_t offset;
};

S3RE_CODE_CONSTANT FrameUnwind kUnwindMap[] = {
    {-1, kObject, kElementDestroy, kElement},            // 0 (with the base flag)
    {0, kObject, kDialogDestroy, kDialogEnd},            // 1
    {1, kObject, kListViewDestroy, kPlayerList},         // 2
    {2, kObject, kImageButtonDestroy, 0x68c},            // 3
    {3, kObject, kImageButtonDestroy, 0x70c},            // 4
    {4, kObject, kImageButtonDestroy, 0x78c},            // 5
    {5, kObject, kImageButtonDestroy, 0x80c},            // 6
    {6, kObject, kImageButtonDestroy, 0x88c},            // 7
    {7, kObject, kTextButtonDestroy, kCancelButton},     // 8
    {8, kObject, kTextButtonDestroy, kWarpButton},       // 9
    {9, kObject, kTextButtonDestroy, kStartButton},      // 10
    {10, kObject, kStaticTextDestroy, kCaption},         // 11
    {11, kText, kStringTidyFree, 0},                     // 12
    {12, kChars, kStringTidyFree, 0},                    // 13
    {13, kCopy, kStringTidyFree, 0},                     // 14
    {11, kText, kStringDestroy, 0},                      // 15
    {15, kObject, kStaticTextDestroy, kTextA},           // 16
    {11, kObject, kStaticTextDestroy, kTextA},           // 17
    {17, kText, kStringTidyFree, 0},                     // 18
    {17, kText, kStringTidyFree, 0},                     // 19
    {19, kChars, kStringTidyFree, 0},                    // 20
    {20, kCopy, kStringTidyFree, 0},                     // 21
    {17, kText, kStringDestroy, 0},                      // 22
    {22, kObject, kStaticTextDestroy, kTextB},           // 23
    {17, kObject, kStaticTextDestroy, kTextB},           // 24
    {24, kText, kStringTidyFree, 0},                     // 25
    {24, kObject, kStaticTextDestroy, kCaption2},        // 26
};

void UnwindFrame(std::uintptr_t self, Frame& frame, int state, bool builtBase) {
    String* const slots[] = {&frame.text, &frame.chars, &frame.copy};
    while (state >= 0) {
        const FrameUnwind& entry = kUnwindMap[state];
        if (entry.slot == kObject) {
            if (state != 0 || builtBase) {
                CallThis(entry.destroy, self + entry.offset);
            }
        } else {
            CallThis(entry.destroy, slots[entry.slot]);
        }
        state = entry.toState;
    }
}

void TidyInline(String* s) {
    if (s->ptr != nullptr) {
        msvc6::detail::Release(s->ptr);
    }
    msvc6::detail::Clear(s);
}

void StoreFunctor(std::uintptr_t self, std::size_t at, std::uint32_t vtable, std::uint32_t member) {
    Field(self, at) = vtable;
    Field(self, at + 4) = static_cast<std::uint32_t>(self);
    Field(self, at + 8) = member;
    Field(self, at + 12) = 0;
    Field(self, at + 16) = 0;
}

// The inlined `text = string(string(""))` of the two static texts: the
// text's _Tidy, then state `first`; the temporaries (first + 1, first + 2).
void BuildEmptyText(Frame& frame, volatile int& state, std::uint8_t allocator, int first) {
    frame.text.allocator = allocator;
    msvc6::String_Tidy(&frame.text, nullptr, 0);
    state = first;
    const char* empty = texts::kEmpty.c_str();
    frame.chars.allocator = allocator;
    msvc6::String_Tidy(&frame.chars, nullptr, 0);
    msvc6::String_AssignChars(&frame.chars, nullptr, empty, msvc6::detail::Length(empty));
    frame.copy.allocator = allocator;
    state = first + 1;
    msvc6::String_Tidy(&frame.copy, nullptr, 0);
    msvc6::String_AssignSubstr(&frame.copy, nullptr, &frame.chars, 0, kAll);
    state = first + 2;
    msvc6::String_AssignSubstr(&frame.text, nullptr, &frame.copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&frame.copy, nullptr, 1);
    TidyInline(&frame.chars);
}

}  // namespace

std::uintptr_t __fastcall CGameLaunchDialog_Construct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                                      std::uint32_t drawThread, std::uint32_t sharedData,
                                                      std::uint32_t inLobby, std::uint32_t mostDerived);
using GameLaunchConstructFn = decltype(&CGameLaunchDialog_Construct);

S3RE_HOOK(0x0048b8d0, CGameLaunchDialog_Construct, GameLaunchConstructFn, Original_CGameLaunchDialog_Construct,
          CGameLaunchDialog_Construct);

// Purpose: Builds the multiplayer game launch screen: the player list with
// its columns (depending on lobby, host and savegame), the race buttons,
// cancel / warp / start buttons and captions, then fills the player list.
std::uintptr_t __fastcall CGameLaunchDialog_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                                      std::uint32_t drawThread, std::uint32_t sharedData,
                                                      std::uint32_t inLobby, std::uint32_t mostDerived) {
    Frame frame;
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            Field(self, kElementVbPtr) = vbtables::kCGameLaunchDialog;
            Field(self, kGroupVbPtr) = vbtables::kCGameLaunchDialog_group;
            CallThis(S3RE_CALL(kElementConstruct, CScreenElement_Construct), self + kElement);
            builtBase = true;
            state = 0;
        }
        std::uint32_t backgroundSlot = 0;
        const std::uint32_t background = *reinterpret_cast<const std::uint32_t*>(CallThis(
            S3RE_CALL(kGuiImage, CGraphicsData_GuiImagePointer), graphicsData, &backgroundSlot, kBackgroundImage));
        const RECT screen{0, 0, kScreenWidth, kScreenHeight};
        S3RE_CALL(kDialogConstruct, CDialog_Construct)(self, nullptr, screen, background, 0);
        Field(self, kDrawThread) = drawThread;
        Field(self, kSharedData) = sharedData;
        Field(self, kGraphicsData) = graphicsData;
        Byte(self, kInLobby) = static_cast<std::uint8_t>(inLobby);
        Byte(self, kHover) = 0;
        state = 1;

        // 0x48b98d: the line height, at least 16.
        std::int32_t lineHeight = static_cast<std::int32_t>(
            CallThis(S3RE_CALL(kLineHeight, Dialog_GetLineHeight), ElementAt(self + kElementVbPtr), 1));
        if (lineHeight < kMinLineHeight) {
            lineHeight = kMinLineHeight;
        } else {
            lineHeight = static_cast<std::int32_t>(
                CallThis(S3RE_CALL(kLineHeight, Dialog_GetLineHeight), ElementAt(self + kElementVbPtr), 1));
        }
        RECT rect{};
        const auto scale = [&](std::int32_t x, std::int32_t y, std::int32_t right, std::int32_t bottom) {
            return CallThis(S3RE_CALL(kScaleBy4, Lobby_ScaleBy4_44c450), self, &rect, x, y, right, bottom);
        };
        CallThis(S3RE_CALL(kListViewConstruct, CListView_Construct), self + kPlayerList, scale(5, 22, 195, 129), 5,
                 lineHeight, 1);
        state = 2;
        for (int i = 0; i < 5; ++i) {
            CallThis(S3RE_CALL(kImageButtonConstruct, CImageButton_Construct), self + kImageButtons[i],
                     scale(5 + 15 * i, 5, 17 + 15 * i, 17), 0, kImagePictures[i], 0, 1, -1, 1);
            state = 3 + i;
        }
        CallThis(S3RE_CALL(kTextButtonConstruct, CTextButton_ConstructTextId), self + kCancelButton,
                 scale(110, 139, 135, 145), 0x90050, 0, kButtonStyle, 1);
        state = 8;
        CallThis(S3RE_CALL(kTextButtonConstruct, CTextButton_ConstructTextId), self + kWarpButton,
                 scale(140, 139, 165, 145), 0x90052, 0, kButtonStyle, 1);
        state = 9;
        CallThis(S3RE_CALL(kTextButtonConstruct, CTextButton_ConstructTextId), self + kStartButton,
                 scale(170, 139, 195, 145), 0x90051, 0, kButtonStyle, 1);
        state = 10;
        CallThis(S3RE_CALL(kStaticTextId, CStaticText_ConstructTextId), self + kCaption, scale(5, 139, 90, 145),
                 0x90014, kFont);
        state = 11;

        // 0x48bbf9: the two static texts with an empty string, each string
        // destroyed by the inlined erase(0, npos) and _Tidy(true).
        const std::uint8_t allocator = static_cast<std::uint8_t>(inLobby);
        BuildEmptyText(frame, state, allocator, 12);
        state = 15;
        CallThis(S3RE_CALL(kStaticText, CStaticText_Construct), self + kTextA, scale(125, 5, 195, 11), &frame.text,
                 kFont);
        state = 18;
        msvc6::detail::Erase(&frame.text, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&frame.text, nullptr, 1);
        BuildEmptyText(frame, state, allocator, 19);
        state = 22;
        CallThis(S3RE_CALL(kStaticText, CStaticText_Construct), self + kTextB, scale(125, 11, 195, 17), &frame.text,
                 kFont);
        state = 25;
        msvc6::detail::Erase(&frame.text, 0, msvc6::detail::Npos());
        state = 24;
        msvc6::String_Tidy(&frame.text, nullptr, 1);
        CallThis(S3RE_CALL(kStaticTextId, CStaticText_ConstructTextId), self + kCaption2, scale(5, 129, 90, 135),
                 0x90169, kFont);
        state = 26;

        // 0x48bef8: the functors.
        StoreFunctor(self, kFunctorCancel, vtables::kGameLaunchDefaultFunctor, kOnCancel);
        StoreFunctor(self, kFunctorStart, vtables::kGameLaunchDefaultFunctor, kOnStartGame);
        StoreFunctor(self, kFunctorWarp, vtables::kGameLaunchDefaultFunctor, kOnWarp);
        StoreFunctor(self, kFunctorIdle, vtables::kGameLaunchDefaultFunctor, kOnIdle);
        StoreFunctor(self, kFunctorReady, vtables::kGameLaunchListViewFunctor, kOnReadyCell);
        StoreFunctor(self, kFunctorChat, vtables::kGameLaunchListViewFunctor, kOnChatCell);
        StoreFunctor(self, kFunctorRemove, vtables::kGameLaunchListViewFunctor, kOnRemovePlayerCell);
        StoreFunctor(self, kFunctorClose, vtables::kGameLaunchListViewFunctor, kOnCloseSlotCell);
        StoreFunctor(self, kFunctorTeam, vtables::kGameLaunchListViewFunctor, kOnTeamCell);
        StoreFunctor(self, kFunctorRace, vtables::kGameLaunchDefaultFunctor, kOnRaceButton);
        StoreFunctor(self, kFunctorHoverOn, vtables::kGameLaunchDefaultFunctor, kOnHoverOn);
        StoreFunctor(self, kFunctorHoverOff, vtables::kGameLaunchDefaultFunctor, kOnHoverOff);
        StoreDialogVtables(self, vtables::kCGameLaunchDialog, vtables::kCGameLaunchDialog_group,
                           vtables::kCGameLaunchDialog_element, kVtorDispBase);
        CallVirtual(ElementAt(self + kPlayerList + 4), kSlotShow, 1);

        // 0x48c0d9: the player list's columns.
        const std::uintptr_t list = self + kPlayerList;
        const auto inLobbyNow = [&] { return Byte(self, kInLobby) != 0; };
        CallThis(S3RE_CALL(kAddColumnWithTextId, CListView_AddColumnWithTextId), list, 0x900f5, 0, 120, 32, 0);
        if (!inLobbyNow()) {
            CallThis(S3RE_CALL(kAddColumnWithTextId, CListView_AddColumnWithTextId), list, 0x90168, 0, 60, 32, 0);
        } else {
            CallThis(S3RE_CALL(kAddColumn, CListView_AddColumn), list, 0, 60, 32, 0);
        }
        CallThis(S3RE_CALL(kAddColumnWithTextId, CListView_AddColumnWithTextId), list, 0x900f6, 0, 80, 32, 0);
        CallThis(S3RE_CALL(kAddColumn, CListView_AddColumn), list, 3, 24, 0,
                 inLobbyNow() ? 0u : static_cast<std::uint32_t>(self + kFunctorTeam));
        CallThis(S3RE_CALL(kSetColumnTooltip, CListView_SetColumnTooltip), list, 3, 0x900f8);
        CallThis(S3RE_CALL(kAddColumn, CListView_AddColumn), list, 5, 24, 0, 0);
        CallThis(S3RE_CALL(kSetColumnTooltip, CListView_SetColumnTooltip), list, 4, 0x900f9);
        if (inLobbyNow()) {
            CallThis(S3RE_CALL(kAddColumn, CListView_AddColumn), list, 2, 380, 0, 0);
        } else {
            CallThis(S3RE_CALL(kAddColumnWithTextId, CListView_AddColumnWithTextId), list, 0x900f7, 2, 380, 0,
                     self + kFunctorChat);
        }
        if (!inLobbyNow()) {
            CallThis(S3RE_CALL(kAddColumn, CListView_AddColumn), list, 3, 24, 0, self + kFunctorReady);
            CallThis(S3RE_CALL(kSetColumnTooltip, CListView_SetColumnTooltip), list, 6, 0x900fa);
            if (static_cast<std::uint8_t>(
                    CallThis(S3RE_CALL(kIsHost, GameSettings_IsHost), g_gameSettings.address())) != 0) {
                CallThis(S3RE_CALL(kAddColumn, CListView_AddColumn), list, 3, 24, 0, self + kFunctorRemove);
                CallThis(S3RE_CALL(kSetColumnTooltip, CListView_SetColumnTooltip), list, 7, 0x900fb);
                if (static_cast<std::uint8_t>(
                        CallThis(S3RE_CALL(kIsSavegame, GameSettings_IsSavegame), g_gameSettings.address())) == 0) {
                    CallThis(S3RE_CALL(kAddColumn, CListView_AddColumn), list, 3, 24, 0, self + kFunctorClose);
                    CallThis(S3RE_CALL(kSetColumnTooltip, CListView_SetColumnTooltip), list, 8, 0x900fc);
                }
            }
        }

        // 0x48c27f: the buttons' functors and tooltips.
        for (const std::size_t button : kImageButtons) {
            Field(self, button + kButtonClick) = static_cast<std::uint32_t>(self + kFunctorRace);
        }
        for (int i = 0; i < 5; ++i) {
            CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kImageButtons[i],
                     kImageTooltips[i]);
        }
        Field(self, kCancelButton + kButtonClick) = static_cast<std::uint32_t>(self + kFunctorCancel);
        Field(self, kStartButton + kButtonClick) = static_cast<std::uint32_t>(self + kFunctorStart);
        Field(self, kWarpButton + kButtonClick) = static_cast<std::uint32_t>(self + kFunctorWarp);
        for (const std::size_t button : {kImageButtons[0], kImageButtons[1], kImageButtons[2], kImageButtons[3],
                                         kImageButtons[4], kCancelButton, kStartButton, kWarpButton}) {
            Field(self, button + kButtonHoverOn) = static_cast<std::uint32_t>(self + kFunctorHoverOn);
            Field(self, button + kButtonHoverOff) = static_cast<std::uint32_t>(self + kFunctorHoverOff);
        }
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kWarpButton, 0x90101);

        // 0x48c383: the group's children.
        const std::uintptr_t group = self + kGroupPart;
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kPlayerList));
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kCancelButton));
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, self + kTextA);
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, self + kTextB);
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, self + kCaption);
        for (int i = 0; i < 4; ++i) {
            CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kImageButtons[i]));
        }
        const std::uintptr_t amazons = ElementOf(self, kImageButtons[4]);
        const std::uint32_t show =
            CallThis(S3RE_CALL(kRandomRaceAmazons, GameSettings_RandomRaceAmazons), g_gameSettings.address()) & 0xff;
        CallThis(S3RE_CALL(kGroupShowChild, CScreenGroup_ShowChild), group, show, amazons);
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, self + kCaption2);
        if (static_cast<std::uint8_t>(CallThis(S3RE_CALL(kIsHost, GameSettings_IsHost), g_gameSettings.address())) !=
                0 &&
            Byte(Field(self, kSharedData), kSharedLobbyFlag) == 0) {
            CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kStartButton));
        }
        Field(self, kListIdleFunctor) = static_cast<std::uint32_t>(self + kFunctorIdle);
        CallThis(S3RE_CALL(kUpdatePlayerList, CGameLaunchDialog_UpdatePlayerList), self);
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(self, frame, state, builtBase);
        }
    }
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene, every callee a recording stub (the static texts' strings passed by
// contents; IsHost, IsSavegame, RandomRaceAmazons and GetLineHeight random);
// one case in four makes the n-th stub throw.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kShared = 0x3800;
constexpr std::size_t kVbTables = 0x3e00;

std::uint32_t __fastcall DialogStub(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     background, mostDerived};
    return dt::LogCall(kDialogConstruct, self, values, 6);
}

void Compare(test::Context& ctx, GameLaunchConstructFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kDialogDestroy, 0>()
        .This<kGuiImage, 2>()
        .This<kScaleBy4, 5>()
        .This<kLineHeight, 1>()
        .This<kListViewConstruct, 4>()
        .This<kListViewDestroy, 0>()
        .This<kImageButtonConstruct, 7>()
        .This<kImageButtonDestroy, 0>()
        .This<kTextButtonConstruct, 5>()
        .This<kTextButtonDestroy, 0>()
        .This<kStaticTextId, 3>()
        .This<kStaticText, 3>()
        .This<kStaticTextDestroy, 0>()
        .This<kAddColumn, 4>()
        .This<kAddColumnWithTextId, 5>()
        .This<kSetColumnTooltip, 2>()
        .This<kIsHost, 0>()
        .This<kIsSavegame, 0>()
        .This<kRandomRaceAmazons, 0>()
        .This<kSetTooltipTextId, 1>()
        .This<kGroupAddChild, 1>()
        .This<kGroupShowChild, 2>()
        .This<kUpdatePlayerList, 0>()
        .Custom(kDialogConstruct, reinterpret_cast<const void*>(&DialogStub));
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kStaticText), 2u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t*, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kLineHeight) {
            *eax = rng.Below(32);
        } else if (id == kIsHost || id == kIsSavegame || id == kRandomRaceAmazons) {
            *eax = (rng.Next32() & 0xffffff00u) | (rng.Chance(1, 2) ? 0u : 1u + rng.Below(255));
        }
        return true;
    };
    scene::ThisSlot(0x18, 1);

    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        if (fill.Chance(1, 2)) {
            scene::Put32(kThis + kElementVbPtr, vbtables::kCGameLaunchDialog);
        } else {
            dt::SceneVbPtr(kThis + kElementVbPtr, kVbTables, static_cast<std::int32_t>(kElement - kElementVbPtr));
        }
        scene::Put32(kThis + kElement, scene::ThisVtableAddress());
        dt::SceneVbPtr(kThis + kPlayerList + 4, kVbTables + 0x10, 0x40);
        std::size_t table = kVbTables + 0x20;
        for (const std::size_t control : {kImageButtons[0], kImageButtons[1], kImageButtons[2], kImageButtons[3],
                                          kImageButtons[4], kCancelButton, kStartButton}) {
            dt::SceneVbPtr(kThis + control + 4, table, 0x4c);
            table += 0x10;
        }
        if (fill.Chance(1, 2)) {
            scene::Current().scene[kShared + kSharedLobbyFlag] = 0;
        }
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t graphics = fill.Next32();
        const std::uint32_t draw = fill.Next32();
        const std::uint32_t shared = scene::SceneAt(kShared);
        const std::uint32_t lobby = (fill.Next32() & 0xffffff00u) | (fill.Chance(1, 2) ? 0u : 1u + fill.Below(255));
        const std::uint32_t most = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(70)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = dt::RunCase(initial, options, throwAt, [&] {
            return static_cast<std::uint32_t>(
                Original_CGameLaunchDialog_Construct(self, nullptr, graphics, draw, shared, lobby, most));
        });
        const scene::Result b = dt::RunCase(initial, options, throwAt, [&] {
            return static_cast<std::uint32_t>(ours(self, nullptr, graphics, draw, shared, lobby, most));
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CGameLaunchDialog", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
}

// Wrong: the hover-off functor of the start button missing.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                         std::uint32_t drawThread, std::uint32_t sharedData, std::uint32_t inLobby,
                                         std::uint32_t mostDerived) {
    const std::uintptr_t result =
        CGameLaunchDialog_Construct(self, edx, graphicsData, drawThread, sharedData, inLobby, mostDerived);
    Field(self, kStartButton + kButtonHoverOff) = 0;
    return result;
}

}  // namespace

S3RE_TEST(GameLaunchDialogConstruct_MatchOriginal) {
    Compare(ctx, &CGameLaunchDialog_Construct, 600);
}

S3RE_TEST(GameLaunchDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
