// Menus::priv::CGameSetupDialog::UpdateControls (0x00488dc0;
// Dirk\netdialogs.cpp, r20-part4). thiscall (), no arguments, no result
// (EAX left over).
//
// Fills the game setup dialog's controls from its fields (+0x3250 set
// meanwhile, so the controls' notifications don't read them back):
//   a local WCValOrderedVector<String> (capacity 10, step 5; 0x414510,
//     vtable 0x655440; EH state 0) and an iterator over the party setups'
//     names +0x3254 (0x499600, vtable 0x658118; state 1);
//   the dropdowns +0x400 / +0xad0 = +0x31d8 / +0x31dc, the check box
//     +0x1318 = +0x31e0;
//   the list emptied (resize 0x40a580(0), length 0), then filled by the team
//     setup +0x31b8: 0: the text 0x9008c without party setups (+0x32c8 = 0),
//     else the party setups' names; 1: the texts 0x9007f, 0x90080, 0x90081,
//     0x900ab; 2: 0x90082..0x90086 (each through two temporaries, EH
//     states 2..53, five per text); the variants dropdown +0x1b58 gets the
//     list (CDropdown::SetItems 0x4221d0);
//   the dropdowns +0x400, +0x14c8 (= +0x31b8), +0x1b58 (= +0x31bc) enabled
//     unless +0x31b4 (vtable slot 0); the up-downs +0x2270 (team count
//     +0x31c8), +0x24f8 (range 1 .. ceil(+0x31c0 / +0x31c8), value +0x31d0)
//     enabled unless +0x31b5, +0x2780 (range 0 .. +0x31d0, value +0x31d4)
//     unless +0x31b6; the edit +0x154 = +0x3240;
//   the team list +0x2a08: rebuilt (RemoveAllLines, a line of height 0x18
//     per team) when the team count differs from +0x31cc (then stored),
//     else only refilled: per team a frame cell, the up-down in column 1
//     (1 .. +0x31c0, value A[i] = +0x31e8) and in column 2 (B[i] = +0x3204
//     with the bounds by +0x31b7: A[i] .. A[i], or 0 .. A[i]; for the first
//     team one less: A[0]-1); the up-downs enabled unless +0x31b5 / +0x31b6
//     (the original inlines some of the vectors' index checks, the same as
//     0x428ee0);
//   the static texts +0x2ec = +0x3230 and +0x374 = the text 0x90047 if
//     +0x31b4 else 0x90048 (strings by value; states 54..59);
//   the check boxes +0x13ac = +0x31e2, +0x115c = !+0x31c4 && !+0x31e2,
//     +0x11f0 = +0x31c4 && !+0x31c5, +0x1284 = +0x31c5;
//   +0x3250 cleared, the iterator and the list destroyed (inline; state 60).
// The temporaries' allocator bytes are unwritten frame bytes (esp+0x12,
// +0x13); ours 0. Unwinding: funcinfo of 0x63e988 (61 states, below).

#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "watcom/vector_base.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/deleting_destructors.cpp
std::uintptr_t __fastcall ScalarDeletingDestructor_44e300(std::uintptr_t self, void*, std::uint32_t flags);
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
struct SkipListIterBase;
// watcom/bare_vectors.cpp
VectorBase* __fastcall VectorConstructor_414510(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);
// watcom/list_iterators.cpp
SkipListIterBase* __fastcall SkipListIterConstructor_499600(SkipListIterBase* self, void*, std::uint32_t dictionary);
std::uint32_t __fastcall SkipListIter_Increment(SkipListIterBase* self, void*);
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVector_InsertAt(PtrVector* self, void*, std::int32_t index, const msvc6::String* value);
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void*, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/menu_dialog_members.cpp
std::uint32_t __fastcall GameSetupDialog_TeamRow(std::uintptr_t, void*, std::uint32_t team);
// ui/string_dict_iter_value.cpp
msvc6::String* __fastcall StringDictIter_Value(std::uintptr_t self, void*, msvc6::String* result);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CListView_RemoveAllLines(std::uintptr_t self, void*);
// ui/ui_dropdown_text.cpp
std::uint32_t __fastcall CEditControl_SetText(std::uintptr_t self, void*, std::uint32_t text);
// ui/ui_list_items.cpp
std::uint32_t __fastcall CDropdown_SetItems(std::uintptr_t self, void*, std::uintptr_t items);
std::uint32_t __fastcall CDropdown_SetSelection(std::uintptr_t self, void*, std::uint32_t index);
// ui/ui_list_selection.cpp
std::uint32_t __fastcall CListView_GetCellUpDown(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column);
// ui/ui_list_view_cells.cpp
void __fastcall CListView_SetCellUpDown(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column,
                                        std::uint32_t minimum, std::uint32_t maximum, std::uint32_t value);
