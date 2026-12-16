// Menus::priv::CMapSelectDialog::CMapSelectDialog (0x0047fea0;
// Dirk\netdialogs.cpp, round c2). thiscall (graphics, owner, showSavedTab,
// mostDerived) ret 0x10. EAX = this. Created by CGameSetupDialog::OnChooseMap
// 0x4878b0: the "other maps" dialog with the map type tabs, the map list, the
// random-map settings and the saved-game info.
//
//   most derived: vbptrs +4 = 0x658000, +0x3c = 0x657ff8, the virtual base
//     CScreenElement() 0x415610 at +0x269c;
//   CDialog(ScaleBy4(25, 25, 175, 125), background GuiImagePointer(0x2000c)
//     0x5fac70, not most derived) 0x427850; +0xc0 owner, +0xc4 graphics;
//   the map type tabs, CTextButtons 0x41b640 (&rect, id, 1, 0x20003, 1) at
//     +0xc8 (30, 30, 60, 36) 0x90033 (random), +0x15c 0x9001c, +0x1f0
//     0x9001d, +0x284 0x9001e, +0x318 0x90129 (saved), each 6 lower;
//   +0x3ac Cancel (115, 114, 140, 120) 0x9007b and +0x440 OK (145, 114, 170,
//     120) 0x9007a (&rect, id, 0, 0x20001, 1);
//   +0x4d8 the map list CListBox 0x41ea20 (rect by value, 0, 1) (30, 61, 60,
//     110);
//   the random-map page: +0x93c CScreenGroup 0x416c70 (&rect, 1) (65, 30,
//     170, 110); captions CStaticText_textId 0x41c680 (&rect, id, 0x24)
//     +0x9dc 0x9008d (70, 35, 100, 41), +0x10ac 0x9008e (70, 55, ...),
//     +0x177c 0x9008f (70, 45, ...), +0x1e4c 0x90096 (70, 65, ...);
//     CDropdowns 0x421c90 (&rect, 1) +0xa20 (105, 35, 145, 41) (size),
//     +0x10f0 (105, 55, ...), +0x17c0 (105, 45, ...); the seed edit +0x1e90
//     CEditControl 0x418820 (rect by value, string "" by value, 1) (105, 65,
//     145, 71);
//   the saved-game page: +0x1f20 CScreenGroup (65, 30, 170, 110); captions
//     +0x1fc0 0x9012b (70, 35, ...), +0x2048 0x9012c (70, 45, ...), +0x20d0
//     0x9012d (70, 55, ...); text lines CStaticText(&rect, const string& "",
//     0x24) 0x41c3e0 +0x2004 (105, 35, 145, 41), +0x208c (105, 45, 145, 51);
//     the player list CListBox +0x2118 (105, 55, 145, 101);
//   two WCValOrderedVector<String> members +0x257c, +0x2598 (bare base
//     0x428c10(10), length 0, grow 5, vtable 0x655440);
//   member functors {vtable, this, member, 0, 0}: +0x25b8 OnTabButton
//     0x482fb0, +0x25d0 OnOk 0x482c30, +0x25e8 OnCancel 0x482c10 (vtable
//     0x657ff4), +0x2600 OnMapSelected 0x4833a0 (vtable 0x657fec);
//   +0x2618 map type 0, +0x261c directory "" (through two temporaries),
//     +0x262c name (empty), +0x263c = 0, +0x2640 a string (empty), +0x2650
//     map file, +0x2654 = 0, +0x2690 = 0;
//   the vtables (+0 0x657fe4, +0x38 0x657fd8, the element 0x657f54), the
//     vtordisp (displacement - 0x2698);
//   +0x2650 = new Dirk::CMapFile(0) (0x134 bytes, 0x4a5a70), ASSERT "lpMap"
//     (line 2033, Win32::ThrowOutOfMemory 0x610960) when it is null;
//   actions: the tabs' +0x38 = &functor 0x25b8, Cancel's = 0x25e8, OK's =
//     0x25d0, the list's +0xb4 = 0x2600; element slot 6 (1) of the list,
//     the random page and the seed edit; the random page's children (its
//     vtable slot 0): combo 0x17c0, caption 0x177c, combo 0xa20, caption
//     0x9dc;
//   the random-map chunk defaults: seed = rand() 0x61f802 at +0x268c, map
//     size 0x180 at +0x2680, +0x2684 = +0x2688 = 0; the seed as "%i"
//     (sprintf 0x61f27e) into the seed edit (SetText 0x418b40);
//   slot 6 (1) of the saved page and the player list; its children: list
//     0x2118, 0x20d0, 0x208c, 0x2048, 0x2004, 0x1fc0;
//   a local WCValOrderedVector<String> (bare 0x428c10(10), grow 5) filled
//     (insertAt 0x4148a0) and handed to CDropdown::SetItems 0x4221d0 three
//     times, emptied (resize 0x40a580(0), length 0) before each: texts
//     g_randomMapSymmetryTexts (0x90090..0x90093) -> +0x17c0; text 0x90094 ->
//     +0x10f0; the sizes 384..768 step 64 as "%i" -> +0xa20;
//   AddChild 0x416f10 on the dialog's group: OK, Cancel, the list, the tabs
//     0xc8, 0x15c, 0x284, 0x1f0 and, with showSavedTab, 0x318;
//   SetCancelButton(Cancel) 0x427930, FillMapList 0x4821a0,
//   UpdateMapTypeTabs 0x482d00; the local vector destroyed inline (vtable
//   0x655454, the no-op 0x59f200, each entry erase 0x407b10 + _Tidy(true),
//   operator delete).
//
// Differences from the original (docs/todo/known-differences.md): every
// string the original builds here (locals, temporaries and the members
// +0x261c, +0x262c, +0x2640) takes its allocator byte from an uninitialized
// stack byte (ours 0; never read); the EH unwinding (funcinfo of the
// handler 0x63d6bb, 86 states) of a throwing callee is not mirrored: when a
// callee throws, the members built so far are not destroyed (the only
// throw expected in practice is the out-of-memory ASSERT, which the game
// treats as fatal).

