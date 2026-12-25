// CStaticText (RTTI name; vtable 0x65615c), the text label of the menus and
// the tooltip: a CStaticControl (screen_element.cpp) with a text.
//
// Layout (beyond the CStaticControl part): +0x1f byte "visible?" (set to 1),
// +0x20 byte 0, +0x28 the text (std::string), +0x38 byte 0, +0x3c `format`,
// the DrawTextA format (0x24 when 0 is passed), +0x40 `font_type`, the
// Dialog font/colour index (5 by default; the tooltip sets 0xc).
//
// CStaticText::CStaticText (0x0041c3e0): (const RECT* rect, const string&
//   text, font) ret 0Ch: CStaticControl(rect); the text member is an inlined
//   copy of `text` (string(text, 0, npos)) whose allocator byte is the low
//   byte of `rect` (the compiler let the empty allocator share rect's stack
//   slot); the fields above. EAX = this.
// CStaticText::CStaticText (0x0041c680, text-id variant): (const RECT*,
//   text id, font) ret 0xc: CStaticControl(rect) 0x41c3c0; +0x20 = 0; the
//   text empty (allocator byte = the low byte of rect); +0x38 = 0, font
//   (0x24 for 0), style 5, vtable 0x65615c, flag1f = 1; then the text as
//   in CTextButton's text-id variant (GraphicsData on the label itself).
//   EAX = this. When a callee throws, the text (~string, around
//   GraphicsData / TextAddress), then the CStaticControl part
//   (~CStaticControl 0x41d9b0) are destroyed (framework::UndoOnUnwind).
// CStaticText_SetFontType (0x0041ca60, our name; was SetStyle): (font type)
//   ret 4: +0x40 (font_type) = it; EAX = it.
// CStaticText::~CStaticText (0x0041c580): the text's ~string inlined (as
//   0x401b60: split a shared buffer, erase, release), then
//   CScreenElement::~CScreenElement 0x4156b0. EAX = the latter's.
// CStaticText::SetText (0x0041c810): (std::string text by value) ret 0x10:
//   text member = text (assign(text, 0, npos) inlined: a non-empty text with
//   a count below 0xfe is shared, otherwise copied; its self-assignment
//   branch is dead, the argument is a copy), then the element's Invalidate
//   (slot 0x1c), then the argument's ~string inlined (split, erase, _Tidy
//   (true)). EAX = what that last _Tidy left: 0 without a buffer, otherwise
//   operator delete's (after the split the buffer is never shared, so the
//   decrement path is dead). Callers (CUpDown::UpdateText, CProgressBar::
//   SetProgress, CListView::SetCellText) return it.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/text_by_id.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h).
void __cdecl HostCrt_Free(void* block);  // msvc6/host_crt_heap.cpp, naked
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/screen_element.cpp
void __fastcall CScreenElement_Destroy(s3re::game::ui::CScreenElement* self, void*);

// screen_element.cpp

namespace {

// A label without its own font uses font id 36 (0x24);
// style 5 (meaning not known) is every new label's.
constexpr std::uint32_t kDefaultFormat = 36;  // DT_VCENTER | DT_SINGLELINE
constexpr std::uint32_t kDefaultFontType = 5;

using msvc6::String;
using ui::CStaticText;

}  // namespace

using SetFontTypeFn = std::uint32_t(__fastcall*)(ui::CStaticText* self, void* edx, std::uint32_t fontType);

ui::CStaticText* __fastcall CStaticText_Construct(s3re::game::ui::CStaticText* self, void* edx, const PixelRect* rect, const String* text,
                                       std::uint32_t font);
void __fastcall CStaticText_SetFontType(ui::CStaticText* self, void* edx, std::uint32_t fontType);

using StaticTextDestroyFn = std::uint32_t(__fastcall*)(s3re::game::ui::CStaticText* self, void* edx);
void __fastcall CStaticText_Destroy(s3re::game::ui::CStaticText* self, void* edx);
S3RE_HOOK(0x0041c580, CStaticText_Destroy, decltype(&CStaticText_Destroy), Original_CStaticText_Destroy, CStaticText_Destroy);

