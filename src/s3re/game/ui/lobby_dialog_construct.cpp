// Menus::priv::CLobbyDialog::CLobbyDialog (0x0043e800; Dirk\LobbyDialogs.cpp;
// r20-part1): the constructor of the online lobby's main screen. thiscall
// (graphics, owner, shared, mostDerived) ret 0x10; EAX = this. The object
// is 0x60bc bytes before its CScreenElement virtual base; its destructor
// is ~CLobbyDialog 0x441850 (lobby_dialog_destroy.cpp), whose "this" is
// object + 0x60bc.
//
// The screen has seven pages (CScreenGroups at +0xcc..+0x48c, each filled
// with its controls): +0xcc the status page (a background image, a status
// surface, a text view and a 3-column list), +0x16c the side menu (five
// text buttons), +0x20c the room list (two list views and a "join"
// button with three captions), +0x2ac the chat (a list view, a text view,
// an edit line, buttons and "Help" / "Whisper" / "Ignore" with their
// tooltip texts), +0x34c the game list (filters as image buttons whose
// checked states come from the lobby option mask), +0x3ec the private
// chats; +0x48c is constructed but gets no children here. In order:
//
//   1. most derived: vbptrs +4 = 0x6570a4, +0x3c = 0x65709c, the virtual
//      base CScreenElement() 0x415610 at +0x60bc;
//   2. CDialog(rect {0, 0, 800, 600}, background, 0) 0x427850 with the
//      background GuiImagePointer(0x20013) of `graphics` (its result
//      written into the mostDerived argument's slot); +0xc0 = owner,
//      +0xc4 = graphics, +0xc8 = shared (the CMenuSharedData);
//   3. the controls (kControls, each with its rectangle
//      Lobby_ScaleBy4_44c450(local, l, t, r, b)), with three string
//      passes: the captions "Help", "Whisper", "Ignore" (CTextButton
//      0x41b470 with a std::string built from the text the way the
//      inlined string(const char*) does it, freed by an inlined erase and
//      _Tidy(1)) and an empty CStaticText caption (0x41c3e0, freed by an
//      inlined erase and an inlined free);
//   4. the lobby lists (inlined WCValVector constructors: four of
//      CGroup (10 * 0x11c bytes), CPlayer (10 * 0x54), CPrivateChat
//      (10 * 0x17c), CStatusMessage (10 * 0xc)), the string +0x5e38
//      (inlined default constructor: its allocator byte is a copy of the
//      original's spilled vector pointer, the low byte of this + 0x5e18),
//      the fields +0x5e3c..+0x5e50, Lobby::Init_5ebfb0 on +0x5e54, the
//      fields +0x5e6c..+0x5e78, +0x5e9c = GameConfig::LobbyValue68 (the
//      option mask), +0x5ea0 = 0, +0x5ea4 = 0;
//   5. the 22 member functors (+0x5ea8..+0x60a0, 0x18 apart, each
//      {vtable, this, handler, 0, 0}), the object's vtables and vtordisp,
//      +8 = the first functor;
//   6. the pages' children, list columns and lines, cell texts (texts
//      0x900b4..0x900b8 of `graphics`), tooltips, the button actions (the
//      functors) and flags, in the original's order (kept as code below);
//   7. under the shared data's lock CLobbyManager::SetOptionMask(the
//      option mask) on [shared + 0x164];
//   8. GameConfig::GetLobbyPair148(+0x5e54, +0x5e58), Lobby_sub_4489d0.
//
// Differences from the original (docs/todo/known-differences.md): the
// local strings' allocator bytes (copies of whatever the original's
// argument slot [esp+0x78] holds at that point) are 0 in ours; they reach
// no member (the +0x5e38 one is mirrored). The edit lines' strings passed
// by value get their allocator byte from string_from_cstr (an
// uninitialized frame byte in the original; 0 in ours). The EH unwinding
// (funcinfo 0x63515f, states 0..0x86) of a throwing callee is not
// mirrored, but for ~CLock of step 7's lock (state 0x86).
// CButton::SetChecked receives a bool in the low byte; the original pushes
// a whole register whose upper bytes are leftovers, ours pushes 0 / 1.

#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/dialog_vtables.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
// ui/ui_text_control_constructors.cpp
std::uintptr_t __fastcall CEditControl_Construct(std::uintptr_t self, void*, RECT rect, msvc6::String text,
                                                 std::uint32_t mostDerived);
std::uintptr_t __fastcall CListBox_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t flags,
                                             std::uint32_t mostDerived);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

using msvc6::String;