#include "game/fileformats/map_file.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/dialog_builder.h"
#include "watcom/ptr_vector.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_scene_stubs.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace s3re::game {
void NoOp();  // ai/ai_constant_slots.cpp
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/ui_control_constructors.cpp
s3re::game::ui::CDialog* __fastcall CDialog_Construct(s3re::game::ui::CDialog* self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
// ui/ui_text_control_constructors.cpp
s3re::game::ui::CEditControl* __fastcall CEditControl_Construct(s3re::game::ui::CEditControl* self, void*, RECT rect, msvc6::String text,
                                                 std::uint32_t mostDerived);
s3re::game::ui::CListBox* __fastcall CListBox_Construct(s3re::game::ui::CListBox* self, void*, RECT rect, std::uint32_t flags,
                                             std::uint32_t mostDerived);
}  // namespace s3re::game

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
VectorBase* __fastcall BareVectorConstructor_428c10(VectorBase* self, void*, std::uint32_t capacity);  // bare_vectors.cpp
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void*, std::uint32_t n);  // string_vector.cpp
std::uint32_t __fastcall StringVector_InsertAt(PtrVector* self, void*, std::int32_t index, const msvc6::String* value);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
void __cdecl Crt_sprintf();
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/crt_random.cpp
std::uint32_t __cdecl Crt_rand();
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

using msvc6::String;

namespace msd {
S3RE_CODE_CONSTANT std::uint32_t kBareStringVector = S3RE_CODE(0x00428c10, BareVectorConstructor_428c10);   // WCBareVectorBase<String>(capacity)
S3RE_CODE_CONSTANT std::uint32_t kStringVectorResize = S3RE_CODE(0x0040a580, StringVector_Resize);  // WCValVector<String>::resize
S3RE_CODE_CONSTANT std::uint32_t kStringInsertAt = S3RE_CODE(0x004148a0, StringVector_InsertAt);     // WCValOrderedVector<String>::insertAt
S3RE_CODE_CONSTANT std::uint32_t kVectorNoOp = S3RE_CODE(0x0059f200, NoOp);         // the empty error hook
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
constexpr std::uint32_t kThrowOutOfMemory = 0x00610960;   // Win32::ThrowOutOfMemory (fastcall name, file; line)
constexpr std::uint32_t kRand = 0x0061f802;               // the CRT's rand
constexpr std::uint32_t kSprintf = 0x0061f27e;            // the CRT's sprintf
S3RE_CODE_CONSTANT std::uint32_t kOnTabButton = S3RE_CODE(0x00482fb0, CMapSelectDialog_OnTabButton);
S3RE_CODE_CONSTANT std::uint32_t kOnOk = S3RE_CODE(0x00482c30, CMapSelectDialog_OnOk);
S3RE_CODE_CONSTANT std::uint32_t kOnCancel = S3RE_CODE(0x00482c10, CMapSelectDialog_OnCancel);
S3RE_CODE_CONSTANT std::uint32_t kOnMapSelected = S3RE_CODE(0x004833a0, CMapSelectDialog_OnMapSelected);
constexpr std::uint32_t kTabIds[] = {0x90033, 0x9001c, 0x9001d, 0x9001e, 0x90129};
constexpr std::uint32_t kBackground = 0x2000c;
constexpr std::uint32_t kTabStyle = 0x20003;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kCombo2Text = 0x90094;  // raw-ok: a text id, not a world offset
constexpr std::uint32_t kAllChars = 0xffffffffu;
constexpr std::int32_t kLineNewMap = 2033;
constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;
constexpr std::int32_t kMinMapSize = 384;
constexpr std::int32_t kMaxMapSize = 768;
constexpr std::int32_t kMapSizeStep = 64;
}  // namespace msd

