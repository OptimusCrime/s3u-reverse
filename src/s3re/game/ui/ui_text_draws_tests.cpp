// In-process differential tests of the dialog GDI text code (wip/dialog-r10:
// ui_text_draws.cpp, ui_dialog_fonts.cpp, ui_edit_text.cpp), on the kit of
// member_test_kit.h. The GDI calls go to test/fake_gdi.h (with failures and
// the dialog calls), the surface's IDirectDrawSurface to scripted GetDC /
// ReleaseDC stubs, CSurface::CheckResult and Win32::ThrowWin32Error to
// recording stubs (ThrowWin32Error returns, so both versions go on past a
// failed VERIFY; its error code and message are not recorded: the message's
// allocator byte is uninitialized in some checks). Dialog::Font / Color,
// CScreenElement::ReleaseDC and GetClippedDC run for real.

#include "game/ui/controls_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/ui_message.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_dialog_gdi.h"
#include "test/difftest.h"
#include "msvc6/wstring.h"
#include "test/fake_gdi.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace s3re::game {

// The functions under test (ui_text_draws.cpp, ui_dialog_fonts.cpp).
DeviceContext __fastcall CScreenElement_GetClippedDC(ui::CScreenElement* self, void* edx, framework::CSurface* surface, std::int32_t left,
                                                     std::int32_t top, std::int32_t right, std::int32_t bottom);
std::int32_t __fastcall CStaticText_Draw(ui::CStaticText* self, void* edx, framework::CSurface* surface, const PixelRect* clip,
                                         const PixelRect* b);
std::int32_t __fastcall CScreenElement_GetLineHeight(ui::CScreenElement* self, void* edx, std::uint32_t unused);
void __fastcall DirectX_CSurface_ReleaseDC(s3re::game::framework::CSurface* self, void* edx, DeviceContext dc);
std::int32_t __fastcall CTextView_Reflow(ui::CTextView* self, void* edx);
std::int32_t __fastcall CTextView_Draw(ui::ElementThis<ui::CTextView>* self, void* edx, framework::CSurface* surface, const PixelRect* clip,
                                       const PixelRect* b);
std::int32_t __fastcall CListBox_Draw(ui::ElementThis<ui::CListBox>* self, void* edx, framework::CSurface* surface, const PixelRect* clip,
                                      const PixelRect* b);
std::uint32_t __fastcall CEditControl_OnKeyDown(ui::ElementThis<ui::CEditControl>* self, void* edx, ui::Message message);
using OnKeyDownFn = decltype(&CEditControl_OnKeyDown);
extern OnKeyDownFn Original_CEditControl_OnKeyDown;
std::uint32_t __fastcall CEditControl_OnChar(ui::ElementThis<ui::CEditControl>* self, void* edx, ui::Message message);
extern OnKeyDownFn Original_CEditControl_OnChar;
void __fastcall CEditControl_ScrollToCursor(ui::CEditControl* self, void* edx);
using ScrollToCursorFn = decltype(&CEditControl_ScrollToCursor);
extern decltype(&CEditControl_ScrollToCursor) Original_CEditControl_ScrollToCursor;
void __fastcall CEditControl_Draw(ui::ElementThis<ui::CEditControl>* self, void* edx, framework::CSurface* surface, const PixelRect* area,
                                           const PixelRect* b);
using EditDrawFn = decltype(&CEditControl_Draw);
extern decltype(&CEditControl_Draw) Original_CEditControl_Draw;

std::int32_t __fastcall CTextButton_Draw(ui::ElementThis<ui::CTextButton>* self, void* edx, framework::CSurface* surface, const PixelRect* area,
                                         const PixelRect* b);

using GetClippedDCFn = decltype(&CScreenElement_GetClippedDC);
using StaticTextDrawFn = decltype(&CStaticText_Draw);
using GetLineHeightFn = decltype(&CScreenElement_GetLineHeight);
using SurfaceReleaseDCFn = decltype(&DirectX_CSurface_ReleaseDC);
using ReflowFn = decltype(&CTextView_Reflow);
using TextViewDrawFn = decltype(&CTextView_Draw);
using ListBoxDrawFn = decltype(&CListBox_Draw);
extern GetClippedDCFn Original_CScreenElement_GetClippedDC;
extern StaticTextDrawFn Original_CStaticText_Draw;
extern GetLineHeightFn Original_CScreenElement_GetLineHeight;
extern decltype(&DirectX_CSurface_ReleaseDC) Original_DirectX_CSurface_ReleaseDC;
extern ReflowFn Original_CTextView_Reflow;
extern TextViewDrawFn Original_CTextView_Draw;
extern ListBoxDrawFn Original_CListBox_Draw;
extern decltype(&CTextButton_Draw) Original_CTextButton_Draw;

