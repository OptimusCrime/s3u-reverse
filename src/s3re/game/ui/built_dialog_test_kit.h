#pragma once

// For the tests of the dialogs that are real C++ classes, whose bases and
// members the compiler builds and destroys. CompareDialogConstructors runs a
// dialog's constructor with those of its bases and members on both sides:
// what they call is stubbed, one case in three makes the n-th recorded call
// throw (the unwinding is compared through the object's bytes and the
// calls), and operator new gives blocks of the test's buffer behind the
// dialog, so that the controls made there are compared too.
// CompareDialogDestructors builds a whole dialog, gives its members made-up
// texts and tooltips (MadeUp) and destroys it.

#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/built_control_test_kit.h"
#include "game/ui/controls_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"
#include "watcom/value_vectors.h"
#if S3RE_WITH_TESTS
#include <windows.h>
#endif

#include <cstddef>
#include <cstdint>
#include <cstring>

#if S3RE_WITH_TESTS
namespace s3re::game {
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
}  // namespace s3re::game

namespace s3re::game::ui::kit {

inline constexpr std::uint32_t kThrewOutOfMemory = 0xdead;
inline constexpr std::size_t kGroupVbptr = 0x38 + 4;  // the vbptr of a dialog's CScreenGroup part

// Where a dialog lies in the buffer: at kThis, or, too big for that, behind
// the usual buffer, with room after it for what it allocates or, when it is
// about to be destroyed, for its members' strings and tooltips.
inline constexpr std::size_t kBigDialogRoom = 0x3000;
template <typename Dialog>
inline constexpr bool kBigDialog = kThis + sizeof(Dialog) + 0x400 >= kVtable;
template <typename Dialog>
inline constexpr std::size_t kDialogAt = kBigDialog<Dialog> ? kBytes : kThis;
template <typename Dialog>
inline constexpr std::size_t kDialogBytes =
    kBigDialog<Dialog> ? (kBytes + sizeof(Dialog) + kBigDialogRoom + 0xf) & ~std::size_t{0xf} : kBytes;
// The end of the buffer that objects may lie in.
inline std::size_t ObjectBytes() { return Current().bytes == kBytes ? kVtable : Current().bytes; }

struct DialogRun {
    int calls = 0;
    int throwAt = -1;               // the recorded call that throws, or none
    std::uint32_t failingSize = 0;  // operator new gives no memory for blocks of this size
    std::uint32_t salt = 0;         // makes the results differ from case to case
    std::uint32_t extraLineHeight = 0;  // added to the lines' height
    std::uintptr_t heap = 0;        // operator new's next block; 0: g_blocks
    std::uintptr_t lastLabel = 0;   // the last block in the buffer for a CStaticText
};
inline DialogRun g_dialogRun;
inline int g_dialogsThrown = 0;     // cases whose run threw (and unwound)

// Every recorded call (Effect of member_test_kit.h): a value fixed by the
// case and the call (often 0, or a false bool with other bits set), or the
// planned exception.
inline std::uint32_t DialogEffect(const Call& call, const std::uint32_t*) {
    if (g_dialogRun.calls++ == g_dialogRun.throwAt && call.callee != msvc6::kOperatorDelete) {
        g_dialogRun.heap = 0;  // the exception's texts: not compared
        S3RE_CALL(0x00610960, Win32_ThrowOutOfMemory)(texts::kLpCell.c_str(), texts::kDialogFile.c_str(), 1);
    }
    std::uint32_t hash = (call.callee ^ g_dialogRun.salt) * 2654435761u;
    for (std::uint32_t i = 0; i < call.count && i < 8; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    hash ^= hash >> 9;
    return (hash & 0x300) == 0 ? 0 : (hash & 0x400) != 0 ? hash & ~0xffu : hash;
}

// Whether a control made by the constructor is there to be compared.
inline bool InBuffer(const void* object) {
    return reinterpret_cast<std::uintptr_t>(object) - Current().base < ObjectBytes();
}

inline std::uint32_t __cdecl DialogNew(std::uint32_t size) {
    if (size == g_dialogRun.failingSize) {
        g_dialogRun.heap = 0;  // (an exception follows)
        return 0;
    }
    const std::uintptr_t block = g_dialogRun.heap;
    const std::uint32_t bytes = (size + 7) & ~7u;
    if (block == 0 || block + bytes > Current().base + ObjectBytes()) {
        g_dialogRun.heap = 0;
        return ArenaNew(size);
    }
    g_dialogRun.heap += bytes;
    if (size == sizeof(CStaticText)) {
        g_dialogRun.lastLabel = block;
    }
    return static_cast<std::uint32_t>(block);
}

// The graphics data's texts (by id; now and then none) and pictures.
inline const char* __fastcall TextStub(gfx::CGraphicsData*, void*, std::uint32_t id, std::uint32_t player) {
    const std::uint32_t values[2] = {id, player};
    Record(0x005faaa0, 0, values, 2, false);  // (ECX: Dialog::GraphicsData's result)
    static const char* const kTexts[] = {"OK", "", "A label that is longer than the others", nullptr, "Text 5"};
    return kTexts[(id + g_dialogRun.salt % 5) % 5];
}
inline std::uint32_t* __fastcall PictureStub(std::uint32_t self, void*, std::uint32_t* out, std::uint32_t id) {
    *out = Record(0x005fac70, self, &id, 1, false);
    return out;
}
inline std::uint32_t __fastcall LineHeightStub(std::uint32_t self, void*, std::uint32_t font) {
    Record(0x004168d0, self, &font, 1, false);
    return 9 + font + g_dialogRun.extraLineHeight;
}

// A call with a string by contents (its allocator byte is never read).
inline std::uint32_t RecordText(std::uint32_t callee, std::uint32_t self, const msvc6::String& text) {
    std::uint32_t values[2] = {text.len, 0};
    for (std::uint32_t i = 0; i < text.len; ++i) {
        values[1] = values[1] * 31 + static_cast<std::uint8_t>(text.ptr[i]);
    }
    return Record(callee, self, values, 2, false);
}
inline std::uint32_t __fastcall ViewTextStub(std::uint32_t self, void*, const msvc6::String* text) {
    return RecordText(0x00420890, self, *text);
}

// What the constructors of the controls call, for builds with and without a
// comparison.
class DialogStubs {
public:
    DialogStubs() {
        stubs.Cdecl<0x004168c0, 0>()   // Dialog::GraphicsData
            .This<0x0041e380, 3>()     // CVScrollBar::SetRange
            .This<0x0041f550, 0>()     // CListBox::UpdateLayout
            .This<0x00420d90, 0>()     // CTextView::UpdateLayout
            .This<0x00420d60, 1>();    // CTextView::ScrollTo
    }
    Stubs stubs;

private:
    FakeClock clock_;
    test::ScopedJump new_{msvc6::kOperatorNew, reinterpret_cast<const void*>(&DialogNew)};
    test::ScopedJump delete_{msvc6::kOperatorDelete, reinterpret_cast<const void*>(&RecordedDelete)};
    test::ScopedJump text_{0x005faaa0, reinterpret_cast<const void*>(&TextStub)};
    test::ScopedJump picture_{0x005fac70, reinterpret_cast<const void*>(&PictureStub)};
    test::ScopedJump viewText_{0x00420890, reinterpret_cast<const void*>(&ViewTextStub)};  // CTextView::SetText
    test::ScopedJump lineHeight_{0x004168d0, reinterpret_cast<const void*>(&LineHeightStub)};
};

// What a list box's constructor measures its font with: the dialog surface
// (its IDirectDrawSurface answers GetDC and ReleaseDC), the font and two GDI
// functions. Every call succeeds and is recorded.
class ListBoxFontStubs {
public:
    ListBoxFontStubs() {
        stubs_.Std<0x004168a0, 1>();  // Dialog::Font
        interfaceTable()[0x44 / 4] = reinterpret_cast<const void*>(&GetDCStub);
        interfaceTable()[0x68 / 4] = reinterpret_cast<const void*>(&ReleaseDCStub);
        const void* const select = reinterpret_cast<const void*>(&SelectStub);
        const void* const metrics = reinterpret_cast<const void*>(&MetricsStub);
        test::PatchBytes(g_importSelectObject.address(), &select, sizeof(select));
        test::PatchBytes(g_importGetTextMetricsA.address(), &metrics, sizeof(metrics));
    }
    ~ListBoxFontStubs() {
        test::UnpatchBytes(g_importGetTextMetricsA.address());
        test::UnpatchBytes(g_importSelectObject.address());
    }
    ListBoxFontStubs(const ListBoxFontStubs&) = delete;
    ListBoxFontStubs& operator=(const ListBoxFontStubs&) = delete;

private:
    static const void** interfaceTable() {
        static const void* table[64] = {};
        return table;
    }
    // A CSurface as far as it is read: its IDirectDrawSurface at +8.
    static void* __cdecl SurfaceStub() {
        static const void* const* interfaceObject = interfaceTable();
        static const void* surface[8] = {nullptr, nullptr, &interfaceObject};
        return surface;
    }
    static std::int32_t __stdcall GetDCStub(void*, std::uint32_t* dc) {
        *dc = Record(0xa1550d0u, 0, nullptr, 0) | 1u;
        return 0;
    }
    static std::int32_t __stdcall ReleaseDCStub(void*, std::uint32_t dc) {
        Record(0xa1550d1u, 0, &dc, 1, false);
        return 0;
    }
    static std::uint32_t __stdcall SelectStub(std::uint32_t dc, std::uint32_t font) {
        const std::uint32_t values[2] = {dc, font};
        return Record(0xa1550d2u, 0, values, 2, false) | 1u;
    }
    static int __stdcall MetricsStub(std::uint32_t dc, TEXTMETRICA* metrics) {
        const std::uint32_t drawn = Record(0xa1550d3u, 0, &dc, 1, false);
        *metrics = TEXTMETRICA{};
        metrics->tmAscent = 5 + drawn % 7;
        metrics->tmDescent = 1 + drawn % 3;
        metrics->tmExternalLeading = drawn % 4;
        metrics->tmHeight = metrics->tmAscent + metrics->tmDescent;
        return 1;
    }

    Stubs stubs_;
    test::ScopedJump surface_{0x00416870, reinterpret_cast<const void*>(&SurfaceStub)};  // Dialog::Surface
};

template <typename Fn>
std::uint32_t CatchingDialog(Fn fn) {
    test::CaughtException caught;
    __try {
        fn();
    } __except (test::CatchGameException(GetExceptionInformation(), &caught)) {
        ++g_dialogsThrown;
        return kThrewOutOfMemory;
    }
    return 0;
}

// construct(dialog, rng, mostDerived) calls a constructor and returns its
// EAX; `calls`: about how many calls are recorded; normalize(dialog) clears
// the bytes that hold the low byte of a stack address (the allocator bytes
// of labels). Stubs beyond DialogStubs: in `stubs`.
template <typename Dialog, typename Original, typename Ours, typename Normalize>
void CompareDialogConstructors(test::Context& ctx, const char* name, int cases, int calls, std::uint32_t vbtable,
                               std::uint32_t groupVbtable, Original original, Ours ours, Normalize normalize) {
    constexpr std::size_t kAt = kDialogAt<Dialog>;
    auto run = [&](auto construct) {
        return [=](std::uintptr_t base, test::Rng& r) {
            auto* const dialog = reinterpret_cast<Dialog*>(base + kAt);
            std::memset(&g_blocks, 0, sizeof(g_blocks));
            g_dialogRun = DialogRun{};
            g_dialogRun.heap = base + ((kAt + sizeof(Dialog) + 0xf) & ~std::size_t{7});
            g_dialogRun.salt = r.Next32();
            const std::uint32_t mostDerived = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
            if (r.Chance(1, 3)) {
                g_dialogRun.throwAt = static_cast<int>(r.Below(static_cast<std::uint32_t>(calls)));
            }
            std::uint32_t result = 0;
            const std::uint32_t threw = CatchingDialog([&] {
                result = static_cast<std::uint32_t>(
                    reinterpret_cast<std::uintptr_t>(construct(dialog, r, mostDerived)));
            });
            normalize(dialog);
            return threw != 0 ? threw : result;
        };
    };
    const DialogStubs built;
    Stubs stubs;
    stubs.This<0x004156e0, 1>()  // CScreenElement::SetRect, the rect by contents
        .This<0x00416f10, 1>()   // CScreenGroup::AddChild
        .This<0x00417be0, 1>();  // CScreenGroup::SetFlag1F
    Compare<kDialogBytes<Dialog>>(
        ctx, name, cases,
        [&](test::Rng&, std::uint8_t* b) {  // (when not most derived: the caller's vbtables)
            Put(b, kAt + kVbptrOffset, vbtable);
            Put(b, kAt + kGroupVbptr, groupVbtable);
        },
        run(original), run(ours), 0xffffffffu, &DialogEffect);
}

// Texts and tooltips for the members of a dialog about to be destroyed.
class MadeUp {
public:
    // (firstString: the first of kit::MakeString's slots, fakesAt: where the tooltips go)
    MadeUp(test::Rng& rng, std::uint8_t* buffer, std::size_t firstString = 0, std::size_t fakesAt = 0x1400)
        : rng_(rng), buffer_(buffer), strings_(firstString), fakesAt_(fakesAt) {}

    void Text(msvc6::String& text) { MakeString(rng_, buffer_, text, strings_++); }  // (0x40 bytes each)
    void Tooltip(CControl& control) {
        Text(control.tooltip_text);
        const std::size_t at = fakesAt_ + 0x10 * fakes_++;
        if (rng_.Chance(1, 2)) {
            FakeObject(buffer_, at);
            control.tooltip = reinterpret_cast<CStaticText*>(buffer_ + at);
        }
    }
    void Members(CStaticText& label) { Text(label.text); }
    void Members(CButton& button) { Tooltip(button); }
    void Members(CTextButton& button) {
        Tooltip(button);
        Text(button.text);
    }
    void Members(CEditControl& edit) {
        Tooltip(edit);
        MakeWideString(rng_, buffer_, edit.text, strings_++);
    }
    void Members(CTextView& view) {
        Tooltip(view);
        Text(view.text);
        Members(view.scroll_bar);
    }
    void Members(CListView& view) {
        Tooltip(view);
        Members(view.scroll_bar);
    }
    void Members(CListBox& list) {
        Tooltip(list);
        Members(list.scroll_bar);
    }
    void Members(CDropdown& dropdown) {
        Tooltip(dropdown);
        Members(dropdown.edit);
        Members(dropdown.arrow);
        Members(dropdown.list);
    }
    void Members(CUpDown& upDown) {
        Tooltip(upDown);
        Text(upDown.text.text);
        Members(upDown.up);
        Members(upDown.down);
    }
    void Members(CVScrollBar& bar) {
        Tooltip(bar);
        for (auto& part : bar.buttons) {
            Tooltip(part.button);
        }
    }
    // Up to three strings in a vector's block, now and then a negative count
    // (no strings).
    void Elements(watcom::WCVectorBase<msvc6::String>& strings) {
        const std::int32_t count = rng_.Range(0, 3);
        for (std::int32_t k = 0; k < count; ++k) {
            strings.data[k].allocator = 0;
            Text(strings.data[k]);
        }
        strings.filled = rng_.Chance(1, 8) ? -1 : count;
        strings.length = static_cast<std::uint32_t>(count);
    }

private:
    test::Rng& rng_;
    std::uint8_t* buffer_;
    std::size_t strings_;
    std::size_t fakesAt_;  // by default behind 72 strings
    std::size_t fakes_ = 0;
};

// build(rng, dialog) builds the dialog at kDialogAt; fill(madeUp, rng, dialog)
// gives its members something to release.
template <typename Dialog, typename Build, typename Fill>
void CompareDialogDestructors(test::Context& ctx, const char* name, int cases,
                              void(__fastcall* original)(ElementThis<Dialog>*, void*),
                              void(__fastcall* ours)(ElementThis<Dialog>*, void*), Build build, Fill fill) {
    constexpr std::size_t kAt = kDialogAt<Dialog>;
    const DialogStubs built;
    auto destroy = [](void(__fastcall* fn)(ElementThis<Dialog>*, void*)) {
        return [fn](std::uintptr_t base, test::Rng&) {
            fn(ElementPlace(reinterpret_cast<Dialog*>(base + kAt)), nullptr);
        };
    };
    Compare<kDialogBytes<Dialog>>(
        ctx, name, cases,
        [&](test::Rng& r, std::uint8_t* b) {
            std::memset(&g_blocks, 0, sizeof(g_blocks));
            g_dialogRun = DialogRun{};
            Current().base = reinterpret_cast<std::uintptr_t>(b);  // (the stubs record during the build too)
            auto* const dialog = reinterpret_cast<Dialog*>(b + kAt);
            build(r, dialog);
            const std::size_t room = kAt + sizeof(Dialog);  // (a big dialog's strings and tooltips go there)
            MadeUp madeUp = kBigDialog<Dialog> ? MadeUp(r, b, (room - kStringBuffers + 0x3f) / 0x40, room + 0x2400)
                                               : MadeUp(r, b);
            madeUp.Tooltip(*dialog);
            fill(madeUp, r, dialog);
        },
        destroy(original), destroy(ours));
}

}  // namespace s3re::game::ui::kit
#endif  // S3RE_WITH_TESTS
