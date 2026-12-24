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
// The strings' allocator bytes are uninitialized stack bytes in the
// original (ours 0; never read).
// Unwinding (funcinfo of the handler 0x63d6bb, 86 states): the local strings
// and the vector, the memory of the map file, the members in reverse order,
// the CDialog part and (most derived) the element, as the C++ compiler does
// for ours. The map file itself stays.

#include "game/ui/map_select_dialog_methods.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
std::int32_t __cdecl Crt_sprintf(char* buffer, const char* format, ...);  // msvc6/crt_format.cpp
std::uint32_t __cdecl Crt_rand();                                         // msvc6/crt_random.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

namespace {

namespace build = ui::build;

constexpr std::uint32_t kBackgroundImage = 0x2000c;
constexpr std::uint32_t kTabStyle = 0x20003;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kFont = 0x24;
constexpr std::uint32_t kDetailText = 0x90094;  // raw-ok: a text id, not a world offset
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::int32_t kLineNewMap = 2033;
constexpr std::int32_t kMinMapSize = 384;
constexpr std::int32_t kMaxMapSize = 768;
constexpr std::int32_t kMapSizeStep = 64;

// The place of a map type's tab, of a caption and of a control right of it.
constexpr RECT TabPlace(LONG tab) { return Scaled(30, 30 + 6 * tab, 60, 36 + 6 * tab); }
constexpr RECT CaptionPlace(LONG top) { return Scaled(70, top, 100, top + 6); }
constexpr RECT ValuePlace(LONG top) { return Scaled(105, top, 145, top + 6); }

// A number as text, on the stack.
struct NumberText {
    explicit NumberText(std::int32_t number) {
        S3RE_CALL(0x0061f27e, msvc6::Crt_sprintf)(chars, texts::kIntFormat.c_str(), number);
    }
    char chars[32];
};

// 0x4808d0: the map file; the ASSERT "lpMap".
fileformats::CMapFile* NewMapFile() {
    auto* const map = new fileformats::CMapFile(0);
    if (map == nullptr) {
        S3RE_CALL(0x00610960, Win32_ThrowOutOfMemory)(texts::kLpMap.c_str(), texts::kNetdialogsFile.c_str(), kLineNewMap);
    }
    return map;
}

// 0x480927: the controls' functors.
void SetUpControls(CMapSelectDialog* dialog) {
    dialog->ok_button.click_functor = &dialog->ok_functor;
    dialog->cancel_button.click_functor = &dialog->cancel_functor;
    for (ui::CTextButton* const tab :
         {&dialog->tab_random, &dialog->tab_single, &dialog->tab_multi, &dialog->tab_user, &dialog->tab_saved}) {
        tab->click_functor = &dialog->tab_functor;
    }
    dialog->map_list.listener = &dialog->select_functor;
    dialog->map_list.Element()->SetFlag1F(1);
}

// 0x48096f: the random-map page and its settings' defaults.
void SetUpRandomPage(CMapSelectDialog* dialog) {
    ui::CScreenGroup& page = dialog->random_page;
    page.Element()->SetFlag1F(1);
    dialog->seed_edit.Element()->SetFlag1F(1);
    page.AddChild(dialog->symmetry_dropdown.Element());
    page.AddChild(&dialog->symmetry_caption);
    page.AddChild(dialog->size_dropdown.Element());
    page.AddChild(&dialog->size_caption);

    fileformats::RandomMapChunk& settings = dialog->random_chunk;
    settings.seed = static_cast<std::int32_t>(S3RE_CALL(0x0061f802, msvc6::Crt_rand)());
    settings.map_size = static_cast<std::uint32_t>(kMinMapSize);
    settings.field0c = 0;
    settings.symmetry = 0;
    dialog->seed_edit.SetText(TextCopy(NumberText(settings.seed).chars).get());
}

// 0x480ba8: the saved-game page.
void SetUpSavedPage(CMapSelectDialog* dialog) {
    ui::CScreenGroup& page = dialog->saved_page;
    page.Element()->SetFlag1F(1);
    dialog->player_list.Element()->SetFlag1F(1);
    page.AddChild(dialog->player_list.Element());
    for (ui::CStaticText* const text : {&dialog->saved_caption3, &dialog->saved_text2, &dialog->saved_caption2,
                                        &dialog->saved_text1, &dialog->saved_caption1}) {
        page.AddChild(text);
    }
}

// 0x480c46: the drop-down lists' entries.
void FillDropdowns(CMapSelectDialog* dialog, watcom::WCValOrderedVector<msvc6::String>& items) {
    watcom::StringVector& strings = *watcom::StringVectorOf(&items);
    strings.Clear();
    for (const std::uint32_t text : g_randomMapSymmetryTexts.get()) {
        strings.Append(TextCopy(dialog->graphics->TextAddress(text, kAnyVariant)).get());
    }
    dialog->symmetry_dropdown.SetItems(&strings);
    strings.Clear();
    strings.Append(TextCopy(dialog->graphics->TextAddress(kDetailText, kAnyVariant)).get());
    dialog->detail_dropdown.SetItems(&strings);
    strings.Clear();
    for (std::int32_t size = kMinMapSize; size <= kMaxMapSize; size += kMapSizeStep) {
        strings.Append(TextCopy(NumberText(size).chars).get());
    }
    dialog->size_dropdown.SetItems(&strings);
}

}  // namespace