namespace {

namespace kit = ui::kit;
using kit::Call;

constexpr std::size_t kSurface = 0x3000;   // a CSurface
constexpr std::size_t kIface = 0x3040;     // its IDirectDrawSurface
constexpr std::size_t kIfaceTable = 0x3080;  // the interface's vtable (0x80 bytes)
constexpr std::size_t kClip = 0x3200;      // the clip rect argument
constexpr std::size_t kText = 0x3300;      // text characters

constexpr std::uint32_t kGetDCId = 0xc1000044u;
constexpr std::uint32_t kReleaseDCId = 0xc1000068u;
constexpr std::uint32_t kThrowId = 0x00610de0u;
constexpr std::uint32_t kCheckResultId = 0x005bf2e0u;
constexpr std::uint32_t kDialogSurfaceId = 0x00416870u;
constexpr std::uint32_t kGdiLogId = 0x6d1fffffu;

// Results of the scripted stubs, drawn from this per run.
test::Rng* g_script = nullptr;

std::int32_t __stdcall GetDCStub(std::uint32_t self, DeviceContext* dc) {
    const std::uint32_t args[1] = {self};
    kit::Record(kGetDCId, 0, args, 1, false);
    *dc = reinterpret_cast<DeviceContext>(static_cast<std::uintptr_t>(0xdc000000u + g_script->Below(0x10000)));
    static const std::int32_t kResults[] = {0, 0, 0, ui::gdi::kWasStillDrawing, ui::gdi::kSurfaceLost,
                                            static_cast<std::int32_t>(0x88760005)};
    return kResults[g_script->Below(6)];
}

std::int32_t __stdcall ReleaseDCStub(std::uint32_t self, DeviceContext dc) {
    const std::uint32_t args[2] = {self, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(dc))};
    kit::Record(kReleaseDCId, 0, args, 2, false);
    return g_script->Chance(1, 2) ? 0 : ui::gdi::kSurfaceLost;
}

void __fastcall ThrowStub(const char* expression, const char* file, std::uint32_t line, std::uint32_t,
                          const msvc6::String*) {
    const std::uint32_t args[3] = {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(expression)),
                                   static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(file)), line};
    kit::Record(kThrowId, 0, args, 3, false);
}

// Effects of the kit's stubs: CheckResult 0 mostly (ends the loops), else
// a lost surface or the result itself; Dialog::Surface the test surface.
std::uint32_t Effect(const Call& call, const std::uint32_t* raw) {
    if (call.callee == kCheckResultId) {
        const std::uint32_t pick = g_script->Below(4);
        return pick < 2 ? 0 : pick == 2 ? static_cast<std::uint32_t>(ui::gdi::kSurfaceLost) : raw[0];
    }
    if (call.callee == kDialogSurfaceId) {
        return static_cast<std::uint32_t>(kit::Current().base + kSurface);
    }
    return 0;
}

// Runs `body` with the GDI fakes and the scripted results of `seed`; the
// fakes' log goes into the kit's call log.
template <typename Body>
std::uint32_t WithFakes(test::Rng& args, Body body) {
    const std::uint64_t seed = args.Next64();
    test::Rng script(seed);
    g_script = &script;
    test::FakeGdi gdi(seed ^ 0x51d, true);
    gdi.EnableDialogCalls();
    gdi.Install();
    const std::uint32_t eax = body();
    gdi.Uninstall();
    for (std::uint32_t word : gdi.log()) {
        Call call{};
        call.callee = kGdiLogId;
        call.args[0] = word;
        kit::Current().log->push_back(call);
    }
    g_script = nullptr;
    return eax;
}

void RandomRect(test::Rng& rng, std::uint8_t* buffer, std::size_t offset) {
    std::int32_t r[4];
    if (rng.Chance(1, 8)) {
        rng.Fill(r, sizeof(r));
    } else {
        r[0] = rng.Range(-20, 640);
        r[1] = rng.Range(-20, 480);
        r[2] = r[0] + rng.Range(-4, 300);
        r[3] = r[1] + rng.Range(-4, 200);
    }
    std::memcpy(buffer + offset, r, sizeof(r));
}

// The surface, its interface with the scripted GetDC/ReleaseDC, the clip.
void SetUpSurface(test::Rng& rng, std::uint8_t* buffer) {
    kit::Link(buffer, kSurface + 8, kIface);
    kit::Link(buffer, kIface, kIfaceTable);
    kit::Put(buffer, kIfaceTable + 0x44, reinterpret_cast<std::uint32_t>(&GetDCStub));
    kit::Put(buffer, kIfaceTable + 0x68, reinterpret_cast<std::uint32_t>(&ReleaseDCStub));
    RandomRect(rng, buffer, kClip);
}

// A std::string at `offset` with its characters at kText (or none).
void RandomString(test::Rng& rng, std::uint8_t* buffer, std::size_t offset) {
    static const char* const kTexts[] = {"", "Holzfaeller", "Ein Text mit mehreren Worten", "x", "Spiel laden"};
    const char* text = kTexts[rng.Below(5)];
    const auto length = static_cast<std::uint32_t>(std::strlen(text));
    std::memcpy(buffer + kText, text, length + 1);
    buffer[offset] = static_cast<std::uint8_t>(rng.Next32());
    if (length == 0 && rng.Chance(1, 2)) {
        kit::Put(buffer, offset + 4, 0);
    } else {
        kit::Link(buffer, offset + 4, kText);
    }
    kit::Put(buffer, offset + 8, length);
    kit::Put(buffer, offset + 12, length + rng.Below(8));
}

void SetUpLabel(test::Rng& rng, std::uint8_t* buffer) {
    SetUpSurface(rng, buffer);
    RandomRect(rng, buffer, kit::kThis + 8);
    buffer[kit::kThis + 0x20] = rng.Chance(1, 3) ? 1 : 0;
    buffer[kit::kThis + 0x38] = rng.Chance(1, 3) ? static_cast<std::uint8_t>(rng.Range(1, 255)) : 0;
    RandomString(rng, buffer, kit::kThis + 0x28);
    static const std::uint32_t kTypes[] = {5, 5, 5, 7, 7, 12, 12, 0, 1, 2, 6, 11, 13};
    kit::Put(buffer, kit::kThis + 0x40, kTypes[rng.Below(13)]);
}

