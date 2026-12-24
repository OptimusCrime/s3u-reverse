// Menus::priv::CNationSelectDialog::CNationSelectDialog (0x00476f10;
// Dirk\netdialogs.cpp, r20-part4). thiscall (graphicsData, unused, mode,
// mostDerived) ret 0x10. EAX = this.
//
//   most derived: vbptrs +4 = 0x657c60, +0x3c = 0x657c58, the virtual base
//     CScreenElement() 0x415610 at +0xbe0 (flag bit 0, EH state 0);
//   CDialog({0, 0, 800, 600}, 0, 0) 0x427850 (1); +0xc0 = mode;
//   all members embedded: CButtons 0x41a830 (rect by value, 0, 1) +0xc4,
//     +0x134, +0x1a4 (2..4); CTextButtons by text id 0x41b640 +0x214
//     0x9002d, +0x2a8 0x9002e, +0x33c 0x9002f (5..7); CImageButtons 0x41abe0
//     (rect, 0, image, -1, a, b, 1) +0x3d0, +0x450, +0x4d0, +0x550, +0x5d0
//     (8..12); eight CStaticTexts 0x41c3e0 (rect, &text, 0x24) with the text
//     string(string("")) (allocator bytes the low byte of graphicsData),
//     destroyed after each by an inlined erase(0, npos) and _Tidy(true):
//     +0x650, +0x694, +0x6d8, +0x71c, +0x760, +0x7a4, CButtons +0x7e8, +0x858,
//     +0x8c8, then +0x938, +0x97c, CButtons +0x9c0, +0xa30; CStaticTexts by
//     text id 0x41c680 (rect, 0x900e7, 0x24) +0xaa0, +0xae4, +0xb28; the
//     close CButton +0xb6c (77); the vtables (+0 0x657c54, +0x38 0x657c48,
//     element 0x657bc4, vtordisp displacement - 0xbdc); +0xbb0 = 1;
//   by `mode` (0 = race choice, 1 / 2 the other two pages, probably):
//     the background (+0xb4, GuiImagePointer 0x20007 / 0x3c0004 /
//     0x300001), the image numbers of some buttons, the caption's format
//     (0x25) and font (7), texts (text ids, or strings set by value through
//     CStaticText::SetText 0x41c810 with format 0x11; states 78..92) and
//     the group's children (AddChild 0x416f10); any other mode adds none;
//   CDialog::SetCancelButton 0x427930 (+0xb6c).
// Unwinding (funcinfo 0x63c0db): the local strings, the members in reverse
// order, the CDialog part and (most derived) the element, as the C++ compiler
// does for ours.

#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/format.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <initializer_list>