namespace lobby {
S3RE_CODE_CONSTANT std::uint32_t kElementConstruct = S3RE_CODE(0x00415610, CScreenElement_Construct);   // CScreenElement::CScreenElement()
S3RE_CODE_CONSTANT std::uint32_t kGuiImage = S3RE_CODE(0x005fac70, CGraphicsData_GuiImagePointer);           // CGraphicsData::GuiImagePointer(out, id)
S3RE_CODE_CONSTANT std::uint32_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);        // CGraphicsData::TextAddress(id, n)
S3RE_CODE_CONSTANT std::uint32_t kScaleRect = S3RE_CODE(0x0044c450, Lobby_ScaleBy4_44c450);          // Lobby_ScaleBy4_44c450(out, l, t, r, b)
constexpr std::uint32_t kDialogConstruct = 0x00427850;    // CDialog::CDialog(rect, background, mostDerived)
S3RE_CODE_CONSTANT std::uint32_t kGroupConstruct = S3RE_CODE(0x00416c70, CScreenGroup_Construct);     // CScreenGroup::CScreenGroup(&rect, a)
S3RE_CODE_CONSTANT std::uint32_t kImageConstruct = S3RE_CODE(0x0041d7a0, CStaticImage_Construct);     // CStaticImage::CStaticImage(&rect, image)
S3RE_CODE_CONSTANT std::uint32_t kSurfaceConstruct = S3RE_CODE(0x0041dd60, CStaticSurface_Construct);   // CStaticSurface::CStaticSurface(&rect)
S3RE_CODE_CONSTANT std::uint32_t kTextViewConstruct = S3RE_CODE(0x00420510, CTextView_Construct);  // CTextView::CTextView(&rect, a, b)
S3RE_CODE_CONSTANT std::uint32_t kListViewConstruct = S3RE_CODE(0x00423540, CListView_Construct);  // CListView::CListView(&rect, a, b, c)
constexpr std::uint32_t kListBoxConstruct = 0x0041ea20;   // CListBox::CListBox(rect, a, b)
S3RE_CODE_CONSTANT std::uint32_t kTextButtonIdConstruct = S3RE_CODE(0x0041b640, CTextButton_ConstructTextId);  // CTextButton::CTextButton_textId(&rect, id, a, b, c)
S3RE_CODE_CONSTANT std::uint32_t kTextButtonConstruct = S3RE_CODE(0x0041b470, CTextButton_Construct);    // CTextButton::CTextButton(&rect, &text, a, b, c)
S3RE_CODE_CONSTANT std::uint32_t kStaticTextIdConstruct = S3RE_CODE(0x0041c680, CStaticText_ConstructTextId);  // CStaticText::CStaticText_textId(&rect, id, flags)
S3RE_CODE_CONSTANT std::uint32_t kStaticTextConstruct = S3RE_CODE(0x0041c3e0, CStaticText_Construct);    // CStaticText::CStaticText(&rect, &text, flags)
S3RE_CODE_CONSTANT std::uint32_t kImageButtonConstruct = S3RE_CODE(0x0041abe0, CImageButton_Construct);   // CImageButton::CImageButton(&rect, 6 values)
S3RE_CODE_CONSTANT std::uint32_t kAnimatedButtonConstruct = S3RE_CODE(0x0041b0a0, CAnimatedButton_Construct);  // CAnimatedButton::CAnimatedButton(&rect, 6 values)
constexpr std::uint32_t kEditConstruct = 0x00418820;      // CEditControl::CEditControl(rect, string, mostDerived)
S3RE_CODE_CONSTANT std::uint32_t kStringFromCString = S3RE_CODE(0x00401a10, String_FromChars);  // std::string(const char*, n)
S3RE_CODE_CONSTANT std::uint32_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);      // std::string::~string
S3RE_CODE_CONSTANT std::uint32_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);     // std::string::_Tidy_free
S3RE_CODE_CONSTANT std::uint32_t kStringAssignSubstr = S3RE_CODE(0x00401d60, String_AssignSubstr);  // std::string::assign(s, pos, n)
S3RE_CODE_CONSTANT std::uint32_t kStringGrow = S3RE_CODE(0x00401f80, String_Grow);         // std::string::_Grow(n, trim)
S3RE_CODE_CONSTANT std::uint32_t kStringSplit = S3RE_CODE(0x004020a0, String_Split);        // std::string::_Split
S3RE_CODE_CONSTANT std::uint32_t kStringTidy = S3RE_CODE(0x00402170, String_Tidy);         // std::string::_Tidy(built)
S3RE_CODE_CONSTANT std::uint32_t kStringAssignChars = S3RE_CODE(0x004021c0, String_AssignChars);  // std::string::assign(const char*, n)
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
constexpr std::uint32_t kMemmove = 0x0061e860;
S3RE_CODE_CONSTANT std::uint32_t kLobbyInit = S3RE_CODE(0x005ebfb0, Lobby_Init_5ebfb0);          // Lobby::Init_5ebfb0
S3RE_CODE_CONSTANT std::uint32_t kLobbyValue68 = S3RE_CODE(0x00413b60, GameConfig_LobbyValue68);       // GameConfig::LobbyValue68
S3RE_CODE_CONSTANT std::uint32_t kGetLobbyPair = S3RE_CODE(0x00413b80, GameConfig_GetLobbyPair148);       // GameConfig::GetLobbyPair148(a, b)
S3RE_CODE_CONSTANT std::uint32_t kAddColumn = S3RE_CODE(0x00423ab0, CListView_AddColumn);          // CListView::AddColumn(a, width, b, c)
S3RE_CODE_CONSTANT std::uint32_t kAddColumnText = S3RE_CODE(0x00423d30, CListView_AddColumnWithTextId);      // CListView::AddColumnWithTextId(id, a, width, b, c)
S3RE_CODE_CONSTANT std::uint32_t kColumnTooltip = S3RE_CODE(0x00423fe0, CListView_SetColumnTooltip);      // CListView::SetColumnTooltip(column, id)
S3RE_CODE_CONSTANT std::uint32_t kAddLine = S3RE_CODE(0x004240f0, CListView_AddLine);            // CListView::AddLine(height, a)
S3RE_CODE_CONSTANT std::uint32_t kSetCellText = S3RE_CODE(0x004245c0, CListView_SetCellText);        // CListView::SetCellText(row, column, &text)
S3RE_CODE_CONSTANT std::uint32_t kCellText = S3RE_CODE(0x00424f10, CListView_GetCellStaticText);           // CListView::GetCellStaticText(row, column)
S3RE_CODE_CONSTANT std::uint32_t kSetFormat = S3RE_CODE(0x0041ca50, CStaticText_SetFormat);          // CStaticText::SetFormat
S3RE_CODE_CONSTANT std::uint32_t kSetFontType = S3RE_CODE(0x0041ca60, CStaticText_SetFontType);        // CStaticText::SetFontType
S3RE_CODE_CONSTANT std::uint32_t kSetTooltip = S3RE_CODE(0x00418330, CControl_SetTooltipTextId);         // CControl::SetTooltipTextId
S3RE_CODE_CONSTANT std::uint32_t kSetStringMember = S3RE_CODE(0x004181f0, SetStringMember10_4181f0);    // SetStringMember10_4181f0(&text)
S3RE_CODE_CONSTANT std::uint32_t kSetMaxLength = S3RE_CODE(0x00418e50, CEditControl_SetMaxLength);       // CEditControl::SetMaxLength
S3RE_CODE_CONSTANT std::uint32_t kSetMaxLines = S3RE_CODE(0x00420d40, CTextView_SetMaxLines);        // CTextView::SetMaxLines
S3RE_CODE_CONSTANT std::uint32_t kSetChecked = S3RE_CODE(0x0041aa20, CButton_SetChecked);         // CButton::SetChecked(bool)
S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);            // CMenuSharedData::GetLock
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);      // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uint32_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);        // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uint32_t kSetOptionMask = S3RE_CODE(0x00457030, CLobbyManager_SetOptionMask);      // CLobbyManager::SetOptionMask
S3RE_CODE_CONSTANT std::uint32_t kFinish = S3RE_CODE(0x004489d0, CLobbyDialog_LoadBanner);             // Lobby_sub_4489d0

constexpr std::int32_t kElementVbPtr = 0x4;
constexpr std::int32_t kElement = 0x60bc;          // the virtual base
constexpr std::int32_t kVtorDispBase = 0x60b8;     // vtordisp = displacement - this
constexpr std::int32_t kVbPtr = 4;                 // the controls' vbptr
constexpr std::uint32_t kBackground = 0x20013;
constexpr std::uint32_t kWholeString = 0xffffffffu;

// The pages (CScreenGroups).
constexpr std::int32_t kStatusPage = offsetof(CLobbyDialog, status_page);
constexpr std::int32_t kMenuPage = offsetof(CLobbyDialog, menu_page);
constexpr std::int32_t kRoomPage = offsetof(CLobbyDialog, room_page);
constexpr std::int32_t kChatPage = offsetof(CLobbyDialog, chat_page);
constexpr std::int32_t kGamePage = offsetof(CLobbyDialog, game_page);
constexpr std::int32_t kPrivatePage = offsetof(CLobbyDialog, private_page);
constexpr std::int32_t kSparePage = 0x48c;
}  // namespace lobby

template <typename R = std::uint32_t, typename... Args>
R CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = R(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

template <typename T>
std::uint32_t Address(const T* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uintptr_t Ptr(std::uint32_t value) { return static_cast<std::uintptr_t>(value); }

using DialogFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
using EditFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void*, RECT rect, String text,
                                          std::uint32_t mostDerived);
using ListBoxFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void*, RECT rect, std::uint32_t a,
                                             std::uint32_t b);

constexpr std::uint32_t kStyle = 0x20003;
constexpr std::uint32_t kMenuStyle = 0x2002b;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kFont = 0x24;

// ---- the inlined std::string code (allocator bytes: see the header).

using DeleteFn = void(__cdecl*)(void* p);

std::uint32_t Npos() { return static_cast<std::uint32_t>(g_stringNpos); }

// The inlined free of a string's buffer (the reference count before it:
// shared copies decremented, the last one deleted); `clear` also empties
// the fields.
void InlineFree(String* s, bool clear) {
    if (s->ptr != nullptr) {
        auto* count = reinterpret_cast<std::uint8_t*>(s->ptr) - 1;
        if (*count == 0 || *count == 0xff) {
            S3RE_CALL_AS(lobby::kOperatorDelete, msvc6::Crt_OperatorDelete, DeleteFn)(count);
        } else {
            --*count;
        }
    }
    if (clear) {
        s->ptr = nullptr;
        s->len = 0;
        s->res = 0;
    }
}

// The inlined string(const char*) of a constant text (0x43f0b1..0x43f1a1):
// a copy of the text, a whole copy of that, assigned.
void BuildFromConstant(String* s, const char* text) {
    s->Tidy(0u);
    String constant{};
    constant.Tidy(0u);
    constant.AssignChars(text, std::strlen(text));
    String copy{};
    copy.Tidy(0u);
    copy.AssignSubstr(&constant, 0u, lobby::kWholeString);
    s->AssignSubstr(&copy, 0u, Npos());
    copy.Tidy(1u);
    InlineFree(&constant, true);
}

// The inlined erase(0, npos) after an out-of-line _Split (0x43f1e4..0x43f246).
void InlineErase(String* s) {
    std::uint32_t n = Npos();
    s->Split();
    const std::uint32_t length = s->len;
    if (length < n) {
        n = length;
    }
    if (n != 0) {
        S3RE_CALL(lobby::kMemmove, msvc6::Crt_memmove)(s->ptr, s->ptr + n, length - n);
        const std::uint32_t remaining = s->len - n;
        if (s->Grow(remaining, 0u)) {
            s->len = remaining;
            s->ptr[remaining] = 0;
        }
    }
}