// A text view at kThis: vbptr +4 to its element, the client rect, line
// height (never 0), line limit (often none), format and a text of a few
// lines whose buffer's count byte keeps it from being freed.
constexpr std::size_t kViewText = 0x3400;
constexpr std::size_t kTextOut = 0x3600;  // the text after the run, by contents

void SetUpTextView(test::Rng& rng, std::uint8_t* buffer) {
    SetUpSurface(rng, buffer);
    kit::VbPtr(buffer, kit::kThis + 4, 0x500, 0);
    RandomRect(rng, buffer, kit::kThis + 0x3f0);
    kit::Put(buffer, kit::kThis + 0x40c, static_cast<std::uint32_t>(rng.Chance(1, 8) ? rng.Range(-5, -1)
                                                                                    : rng.Range(1, 30)));
    kit::Put(buffer, kit::kThis + 0x420,
             rng.Chance(1, 2) ? 0xffffffffu : static_cast<std::uint32_t>(rng.Range(0, 12)));
    kit::Put(buffer, kit::kThis + 0x428, rng.Next32());
    static const char* const kTexts[] = {"", "eine Zeile", "erste\nzweite\ndritte", "\n\n\n", "a\nb",
                                         "Spieler 1 hat gewonnen\nSpieler 2 auch\n"};
    const char* text = kTexts[rng.Below(6)];
    const auto length = static_cast<std::uint32_t>(std::strlen(text));
    buffer[kViewText - 1] = static_cast<std::uint8_t>(rng.Range(1, 0xfd));
    std::memcpy(buffer + kViewText, text, length + 1);
    const std::size_t string = kit::kThis + 0x410;
    if (length == 0 && rng.Chance(1, 2)) {
        kit::Put(buffer, string + 4, 0);
    } else {
        kit::Link(buffer, string + 4, kViewText);
    }
    kit::Put(buffer, string + 8, length);
    kit::Put(buffer, string + 12, length + rng.Below(4));
}

// Reflow's text may move to the heap (different blocks in the two runs):
// its characters and count byte are copied to kTextOut and the pointer
// replaced by a marker (the heap blocks are left alone).
void CanonicalText(std::uintptr_t base) {
    auto* text = reinterpret_cast<msvc6::String*>(base + kit::kThis + 0x410);
    auto* out = reinterpret_cast<std::uint8_t*>(base + kTextOut);
    if (text->ptr != nullptr && text->len < 256) {
        out[0] = static_cast<std::uint8_t>(text->ptr[-1]);
        std::memcpy(out + 1, text->ptr, text->len + 1);
    }
    if (text->ptr != nullptr) {
        text->ptr = reinterpret_cast<char*>(static_cast<std::uintptr_t>(0x7e7e0000u));
    }
}

// CTextView::Draw's `this` (the view + 0x434) at kThis: vbptr this - 0x430
// to its element, client rect, first line, line height, text, format.
void SetUpTextViewDraw(test::Rng& rng, std::uint8_t* buffer) {
    SetUpSurface(rng, buffer);
    kit::VbPtr(buffer, kit::kThis - 0x430, 0x200, 0);
    RandomRect(rng, buffer, kit::kThis - 0x44);
    kit::Put(buffer, kit::kThis - 0x34, rng.Chance(1, 8) ? rng.Next32() : rng.Below(20));
    kit::Put(buffer, kit::kThis - 0x28, rng.Chance(1, 8) ? rng.Next32() : rng.Below(30));
    RandomString(rng, buffer, kit::kThis - 0x24);
}

// CListBox::Draw's `this` (the element part) at kThis: vbptr this - 0x440,
// the flags and counts, the item vector (this - 0x24) with up to 8 items
// (first visible at most the count: IndexCheck's error path is not tested
// here).
constexpr std::size_t kItems = 0x3800;
constexpr std::size_t kItemText = 0x3900;

void SetUpListBoxDraw(test::Rng& rng, std::uint8_t* buffer) {
    SetUpSurface(rng, buffer);
    kit::VbPtr(buffer, kit::kThis - 0x440, 0x500, 1);
    RandomRect(rng, buffer, kit::kThis - 0x48);
    const std::uint32_t count = rng.Below(9);
    const std::uint32_t first = rng.Below(count + 1);
    buffer[kit::kThis - 0x54] = rng.Chance(1, 3) ? 1 : 0;
    kit::Put(buffer, kit::kThis - 0x50, rng.Chance(1, 8) ? rng.Next32() : rng.Below(30));
    kit::Put(buffer, kit::kThis - 0x34, first);
    kit::Put(buffer, kit::kThis - 0x30, rng.Below(12));
    static const std::uint32_t kSelections[] = {0, 1, 2, 0xffffffffu};
    kit::Put(buffer, kit::kThis - 0x2c, rng.Chance(1, 2) ? first + rng.Below(3) : kSelections[rng.Below(4)]);
    kit::Link(buffer, kit::kThis - 0x24 + 8, kItems);
    kit::Put(buffer, kit::kThis - 0x10, count);
    for (std::uint32_t k = 0; k < count; ++k) {
        static const std::uint32_t kLengths[] = {0, 1, 5, 12, 0x30};
        const std::uint32_t length = kLengths[rng.Below(5)];
        const std::size_t item = kItems + 16 * k;
        const std::size_t text = kItemText + 0x40 * k;
        if (length == 0 && rng.Chance(1, 2)) {
            kit::Put(buffer, item + 4, 0);
        } else {
            kit::Link(buffer, item + 4, text);
        }
        kit::Put(buffer, item + 8, length);
        buffer[text + length] = 0;
    }
}

