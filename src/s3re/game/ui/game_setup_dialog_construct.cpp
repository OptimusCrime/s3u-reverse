// Menus::priv::CGameSetupDialog::CGameSetupDialog (0x00484410;
// Dirk\netdialogs.cpp, c3). thiscall (graphicsData, drawThread, sharedData,
// computerCheck, mostDerived) ret 0x14. EAX = this.
//
//   most derived: vbptrs +4 = 0x65810c, +0x3c = 0x658104, the virtual base
//     CScreenElement() 0x415610 at +0x32e4 (EH state 0 with the base flag);
//   CDialog({0, 0, 800, 600}, background, 0) 0x427850, the background
//     GuiImagePointer 0x5fac70 (0x2000d); +0xc0 = drawThread, +0xc4 =
//     sharedData, +0xc8 = graphicsData (state 1);
//   41 members (each ScaleBy4 0x44c450; the states after them in kUnwindMap):
//     static texts (text id) 0x41c680 with font 0x24, the static texts
//     (string) 0x41c3e0 +0x2ec (g_randomMapFolder) and +0x374 ("Karte",
//     built as string(string(chars)) and erased inlined), the edit line
//     0x418820 +0x154 (an empty string by value), the image button 0x41abe0
//     +0x228, dropdowns 0x421c90 +0x400, +0xad0, +0x14c8, +0x1b58, text
//     buttons 0x41b640 +0x115c..+0x13ac, +0x2fc4, +0x3058, up-downs 0x422830
//     +0x2270, +0x24f8, +0x2780, the team list 0x423540 +0x2a08;
//   eight functors {vtable, this, member, 0, 0} +0x30f0..+0x3198;
//   the fields +0x31b0..+0x31e4, the int vectors +0x31e8 / +0x3204
//     (0x437730(10), grow 5), the strings +0x3220 and +0x3230 (empty),
//     +0x3240 (GameConfig::String14 0x412120), byte +0x3250, the skip list
//     dict +0x3254 (WCSkipNonTempBase 0x60b9f0(3, 8, 0), string_default
//     0x407880 at +0x32d0);
//   the dialog's vtables (+0 0x6580b0, +0x38 0x6580a4, element 0x658020),
//     vtordisp displacement - 0x32e0; a local WCValOrderedVector<String>
//     (0x428c10(10), grow 5);
//   +0x31bc = 1 unless (computerCheck == 0 and online); the game name gets
//     "' game" or "'s game" (its last character through operator[]
//     0x4142d0, which freezes the buffer); new(0x134) CMapFile(0) 0x4a5a70
//     -> +0x31b0 (ThrowOutOfMemory 0x610960 "lpMapFile", line 2708, when
//     null); the edit's element slot 6 (1);
//   the dropdown items (TextAddress 0x5faaa0 -> string(string(string))) ->
//     insertAt 0x4148a0, SetItems 0x4221d0), the functor fields, tooltips
//     0x418330, the up-downs' value 0x422b90, the list's columns
//     0x423ab0 / 0x423d30 / 0x423fe0, SetMaxLength 0x418e50, the fonts
//     0x41ca60 / 0x41ca50;
//   AddChild 0x416f10 / ShowChild 0x417090 on the group (+0x38), the
//     online-only buttons under the menu lock (GetLock 0x4672d0, CLock
//     0x60da00), the own lobby player (GetOwnPlayer 0x5dd3b0, id 0x451100);
//   ApplyTeamSetup 0x48a150, UpdateControls 0x488dc0; the local vector
//     destroyed inlined (each element erase 0x407b10 then _Tidy(true), the
//     block freed).
// The local strings' allocator bytes are the never-written stack byte
// esp+0x13 in the original (it is only written at 0x486655, after the
// last string is built); ours uses 0 (uninitialized stack rule,
// docs/reimplementation_notes.md). They are copied into the strings +0x3220,
// +0x3230, +0x3240, +0x32d0 and the dropdown items; the allocator is an
// empty object, nothing reads them. The tests zero the stack first, so the
// original reads 0 there too and every byte is compared.
// The original tests the constants "Karte" and "" for null before building
// strings from them (never taken); ours leaves it out.
// Unwinding (funcinfo 0x6789e0, 114 states): kUnwindMap mirrors the
// original's table in a __finally. Known differences: the inlined erase /
// _Split / _Eos / _Tidy sequences of the original are calls of our
// msvc6 helpers with the same effect; state 4 (the edit's by-value string,
// never stored by the original either) is not entered.

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/screen_element_layout.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/stack_fill.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
struct SkipNonTempBase;
// watcom/bare_vectors.cpp
VectorBase* __fastcall BareVectorConstructor_428c10(VectorBase* self, void*, std::uint32_t capacity);
// watcom/skiplist_base.cpp
SkipNonTempBase* __fastcall WCSkipNonTempBase_Construct(SkipNonTempBase* self, void*, std::uint32_t probability,
                                                        std::uint32_t levels, std::uint32_t allocatorArg);
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVector_InsertAt(PtrVector* self, void*, std::int32_t index, const msvc6::String* value);
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void*, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/string.cpp
String* __fastcall String_Default(String* self, void*, const std::uint8_t* allocator);
String* __fastcall String_FromChars(String* self, void*, const char* s, std::uint32_t n);
}  // namespace s3re::msvc6

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_members.cpp
std::uint32_t __fastcall Folded_GetMember8(const void* self, void*);
}  // namespace s3re::game::ui

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// fileformats/map_file_io.cpp
game::fileformats::CMapFile* __fastcall CMapFile_Construct(game::fileformats::CMapFile* self, void*,
                                                           std::uint32_t rethrow);
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(gfx::CGraphicsData* self, void*, std::uint32_t out, std::uint32_t id);
std::uint32_t __fastcall WCIntVector_ConstructBare(void* self, void*, std::uint32_t capacity);
std::uint32_t __stdcall Lobby_ScaleBy4_44c450(std::uint32_t* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// framework/game_config.cpp
std::uint32_t __fastcall GameConfig_HasAmazons(const GameConfig* self, void*);
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_String14(const GameConfig* self, void*);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// net/lobby_client.cpp
std::uint32_t __fastcall LobbyClient_CLobbyClient_GetOwnPlayer(lobby::LobbyClient* self, void*, std::uint32_t result);
// net/lobby_player_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Destroy(void* self, void*);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// ui/controls.cpp
std::uintptr_t __fastcall CImageButton_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t toggle,
                                                 std::uint32_t file, std::uint32_t normal, std::uint32_t pressed,
                                                 std::uint32_t hover, std::uint32_t mostDerived);
std::uintptr_t __fastcall CStaticText_ConstructTextId(std::uintptr_t self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t font);
std::uintptr_t __fastcall CTextButton_ConstructTextId(std::uintptr_t self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t toggle, std::uint32_t file,
                                                      std::uint32_t mostDerived);
// ui/game_setup_apply_teams.cpp
std::uint32_t __fastcall CGameSetupDialog_ApplyTeamSetup(std::uintptr_t self, void*);
// ui/game_setup_update_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_UpdateControls(std::uintptr_t self, void*);
// ui/screen_element.cpp
void* __fastcall CScreenElement_Construct(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
std::uintptr_t __fastcall CListView_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t flags,
                                              std::uint32_t lineHeight, std::uint32_t mostDerived);
std::uintptr_t __fastcall CUpDown_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t minimum,
                                            std::uint32_t maximum, std::uint32_t mostDerived);
// ui/ui_control_members.cpp
std::uint32_t __fastcall CControl_SetTooltipTextId(ui::CControl* self, void*, std::uint32_t textId);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CStaticText_SetFormat(ui::CStaticText* self, void*, std::uint32_t format);
// ui/ui_edit_setters.cpp
void __fastcall CEditControl_SetMaxLength(std::uintptr_t self, void*, std::uint32_t n);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenGroup_AddChild(ui::CScreenGroup* self, void*, std::uint32_t child);
// ui/ui_group_members.cpp
std::uint32_t __fastcall CScreenGroup_ShowChild(ui::CScreenGroup* self, void*, std::uint32_t show, std::uint32_t child);
// ui/ui_list_items.cpp
std::uint32_t __fastcall CDropdown_SetItems(std::uintptr_t self, void*, std::uintptr_t items);
// ui/ui_list_view_cells.cpp
void __fastcall CListView_SetColumnTooltip(std::uintptr_t self, void*, std::uint32_t column, std::uint32_t textId);
// ui/ui_list_view_columns.cpp
void __fastcall CListView_AddColumn(std::uintptr_t self, void*, std::uint32_t type, std::uint32_t width,
                                    std::uint32_t a, std::uint32_t listener);
void __fastcall CListView_AddColumnWithTextId(std::uintptr_t self, void*, std::uint32_t textId, std::uint32_t type,
                                              std::uint32_t width, std::uint32_t a, std::uint32_t listener);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetFontType(ui::CStaticText* self, void*, std::uint32_t fontType);