using build::Address;
using build::Layout;
using watcom::VectorBase;

using SprintfFn = int(__cdecl*)(char* buffer, const char* format, ...);

// A WCValOrderedVector<String>: the bare base (capacity 10), length 0,
// grow 5, the vtable (0x4806a5.., 0x4808b3..).
void ConstructStringVector(VectorBase* vector) {
    S3RE_CALL(msd::kBareStringVector, watcom::BareVectorConstructor_428c10)(vector, nullptr, msd::kVectorCapacity);
    vector->length = 0;
    vector->grow = msd::kVectorGrow;
    vector->vtable = vtables::kWCValOrderedVector_String;
}

void EmptyStringVector(VectorBase* vector) {
    S3RE_CALL(msd::kStringVectorResize, watcom::StringVector_Resize)(reinterpret_cast<watcom::PtrVector*>(vector),
                                                                     nullptr, 0);
    vector->length = 0;
}

// The string `s` (allocator byte `allocator`) from `text`: _Tidy, then
// (when there is a text) through two temporaries: assign(text, n), a copy of
// it (assign(x, 0, -1)), s.assign(copy, 0, npos); the copy, then the first
// destroyed with _Tidy(true). `viaSubstrConstructor`: the copy is built by
// string(x, 0, -1, allocator) 0x4078a0 instead (0x48054d).
void StringFromText(String* s, const char* text, std::uint8_t allocator, bool viaSubstrConstructor = false) {
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
    if (text == nullptr) {
        return;
    }
    String first;
    first.allocator = allocator;
    msvc6::String_Tidy(&first, nullptr, 0);
    msvc6::String_AssignChars(&first, nullptr, text, msvc6::detail::Length(text));
    String second;
    if (viaSubstrConstructor) {
        msvc6::String_FromSubstr(&second, nullptr, &first, 0, msd::kAllChars, &allocator);
    } else {
        second.allocator = allocator;
        msvc6::String_Tidy(&second, nullptr, 0);
        msvc6::String_AssignSubstr(&second, nullptr, &first, 0, msd::kAllChars);
    }
    msvc6::String_AssignSubstr(s, nullptr, &second, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&second, nullptr, 1);
    msvc6::String_Tidy(&first, nullptr, 1);
}