// CTextButton::Draw's `this` (the element part) at kThis: vbptr this - 0x70,
// pressed / checked (this - 0x74 + 0x49 / + 0x4a), text, font id.
void SetUpTextButton(test::Rng& rng, std::uint8_t* buffer) {
    SetUpSurface(rng, buffer);
    kit::VbPtr(buffer, kit::kThis - 0x70, 0x300, 2);
    buffer[kit::kThis - 0x74 + 0x49] = rng.Chance(1, 3) ? 1 : 0;
    buffer[kit::kThis - 0x74 + 0x4a] = rng.Chance(1, 3) ? 1 : 0;
    static const std::uint32_t kFonts[] = {10, 10, 0, 1, 2, 5, 8, 9, 11, 13};
    kit::Put(buffer, kit::kThis - 0x8, kFonts[rng.Below(10)]);
    RandomString(rng, buffer, kit::kThis - 0x18);
}

// The edit control's element part at kThis: vbptr this - 0x6c, flags, the
// change functor (a fake object or none), the wide text (its buffer's count
// byte 1..0xfd so that it is never freed), the cursor.
constexpr std::size_t kWideText = 0x3400;
constexpr std::size_t kFunctor = 0x3780;

void SetUpEdit(test::Rng& rng, std::uint8_t* buffer) {
    kit::VbPtr(buffer, kit::kThis - 0x6c, 0x200, 3);
    kit::FakeObject(buffer, kFunctor);
    buffer[kit::kThis - 0x64] = rng.Chance(1, 4) ? 1 : 0;
    if (rng.Chance(1, 3)) {
        kit::Put(buffer, kit::kThis - 0x38, 0);
    } else {
        kit::Link(buffer, kit::kThis - 0x38, kFunctor);
    }
    buffer[kit::kThis - 0x2c] = rng.Chance(2, 3) ? 1 : 0;
    buffer[kit::kThis - 0x28] = rng.Chance(1, 4) ? 1 : 0;
    const std::uint32_t length = rng.Chance(1, 6) ? 0 : rng.Range(1, 40);
    auto* chars = reinterpret_cast<std::uint16_t*>(buffer + kWideText);
    for (std::uint32_t i = 0; i < length; ++i) {
        chars[i] = static_cast<std::uint16_t>(rng.Range(0x20, 0x7e));
    }
    chars[length] = 0;
    buffer[kWideText - 1] = static_cast<std::uint8_t>(rng.Range(1, 0xfd));
    const std::size_t string = kit::kThis - 0x24;
    if (length == 0 && rng.Chance(1, 2)) {
        kit::Put(buffer, string + 4, 0);
    } else {
        kit::Link(buffer, string + 4, kWideText);
    }
    kit::Put(buffer, string + 8, length);
    kit::Put(buffer, string + 12, length + rng.Below(4));
    const std::uint32_t kCursors[] = {0, length, length - 1, rng.Below(length + 1), length + 1, rng.Next32()};
    kit::Put(buffer, kit::kThis - 0x10, kCursors[rng.Below(6)]);
}

// The wide text after a run, by contents (see CanonicalText).
void CanonicalWideText(std::uintptr_t base) {
    auto* text = reinterpret_cast<msvc6::WString*>(base + kit::kThis - 0x24);
    auto* out = reinterpret_cast<std::uint8_t*>(base + kTextOut);
    if (text->ptr != nullptr && text->len < 128) {
        out[0] = reinterpret_cast<const std::uint8_t*>(text->ptr)[-1];
        std::memcpy(out + 2, text->ptr, 2 * (text->len + 1));
    }
    if (text->ptr != nullptr) {
        text->ptr = reinterpret_cast<std::uint16_t*>(static_cast<std::uintptr_t>(0x7e7e0000u));
    }
}

// OnChar's edit control: SetUpEdit plus the ASCII-only / any-character
// bytes and the maximum length.
void SetUpEditChar(test::Rng& rng, std::uint8_t* buffer) {
    SetUpEdit(rng, buffer);
    buffer[kit::kThis - 0x2b] = rng.Chance(1, 3) ? 1 : 0;
    buffer[kit::kThis - 0x2a] = rng.Chance(1, 2) ? 1 : 0;
    const std::uint32_t length = *reinterpret_cast<std::uint32_t*>(buffer + kit::kThis - 0x24 + 8);
    const std::uint32_t kMaxima[] = {0, length, length + 1, 0x20, rng.Next32()};
    kit::Put(buffer, kit::kThis - 0x8, kMaxima[rng.Below(5)]);
    // A cursor past the end makes substr throw std::out_of_range (_Xran) in
    // both; that path is the emulator spec's (the throw ends its run).
    kit::Put(buffer, kit::kThis - 0x10, rng.Below(length + 1));
}