constexpr std::uintptr_t kScreenElementDestroy = 0x004156b0;  // CScreenElement::~CScreenElement (ours)

ui::CStaticText::~CStaticText() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCStaticText);
    msvc6::String_Destroy(&text, nullptr);
}

// Purpose: Destructor of a text label: releases its text, then destroys
// the element part.
void __fastcall CStaticText_Destroy(s3re::game::ui::CStaticText* self, void* /*edx*/) {
    self->CStaticText::~CStaticText();
}

using StaticTextCtorFn = decltype(&CStaticText_Construct);
S3RE_HOOK(0x0041c3e0, CStaticText_Construct, StaticTextCtorFn, Original_CStaticText_Construct,
          CStaticText_Construct);

ui::CStaticText::CStaticText(const PixelRect* place, const String* label, std::uint32_t font) : CStaticControl(place) {
    S3RE_ORIGINAL_VTABLE(this, kCStaticText);
    unk20 = 0;
    const auto allocator = msvc6::AllocatorByteFrom(place);
    msvc6::String_FromSubstr(&text, nullptr, label, 0, msvc6::detail::Npos(), &allocator);
    unk38 = 0;
    format = font != 0 ? font : kDefaultFormat;
    font_type = kDefaultFontType;
    flag1f = 1;
}

// Purpose: Constructor of a text label of the menus (also the tooltip's).
ui::CStaticText* __fastcall CStaticText_Construct(s3re::game::ui::CStaticText* self, void* /*edx*/, const PixelRect* rect, const String* text,
                                       std::uint32_t font) {
    return ::new (self) CStaticText(rect, text, font);
}

ui::CStaticText::CStaticText(const PixelRect* place, std::uint32_t textId, std::uint32_t font) : CStaticControl(place) {
    S3RE_ORIGINAL_VTABLE(this, kCStaticText);
    unk20 = 0;
    EmptyString(text, msvc6::AllocatorByteFrom(place));
    unk38 = 0;
    format = font != 0 ? font : kDefaultFormat;
    font_type = kDefaultFontType;
    flag1f = 1;
    framework::UndoOnUnwind([&] { msvc6::String_AssignTextOrEmpty(&text, nullptr, TextById(this, textId)); },
                            [&] { msvc6::String_Destroy(&text, nullptr); });  // state 1
}

// Purpose: Builds a text label showing a text from the game's text table.
ui::CStaticText* __fastcall CStaticText_ConstructTextId(s3re::game::ui::CStaticText* self, void*, const PixelRect* rect,
                                                      std::uint32_t textId, std::uint32_t font) {
    return ::new (self) CStaticText(rect, textId, font);
}

using StaticTextConstructIdFn = decltype(&CStaticText_ConstructTextId);
S3RE_HOOK(0x0041c680, CStaticText_ConstructTextId, StaticTextConstructIdFn, Original_CStaticText_ConstructTextId,
          CStaticText_ConstructTextId);

S3RE_HOOK(0x0041ca60, CStaticText_SetFontType,decltype(&CStaticText_SetFontType), Original_CStaticText_SetFontType, CStaticText_SetFontType);

// Purpose: Sets a text label's font type (the Dialog font and colour index;
// the tooltip uses 0xc).
void __fastcall CStaticText_SetFontType(ui::CStaticText* self, void* /*edx*/, std::uint32_t fontType) {
    self->font_type = fontType;
}

using SetTextFn = std::uint32_t(__fastcall*)(ui::CStaticText* self, void* edx, String text);
void __fastcall CStaticText_SetText(ui::CStaticText* self, void* edx, String text);
S3RE_HOOK(0x0041c810, CStaticText_SetText,decltype(&CStaticText_SetText), Original_CStaticText_SetText, CStaticText_SetText);

namespace {
void Invalidate(ui::CStaticText* self) {
    self->Invalidate();
}
}  // namespace