// The inlined erase(0, npos) with an inlined _Split (0x440625..0x4406b2):
// a shared buffer is first replaced by a copy of its own.
void InlineEraseOwnSplit(String* s) {
    std::uint32_t n = Npos();
    if (s->ptr != nullptr) {
        const std::uint8_t count = static_cast<std::uint8_t>(s->ptr[-1]);
        if (count != 0 && count != 0xff) {
            const char* shared = s->ptr;
            s->Tidy(1u);
            s->AssignChars(shared, std::strlen(shared));
        }
    }
    const std::uint32_t length = s->len;
    if (length < n) {
        n = length;
    }
    if (n != 0) {
        S3RE_CALL(lobby::kMemmove, msvc6::Crt_memmove)(s->ptr, s->ptr + n, length - n);
        const std::uint32_t remaining = s->len - n;
        if (s->Grow(remaining, 0u)) {
            s->len = remaining;
            s->ptr[remaining] = 0;
        }
    }
}

// The inlined string(const char*) of a text of `graphics` that may be null
// (0x4404de..0x440610): the copy made with an inlined assign. `freeCopy`
// frees that copy (inlined, or _Tidy_free for the second cell).
void BuildFromGameText(String* s, const char* text, bool inlineFreeCopy) {
    s->Tidy(0u);
    if (text == nullptr) {
        return;
    }
    String constant{};
    constant.Tidy(0u);
    const auto length = static_cast<std::uint32_t>(std::strlen(text));
    if (constant.Grow(length, 1u)) {
        std::memcpy(constant.ptr, text, length);
        constant.len = length;
        constant.ptr[length] = 0;
    }
    String copy{};
    copy.Tidy(0u);
    copy.AssignSubstr(&constant, 0u, lobby::kWholeString);
    s->AssignSubstr(&copy, 0u, Npos());
    InlineFree(&copy, true);
    if (inlineFreeCopy) {
        InlineFree(&constant, true);
    } else {
        constant.TidyFree();
    }
}

// Builds the dialog's controls; a rectangle is given in the menus' 200 x 150
// grid and scaled by 4.
struct Builder {
    const RECT* Scaled(std::uint32_t l, std::uint32_t t, std::uint32_t r, std::uint32_t b) {
        return reinterpret_cast<const RECT*>(Ptr(CallThis(lobby::kScaleRect, self, Address(&rect), l, t, r, b)));
    }

    void Group(CScreenGroup& group, int l, int t, int r, int b) { group.Construct(Scaled(l, t, r, b), 1); }
    void Image(CStaticImage& image, int l, int t, int r, int b, std::uint32_t id) {
        CallThis(lobby::kImageConstruct, reinterpret_cast<std::uintptr_t>(&image), Address(Scaled(l, t, r, b)), id);
    }
    void Surface(CStaticSurface& surface, int l, int t, int r, int b) { surface.Construct(Scaled(l, t, r, b)); }
    void TextView(CTextView& view, int l, int t, int r, int b) { view.Construct(Scaled(l, t, r, b), 0, 1); }
    void ListView(CListView& list, int l, int t, int r, int b, std::uint32_t flags, std::uint32_t lineHeight) {
        list.Construct(Scaled(l, t, r, b), flags, lineHeight, 1);
    }
    void TextButton(CTextButton& button, int l, int t, int r, int b, std::uint32_t textId, std::uint32_t file) {
        button.ConstructTextId(Scaled(l, t, r, b), textId, 0, file, 1);
    }
    void Text(CStaticText& text, int l, int t, int r, int b, std::uint32_t textId) {
        text.ConstructTextId(Scaled(l, t, r, b), textId, kFont);
    }
    void ImageButton(CImageButton& button, int l, int t, int r, int b, std::uint32_t toggle, std::uint32_t file) {
        button.Construct(Scaled(l, t, r, b), toggle, file, 0, 1, kAll, 1);
    }
    void AnimatedButton(CAnimatedButton& button, int l, int t, int r, int b) {
        button.Construct(Scaled(l, t, r, b), 1, 0x20000, 0x20001, kAll, kAll, 1);
    }
    void Edit(CEditControl& edit, int l, int t, int r, int b) {
        // 0x43ee70..0x43eed7: string("") into the argument, then the rectangle.
        String text;
        std::memset(&text, 0, sizeof(text));  // the allocator byte: see the header
        CallThis(lobby::kStringFromCString, Address(&text), static_cast<std::uint32_t>(texts::kEmpty.address()),
                 kAll);
        const RECT scaled = *Scaled(l, t, r, b);
        S3RE_CALL_AS(lobby::kEditConstruct, CEditControl_Construct,
                     EditFn)(reinterpret_cast<std::uintptr_t>(&edit), nullptr, scaled, text, 1);
    }
    void ListBox(CListBox& list, int l, int t, int r, int b) { list.Construct(*Scaled(l, t, r, b), 0, 1); }
    // 0x43f0b1..0x43f251 (and the two after it).
    void CaptionButton(CTextButton& button, int l, int t, int r, int b, const game::GameText& caption) {
        String text{};
        BuildFromConstant(&text, caption.c_str());
        button.Construct(Scaled(l, t, r, b), &text, 0, 0x20001, 1);
        InlineErase(&text);
        text.Tidy(1u);
    }
    // 0x43fd3f..0x43feb4.
    void EmptyText(CStaticText& label, int l, int t, int r, int b) {
        String text{};
        BuildFromConstant(&text, texts::kEmpty.c_str());
        CallThis(lobby::kStaticTextConstruct, reinterpret_cast<std::uintptr_t>(&label), Address(Scaled(l, t, r, b)),
                 Address(&text), kFont);
        InlineErase(&text);
        InlineFree(&text, false);
    }

    std::uintptr_t self;
    RECT rect{};
};