// A character message: the backspace byte (+4) and the character (+6).
ui::Message RandomChar(test::Rng& args) {
    static const std::uint16_t kChars[] = {0x41, 0x7a, 0x35, 0x20, 0x2e, 0x08, 0x0d, 0x7f, 0xe4, 0xdf, 0xa0,
                                           0xffff, 0x3042, 0x20ac};
    ui::Message message{};
    args.Fill(&message, sizeof(message));
    message.key = static_cast<std::int8_t>(args.Chance(1, 2) ? 8 : args.Next32());
    const std::uint16_t c = args.Chance(1, 4) ? static_cast<std::uint16_t>(args.Below(0x100)) : kChars[args.Below(14)];
    std::memcpy(reinterpret_cast<std::uint8_t*>(&message) + 6, &c, sizeof(c));
    return message;
}

// ScrollToCursor's control at kThis: vbptr +4 (its element's rect gives
// the width), the wide text +0x4c (as in SetUpEdit), first visible +0x5c,
// cursor +0x60 (at most a little past the end).
void SetUpScroll(test::Rng& rng, std::uint8_t* buffer) {
    SetUpSurface(rng, buffer);
    const std::size_t element = kit::VbPtr(buffer, kit::kThis + 4, 0x300, 4);
    RandomRect(rng, buffer, element + 8);
    const std::uint32_t length = rng.Chance(1, 6) ? 0 : rng.Range(1, 60);
    auto* chars = reinterpret_cast<std::uint16_t*>(buffer + kWideText);
    for (std::uint32_t i = 0; i < length; ++i) {
        chars[i] = static_cast<std::uint16_t>(rng.Range(0x20, 0x7e));
    }
    chars[length] = 0;
    buffer[kWideText - 1] = static_cast<std::uint8_t>(rng.Range(1, 0xfd));
    const std::size_t string = kit::kThis + 0x4c;
    kit::Link(buffer, string + 4, kWideText);
    kit::Put(buffer, string + 8, length);
    kit::Put(buffer, string + 12, length + rng.Below(4));
    // First visible past the end makes substr throw (_Xran) in both: the
    // emulator spec's case. Here the cursor stays within the text.
    const std::uint32_t cursor = rng.Below(length + 1);
    const std::uint32_t kFirsts[] = {0, cursor, cursor + 2, cursor > 10 ? cursor - 10 : 0, rng.Below(cursor + 1)};
    kit::Put(buffer, kit::kThis + 0x5c, kFirsts[rng.Below(5)]);
    kit::Put(buffer, kit::kThis + 0x60, cursor);
}

// CEditControl::Draw's element part at kThis: vbptr this - 0x6c (the
// element's focus byte), the password byte, the wide text, first visible
// (within the text: past it substr throws), cursor.
void SetUpEditDraw(test::Rng& rng, std::uint8_t* buffer) {
    SetUpSurface(rng, buffer);
    const std::size_t element = kit::VbPtr(buffer, kit::kThis - 0x6c, 0x200, 5);
    buffer[element + 0x1c] = rng.Chance(3, 4) ? 1 : 0;
    buffer[kit::kThis - 0x29] = rng.Chance(1, 3) ? 1 : 0;
    const std::uint32_t length = rng.Chance(1, 6) ? 0 : rng.Range(1, 40);
    auto* chars = reinterpret_cast<std::uint16_t*>(buffer + kWideText);
    for (std::uint32_t i = 0; i < length; ++i) {
        chars[i] = static_cast<std::uint16_t>(rng.Chance(1, 10) ? rng.Range(0x80, 0xff) : rng.Range(0x20, 0x7e));
    }
    chars[length] = 0;
    buffer[kWideText - 1] = static_cast<std::uint8_t>(rng.Range(1, 0xfd));
    const std::size_t string = kit::kThis - 0x24;
    kit::Link(buffer, string + 4, kWideText);
    kit::Put(buffer, string + 8, length);
    kit::Put(buffer, string + 12, length);
    const std::uint32_t first = rng.Chance(1, 2) ? 0 : rng.Below(length + 1);
    kit::Put(buffer, kit::kThis - 0x14, first);
    // (A cursor past the end makes GetTextExtentPoint32A read past the
    // heap copy of the text, different bytes in the two runs: the emulator
    // spec's case.)
    kit::Put(buffer, kit::kThis - 0x10, first + rng.Below(length + 1 - first));
}

ui::Message RandomKey(test::Rng& args) {
    static const std::int8_t kKeys[] = {0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x2d, 0x2e, 0x2e, 0x22, 0x2f, 0x41, -0x70};
    ui::Message message{};
    args.Fill(&message, sizeof(message));
    message.key = kKeys[args.Below(13)];
    return message;
}

struct Functions {
    GetClippedDCFn getClippedDC = &CScreenElement_GetClippedDC;
    StaticTextDrawFn staticTextDraw = &CStaticText_Draw;
    GetLineHeightFn getLineHeight = &CScreenElement_GetLineHeight;
    SurfaceReleaseDCFn surfaceReleaseDC = &DirectX_CSurface_ReleaseDC;
    ReflowFn reflow = &CTextView_Reflow;
    TextViewDrawFn textViewDraw = &CTextView_Draw;
    ListBoxDrawFn listBoxDraw = &CListBox_Draw;
    ListBoxDrawFn textButtonDraw = test::AnyFunction(&CTextButton_Draw);
    OnKeyDownFn onKeyDown = &CEditControl_OnKeyDown;
    OnKeyDownFn onChar = &CEditControl_OnChar;
    ScrollToCursorFn scrollToCursor = &CEditControl_ScrollToCursor;
    EditDrawFn editDraw = &CEditControl_Draw;
};

