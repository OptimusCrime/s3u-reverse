// Menus::priv::CGameLaunchDialog::UpdatePlayerList (0x0048fb30;
// Dirk\netdialogs.cpp, b3-part9). thiscall, no arguments; EAX = the last
// destructor's (~WCBareVectorBase<int> 0x414590; callers ignore it).
//
// The dialog: the menu shared data +0xc4 (its lock), the graphics +0xc8
// (TextAddress 0x5faaa0), flags +0xcc (no local player rows: hides the
// buttons of columns 6..8, shows "Player" instead of names), +0xcd, +0xce
// (toggled at the end: which colour value is shown), the player list view
// +0xd0, two functor objects +0xcc8 / +0xce0 given to the buttons.
//
//   locals: an unused WCValSortedVector<int> (0x437730 (10), grow 5,
//     count 0, vtable 0x655a0c; at the end vtable 0x6559f8 and
//     ~WCBareVectorBase<int>), a Dirk::CPlayer (0x49e8f0 / ~ 0x49ec80), an
//     empty string (_Tidy(false)) and a lock on the shared data (CLock
//     0x60da00 of GetLock 0x4672d0, ~CLock 0x60da20);
//   only when GameSettings::FirstSetupHasParty 0x431900:
//   - rows: when the list's line count (0x424580) differs from TeamCount
//     0x435660 + the setup count 0x49f540 - 1: RemoveAllLines 0x423a70,
//     then per setup (PlayerSetup 0x4351e0 copied into the CPlayer, 0x49edf0)
//     a 4-pixel separator line (AddLine (4, 1)) before each new team
//     (team 0x49f590 not -1 and unlike the counter, which then grows by
//     one) and a row (AddLine (max(16, line height 0x4168d0 (1)), 0));
//   - per setup again (the row skips the separators the same way):
//     column 0 by kind (0x49f350): 1 a player: "Player" 0x900c1 with +0xcc,
//     else its name (CGroup::GetText 0x5db260), "DPlay sync" when empty;
//     2 0x90053, 0 0x90054, 4 0x90055, else "Invalid Playertype";
//     column 2 by race (0x49f510): 0..2 0x9002d..0x9002f, 3 0x90155, else
//     0x90030 (each text through the inlined string(const char*) idiom,
//     SetCellText 0x4245c0, the string erased and freed; kind 0's freed
//     inline); column 3: the colour image (0x2000d, 2c, 2c + 1, -1) of
//     the colour (with +0xce: 0x49dec0 unless -1, else the team 0x49f590;
//     none for -1), both functors on its button; column 4: the frame
//     0x2000e with the ping bars 0x49fb20 when 0x49f4e0 is 0, else 0x2000f
//     with 2 (odd) or 1; column 5: the chat line (0x49f620 wide, narrowed
//     0x60b6a0), its edit shown (element slot 6 (1)), byte +0x48 = 1; for
//     the local player (0x434cb0 == 0x49f4d0): +0x44 = 0, edit slot 0 (1),
//     without +0xcd the cell's slot 3 (0); others: edit slot 0 (0);
//     without +0xcc: column 6 image 0x20011 / 0x20012 (0x49f600), for the
//     host (0x4318a0) column 7 0x20017 (kind 1) / 0x20013, unless a saved
//     game (0x4373c0) column 8 0x20018 (kind 4) / 0x20019, each with both
//     functors on its button;
//   - +0xce = !+0xce.
// Allocator bytes of the temporaries are frame garbage in the original;
// ours 0. Unwinding (funcinfo 0x679e08, 67 states) mirrored: the vector by
// the twin destructor 0x4143b0 (state 0), ~CPlayer (1), the empty string by
// ~string (2), ~CLock (3); per cell text the text _Tidy_free'd while built,
// its two temporaries while alive, ~string during SetCellText, _Tidy_free
// during its erase; the GetText temporaries likewise; the chat line's wide
// string by 0x409a50 (63) around its narrowed copy (64, 65); the empty
// string _Tidy_free'd during its final erase (66).