void* __fastcall CStaticText_Construct(void* self, void*, const RECT* rect, const msvc6::String* text,
                                       std::uint32_t font);
// ui/ui_text_control_constructors.cpp
std::uintptr_t __fastcall CDropdown_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t mostDerived);
std::uintptr_t __fastcall CEditControl_Construct(std::uintptr_t self, void*, RECT rect, msvc6::String text,
                                                 std::uint32_t mostDerived);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kElementConstruct = 0x00415610;      // CScreenElement::CScreenElement()
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);        // CScreenElement::~CScreenElement
constexpr std::uintptr_t kDialogConstruct = 0x00427850;       // CDialog::CDialog
S3RE_CODE_CONSTANT std::uintptr_t kDialogDestroy = S3RE_CODE(0x0042a0a0, CDialog_Destroy);         // CDialog::~CDialog
constexpr std::uintptr_t kGuiImage = 0x005fac70;              // CGraphicsData::GuiImagePointer
constexpr std::uintptr_t kTextAddress = 0x005faaa0;           // CGraphicsData::TextAddress(id, -1)
constexpr std::uintptr_t kScaleBy4 = 0x0044c450;              // Lobby_ScaleBy4
constexpr std::uintptr_t kStaticTextId = 0x0041c680;          // CStaticText::CStaticText (text id)
constexpr std::uintptr_t kStaticText = 0x0041c3e0;            // CStaticText::CStaticText (string)
S3RE_CODE_CONSTANT std::uintptr_t kStaticTextDestroy = S3RE_CODE(0x0041c580, CStaticText_Destroy);     // CStaticText::~CStaticText
constexpr std::uintptr_t kStringFromChars = 0x00401a10;       // std::string(const char*, n)
constexpr std::uintptr_t kEditConstruct = 0x00418820;         // CEditControl::CEditControl(rect, string, 1)
S3RE_CODE_CONSTANT std::uintptr_t kEditDestroy = S3RE_CODE(0x00421f30, CompleteDestructor_421f30);           // CEditControl::vbase_destructor
constexpr std::uintptr_t kImageButtonConstruct = 0x0041abe0;  // CImageButton::CImageButton
S3RE_CODE_CONSTANT std::uintptr_t kImageButtonDestroy = S3RE_CODE(0x0041e270, CompleteDestructor_41e270);    // CImageButton's destructor
constexpr std::uintptr_t kDropdownConstruct = 0x00421c90;     // CDropdown::CDropdown(rect, 1)
S3RE_CODE_CONSTANT std::uintptr_t kDropdownDestroy = S3RE_CODE(0x004816d0, CompleteDestructor_4816d0);       // CDropdown::vbase_destructor
constexpr std::uintptr_t kTextButtonConstruct = 0x0041b640;   // CTextButton::CTextButton (text id)
S3RE_CODE_CONSTANT std::uintptr_t kTextButtonDestroy = S3RE_CODE(0x00439520, CompleteDestructor_439520);     // ~CTextButton
constexpr std::uintptr_t kUpDownConstruct = 0x00422830;       // CUpDown::CUpDown(rect, a, 20, 1)
S3RE_CODE_CONSTANT std::uintptr_t kUpDownDestroy = S3RE_CODE(0x00486930, CompleteDestructor_486930);         // CUpDown::vbase_destructor
constexpr std::uintptr_t kListViewConstruct = 0x00423540;     // CListView::CListView
S3RE_CODE_CONSTANT std::uintptr_t kListViewDestroy = S3RE_CODE(0x00441700, CompleteDestructor_441700);       // CListView's destructor
constexpr std::uintptr_t kIntVectorConstruct = 0x00437730;    // WCBareVectorBase<int>(capacity)
S3RE_CODE_CONSTANT std::uintptr_t kIntVectorDestroy = S3RE_CODE(0x00437570, VectorDestructor_437570);      // ~WCValOrderedVector<int>
constexpr std::uintptr_t kStringVectorConstruct = 0x00428c10;  // WCBareVectorBase<String>(capacity)
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorDestroy = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);    // ~WCValOrderedVector<String>
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorBareDestroy = S3RE_CODE(0x00423a10, WCSkipNonTempBase_Destroy);  // the bare base's destructor (state 112)
constexpr std::uintptr_t kStringVectorInsertAt = 0x004148a0;   // WCValOrderedVector<String>::insertAt
constexpr std::uintptr_t kStringVectorResize = 0x0040a580;     // WCValVector<String>::resize
constexpr std::uintptr_t kNoOp = 0x0059f200;                   // NoOp (on the vector being destroyed)
constexpr std::uintptr_t kSkipListConstruct = 0x0060b9f0;      // WCSkipNonTempBase::WCSkipNonTempBase
S3RE_CODE_CONSTANT std::uintptr_t kSkipListDestroy = S3RE_CODE(0x00499150, SkipListDestructor_499150);        // ~WCValSkipListDict<int, String>
constexpr std::uintptr_t kStringDefault = 0x00407880;          // std::string(const allocator&)
constexpr std::uintptr_t kHasAmazons = 0x00413bd0;             // GameConfig::HasAmazons
constexpr std::uintptr_t kConfigString14 = 0x00412120;         // GameConfig::String14 (the player name)
constexpr std::uintptr_t kMapFileConstruct = 0x004a5a70;       // Dirk::CMapFile::CMapFile(0)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;       // Win32::ThrowOutOfMemory
constexpr std::uintptr_t kSetItems = 0x004221d0;               // CDropdown::SetItems
constexpr std::uintptr_t kSetTooltipTextId = 0x00418330;       // CControl::SetTooltipTextId
S3RE_CODE_CONSTANT std::uintptr_t kUpDownSetValue = S3RE_CODE(0x00422b90, CUpDown_SetValue);         // CUpDown::SetValue
constexpr std::uintptr_t kAddColumn = 0x00423ab0;              // CListView::AddColumn
constexpr std::uintptr_t kAddColumnWithTextId = 0x00423d30;    // CListView::AddColumnWithTextId
constexpr std::uintptr_t kSetColumnTooltip = 0x00423fe0;       // CListView::SetColumnTooltip
constexpr std::uintptr_t kSetMaxLength = 0x00418e50;           // CEditControl::SetMaxLength
constexpr std::uintptr_t kSetFontType = 0x0041ca60;            // CStaticText::SetFontType
constexpr std::uintptr_t kSetFormat = 0x0041ca50;              // CStaticText::SetFormat
constexpr std::uintptr_t kGroupAddChild = 0x00416f10;          // CScreenGroup::AddChild
constexpr std::uintptr_t kGroupShowChild = 0x00417090;         // CScreenGroup::ShowChild
constexpr std::uintptr_t kGetLock = 0x004672d0;                // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;          // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);            // Win32::CLock::~CLock
constexpr std::uintptr_t kGetOwnPlayer = 0x005dd3b0;           // LobbyClient::CLobbyClient::GetOwnPlayer
constexpr std::uintptr_t kPlayerId = 0x00451100;               // Folded_GetMember8
S3RE_CODE_CONSTANT std::uintptr_t kPlayerDestroy = S3RE_CODE(0x005da200, LobbyClient_CPlayer_Destroy);          // LobbyClient::CPlayer::~CPlayer
constexpr std::uintptr_t kApplyTeamSetup = 0x0048a150;         // CGameSetupDialog::ApplyTeamSetup
constexpr std::uintptr_t kUpdateControls = 0x00488dc0;         // CGameSetupDialog::UpdateControls
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);          // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);         // std::string::_Tidy(true)

