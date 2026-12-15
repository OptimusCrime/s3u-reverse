// The text view's line count (Dirk\dialog.cpp, wip/dialog-r10). VERIFY
// checks and DC helpers: ui_dialog_gdi.h; the text view's fields:
// ui_text_view_layout.cpp and re/ui_classes.md.
//
// CTextView::Reflow (0x00420eb0; this = the text view's start, its element
//   through the vbptr at +4): the measuring box {client left (+0x3f0), 0,
//   client right (+0x3f8), 10000} is kept over all rounds (DT_CALCRECT
//   changes it). Each round: the dialog surface's DC (Dialog::Surface, the
//   GetDC retry loop), SelectObject Dialog::Font(5) (VERIFY line 0xacc; the
//   message's allocator byte is uninitialized), DrawTextA of the whole text
//   (+0x410; length -1) with the view's format (+0x428) | DT_CALCRECT,
//   DirectX::CSurface::ReleaseDC 0x421210 on a second Dialog::Surface();
//   lines (+0x408) = (line height (+0x40c) + height - 1) / line height
//   (signed). While there is a line limit (+0x420, -1 = none) and more lines
//   (signed), the first line is dropped (the text from just after its first
//   "\n": find, substr, assign; the temporaries' destructors inlined as in
//   the original) and the text measured again. EAX = the limit.
// DirectX::CSurface::ReleaseDC (0x00421210): thiscall (dc) ret 4: the
//   interface's ReleaseDC, checked by CheckResult "CSurface::DDReleaseDC",
//   once more on DDERR_SURFACELOST. EAX = CheckResult's.

#include "game/call.h"
#include "game/tables.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_dialog_gdi.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <windows.h>

#include <cstdint>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_strings.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);
// msvc6/string.cpp
// msvc6/string_search.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/screen_element.cpp
std::uint32_t __cdecl Dialog_Surface();
// ui/ui_text_reflow.cpp
std::int32_t __fastcall DirectX_CSurface_ReleaseDC(game::ui::gdi::Surface* self, void*, HDC dc);

namespace {

using namespace ui::gdi;
using msvc6::String;

constexpr std::uintptr_t kSurfaceReleaseDC = 0x00421210;   // DirectX::CSurface::ReleaseDC (ours)
constexpr std::uintptr_t kMemmove = 0x0061e860;            // the game's memmove


// CTextView fields (from its start).
namespace tv {
constexpr std::int32_t kClientLeft = 0x3f0;
constexpr std::int32_t kClientRight = 0x3f8;
constexpr std::int32_t kLines = 0x408;
constexpr std::int32_t kLineHeight = 0x40c;
constexpr std::int32_t kText = 0x410;
constexpr std::int32_t kMaxLines = 0x420;  // -1: no limit
constexpr std::int32_t kFormat = 0x428;
}  // namespace tv

constexpr std::int32_t kNoLimit = -1;
constexpr LONG kMeasureHeight = 10000;
constexpr std::uint32_t kStaticTextFont = 5;
constexpr std::uint32_t kLineSelectFont = 0xacc;
constexpr std::uint32_t kCalcRect = 0x400;  // DT_CALCRECT
constexpr std::int32_t kWholeText = -1;     // DrawTextA's length: up to the zero
constexpr std::uint32_t kNewline = '\n';

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: the text view's fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

void Tidy(String* s, bool built) { s->Tidy(built ? 1 : 0); }

// 0x4210c0..0x4211d8: the text after its first "\n" (all of it when there
// is none: npos + 1 = 0).
void DropFirstLine(String* text) {
    String newline{};
    Tidy(&newline, false);
    newline.AssignRepeat(1, kNewline);
    const std::uint32_t at =
        text->Find(Chars(newline), 0, newline.len) + 1;

    String rest{};
    Tidy(&rest, false);
    rest.AssignSubstr(text, at, 0xffffffffu);
    text->AssignSubstr(&rest, 0, g_stringNpos.get());
    rest.Erase(0, g_stringNpos.get());
    Tidy(&rest, true);

    // The newline string's destructor, inlined: _Split, erase(0, npos), _Tidy(true).
    newline.Split();
    std::uint32_t count = g_stringNpos.get();
    if (newline.len < count) {
        count = newline.len;
    }
    if (count != 0) {
        S3RE_CALL(kMemmove, msvc6::Crt_memmove)(newline.ptr, newline.ptr + count, newline.len - count);
        const std::uint32_t length = newline.len - count;
        if (newline.Grow(length, 0)) {
            newline.Eos(length);
        }
    }
    Tidy(&newline, true);
}

Surface* DialogSurface() { return reinterpret_cast<Surface*>(S3RE_CALL(kDialogSurface, Dialog_Surface)()); }

}  // namespace

// Purpose: Releases a surface's GDI device context (repeated once when the
// surface was lost).
std::int32_t __fastcall DirectX_CSurface_ReleaseDC(Surface* self, void*, HDC dc) {
    return SurfaceReleaseDC(self, dc);
}

// Purpose: Counts the lines of a text view's text at its width; with a line
// limit, drops the oldest lines until the text fits it (a log window).
std::int32_t __fastcall CTextView_Reflow(ui::CTextView* self, void*) {
    RECT box{Field<LONG>(reinterpret_cast<std::uintptr_t>(self), tv::kClientLeft), 0, Field<LONG>(reinterpret_cast<std::uintptr_t>(self), tv::kClientRight), kMeasureHeight};
    auto* text = &Field<String>(reinterpret_cast<std::uintptr_t>(self), tv::kText);
    for (;;) {
        HDC dc = nullptr;
        SurfaceGetDC(DialogSurface(), &dc);
        if (g_importSelectObject.get()(dc, reinterpret_cast<void*>(Font(kStaticTextFont))) == nullptr) {
            ThrowVerify(texts::kSelectStaticTextFont, kLineSelectFont, 0);
        }
        const std::int32_t height = g_importDrawTextA.get()(dc, Chars(*text), kWholeText, &box,
                                                            Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self), tv::kFormat) | kCalcRect);
        S3RE_CALL(kSurfaceReleaseDC, DirectX_CSurface_ReleaseDC)(
            reinterpret_cast<game::ui::gdi::Surface*>(DialogSurface()), nullptr, dc);
        const std::int32_t lineHeight = Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), tv::kLineHeight);
        // lea eax, [ecx + esi - 1] wraps; idiv is signed.
        const auto sum = static_cast<std::int32_t>(static_cast<std::uint32_t>(lineHeight) +
                                                   static_cast<std::uint32_t>(height) - 1);
        Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), tv::kLines) = sum / lineHeight;
        const std::int32_t limit = Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), tv::kMaxLines);
        if (limit == kNoLimit || Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), tv::kLines) <= limit) {
            break;
        }
        DropFirstLine(text);
    }
    return Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), tv::kMaxLines);
}

using SurfaceReleaseDCHookFn = std::int32_t(__fastcall*)(Surface* self, void* edx, HDC dc);

S3RE_HOOK(0x00421210, DirectX_CSurface_ReleaseDC, SurfaceReleaseDCHookFn,
          Original_DirectX_CSurface_ReleaseDC, DirectX_CSurface_ReleaseDC);
S3RE_HOOK(0x00420eb0, CTextView_Reflow, decltype(&CTextView_Reflow), Original_CTextView_Reflow, CTextView_Reflow);

}  // namespace s3re::game