#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "msvc6/wstring.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/ui/dialog_test_kit.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <excpt.h>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
std::int32_t __fastcall String_CompareChars(const String* self, void*, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
void __fastcall String_TidyFree(String* self, void*);
// msvc6/wstring.cpp
void __fastcall WString_Destroy(WString* self, void* edx);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/bare_vectors.cpp
std::uint32_t __fastcall VectorDestructor_4143b0(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_helpers.cpp
void __fastcall DirkPlayer_Destruct(void* self, void*);
// framework/framework_small.cpp
std::uint32_t __fastcall WCIntVector_ConstructBare(void* self, void*, std::uint32_t capacity);
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);
// framework/wide_strings.cpp
msvc6::String* __fastcall WideToNarrowString(msvc6::String* result, const msvc6::WString* source);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// net/lobby_group.cpp
std::uint32_t __fastcall LobbyClient_CGroup_GetText(lobby::Group* self, void*, std::uint32_t result);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// net/net_player_setup.cpp
std::uint32_t __fastcall DirkPlayer_RequestedRace(DirkPlayer* self, void*);
// net/net_player_setup_chat.cpp
msvc6::WString* __fastcall DirkPlayer_ChatLine(DirkPlayer* self, void*, msvc6::WString* result);
// ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_FirstSetupHasParty(GameSettings* self, void*);
std::uint32_t __fastcall GameSettings_LocalPlayerId(GameSettings* self, void*);
std::uint32_t __fastcall GameSettings_TeamCount(GameSettings* self, void*);
std::uint8_t __fastcall GameSettings_IsSavegame(const GameSettings* self, void*);
// ui/game_settings_load.cpp
std::uint32_t __fastcall GameSettings_IsHost(GameSettings* self, void*);
// ui/game_settings_players.cpp
DirkPlayer* __fastcall DirkPlayer_Assign(DirkPlayer* self, void*, const DirkPlayer* from);
DirkPlayer* __fastcall DirkPlayer_Construct(DirkPlayer* self, void*);
DirkPlayer* __fastcall GameSettings_PlayerSetup(GameSettings* self, void*, std::int32_t index);
// ui/ui_dialog_fonts.cpp
std::int32_t __fastcall Dialog_GetLineHeight(void*, void*, std::uint32_t);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CImageButton_SetImages(std::uintptr_t self, void*, std::uint32_t file, std::uint32_t normal,
                                                std::uint32_t pressed, std::uint32_t hover);
std::uint32_t __fastcall CListView_GetCell(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column);
std::uint32_t __fastcall CListView_GetLineCount(std::uintptr_t self, void*);
std::uint32_t __fastcall CListView_RemoveAllLines(std::uintptr_t self, void*);
std::uint32_t __fastcall CStaticFrame_SetFrame(std::uintptr_t self, void*, std::uint32_t file, std::uint32_t frame);
// ui/ui_list_selection.cpp
std::uint32_t __fastcall CListView_GetCellEdit(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column);
std::uint32_t __fastcall CListView_GetCellImageButton(std::uintptr_t self, void*, std::uint32_t line,
                                                      std::uint32_t column);
std::uint32_t __fastcall CListView_GetCellStaticFrame(std::uintptr_t self, void*, std::uint32_t line,
                                                      std::uint32_t column);
// ui/ui_list_view_lines.cpp
std::uint32_t __fastcall CListView_AddLine(std::uintptr_t self, void*, std::uint32_t height, std::uint32_t flag);
// ui/ui_list_view_setters.cpp
void __fastcall CListView_SetCellImage(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column,
                                       std::uint32_t image);
void __fastcall CListView_SetCellText(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column,
                                      const msvc6::String* text);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kIntVectorConstruct = 0x00437730;  // WCBareVectorBase<int>(capacity)
constexpr std::uintptr_t kIntVectorDestroy = 0x00414590;    // ~WCBareVectorBase<int>
constexpr std::uintptr_t kIntVectorUnwind = 0x004143b0;     // its twin, the unwinding's (state 0)
constexpr std::uintptr_t kPlayerConstruct = 0x0049e8f0;     // Dirk::CPlayer::CPlayer
constexpr std::uintptr_t kPlayerDestroy = 0x0049ec80;       // Dirk::CPlayer::~CPlayer
constexpr std::uintptr_t kPlayerAssign = 0x0049edf0;        // Dirk::CPlayer::operator=
constexpr std::uintptr_t kGetLock = 0x004672d0;             // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;       // Win32::CLock::CLock
constexpr std::uintptr_t kLockDestroy = 0x0060da20;         // Win32::CLock::~CLock
constexpr std::uintptr_t kHasParty = 0x00431900;            // GameSettings::FirstSetupHasParty
constexpr std::uintptr_t kTeamCount = 0x00435660;           // GameSettings::TeamCount
constexpr std::uintptr_t kSetupCount = 0x0049f540;          // (named Dirk::CPlayer::RequestedRace; called on the settings)
constexpr std::uintptr_t kPlayerSetup = 0x004351e0;         // GameSettings::PlayerSetup(index)
constexpr std::uintptr_t kLocalPlayerId = 0x00434cb0;       // GameSettings::LocalPlayerId
constexpr std::uintptr_t kIsHost = 0x004318a0;              // GameSettings::IsHost
constexpr std::uintptr_t kIsSavegame = 0x004373c0;          // GameSettings::IsSavegame
S3RE_CODE_CONSTANT std::uintptr_t kTeam = S3RE_CODE(0x0049f590, GetMemberDword14);                // GetMemberDword14
S3RE_CODE_CONSTANT std::uintptr_t kKind = S3RE_CODE(0x0049f350, GetMemberDword5C);                // GetMemberDword5C
S3RE_CODE_CONSTANT std::uintptr_t kRace = S3RE_CODE(0x0049f510, GetMemberDword64);                // GetMemberDword64
S3RE_CODE_CONSTANT std::uintptr_t kColour = S3RE_CODE(0x0049dec0, GetMemberDword70);              // GetMemberDword70
S3RE_CODE_CONSTANT std::uintptr_t kPlayerId = S3RE_CODE(0x0049f4d0, GetMemberDword10);            // GetMemberDword10
S3RE_CODE_CONSTANT std::uintptr_t kValue58 = S3RE_CODE(0x0049f4e0, DirkPlayer_Value58);             // Dirk::CPlayer::Value58
S3RE_CODE_CONSTANT std::uintptr_t kPingBars = S3RE_CODE(0x0049fb20, DirkPlayer_PingBars);            // Dirk::CPlayer::PingBars
constexpr std::uintptr_t kChatLine = 0x0049f620;            // Dirk::CPlayer::ChatLine
S3RE_CODE_CONSTANT std::uintptr_t kFlag54 = S3RE_CODE(0x0049f600, DirkPlayer_Flag54);              // Dirk::CPlayer::Flag54
constexpr std::uintptr_t kGroupGetText = 0x005db260;        // LobbyClient::CGroup::GetText
constexpr std::uintptr_t kWideToNarrow = 0x0060b6a0;        // WideToNarrowString (fastcall)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;         // CGraphicsData::TextAddress
constexpr std::uintptr_t kLineCount = 0x00424580;           // CListView::GetLineCount
constexpr std::uintptr_t kRemoveAllLines = 0x00423a70;      // CListView::RemoveAllLines
constexpr std::uintptr_t kAddLine = 0x004240f0;             // CListView::AddLine
constexpr std::uintptr_t kLineHeight = 0x004168d0;          // Dialog::GetLineHeight
constexpr std::uintptr_t kSetCellText = 0x004245c0;         // CListView::SetCellText
constexpr std::uintptr_t kSetCellImage = 0x004248e0;        // CListView::SetCellImage
constexpr std::uintptr_t kCellImageButton = 0x00424f70;     // CListView::GetCellImageButton
constexpr std::uintptr_t kCellStaticFrame = 0x00424fd0;     // CListView::GetCellStaticFrame
constexpr std::uintptr_t kCellEdit = 0x00424eb0;            // CListView::GetCellEdit
constexpr std::uintptr_t kCell = 0x00424e60;                // CListView::GetCell
constexpr std::uintptr_t kSetImages = 0x0041acc0;           // CImageButton::SetImages
constexpr std::uintptr_t kSetFrame = 0x0041d9c0;            // CStaticFrame::SetFrame
constexpr std::uintptr_t kCompare = 0x0040a140;             // std::string::compare(pos, n, chars, count)
constexpr std::uintptr_t kStringTidy = 0x00402170;          // std::string::_Tidy(built)
constexpr std::uintptr_t kAssignChars = 0x004021c0;         // std::string::assign(const char*, n)
constexpr std::uintptr_t kStringSubstr = 0x004078a0;        // string(const string&, pos, n, const allocator&)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;        // std::string::assign(const string&, pos, n)
constexpr std::uintptr_t kStringErase = 0x00407b10;         // std::string::erase(pos, n)
constexpr std::uintptr_t kStringTidyFree = 0x00401d20;      // std::string::_Tidy_free (unwinding)
constexpr std::uintptr_t kStringDestroy = 0x00401b60;       // std::string::~string (unwinding)
constexpr std::uintptr_t kWideDestroy = 0x00409a50;         // the chat line's std::wstring destructor (unwinding)

constexpr std::size_t kSharedData = 0xc4;
constexpr std::size_t kGraphics = 0xc8;
constexpr std::size_t kNoLocalRows = 0xcc;
constexpr std::size_t kFlagCd = 0xcd;
constexpr std::size_t kShowColour = 0xce;
constexpr std::size_t kPlayerList = 0xd0;
constexpr std::size_t kFunctorA = 0xcc8;
constexpr std::size_t kFunctorB = 0xce0;
constexpr std::size_t kButtonFunctorA = 0x3c;
constexpr std::size_t kButtonFunctorB = 0x40;
constexpr std::size_t kEditFlag44 = 0x44;
constexpr std::size_t kEditFlag48 = 0x48;
constexpr std::size_t kVectorCount = 0x14;
constexpr std::size_t kVectorGrow = 0x18;

constexpr std::uint32_t kNone = 0xffffffffu;
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::int32_t kMinLineHeight = 16;
constexpr std::uint32_t kSeparatorHeight = 4;

enum Column : std::uint32_t { kName = 0, kRaceColumn = 2, kColourColumn = 3, kPing = 4, kChat = 5, kReady = 6, kKick = 7, kSlot = 8 };
enum Kind : std::uint32_t { kFree = 0, kHuman = 1, kComputer = 2, kClosed = 4 };

constexpr std::uint32_t kTextPlayer = 0x900c1;  // raw-ok: text ids
constexpr std::uint32_t kTextComputer = 0x90053;  // raw-ok: a text id
constexpr std::uint32_t kTextFree = 0x90054;  // raw-ok: a text id
constexpr std::uint32_t kTextClosed = 0x90055;  // raw-ok: a text id
constexpr std::uint32_t kRaceTexts[] = {0x9002d, 0x9002e, 0x9002f, 0x90155};
constexpr std::uint32_t kTextRaceOther = 0x90030;  // raw-ok: a text id

constexpr std::uint32_t kColourImages = 0x2000d;
constexpr std::uint32_t kPingFrame = 0x2000e;
constexpr std::uint32_t kStateFrame = 0x2000f;
constexpr std::uint32_t kReadyImage = 0x20011;
constexpr std::uint32_t kNotReadyImage = 0x20012;
constexpr std::uint32_t kHumanImage = 0x20017;
constexpr std::uint32_t kOtherImage = 0x20013;
constexpr std::uint32_t kClosedImage = 0x20018;
constexpr std::uint32_t kOpenImage = 0x20019;

struct Locals {
    std::uint32_t vector[7];
    alignas(4) std::uint8_t player[0x100];
    String empty;
    alignas(4) std::uint8_t lock[8];
    String temp;
    String wide;  // the chat line (a wide string: same layout)
};

std::uint32_t Settings() { return static_cast<std::uint32_t>(g_gameSettings.address()); }
std::uint32_t Of(Locals& l, std::uintptr_t getter) { return CallThis(getter, l.player); }

// The inlined release of a narrow string's buffer, fields cleared.
void ReleaseNarrowInline(String* s) {
    if (s->ptr != nullptr) {
        std::uint8_t& count = reinterpret_cast<std::uint8_t*>(s->ptr)[-1];
        if (count != 0 && count != 0xff) {
            --count;
        } else {
            CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete),
                      reinterpret_cast<std::uint8_t*>(s->ptr) - 1);
        }
    }
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