bool CompareAll(test::Context& ctx, const Functions& ours, int cases) {
    const Functions original{Original_CScreenElement_GetClippedDC, Original_CStaticText_Draw,
                             Original_CScreenElement_GetLineHeight, test::AnyFunction(Original_DirectX_CSurface_ReleaseDC),
                             Original_CTextView_Reflow, Original_CTextView_Draw,
                             Original_CListBox_Draw, test::AnyFunction(Original_CTextButton_Draw), Original_CEditControl_OnKeyDown,
                             Original_CEditControl_OnChar, test::AnyFunction(Original_CEditControl_ScrollToCursor),
                             test::AnyFunction(Original_CEditControl_Draw)};
    kit::Stubs stubs;
    stubs.This<kCheckResultId, 2>().Cdecl<kDialogSurfaceId, 0>().This<0x00417480, 3>().This<0x0041ad70, 3>().This<0x00419630, 0>().This<0x0041a570, 0>().This<0x004187d0, 3>().Cdecl<0x00416c50, 0>();
    test::PatchJump(kThrowId, reinterpret_cast<const void*>(&ThrowStub));
    bool ok = true;

    auto clipped = [](GetClippedDCFn fn) {
        return [fn](std::uintptr_t base, test::Rng& args) {
            return WithFakes(args, [&] {
                const PixelRect clip = *reinterpret_cast<const PixelRect*>(base + kClip);
                return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                    fn(test::AnyPointer(base + kit::kThis), nullptr, reinterpret_cast<s3re::game::framework::CSurface*>(base + kSurface), clip.left, clip.top,
                       clip.right, clip.bottom)));
            });
        };
    };
    ok = ok && kit::Compare(
                   ctx, "CScreenElement::GetClippedDC",
                   cases, [](test::Rng& rng, std::uint8_t* buffer) { SetUpSurface(rng, buffer); },
                   clipped(original.getClippedDC), clipped(ours.getClippedDC), 0xffffffffu, &Effect);

    auto draw = [](StaticTextDrawFn fn) {
        return [fn](std::uintptr_t base, test::Rng& args) {
            const std::uint32_t b = args.Next32();
            return WithFakes(args, [&] {
                return static_cast<std::uint32_t>(fn(reinterpret_cast<ui::CStaticText*>(base + kit::kThis), nullptr,
                                                     reinterpret_cast<s3re::game::framework::CSurface*>(base + kSurface),
                                                     reinterpret_cast<const PixelRect*>(base + kClip),
                                                     reinterpret_cast<const PixelRect*>(b)));
            });
        };
    };
    ok = ok && kit::Compare(ctx, "CStaticText::Draw", cases, &SetUpLabel, draw(original.staticTextDraw),
                            draw(ours.staticTextDraw), 0xffffffffu, &Effect);

    auto lineHeight = [](GetLineHeightFn fn) {
        return [fn](std::uintptr_t base, test::Rng& args) {
            const std::uint32_t unused = args.Next32();
            return WithFakes(args, [&] {
                return static_cast<std::uint32_t>(fn(reinterpret_cast<ui::CScreenElement*>(base + kit::kThis), nullptr, unused));
            });
        };
    };
    ok = ok && kit::Compare(
                   ctx, "CScreenElement::GetLineHeight", cases,
                   [](test::Rng& rng, std::uint8_t* buffer) { SetUpSurface(rng, buffer); },
                   lineHeight(original.getLineHeight), lineHeight(ours.getLineHeight), 0xffffffffu, &Effect);

    auto release = [](SurfaceReleaseDCFn fn) {
        return [fn](std::uintptr_t base, test::Rng& args) {
            const auto dc = reinterpret_cast<DeviceContext>(static_cast<std::uintptr_t>(args.Next32()));
            return WithFakes(args, [&] {
                fn(reinterpret_cast<framework::CSurface*>(base + kSurface), nullptr, dc);
                return 0;
            });
        };
    };
    ok = ok && kit::Compare(
                   ctx, "DirectX::CSurface::ReleaseDC", cases,
                   [](test::Rng& rng, std::uint8_t* buffer) { SetUpSurface(rng, buffer); },
                   release(original.surfaceReleaseDC), release(ours.surfaceReleaseDC), 0xffffffffu, &Effect);

    auto reflow = [](ReflowFn fn) {
        return [fn](std::uintptr_t base, test::Rng& args) {
            const std::uint32_t eax = WithFakes(args, [&] {
                return static_cast<std::uint32_t>(fn(reinterpret_cast<ui::CTextView*>(base + kit::kThis), nullptr));
            });
            CanonicalText(base);
            return eax;
        };
    };
    ok = ok && kit::Compare(ctx, "CTextView::Reflow", cases, &SetUpTextView, reflow(original.reflow),
                            reflow(ours.reflow), 0xffffffffu, &Effect);

    auto viewDraw = [](auto fn) {
        return [fn](std::uintptr_t base, test::Rng& args) {
            const std::uint32_t b = args.Next32();
            return WithFakes(args, [&] {
                return static_cast<std::uint32_t>(fn(test::AnyPointer(base + kit::kThis), nullptr,
                                                     reinterpret_cast<s3re::game::framework::CSurface*>(base + kSurface),
                                                     reinterpret_cast<const PixelRect*>(base + kClip), reinterpret_cast<const PixelRect*>(b)));
            });
        };
    };
    ok = ok && kit::Compare(ctx, "CTextView::Draw", cases, &SetUpTextViewDraw, viewDraw(original.textViewDraw),
                            viewDraw(ours.textViewDraw), 0xffffffffu, &Effect);
    ok = ok && kit::Compare(ctx, "CListBox::Draw", cases, &SetUpListBoxDraw, viewDraw(original.listBoxDraw),
                            viewDraw(ours.listBoxDraw), 0xffffffffu, &Effect);
    ok = ok && kit::Compare(ctx, "CTextButton::Draw", cases, &SetUpTextButton, viewDraw(original.textButtonDraw),
                            viewDraw(ours.textButtonDraw), 0xffffffffu, &Effect);

    auto keyDown = [](OnKeyDownFn fn) {
        return [fn](std::uintptr_t base, test::Rng& args) {
            const ui::Message message = RandomKey(args);
            const std::uint32_t eax = fn(reinterpret_cast<ui::ElementThis<ui::CEditControl>*>(base + kit::kThis), nullptr, message);
            CanonicalWideText(base);
            return eax;
        };
    };
    ok = ok && kit::Compare(ctx, "CEditControl::OnKeyDown", cases, &SetUpEdit, keyDown(original.onKeyDown),
                            keyDown(ours.onKeyDown), 0xffffffffu, &Effect);

    auto onChar = [](OnKeyDownFn fn) {
        return [fn](std::uintptr_t base, test::Rng& args) {
            const ui::Message message = RandomChar(args);
            const std::uint32_t eax = fn(reinterpret_cast<ui::ElementThis<ui::CEditControl>*>(base + kit::kThis), nullptr, message);
            CanonicalWideText(base);
            return eax;
        };
    };
    ok = ok && kit::Compare(ctx, "CEditControl::OnChar", cases, &SetUpEditChar, onChar(original.onChar),
                            onChar(ours.onChar), 0xffffffffu, &Effect);

    auto scroll = [](ScrollToCursorFn fn) {
        return [fn](std::uintptr_t base, test::Rng& args) {
            WithFakes(args, [&] { return (fn(reinterpret_cast<ui::CEditControl*>(base + kit::kThis), nullptr), 0u); });
            return 0;
        };
    };
    auto editDraw = [](EditDrawFn fn) {
        return [fn](std::uintptr_t base, test::Rng& args) {
            const std::uint32_t b = args.Next32();
            return WithFakes(args, [&] {
                fn(reinterpret_cast<ui::ElementThis<ui::CEditControl>*>(base + kit::kThis), nullptr, reinterpret_cast<s3re::game::framework::CSurface*>(base + kSurface),
                   reinterpret_cast<const PixelRect*>(base + kClip), reinterpret_cast<const PixelRect*>(b));
                return 0u;
            });
        };
    };
    ok = ok && kit::Compare(ctx, "CEditControl::Draw", cases, &SetUpEditDraw, editDraw(original.editDraw),
                            editDraw(ours.editDraw), 0xffffffffu, &Effect);

    // ScrollToCursor itself is stubbed for the key and character tests.
    test::UnpatchJump(0x00419630);
    ok = ok && kit::Compare(ctx, "CEditControl::ScrollToCursor", cases, &SetUpScroll,
                            scroll(original.scrollToCursor), scroll(ours.scrollToCursor), 0xffffffffu, &Effect);
    test::PatchJump(0x00419630, kit::ThisStubFor<0x00419630>(std::make_index_sequence<0>{}));

    test::UnpatchJump(kThrowId);
    return ok;
}