// The functors' members.
S3RE_CODE_CONSTANT std::uint32_t kOnTeamSetupSelected = S3RE_CODE(0x00486ea0, CGameSetupDialog_OnTeamSetupSelected);
S3RE_CODE_CONSTANT std::uint32_t kOnChooseMap = S3RE_CODE(0x004878b0, CGameSetupDialog_OnChooseMap);
S3RE_CODE_CONSTANT std::uint32_t kOnTeamCountChanged = S3RE_CODE(0x00487030, CGameSetupDialog_OnTeamCountChanged);
S3RE_CODE_CONSTANT std::uint32_t kOnTeamListChanged = S3RE_CODE(0x004882b0, GameSetupDialog_OnTeamListChanged);
S3RE_CODE_CONSTANT std::uint32_t kOnOk = S3RE_CODE(0x00488300, CGameSetupDialog_OnOk);
S3RE_CODE_CONSTANT std::uint32_t kOnCancel = S3RE_CODE(0x004882e0, CGameSetupDialog_OnCancel);
S3RE_CODE_CONSTANT std::uint32_t kOnPlayersPerTeamChanged = S3RE_CODE(0x00487d50, CGameSetupDialog_OnPlayersPerTeamChanged);
S3RE_CODE_CONSTANT std::uint32_t kOnLadderButton = S3RE_CODE(0x004871f0, CGameSetupDialog_OnLadderButton);

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kGroupPart = 0x38;
constexpr std::size_t kGroupVbPtr = 0x3c;
constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kDialogEnd = 0xc4;  // ~CDialog's `this`
constexpr std::size_t kSharedData = 0xc4;
constexpr std::size_t kGraphicsData = 0xc8;
constexpr std::size_t kTitle = 0xcc;            // CStaticText 0x900ed
constexpr std::size_t kNameLabel = 0x110;       // CStaticText 0x90034
constexpr std::size_t kNameEdit = 0x154;        // CEditControl
constexpr std::size_t kMapLabel = 0x1e4;        // CStaticText 0x900e0
constexpr std::size_t kChooseMapButton = 0x228;  // CImageButton
constexpr std::size_t kFolderLabel = 0x2a8;     // CStaticText 0x90036
constexpr std::size_t kMapNameText = 0x2ec;     // CStaticText (string)
constexpr std::size_t kNameLabel2 = 0x330;      // CStaticText 0x90037
constexpr std::size_t kMapText = 0x374;         // CStaticText (string) "Karte"
constexpr std::size_t kGoodsLabel = 0x3b8;      // CStaticText 0x90039
constexpr std::size_t kGoodsDropdown = 0x400;   // CDropdown
constexpr std::size_t kTimeoutLabel = 0xa8c;    // CStaticText 0x9012f
constexpr std::size_t kTimeoutDropdown = 0xad0;  // CDropdown
constexpr std::size_t kFixedSetupButton = 0x115c;
constexpr std::size_t kTeamsButton = 0x11f0;
constexpr std::size_t kEvenTeamsButton = 0x1284;
constexpr std::size_t kAmazonsButton = 0x1318;
constexpr std::size_t kLadderButton = 0x13ac;
constexpr std::size_t kTeamsLabel = 0x1440;     // CStaticText 0x900e1
constexpr std::size_t kSetupLabel = 0x1484;     // CStaticText 0x9003a
constexpr std::size_t kTeamSetup = 0x14c8;      // CDropdown
constexpr std::size_t kTeamVariant = 0x1b58;    // CDropdown
constexpr std::size_t kPlayersLabel = 0x21e4;   // CStaticText 0x900e2
constexpr std::size_t kTeamCountLabel = 0x2228;  // CStaticText 0x9003b
constexpr std::size_t kTeamCountUpDown = 0x2270;
constexpr std::size_t kPerTeamLabel = 0x24b4;   // CStaticText 0x9003c
constexpr std::size_t kPlayersPerTeam = 0x24f8;  // CUpDown
constexpr std::size_t kSecondLabel = 0x273c;    // CStaticText 0x9003d
constexpr std::size_t kSecondUpDown = 0x2780;   // CUpDown
constexpr std::size_t kTeamListLabel = 0x29c4;  // CStaticText 0x900e3
constexpr std::size_t kTeamList = 0x2a08;       // CListView
constexpr std::size_t kCancelButton = 0x2fc4;   // CTextButton 0x9003f (OnCancel)
constexpr std::size_t kOkButton = 0x3058;       // CTextButton 0x9003e (OnOk)
constexpr std::size_t kFunctorTeamSetup = 0x30f0;
constexpr std::size_t kFunctorChooseMap = 0x3108;
constexpr std::size_t kFunctorTeamCount = 0x3120;
constexpr std::size_t kFunctorTeamList = 0x3138;
constexpr std::size_t kFunctorOk = 0x3150;
constexpr std::size_t kFunctorCancel = 0x3168;
constexpr std::size_t kFunctorPerTeam = 0x3180;
constexpr std::size_t kFunctorLadder = 0x3198;
constexpr std::size_t kMapFile = 0x31b0;          // Dirk::CMapFile*
constexpr std::size_t kLocked = 0x31b4;           // byte
constexpr std::size_t kFlagB5 = 0x31b5;           // byte
constexpr std::size_t kFlagB6 = 0x31b6;           // byte: computerCheck
constexpr std::size_t kComputerCheck = 0x31b7;    // byte
constexpr std::size_t kTeamSetupValue = 0x31b8;
constexpr std::size_t kTeamVariantValue = 0x31bc;
constexpr std::size_t kLadder = 0x31c4;           // byte
constexpr std::size_t kLadderTwoMinimum = 0x31c5;  // byte
constexpr std::size_t kTeamCount = 0x31c8;
constexpr std::size_t kShownTeamCount = 0x31cc;
constexpr std::size_t kPlayersPerTeamValue = 0x31d0;
constexpr std::size_t kSecondValue = 0x31d4;
constexpr std::size_t kGoodsValue = 0x31d8;
constexpr std::size_t kTimeoutValue = 0x31dc;
constexpr std::size_t kHasAmazonsFlag = 0x31e0;   // byte
constexpr std::size_t kMapNeedsS3 = 0x31e1;       // byte
constexpr std::size_t kEconomicWar = 0x31e2;      // byte
constexpr std::size_t kLadderMinutes = 0x31e4;
constexpr std::size_t kHumansPerTeam = 0x31e8;     // WCValOrderedVector<int>
constexpr std::size_t kComputersPerTeam = 0x3204;  // WCValOrderedVector<int>
constexpr std::size_t kMapFolder = 0x3220;         // string
constexpr std::size_t kMapName = 0x3230;           // string
constexpr std::size_t kGameName = 0x3240;          // string
constexpr std::size_t kUpdating = 0x3250;          // byte
constexpr std::size_t kTeamSetups = 0x3254;        // WCValSkipListDict<int, String>
constexpr std::size_t kTeamSetupsString = 0x32d0;  // its string
constexpr std::size_t kElement = 0x32e4;
constexpr std::int32_t kVtorDispBase = 0x32e0;
constexpr std::size_t kSharedOnline = 0x15c;      // CMenuSharedData::online
constexpr std::size_t kSharedLobbyClient = 0x160;  // CMenuSharedData's lobby client
// A control's fields.
constexpr std::size_t kButtonClick = 0x38;
constexpr std::size_t kDropdownChange = 0xb4;   // +0x157c - +0x14c8
constexpr std::size_t kUpDownChange = 0xb4;     // +0x2324 - +0x2270
constexpr std::size_t kListViewChange = 0xc0;   // +0x2ac8 - +0x2a08
// The vectors' fields.
constexpr std::size_t kVectorLength = 0x14;
constexpr std::size_t kVectorGrow = 0x18;
constexpr std::size_t kVectorBlock = 0x08;
constexpr std::size_t kVectorFilled = 0x10;

constexpr std::uint32_t kBackgroundImage = 0x2000d;
constexpr std::uint32_t kChooseMapPicture = 0x20015;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kFont = 0x24;
constexpr std::uint32_t kTitleFont = 7;
constexpr std::uint32_t kTitleFormat = 0x25;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1
constexpr std::uint32_t kSlotShow = 6;
constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrowBy = 5;
constexpr std::uint32_t kMapFileBytes = 0x134;
constexpr std::uint32_t kMapFileLine = 2708;
constexpr std::uint32_t kNameMaxLength = 32;
constexpr std::uint32_t kDefaultTimeout = 2;
constexpr std::uint32_t kDefaultLadderMinutes = 60;
constexpr std::uint32_t kInitialTeamCount = 2;
constexpr std::uint32_t kUpDownMax = 20;
constexpr std::size_t kLobbyPlayerBytes = 0x54;  // LobbyClient::CPlayer
constexpr LONG kScreenWidth = 800;
constexpr LONG kScreenHeight = 600;

// The original's locals that the unwinding touches.
struct Frame {
    std::uint32_t slot14 = 0;  // esp+0x14: a string's address, the new block or the CLock
    String s18{};              // esp+0x18
    String s28{};              // esp+0x28
    String s38{};              // esp+0x38
    alignas(4) std::uint8_t list[0x1c] = {};  // esp+0x48: WCValOrderedVector<String>
    String* element = nullptr;                // esp+0x78: the element being destroyed
    alignas(4) std::uint8_t player[kLobbyPlayerBytes] = {};  // esp+0x80: LobbyClient::CPlayer
};

enum class At : std::uint8_t { kNone, kSelf, kS18, kS28, kS38, kList, kSlotString, kSlot, kDeleteSlot, kPlayer, kElement };
struct FrameUnwind {
    int toState;
    At at;
    std::uintptr_t destroy;
    std::size_t offset;
};