CMapSelectDialog::CMapSelectDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                   std::uint32_t showSavedTab)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCMapSelectDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCMapSelectDialog))),
      CDialog(Scaled(25, 25, 175, 125), build::GuiImage(graphicsData, kBackgroundImage)),
      owner(drawThread),
      graphics(graphicsData),
      tab_random(Place{TabPlace(0)}, 0x90033, 1, kTabStyle),
      tab_single(Place{TabPlace(1)}, 0x9001c, 1, kTabStyle),
      tab_multi(Place{TabPlace(2)}, 0x9001d, 1, kTabStyle),
      tab_user(Place{TabPlace(3)}, 0x9001e, 1, kTabStyle),
      tab_saved(Place{TabPlace(4)}, 0x90129, 1, kTabStyle),
      cancel_button(Place{Scaled(115, 114, 140, 120)}, 0x9007b, 0, kButtonStyle),
      ok_button(Place{Scaled(145, 114, 170, 120)}, 0x9007a, 0, kButtonStyle),
      map_list(Scaled(30, 61, 60, 110), 0),
      random_page(Place{Scaled(65, 30, 170, 110)}),
      size_caption(Place{CaptionPlace(35)}, 0x9008d, kFont),
      size_dropdown(Place{ValuePlace(35)}),
      detail_caption(Place{CaptionPlace(55)}, 0x9008e, kFont),
      detail_dropdown(Place{ValuePlace(55)}),
      symmetry_caption(Place{CaptionPlace(45)}, 0x9008f, kFont),
      symmetry_dropdown(Place{ValuePlace(45)}),
      seed_caption(Place{CaptionPlace(65)}, 0x90096, kFont),
      seed_edit(ValuePlace(65), &kNoCaption),
      saved_page(Place{Scaled(65, 30, 170, 110)}),
      saved_caption1(Place{CaptionPlace(35)}, 0x9012b, kFont),
      saved_text1(Place{ValuePlace(35)}, &kNoCaption, kFont),
      saved_caption2(Place{CaptionPlace(45)}, 0x9012c, kFont),
      saved_text2(Place{ValuePlace(45)}, &kNoCaption, kFont),
      saved_caption3(Place{CaptionPlace(55)}, 0x9012d, kFont),
      player_list(Scaled(105, 55, 145, 101), 0),
      tab_functor(this, S3RE_CALL(0x00482fb0, CMapSelectDialog_OnTabButton)),
      ok_functor(this, S3RE_CALL(0x00482c30, CMapSelectDialog_OnOk)),
      cancel_functor(this, S3RE_CALL(0x00482c10, CMapSelectDialog_OnCancel)),
      select_functor(this, S3RE_CALL(0x004833a0, CMapSelectDialog_OnMapSelected)),
      map_type(0),
      directory(0),
      map_name(0),
      unk263c(0),
      opened_name(0),
      map_file(nullptr),
      map2654(nullptr),
      use_map2654(0) {
    S3RE_PART_FUNCTION(CMapSelectDialog_ConstructPart, 24);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCMapSelectDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCMapSelectDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCMapSelectDialog_element);
    watcom::WCValOrderedVector<msvc6::String> items;
    map_file = NewMapFile();
    SetUpControls(this);
    SetUpRandomPage(this);
    SetUpSavedPage(this);
    FillDropdowns(this, items);

    // 0x4814e0: the dialog's children, Cancel, the first list.
    for (ui::CScreenElement* const child :
         {ok_button.Element(), cancel_button.Element(), map_list.Element(), tab_random.Element(), tab_single.Element(),
          tab_user.Element(), tab_multi.Element()}) {
        CScreenGroup::AddChild(child);
    }
    if (static_cast<std::uint8_t>(showSavedTab) != 0) {
        CScreenGroup::AddChild(tab_saved.Element());
    }
    SetCancelButton(&cancel_button);
    FillMapList();
    UpdateMapTypeTabs();
}