// ui/ui_list_view_lines.cpp
std::uint32_t __fastcall CListView_AddLine(std::uintptr_t self, void*, std::uint32_t height, std::uint32_t flag);
// ui/ui_list_view_setters.cpp
void __fastcall CListView_SetCellFrame(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t column,
                                       std::uint32_t a, std::uint32_t b, std::uint32_t c);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

namespace {

using msvc6::String;
using namespace ui::dialog;
using watcom::PtrVector;

constexpr std::uintptr_t kStringVectorConstruct = 0x00414510;  // WCValVector<String>(capacity, grow)
constexpr std::uintptr_t kStringVectorResize = 0x0040a580;     // WCValVector<String>::resize
constexpr std::uintptr_t kStringInsertAt = 0x004148a0;         // WCValOrderedVector<String>::insertAt
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorDestroy = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);    // ~WCValOrderedVector<String> (EH)
S3RE_CODE_CONSTANT std::uintptr_t kBareVectorDestroy = S3RE_CODE(0x00423a10, WCSkipNonTempBase_Destroy);      // ~WCBareVectorBase (EH)
constexpr std::uintptr_t kVectorNoOp = 0x0059f200;             // the empty error hook
constexpr std::uintptr_t kStringDestroyFlags = 0x0044e300;     // String's deleting destructor (flags)
constexpr std::uintptr_t kIterConstruct = 0x00499600;  // WCSkipListIterBase<...>(dict)
S3RE_CODE_CONSTANT std::uintptr_t kIterDestroy = S3RE_CODE(0x00499620, WCIterExcept_Destroy);    // ~WCIterExcept (EH)
constexpr std::uintptr_t kIterIncrement = 0x00499df0;  // WCSkipListIterBase::operator++
constexpr std::uintptr_t kIterValue = 0x00499e40;      // WCValSkipListDictIter<int, String>::value
constexpr std::uintptr_t kTextAddress = 0x005faaa0;    // CGraphicsData::TextAddress
constexpr std::uintptr_t kStringFromText = 0x00407a50;  // string(const char*, const allocator&)
constexpr std::uintptr_t kAssignCharsN = 0x004021c0;    // std::string::assign(const char*, n)
constexpr std::uintptr_t kStringErase = 0x00407b10;     // std::string::erase
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);   // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);  // std::string::_Tidy(true)
constexpr std::uintptr_t kSetSelection = 0x00422120;    // CDropdown::SetSelection
constexpr std::uintptr_t kSetItems = 0x004221d0;        // CDropdown::SetItems
S3RE_CODE_CONSTANT std::uintptr_t kSetChecked = S3RE_CODE(0x0041aa20, CButton_SetChecked);      // CButton::SetChecked
S3RE_CODE_CONSTANT std::uintptr_t kSetValue = S3RE_CODE(0x00422b90, CUpDown_SetValue);        // CUpDown::SetValue
S3RE_CODE_CONSTANT std::uintptr_t kSetRange = S3RE_CODE(0x00422bf0, CUpDown_SetRange);        // CUpDown::SetRange
constexpr std::uintptr_t kEditSetText = 0x00418b40;     // CEditControl::SetText
constexpr std::uintptr_t kStaticSetText = 0x0041c810;   // CStaticText::SetText (string by value)
constexpr std::uintptr_t kRemoveAllLines = 0x00423a70;  // CListView::RemoveAllLines
constexpr std::uintptr_t kAddLine = 0x004240f0;         // CListView::AddLine
constexpr std::uintptr_t kSetCellFrame = 0x00424ab0;    // CListView::SetCellFrame
constexpr std::uintptr_t kSetCellUpDown = 0x00424c70;   // CListView::SetCellUpDown
constexpr std::uintptr_t kGetCellUpDown = 0x00425030;   // CListView::GetCellUpDown
constexpr std::uintptr_t kTeamRow = 0x00488ab0;         // CGameSetupDialog::TeamRow