// A string destroyed as erase(0, npos) 0x407b10 then the inline _Tidy(true).
void EraseAndTidy(String* s) {
    msvc6::String_Erase(s, nullptr, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// One entry appended: `text` through StringFromText, insertAt(length), the
// local destroyed (~string inlined).
void AppendText(VectorBase* items, const char* text, std::uint8_t allocator) {
    String s;
    StringFromText(&s, text, allocator);
    S3RE_CALL(msd::kStringInsertAt, watcom::StringVector_InsertAt)(
        reinterpret_cast<watcom::PtrVector*>(items), nullptr, static_cast<std::int32_t>(items->length), &s);
    msvc6::String_Destroy(&s, nullptr);
}

const char* TextAddress(CMapSelectDialog* dialog, std::uint32_t id) {
    return build::As<const char>(dialog->graphics->TextAddress(id, msd::kAllChars));
}

// 0x47ff55..0x4806a0: the controls.
void ConstructControls(CMapSelectDialog* dialog, Layout* layout, std::uint8_t allocator) {
    CTextButton* const tabs[] = {&dialog->tab_random, &dialog->tab_single, &dialog->tab_multi, &dialog->tab_user,
                                 &dialog->tab_saved};
    for (int k = 0; k < 5; ++k) {
        const int top = 30 + 6 * k;
        tabs[k]->ConstructTextId(layout->At(30, top, 60, top + 6), msd::kTabIds[k], 1, msd::kTabStyle, 1);
    }
    dialog->cancel_button.ConstructTextId(layout->At(115, 114, 140, 120), 0x9007b, 0, msd::kButtonStyle, 1);
    dialog->ok_button.ConstructTextId(layout->At(145, 114, 170, 120), 0x9007a, 0, msd::kButtonStyle, 1);
    dialog->map_list.Construct(*layout->At(30, 61, 60, 110), 0, 1);

    // The random-map page.
    dialog->random_page.Construct(layout->At(65, 30, 170, 110), 1);
    dialog->size_caption.ConstructTextId(layout->At(70, 35, 100, 41), 0x9008d, msd::kTextFlags);
    dialog->size_dropdown.Construct(layout->At(105, 35, 145, 41), 1);
    dialog->detail_caption.ConstructTextId(layout->At(70, 55, 100, 61), 0x9008e, msd::kTextFlags);
    dialog->detail_dropdown.Construct(layout->At(105, 55, 145, 61), 1);
    dialog->symmetry_caption.ConstructTextId(layout->At(70, 45, 100, 51), 0x9008f, msd::kTextFlags);
    dialog->symmetry_dropdown.Construct(layout->At(105, 45, 145, 51), 1);
    dialog->seed_caption.ConstructTextId(layout->At(70, 65, 100, 71), 0x90096, msd::kTextFlags);
    {
        // 0x4802ab: the string argument is built before the rectangle.
        String text;
        text.FromChars(texts::kEmpty.c_str(), msd::kAllChars);
        const RECT rect = *layout->At(105, 65, 145, 71);
        build::ConstructEdit(&dialog->seed_edit, rect, text);
    }

    // The saved-game page.
    dialog->saved_page.Construct(layout->At(65, 30, 170, 110), 1);
    dialog->saved_caption1.ConstructTextId(layout->At(70, 35, 100, 41), 0x9012b, msd::kTextFlags);
    {
        String s;  // 0x48036f..0x480476
        StringFromText(&s, texts::kEmpty.c_str(), allocator);
        dialog->saved_text1.Construct(layout->At(105, 35, 145, 41), &s, msd::kTextFlags);
        msvc6::String_Destroy(&s, nullptr);
    }
    dialog->saved_caption2.ConstructTextId(layout->At(70, 45, 100, 51), 0x9012c, msd::kTextFlags);
    {
        String s;  // 0x4804f4..0x48061b
        StringFromText(&s, texts::kEmpty.c_str(), allocator, /*viaSubstrConstructor=*/true);
        dialog->saved_text2.Construct(layout->At(105, 45, 145, 51), &s, msd::kTextFlags);
        EraseAndTidy(&s);
    }
    dialog->saved_caption3.ConstructTextId(layout->At(70, 55, 100, 61), 0x9012d, msd::kTextFlags);
    dialog->player_list.Construct(*layout->At(105, 55, 145, 101), 0, 1);
}

// 0x48069f..0x48089c: the vectors, functors, strings and vtables.
void ConstructMembers(CMapSelectDialog* dialog, std::uint8_t allocator) {
    ConstructStringVector(&dialog->file_names);
    ConstructStringVector(&dialog->shown_names);
    dialog->tab_functor.Bind(vtables::kCMapSelectDialog_functor, dialog, msd::kOnTabButton);
    dialog->ok_functor.Bind(vtables::kCMapSelectDialog_functor, dialog, msd::kOnOk);
    dialog->cancel_functor.Bind(vtables::kCMapSelectDialog_functor, dialog, msd::kOnCancel);
    dialog->select_functor.Bind(vtables::kCMapSelectDialog_listFunctor, dialog, msd::kOnMapSelected);
    dialog->map_type = 0;
    StringFromText(&dialog->directory, texts::kEmpty.c_str(), allocator);
    String& name = dialog->map_name;
    name.allocator = allocator;
    msvc6::String_Tidy(&name, nullptr, 0);
    dialog->unk263c = 0;
    String& other = dialog->opened_name;
    other.allocator = allocator;
    msvc6::String_Tidy(&other, nullptr, 0);
    dialog->map_file = nullptr;
    dialog->map2654 = 0;
    dialog->use_map2654 = 0;
    StoreOwnVtables(dialog, vtables::kCMapSelectDialog, vtables::kCMapSelectDialog_group,
                    vtables::kCMapSelectDialog_element);
}

}  // namespace

// Purpose: Builds the "other maps" dialog of the game setup: the map type
// tabs (random, single, multi, user, saved), the map list, the random-map
// settings (size, two options, seed) and the saved-game info, with OK and
// Cancel; fills the list for the first tab.
s3re::game::CMapSelectDialog* __fastcall CMapSelectDialog_Construct(CMapSelectDialog* dialog, void*, gfx::CGraphicsData* graphicsArgument,
                                                     menus::CDrawThread* owner, std::uint32_t showSavedTab,
                                                     std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        build::StartMostDerived(dialog, vbtables::kCMapSelectDialog, vbtables::kCMapSelectDialog_group);
    }
    // The original's strings take this byte from an uninitialized stack
    // slot; ours 0 (see the header).
    const std::uint8_t allocator = 0;

    // 0x47feff..0x47ff7a: the dialog base with its background.
    auto* const graphics = graphicsArgument;
    const std::uint32_t background = build::GuiImage(graphics, msd::kBackground);
    Layout layout;
    dialog->CDialog::Construct(*layout.At(25, 25, 175, 125), background, 0);
    dialog->owner = owner;
    dialog->graphics = graphics;

    ConstructControls(dialog, &layout, allocator);
    ConstructMembers(dialog, allocator);

    // 0x4808b3: the local list of combo entries.
    VectorBase items{};
    ConstructStringVector(&items);

    // 0x4808d0..0x480922: the map file.
    void* const memory = S3RE_CALL(msd::kOperatorNew, msvc6::Crt_OperatorNew)(sizeof(fileformats::CMapFile));
    dialog->map_file = memory == nullptr ? nullptr
                                         : reinterpret_cast<fileformats::CMapFile*>(
                                               static_cast<fileformats::CMapFile*>(memory)->Construct(0));
    if (dialog->map_file == nullptr) {
        S3RE_CALL(msd::kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpMap.c_str(), texts::kNetdialogsFile.c_str(),
                                                                  msd::kLineNewMap);
    }

    // 0x480927..0x480969: the actions.
    dialog->ok_button.click_functor = &dialog->ok_functor;
    dialog->cancel_button.click_functor = &dialog->cancel_functor;
    for (CTextButton* tab :
         {&dialog->tab_random, &dialog->tab_single, &dialog->tab_multi, &dialog->tab_user, &dialog->tab_saved}) {
        tab->click_functor = &dialog->tab_functor;
    }
    dialog->map_list.listener = &dialog->select_functor;

    // 0x48096f..0x480a2c: the random-map page.
    dialog->map_list.Element()->Virtual().SetFlag1F(1);
    dialog->random_page.Element()->Virtual().SetFlag1F(1);
    dialog->seed_edit.Element()->Virtual().SetFlag1F(1);
    dialog->random_page.GroupVirtual().AddChild(dialog->symmetry_dropdown.Element());
    dialog->random_page.GroupVirtual().AddChild(&dialog->symmetry_caption);
    dialog->random_page.GroupVirtual().AddChild(dialog->size_dropdown.Element());
    dialog->random_page.GroupVirtual().AddChild(&dialog->size_caption);

    // 0x480a2e..0x480ba3: the random-map defaults and the seed's text.
    char buffer[32];
    const std::int32_t seed = S3RE_CALL(msd::kRand, msvc6::Crt_rand)();
    dialog->random_chunk.seed = seed;
    dialog->random_chunk.map_size = static_cast<std::uint32_t>(msd::kMinMapSize);
    dialog->random_chunk.field0c = 0;
    dialog->random_chunk.symmetry = 0;
    S3RE_CALL_AS(msd::kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, texts::kIntFormat.c_str(), seed);
    {
        String s;
        StringFromText(&s, buffer, allocator);
        dialog->seed_edit.SetText(&s);
        msvc6::String_Destroy(&s, nullptr);
    }

    // 0x480ba8..0x480c44: the saved-game page.
    dialog->saved_page.Element()->Virtual().SetFlag1F(1);
    dialog->player_list.Element()->Virtual().SetFlag1F(1);
    dialog->saved_page.GroupVirtual().AddChild(dialog->player_list.Element());
    for (CStaticText* text : {&dialog->saved_caption3, &dialog->saved_text2, &dialog->saved_caption2,
                              &dialog->saved_text1, &dialog->saved_caption1}) {
        dialog->saved_page.GroupVirtual().AddChild(text);
    }

    // 0x480c46..0x4814db: the combos' entries.
    EmptyStringVector(&items);
    for (int k = 0; k < 4; ++k) {
        AppendText(&items, TextAddress(dialog, g_randomMapSymmetryTexts.get()[k]), allocator);
    }
    dialog->symmetry_dropdown.SetItems(Address(&items));
    EmptyStringVector(&items);
    AppendText(&items, TextAddress(dialog, msd::kCombo2Text), allocator);
    dialog->detail_dropdown.SetItems(Address(&items));
    EmptyStringVector(&items);
    for (std::int32_t size = msd::kMinMapSize; size <= msd::kMaxMapSize; size += msd::kMapSizeStep) {
        S3RE_CALL_AS(msd::kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, texts::kIntFormat.c_str(), size);
        AppendText(&items, buffer, allocator);
    }
    dialog->size_dropdown.SetItems(Address(&items));

    // 0x4814e0..0x481633: the dialog's children, Cancel, the first list.
    dialog->AddChild(dialog->ok_button.Element());
    dialog->AddChild(dialog->cancel_button.Element());
    dialog->AddChild(dialog->map_list.Element());
    dialog->AddChild(dialog->tab_random.Element());
    dialog->AddChild(dialog->tab_single.Element());
    dialog->AddChild(dialog->tab_user.Element());
    dialog->AddChild(dialog->tab_multi.Element());
    if (static_cast<std::uint8_t>(showSavedTab) != 0) {
        dialog->AddChild(dialog->tab_saved.Element());
    }
    dialog->SetCancelButton(Address(&dialog->cancel_button));
    dialog->FillMapList();
    dialog->UpdateMapTypeTabs();

    // 0x481634..0x4816a9: the local list destroyed (inline).
    items.vtable = vtables::kWCBareVectorBase_String;
    if (items.data != 0) {
        S3RE_CALL_AS(msd::kVectorNoOp, NoOp, void(__fastcall*)(void*, void*))(&items, nullptr);
        auto* const strings = build::As<String>(items.data);
        for (std::int32_t i = 0; i < static_cast<std::int32_t>(items.filled); ++i) {
            EraseAndTidy(&strings[i]);
        }
        S3RE_CALL_AS(msd::kOperatorDelete, msvc6::Crt_OperatorDelete, void(__cdecl*)(void*))(strings);
    }
    return dialog;
}