// Purpose: Changes a text label's text (and redraws it). Used by the menus
// for every label whose text changes: numbers of spinners and progress bars,
// list cells, dialog titles.
void __fastcall CStaticText_SetText(ui::CStaticText* self, void* /*edx*/, String text) {
    msvc6::String_AssignSubstr(&self->text, nullptr, &text, 0, msvc6::detail::Npos());
    self->Invalidate();
    // The by-value argument's destructor (0x41c93f..0x41c9d7).
    msvc6::detail::Erase(&text, 0, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(&text);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Identical random object buffers (with guard bytes), a random text string
// per side (heap buffer with a random count byte, or none) and the same
// rectangle, font and style. Compared: EAX, every object byte (the text
// member as "shares the argument's buffer" plus its text) and the count
// bytes. The rectangle is the same object for both sides, so the allocator
// byte (its address's low byte) is compared too.

namespace {

// A test buffer as the text element it stands for.
CStaticText* TextOf(void* buffer) { return static_cast<CStaticText*>(buffer); }

String MakeText(std::uint32_t length, std::uint8_t count, const char* text, bool none) {
    String s{};
    s.allocator = static_cast<std::uint8_t>(length * 3);
    if (none) {
        return s;
    }
    auto* block = static_cast<char*>(msvc6::GameOperatorNew(length + 2));
    block[0] = static_cast<char>(count);
    std::memcpy(block + 1, text, length);
    block[1 + length] = 0;
    s.ptr = block + 1;
    s.len = length;
    s.res = length;
    return s;
}

void CompareStaticText(test::Context& ctx, StaticTextCtorFn ctor, SetFontTypeFn setStyle, int cases) {
    constexpr std::size_t kGuard = 8, kObject = sizeof(CStaticText);
    std::uint8_t a[kGuard * 2 + kObject], b[sizeof(a)];
    char text[64];
    PixelRect rects[4];
    for (int i = 0; i < cases; ++i) {
        const std::uint32_t length = ctx.rng().Chance(1, 8) ? 0 : ctx.rng().Below(60);
        for (std::uint32_t k = 0; k < length; ++k) {
            text[k] = static_cast<char>(1 + ctx.rng().Below(255));
        }
        static constexpr std::uint8_t kCounts[] = {0, 0, 1, 2, 0xfd, 0xfe, 0xff};
        const std::uint8_t count = kCounts[ctx.rng().Below(sizeof(kCounts))];
        const bool none = ctx.rng().Chance(1, 10);
        String textA = MakeText(length, count, text, none);
        String textB = MakeText(length, count, text, none);
        ctx.rng().Fill(rects, sizeof(rects));
        const PixelRect* rect = &rects[ctx.rng().Below(4)];
        const std::uint32_t font = ctx.rng().Chance(1, 3) ? 0 : ctx.rng().Next32();
        const std::uint32_t style = ctx.rng().Next32();
        ctx.rng().Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(a));
        void* ra = Original_CStaticText_Construct(reinterpret_cast<s3re::game::ui::CStaticText*>(a + kGuard), nullptr, rect, &textA, font);
        void* rb = ctor(reinterpret_cast<s3re::game::ui::CStaticText*>(b + kGuard), nullptr, rect, &textB, font);
        bool same = S3RE_EXPECT(ra == a + kGuard && rb == b + kGuard);
        if (ctx.rng().Chance(1, 2)) {
            same &= S3RE_EXPECT_EQ((Original_CStaticText_SetFontType(test::AnyPointer(a + kGuard), nullptr, style), 0u),
                                   setStyle(test::AnyPointer(b + kGuard), nullptr, style));
        }
        String& sa = TextOf(a + kGuard)->text;
        String& sb = TextOf(b + kGuard)->text;
        same &= S3RE_EXPECT_EQ(sa.ptr == nullptr, sb.ptr == nullptr);
        same &= S3RE_EXPECT_EQ(sa.ptr != nullptr && sa.ptr == textA.ptr, sb.ptr != nullptr && sb.ptr == textB.ptr);
        if (same && sa.ptr != nullptr) {
            same &= S3RE_EXPECT_EQ(static_cast<std::uint8_t>(sa.ptr[-1]), static_cast<std::uint8_t>(sb.ptr[-1]));
            same &= S3RE_EXPECT_MEM_EQ(sa.ptr, sb.ptr, sa.len + 1);
        }
        if (same && textA.ptr != nullptr) {
            same &= S3RE_EXPECT_EQ(static_cast<std::uint8_t>(textA.ptr[-1]), static_cast<std::uint8_t>(textB.ptr[-1]));
        }
        sa.ptr = sb.ptr = nullptr;
        same &= S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, length %u, count %u", i, length, count);
            return;
        }
    }
}

ui::CStaticText* __fastcall WrongStaticText(ui::CStaticText* self, void* edx, const PixelRect* rect, const String* text, std::uint32_t font) {
    CStaticText_Construct(self, edx, rect, text, font);
    self->text.allocator = 0;  // wrong: allocator byte not taken from the rectangle's address
    return self;
}

}  // namespace