// The dialog.
constexpr std::size_t kGraphics = 0xc8;
constexpr std::size_t kEditName = 0x154;
constexpr std::size_t kStaticDescription = 0x2ec;
constexpr std::size_t kStaticTitle = 0x374;
constexpr std::size_t kDropdownA = 0x400;
constexpr std::size_t kDropdownB = 0xad0;
constexpr std::size_t kCheckOption = 0x1318;
constexpr std::size_t kCheck115c = 0x115c;
constexpr std::size_t kCheck11f0 = 0x11f0;
constexpr std::size_t kCheck1284 = 0x1284;
constexpr std::size_t kCheck13ac = 0x13ac;
constexpr std::size_t kTeamSetupDropdown = 0x14c8;
constexpr std::size_t kVariantDropdown = 0x1b58;
constexpr std::size_t kTeamCountUpDown = 0x2270;
constexpr std::size_t kUpDownA = 0x24f8;
constexpr std::size_t kUpDownB = 0x2780;
constexpr std::size_t kTeamList = 0x2a08;
constexpr std::size_t kLocked = 0x31b4;         // settings fixed (by the map or the host)
constexpr std::size_t kLockedB5 = 0x31b5;
constexpr std::size_t kLockedB6 = 0x31b6;
constexpr std::size_t kTeamFlag = 0x31b7;
constexpr std::size_t kTeamSetup = 0x31b8;
constexpr std::size_t kTeamVariant = 0x31bc;
constexpr std::size_t kTeamMax = 0x31c0;
constexpr std::size_t kFlagC4 = 0x31c4;
constexpr std::size_t kFlagC5 = 0x31c5;
constexpr std::size_t kTeamCount = 0x31c8;
constexpr std::size_t kShownTeamCount = 0x31cc;
constexpr std::size_t kValueA = 0x31d0;
constexpr std::size_t kValueB = 0x31d4;
constexpr std::size_t kSelectionA = 0x31d8;
constexpr std::size_t kSelectionB = 0x31dc;
constexpr std::size_t kOption = 0x31e0;
constexpr std::size_t kFlagE2 = 0x31e2;
constexpr std::size_t kVectorA = 0x31e8;
constexpr std::size_t kVectorB = 0x3204;
constexpr std::size_t kDescription = 0x3230;
constexpr std::size_t kName = 0x3240;
constexpr std::size_t kUpdating = 0x3250;
constexpr std::size_t kPartySetupNames = 0x3254;
constexpr std::size_t kPartySetups = 0x32c8;

constexpr std::uint32_t kTextFreeSetup = 0x9008c;  // raw-ok: text id
constexpr std::uint32_t kTextsSetup1[] = {0x9007f, 0x90080, 0x90081, 0x900ab};
constexpr std::uint32_t kTextsSetup2[] = {0x90082, 0x90083, 0x90084, 0x90085, 0x90086};
constexpr std::uint32_t kTextTitleLocked = 0x90047;  // raw-ok: text id
constexpr std::uint32_t kTextTitle = 0x90048;  // raw-ok: text id
constexpr std::uint32_t kFrameCell = 0x2000d;
constexpr std::uint32_t kLineHeight = 0x18;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::size_t kStringBytes = 0x10;

struct Words7 {
    std::uint32_t words[7];  // +8 data, +0x10 the destroyed count, +0x14 length
};
struct Iter {
    std::uint32_t words[5];
};

struct Frame {
    Words7 items;  // esp+0x60
    Iter iter;     // esp+0x4c
    String t1c, t2c, t3c;
    String* argument;  // esp+0x18: the string in SetText's argument area
    String argumentStorage;
};

enum Slot : std::uint8_t { kItems, kIter, kT1c, kT2c, kT3c, kArg };
struct FrameUnwind {
    int toState;
    Slot slot;
    std::uintptr_t destroy;
};
S3RE_CODE_CONSTANT std::uintptr_t D = kStringDestroy;
S3RE_CODE_CONSTANT std::uintptr_t T = kStringTidyFree;
// A text block's five states from `s`: t1c, the first and second
// temporaries, then t1c (destroyed, tidied).
#define S3RE_TEXT_BLOCK(s, first, second) \
    {1, kT1c, T}, {s, first, T}, {s + 1, second, T}, {1, kT1c, D}, { 1, kT1c, T }
S3RE_CODE_CONSTANT FrameUnwind kUnwind[] = {
    {-1, kItems, kStringVectorDestroy},  // 0
    {0, kIter, kIterDestroy},            // 1
    S3RE_TEXT_BLOCK(2, kT3c, kT2c),      // 2..6
    {1, kT2c, D}, {1, kT2c, T},          // 7, 8
    S3RE_TEXT_BLOCK(9, kT2c, kT3c),  S3RE_TEXT_BLOCK(14, kT2c, kT3c), S3RE_TEXT_BLOCK(19, kT2c, kT3c),
    S3RE_TEXT_BLOCK(24, kT2c, kT3c), S3RE_TEXT_BLOCK(29, kT2c, kT3c), S3RE_TEXT_BLOCK(34, kT2c, kT3c),
    S3RE_TEXT_BLOCK(39, kT2c, kT3c), S3RE_TEXT_BLOCK(44, kT2c, kT3c), S3RE_TEXT_BLOCK(49, kT2c, kT3c),
    {1, kArg, T}, {54, kT2c, T}, {55, kT1c, T},  // 54..56
    {1, kArg, T}, {57, kT2c, T}, {58, kT3c, T},  // 57..59
    {-1, kItems, kBareVectorDestroy},            // 60
};
#undef S3RE_TEXT_BLOCK
static_assert(sizeof(kUnwind) / sizeof(kUnwind[0]) == 61);