void ConstructControls(CLobbyDialog* dialog) {
    Builder build{reinterpret_cast<std::uintptr_t>(dialog)};
    build.Group(dialog->status_page, 25, 0, 200, 150);
    build.Group(dialog->menu_page, 0, 0, 25, 150);
    build.Group(dialog->room_page, 25, 0, 200, 150);
    build.Group(dialog->chat_page, 25, 0, 200, 150);
    build.Group(dialog->game_page, 25, 0, 200, 150);
    build.Group(dialog->private_page, 25, 0, 200, 150);
    build.Group(dialog->spare_page, 25, 75, 200, 150);
    build.Image(dialog->status_image, 25, 0, 200, 150, 0x20015);
    build.Surface(dialog->banner, 30, 5, 195, 30);
    build.TextView(dialog->message_view, 30, 35, 115, 135);
    build.ListView(dialog->server_list, 125, 110, 195, 135, 0, 0x10);
    build.Image(dialog->menu_image, 0, 0, 25, 150, 0x20014);
    build.TextButton(dialog->zone_buttons[0], 0, 0, 25, 12, 0x90097, kMenuStyle);
    build.TextButton(dialog->zone_buttons[1], 0, 12, 25, 24, 0x90098, kMenuStyle);
    build.TextButton(dialog->zone_buttons[2], 0, 24, 25, 36, 0x90099, kMenuStyle);
    build.TextButton(dialog->zone_buttons[3], 0, 36, 25, 48, 0x9009a, kMenuStyle);
    build.TextButton(dialog->exit_button, 0, 138, 25, 150, 0x9009b, 0x2002c);
    build.Image(dialog->room_image, 25, 0, 200, 150, 0x20016);
    build.ListView(dialog->zone_list, 30, 11, 195, 37, 0, kAll);
    build.ListView(dialog->channel_list, 30, 50, 195, 135, 0, kAll);
    build.TextButton(dialog->create_group_button, 165, 139, 195, 145, 0x90049, kStyle);
    build.Text(dialog->zones_caption, 30, 5, 80, 11, 0x9004a);
    build.Text(dialog->channels_caption, 30, 44, 80, 50, 0x9004b);
    build.Text(dialog->channel_caption2, 86, 44, 195, 50, 0x9004c);
    build.Image(dialog->chat_image, 25, 0, 200, 150, 0x20017);
    build.ListView(dialog->room_game_list, 30, 0, 195, 24, 4, kAll);
    build.TextButton(dialog->room_message_button, 5, 139, 30, 145, 0x90056, kStyle);
    build.TextView(dialog->chat_view, 30, 15, 145, 129);
    build.Edit(dialog->chat_edit, 30, 129, 129, 135);
    build.ImageButton(dialog->chat_send_button, 129, 129, 135, 135, 0, 0x20016);
    build.ListView(dialog->player_list, 145, 15, 195, 129, 0, kAll);
    build.ImageButton(dialog->hidden_button, 189, 139, 195, 145, 0, kAll);
    build.ImageButton(dialog->private_chat_button, 169, 139, 175, 145, 0, 0x2001a);
    build.AnimatedButton(dialog->private_button, 179, 139, 185, 145);
    build.Text(dialog->title, 5, 5, 195, 11, 0x90087);
    build.Image(dialog->splitter_h, 1, 2, 3, 4, 0x20001);
    build.Image(dialog->splitter_v, 1, 2, 3, 4, 0x20000);
    build.CaptionButton(dialog->help_button, 145, 129, 161, 135, texts::kLobbyHelp);
    build.CaptionButton(dialog->whisper_button, 162, 129, 178, 135, texts::kLobbyWhisper);
    build.CaptionButton(dialog->ignore_button, 179, 129, 195, 135, texts::kLobbyIgnore);
    build.TextView(dialog->private_view0, 30, 80, 80, 134);
    build.TextView(dialog->private_view1, 87, 80, 137, 134);
    build.TextView(dialog->private_view2, 145, 80, 195, 134);
    build.Edit(dialog->private_edits[0], 30, 134, 74, 140);
    build.Edit(dialog->private_edits[1], 87, 134, 131, 140);
    build.Edit(dialog->private_edits[2], 145, 134, 189, 140);
    build.ImageButton(dialog->private_send_buttons[0], 74, 134, 80, 140, 0, 0x20016);
    build.ImageButton(dialog->private_send_buttons[1], 131, 134, 137, 140, 0, 0x20016);
    build.ImageButton(dialog->private_send_buttons[2], 189, 134, 195, 140, 0, 0x20016);
    build.ImageButton(dialog->private_close_buttons[0], 25, 75, 31, 81, 0, 0x2001b);
    build.ImageButton(dialog->private_close_buttons[1], 25, 75, 31, 81, 0, 0x2001b);
    build.ImageButton(dialog->private_close_buttons[2], 25, 75, 31, 81, 0, 0x2001b);
    build.Image(dialog->game_image, 25, 0, 200, 150, 0x20018);
    build.ListView(dialog->game_list, 30, 22, 195, 135, 4, kAll);
    build.TextButton(dialog->game_message_button, 165, 139, 195, 145, 0x90056, kStyle);
    build.ImageButton(dialog->filter_buttons[0], 30, 5, 42, 17, 1, 0x20020);
    build.ImageButton(dialog->filter_buttons[1], 42, 5, 54, 17, 1, 0x20021);
    build.ImageButton(dialog->filter_buttons[2], 54, 5, 66, 17, 1, 0x20022);
    build.ImageButton(dialog->filter_buttons[3], 66, 5, 78, 17, 1, 0x20023);
    build.ImageButton(dialog->filter_buttons[4], 78, 5, 90, 17, 1, 0x20024);
    build.ImageButton(dialog->filter_buttons[5], 90, 5, 102, 17, 1, 0x20025);
    build.ImageButton(dialog->filter_buttons[6], 102, 5, 114, 17, 1, 0x20026);
    build.ImageButton(dialog->filter_buttons[7], 114, 5, 126, 17, 1, 0x20027);
    build.ImageButton(dialog->filter_buttons[8], 126, 5, 138, 17, 1, 0x20028);
    build.ImageButton(dialog->none_button, 183, 5, 195, 17, 0, 0x2002a);
    build.ImageButton(dialog->all_button, 171, 5, 183, 17, 0, 0x20029);
    build.Image(dialog->private_image, 25, 0, 200, 150, 0x20019);
    build.ListBox(dialog->group_list, 30, 5, 80, 35);
    build.TextView(dialog->info_view, 30, 40, 195, 135);
    build.TextButton(dialog->next_button, 140, 15, 165, 25, 0x9004e, 0x20002);
    build.TextButton(dialog->previous_button, 110, 15, 135, 25, 0x9004d, 0x20002);
    build.TextButton(dialog->last_button, 170, 15, 195, 25, 0x9004f, 0x20002);
    build.EmptyText(dialog->info_caption, 110, 29, 195, 35);
}

// ---- step 4: the lobby lists (inlined WCValVector constructors).

constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrowStep = 5;
constexpr std::uint32_t kStatusMessageBytes = 12;

// WCBareVectorBase<T>(10), then WCValVector<T>'s fields and vtable.
void ConstructList(watcom::PtrVector& list, std::uint32_t& grow, std::uint32_t elementSize, std::uint32_t bareVtable,
                   std::uint32_t vtable) {
    list.unknown04 = 0;
    list.vtable = bareVtable;
    list.capacity = kListCapacity;
    list.filled = 0;
    list.data = static_cast<std::uint32_t*>(
        S3RE_CALL(lobby::kOperatorNew, msvc6::Crt_OperatorNew)(kListCapacity * elementSize));
    if (list.data == nullptr) {
        list.capacity = 0;
    }
    list.length = 0;
    grow = kListGrowStep;
    list.vtable = vtable;
}

// ---- step 5: the member functors {vtable, this, handler, 0, 0}.

const std::uint32_t kFunctorA = vtables::kCLobbyDialog_functor1;
const std::uint32_t kFunctorB = vtables::kCLobbyDialog_functor2;
const std::uint32_t kFunctorC = vtables::kCLobbyDialog_functor2b;

void BindFunctors(CLobbyDialog* dialog) {
    dialog->idle_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x004465e0, CLobbyDialog_OnIdle));
    dialog->zone_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x004424a0, LobbyDialog_OnZoneButton));
    dialog->exit_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x004427c0, CLobbyDialog_OnExitButton));
    dialog->leave_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x004427e0, LobbyDialog_OnLeaveButton));
    dialog->create_group_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x00442fb0, LobbyDialog_CreateGroup));
    dialog->show_message_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x00443340, LobbyDialog_ShowLobbyMessage));
    dialog->send_chat_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x00443de0, CLobbyDialog_OnSendChat));
    dialog->move_selection_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x00445f90, CLobbyDialog_OnMoveSelectionButton));
    dialog->room_cell_functor.Bind(kFunctorB, dialog, S3RE_CODE(0x00442a30, CLobbyDialog_OnRoomListCell));
    dialog->join_group_functor.Bind(kFunctorB, dialog, S3RE_CODE(0x00442c90, LobbyDialog_JoinGroupAt));
    dialog->join_game_functor.Bind(kFunctorB, dialog, S3RE_CODE(0x004435f0, CLobbyDialog_OnJoinGame));
    dialog->chat_player_selection_functor.Bind(kFunctorC, dialog,
                                               S3RE_CODE(0x004449a0, CLobbyDialog_OnChatPlayerSelection));
    dialog->chat_player_cell_functor.Bind(kFunctorB, dialog, S3RE_CODE(0x004440d0, CLobbyDialog_OnChatPlayerCell));
    dialog->chat_player_selected_functor.Bind(kFunctorB, dialog,
                                              S3RE_CODE(0x004447a0, CLobbyDialog_OnChatPlayerSelected));
    dialog->group_cell_functor.Bind(kFunctorB, dialog, S3RE_CODE(0x00445d30, CLobbyDialog_OnGroupListCell));
    dialog->option_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x00444b40, LobbyDialog_OnOptionBox));
    dialog->private_chat_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x00444f50, CLobbyDialog_OnPrivateChatButton));
    dialog->private_chat_send_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x00445700, CLobbyDialog_OnPrivateChatSend));
    dialog->edit_activated_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x00443d10, CLobbyDialog_OnEditActivated));
    dialog->close_private_chat_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x00445bf0, CLobbyDialog_OnClosePrivateChat));
    dialog->private_chat_invite_functor.Bind(kFunctorA, dialog,
                                             S3RE_CODE(0x004453d0, CLobbyDialog_OnPrivateChatInvite));
    dialog->chat_command_functor.Bind(kFunctorA, dialog, S3RE_CODE(0x00446270, CLobbyDialog_OnChatCommandButton));
}