namespace {

// The destructor on labels with a random text (sometimes shared with a
// string outside, sometimes none, sometimes frozen), in a fake container or
// in none (~CScreenElement runs for real and takes it out): those calls, the
// label's bytes and the outside string's count byte and text.
std::vector<std::uintptr_t> g_removed;  // the fake container's RemoveChild calls: container, child - container
std::uint32_t __fastcall RemoveChildRecorder(void* self, void*, void* child) {
    g_removed.push_back(reinterpret_cast<std::uintptr_t>(self));
    g_removed.push_back(reinterpret_cast<std::uintptr_t>(child));
    return 0;
}

void CompareDestroy(test::Context& ctx, StaticTextDestroyFn candidate, int cases) {
    for (int i = 0; i < cases; ++i) {
        alignas(4) std::uint8_t initial[sizeof(CStaticText)];
        ctx.rng().Fill(initial, sizeof(initial));
        char text[40];
        const std::uint32_t length = ctx.rng().Below(sizeof(text));
        for (std::uint32_t k = 0; k < length; ++k) {
            text[k] = static_cast<char>(1 + ctx.rng().Below(255));
        }
        const int kind = static_cast<int>(ctx.rng().Below(4));  // 0 none, 1 own, 2 shared, 3 frozen
        const std::uintptr_t groupVtable[2] = {0, reinterpret_cast<std::uintptr_t>(&RemoveChildRecorder)};
        const std::uintptr_t* container = groupVtable;  // an object of a vtable pointer
        const bool attached = ctx.rng().Chance(1, 2);
        // Returns the RemoveChild calls, the label's address as 1.
        auto run = [&](StaticTextDestroyFn fn, std::uint8_t* label, String& outside) {
            std::memcpy(label, initial, sizeof(initial));
            TextOf(label)->parent = attached ? static_cast<ui::CScreenGroup*>(test::AnyPointer(&container)) : nullptr;
            String& member = TextOf(label)->text;
            msvc6::detail::Clear(&member);
            outside = String{};
            if (kind != 0) {
                msvc6::String_AssignChars(&member, nullptr, text, length);
            }
            if (kind == 2 && member.ptr != nullptr) {
                msvc6::String_AssignSubstr(&outside, nullptr, &member, 0, 0xFFFFFFFFu);
            }
            if (kind == 3) {
                msvc6::String_Freeze(&member, nullptr);
            }
            g_removed.clear();
            fn(TextOf(label), nullptr);
            for (std::uintptr_t& value : g_removed) {
                value = value == reinterpret_cast<std::uintptr_t>(label) ? 1 : value;
            }
            return g_removed;
        };
        alignas(4) std::uint8_t a[sizeof(CStaticText)], b[sizeof(CStaticText)];
        String outA{}, outB{};
        const auto callsA = run(test::AnyFunction(Original_CStaticText_Destroy), a, outA);
        const auto callsB = run(candidate, b, outB);
        bool same = S3RE_EXPECT(callsA == callsB) && S3RE_EXPECT_EQ(callsA.size(), attached ? 2u : 0u) && S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
        same = same && S3RE_EXPECT_EQ(outA.ptr == nullptr, outB.ptr == nullptr);
        if (same && outA.ptr != nullptr) {
            same = S3RE_EXPECT_EQ(static_cast<std::uint8_t>(outA.ptr[-1]), static_cast<std::uint8_t>(outB.ptr[-1])) &&
                   S3RE_EXPECT_MEM_EQ(outA.ptr, outB.ptr, outA.len + 1);
            msvc6::String_Destroy(&outA, nullptr);
            msvc6::String_Destroy(&outB, nullptr);
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: kind %d, length %u", i, kind, length);
            return;
        }
    }
}

// Wrong: the text released without erasing it first (a shared buffer keeps
// its text, but the label's string fields aren't cleared).
std::uint32_t __fastcall WrongDestroy(ui::CStaticText* self, void* /*edx*/) {
    S3RE_CALL(kScreenElementDestroy, CScreenElement_Destroy)(self, nullptr);
    return 0;
}

// SetText on labels with a random text member (none, own, shared with an
// outside string, frozen) and a random argument (none, own, shared with the
// member or with an outside string, frozen; a by-value copy the caller
// made, so its count includes it). The label's vtable is a fake whose
// Invalidate slot records the call. Compared: EAX, the Invalidate calls,
// the label's bytes (the text pointer as "has a buffer"), the member's text
// and count byte, and both outside strings' count bytes and texts.
int g_invalidateCalls = 0;
void* g_invalidateSelf = nullptr;

// operator delete for the test: frees through the CRT's free (0x621b7e, as
// the game's) and returns a value fixed by the call count, since the real
// one leaves free()'s stack garbage in EAX, which SetText returns. The
// original's _Tidy(true) 0x402170 runs as original code too.
std::uint32_t g_deleteCalls = 0;
std::uint32_t __cdecl CountingDelete(void* block) {
    S3RE_CALL(0x00621b7e, msvc6::HostCrt_Free)(block);
    return 0xde1e7e00u + ++g_deleteCalls;
}
void __fastcall InvalidateRecorder(void* self, void*) {
    ++g_invalidateCalls;
    g_invalidateSelf = self;
}

bool SameText(test::Context& ctx, const String& a, const String& b) {
    bool same = S3RE_EXPECT_EQ(a.ptr == nullptr, b.ptr == nullptr) && S3RE_EXPECT_EQ(a.len, b.len) &&
                S3RE_EXPECT_EQ(a.res, b.res);
    if (same && a.ptr != nullptr) {
        same = S3RE_EXPECT_EQ(static_cast<std::uint8_t>(a.ptr[-1]), static_cast<std::uint8_t>(b.ptr[-1])) &&
               S3RE_EXPECT_MEM_EQ(a.ptr, b.ptr, a.len + 1);
    }
    return same;
}

void CompareSetText(test::Context& ctx, SetTextFn candidate, int cases) {
    std::uintptr_t fakeVtable[32] = {};
    fakeVtable[ui::element_slot::kInvalidate / 4] = reinterpret_cast<std::uintptr_t>(&InvalidateRecorder);
    for (int i = 0; i < cases; ++i) {
        alignas(4) std::uint8_t initial[sizeof(CStaticText)];
        ctx.rng().Fill(initial, sizeof(initial));
        char memberText[40], argText[40];
        const std::uint32_t memberLength = ctx.rng().Below(sizeof(memberText));
        const std::uint32_t argLength = ctx.rng().Chance(1, 8) ? 0 : ctx.rng().Below(sizeof(argText));
        for (std::uint32_t k = 0; k < memberLength; ++k) {
            memberText[k] = static_cast<char>(1 + ctx.rng().Below(255));
        }
        for (std::uint32_t k = 0; k < argLength; ++k) {
            argText[k] = static_cast<char>(1 + ctx.rng().Below(255));
        }
        const int memberKind = static_cast<int>(ctx.rng().Below(4));  // 0 none, 1 own, 2 shared, 3 frozen
        const int argKind = static_cast<int>(ctx.rng().Below(5));     // 0 none, 1 own, 2 member's, 3 shared, 4 frozen
        const auto argAllocator = static_cast<std::uint8_t>(ctx.rng().Next32());
        struct Result {
            int calls;
            void* self;
        };
        auto run = [&](SetTextFn fn, std::uint8_t* label, String& outsideMember, String& outsideArg) {
            std::memcpy(label, initial, sizeof(initial));
            CStaticText* text = TextOf(label);
            msvc6::StoreVtableWord(text, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(fakeVtable)));
            String& member = text->text;
            msvc6::detail::Clear(&member);
            outsideMember = String{};
            outsideArg = String{};
            if (memberKind != 0) {
                msvc6::String_AssignChars(&member, nullptr, memberText, memberLength);
            }
            if (memberKind == 2 && member.ptr != nullptr) {
                msvc6::String_AssignSubstr(&outsideMember, nullptr, &member, 0, 0xFFFFFFFFu);
            }
            if (memberKind == 3) {
                msvc6::String_Freeze(&member, nullptr);
            }
            String arg{};
            arg.allocator = argAllocator;
            if (argKind == 2) {
                msvc6::String_AssignSubstr(&arg, nullptr, &member, 0, 0xFFFFFFFFu);
            } else if (argKind != 0) {
                msvc6::String_AssignChars(&arg, nullptr, argText, argLength);
                if (argKind == 3 && arg.ptr != nullptr) {
                    msvc6::String_AssignSubstr(&outsideArg, nullptr, &arg, 0, 0xFFFFFFFFu);
                }
                if (argKind == 4) {
                    msvc6::String_Freeze(&arg, nullptr);
                }
            }
            g_invalidateCalls = 0;
            g_invalidateSelf = nullptr;
            g_deleteCalls = 0;
            test::ScopedJump deleteJump(msvc6::kOperatorDelete, reinterpret_cast<const void*>(&CountingDelete));
            fn(test::AnyPointer(label), nullptr, arg);
            return Result{g_invalidateCalls, g_invalidateSelf};
        };
        alignas(4) std::uint8_t a[sizeof(CStaticText)], b[sizeof(CStaticText)];
        String memberA{}, memberB{}, argA{}, argB{};
        const Result ra = run(test::AnyFunction(Original_CStaticText_SetText), a, memberA, argA);
        const Result rb = run(candidate, b, memberB, argB);
        String& sa = TextOf(a)->text;
        String& sb = TextOf(b)->text;
        bool same = S3RE_EXPECT_EQ(ra.calls, rb.calls) &&
                    S3RE_EXPECT(ra.self == a && rb.self == b) && SameText(ctx, sa, sb) &&
                    SameText(ctx, memberA, memberB) && SameText(ctx, argA, argB);
        const String keptA = sa, keptB = sb;
        sa.ptr = sb.ptr = nullptr;
        same = same && S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
        sa = keptA;
        sb = keptB;
        for (String* s : {&sa, &sb, &memberA, &memberB, &argA, &argB}) {
            msvc6::String_Destroy(s, nullptr);
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: member kind %d, argument kind %d, lengths %u/%u", i, memberKind,
                     argKind, memberLength, argLength);
            return;
        }
    }
}