// funcinfo 0x6789e0's unwind map (0x678a00), states 0..59 and 110..113;
// the item states 60..109 follow a five-state pattern (ItemUnwind).
S3RE_CODE_CONSTANT FrameUnwind kUnwindMap[] = {
    {-1, At::kSelf, kElementDestroy, kElement},                // 0 (with the base flag)
    {0, At::kSelf, kDialogDestroy, kDialogEnd},                // 1
    {1, At::kSelf, kStaticTextDestroy, kTitle},                // 2
    {2, At::kSelf, kStaticTextDestroy, kNameLabel},            // 3
    {3, At::kSlotString, kStringDestroy, 0},                   // 4
    {3, At::kSelf, kEditDestroy, kNameEdit},                   // 5
    {5, At::kSelf, kStaticTextDestroy, kMapLabel},             // 6
    {6, At::kSelf, kImageButtonDestroy, kChooseMapButton},     // 7
    {7, At::kSelf, kStaticTextDestroy, kFolderLabel},          // 8
    {8, At::kSelf, kStaticTextDestroy, kMapNameText},          // 9
    {9, At::kSelf, kStaticTextDestroy, kNameLabel2},           // 10
    {10, At::kS18, kStringTidyFree, 0},                        // 11
    {11, At::kS28, kStringTidyFree, 0},                        // 12
    {12, At::kS38, kStringTidyFree, 0},                        // 13
    {10, At::kS18, kStringDestroy, 0},                         // 14
    {14, At::kSelf, kStaticTextDestroy, kMapText},             // 15
    {10, At::kSelf, kStaticTextDestroy, kMapText},             // 16
    {16, At::kS18, kStringTidyFree, 0},                        // 17
    {16, At::kSelf, kStaticTextDestroy, kGoodsLabel},          // 18
    {18, At::kSelf, kDropdownDestroy, kGoodsDropdown},         // 19
    {19, At::kSelf, kStaticTextDestroy, kTimeoutLabel},        // 20
    {20, At::kSelf, kDropdownDestroy, kTimeoutDropdown},       // 21
    {21, At::kSelf, kTextButtonDestroy, kFixedSetupButton},    // 22
    {22, At::kSelf, kTextButtonDestroy, kTeamsButton},         // 23
    {23, At::kSelf, kTextButtonDestroy, kEvenTeamsButton},     // 24
    {24, At::kSelf, kTextButtonDestroy, kAmazonsButton},       // 25
    {25, At::kSelf, kTextButtonDestroy, kLadderButton},        // 26
    {26, At::kSelf, kStaticTextDestroy, kTeamsLabel},          // 27
    {27, At::kSelf, kStaticTextDestroy, kSetupLabel},          // 28
    {28, At::kSelf, kDropdownDestroy, kTeamSetup},             // 29
    {29, At::kSelf, kDropdownDestroy, kTeamVariant},           // 30
    {30, At::kSelf, kStaticTextDestroy, kPlayersLabel},        // 31
    {31, At::kSelf, kStaticTextDestroy, kTeamCountLabel},      // 32
    {32, At::kSelf, kUpDownDestroy, kTeamCountUpDown},         // 33
    {33, At::kSelf, kStaticTextDestroy, kPerTeamLabel},        // 34
    {34, At::kSelf, kUpDownDestroy, kPlayersPerTeam},          // 35
    {35, At::kSelf, kStaticTextDestroy, kSecondLabel},         // 36
    {36, At::kSelf, kUpDownDestroy, kSecondUpDown},            // 37
    {37, At::kSelf, kStaticTextDestroy, kTeamListLabel},       // 38
    {38, At::kSelf, kListViewDestroy, kTeamList},              // 39
    {39, At::kSelf, kTextButtonDestroy, kCancelButton},        // 40
    {40, At::kSelf, kTextButtonDestroy, kOkButton},            // 41
    {41, At::kSelf, kIntVectorDestroy, kHumansPerTeam},        // 42
    {42, At::kSelf, kIntVectorDestroy, kComputersPerTeam},     // 43
    {43, At::kSlotString, kStringTidyFree, 0},                 // 44
    {44, At::kS38, kStringTidyFree, 0},                        // 45
    {45, At::kS28, kStringTidyFree, 0},                        // 46
    {43, At::kSelf, kStringDestroy, kMapFolder},               // 47
    {47, At::kSlotString, kStringTidyFree, 0},                 // 48
    {48, At::kS38, kStringTidyFree, 0},                        // 49
    {49, At::kS28, kStringTidyFree, 0},                        // 50
    {47, At::kSelf, kStringDestroy, kMapName},                 // 51
    {51, At::kSelf, kStringDestroy, kGameName},                // 52
    {52, At::kSelf, kSkipListDestroy, kTeamSetups},            // 53
    {53, At::kList, kStringVectorDestroy, 0},                  // 54
    {54, At::kS18, kStringDestroy, 0},                         // 55
    {54, At::kS18, kStringTidyFree, 0},                        // 56
    {54, At::kS18, kStringDestroy, 0},                         // 57
    {54, At::kS18, kStringTidyFree, 0},                        // 58
    {54, At::kDeleteSlot, kOperatorDelete, 0},                 // 59
};
constexpr int kFirstItemState = 60;
constexpr int kItemStates = 5;
constexpr int kItemCount = 10;
constexpr int kListState = 54;
S3RE_CODE_CONSTANT FrameUnwind kItemUnwind[kItemStates] = {
    {kListState, At::kS18, kStringTidyFree, 0},  // first
    {0, At::kS38, kStringTidyFree, 0},           // first + 1 (to first)
    {1, At::kS28, kStringTidyFree, 0},           // first + 2 (to first + 1)
    {kListState, At::kS18, kStringDestroy, 0},   // first + 3
    {kListState, At::kS18, kStringTidyFree, 0},  // first + 4
};
S3RE_CODE_CONSTANT FrameUnwind kTailUnwind[] = {
    {kListState, At::kSlot, kLockDestroy, 0},      // 110
    {110, At::kPlayer, kPlayerDestroy, 0},          // 111
    {53, At::kList, kStringVectorBareDestroy, 0},  // 112
    {112, At::kElement, kStringTidyFree, 0},       // 113
};
constexpr int kLockState = 110;
constexpr int kPlayerState = 111;
constexpr int kListDestroyState = 112;
constexpr int kElementState = 113;

FrameUnwind EntryFor(int state) {
    if (state < kFirstItemState) {
        return kUnwindMap[state];
    }
    if (state < kLockState) {
        const int first = kFirstItemState + (state - kFirstItemState) / kItemStates * kItemStates;
        FrameUnwind entry = kItemUnwind[state - first];
        if (entry.toState != kListState) {
            entry.toState += first;
        }
        return entry;
    }
    return kTailUnwind[state - kLockState];
}

void UnwindFrame(std::uintptr_t self, Frame& frame, int state, bool builtBase) {
    while (state >= 0) {
        const FrameUnwind entry = EntryFor(state);
        switch (entry.at) {
        case At::kNone:
            break;
        case At::kSelf:
            if (state != 0 || builtBase) {
                CallThis(entry.destroy, self + entry.offset);
            }
            break;
        case At::kS18:
            CallThis(entry.destroy, &frame.s18);
            break;
        case At::kS28:
            CallThis(entry.destroy, &frame.s28);
            break;
        case At::kS38:
            CallThis(entry.destroy, &frame.s38);
            break;
        case At::kList:
            CallThis(entry.destroy, frame.list);
            break;
        case At::kSlotString:
            CallThis(entry.destroy, static_cast<std::uintptr_t>(frame.slot14));
            break;
        case At::kSlot:
            CallThis(entry.destroy, &frame.slot14);
            break;
        case At::kDeleteSlot:
            CallCdecl(entry.destroy, frame.slot14);
            break;
        case At::kPlayer:
            CallThis(entry.destroy, frame.player);
            break;
        case At::kElement:
            CallThis(entry.destroy, frame.element);
            break;
        }
        state = entry.toState;
    }
}

void StoreFunctor(std::uintptr_t self, std::size_t at, std::uint32_t vtable, std::uint32_t member) {
    Field(self, at) = vtable;
    Field(self, at + 4) = static_cast<std::uint32_t>(self);
    Field(self, at + 8) = member;
    Field(self, at + 12) = 0;
    Field(self, at + 16) = 0;
}

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