using MapSelectConstructFn = s3re::game::CMapSelectDialog*(__fastcall*)(s3re::game::CMapSelectDialog* self, void* edx, gfx::CGraphicsData* graphics,
                                                         menus::CDrawThread* owner, std::uint32_t showSavedTab,
                                                         std::uint32_t mostDerived);

S3RE_HOOK(0x0047fea0, CMapSelectDialog_Construct, MapSelectConstructFn, Original_CMapSelectDialog_Construct,
          CMapSelectDialog_Construct);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (t6): the scene kit (test/scene.h) with the dialog stubs
// (dialog_scene_stubs.h). Every control constructor, the map file's
// constructor, rand, SetItems, FillMapList and UpdateMapTypeTabs are logging
// stubs (SetItems logs the vector's entries by contents); the string and
// Watcom vector code, sprintf and operator new / delete (the scene heap)
// run for real. The controls' vbptrs lead to virtual bases with the scene's
// fake thiscall vtable (slot 6 logged); the two pages' own vtables are the
// fake one too (slot 0, AddChild, logged). The stack is zeroed before each
// run (test/stack_fill.h), so the original's uninitialized allocator bytes
// read 0, ours' fixed value: every string byte is compared.
// Not tested: a failing allocation of the map file (the "lpMap" ASSERT
// throws, and the original's unwinding (86 states) is not mirrored, see the
// header; docs/todo/known-differences.md).
// ---------------------------------------------------------------------------