// The game list's five columns (0x440eac..0x440f58, 0x4413bf..0x441465).
void AddGameColumns(CListView* list) {
    list->AddColumnWithTextId(0x900dcu, 0u, 0xc8u, 0x20u, 0u);
    list->AddColumnWithTextId(0x900ddu, 0u, 0xc8u, 0x20u, 0u);
    list->AddColumnWithTextId(0x900deu, 0u, 0x28u, 0x21u, 0u);
    list->AddColumnWithTextId(0x900dfu, 0u, 0x50u, 0x21u, 0u);
    list->AddColumn(0u, 0x30u, 0u, 0u);
    for (std::uint32_t column = 0; column < 5; ++column) {
        list->SetColumnTooltip(column, 0x90110u);
    }
}

const char* TextOf(std::uintptr_t graphics, std::uint32_t id) {
    return reinterpret_cast<const char*>(Ptr(reinterpret_cast<gfx::CGraphicsData*>(graphics)->TextAddress(id, kAll)));
}

// Step 6, the status list's texts (0x4404de..0x4408c6).
void FillStatusList(std::uintptr_t graphics, CListView* list) {
    {
        const char* text = TextOf(graphics, 0x900b4);
        String cell{};
        BuildFromGameText(&cell, text, true);
        list->SetCellText(0u, 1u, &cell);
        InlineEraseOwnSplit(&cell);
        InlineFree(&cell, false);
    }
    {
        const char* text = TextOf(graphics, 0x900b5);
        String cell{};
        BuildFromGameText(&cell, text, false);
        list->SetCellText(0u, 2u, &cell);
        cell.Destroy();
    }
    static constexpr struct {
        std::uint32_t id, row;
    } kRowTitles[] = {{0x900b6, 2}, {0x900b7, 4}, {0x900b8, 5}};
    for (const auto& title : kRowTitles) {
        const std::uint32_t text = reinterpret_cast<gfx::CGraphicsData*>(graphics)->TextAddress(title.id, kAll);
        String cell{};
        CallThis(lobby::kStringFromCString, Address(&cell), text, kAll);
        list->SetCellText(title.row, 0u, &cell);
        cell.Destroy();
    }
    static constexpr std::uint32_t kFormatted[][2] = {{0, 1}, {0, 2}, {2, 1}, {2, 2}, {4, 1}, {4, 2}, {5, 1}, {5, 2}};
    for (const auto& cell : kFormatted) {
        reinterpret_cast<ui::CStaticText*>(list->GetCellStaticText(cell[0], cell[1]))
            ->SetFormat(0x25u);
    }
}

}  // namespace