void* SlotAddress(Frame& f, Slot slot) {
    switch (slot) {
        case kItems: return &f.items;
        case kIter: return &f.iter;
        case kT1c: return &f.t1c;
        case kT2c: return &f.t2c;
        case kT3c: return &f.t3c;
        default: return f.argument;
    }
}

void UnwindFrame(Frame& f, int state) {
    while (state >= 0) {
        CallThis(kUnwind[state].destroy, SlotAddress(f, kUnwind[state].slot));
        state = kUnwind[state].toState;
    }
}

void EmptyTidy(String* s) {
    s->allocator = 0;
    msvc6::String_Tidy(s, nullptr, 0);
}

std::uint32_t Text(std::uintptr_t self, std::uint32_t id) {
    return CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Field(self, kGraphics), id, kAll);
}

// Slot 0 of a control: enables or disables it.
void Enable(std::uintptr_t control, bool enable) {
    CallVirtual(control, 0, static_cast<std::uint32_t>(enable ? 1 : 0));
}

// 0x488e83 and the like: the text `id` appended to the list (through
// t1c and two temporaries; states s .. s + 4).
void AppendText(std::uintptr_t self, Frame& f, volatile int& state, std::uint32_t id, int s, String* first,
                String* second) {
    const std::uint32_t text = Text(self, id);
    EmptyTidy(&f.t1c);
    state = s;
    if (text != 0) {
        const std::uint8_t allocator = 0;
        CallThis(S3RE_CALL(kStringFromText, msvc6::String_FromText), first, text, &allocator);
        state = s + 1;
        msvc6::String_FromSubstr(second, nullptr, first, 0, kAll, &allocator);
        state = s + 2;
        msvc6::String_AssignSubstr(&f.t1c, nullptr, second, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(second, nullptr, 1);
        msvc6::String_Tidy(first, nullptr, 1);
    }
    state = s + 3;
    CallThis(S3RE_CALL(kStringInsertAt, watcom::StringVector_InsertAt), &f.items, f.items.words[5], &f.t1c);
    state = s + 4;
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.t1c, 0, msvc6::detail::Npos());
    state = 1;
    msvc6::String_Tidy(&f.t1c, nullptr, 1);
}

// 0x488e65: the list of the team setup's variants.
void FillVariants(std::uintptr_t self, Frame& f, volatile int& state) {
    const std::uint32_t setup = Field(self, kTeamSetup);
    if (setup == 0) {
        if (Field(self, kPartySetups) == 0) {
            AppendText(self, f, state, kTextFreeSetup, 2, &f.t3c, &f.t2c);
            return;
        }
        // 0x488f55: the party setups' names.
        while (CallThis(S3RE_CALL(kIterIncrement, watcom::SkipListIter_Increment), &f.iter) != 0) {
            const std::uint32_t name = CallThis(S3RE_CALL(kIterValue, StringDictIter_Value), &f.iter, &f.t2c);
            state = 7;
            CallThis(S3RE_CALL(kStringInsertAt, watcom::StringVector_InsertAt), &f.items, f.items.words[5], name);
            state = 8;
            CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.t2c, 0, msvc6::detail::Npos());
            state = 1;
            msvc6::String_Tidy(&f.t2c, nullptr, 1);
        }
    } else if (setup == 1) {
        int s = 9;
        for (const std::uint32_t id : kTextsSetup1) {
            AppendText(self, f, state, id, s, &f.t2c, &f.t3c);
            s += 5;
        }
    } else if (setup == 2) {
        int s = 29;
        for (const std::uint32_t id : kTextsSetup2) {
            AppendText(self, f, state, id, s, &f.t2c, &f.t3c);
            s += 5;
        }
    }
}

std::uint32_t Row(std::uintptr_t self, std::int32_t team) {
    return CallThis(S3RE_CALL(kTeamRow, GameSetupDialog_TeamRow), self, team);
}

std::uint32_t VectorAt(std::uintptr_t self, std::size_t vector, std::int32_t index) {
    return watcom::PtrVector_At(reinterpret_cast<PtrVector*>(self + vector), index);
}

// The address of an entry, after the index check (read later: the original
// reads column 2's entries only after all its index checks).
const std::uint32_t* EntryAddress(std::uintptr_t self, std::size_t vector, std::int32_t index) {
    auto* v = reinterpret_cast<PtrVector*>(self + vector);
    const std::uint32_t i = watcom::PtrVector_Index(v, nullptr, index);
    return reinterpret_cast<const std::uint32_t*>(reinterpret_cast<std::uintptr_t>(v->data) + 4u * i);
}