// Wrong versions for the harness check.
DeviceContext __fastcall WrongGetClippedDC(ui::CScreenElement* self, void* edx, framework::CSurface* surface, std::int32_t left,
                                           std::int32_t top, std::int32_t right, std::int32_t bottom) {
    return CScreenElement_GetClippedDC(self, edx, surface, left, top, right, bottom + 1);  // one row more
}
std::int32_t __fastcall WrongStaticTextDraw(ui::CStaticText* self, void* edx, framework::CSurface* surface,
                                            const PixelRect* clip, const PixelRect* b) {
    self->unk38 = self->unk38 == 0 ? 1 : 0;  // highlight inverted
    const std::int32_t result = CStaticText_Draw(self, edx, surface, clip, b);
    self->unk38 = self->unk38 == 0 ? 1 : 0;
    return result;
}
std::int32_t __fastcall WrongGetLineHeight(ui::CScreenElement* self, void* edx, std::uint32_t unused) {
    return CScreenElement_GetLineHeight(self, edx, unused) + 1;
}
void __fastcall WrongSurfaceReleaseDC(s3re::game::framework::CSurface* self, void* edx, DeviceContext) {
    DirectX_CSurface_ReleaseDC(self, edx, nullptr);  // not the DC it was given
}
std::int32_t __fastcall WrongTextViewDraw(ui::ElementThis<ui::CTextView>* self, void* edx, framework::CSurface* surface, const PixelRect* clip,
                                          const PixelRect* b) {
    auto& first = *reinterpret_cast<std::int32_t*>(reinterpret_cast<std::uintptr_t>(self) - 0x34);
    first += 1;  // one line further down
    const std::int32_t result = CTextView_Draw(self, edx, surface, clip, b);
    first -= 1;
    return result;
}
std::int32_t __fastcall WrongListBoxDraw(ui::ElementThis<ui::CListBox>* self, void* edx, framework::CSurface* surface, const PixelRect* clip,
                                         const PixelRect* b) {
    auto& selection = *reinterpret_cast<std::uint32_t*>(reinterpret_cast<std::uintptr_t>(self) - 0x2c);
    selection += 1;  // the item below highlighted
    const std::int32_t result = CListBox_Draw(self, edx, surface, clip, b);
    selection -= 1;
    return result;
}
std::int32_t __fastcall WrongTextButtonDraw(ui::ElementThis<ui::CTextButton>* self, void* edx, framework::CSurface* surface, const PixelRect* area,
                                            const PixelRect* b) {
    auto& checked = *reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uintptr_t>(self) - 0x74 + 0x4a);
    const std::uint8_t saved = checked;
    checked = 0;  // ignores IsChecked
    const std::int32_t result = CTextButton_Draw(self, edx, surface, area, b);
    checked = saved;
    return result;
}
std::uint32_t __fastcall WrongOnKeyDown(ui::ElementThis<ui::CEditControl>* self, void* edx, ui::Message message) {
    if (message.key == 0x25) {  // noqa-style: a virtual key code
        message.key = 0x24;  // Left goes to the start
    }
    return CEditControl_OnKeyDown(self, edx, message);
}
std::uint32_t __fastcall WrongOnChar(ui::ElementThis<ui::CEditControl>* self, void* edx, ui::Message message) {
    auto& maximum = *reinterpret_cast<std::uint32_t*>(reinterpret_cast<std::uintptr_t>(self) - 0x8);
    const std::uint32_t saved = maximum;
    maximum = 0xffffffffu;  // no length limit
    const std::uint32_t result = CEditControl_OnChar(self, edx, message);
    maximum = saved;
    return result;
}
std::int32_t __fastcall WrongScrollToCursor(ui::CEditControl* self, void* edx) {
    auto& cursor = *reinterpret_cast<std::int32_t*>(reinterpret_cast<std::uintptr_t>(self) + 0x60);
    cursor += 1;  // scrolls to the character after the cursor
    const std::int32_t result = (CEditControl_ScrollToCursor(self, edx), 0u);
    cursor -= 1;
    return result;
}
std::uint32_t __fastcall WrongEditDraw(ui::ElementThis<ui::CEditControl>* self, void* edx, framework::CSurface* surface, const PixelRect* area,
                                       const PixelRect* b) {
    auto& password = *reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uintptr_t>(self) - 0x29);
    const std::uint8_t saved = password;
    password = 0;  // passwords shown
    CEditControl_Draw(self, edx, surface, area, b);
    const std::uint32_t result = 0;
    password = saved;
    return result;
}
std::int32_t __fastcall WrongReflow(ui::CTextView* self, void* edx) {
    auto& limit = *reinterpret_cast<std::int32_t*>(reinterpret_cast<std::uintptr_t>(self) + 0x420);
    const std::int32_t saved = limit;
    if (limit != -1) {
        limit += 1;  // one line more allowed
    }
    CTextView_Reflow(self, edx);
    limit = saved;
    return saved;
}

}  // namespace