// Purpose: Builds the online lobby's main screen: its seven pages (status,
// side menu, rooms, chat, games with their filters, private chats) with
// all their controls, the lobby's lists and the button handlers, then
// passes the stored lobby options on to the lobby manager.
std::uintptr_t __fastcall CLobbyDialog_Construct(std::uintptr_t self, void*, std::uintptr_t graphics,
                                                 std::uint32_t owner, std::uint32_t shared,
                                                 std::uint32_t mostDerived) {
    auto* const dialog = reinterpret_cast<CLobbyDialog*>(self);
    using namespace lobby;
    // Step 1.
    if (mostDerived != 0) {
        dialog->vbptr = reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(vbtables::kCLobbyDialog));
        dialog->CScreenGroup::vbptr =
            reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(vbtables::kCLobbyDialog_group));
        reinterpret_cast<ui::CScreenElement*>(self + kElement)->Construct();
    }
    // Step 2 (0x43e855..0x43e8d0).
    std::uint32_t background = 0;  // the original's: the mostDerived argument's slot
    const std::uint32_t image =
        reinterpret_cast<gfx::CGraphicsData*>(graphics)->GuiImagePointer(Address(&background), kBackground);
    S3RE_CALL_AS(kDialogConstruct, CDialog_Construct, DialogFn)(self, nullptr, RECT{0, 0, 800, 600},
                                                                *reinterpret_cast<const std::uint32_t*>(Ptr(image)), 0);
    dialog->menu_thread = reinterpret_cast<s3re::game::menus::CDrawThread*>(static_cast<std::uintptr_t>(owner));
    dialog->graphics = reinterpret_cast<s3re::game::gfx::CGraphicsData*>(
        static_cast<std::uintptr_t>(static_cast<std::uint32_t>(graphics)));
    dialog->shared = reinterpret_cast<s3re::game::MenuSharedData*>(static_cast<std::uintptr_t>(shared));

    // Step 3.
    ConstructControls(dialog);

    // Step 4 (0x43feb4..0x44013b).
    const auto groupList = [](watcom::PtrVector& list, std::uint32_t& grow) {
        ConstructList(list, grow, sizeof(game::lobby::Group), vtables::kWCBareVectorBase_CGroup,
                      vtables::kWCValSortedVector_CGroup);
    };
    groupList(dialog->zones, dialog->zones_grow);
    groupList(dialog->channels, dialog->channels_grow);
    groupList(dialog->games, dialog->games_grow);
    groupList(dialog->groups, dialog->groups_grow);
    ConstructList(dialog->players, dialog->players_grow, sizeof(game::lobby::Player),
                  vtables::kWCBareVectorBase_LobbyPlayer, vtables::kWCValSortedVector_LobbyPlayer);
    ConstructList(dialog->private_chats, dialog->private_chats_grow, sizeof(game::lobby::PrivateChat),
                  vtables::kWCBareVectorBase_CPrivateChat, vtables::kWCValOrderedVector_CPrivateChat);
    auto* name = &dialog->group_name;  // inlined string(): see the header
    name->ptr = nullptr;
    name->allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(&dialog->private_chats));
    name->len = 0;
    name->res = 0;
    dialog->selected = kAll;
    dialog->first_shown = kAll;
    dialog->shown_offset = 0;
    CallThis(kLobbyInit, reinterpret_cast<std::uintptr_t>(&dialog->banner_id));
    dialog->download = 0;
    for (std::uint32_t& id : dialog->slot_ids) {
        id = kAll;
    }
    ConstructList(dialog->messages, dialog->messages_grow, kStatusMessageBytes,
                  vtables::kWCBareVectorBase_CStatusMessage, vtables::kWCValOrderedVector_CStatusMessage);
    dialog->option_mask = g_config.get().LobbyValue68();
    dialog->default_send_button = 0;
    dialog->leaving = 0;

    // Step 5 (0x440120..0x440440).
    BindFunctors(dialog);
    StoreOwnVtables(dialog, vtables::kCLobbyDialog, vtables::kCLobbyDialog_group, vtables::kCLobbyDialog_element);
    dialog->timer_functor = &dialog->idle_functor;

    // Step 6: the status page (0x440443..0x4409cd).
    dialog->message_view.Element()->Virtual().SetFlag1F(1);
    dialog->server_list.Element()->Virtual().SetFlag1F(1);
    dialog->server_list.AddColumn(0u, 0x78u, 0x20u, 0u);
    dialog->server_list.AddColumn(0u, 0x50u, 0x20u, 0u);
    dialog->server_list.AddColumn(0u, 0x50u, 0x20u, 0u);
    for (int k = 0; k < 2; ++k) {
        dialog->server_list.AddLine(0x10u, 0u);
        dialog->server_list.AddLine(8u, 1u);
    }
    dialog->server_list.AddLine(0x10u, 0u);
    dialog->server_list.AddLine(0x10u, 0u);
    FillStatusList(graphics, &dialog->server_list);
    dialog->status_page.GroupVirtual().AddChild(&dialog->status_image);
    dialog->status_page.GroupVirtual().AddChild(&dialog->banner);
    dialog->status_page.GroupVirtual().AddChild(dialog->message_view.Element());
    dialog->status_page.GroupVirtual().AddChild(dialog->server_list.Element());

    // The side menu (0x4409cf..0x440a89).
    dialog->menu_page.GroupVirtual().AddChild(&dialog->menu_image);
    dialog->menu_page.GroupVirtual().AddChild(dialog->zone_buttons[0].Element());
    dialog->menu_page.GroupVirtual().AddChild(dialog->zone_buttons[1].Element());
    dialog->menu_page.GroupVirtual().AddChild(dialog->zone_buttons[2].Element());
    dialog->menu_page.GroupVirtual().AddChild(dialog->zone_buttons[3].Element());
    dialog->menu_page.GroupVirtual().AddChild(dialog->exit_button.Element());
    for (auto& button : dialog->zone_buttons) {
        button.click_functor = &dialog->zone_functor;
    }
    dialog->exit_button.click_functor = &dialog->exit_functor;

    // The room page (0x440abd..0x440bfe).
    dialog->room_page.GroupVirtual().AddChild(&dialog->room_image);
    dialog->room_page.GroupVirtual().AddChild(dialog->zone_list.Element());
    dialog->room_page.GroupVirtual().AddChild(dialog->channel_list.Element());
    dialog->room_page.GroupVirtual().AddChild(dialog->create_group_button.Element());
    dialog->room_page.GroupVirtual().AddChild(&dialog->zones_caption);
    dialog->room_page.GroupVirtual().AddChild(&dialog->channels_caption);
    dialog->room_page.GroupVirtual().AddChild(&dialog->channel_caption2);
    dialog->zone_list.AddColumn(0u, 0xc8u, 0x20u, 0u);
    dialog->zone_list.AddColumn(0u, 0x1ccu, 0x20u, 0u);
    dialog->zone_list.SetTooltipTextId(0x90113u);
    dialog->channel_list.AddColumn(0u, 0xc8u, 0x20u, 0u);
    dialog->channel_list.AddColumn(0u, 0x18u, 0x20u, 0u);
    dialog->channel_list.AddColumn(0u, 0x1b4u, 0x20u, 0u);
    dialog->channel_list.SetTooltipTextId(0x90114u);
    dialog->zone_list.Element()->Virtual().SetFlag1F(1);
    dialog->channel_list.Element()->Virtual().SetFlag1F(1);
    dialog->zone_list.selection_listener = &dialog->room_cell_functor;
    dialog->channel_list.selection_listener = &dialog->join_group_functor;
    dialog->create_group_button.click_functor = &dialog->create_group_functor;

    // The chat page (0x440c2b..0x440f87).
    dialog->chat_page.GroupVirtual().AddChild(&dialog->chat_image);
    dialog->chat_page.GroupVirtual().AddChild(dialog->room_message_button.Element());
    dialog->chat_page.GroupVirtual().AddChild(dialog->chat_view.Element());
    dialog->chat_page.GroupVirtual().AddChild(dialog->chat_edit.Element());
    dialog->chat_page.GroupVirtual().AddChild(dialog->chat_send_button.Element());
    dialog->chat_page.GroupVirtual().AddChild(dialog->player_list.Element());
    dialog->chat_page.GroupVirtual().AddChild(dialog->help_button.Element());
    dialog->chat_page.GroupVirtual().AddChild(dialog->whisper_button.Element());
    dialog->chat_page.GroupVirtual().AddChild(dialog->ignore_button.Element());
    dialog->chat_page.GroupVirtual().AddChild(&dialog->title);
    dialog->chat_view.Element()->Virtual().SetFlag1F(1);
    dialog->chat_edit.Element()->Virtual().SetFlag1F(1);
    dialog->player_list.Element()->Virtual().SetFlag1F(1);
    dialog->room_game_list.Element()->Virtual().SetFlag1F(1);
    dialog->title.SetFormat(0x25u);
    dialog->title.SetFontType(7u);
    dialog->chat_view.SetMaxLines(100u);
    dialog->chat_edit.clear_on_delete = 1;
    dialog->chat_edit.SetMaxLength(255u);
    const auto setTooltip = [](CTextButton& button, const game::GameText& tip) {
        String text{};
        CallThis(kStringFromCString, Address(&text), static_cast<std::uint32_t>(tip.address()), kAll);
        CallThis(kSetStringMember, reinterpret_cast<std::uintptr_t>(&button), Address(&text));
        text.Destroy();
    };
    setTooltip(dialog->help_button, texts::kLobbyHelpTip);
    setTooltip(dialog->whisper_button, texts::kLobbyWhisperTip);
    setTooltip(dialog->ignore_button, texts::kLobbyIgnoreTip);
    dialog->room_game_list.Element()->Virtual().SetFlag1F(1);
    AddGameColumns(&dialog->room_game_list);
    auto* chatPlayers = &dialog->player_list;
    chatPlayers->AddColumn(0u, 0x8cu, 0x20u, 0u);
    chatPlayers->AddColumn(0u, 0x3cu, 0x20u, 0u);
    chatPlayers->SetColumnTooltip(0u, 0x90111u);
    dialog->room_message_button.click_functor = &dialog->show_message_functor;
    dialog->room_game_list.selection_listener = &dialog->join_game_functor;
    dialog->chat_edit.change_functor = &dialog->edit_activated_functor;
    dialog->chat_send_button.click_functor = &dialog->send_chat_functor;
    dialog->chat_send_button.SetTooltipTextId(0x90112u);
    dialog->player_list.selection_listener = &dialog->chat_player_cell_functor;
    dialog->player_list.activate_listener = &dialog->chat_player_selected_functor;
    dialog->player_list.scroll_listener = &dialog->chat_player_selection_functor;
    dialog->private_chat_button.click_functor = &dialog->private_chat_functor;
    dialog->private_button.click_functor = &dialog->private_chat_invite_functor;
    dialog->help_button.click_functor = &dialog->chat_command_functor;
    dialog->whisper_button.click_functor = &dialog->chat_command_functor;
    dialog->ignore_button.click_functor = &dialog->chat_command_functor;
    for (auto& edit : dialog->private_edits) {
        edit.SetMaxLength(255u);
    }

    // The game page (0x441050..0x4414e0).
    for (auto& control : dialog->private_send_buttons) {
        control.click_functor = &dialog->private_chat_send_functor;
    }
    for (auto& control : dialog->private_edits) {
        control.change_functor = &dialog->edit_activated_functor;
    }
    dialog->game_page.GroupVirtual().AddChild(&dialog->game_image);
    dialog->game_page.GroupVirtual().AddChild(dialog->game_list.Element());
    dialog->game_page.GroupVirtual().AddChild(dialog->game_message_button.Element());
    for (auto& filter : dialog->filter_buttons) {
        dialog->game_page.GroupVirtual().AddChild(filter.Element());
    }
    dialog->game_page.GroupVirtual().AddChild(dialog->all_button.Element());
    dialog->game_page.GroupVirtual().AddChild(dialog->none_button.Element());
    // The filters' checked states: bits 0, 0 (sic: the second filter also
    // reads bit 0), 2, 3, .., 8 of the option mask.
    static constexpr std::uint32_t kFilterBits[] = {0, 0, 2, 3, 4, 5, 6, 7, 8};
    for (std::size_t k = 0; k < std::size(kFilterBits); ++k) {
        const bool checked = ((dialog->option_mask >> kFilterBits[k]) & 1) != 0;
        dialog->filter_buttons[k].SetChecked(static_cast<std::uint32_t>(checked));
    }
    for (std::size_t k = 0; k < std::size(kFilterBits); ++k) {
        dialog->filter_buttons[k].SetTooltipTextId(static_cast<std::uint32_t>(0x90102 + k));
    }
    dialog->all_button.SetTooltipTextId(0x9010bu);
    dialog->none_button.SetTooltipTextId(0x9010cu);
    AddGameColumns(&dialog->game_list);
    dialog->game_list.Element()->Virtual().SetFlag1F(1);
    dialog->game_message_button.click_functor = &dialog->show_message_functor;
    dialog->game_list.selection_listener = &dialog->join_game_functor;
    for (auto& filter : dialog->filter_buttons) {
        filter.click_functor = &dialog->option_functor;
    }
    dialog->all_button.click_functor = &dialog->option_functor;
    dialog->none_button.click_functor = &dialog->option_functor;

    // Step 7 (0x4414e6..0x44151b).
    {
        framework::CLock lock{};
        lock.Lock(dialog->shared->GetLock());
        __try {
            dialog->shared->lobby_manager->SetOptionMask(dialog->option_mask);
        } __finally {
            if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 134
                lock.Unlock();
            }
        }
        lock.Unlock();
    }

    // The private chat page (0x441520..0x44162e).
    dialog->private_page.GroupVirtual().AddChild(&dialog->private_image);
    dialog->private_page.GroupVirtual().AddChild(dialog->group_list.Element());
    dialog->private_page.GroupVirtual().AddChild(dialog->info_view.Element());
    dialog->private_page.GroupVirtual().AddChild(dialog->previous_button.Element());
    dialog->private_page.GroupVirtual().AddChild(dialog->next_button.Element());
    dialog->private_page.GroupVirtual().AddChild(dialog->last_button.Element());
    dialog->private_page.GroupVirtual().AddChild(&dialog->info_caption);
    dialog->group_list.Element()->Virtual().SetFlag1F(1);
    dialog->group_list.SetTooltipTextId(0x9010fu);
    dialog->info_view.Element()->Virtual().SetFlag1F(1);
    dialog->previous_button.click_functor = &dialog->move_selection_functor;
    dialog->next_button.click_functor = &dialog->move_selection_functor;
    dialog->last_button.click_functor = &dialog->move_selection_functor;
    dialog->group_list.listener = &dialog->group_cell_functor;

    // Step 8.
    g_config.get().GetLobbyPair148(&dialog->banner_id, &dialog->banner_second);
    dialog->LoadBanner();
    return self;
}

using LobbyConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t graphics,
                                                     std::uint32_t owner, std::uint32_t shared,
                                                     std::uint32_t mostDerived);

S3RE_HOOK(0x0043e800, CLobbyDialog_Construct, LobbyConstructFn, Original_CLobbyDialog_Construct,
          CLobbyDialog_Construct);

#if S3RE_WITH_TESTS
// ---- tests (game/ui/member_test_kit.h's recording stubs on a buffer of
// our own: the object is 0x60c0 bytes). The string functions run for real
// on a bump heap (operator new / delete replaced); the controls' string
// arguments are recorded by their text.

namespace {

constexpr std::size_t kBytes = 0x8000;
constexpr std::size_t kThis = offsetof(CLobbyDialog, private_page.children.data);
constexpr std::size_t kVtables = 0x6600;   // 64 recording slots
constexpr std::size_t kVbTables = 0x6800;  // 8 bytes each
constexpr std::size_t kSharedAt = 0x7400;
constexpr std::size_t kGraphicsAt = 0x7800;

struct Heap {
    alignas(16) std::uint8_t bytes[0x10000];
    std::size_t used = 0;
};
Heap g_heap;
Heap g_listHeap;
bool g_failLists = false;
std::uint32_t g_optionMask = 0;
std::uint32_t g_nullTexts = 0;  // bit k: TextAddress(0x900b4 + k) returns null

std::uint32_t TextHash(const String* s) {
    std::uint32_t hash = 0x811c9dc5u;
    if (s->ptr != nullptr) {
        for (std::uint32_t i = 0; i < s->len; ++i) {
            hash = (hash ^ static_cast<std::uint8_t>(s->ptr[i])) * 16777619u;
        }
    }
    return hash ^ s->len;
}

std::uint32_t __cdecl FakeNew(std::uint32_t size) {
    const bool list = size == 0xb18 || size == 0x348 || size == 0xed8 || size == 0x78;  // noqa-style: object sizes
    if (list) {
        const std::uint32_t args[1] = {size};
        kit::Record(lobby::kOperatorNew, 0, args, 1, false);
        if (g_failLists) {
            return 0;
        }
    }
    Heap& heap = list ? g_listHeap : g_heap;
    const std::size_t at = (heap.used + 15) & ~std::size_t{15};
    if (at + size > sizeof(heap.bytes)) {
        return 0;
    }
    heap.used = at + size;
    return Address(heap.bytes + at);
}

void __cdecl FakeDelete(void*) {}

std::uint32_t __fastcall FakeGuiImage(std::uint32_t self, void*, std::uint32_t out, std::uint32_t id) {
    const std::uint32_t args[2] = {kit::OnStack(out) ? kit::kStackTag : kit::Normalize(out), id};
    const std::uint32_t value = kit::Record(lobby::kGuiImage, self, args, 2, false);
    *reinterpret_cast<std::uint32_t*>(Ptr(out)) = value;
    return out;
}

std::uint32_t __fastcall FakeTextAddress(std::uint32_t self, void*, std::uint32_t id, std::uint32_t n) {
    static const char* const kTexts[] = {"Status", "Connected", "Rooms", "Players", "Games"};
    const std::uint32_t args[2] = {id, n};
    kit::Record(lobby::kTextAddress, self, args, 2, false);
    const std::uint32_t k = id - 0x900b4;
    if (k < 5 && (g_nullTexts >> k & 1) == 0) {
        return Address(kTexts[k]);
    }
    return k < 2 ? 0 : Address(kTexts[k < 5 ? k : 0]);
}

std::uint32_t __fastcall FakeScale(std::uint32_t self, void*, std::uint32_t out, std::uint32_t l, std::uint32_t t,
                                   std::uint32_t r, std::uint32_t b) {
    const std::uint32_t args[5] = {kit::OnStack(out) ? kit::kStackTag : out, l, t, r, b};
    kit::Record(lobby::kScaleRect, self, args, 5, false);
    *reinterpret_cast<RECT*>(Ptr(out)) = RECT{
        static_cast<LONG>(l * 4), static_cast<LONG>(t * 4), static_cast<LONG>(r * 4 + 1), static_cast<LONG>(b * 4 + 2)};
    return out;
}

std::uint32_t __fastcall FakeDialog(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t args[6] = {rect.left, rect.top, rect.right, rect.bottom, background, mostDerived};
    return kit::Record(lobby::kDialogConstruct, self, args, 6, false);
}

std::uint32_t __fastcall FakeEdit(std::uint32_t self, void*, RECT rect, String text, std::uint32_t mostDerived) {
    const std::uint32_t args[6] = {rect.left, rect.top, rect.right, rect.bottom, TextHash(&text), mostDerived};
    const std::uint32_t result = kit::Record(lobby::kEditConstruct, self, args, 6, false);
    CallThis<void>(lobby::kStringDestroy, Address(&text));  // (the callee owns its by-value argument)
    return result;
}

std::uint32_t __fastcall FakeListBox(std::uint32_t self, void*, RECT rect, std::uint32_t a, std::uint32_t b) {
    const std::uint32_t args[6] = {rect.left, rect.top, rect.right, rect.bottom, a, b};
    return kit::Record(lobby::kListBoxConstruct, self, args, 6, false);
}

std::uint32_t __fastcall FakeTextButton(std::uint32_t self, void*, std::uint32_t rect, std::uint32_t text,
                                        std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const auto* r = reinterpret_cast<const RECT*>(Ptr(rect));
    const std::uint32_t args[8] = {r->left, r->top, r->right, r->bottom,
                                   TextHash(reinterpret_cast<const String*>(Ptr(text))), a, b, c};
    return kit::Record(lobby::kTextButtonConstruct, self, args, 8, false);
}

std::uint32_t __fastcall FakeStaticText(std::uint32_t self, void*, std::uint32_t rect, std::uint32_t text,
                                        std::uint32_t flags) {
    const auto* r = reinterpret_cast<const RECT*>(Ptr(rect));
    const std::uint32_t args[6] = {r->left, r->top, r->right, r->bottom,
                                   TextHash(reinterpret_cast<const String*>(Ptr(text))), flags};
    return kit::Record(lobby::kStaticTextConstruct, self, args, 6, false);
}

std::uint32_t __fastcall FakeSetString(std::uint32_t self, void*, std::uint32_t text) {
    const std::uint32_t args[1] = {TextHash(reinterpret_cast<const String*>(Ptr(text)))};
    return kit::Record(lobby::kSetStringMember, self, args, 1, false);
}

std::uint32_t __fastcall FakeSetCellText(std::uint32_t self, void*, std::uint32_t row, std::uint32_t column,
                                         std::uint32_t text) {
    const std::uint32_t args[3] = {row, column, TextHash(reinterpret_cast<const String*>(Ptr(text)))};
    return kit::Record(lobby::kSetCellText, self, args, 3, false);
}

std::uint32_t __fastcall FakeSetChecked(std::uint32_t self, void*, std::uint32_t checked) {
    const std::uint32_t args[1] = {checked & 0xff};
    return kit::Record(lobby::kSetChecked, self, args, 1, false);
}

std::uint32_t __fastcall FakeLobbyValue(std::uint32_t self, void*) {
    kit::Record(lobby::kLobbyValue68, self, nullptr, 0, false);
    return g_optionMask;
}

void VbPtr(std::uint8_t* b, std::size_t at, std::int32_t displacement, std::size_t table) {
    kit::Link(b, at, kVbTables + 8 * table);
    kit::Put(b, kVbTables + 8 * table + 4, static_cast<std::uint32_t>(displacement));
    kit::Link(b, at + displacement, kVtables);
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::FillVtable(reinterpret_cast<std::uint32_t*>(b + kVtables), std::make_index_sequence<64>{});
    // The object's own vbptrs (overwritten by the original when most derived).
    VbPtr(b, kThis + lobby::kElementVbPtr, lobby::kVtorDispBase, 0);
    kit::Link(b, kThis + lobby::kElement, kVtables);
    // The pages' vtables (their constructors are stubs).
    for (const std::int32_t page : {lobby::kStatusPage, lobby::kMenuPage, lobby::kRoomPage, lobby::kChatPage,
                                    lobby::kGamePage, lobby::kPrivatePage, lobby::kSparePage}) {
        kit::Link(b, kThis + page, kVtables);
    }
    // The controls' vbptrs (their elements 0x54..0x60 bytes in).
    std::size_t table = 1;
    const auto give = [&](const auto& control) {
        VbPtr(b, reinterpret_cast<std::uintptr_t>(&control) - reinterpret_cast<std::uintptr_t>(b) + lobby::kVbPtr,
              0x50 + 4 * static_cast<std::int32_t>(r.Below(4)), table++);
    };
    const auto giveAll = [&](const auto&... controls) { (give(controls), ...); };
    const auto& d = *reinterpret_cast<const CLobbyDialog*>(b + kThis);
    giveAll(d.message_view, d.server_list, d.exit_button, d.zone_list, d.channel_list, d.create_group_button,
            d.room_game_list, d.room_message_button, d.chat_view, d.chat_edit, d.chat_send_button, d.player_list,
            d.hidden_button, d.private_chat_button, d.private_button, d.help_button, d.whisper_button,
            d.ignore_button, d.private_view0, d.private_view1, d.private_view2, d.game_list, d.game_message_button,
            d.none_button, d.all_button, d.group_list, d.info_view, d.next_button, d.previous_button,
            d.last_button);
    for (const auto& button : d.zone_buttons) {
        give(button);
    }
    for (const auto& button : d.filter_buttons) {
        give(button);
    }
    for (int k = 0; k < 3; ++k) {
        giveAll(d.private_edits[k], d.private_send_buttons[k], d.private_close_buttons[k]);
    }
    g_failLists = r.Chance(1, 8);
    g_optionMask = r.Next32();
    g_nullTexts = r.Chance(1, 3) ? r.Below(4) : 0;
}

int CompareConstruct(test::Context& ctx, LobbyConstructFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<lobby::kElementConstruct, 0>()
        .This<lobby::kGroupConstruct, 2>()
        .This<lobby::kImageConstruct, 2>()
        .This<lobby::kSurfaceConstruct, 1>()
        .This<lobby::kTextViewConstruct, 3>()
        .This<lobby::kListViewConstruct, 4>()
        .This<lobby::kTextButtonIdConstruct, 5>()
        .This<lobby::kStaticTextIdConstruct, 3>()
        .This<lobby::kImageButtonConstruct, 7>()
        .This<lobby::kAnimatedButtonConstruct, 7>()
        .This<lobby::kLobbyInit, 0>()
        .This<lobby::kGetLobbyPair, 2>()
        .This<lobby::kAddColumn, 4>()
        .This<lobby::kAddColumnText, 5>()
        .This<lobby::kColumnTooltip, 2>()
        .This<lobby::kAddLine, 2>()
        .This<lobby::kCellText, 2>()
        .This<lobby::kSetFormat, 1>()
        .This<lobby::kSetFontType, 1>()
        .This<lobby::kSetTooltip, 1>()
        .This<lobby::kSetMaxLength, 1>()
        .This<lobby::kSetMaxLines, 1>()
        .This<lobby::kGetLock, 0>()
        .This<lobby::kLockConstruct, 1>()
        .This<lobby::kLockDestroy, 0>()
        .This<lobby::kSetOptionMask, 1>()
        .This<lobby::kFinish, 0>();
    struct Patch {
        std::uint32_t address;
        const void* fake;
    };
    const Patch patches[] = {
        {lobby::kOperatorNew, reinterpret_cast<const void*>(&FakeNew)},
        {lobby::kOperatorDelete, reinterpret_cast<const void*>(&FakeDelete)},
        {lobby::kGuiImage, reinterpret_cast<const void*>(&FakeGuiImage)},
        {lobby::kTextAddress, reinterpret_cast<const void*>(&FakeTextAddress)},
        {lobby::kScaleRect, reinterpret_cast<const void*>(&FakeScale)},
        {lobby::kDialogConstruct, reinterpret_cast<const void*>(&FakeDialog)},
        {lobby::kEditConstruct, reinterpret_cast<const void*>(&FakeEdit)},
        {lobby::kListBoxConstruct, reinterpret_cast<const void*>(&FakeListBox)},
        {lobby::kTextButtonConstruct, reinterpret_cast<const void*>(&FakeTextButton)},
        {lobby::kStaticTextConstruct, reinterpret_cast<const void*>(&FakeStaticText)},
        {lobby::kSetStringMember, reinterpret_cast<const void*>(&FakeSetString)},
        {lobby::kSetCellText, reinterpret_cast<const void*>(&FakeSetCellText)},
        {lobby::kSetChecked, reinterpret_cast<const void*>(&FakeSetChecked)},
        {lobby::kLobbyValue68, reinterpret_cast<const void*>(&FakeLobbyValue)},
    };
    for (const Patch& p : patches) {
        test::PatchJump(p.address, p.fake);
    }
    static std::uint8_t buffer[kBytes];
    static std::uint8_t afterOriginal[kBytes];
    for (int i = 0; i < cases; ++i) {
        const std::uint64_t seed = ctx.rng().Next64();
        std::uint32_t owner = 0, mostDerived = 0;
        auto prepare = [&] {
            test::Rng fill(seed);
            fill.Fill(buffer, kBytes);
            Setup(fill, buffer);
            owner = fill.Next32();
            mostDerived = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
            g_heap.used = 0;
            g_listHeap.used = 0;
        };
        auto run = [&](LobbyConstructFn fn) {
            return kit::RunOn(buffer, nullptr, [&](std::uintptr_t base) {
                return static_cast<std::uint32_t>(fn(base + kThis, nullptr, base + kGraphicsAt, owner,
                                                     static_cast<std::uint32_t>(base + kSharedAt), mostDerived));
            });
        };
        prepare();
        const kit::Run a = run(Original_CLobbyDialog_Construct);
        std::memcpy(afterOriginal, buffer, kBytes);
        prepare();
        const kit::Run b = run(ours);
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT_EQ(a.calls.size(), b.calls.size()) ||
            !S3RE_EXPECT(a.calls == b.calls) || !S3RE_EXPECT_MEM_EQ(afterOriginal, buffer, kBytes)) {
            for (std::size_t k = 0; k < a.calls.size() && k < b.calls.size(); ++k) {
                if (!(a.calls[k] == b.calls[k])) {
                    ctx.Fail(__FILE__, __LINE__, "  first different call %u: %08x vs %08x", static_cast<unsigned>(k),
                             a.calls[k].callee, b.calls[k].callee);
                    break;
                }
            }
            ctx.Fail(__FILE__, __LINE__, "  CLobbyDialog case %d", i);
            break;
        }
    }
    for (auto it = std::rbegin(patches); it != std::rend(patches); ++it) {
        test::UnpatchJump(it->address);
    }
    return ctx.failures() - before;
}

// Wrong: the second filter reads bit 1 (the "obvious" order).
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uintptr_t graphics, std::uint32_t owner,
                                         std::uint32_t shared, std::uint32_t mostDerived) {
    CLobbyDialog_Construct(self, edx, graphics, owner, shared, mostDerived);
    auto* const dialog = reinterpret_cast<CLobbyDialog*>(self);
    dialog->filter_buttons[1].SetChecked((dialog->option_mask >> 1) & 1);
    return self;
}

}  // namespace

S3RE_TEST(LobbyDialogConstruct_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareConstruct(ctx, &CLobbyDialog_Construct, 200), 0);
}

S3RE_TEST(LobbyDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareConstruct(probe, &WrongConstruct, 50) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