// 0x48988d / 0x489a80: one team's cells.
void FillTeamRow(std::uintptr_t self, std::int32_t team, bool addLine) {
    const std::uintptr_t list = self + kTeamList;
    if (addLine) {
        CallThis(S3RE_CALL(kAddLine, CListView_AddLine), list, kLineHeight, 0u);
    }
    CallThis(S3RE_CALL(kSetCellFrame, CListView_SetCellFrame), list, Row(self, team), 0u, kFrameCell,
             static_cast<std::uint32_t>(team * 2), 0u);
    const std::uint32_t a = VectorAt(self, kVectorA, team);
    CallThis(S3RE_CALL(kSetCellUpDown, CListView_SetCellUpDown), list, Row(self, team), 1u, 1u, Field(self, kTeamMax),
             a);
    Enable(CallThis(S3RE_CALL(kGetCellUpDown, CListView_GetCellUpDown), list, Row(self, team), 1u),
           Byte(self, kLockedB5) == 0);

    // Column 2: B[i] within (A[i] .. A[i]) or (0 .. A[i]); the first team's
    // bounds one less.
    const bool flag = Byte(self, kTeamFlag) != 0;
    const std::uint32_t less = team == 0 ? 1 : 0;
    const std::uint32_t* b = EntryAddress(self, kVectorB, team);
    const std::uint32_t* highAt = EntryAddress(self, kVectorA, team);
    const std::uint32_t* lowAt = flag ? EntryAddress(self, kVectorA, team) : nullptr;
    const std::uint32_t bValue = *b;
    const std::uint32_t high = *highAt - less;
    const std::uint32_t low = flag ? *lowAt - less : 0;
    CallThis(S3RE_CALL(kSetCellUpDown, CListView_SetCellUpDown), list, Row(self, team), 2u, low, high, bValue);
    Enable(CallThis(S3RE_CALL(kGetCellUpDown, CListView_GetCellUpDown), list, Row(self, team), 2u),
           Byte(self, kLockedB6) == 0);
}

// 0x489e7f / 0x489eb4: a static text set from a string (argument built in
// place; the callee owns it).
void SetStatic(std::uintptr_t control, const String& text) {
    S3RE_CALL(kStaticSetText, CStaticText_SetText)(reinterpret_cast<ui::CStaticText*>(control), nullptr, text);
}

void SetTitle(std::uintptr_t self, Frame& f, volatile int& state) {
    const bool locked = Byte(self, kLocked) != 0;
    const std::uint32_t text = Text(self, locked ? kTextTitleLocked : kTextTitle);
    f.argument = &f.argumentStorage;
    EmptyTidy(f.argument);
    const char* chars = reinterpret_cast<const char*>(text);
    if (locked) {
        state = 54;
        if (text != 0) {
            EmptyTidy(&f.t2c);
            CallThis(S3RE_CALL(kAssignCharsN, msvc6::String_AssignChars), &f.t2c, chars,
                     static_cast<std::uint32_t>(std::strlen(chars)));
            state = 55;
            EmptyTidy(&f.t1c);
            msvc6::String_AssignSubstr(&f.t1c, nullptr, &f.t2c, 0, kAll);
            state = 56;
            msvc6::String_AssignSubstr(f.argument, nullptr, &f.t1c, 0, msvc6::detail::Npos());
            msvc6::String_Tidy(&f.t1c, nullptr, 1);
            msvc6::String_Tidy(&f.t2c, nullptr, 1);
        }
    } else {
        state = 57;
        if (text != 0) {
            EmptyTidy(&f.t2c);
            CallThis(S3RE_CALL(kAssignCharsN, msvc6::String_AssignChars), &f.t2c, chars,
                     static_cast<std::uint32_t>(std::strlen(chars)));
            state = 58;
            const std::uint8_t allocator = 0;
            msvc6::String_FromSubstr(&f.t3c, nullptr, &f.t2c, 0, kAll, &allocator);
            state = 59;
            msvc6::String_AssignSubstr(f.argument, nullptr, &f.t3c, 0, msvc6::detail::Npos());
            msvc6::String_Tidy(&f.t3c, nullptr, 1);
            msvc6::String_Tidy(&f.t2c, nullptr, 1);
        }
    }
    state = 1;
    SetStatic(self + kStaticTitle, *f.argument);
}