namespace s3re::game {

namespace {

using ui::CScreenElement;
using ui::CStaticText;
namespace build = ui::build;

constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kNoFrame = 0xffffffffu;
constexpr std::uint32_t kCaptionText = 0x900e7;  // raw-ok: a text id
constexpr std::uint32_t kFont = 0x24;
constexpr std::uint32_t kCaptionFormat = 0x25;
constexpr std::uint32_t kCaptionFontType = 7;
constexpr std::uint32_t kTextFormat = 0x11;
constexpr std::uint32_t kLabelFormat = 0x15;
constexpr std::uint32_t kButtonStyle = 0x20004;
constexpr std::uint32_t kMissionCdGfx = 0x3c0000;  // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kAmazonGfx = 0x300002;     // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kCloseResult = 1;
constexpr RECT kScreen{0, 0, 800, 600};

// The places, in pixels, shared by a text and the invisible button over it.
constexpr RECT kMissionCdText0{575, 388, 677, 422};
constexpr RECT kMissionCdText1{49, 424, 151, 485};
constexpr RECT kMissionCdText2{521, 96, 621, 130};
constexpr RECT kAmazonText0{63, 401, 170, 441};
constexpr RECT kAmazonText1{613, 495, 721, 535};

void AddChildren(CNationSelectDialog* dialog, std::initializer_list<CScreenElement*> children) {
    for (CScreenElement* const child : children) {
        dialog->CScreenGroup::AddChild(child);
    }
}

void SetCaption(CStaticText& caption) {
    caption.SetFormat(kCaptionFormat);
    caption.SetFontType(kCaptionFontType);
}

void SetTextId(CStaticText& label, std::uint32_t textId) {
    label.SetTextId(textId);
    label.SetFormat(kLabelFormat);
}

void SetText(CStaticText& label, const char* text) {
    SetLabel(label, text);
    label.SetFormat(kTextFormat);
}

// 0x4780e1: mode 0.
void SetUpRaces(CNationSelectDialog* dialog, gfx::CGraphicsData* graphics) {
    dialog->background = gfx::GuiImage(graphics, 0x20007);
    dialog->race_picture0.command_id = 14;
    dialog->race_picture1.command_id = 15;
    dialog->race_button1.command_id = 15;
    dialog->race_picture2.command_id = 16;
    dialog->race_button0.command_id = 14;
    dialog->race_button2.command_id = 16;
    SetCaption(dialog->caption0);
    SetTextId(dialog->race_label0, 0x900ea);
    SetTextId(dialog->race_label1, 0x900eb);
    SetTextId(dialog->race_label2, 0x900ec);
    AddChildren(dialog, {dialog->close_button.Element(), &dialog->race_label0, &dialog->race_label2,
                         &dialog->race_label1, dialog->race_picture0.Element(), dialog->race_picture1.Element(),
                         dialog->race_picture2.Element(), dialog->race_button0.Element(),
                         dialog->race_button1.Element(), dialog->race_button2.Element(), &dialog->caption0});
}

// 0x4782c7: mode 1.
void SetUpMissionCd(CNationSelectDialog* dialog, gfx::CGraphicsData* graphics) {
    dialog->background = gfx::GuiImage(graphics, 0x3c0004);
    dialog->campaign_button1.command_id = 18;
    dialog->mission_cd_picture1.command_id = 18;
    dialog->campaign_button0.command_id = 17;
    dialog->campaign_button2.command_id = 19;
    dialog->mission_cd_picture0.command_id = 17;
    dialog->mission_cd_picture2.command_id = 19;
    SetCaption(dialog->caption1);
    SetText(dialog->mission_cd_text0, graphics->TextAddress(0x90126, g_config.get().Dword28()));
    SetText(dialog->mission_cd_text1, graphics->TextAddress(0x90127, g_config.get().Dword28()));
    SetText(dialog->mission_cd_text2, graphics->TextAddress(0x90128, g_config.get().Dword28()));
    AddChildren(dialog,
                {dialog->close_button.Element(), dialog->campaign_button0.Element(), dialog->campaign_button1.Element(),
                 dialog->campaign_button2.Element(), &dialog->mission_cd_text0, &dialog->mission_cd_text2,
                 &dialog->mission_cd_text1, dialog->mission_cd_picture0.Element(),
                 dialog->mission_cd_picture2.Element(), dialog->mission_cd_picture1.Element(), &dialog->caption1});
}

// 0x4787f7: mode 2.
void SetUpAmazons(CNationSelectDialog* dialog, gfx::CGraphicsData* graphics) {
    dialog->background = gfx::GuiImage(graphics, 0x300001);
    dialog->campaign_button3.command_id = 20;
    dialog->amazon_picture0.command_id = 20;
    dialog->campaign_button4.command_id = 21;
    dialog->amazon_picture1.command_id = 21;
    SetCaption(dialog->caption2);
    SetText(dialog->amazon_text0, graphics->TextAddress(0x90164, kAnyVariant));
    SetText(dialog->amazon_text1, graphics->TextAddress(0x90165, kAnyVariant));
    AddChildren(dialog, {dialog->close_button.Element(), dialog->campaign_button3.Element(),
                         dialog->campaign_button4.Element(), &dialog->amazon_text0, &dialog->amazon_text1,
                         dialog->amazon_picture0.Element(), dialog->amazon_picture1.Element(), &dialog->caption2});
}

}  // namespace

CNationSelectDialog::CNationSelectDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* /*unused*/,
                                         std::uint32_t page)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCNationSelectDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCNationSelectDialog))),
      CDialog(kScreen, gfx::GfxDword{}),
      mode(page),
      race_picture0(Scaled(81, 24, 118, 118), 0),
      race_picture1(Scaled(35, 24, 71, 91), 0),
      race_picture2(Scaled(124, 24, 161, 91), 0),
      race_button0(Place{Scaled(60, 110, 86, 121)}, 0x9002d, 0, kButtonStyle),
      race_button1(Place{Scaled(14, 41, 40, 52)}, 0x9002e, 0, kButtonStyle),
      race_button2(Place{Scaled(166, 50, 192, 61)}, 0x9002f, 0, kButtonStyle),
      campaign_button0(Place{{635, 174, 755, 365}}, 0, kMissionCdGfx, kNoFrame, 0, 0),
      campaign_button1(Place{{70, 281, 278, 448}}, 0, kMissionCdGfx, kNoFrame, 1, 1),
      campaign_button2(Place{{419, 35, 521, 235}}, 0, kMissionCdGfx, kNoFrame, 2, 2),
      campaign_button3(Place{{46, 104, 209, 387}}, 0, kAmazonGfx, kNoFrame, 1, 1),
      campaign_button4(Place{{381, 416, 589, 597}}, 0, kAmazonGfx, kNoFrame, 0, 0),
      race_label0(Place{Scaled(83, 126, 115, 136)}, &kNoCaption, kFont),
      race_label1(Place{Scaled(27, 89, 59, 99)}, &kNoCaption, kFont),
      race_label2(Place{Scaled(146, 89, 178, 99)}, &kNoCaption, kFont),
      mission_cd_text0(Place{kMissionCdText0}, &kNoCaption, kFont),
      mission_cd_text1(Place{kMissionCdText1}, &kNoCaption, kFont),
      mission_cd_text2(Place{kMissionCdText2}, &kNoCaption, kFont),
      mission_cd_picture0(kMissionCdText0, 0),
      mission_cd_picture1(kMissionCdText1, 0),
      mission_cd_picture2(kMissionCdText2, 0),
      amazon_text0(Place{kAmazonText0}, &kNoCaption, kFont),
      amazon_text1(Place{kAmazonText1}, &kNoCaption, kFont),
      amazon_picture0(kAmazonText0, 0),
      amazon_picture1(kAmazonText1, 0),
      caption0(Place{Scaled(72, 9, 130, 15)}, kCaptionText, kFont),
      caption1(Place{{285, 534, 512, 564}}, kCaptionText, kFont),
      caption2(Place{{284, 24, 515, 64}}, kCaptionText, kFont),
      close_button(Scaled(0, 0, 1, 1), 0) {
    S3RE_PART_FUNCTION(CNationSelectDialog_ConstructPart, 24);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCNationSelectDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCNationSelectDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCNationSelectDialog_element);
    close_button.command_id = kCloseResult;
    switch (mode) {
    case 0: SetUpRaces(this, graphicsData); break;
    case 1: SetUpMissionCd(this, graphicsData); break;
    case 2: SetUpAmazons(this, graphicsData); break;
    default: break;
    }
    SetCancelButton(&close_button);
}