// The inlined `target = string(string(chars))` (0x48470a, 0x484f30,
// 0x484fdc): target's _Tidy, then `first`; the two temporaries `chars`
// (state first + 1 after it is built) and `copy` (first + 2 during the
// assignment), both _Tidy(true) after.
void BuildString(String* target, String* chars, String* copy, const char* text, volatile int& state,
                 std::uint8_t allocator, int first) {
    target->allocator = allocator;
    msvc6::String_Tidy(target, nullptr, 0);
    state = first;
    if (text != nullptr) {
        chars->allocator = allocator;
        msvc6::String_Tidy(chars, nullptr, 0);
        msvc6::String_AssignChars(chars, nullptr, text, msvc6::detail::Length(text));
        state = first + 1;
        copy->allocator = allocator;
        msvc6::String_Tidy(copy, nullptr, 0);
        msvc6::String_AssignSubstr(copy, nullptr, chars, 0, kAll);
        state = first + 2;
        msvc6::String_AssignSubstr(target, nullptr, copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(copy, nullptr, 1);
        msvc6::String_Tidy(chars, nullptr, 1);
    }
}

// One dropdown item (0x485353 and nine more): the text into S18 (through
// S38 and S28), appended to the local list, S18 erased and tidied.
void AddItem(std::uintptr_t self, Frame& frame, volatile int& state, std::uint8_t allocator, std::uint32_t textId,
             int item) {
    const int first = kFirstItemState + item * kItemStates;
    const auto text = reinterpret_cast<const char*>(static_cast<std::uintptr_t>(
        CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Field(self, kGraphicsData), textId, kAll)));
    frame.slot14 = Address(text);
    BuildString(&frame.s18, &frame.s38, &frame.s28, text, state, allocator, first);
    state = first + 3;
    CallThis(S3RE_CALL(kStringVectorInsertAt, watcom::StringVector_InsertAt), frame.list,
             Field(Address(frame.list), kVectorLength), &frame.s18);
    state = first + 4;
    msvc6::detail::Erase(&frame.s18, 0, msvc6::detail::Npos());
    state = kListState;
    msvc6::String_Tidy(&frame.s18, nullptr, 1);
}

// The local list emptied for the next dropdown (resize(0), length 0).
void ClearList(Frame& frame) {
    CallThis(S3RE_CALL(kStringVectorResize, watcom::StringVector_Resize), frame.list, 0);
    Field(Address(frame.list), kVectorLength) = 0;
}

// The game name gets "' game" after an 's', else "'s game" (0x485162).
void AppendGameSuffix(std::uintptr_t self, Frame& frame, volatile int& state) {
    String* const name = reinterpret_cast<String*>(self + kGameName);
    const char* last = msvc6::String_At(name, nullptr, name->len - 1);
    const bool endsInS = *last == 's';
    const char* suffix = endsInS ? texts::kGameNameSuffixS.c_str() : texts::kGameNameSuffix.c_str();
    const int built = endsInS ? 55 : 57;
    msvc6::String_ConcatChars(&frame.s18, name, suffix);
    state = built;
    msvc6::String_AssignSubstr(name, nullptr, &frame.s18, 0, msvc6::detail::Npos());
    state = built + 1;
    msvc6::detail::Erase(&frame.s18, 0, msvc6::detail::Npos());
    state = kListState;
    msvc6::String_Tidy(&frame.s18, nullptr, 1);
}

// The local vector's inlined destructor (0x486820): the bare vtable, each
// built element erased and tidied, the block freed.
void DestroyList(Frame& frame, volatile int& state) {
    const std::uintptr_t list = Address(frame.list);
    Field(list, 0) = vtables::kWCBareVectorBase_String;
    state = kListDestroyState;
    const std::uint32_t block = Field(list, kVectorBlock);
    if (block == 0) {
        return;
    }
    CallThis(S3RE_CALL(kNoOp, NoOp), list);
    const std::int32_t filled = Int(list, kVectorFilled);
    for (std::int32_t i = 0; i < filled; ++i) {
        String* element = reinterpret_cast<String*>(static_cast<std::uintptr_t>(Field(list, kVectorBlock)) +
                                                    static_cast<std::uint32_t>(i) * sizeof(String));
        frame.element = element;
        state = kElementState;
        msvc6::String_Erase(element, nullptr, 0, msvc6::detail::Npos());
        state = kListDestroyState;
        if (element->ptr != nullptr) {
            msvc6::detail::Release(element->ptr);
        }
        msvc6::detail::Clear(element);
    }
    CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), Field(list, kVectorBlock));
}

}  // namespace

std::uintptr_t __fastcall CGameSetupDialog_Construct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                                     std::uint32_t drawThread, std::uint32_t sharedData,
                                                     std::uint32_t computerCheck, std::uint32_t mostDerived);
using GameSetupConstructFn = decltype(&CGameSetupDialog_Construct);

S3RE_HOOK(0x00484410, CGameSetupDialog_Construct, GameSetupConstructFn,
          Original_CGameSetupDialog_Construct, CGameSetupDialog_Construct);