void SetChecked(std::uintptr_t self, std::size_t box, bool checked) {
    CallThis(kSetChecked, self + box, static_cast<std::uint32_t>(checked ? 1 : 0));
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_UpdateControls(std::uintptr_t self, void* edx);
using UpdateControlsFn = decltype(&CGameSetupDialog_UpdateControls);

S3RE_HOOK(0x00488dc0, CGameSetupDialog_UpdateControls, UpdateControlsFn, Original_CGameSetupDialog_UpdateControls,
          CGameSetupDialog_UpdateControls);

// Purpose: Shows the game setup dialog's settings in its controls: the
// team setup and its variants, the team count and team sizes, the per-team
// table, the texts and the check boxes; controls the map or the host fixed
// are disabled.
std::uint32_t __fastcall CGameSetupDialog_UpdateControls(std::uintptr_t self, void*) {
    Frame f;
    std::memset(static_cast<void*>(&f), 0, sizeof(f));
    volatile int state = -1;
    __try {
        CallThis(S3RE_CALL(kStringVectorConstruct, watcom::VectorConstructor_414510), &f.items, kListCapacity,
                 kListGrow);
        f.items.words[0] = vtables::kWCValOrderedVector_String;
        state = 0;
        CallThis(S3RE_CALL(kIterConstruct, watcom::SkipListIterConstructor_499600), &f.iter, self + kPartySetupNames);
        f.iter.words[0] = vtables::kStringDictIter;
        state = 1;
        Byte(self, kUpdating) = 1;
        CallThis(S3RE_CALL(kSetSelection, CDropdown_SetSelection), self + kDropdownA, Field(self, kSelectionA));
        CallThis(S3RE_CALL(kSetSelection, CDropdown_SetSelection), self + kDropdownB, Field(self, kSelectionB));
        CallThis(kSetChecked, self + kCheckOption, static_cast<std::uint32_t>(Byte(self, kOption)));
        CallThis(S3RE_CALL(kStringVectorResize, watcom::StringVector_Resize), &f.items, 0u);
        f.items.words[5] = 0;
        FillVariants(self, f, state);

        // 0x48973e: the dropdowns and up-downs.
        const bool locked = Byte(self, kLocked) != 0;
        CallThis(S3RE_CALL(kSetItems, CDropdown_SetItems), self + kVariantDropdown, &f.items);
        Enable(self + kDropdownA, !locked);
        CallThis(S3RE_CALL(kSetSelection, CDropdown_SetSelection), self + kTeamSetupDropdown, Field(self, kTeamSetup));
        Enable(self + kTeamSetupDropdown, Byte(self, kLocked) == 0);
        CallThis(S3RE_CALL(kSetSelection, CDropdown_SetSelection), self + kVariantDropdown, Field(self, kTeamVariant));
        Enable(self + kVariantDropdown, Byte(self, kLocked) == 0);
        CallThis(kSetValue, self + kTeamCountUpDown, Field(self, kTeamCount));
        Enable(self + kTeamCountUpDown, Byte(self, kLockedB5) == 0);
        const std::int32_t count = Int(self, kTeamCount);
        const auto rounded = static_cast<std::int32_t>(Field(self, kTeamCount) + Field(self, kTeamMax) - 1u);
        const std::int32_t perTeam = rounded / count;  // idiv
        CallThis(kSetRange, self + kUpDownA, 1u, static_cast<std::uint32_t>(perTeam));
        CallThis(kSetValue, self + kUpDownA, Field(self, kValueA));
        Enable(self + kUpDownA, Byte(self, kLockedB5) == 0);
        CallThis(kSetRange, self + kUpDownB, 0u, Field(self, kValueA));
        CallThis(kSetValue, self + kUpDownB, Field(self, kValueB));
        Enable(self + kUpDownB, Byte(self, kLockedB6) == 0);
        CallThis(S3RE_CALL(kEditSetText, CEditControl_SetText), self + kEditName, self + kName);

        // 0x48985a: the team list.
        const bool rebuild = Field(self, kTeamCount) != Field(self, kShownTeamCount);
        if (rebuild) {
            Field(self, kShownTeamCount) = Field(self, kTeamCount);
            CallThis(S3RE_CALL(kRemoveAllLines, CListView_RemoveAllLines), self + kTeamList);
        }
        for (std::int32_t team = 0; team < Int(self, kTeamCount); ++team) {
            FillTeamRow(self, team, rebuild);
        }

        // 0x489e7f: the texts.
        f.argument = &f.argumentStorage;
        EmptyTidy(f.argument);
        msvc6::String_AssignSubstr(f.argument, nullptr, reinterpret_cast<String*>(self + kDescription), 0, kAll);
        SetStatic(self + kStaticDescription, *f.argument);
        SetTitle(self, f, state);

        // 0x48a053: the check boxes.
        const bool c4 = Byte(self, kFlagC4) != 0;
        CallThis(kSetChecked, self + kCheck13ac, static_cast<std::uint32_t>(Byte(self, kFlagE2)));
        SetChecked(self, kCheck115c, !c4 && Byte(self, kFlagE2) == 0);
        SetChecked(self, kCheck11f0, Byte(self, kFlagC4) != 0 && Byte(self, kFlagC5) == 0);
        CallThis(kSetChecked, self + kCheck1284, static_cast<std::uint32_t>(Byte(self, kFlagC5)));
        Byte(self, kUpdating) = 0;

        // 0x48a0d0: the iterator and the list destroyed (inline).
        f.iter.words[0] = vtables::kWCIterExcept;
        f.items.words[0] = vtables::kWCBareVectorBase_String;
        state = 60;
        if (f.items.words[2] != 0) {
            CallThis(S3RE_CALL(kVectorNoOp, NoOp), &f.items);
            for (std::int32_t i = 0; i < static_cast<std::int32_t>(f.items.words[4]); ++i) {
                CallThis(S3RE_CALL(kStringDestroyFlags, msvc6::ScalarDeletingDestructor_44e300),
                         f.items.words[2] + static_cast<std::uint32_t>(i) * kStringBytes, 0u);
            }
            CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), f.items.words[2]);
        }
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(f, state);
        }
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog's fields,
// its two team vectors (blocks in the scene) and its strings in the scene;
// the controls' members, TextAddress and the iterator's ++ / value
// recording stubs (value makes a short string; SetItems records the list's
// strings by contents, SetText its argument; the bool arguments by their low
// byte); the controls' slot 0 and the vectors' "length changed" slot 1 a
// recording vtable; the string and vector functions run for real. One case
// in four makes the n-th stub throw; sometimes the list's or a team
// vector's block allocation fails.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;  // fields to +0x32cc: scene 0x33cc
constexpr std::size_t kBlockA = 0x3600;
constexpr std::size_t kBlockB = 0x3700;
constexpr std::size_t kTexts = 0x3800;  // 8 texts of 0x40
constexpr std::size_t kCellUpDown = 0x3e00;
constexpr std::uint32_t kEnableId = 0x0e0a0000;
constexpr std::uint32_t kLengthChangedId = 0x0e0a0004;