extern "C" CMapSelectDialog* __fastcall CMapSelectDialog_ConstructPart(CMapSelectDialog* self, S3RE_PART_EDX(void* edx)
                                                                       gfx::CGraphicsData* graphics,
                                                                       menus::CDrawThread* owner,
                                                                       std::uint32_t showSavedTab,
                                                                       std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the "other maps" dialog of the game setup: the map type
// tabs (random, single, multi, user, saved), the map list, the random-map
// settings (size, two options, seed) and the saved-game info, with OK and
// Cancel; fills the list for the first tab.
CMapSelectDialog* __fastcall CMapSelectDialog_Construct(CMapSelectDialog* dialog, void*, gfx::CGraphicsData* graphics,
                                                        menus::CDrawThread* owner, std::uint32_t showSavedTab,
                                                        std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CMapSelectDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphics, owner, showSavedTab, mostDerived);
    });
}

S3RE_HOOK(0x0047fea0, CMapSelectDialog_Construct, decltype(&CMapSelectDialog_Construct),
          Original_CMapSelectDialog_Construct, CMapSelectDialog_Construct);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/built_dialog_test_kit.h): the bases, the members and the map
// file are built for real; rand, the drop-down lists' SetItems (the entries
// by contents), SetText of the seed, FillMapList and UpdateMapTypeTabs are
// recording stubs. Now and then no memory for the map file.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data and the draw thread (only passed on)

std::uint32_t __fastcall SetItemsStub(std::uint32_t self, void*, const watcom::VectorBase* items) {
    const auto* const strings = static_cast<const msvc6::String*>(items->data);
    for (std::uint32_t k = 0; k < items->length; ++k) {
        kit::RecordText(0x004221d0, self, strings[k]);
    }
    const std::uint32_t length = items->length;
    return kit::Record(0x004221d0, self, &length, 1, false);
}
std::uint32_t __fastcall SetTextStub(std::uint32_t self, void*, const msvc6::String* text) {
    return kit::RecordText(0x00418b40, self, *text);
}

void Compare(test::Context& ctx, decltype(&CMapSelectDialog_Construct) ours, int cases) {
    const kit::ListBoxFontStubs font;
    kit::Stubs stubs;
    stubs.Cdecl<0x0061f802, 0>()  // rand
        .This<0x00427930, 1>()    // CDialog::SetCancelButton
        .This<0x004821a0, 0>()    // CMapSelectDialog::FillMapList
        .This<0x00482d00, 0>();   // CMapSelectDialog::UpdateMapTypeTabs
    const test::ScopedJump setItems(0x004221d0, reinterpret_cast<const void*>(&SetItemsStub));  // CDropdown::SetItems
    const test::ScopedJump setText(0x00418b40, reinterpret_cast<const void*>(&SetTextStub));    // CEditControl::SetText
    const auto with = [](decltype(&CMapSelectDialog_Construct) fn) {
        return [fn](CMapSelectDialog* dialog, test::Rng& r, std::uint32_t mostDerived) {
            if (r.Chance(1, 8)) {
                kit::g_dialogRun.failingSize = sizeof(fileformats::CMapFile);
            }
            const std::uint32_t showSavedTab = r.Chance(1, 2) ? r.Below(2) : r.Next32();
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(kit::Current().base + kGraphics),
                      reinterpret_cast<menus::CDrawThread*>(kit::Current().base + kGraphics + 0x10), showSavedTab,
                      mostDerived);
        };
    };
    kit::CompareDialogConstructors<CMapSelectDialog>(
        ctx, "CMapSelectDialog", cases, 170, vbtables::kCMapSelectDialog, vbtables::kCMapSelectDialog_group,
        with(Original_CMapSelectDialog_Construct), with(ours), [](CMapSelectDialog* dialog) {
            // Bytes of the original's stack: the labels' and the strings' allocators.
            for (ui::CStaticText* const label :
                 {&dialog->size_caption, &dialog->detail_caption, &dialog->symmetry_caption, &dialog->seed_caption,
                  &dialog->saved_caption1, &dialog->saved_text1, &dialog->saved_caption2, &dialog->saved_text2,
                  &dialog->saved_caption3}) {
                label->text.allocator = 0;
            }
            for (msvc6::String* const text :
                 {static_cast<msvc6::String*>(&dialog->directory), static_cast<msvc6::String*>(&dialog->map_name),
                  static_cast<msvc6::String*>(&dialog->opened_name)}) {
                text->allocator = 0;
            }
        });
}

// Wrong: the random map's default size 448 instead of 384.
CMapSelectDialog* __fastcall WrongConstruct(CMapSelectDialog* self, void* edx, gfx::CGraphicsData* graphics,
                                            menus::CDrawThread* owner, std::uint32_t showSavedTab,
                                            std::uint32_t mostDerived) {
    CMapSelectDialog* const result = CMapSelectDialog_Construct(self, edx, graphics, owner, showSavedTab, mostDerived);
    self->random_chunk.map_size = 448;
    return result;
}

}  // namespace

S3RE_TEST(MapSelectDialogConstruct_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CMapSelectDialog_Construct, 800);
    S3RE_EXPECT(kit::g_dialogsThrown > 100);
}

S3RE_TEST(MapSelectDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