// Purpose: Builds the multiplayer "game setup" dialog the host fills in:
// game name, map choice, goods, timeout, team setup, team counts, the
// ladder / Amazons / Economic War buttons and the team list, then applies
// the default team setup and updates the controls.
std::uintptr_t __fastcall CGameSetupDialog_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                                     std::uint32_t drawThread, std::uint32_t sharedData,
                                                     std::uint32_t computerCheck, std::uint32_t mostDerived) {
    Frame frame;
    volatile int state = -1;
    volatile bool builtBase = false;
    // The original's never-written frame byte esp+0x13 (the strings'
    // allocator bytes): a fixed 0 (docs/reimplementation_notes.md).
    constexpr std::uint8_t allocator = 0;
    __try {
        if (mostDerived != 0) {
            Field(self, kElementVbPtr) = vbtables::kCGameSetupDialog;
            Field(self, kGroupVbPtr) = vbtables::kCGameSetupDialog_group;
            CallThis(S3RE_CALL(kElementConstruct, CScreenElement_Construct), self + kElement);
            builtBase = true;
        }
        state = 0;
        std::uint32_t backgroundSlot = 0;
        const std::uint32_t background = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(CallThis(
            S3RE_CALL(kGuiImage, CGraphicsData_GuiImagePointer), graphicsData, &backgroundSlot, kBackgroundImage)));
        const RECT screen{0, 0, kScreenWidth, kScreenHeight};
        S3RE_CALL(kDialogConstruct, CDialog_Construct)(self, nullptr, screen, background, 0);
        Field(self, kDrawThread) = drawThread;
        Field(self, kSharedData) = sharedData;
        Field(self, kGraphicsData) = graphicsData;
        state = 1;

        RECT rect{};
        const auto scale = [&](std::int32_t x, std::int32_t y, std::int32_t right, std::int32_t bottom) {
            return CallThis(S3RE_CALL(kScaleBy4, Lobby_ScaleBy4_44c450), self, &rect, x, y, right, bottom);
        };
        const auto label = [&](std::size_t at, std::int32_t x, std::int32_t y, std::int32_t right, std::int32_t bottom,
                               std::uint32_t textId) {
            CallThis(S3RE_CALL(kStaticTextId, CStaticText_ConstructTextId), self + at, scale(x, y, right, bottom),
                     textId, kFont);
        };
        const auto textButton = [&](std::size_t at, std::int32_t x, std::int32_t y, std::int32_t right,
                                    std::int32_t bottom, std::uint32_t textId, std::uint32_t toggle) {
            CallThis(S3RE_CALL(kTextButtonConstruct, CTextButton_ConstructTextId), self + at,
                     scale(x, y, right, bottom), textId, toggle, kButtonStyle, 1);
        };

        // 0x484498: the title, the game name and the map.
        label(kTitle, 78, 8, 129, 14, 0x900ed);
        state = 2;
        label(kNameLabel, 63, 20, 93, 26, 0x90034);
        state = 3;
        {
            String text{};
            text.allocator = 0;
            frame.slot14 = Address(&text);
            CallThis(S3RE_CALL(kStringFromChars, msvc6::String_FromChars), &text, texts::kEmpty.c_str(), kAll);
            const RECT* scaled = reinterpret_cast<const RECT*>(static_cast<std::uintptr_t>(scale(95, 20, 152, 26)));
            S3RE_CALL(kEditConstruct, CEditControl_Construct)(self + kNameEdit, nullptr, *scaled, text, 1);
        }
        state = 5;
        label(kMapLabel, 5, 34, 95, 40, 0x900e0);
        state = 6;
        CallThis(S3RE_CALL(kImageButtonConstruct, CImageButton_Construct), self + kChooseMapButton,
                 scale(80, 42, 95, 49), 0, kChooseMapPicture, 0, 1, -1, 1);
        state = 7;
        label(kFolderLabel, 5, 42, 35, 48, 0x90036);
        state = 8;
        CallThis(S3RE_CALL(kStaticText, CStaticText_Construct), self + kMapNameText, scale(37, 42, 80, 48),
                 g_randomMapFolder.address(), kFont);
        state = 9;
        label(kNameLabel2, 5, 50, 35, 56, 0x90037);
        state = 10;
        BuildString(&frame.s18, &frame.s28, &frame.s38, texts::kKarte.c_str(), state, allocator, 11);
        state = 14;
        CallThis(S3RE_CALL(kStaticText, CStaticText_Construct), self + kMapText, scale(37, 50, 95, 56), &frame.s18,
                 kFont);
        state = 17;
        msvc6::detail::Erase(&frame.s18, 0, msvc6::detail::Npos());
        state = 16;
        msvc6::String_Tidy(&frame.s18, nullptr, 1);

        // 0x4847e3: goods, timeout, the option buttons, the team setup.
        label(kGoodsLabel, 5, 58, 35, 64, 0x90039);
        state = 18;
        CallThis(S3RE_CALL(kDropdownConstruct, CDropdown_Construct), self + kGoodsDropdown, scale(37, 58, 95, 64), 1);
        state = 19;
        label(kTimeoutLabel, 143, 84, 173, 92, 0x9012f);
        state = 20;
        CallThis(S3RE_CALL(kDropdownConstruct, CDropdown_Construct), self + kTimeoutDropdown, scale(175, 84, 195, 92),
                 1);
        state = 21;
        textButton(kFixedSetupButton, 170, 112, 195, 118, 0x9013e, 1);
        state = 22;
        textButton(kTeamsButton, 170, 124, 195, 130, 0x9013f, 1);
        state = 23;
        textButton(kEvenTeamsButton, 170, 130, 195, 135, 0x90140, 1);
        state = 24;
        textButton(kAmazonsButton, 170, 104, 195, 110, 0x90160, 1);
        state = 25;
        textButton(kLadderButton, 170, 118, 195, 124, 0x90162, 1);
        state = 26;
        label(kTeamsLabel, 5, 74, 95, 80, 0x900e1);
        state = 27;
        label(kSetupLabel, 5, 82, 35, 88, 0x9003a);
        state = 28;
        CallThis(S3RE_CALL(kDropdownConstruct, CDropdown_Construct), self + kTeamSetup, scale(37, 82, 95, 88), 1);
        state = 29;
        CallThis(S3RE_CALL(kDropdownConstruct, CDropdown_Construct), self + kTeamVariant, scale(37, 90, 95, 96), 1);
        state = 30;

        // 0x484a5b: the player counts, the team list, OK and Cancel.
        label(kPlayersLabel, 5, 105, 95, 111, 0x900e2);
        state = 31;
        label(kTeamCountLabel, 5, 113, 64, 119, 0x9003b);
        state = 32;
        CallThis(S3RE_CALL(kUpDownConstruct, CUpDown_Construct), self + kTeamCountUpDown, scale(66, 113, 78, 119), 1,
                 kUpDownMax, 1);
        state = 33;
        label(kPerTeamLabel, 5, 121, 64, 127, 0x9003c);
        state = 34;
        CallThis(S3RE_CALL(kUpDownConstruct, CUpDown_Construct), self + kPlayersPerTeam, scale(66, 121, 78, 127), 1,
                 kUpDownMax, 1);
        state = 35;
        label(kSecondLabel, 5, 129, 64, 135, 0x9003d);
        state = 36;
        CallThis(S3RE_CALL(kUpDownConstruct, CUpDown_Construct), self + kSecondUpDown, scale(66, 129, 78, 135), 0,
                 kUpDownMax, 1);
        state = 37;
        label(kTeamListLabel, 143, 34, 195, 40, 0x900e3);
        state = 38;
        CallThis(S3RE_CALL(kListViewConstruct, CListView_Construct), self + kTeamList, scale(143, 42, 195, 83), 5, 24,
                 1);
        state = 39;
        textButton(kCancelButton, 140, 139, 165, 145, 0x9003f, 0);
        state = 40;
        textButton(kOkButton, 170, 139, 195, 145, 0x9003e, 0);
        state = 41;

        // 0x484e0e: the functors and the fields.
        StoreFunctor(self, kFunctorTeamSetup, vtables::kGameSetupSelectFunctor, kOnTeamSetupSelected);
        StoreFunctor(self, kFunctorChooseMap, vtables::kGameSetupDefaultFunctor, kOnChooseMap);
        StoreFunctor(self, kFunctorTeamCount, vtables::kGameSetupDefaultFunctor, kOnTeamCountChanged);
        StoreFunctor(self, kFunctorTeamList, vtables::kGameSetupListViewFunctor, kOnTeamListChanged);
        StoreFunctor(self, kFunctorOk, vtables::kGameSetupDefaultFunctor, kOnOk);
        StoreFunctor(self, kFunctorCancel, vtables::kGameSetupDefaultFunctor, kOnCancel);
        StoreFunctor(self, kFunctorPerTeam, vtables::kGameSetupDefaultFunctor, kOnPlayersPerTeamChanged);
        StoreFunctor(self, kFunctorLadder, vtables::kGameSetupDefaultFunctor, kOnLadderButton);
        Field(self, kMapFile) = 0;
        Byte(self, kLocked) = 0;
        Byte(self, kFlagB5) = 0;
        Byte(self, kFlagB6) = static_cast<std::uint8_t>(computerCheck);
        Byte(self, kComputerCheck) = static_cast<std::uint8_t>(computerCheck);
        Field(self, kTeamSetupValue) = 1;
        Field(self, kTeamVariantValue) = 0;
        Byte(self, kLadder) = 0;
        Byte(self, kLadderTwoMinimum) = 0;
        Field(self, kTeamCount) = 0;
        Field(self, kShownTeamCount) = 0;
        Field(self, kPlayersPerTeamValue) = 1;
        Field(self, kSecondValue) = 0;
        Field(self, kGoodsValue) = 0;
        Field(self, kTimeoutValue) = kDefaultTimeout;
        Byte(self, kHasAmazonsFlag) =
            static_cast<std::uint8_t>(CallThis(S3RE_CALL(kHasAmazons, GameConfig_HasAmazons), g_config.address()));
        Byte(self, kMapNeedsS3) = 0;
        Byte(self, kEconomicWar) = 0;
        Field(self, kLadderMinutes) = kDefaultLadderMinutes;
        for (const std::size_t vector : {kHumansPerTeam, kComputersPerTeam}) {
            CallThis(S3RE_CALL(kIntVectorConstruct, WCIntVector_ConstructBare), self + vector, kVectorCapacity);
            Field(self, vector + kVectorLength) = 0;
            Field(self, vector + kVectorGrow) = kVectorGrowBy;
            Field(self, vector) = vtables::kWCValOrderedVector_int;
            state = vector == kHumansPerTeam ? 42 : 43;
        }

        // 0x484f30: the map folder and name (empty), the game name.
        frame.slot14 = static_cast<std::uint32_t>(self + kMapFolder);
        BuildString(reinterpret_cast<String*>(self + kMapFolder), &frame.s38, &frame.s28, texts::kEmpty.c_str(),
                    state, allocator, 44);
        state = 47;
        frame.slot14 = static_cast<std::uint32_t>(self + kMapName);
        BuildString(reinterpret_cast<String*>(self + kMapName), &frame.s38, &frame.s28, texts::kEmpty.c_str(),
                    state, allocator, 48);
        state = 51;
        const std::uint32_t playerName = CallThis(S3RE_CALL(kConfigString14, GameConfig_String14), g_config.address());
        frame.slot14 = playerName;
        String* const gameName = reinterpret_cast<String*>(self + kGameName);
        gameName->allocator = allocator;
        msvc6::String_Tidy(gameName, nullptr, 0);
        msvc6::String_AssignSubstr(gameName, nullptr, reinterpret_cast<const String*>(playerName), 0, kAll);
        state = 52;
        Byte(self, kUpdating) = 0;
        CallThis(S3RE_CALL(kSkipListConstruct, watcom::WCSkipNonTempBase_Construct), self + kTeamSetups, 3, 8, 0);
        Field(self, kTeamSetups) = vtables::kWCSkipListBase_IntString;
        std::uint8_t defaultAllocator = allocator;
        CallThis(S3RE_CALL(kStringDefault, msvc6::String_Default), self + kTeamSetupsString, &defaultAllocator);
        Field(self, kTeamSetups) = vtables::kWCValSkipListDict_IntString;
        StoreDialogVtables(self, vtables::kCGameSetupDialog, vtables::kCGameSetupDialog_group,
                           vtables::kCGameSetupDialog_element, kVtorDispBase);
        state = 53;
        const std::uintptr_t list = Address(frame.list);
        CallThis(S3RE_CALL(kStringVectorConstruct, watcom::BareVectorConstructor_428c10), list, kVectorCapacity);
        Field(list, kVectorLength) = 0;
        Field(list, kVectorGrow) = kVectorGrowBy;
        Field(list, 0) = vtables::kWCValOrderedVector_String;
        state = kListState;

        // 0x485137: the variant, the game name's suffix, the map file.
        if (static_cast<std::uint8_t>(computerCheck) != 0 || Byte(Field(self, kSharedData), kSharedOnline) == 0) {
            Field(self, kTeamVariantValue) = 1;
        }
        AppendGameSuffix(self, frame, state);
        frame.slot14 = CallCdecl(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew), kMapFileBytes);
        state = 59;
        std::uint32_t mapFile = 0;
        if (frame.slot14 != 0) {
            mapFile = CallThis(S3RE_CALL(kMapFileConstruct, CMapFile_Construct), frame.slot14, 0);
        }
        state = kListState;
        Field(self, kMapFile) = mapFile;
        if (mapFile == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpMapFile.c_str(),
                                                                 texts::kNetdialogsFile.c_str(), kMapFileLine);
        }
        CallVirtual(ElementAt(self + kNameEdit + 4), kSlotShow, 1);

        // 0x485353: the dropdowns' items and the controls' functors.
        int item = 0;
        for (const std::uint32_t id : {0x9007cu, 0x9007du, 0x9007eu}) {
            AddItem(self, frame, state, allocator, id, item++);
        }
        CallThis(S3RE_CALL(kSetItems, CDropdown_SetItems), self + kTeamSetup, frame.list);
        Field(self, kTeamSetup + kDropdownChange) = static_cast<std::uint32_t>(self + kFunctorTeamSetup);
        Field(self, kTeamVariant + kDropdownChange) = static_cast<std::uint32_t>(self + kFunctorTeamSetup);
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kTeamSetup, 0x90115);
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kTeamVariant, 0x90116);
        Field(self, kChooseMapButton + kButtonClick) = static_cast<std::uint32_t>(self + kFunctorChooseMap);
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kChooseMapButton, 0x90117);
        ClearList(frame);
        for (const std::uint32_t id : {0x90043u, 0x90044u, 0x90045u, 0x90046u}) {
            AddItem(self, frame, state, allocator, id, item++);
        }
        CallThis(S3RE_CALL(kSetItems, CDropdown_SetItems), self + kGoodsDropdown, frame.list);
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kGoodsDropdown, 0x90118);
        ClearList(frame);
        for (const std::uint32_t id : {0x90131u, 0x90132u, 0x90133u}) {
            AddItem(self, frame, state, allocator, id, item++);
        }
        CallThis(S3RE_CALL(kSetItems, CDropdown_SetItems), self + kTimeoutDropdown, frame.list);
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kTimeoutDropdown, 0x90130);

        // 0x4861c1: the up-downs and the team list.
        CallThis(kUpDownSetValue, self + kTeamCountUpDown, kInitialTeamCount);
        Field(self, kTeamCountUpDown + kUpDownChange) = static_cast<std::uint32_t>(self + kFunctorTeamCount);
        CallVirtual(ElementAt(self + kTeamCountUpDown + 4), kSlotShow, 1);
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kTeamCountUpDown, 0x90119);
        Field(self, kPlayersPerTeam + kUpDownChange) = static_cast<std::uint32_t>(self + kFunctorPerTeam);
        CallVirtual(ElementAt(self + kPlayersPerTeam + 4), kSlotShow, 1);
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kPlayersPerTeam, 0x9011a);
        Field(self, kSecondUpDown + kUpDownChange) = static_cast<std::uint32_t>(self + kFunctorPerTeam);
        CallVirtual(ElementAt(self + kSecondUpDown + 4), kSlotShow, 1);
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kSecondUpDown, 0x9011b);
        const std::uintptr_t teamList = self + kTeamList;
        CallThis(S3RE_CALL(kAddColumn, CListView_AddColumn), teamList, 5, 32, 0, 0);
        CallThis(S3RE_CALL(kAddColumnWithTextId, CListView_AddColumnWithTextId), teamList, 0x900cd, 6, 76, 38, 0);
        CallThis(S3RE_CALL(kAddColumnWithTextId, CListView_AddColumnWithTextId), teamList, 0x900ce, 6, 76, 38, 0);
        Field(self, kTeamList + kListViewChange) = static_cast<std::uint32_t>(self + kFunctorTeamList);
        CallVirtual(ElementAt(self + kTeamList + 4), kSlotShow, 1);
        CallThis(S3RE_CALL(kSetColumnTooltip, CListView_SetColumnTooltip), teamList, 1, 0x9011c);
        CallThis(S3RE_CALL(kSetColumnTooltip, CListView_SetColumnTooltip), teamList, 2, 0x9011d);

        // 0x4862eb: the buttons' functors, the fonts, the tooltips.
        Field(self, kOkButton + kButtonClick) = static_cast<std::uint32_t>(self + kFunctorOk);
        Field(self, kCancelButton + kButtonClick) = static_cast<std::uint32_t>(self + kFunctorCancel);
        CallThis(S3RE_CALL(kSetMaxLength, CEditControl_SetMaxLength), self + kNameEdit, kNameMaxLength);
        CallThis(S3RE_CALL(kSetFontType, CStaticText_SetFontType), self + kTitle, kTitleFont);
        CallThis(S3RE_CALL(kSetFormat, CStaticText_SetFormat), self + kTitle, kTitleFormat);
        for (const std::size_t text : {kMapLabel, kTeamsLabel, kPlayersLabel, kTeamListLabel}) {
            CallThis(S3RE_CALL(kSetFontType, CStaticText_SetFontType), self + text, kTitleFont);
        }
        for (const std::size_t button : {kFixedSetupButton, kTeamsButton, kEvenTeamsButton}) {
            Field(self, button + kButtonClick) = static_cast<std::uint32_t>(self + kFunctorLadder);
        }
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kFixedSetupButton, 0x90141);
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kTeamsButton, 0x90142);
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kEvenTeamsButton, 0x90143);
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kAmazonsButton, 0x90161);
        CallThis(S3RE_CALL(kSetTooltipTextId, CControl_SetTooltipTextId), self + kLadderButton, 0x90163);
        Field(self, kLadderButton + kButtonClick) = static_cast<std::uint32_t>(self + kFunctorLadder);

        // 0x4863ca: the group's children.
        const std::uintptr_t group = self + kGroupPart;
        const auto add = [&](std::uintptr_t child) {
            CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, child);
        };
        add(self + kTitle);
        add(self + kMapLabel);
        add(ElementOf(self, kChooseMapButton));
        add(self + kFolderLabel);
        add(self + kMapNameText);
        add(self + kNameLabel2);
        add(self + kMapText);
        add(self + kGoodsLabel);
        add(self + kPlayersLabel);
        add(self + kTeamCountLabel);
        add(ElementOf(self, kTeamCountUpDown));
        add(self + kPerTeamLabel);
        add(ElementOf(self, kPlayersPerTeam));
        const std::uint32_t showSecond = Byte(self, kComputerCheck) == 0 ? 1u : 0u;
        CallThis(S3RE_CALL(kGroupShowChild, CScreenGroup_ShowChild), group, showSecond, self + kSecondLabel);
        CallThis(S3RE_CALL(kGroupShowChild, CScreenGroup_ShowChild), group, Byte(self, kComputerCheck) == 0 ? 1u : 0u,
                 ElementOf(self, kSecondUpDown));
        add(self + kTeamListLabel);
        add(ElementOf(self, kTeamList));
        add(ElementOf(self, kCancelButton));
        add(ElementOf(self, kOkButton));
        if (Byte(self, kComputerCheck) == 0) {
            // 0x4865a1: the online options under the menu lock.
            const std::uint32_t lock = CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kSharedData));
            CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), &frame.slot14, lock);
            state = kLockState;
            const std::uintptr_t shared = Field(self, kSharedData);
            if (Byte(shared, kSharedOnline) != 0) {
                add(ElementOf(self, kFixedSetupButton));
                add(ElementOf(self, kTeamsButton));
                const std::uint32_t player =
                    CallThis(S3RE_CALL(kGetOwnPlayer, LobbyClient_CLobbyClient_GetOwnPlayer),
                             Field(Field(self, kSharedData), kSharedLobbyClient), frame.player);
                state = kPlayerState;
                const bool hasId = CallThis(S3RE_CALL(kPlayerId, game::ui::Folded_GetMember8), player) != 0;
                state = kLockState;
                CallThis(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), frame.player);
                if (hasId) {
                    add(ElementOf(self, kEvenTeamsButton));
                }
            }
            add(self + kTimeoutLabel);
            add(ElementOf(self, kTimeoutDropdown));
            if (static_cast<std::uint8_t>(
                    CallThis(S3RE_CALL(kHasAmazons, GameConfig_HasAmazons), g_config.address())) != 0) {
                add(ElementOf(self, kAmazonsButton));
            }
            add(ElementOf(self, kLadderButton));
            add(ElementOf(self, kFixedSetupButton));
            state = kListState;
            CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &frame.slot14);
        }
        add(ElementOf(self, kGoodsDropdown));
        add(self + kTeamsLabel);
        add(self + kSetupLabel);
        add(ElementOf(self, kTeamVariant));
        add(ElementOf(self, kTeamSetup));
        add(self + kNameLabel);
        add(ElementOf(self, kNameEdit));
        CallThis(S3RE_CALL(kApplyTeamSetup, CGameSetupDialog_ApplyTeamSetup), self);
        CallThis(S3RE_CALL(kUpdateControls, CGameSetupDialog_UpdateControls), self);
        DestroyList(frame, state);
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
// scene (most derived or not; the controls' vbptrs and elements in their
// own memory), the shared data in the scene (online random), the player
// name a scene string. The member constructors and destructors, the
// dropdown/list/tooltip setters, the group calls, the lock, the lobby
// player, the skip list's constructor and destructor and the int vectors
// are recording stubs; TextAddress gives a scene text (sometimes null),
// HasAmazons and the player's id random bytes. The string code, the
// WCValOrderedVector<String> (constructor, insertAt, resize, destructors)
// and Win32::ThrowOutOfMemory run for real on the fake heap. Some cases
// make the n-th stub throw (the unwind map) or the map file's allocation
// fail. The stack is zeroed before each run (the allocator byte esp+0x13).
// Compared: EAX, the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kTestThis = 0x100;       // the dialog up to its element: scene 0x100..0x3440
constexpr std::size_t kTestShared = 0x3480;    // +0x15c online, +0x160 the lobby client
constexpr std::size_t kTestVbTables = 0x3600;  // 0x10 each
constexpr std::size_t kTestPlayerName = 0x3800;
constexpr std::size_t kTestNameBuffer = 0x3820;
constexpr std::size_t kTestTexts = 0x3a00;     // four texts, 0x40 apart
constexpr std::int32_t kControlElement = 0x40;  // a control's element: its +4 + 0x40