std::uint32_t Addr(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

std::uint32_t __fastcall EnableStub(std::uint32_t self, void*, std::uint32_t enable) {
    const std::uint32_t values[1] = {enable & 0xff};
    return dt::LogCall(kEnableId, self, values, 1);
}
std::uint32_t __fastcall LengthChangedStub(std::uint32_t self, void*, std::uint32_t argument) {
    const std::uint32_t values[1] = {argument};
    return dt::LogCall(kLengthChangedId, self, values, 1);
}
const void* const g_testVtable[2] = {reinterpret_cast<const void*>(&EnableStub),
                                     reinterpret_cast<const void*>(&LengthChangedStub)};

std::uint32_t __fastcall SetCheckedStub(std::uint32_t self, void*, std::uint32_t checked) {
    const std::uint32_t values[1] = {checked & 0xff};
    return dt::LogCall(static_cast<std::uint32_t>(kSetChecked), self, values, 1);
}

std::uint32_t __fastcall SetItemsStub(std::uint32_t self, void*, std::uint32_t list) {
    const auto* items = reinterpret_cast<const Words7*>(static_cast<std::uintptr_t>(list));
    std::uint32_t values[17] = {items->words[5]};
    int count = 1;
    for (std::uint32_t i = 0; i < items->words[5] && i < 16 && items->words[2] != 0; ++i) {
        values[count++] = dt::StringContents(items->words[2] + i * static_cast<std::uint32_t>(kStringBytes));
    }
    return dt::LogCall(static_cast<std::uint32_t>(kSetItems), self, values, count);
}

std::uint32_t __fastcall SetTextStub(std::uint32_t self, void*, String argument) {
    const std::uint32_t values[1] = {dt::StringContents(Addr(&argument))};
    const std::uint32_t eax = dt::LogCall(static_cast<std::uint32_t>(kStaticSetText), self, values, 1);
    msvc6::String_Destroy(&argument, nullptr);
    return eax;
}

std::uint32_t __fastcall IterValueStub(std::uint32_t self, void*, std::uint32_t result) {
    const std::uint32_t values[1] = {result};
    dt::LogCall(static_cast<std::uint32_t>(kIterValue), self, values, 1);
    test::Rng& rng = scene::Current().rng;
    char text[12];
    const std::uint32_t length = 3 + rng.Below(7);  // never a 4-byte block (failSize)
    for (std::uint32_t i = 0; i < length; ++i) {
        text[i] = static_cast<char>('a' + rng.Below(26));
    }
    auto* s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(result));
    std::memset(static_cast<void*>(s), 0, sizeof(String));
    msvc6::String_AssignChars(s, nullptr, text, length);
    return result;
}