namespace {

namespace msd {
constexpr std::uint32_t kListConstruct = 0x0041ea20;      // CListBox::CListBox(rect, a, mostDerived)
S3RE_CODE_CONSTANT std::uint32_t kGroupConstruct = S3RE_CODE(0x00416c70, CScreenGroup_Construct);     // CScreenGroup::CScreenGroup(&rect, a)
S3RE_CODE_CONSTANT std::uint32_t kDropdownConstruct = S3RE_CODE(0x00421c90, CDropdown_Construct);  // CDropdown::CDropdown(&rect, mostDerived)
S3RE_CODE_CONSTANT std::uint32_t kSetItems = S3RE_CODE(0x004221d0, CDropdown_SetItems);           // CDropdown::SetItems
S3RE_CODE_CONSTANT std::uint32_t kMapFileConstruct = S3RE_CODE(0x004a5a70, CMapFile_Construct);   // Dirk::CMapFile::CMapFile(a)
S3RE_CODE_CONSTANT std::uint32_t kFillMapList = S3RE_CODE(0x004821a0, CMapSelectDialog_FillMapList);        // CMapSelectDialog::FillMapList
S3RE_CODE_CONSTANT std::uint32_t kUpdateMapTypeTabs = S3RE_CODE(0x00482d00, CMapSelectDialog_UpdateMapTypeTabs);  // CMapSelectDialog::UpdateMapTypeTabs
constexpr std::int32_t kElementVbPtr = 0x4;
constexpr std::int32_t kTabs[] = {0xc8, 0x15c, 0x1f0, 0x284, 0x318};
constexpr std::int32_t kCancel = 0x3ac;
constexpr std::int32_t kOk = 0x440;
constexpr std::int32_t kMapList = 0x4d8;
constexpr std::int32_t kRandomPage = 0x93c;
constexpr std::int32_t kSizeCombo = 0xa20;
constexpr std::int32_t kCombo3 = 0x17c0;
constexpr std::int32_t kSeedEdit = 0x1e90;
constexpr std::int32_t kSavedPage = 0x1f20;
constexpr std::int32_t kPlayerList = 0x2118;
constexpr std::int32_t kVtorDispBase = 0x2698;
constexpr std::int32_t kVbPtr = 4;          // the controls' vbptr
constexpr std::int32_t kSlotEnable = 6;     // element slot 6 (1): probably enable/show
}  // namespace msd

namespace scene = test::scene;
namespace ds = dialog_stubs;

constexpr std::size_t kThis = 0x400;              // the dialog (0x269c bytes + the element)
constexpr std::size_t kVbTable = 0x100;
constexpr std::size_t kControlVbTables = 0x110;   // 8 bytes each
constexpr std::size_t kGraphicsAt = 0x200;

enum TestId : std::uint32_t { kIdList = 0x5200, kIdGroup, kIdDropdown, kIdSetItems, kIdMapFile, kIdRand, kIdFill,
                              kIdUpdateTabs };

std::uint32_t __fastcall ListStub(void* self, void*, ds::Rect rect, std::uint32_t a, std::uint32_t most) {
    scene::Log({kIdList, ds::NormP(self), rect.left, rect.top, rect.right, rect.bottom, a, most});
    return scene::Address(self);
}
std::uint32_t __fastcall GroupStub(void* self, void*, const ds::Rect* rect, std::uint32_t a) {
    scene::Log({kIdGroup, ds::NormP(self), rect->left, rect->top, rect->right, rect->bottom, a});
    return scene::Address(self);
}
std::uint32_t __fastcall DropdownStub(void* self, void*, const ds::Rect* rect, std::uint32_t a) {
    scene::Log({kIdDropdown, ds::NormP(self), rect->left, rect->top, rect->right, rect->bottom, a});
    return scene::Address(self);
}
// The vector's header words and its entries by contents.
std::uint32_t __fastcall SetItemsStub(void* self, void*, const VectorBase* items) {
    scene::Log({kIdSetItems, ds::NormP(self), ds::NormP(items), items->vtable, ds::Norm(items->data),
                static_cast<std::uint32_t>(items->filled), static_cast<std::uint32_t>(items->length),
                static_cast<std::uint32_t>(items->grow)});
    const auto* entries = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(items->data));
    for (std::uint32_t i = 0; entries != nullptr && i < items->length; ++i) {
        ds::LogString(&entries[i]);
    }
    return 0;
}
std::uint32_t __fastcall MapFileStub(void* self, void*, std::uint32_t a) {
    scene::Log({kIdMapFile, ds::NormP(self), a});
    return scene::Address(self);
}
std::uint32_t __cdecl RandStub() {
    const std::uint32_t value = scene::Current().rng.Below(0x8000);
    scene::Log({kIdRand, value});
    return value;
}
std::uint32_t __fastcall FillStub(void* self, void*) {
    scene::Log({kIdFill, ds::NormP(self)});
    return scene::Current().rng.Next32();
}
std::uint32_t __fastcall UpdateTabsStub(void* self, void*) {
    scene::Log({kIdUpdateTabs, ds::NormP(self)});
    return scene::Current().rng.Next32();
}