void ReleaseWideInline(String* s) {
    if (s->ptr != nullptr) {
        std::uint8_t& count = reinterpret_cast<std::uint8_t*>(s->ptr)[-1];
        if (count != 0 && count != 0xff) {
            --count;
        } else {
            CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete),
                      reinterpret_cast<std::uint8_t*>(s->ptr) - 2);
        }
    }
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

void TidyFree(String* s) { CallThis(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), s); }
void Destroy(String* s) { CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), s); }

// cell = string(string(text)): the whole text by _Tidy(false) + assign(ptr,
// n), its copy by string(x, 0, -1), assigned (states 5 and 6: the copy and
// the whole text _Tidy_free'd on unwinding).
void BuildText(String* cell, const char* text) {
    const std::uint8_t allocator = 0;
    String whole;
    whole.allocator = allocator;
    CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &whole, 0u);
    CallThis(S3RE_CALL(kAssignChars, msvc6::String_AssignChars), &whole, text, msvc6::detail::Length(text));
    __try {
        String part;
        CallThis(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), &part, &whole, 0u, kAll, &allocator);
        __try {
            CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), cell, &part, 0u, msvc6::detail::Npos());
        } __finally {
            if (AbnormalTermination()) {
                TidyFree(&part);
            }
        }
        CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &part, 1u);
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(&whole);
        }
    }
    CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &whole, 1u);
}