// The controls whose element the constructor reaches through their vbptr.
constexpr std::size_t kVbControls[] = {kNameEdit,         kChooseMapButton, kGoodsDropdown,   kTimeoutDropdown,
                                       kFixedSetupButton, kTeamsButton,     kEvenTeamsButton, kAmazonsButton,
                                       kLadderButton,     kTeamSetup,       kTeamVariant,     kTeamCountUpDown,
                                       kPlayersPerTeam,   kSecondUpDown,    kTeamList,        kCancelButton,
                                       kOkButton};

std::uint32_t __fastcall DialogStub(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     background, mostDerived};
    return dt::LogCall(static_cast<std::uint32_t>(kDialogConstruct), self, values, 6);
}

// CEditControl(rect, string by value, 1): logs the string by contents and
// destroys it (the callee owns a by-value argument).
std::uint32_t __fastcall EditStub(std::uint32_t self, void*, RECT rect, String text, std::uint32_t flag) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left),  static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     dt::StringContents(scene::Address(&text)), flag};
    const std::uint32_t eax = dt::LogCall(static_cast<std::uint32_t>(kEditConstruct), self, values, 6);
    msvc6::String_Destroy(&text, nullptr);
    return eax;
}

void Compare(test::Context& ctx, GameSetupConstructFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kDialogDestroy, 0>()
        .This<kGuiImage, 2>()
        .This<kTextAddress, 2>()
        .This<kScaleBy4, 5>()
        .This<kStaticTextId, 3>()
        .This<kStaticText, 3>()
        .This<kStaticTextDestroy, 0>()
        .This<kEditDestroy, 0>()
        .This<kImageButtonConstruct, 7>()
        .This<kImageButtonDestroy, 0>()
        .This<kDropdownConstruct, 2>()
        .This<kDropdownDestroy, 0>()
        .This<kTextButtonConstruct, 5>()
        .This<kTextButtonDestroy, 0>()
        .This<kUpDownConstruct, 4>()
        .This<kUpDownDestroy, 0>()
        .This<kListViewConstruct, 4>()
        .This<kListViewDestroy, 0>()
        .This<kIntVectorConstruct, 1>()
        .This<kIntVectorDestroy, 0>()
        .This<kSkipListConstruct, 3>()
        .This<kSkipListDestroy, 0>()
        .This<kHasAmazons, 0>()
        .This<kConfigString14, 0>()
        .This<kMapFileConstruct, 1>()
        .This<kSetItems, 1>()
        .This<kSetTooltipTextId, 1>()
        .This<kUpDownSetValue, 1>()
        .This<kAddColumn, 4>()
        .This<kAddColumnWithTextId, 5>()
        .This<kSetColumnTooltip, 2>()
        .This<kSetMaxLength, 1>()
        .This<kSetFontType, 1>()
        .This<kSetFormat, 1>()
        .This<kGroupAddChild, 1>()
        .This<kGroupShowChild, 2>()
        .This<kGetLock, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kGetOwnPlayer, 1>()
        .This<kPlayerId, 0>()
        .This<kPlayerDestroy, 0>()
        .This<kApplyTeamSetup, 0>()
        .This<kUpdateControls, 0>()
        .Custom(static_cast<std::uint32_t>(kDialogConstruct), reinterpret_cast<const void*>(&DialogStub))
        .Custom(static_cast<std::uint32_t>(kEditConstruct), reinterpret_cast<const void*>(&EditStub));
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kStaticText), 2u}};
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kGetOwnPlayer), 1u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t self, const std::uint32_t* args, int,
                          std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        switch (id) {
        case kTextAddress:
            *eax = rng.Chance(1, 10) ? 0 : scene::SceneAt(kTestTexts + 0x40 * rng.Below(4));
            break;
        case kHasAmazons:
        case kPlayerId:
            *eax = (rng.Next32() & 0xffffff00u) | (rng.Chance(1, 2) ? 0u : 1u + rng.Below(255));
            break;
        case kConfigString14:
            *eax = scene::SceneAt(kTestPlayerName);
            break;
        case kMapFileConstruct:
            *eax = self;
            break;
        case kGetOwnPlayer:
            *eax = args[0];
            break;
        default:
            break;
        }
        return true;
    };
    scene::ThisSlot(0x18, 1);  // slot 6 (show) of the controls' elements

    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        dt::SceneVbPtr(kTestThis + kElementVbPtr, kTestVbTables,
                       static_cast<std::int32_t>(kElement - kElementVbPtr));
        std::size_t table = kTestVbTables + 0x10;
        for (const std::size_t control : kVbControls) {
            dt::SceneVbPtr(kTestThis + control + 4, table, kControlElement);
            table += 0x10;
        }
        scene::Current().scene[kTestShared + kSharedOnline] = static_cast<std::uint8_t>(fill.Chance(1, 2) ? 0 : 1);
        // The player name: mostly non-empty, ending in 's' sometimes.
        const std::uint32_t nameLength = fill.Chance(1, 8) ? 0xffffffffu : 1 + fill.Below(12);
        scene::PutString(fill, kTestPlayerName, kTestNameBuffer, nameLength,
                         static_cast<std::uint8_t>(fill.Chance(1, 2) ? 0 : 1 + fill.Below(3)));
        if (nameLength != 0xffffffffu && fill.Chance(1, 2)) {
            s[kTestNameBuffer + nameLength] = 's';  // the last character (count byte first)
        }
        for (std::size_t k = 0; k < 4; ++k) {
            scene::PutText(fill, kTestTexts + 0x40 * k);
        }
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kTestThis);
        const std::uint32_t graphics = fill.Next32();
        const std::uint32_t draw = fill.Next32();
        const std::uint32_t shared = scene::SceneAt(kTestShared);
        const std::uint32_t computer = (fill.Next32() & 0xffffff00u) | (fill.Chance(1, 2) ? 0u : 1u + fill.Below(255));
        const std::uint32_t most = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
        int throwAt = fill.Chance(1, 3) ? static_cast<int>(fill.Below(170)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failSize = fill.Chance(1, 10) ? kMapFileBytes : 0;
        if (options.failSize != 0) {
            throwAt = -1;  // the map file's ThrowOutOfMemory: no second throw from a destructor stub while unwinding
        }
        const scene::Result a = dt::RunCase(initial, options, throwAt, [&] {
            test::ZeroStackBelow();
            return static_cast<std::uint32_t>(
                Original_CGameSetupDialog_Construct(self, nullptr, graphics, draw, shared, computer, most));
        });
        const scene::Result b = dt::RunCase(initial, options, throwAt, [&] {
            test::ZeroStackBelow();
            return static_cast<std::uint32_t>(ours(self, nullptr, graphics, draw, shared, computer, most));
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CGameSetupDialog", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
}

// Wrong: the ladder minutes one more.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                         std::uint32_t drawThread, std::uint32_t sharedData,
                                         std::uint32_t computerCheck, std::uint32_t mostDerived) {
    const std::uintptr_t result =
        CGameSetupDialog_Construct(self, edx, graphicsData, drawThread, sharedData, computerCheck, mostDerived);
    Field(self, kLadderMinutes) += 1;
    return result;
}

}  // namespace

S3RE_TEST(GameSetupDialogConstruct_MatchOriginal) {
    Compare(ctx, &CGameSetupDialog_Construct, 600);
}

S3RE_TEST(GameSetupDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