void ConstructCompare(test::Context& ctx, MapSelectConstructFn ours, int cases) {
    test::ScopedJump j1(ds::kElementConstruct, reinterpret_cast<const void*>(&ds::ElementStub));
    test::ScopedJump j2(ds::kGuiImage, reinterpret_cast<const void*>(&ds::ImageStub));
    test::ScopedJump j3(ds::kScaleRect, reinterpret_cast<const void*>(&ds::ScaleStub));
    test::ScopedJump j4(ds::kDialogConstruct, reinterpret_cast<const void*>(&ds::DialogStub));
    test::ScopedJump j5(ds::kTextConstructString, reinterpret_cast<const void*>(&ds::TextStringStub));
    test::ScopedJump j6(ds::kTextConstruct, reinterpret_cast<const void*>(&ds::TextStub));
    test::ScopedJump j7(ds::kButtonConstruct, reinterpret_cast<const void*>(&ds::ButtonStub));
    test::ScopedJump j8(ds::kEditConstruct, reinterpret_cast<const void*>(&ds::EditStub));
    test::ScopedJump j9(ds::kAddChild, reinterpret_cast<const void*>(&ds::AddChildStub));
    test::ScopedJump j10(ds::kEditSetText, reinterpret_cast<const void*>(&ds::EditSetTextStub));
    test::ScopedJump j11(ds::kSetCancelButton, reinterpret_cast<const void*>(&ds::CancelStub));
    test::ScopedJump j12(ds::kTextAddress, reinterpret_cast<const void*>(&ds::TextAddressStub));
    test::ScopedJump j13(msd::kListConstruct, reinterpret_cast<const void*>(&ListStub));
    test::ScopedJump j14(msd::kGroupConstruct, reinterpret_cast<const void*>(&GroupStub));
    test::ScopedJump j15(msd::kDropdownConstruct, reinterpret_cast<const void*>(&DropdownStub));
    test::ScopedJump j16(msd::kSetItems, reinterpret_cast<const void*>(&SetItemsStub));
    test::ScopedJump j17(msd::kMapFileConstruct, reinterpret_cast<const void*>(&MapFileStub));
    test::ScopedJump j18(msd::kRand, reinterpret_cast<const void*>(&RandStub));
    test::ScopedJump j19(msd::kFillMapList, reinterpret_cast<const void*>(&FillStub));
    test::ScopedJump j20(msd::kUpdateMapTypeTabs, reinterpret_cast<const void*>(&UpdateTabsStub));
    scene::ThisSlot(0, 1);                       // a page's AddChild
    scene::ThisSlot(4 * msd::kSlotEnable, 1);    // an element's slot 6
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + msd::kElementVbPtr, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, msd::kVtorDispBase + 4 * fill.Below(16));
        std::size_t table = kControlVbTables;
        for (const std::int32_t control :
             {msd::kTabs[0], msd::kTabs[1], msd::kTabs[2], msd::kTabs[3], msd::kTabs[4], msd::kCancel, msd::kOk,
              msd::kMapList, msd::kRandomPage, msd::kSizeCombo, msd::kCombo3, msd::kSeedEdit, msd::kSavedPage,
              msd::kPlayerList}) {
            ds::VbPtr(kThis + control + msd::kVbPtr, table, 0x50 + 4 * static_cast<std::int32_t>(fill.Below(4)));
            table += 8;
        }
        scene::Put32(kThis + msd::kRandomPage, scene::ThisVtableAddress());
        scene::Put32(kThis + msd::kSavedPage, scene::ThisVtableAddress());
        scene::PutText(fill, ds::kTextAt);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t owner = fill.Next32();
        const std::uint32_t showSavedTab = fill.Chance(1, 2) ? fill.Below(2) : fill.Next32();
        const std::uint32_t mostDerived = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
        scene::RunOptions options;
        options.seed = fill.Next64();
        auto run = [&](MapSelectConstructFn fn) {
            return scene::Run(initial, options, [&] {
                test::ZeroStackBelow();  // the original's uninitialized allocator bytes read 0 (see above)
                return ds::Norm(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(fn(reinterpret_cast<s3re::game::CMapSelectDialog*>(scene::SceneAt(kThis)), nullptr,
                                                              reinterpret_cast<s3re::game::gfx::CGraphicsData*>(scene::SceneAt(kGraphicsAt)), reinterpret_cast<s3re::game::menus::CDrawThread*>(owner), showSavedTab,
                                                              mostDerived))));
            });
        };
        const scene::Result a = run(Original_CMapSelectDialog_Construct);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CMapSelectDialog_Construct", i)) {
            break;
        }
    }
}

// Wrong: the random map's default size 448 instead of 384.
std::uintptr_t __fastcall WrongConstruct(CMapSelectDialog* self, void* edx, gfx::CGraphicsData* graphics, menus::CDrawThread* owner,
                                         std::uint32_t showSavedTab, std::uint32_t mostDerived) {
    CMapSelectDialog_Construct(self, edx, graphics, owner, showSavedTab, mostDerived);
    self->random_chunk.map_size = 448;
    return reinterpret_cast<std::uintptr_t>(self);
}

}  // namespace

S3RE_TEST(MapSelectDialogConstruct_MatchOriginal) {
    ConstructCompare(ctx, &CMapSelectDialog_Construct, 600);
}

S3RE_TEST(MapSelectDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    ConstructCompare(probe, test::AnyFunction(&WrongConstruct), 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