// `call` with `s` alive: on unwinding ~string (the "set" states, e.g. 7) or
// _Tidy_free (the "erase" states, e.g. 8).
template <typename F>
void WithString(String* s, bool built, F&& call) {
    __try {
        call();
    } __finally {
        if (AbnormalTermination()) {
            if (built) {
                Destroy(s);
            } else {
                TidyFree(s);
            }
        }
    }
}

// A cell set to `text` through the inlined string(const char*) idiom
// (states 4..8 for the first site, the same five per site after it).
void SetText(std::uintptr_t self, std::uint32_t row, std::uint32_t column, const char* text, bool freeInline) {
    String cell;
    cell.allocator = 0;
    CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &cell, 0u);
    if (text != nullptr) {
        WithString(&cell, false, [&] { BuildText(&cell, text); });
    }
    WithString(&cell, true, [&] {
        CallThis(S3RE_CALL(kSetCellText, CListView_SetCellText), self + kPlayerList, row, column, &cell);
    });
    WithString(&cell, false,
               [&] { CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &cell, 0u, msvc6::detail::Npos()); });
    if (freeInline) {
        ReleaseNarrowInline(&cell);
    } else {
        CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &cell, 1u);
    }
}

const char* GameText(std::uintptr_t self, std::uint32_t id) {
    return reinterpret_cast<const char*>(
        CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Field(self, kGraphics), id, kAnyRace));
}

// The original asks for the kind again before each comparison (0x48fd26,
// 0x49006d, 0x49019d, 0x4902f5).
void SetNameCell(std::uintptr_t self, Locals& l, std::uint32_t row) {
    if (Of(l, kKind) == kHuman) {
        if (Byte(self, kNoLocalRows) != 0) {
            SetText(self, row, kName, GameText(self, kTextPlayer), false);
            return;
        }
        const auto* name = reinterpret_cast<String*>(
            CallThis(S3RE_CALL(kGroupGetText, LobbyClient_CGroup_GetText), l.player, &l.temp));
        const char* emptyText = texts::kEmpty.c_str();
        bool unnamed = false;
        WithString(&l.temp, true, [&] {  // state 9
            unnamed = CallThis(S3RE_CALL(kCompare, msvc6::String_CompareChars), name, 0u, name->len, emptyText,
                               msvc6::detail::Length(emptyText)) == 0;
        });
        WithString(&l.temp, false, [&] {
            CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &l.temp, 0u, msvc6::detail::Npos());
        });  // 10
        CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &l.temp, 1u);
        if (unnamed) {
            SetText(self, row, kName, texts::kDPlaySync.c_str(), false);
        } else {
            const std::uint32_t shown =
                CallThis(S3RE_CALL(kGroupGetText, LobbyClient_CGroup_GetText), l.player, &l.temp);
            WithString(&l.temp, true, [&] {  // state 16
                CallThis(S3RE_CALL(kSetCellText, CListView_SetCellText), self + kPlayerList, row,
                         static_cast<std::uint32_t>(kName), shown);
            });
            WithString(&l.temp, false, [&] {
                CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &l.temp, 0u, msvc6::detail::Npos());
            });  // 17
            CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &l.temp, 1u);
        }
    } else if (Of(l, kKind) == kComputer) {
        SetText(self, row, kName, GameText(self, kTextComputer), false);
    } else if (Of(l, kKind) == kFree) {
        SetText(self, row, kName, GameText(self, kTextFree), true);
    } else if (Of(l, kKind) == kClosed) {
        SetText(self, row, kName, GameText(self, kTextClosed), false);
    } else {
        SetText(self, row, kName, texts::kInvalidPlayerType.c_str(), false);
    }
}