// Wrong: the argument's buffer is forgotten instead of released (a shared
// argument keeps its count; EAX 0).
std::uint32_t __fastcall WrongSetText(ui::CStaticText* self, void* /*edx*/, String text) {
    msvc6::String_AssignSubstr(&self->text, nullptr, &text, 0, msvc6::detail::Npos());
    Invalidate(self);
    msvc6::String_Tidy(&text, nullptr, 0);
    return 0;
}

}  // namespace

S3RE_TEST(CStaticText_SetText_MatchesOriginal) {
    CompareSetText(ctx, test::AnyFunction(&CStaticText_SetText), 3000);
}
S3RE_TEST(CStaticText_SetText_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareSetText(probe, &WrongSetText, 200);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(CStaticText_Destroy_MatchesOriginal) {
    CompareDestroy(ctx, test::AnyFunction(&CStaticText_Destroy), 2000);
}
S3RE_TEST(CStaticText_Destroy_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareDestroy(probe, test::AnyFunction(&WrongDestroy), 100);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(CStaticText_MatchOriginal) {
    CompareStaticText(ctx, &CStaticText_Construct, test::AnyFunction(&CStaticText_SetFontType), 20000);
}

S3RE_TEST(CStaticText_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareStaticText(probe, test::AnyFunction(&WrongStaticText), test::AnyFunction(&CStaticText_SetFontType), 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