void PutVector(test::Rng& fill, std::size_t at, std::size_t block) {
    scene::Put32(at, Addr(g_testVtable));
    const std::uint32_t capacity = fill.Below(6);
    scene::Put32(at + 8, fill.Chance(1, 8) ? 0 : scene::SceneAt(block));
    scene::Put32(at + 0xc, capacity);
    scene::Put32(at + 0x10, fill.Below(capacity + 1));
    scene::Put32(at + 0x14, fill.Chance(1, 10) ? 0x80000000u + fill.Below(4) : fill.Below(capacity + 1));
    scene::Put32(at + 0x18, fill.Below(4));
}

void Compare(test::Context& ctx, UpdateControlsFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kTextAddress, 2>()
        .This<kSetSelection, 1>()
        .This<kSetValue, 1>()
        .This<kSetRange, 2>()
        .This<kEditSetText, 1>()
        .This<kRemoveAllLines, 0>()
        .This<kAddLine, 2>()
        .This<kSetCellFrame, 5>()
        .This<kSetCellUpDown, 5>()
        .This<kGetCellUpDown, 2>()
        .This<kIterIncrement, 0>()
        .Custom(kIterValue, reinterpret_cast<const void*>(&IterValueStub))
        .Custom(kSetChecked, reinterpret_cast<const void*>(&SetCheckedStub))
        .Custom(kSetItems, reinterpret_cast<const void*>(&SetItemsStub))
        .Custom(kStaticSetText, reinterpret_cast<const void*>(&SetTextStub));
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kIterValue), 1u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kTextAddress) {
            *eax = rng.Chance(1, 8) ? 0 : scene::SceneAt(kTexts + (args[0] & 7) * 0x40);
        } else if (id == kIterIncrement) {
            *eax = rng.Chance(7, 8) ? (rng.Next32() | 1) : 0;
        } else if (id == kGetCellUpDown) {
            *eax = scene::SceneAt(kCellUpDown);
        }
        return true;
    };

    static std::uint8_t initial[scene::kSceneBytes];
    const std::size_t controls[] = {kDropdownA,  kTeamSetupDropdown, kVariantDropdown, kTeamCountUpDown,
                                    kUpDownA,    kUpDownB};
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        for (const std::size_t c : controls) {
            scene::Put32(kThis + c, Addr(g_testVtable));
        }
        scene::Put32(kCellUpDown, Addr(g_testVtable));
        for (std::size_t t = 0; t < 8; ++t) {
            scene::PutText(fill, kTexts + t * 0x40);
        }
        scene::Put32(kThis + kGraphics, scene::SceneAt(0x3f00));
        scene::Put32(kThis + kTeamSetup, fill.Chance(1, 10) ? fill.Next32() : fill.Below(3));
        scene::Put32(kThis + kPartySetups, fill.Chance(1, 2) ? 0 : fill.Next32() | 1);
        const std::uint32_t count = fill.Chance(1, 10) ? 0x80000000u | fill.Next32() : 1 + fill.Below(8);
        scene::Put32(kThis + kTeamCount, count);
        scene::Put32(kThis + kShownTeamCount, fill.Chance(1, 2) ? count : fill.Below(9));
        scene::Put32(kThis + kTeamMax, fill.Below(9));
        PutVector(fill, kThis + kVectorA, kBlockA);
        PutVector(fill, kThis + kVectorB, kBlockB);
        for (const std::size_t flag : {kLocked, kLockedB5, kLockedB6, kTeamFlag, kFlagC4, kFlagC5, kFlagE2}) {
            s[kThis + flag] = fill.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + fill.Below(255));
        }
        scene::PutRandomString(fill, kThis + kDescription, 0x3c00);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(60)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const std::uint32_t failSizes[] = {0, 0, 0, 0, 0, 0, kListCapacity * kStringBytes, 4};
        options.failSize = failSizes[fill.Below(8)];
        const scene::Result a = dt::RunCase(initial, options, throwAt,
                                            [&] { return Original_CGameSetupDialog_UpdateControls(self, nullptr); });
        const scene::Result b = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr); });
        if (!scene::Same(ctx, a, b, 0, "UpdateControls", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().outputArgs.clear();
}

// Wrong: the first team's bounds not lowered.
std::uint32_t __fastcall WrongUpdateControls(std::uintptr_t self, void* edx) {
    if (Int(self, kTeamCount) > 0 && Byte(self, kTeamFlag) != 0) {
        Byte(self, kTeamFlag) = 0;
        CGameSetupDialog_UpdateControls(self, edx);
        Byte(self, kTeamFlag) = 1;
        return 0;
    }
    return CGameSetupDialog_UpdateControls(self, edx);
}

}  // namespace

S3RE_TEST(GameSetupUpdateControls_MatchOriginal) {
    Compare(ctx, &CGameSetupDialog_UpdateControls, 3000);
}

S3RE_TEST(GameSetupUpdateControls_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongUpdateControls, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