S3RE_TEST(UiTextDraws_MatchOriginal) {
    CompareAll(ctx, Functions{}, 1500);
}

S3RE_TEST(UiTextDraws_ComparisonDetectsWrongImplementation) {
    const struct {
        const char* name;
        void (*patch)(Functions&);
    } kWrong[] = {
        {"CScreenElement::GetClippedDC", [](Functions& f) { f.getClippedDC = test::AnyFunction(reinterpret_cast<ui::CScreenElement*>(&WrongGetClippedDC)); }},
        {"CStaticText::Draw", [](Functions& f) { f.staticTextDraw = &WrongStaticTextDraw; }},
        {"CScreenElement::GetLineHeight", [](Functions& f) { f.getLineHeight = &WrongGetLineHeight; }},
        {"DirectX::CSurface::ReleaseDC", [](Functions& f) { f.surfaceReleaseDC = &WrongSurfaceReleaseDC; }},
        {"CTextView::Reflow", [](Functions& f) { f.reflow = reinterpret_cast<ReflowFn>(&WrongReflow); }},
        {"CTextView::Draw", [](Functions& f) { f.textViewDraw = &WrongTextViewDraw; }},
        {"CListBox::Draw", [](Functions& f) { f.listBoxDraw = &WrongListBoxDraw; }},
        {"CTextButton::Draw", [](Functions& f) { f.textButtonDraw = test::AnyFunction(&WrongTextButtonDraw); }},
        {"CEditControl::OnKeyDown", [](Functions& f) { f.onKeyDown = &WrongOnKeyDown; }},
        {"CEditControl::OnChar", [](Functions& f) { f.onChar = &WrongOnChar; }},
        {"CEditControl::ScrollToCursor", [](Functions& f) { f.scrollToCursor = reinterpret_cast<ScrollToCursorFn>(&WrongScrollToCursor); }},
        {"CEditControl::Draw", [](Functions& f) { f.editDraw = test::AnyFunction(&WrongEditDraw); }},
    };
    for (const auto& wrong : kWrong) {
        Functions candidate;
        wrong.patch(candidate);
        test::Context quiet("wrong", 11, true);
        if (!S3RE_EXPECT(!CompareAll(quiet, candidate, 1500))) {
            ctx.Fail(__FILE__, __LINE__, "  the wrong %s was not caught", wrong.name);
        }
    }
}

}  // namespace s3re::game