void SetRaceCell(std::uintptr_t self, Locals& l, std::uint32_t row) {
    std::uint32_t id = kTextRaceOther;
    for (std::uint32_t race = 0; race < 4; ++race) {
        if (Of(l, kRace) == race) {
            id = kRaceTexts[race];
            break;
        }
    }
    SetText(self, row, kRaceColumn, GameText(self, id), false);
}

void SetFunctors(std::uintptr_t self, std::uint32_t row, std::uint32_t column) {
    Field(CallThis(S3RE_CALL(kCellImageButton, CListView_GetCellImageButton), self + kPlayerList, row, column),
          kButtonFunctorA) = static_cast<std::uint32_t>(self + kFunctorA);
    Field(CallThis(S3RE_CALL(kCellImageButton, CListView_GetCellImageButton), self + kPlayerList, row, column),
          kButtonFunctorB) = static_cast<std::uint32_t>(self + kFunctorB);
}

void SetOtherCells(std::uintptr_t self, Locals& l, std::uint32_t row) {
    const std::uintptr_t list = self + kPlayerList;
    std::uint32_t colour = kNone;
    if (Byte(self, kShowColour) != 0) {
        colour = Of(l, kColour);
    }
    if (colour == kNone) {
        colour = Of(l, kTeam);
    }
    if (colour != kNone) {
        const std::uint32_t button = CallThis(S3RE_CALL(kCellImageButton, CListView_GetCellImageButton), list, row,
                                              static_cast<std::uint32_t>(kColourColumn));
        CallThis(S3RE_CALL(kSetImages, CImageButton_SetImages), button, kColourImages, colour * 2, colour * 2 + 1,
                 kNone);
    }
    SetFunctors(self, row, kColourColumn);

    std::uint32_t frame;
    std::uint32_t value;
    if (Of(l, kValue58) == 0) {
        value = Of(l, kPingBars);
        frame = kPingFrame;
    } else {
        value = (Of(l, kValue58) & 1) != 0 ? 2u : 1u;
        frame = kStateFrame;
    }
    CallThis(S3RE_CALL(kSetFrame, CStaticFrame_SetFrame),
             CallThis(S3RE_CALL(kCellStaticFrame, CListView_GetCellStaticFrame), list, row,
                      static_cast<std::uint32_t>(kPing)),
             frame, value);

    const std::uint32_t wide = CallThis(S3RE_CALL(kChatLine, DirkPlayer_ChatLine), l.player, &l.wide);
    __try {  // state 63: the wide string destroyed (0x409a50) on unwinding
        String* narrow =
            S3RE_CALL(kWideToNarrow, WideToNarrowString)(&l.temp, reinterpret_cast<const msvc6::WString*>(wide));
        WithString(&l.temp, true, [&] {  // state 64
            CallThis(S3RE_CALL(kSetCellText, CListView_SetCellText), list, row, static_cast<std::uint32_t>(kChat),
                     narrow);
        });
        WithString(&l.temp, false, [&] { msvc6::detail::Erase(&l.temp, 0, msvc6::detail::Npos()); });  // 65
        CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &l.temp, 1u);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kWideDestroy, msvc6::WString_Destroy), &l.wide);
        }
    }
    ReleaseWideInline(&l.wide);

    const std::uint32_t edit =
        CallThis(S3RE_CALL(kCellEdit, CListView_GetCellEdit), list, row, static_cast<std::uint32_t>(kChat));
    CallVirtual(ElementAt(edit + 4), 6, 1u);
    Byte(CallThis(S3RE_CALL(kCellEdit, CListView_GetCellEdit), list, row, static_cast<std::uint32_t>(kChat)),
         kEditFlag48) = 1;
    const std::uint32_t local = CallThis(S3RE_CALL(kLocalPlayerId, GameSettings_LocalPlayerId), Settings());
    if (Of(l, kPlayerId) == local) {
        Byte(CallThis(S3RE_CALL(kCellEdit, CListView_GetCellEdit), list, row, static_cast<std::uint32_t>(kChat)),
             kEditFlag44) = 0;
        CallVirtual(CallThis(S3RE_CALL(kCellEdit, CListView_GetCellEdit), list, row, static_cast<std::uint32_t>(kChat)),
                    0, 1u);
        if (Byte(self, kFlagCd) == 0) {
            CallVirtual(CallThis(S3RE_CALL(kCell, CListView_GetCell), list, row, static_cast<std::uint32_t>(kChat)), 3,
                        0u);
        }
    } else {
        CallVirtual(CallThis(S3RE_CALL(kCellEdit, CListView_GetCellEdit), list, row, static_cast<std::uint32_t>(kChat)),
                    0, 0u);
    }

    if (Byte(self, kNoLocalRows) != 0) {
        return;
    }
    CallThis(S3RE_CALL(kSetCellImage, CListView_SetCellImage), list, row, static_cast<std::uint32_t>(kReady),
             (Of(l, kFlag54) & 0xff) != 0 ? kReadyImage : kNotReadyImage);
    SetFunctors(self, row, kReady);
    if ((CallThis(S3RE_CALL(kIsHost, GameSettings_IsHost), Settings()) & 0xff) == 0) {
        return;
    }
    CallThis(S3RE_CALL(kSetCellImage, CListView_SetCellImage), list, row, static_cast<std::uint32_t>(kKick),
             Of(l, kKind) == kHuman ? kHumanImage : kOtherImage);
    SetFunctors(self, row, kKick);
    if ((CallThis(S3RE_CALL(kIsSavegame, GameSettings_IsSavegame), Settings()) & 0xff) != 0) {
        return;
    }
    CallThis(S3RE_CALL(kSetCellImage, CListView_SetCellImage), list, row, static_cast<std::uint32_t>(kSlot),
             Of(l, kKind) == kClosed ? kClosedImage : kOpenImage);
    SetFunctors(self, row, kSlot);
}