extern "C" CNationSelectDialog* __fastcall CNationSelectDialog_ConstructPart(
    CNationSelectDialog* self, S3RE_PART_EDX(void* edx) gfx::CGraphicsData* graphicsData, menus::CDrawThread* unused,
    std::uint32_t mode, std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the race selection screen (and, by `mode`, two related
// pages of the same dialog): its buttons, picture buttons and texts, and
// picks the background and the children shown for the page.
s3re::game::CNationSelectDialog* __fastcall CNationSelectDialog_Construct(CNationSelectDialog* dialog, void*, gfx::CGraphicsData* graphicsData,
                                                        menus::CDrawThread* unused, std::uint32_t mode,
                                                        std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CNationSelectDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphicsData, unused, mode, mostDerived);
    });
}

S3RE_HOOK(0x00476f10, CNationSelectDialog_Construct, decltype(&CNationSelectDialog_Construct),
          Original_CNationSelectDialog_Construct, CNationSelectDialog_Construct);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data (only passed on)

void Compare(test::Context& ctx, decltype(&CNationSelectDialog_Construct) ours, int cases) {
    kit::Stubs stubs;
    stubs.This<0x004120a0, 0>();  // GameConfig::Dword28
    const auto with = [](decltype(&CNationSelectDialog_Construct) fn) {
        return [fn](CNationSelectDialog* dialog, test::Rng& r, std::uint32_t mostDerived) {
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(kit::Current().base + kGraphics), nullptr,
                      r.Below(4), mostDerived);
        };
    };
    const auto normalize = [](CNationSelectDialog* dialog) {
        for (CStaticText* const label :
             {&dialog->race_label0, &dialog->race_label1, &dialog->race_label2, &dialog->mission_cd_text0,
              &dialog->mission_cd_text1, &dialog->mission_cd_text2, &dialog->amazon_text0, &dialog->amazon_text1,
              &dialog->caption0, &dialog->caption1, &dialog->caption2}) {
            label->text.allocator = 0;
        }
    };
    kit::CompareDialogConstructors<CNationSelectDialog>(
        ctx, "CNationSelectDialog", cases, 90, vbtables::kCNationSelectDialog, vbtables::kCNationSelectDialog_group,
        with(Original_CNationSelectDialog_Construct), with(ours), normalize);
}

// Wrong: the close button's result not 1.
CNationSelectDialog* __fastcall WrongConstruct(CNationSelectDialog* self, void* edx, gfx::CGraphicsData* graphicsData,
                                               menus::CDrawThread* unused, std::uint32_t mode,
                                               std::uint32_t mostDerived) {
    CNationSelectDialog* const result =
        CNationSelectDialog_Construct(self, edx, graphicsData, unused, mode, mostDerived);
    self->close_button.command_id = 3;
    return result;
}

}  // namespace

S3RE_TEST(NationSelectDialogConstruct_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CNationSelectDialog_Construct, 800);
    S3RE_EXPECT(kit::g_dialogsThrown > 80);
}

S3RE_TEST(NationSelectDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