void RebuildRows(std::uintptr_t self, Locals& l) {
    const std::uintptr_t list = self + kPlayerList;
    const std::int32_t wanted =
        static_cast<std::int32_t>(CallThis(S3RE_CALL(kTeamCount, GameSettings_TeamCount), Settings()) +
                                  CallThis(S3RE_CALL(kSetupCount, DirkPlayer_RequestedRace), Settings()) - 1);
    if (static_cast<std::int32_t>(CallThis(S3RE_CALL(kLineCount, CListView_GetLineCount), list)) == wanted) {
        return;
    }
    CallThis(S3RE_CALL(kRemoveAllLines, CListView_RemoveAllLines), list);
    std::uint32_t team = 0;
    for (std::int32_t i = 0;
         i < static_cast<std::int32_t>(CallThis(S3RE_CALL(kSetupCount, DirkPlayer_RequestedRace), Settings())); ++i) {
        CallThis(S3RE_CALL(kPlayerAssign, DirkPlayer_Assign), l.player,
                 CallThis(S3RE_CALL(kPlayerSetup, GameSettings_PlayerSetup), Settings(), i));
        if (Of(l, kTeam) != kNone && Of(l, kTeam) != team) {
            CallThis(S3RE_CALL(kAddLine, CListView_AddLine), list, kSeparatorHeight, 1u);
            ++team;
        }
        const std::uintptr_t element = ElementAt(self + 4);
        std::int32_t height =
            static_cast<std::int32_t>(CallThis(S3RE_CALL(kLineHeight, Dialog_GetLineHeight), element, 1u));
        if (height < kMinLineHeight) {
            height = kMinLineHeight;
        } else {
            height = static_cast<std::int32_t>(
                CallThis(S3RE_CALL(kLineHeight, Dialog_GetLineHeight), ElementAt(self + 4), 1u));
        }
        CallThis(S3RE_CALL(kAddLine, CListView_AddLine), list, height, 0u);
    }
}

void Fill(std::uintptr_t self, Locals& l) {
    RebuildRows(self, l);
    std::uint32_t row = 0;
    std::uint32_t team = 0;
    for (std::int32_t slot = 0;
         slot < static_cast<std::int32_t>(CallThis(S3RE_CALL(kSetupCount, DirkPlayer_RequestedRace), Settings()));
         ++slot) {
        CallThis(S3RE_CALL(kPlayerAssign, DirkPlayer_Assign), l.player,
                 CallThis(S3RE_CALL(kPlayerSetup, GameSettings_PlayerSetup), Settings(), slot));
        if (Of(l, kTeam) != kNone && Of(l, kTeam) != team) {
            ++team;
            ++row;
        }
        SetNameCell(self, l, row);
        SetRaceCell(self, l, row);
        SetOtherCells(self, l, row);
        ++row;
    }
    Byte(self, kShowColour) = Byte(self, kShowColour) == 0 ? 1 : 0;
}

}  // namespace

std::uint32_t __fastcall CGameLaunchDialog_UpdatePlayerList(std::uintptr_t self, void* edx);
using UpdatePlayerListFn = decltype(&CGameLaunchDialog_UpdatePlayerList);

S3RE_HOOK(0x0048fb30, CGameLaunchDialog_UpdatePlayerList, UpdatePlayerListFn,
          Original_CGameLaunchDialog_UpdatePlayerList, CGameLaunchDialog_UpdatePlayerList);

// Purpose: Refreshes the game launch screen's player list: one row per
// player slot (grouped by team) with name or slot state, race, colour,
// connection quality, chat line and the host's buttons.
std::uint32_t __fastcall CGameLaunchDialog_UpdatePlayerList(std::uintptr_t self, void*) {
    Locals l;
    std::memset(static_cast<void*>(&l), 0, sizeof(l));
    std::uint32_t result = 0;
    int constructed = 0;
    __try {
        CallThis(S3RE_CALL(kIntVectorConstruct, WCIntVector_ConstructBare), l.vector, 10u);
        l.vector[kVectorGrow / 4] = 5;
        l.vector[kVectorCount / 4] = 0;
        l.vector[0] = vtables::kWCValSortedVector_int;
        constructed = 1;
        CallThis(S3RE_CALL(kPlayerConstruct, DirkPlayer_Construct), l.player);
        constructed = 2;
        l.empty.allocator = 0;
        CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &l.empty, 0u);
        constructed = 3;
        CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), l.lock,
                 CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Field(self, kSharedData)));
        constructed = 4;
        if ((CallThis(S3RE_CALL(kHasParty, GameSettings_FirstSetupHasParty), Settings()) & 0xff) != 0) {
            Fill(self, l);
        }
        constructed = 3;
        CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), l.lock);
        constructed = 2;  // state 66: the string by its erase's own unwinding, then the player and the vector
        WithString(&l.empty, false, [&] {
            CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &l.empty, 0u, msvc6::detail::Npos());
        });
        ReleaseNarrowInline(&l.empty);
        constructed = 1;
        CallThis(S3RE_CALL(kPlayerDestroy, DirkPlayer_Destruct), l.player);
        constructed = 0;
        l.vector[0] = vtables::kWCVectorBase_int;
        result = CallThis(S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy), l.vector);
    } __finally {
        if (_abnormal_termination()) {
            if (constructed >= 4) {
                CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), l.lock);
            }
            if (constructed >= 3) {
                Destroy(&l.empty);  // state 2
            }
            if (constructed >= 2) {
                CallThis(S3RE_CALL(kPlayerDestroy, DirkPlayer_Destruct), l.player);
            }
            if (constructed >= 1) {
                CallThis(S3RE_CALL(kIntVectorUnwind, watcom::VectorDestructor_4143b0),
                         l.vector);  // state 0: the twin destructor, the vtable as it is
            }
        }
    }
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene (its element through a vbptr); the player setups are scene records
// (team, kind, race, colour, id, value 0x58, ping bars, flag 0x54) that
// PlayerSetup returns and CPlayer::operator= makes current for the getter
// stubs; GetText writes an empty or a named string, ChatLine an empty or a
// shared wide string, WideToNarrow (a fastcall stub) an empty string; the
// cells are scene objects (the edit with a vbptr, the scene's thiscall
// vtable); the string code runs; everything else a recording stub (cell
// strings by contents). Some cases make the n-th stub throw (the
// unwinding is mirrored). Compared: EAX, the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kTestThis = 0x100;
constexpr std::size_t kTestVbTable = 0x3000;
constexpr std::size_t kTestElement = 0x3040;
constexpr std::size_t kTestSetups = 0x3100;      // 9 records of 0x20
constexpr std::size_t kTestButton = 0x3400;
constexpr std::size_t kTestEdit = 0x3500;        // +4 vbptr -> kTestEditElement
constexpr std::size_t kTestEditVbTable = 0x3580;
constexpr std::size_t kTestEditElement = 0x3600;
constexpr std::size_t kTestText = 0x3700;
constexpr std::size_t kTestNameText = 0x3780;
constexpr std::size_t kTestWideText = 0x3800;
constexpr std::uint32_t kTestNarrow = 0x0c0de0a1u;  // the WideToNarrow stub's log id

enum TestSetupField : std::size_t {
    kFieldTeam = 0, kFieldKind, kFieldRace, kFieldColour, kFieldId, kFieldValue58, kFieldPing, kFieldFlag54
};
std::uint32_t g_testCurrentSetup = 0;  // the scene record the CPlayer copied last

std::uint32_t SetupField(TestSetupField field) {
    return *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(g_testCurrentSetup) + 4 * field);
}

String* __fastcall NarrowStub(String* out, std::uint32_t wide) {
    scene::Log({kTestNarrow, scene::Norm(scene::Address(out)), scene::Norm(wide)});
    std::memset(static_cast<void*>(out), 0, sizeof(String));
    return out;
}

void WriteString(std::uint32_t at, char* text, std::uint32_t length) {
    auto* const out = reinterpret_cast<String*>(static_cast<std::uintptr_t>(at));
    std::memset(static_cast<void*>(out), 0, sizeof(String));
    out->ptr = text;
    out->len = length;
    out->res = length;
}

void Compare(test::Context& ctx, UpdatePlayerListFn ours, int cases) {
    dt::Stubs stubs;
    // The int vector's constructor runs (its buffer from the scene heap):
    // the unwinding frees it through the real 0x4143b0, so a stub would
    // leave the original's frame garbage there.
    stubs.This<kIntVectorDestroy, 0>()
        .This<kPlayerConstruct, 0>()
        .This<kPlayerDestroy, 0>()
        .This<kPlayerAssign, 1>()
        .This<kGetLock, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kHasParty, 0>()
        .This<kTeamCount, 0>()
        .This<kSetupCount, 0>()
        .This<kPlayerSetup, 1>()
        .This<kLocalPlayerId, 0>()
        .This<kIsHost, 0>()
        .This<kIsSavegame, 0>()
        .This<kTeam, 0>()
        .This<kKind, 0>()
        .This<kRace, 0>()
        .This<kColour, 0>()
        .This<kPlayerId, 0>()
        .This<kValue58, 0>()
        .This<kPingBars, 0>()
        .This<kChatLine, 1>()
        .This<kFlag54, 0>()
        .This<kGroupGetText, 1>()
        .This<kTextAddress, 2>()
        .This<kLineCount, 0>()
        .This<kRemoveAllLines, 0>()
        .This<kAddLine, 2>()
        .This<kLineHeight, 1>()
        .This<kSetCellText, 3>()
        .This<kSetCellImage, 3>()
        .This<kCellImageButton, 2>()
        .This<kCellStaticFrame, 2>()
        .This<kCellEdit, 2>()
        .This<kCell, 2>()
        .This<kSetImages, 4>()
        .This<kSetFrame, 2>()
        .Custom(static_cast<std::uint32_t>(kWideToNarrow), reinterpret_cast<const void*>(&NarrowStub));
    scene::ThisSlot(0, 1);
    scene::ThisSlot(4 * 3, 1);
    scene::ThisSlot(4 * 6, 1);
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kSetCellText), 4u}};
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kGroupGetText), 1u},
                            {static_cast<std::uint32_t>(kChatLine), 1u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        switch (id) {
        case kPlayerSetup:
            *eax = scene::SceneAt(kTestSetups + 0x20 * (args[0] % 9));
            break;
        case kPlayerAssign:
            g_testCurrentSetup = args[0];
            break;
        case kTeam: *eax = SetupField(kFieldTeam); break;
        case kKind: *eax = SetupField(kFieldKind); break;
        case kRace: *eax = SetupField(kFieldRace); break;
        case kColour: *eax = SetupField(kFieldColour); break;
        case kPlayerId: *eax = SetupField(kFieldId); break;
        case kValue58: *eax = SetupField(kFieldValue58); break;
        case kPingBars: *eax = SetupField(kFieldPing); break;
        case kFlag54: *eax = SetupField(kFieldFlag54); break;
        case kHasParty:
        case kIsHost:
        case kIsSavegame:
            *eax = (rng.Next32() & 0xffffff00u) | (rng.Chance(1, 4) ? 0u : 1u);
            break;
        case kTeamCount:
            *eax = 1 + rng.Below(4);
            break;
        case kSetupCount:
            *eax = 1 + rng.Below(8);
            break;
        case kLineCount:
            *eax = rng.Below(12);
            break;
        case kLocalPlayerId:
            *eax = rng.Below(4);
            break;
        case kLineHeight:
            *eax = 10 + rng.Below(12);
            break;
        case kGroupGetText:
            if (rng.Chance(1, 3)) {
                WriteString(args[0], nullptr, 0);
            } else {
                WriteString(args[0], reinterpret_cast<char*>(scene::ScenePtr(kTestNameText + 1)), 5);
            }
            *eax = args[0];
            break;
        case kChatLine:
            if (rng.Chance(1, 2)) {
                WriteString(args[0], nullptr, 0);
            } else {
                WriteString(args[0], reinterpret_cast<char*>(scene::ScenePtr(kTestWideText + 2)), 3);
            }
            *eax = args[0];
            break;
        case kTextAddress:
            *eax = scene::SceneAt(kTestText);
            break;
        case kCellImageButton:
        case kCellStaticFrame:
            *eax = scene::SceneAt(kTestButton);
            break;
        case kCellEdit:
        case kCell:
            *eax = scene::SceneAt(kTestEdit);
            break;
        default:
            break;
        }
        return true;
    };
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        dt::SceneVbPtr(kTestThis + 4, kTestVbTable, static_cast<std::int32_t>(kTestElement - (kTestThis + 4)));
        scene::Put32(kTestEdit, scene::ThisVtableAddress());
        dt::SceneVbPtr(kTestEdit + 4, kTestEditVbTable, static_cast<std::int32_t>(kTestEditElement - (kTestEdit + 4)));
        for (std::size_t r = 0; r < 9; ++r) {
            const std::size_t record = kTestSetups + 0x20 * r;
            const std::uint32_t teams[] = {kNone, 0, 1, 2, 3};
            scene::Put32(record + 4 * kFieldTeam, teams[fill.Below(5)]);
            scene::Put32(record + 4 * kFieldKind, fill.Below(6));
            scene::Put32(record + 4 * kFieldRace, fill.Below(6));
            scene::Put32(record + 4 * kFieldColour, fill.Chance(1, 4) ? kNone : fill.Below(20));
            scene::Put32(record + 4 * kFieldId, fill.Below(4));
            scene::Put32(record + 4 * kFieldValue58, fill.Chance(1, 2) ? 0 : fill.Next32());
            scene::Put32(record + 4 * kFieldPing, fill.Below(6));
            scene::Put32(record + 4 * kFieldFlag54, fill.Next32());
        }
        scene::PutText(fill, kTestText);
        s[kTestNameText] = 0;
        std::memcpy(scene::ScenePtr(kTestNameText + 1), "Name", 5);
        s[kTestWideText + 1] = static_cast<std::uint8_t>(fill.Chance(1, 2) ? 0 : 1 + fill.Below(3));
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kTestThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const int throwAt = fill.Chance(1, 6) ? static_cast<int>(fill.Below(80)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, throwAt,
                                             [&] { return Original_CGameLaunchDialog_UpdatePlayerList(self, nullptr); });
        const scene::Result r2 = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr); });
        if (!scene::Same(ctx, r1, r2, 0xffffffffu, "UpdatePlayerList", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            ++failures;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
}

// Wrong: the colour toggle is not flipped back.
std::uint32_t __fastcall WrongUpdatePlayerList(std::uintptr_t self, void* edx) {
    const std::uint32_t result = CGameLaunchDialog_UpdatePlayerList(self, edx);
    Byte(self, kShowColour) = 1;
    return result;
}

}  // namespace

S3RE_TEST(GameLaunchPlayerList_MatchOriginal) {
    Compare(ctx, &CGameLaunchDialog_UpdatePlayerList, 1000);
}

S3RE_TEST(GameLaunchPlayerList_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongUpdatePlayerList, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
