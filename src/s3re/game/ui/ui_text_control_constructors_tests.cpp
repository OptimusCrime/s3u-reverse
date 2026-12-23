// Tests of ui_text_control_constructors.cpp (game/ui/member_test_kit.h): the
// object at kThis (random bytes); every callee a recording stub, the GDI
// imports test::FakeGdi, the dialog surface a CSurface in the buffer whose
// GetDC / ReleaseDC are scripted (as ui_text_draws_tests.cpp does). The
// base and member constructors make their part look built where later code
// reads it (the vbptrs lead to S3.EXE's vbtables or to vbtables in the
// buffer). One case in three makes the n-th recorded call throw a game
// exception (Win32::ThrowOutOfMemory 0x610960, real): the unwind actions
// are compared through the destructor stubs' calls. A zero line height
// divides by zero in both: that structured exception is caught as well
// (both frames unwind on it).

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/list_view_access.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/ui_dialog_gdi.h"
#include "game/vtables.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/fake_gdi.h"
#include "test/fake_win32.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

using msvc6::String;

s3re::game::ui::CStaticSurface* __fastcall CStaticSurface_Construct(s3re::game::ui::CStaticSurface* self, void* edx, const RECT* rect);
void __fastcall CStaticSurface_Destroy(s3re::game::ui::CStaticSurface* self, void* edx);
s3re::game::ui::CEditControl* __fastcall CEditControl_Construct(s3re::game::ui::CEditControl* self, void* edx, RECT rect, String text,
                                                 std::uint32_t mostDerived);
s3re::game::ui::CTextView* __fastcall CTextView_Construct(s3re::game::ui::CTextView* self, void* edx, const RECT* rect, std::uint32_t flags,
                                              std::uint32_t mostDerived);
s3re::game::ui::CListBox* __fastcall CListBox_Construct(s3re::game::ui::CListBox* self, void* edx, RECT rect, std::uint32_t flags,
                                             std::uint32_t mostDerived);
s3re::game::CDropdown* __fastcall CDropdown_Construct(s3re::game::CDropdown* self, void* edx, const RECT* rect,
                                              std::uint32_t mostDerived);

using StaticSurfaceConstructFn = decltype(&CStaticSurface_Construct);
using StaticSurfaceDestroyFn = decltype(&CStaticSurface_Destroy);
using EditConstructFn = decltype(&CEditControl_Construct);
using TextViewConstructFn = decltype(&CTextView_Construct);
using ListBoxConstructFn = decltype(&CListBox_Construct);
using DropdownConstructFn = decltype(&CDropdown_Construct);

extern StaticSurfaceConstructFn Original_CStaticSurface_Construct;
extern decltype(&CStaticSurface_Destroy) Original_CStaticSurface_Destroy;
extern EditConstructFn Original_CEditControl_Construct;
extern TextViewConstructFn Original_CTextView_Construct;
extern ListBoxConstructFn Original_CListBox_Construct;
extern DropdownConstructFn Original_CDropdown_Construct;

namespace {

namespace kit = ui::kit;
using kit::Call;
using kit::kThis;

constexpr std::size_t kRect = 0x0100;      // the rect argument
constexpr std::size_t kChars = 0x0200;     // a text argument's buffer (count byte first)
constexpr std::size_t kSurface = 0x3000;   // the dialog surface (a CSurface)
constexpr std::size_t kIface = 0x3040;     // its IDirectDrawSurface
constexpr std::size_t kIfaceTable = 0x3080;  // the interface's vtable

constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;
constexpr std::uint32_t kGetDCId = 0xc1000044u;
constexpr std::uint32_t kReleaseDCId = 0xc1000068u;
constexpr std::uint32_t kGdiLogId = 0x6d1fffffu;
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
constexpr std::uint32_t kDialogSurface = 0x00416870;
constexpr std::uint32_t kCheckResult = 0x005bf2e0;
constexpr std::uint32_t kLineHeight = 0x004168d0;
constexpr std::uint32_t kEditConstruct = 0x00418820;
constexpr std::uint32_t kBlt = 0x005bf0c0;
constexpr std::uint32_t kThrowWin32Error = 0x00610de0;

struct ThrowPlan {
    int calls = 0;
    int throwAt = -1;
};
ThrowPlan g_plan;
int g_caught = 0;           // cases whose run threw (and unwound)
test::Rng* g_script = nullptr;  // results of the scripted DC calls (CListBox)

std::uint32_t Effect(const Call& call, const std::uint32_t* raw) {
    if (g_plan.calls++ == g_plan.throwAt) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpSurface.c_str(), texts::kDialogFile.c_str(), 1);
    }
    std::uint32_t hash = call.callee * 2654435761u;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = (hash ^ call.args[i]) * 16777619u;
    }
    hash ^= hash >> 9;
    switch (call.callee) {
    case kDialogSurface:
        return static_cast<std::uint32_t>(kit::Current().base + kSurface);
    case kCheckResult:
        if (g_script != nullptr) {
            const std::uint32_t pick = g_script->Below(4);
            return pick < 2 ? 0 : pick == 2 ? static_cast<std::uint32_t>(ui::gdi::kSurfaceLost) : raw[0];
        }
        return 0;
    case kOperatorNew:
        return (hash & 3) == 0 ? 0 : (hash & 0xffff) | 0x10000;  // null now and then
    case kLineHeight:
        return (hash & 15) == 0 ? 0 : 1 + (hash & 31);  // 0 divides by zero
    default:
        return hash & 0xffff;
    }
}

int Filter(const EXCEPTION_POINTERS* info, test::CaughtException* caught) {
    const DWORD code = info->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_INT_DIVIDE_BY_ZERO || code == EXCEPTION_INT_OVERFLOW) {
        return EXCEPTION_EXECUTE_HANDLER;
    }
    return test::CatchGameException(info, caught);
}

// Calls fn and catches a game exception (deleting the thrown object) or a
// division by zero.
template <typename Fn>
std::uint32_t Catching(Fn fn) {
    test::CaughtException caught;
    __try {
        fn();
    } __except (Filter(GetExceptionInformation(), &caught)) {
        ++g_caught;
        return 0xdead;
    }
    return 0;
}

template <typename Run>
std::uint32_t Planned(test::Rng& r, int calls, Run run) {
    g_plan = ThrowPlan{};
    g_plan.throwAt = r.Chance(1, 3) ? static_cast<int>(r.Below(static_cast<std::uint32_t>(calls))) : -1;
    return Catching(run);
}

std::int32_t __stdcall GetDCStub(std::uint32_t self, HDC* dc) {
    const std::uint32_t args[1] = {self};
    kit::Record(kGetDCId, 0, args, 1, false);
    *dc = reinterpret_cast<HDC>(static_cast<std::uintptr_t>(0xdc000000u + g_script->Below(0x10000)));
    static const std::int32_t kResults[] = {0, 0, 0, ui::gdi::kWasStillDrawing, ui::gdi::kSurfaceLost,
                                            static_cast<std::int32_t>(0x88760005)};
    return kResults[g_script->Below(6)];
}

std::int32_t __stdcall ReleaseDCStub(std::uint32_t self, HDC dc) {
    const std::uint32_t args[2] = {self, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(dc))};
    kit::Record(kReleaseDCId, 0, args, 2, false);
    return g_script->Chance(1, 2) ? 0 : ui::gdi::kSurfaceLost;
}

void __fastcall ThrowWin32ErrorStub(const char* expression, const char* file, std::uint32_t line, std::uint32_t,
                                    const String*) {
    // The message's allocator byte is an uninitialized stack byte in the
    // original (ours 0): not recorded.
    const std::uint32_t args[3] = {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(expression)),
                                   static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(file)), line};
    kit::Record(kThrowWin32Error, 0, args, 3, false);
}

// Runs `body` with the GDI fakes and the scripted DC results; the fakes'
// log goes into the kit's call log.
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

// CEditControl's constructor (9 stack dwords): the rect, the text by its
// fields (the buffer by presence), most derived.
std::uint32_t __fastcall EditStub(std::uint32_t self, void*, RECT rect, String text, std::uint32_t mostDerived) {
    const std::uint32_t values[8] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     text.allocator, text.ptr != nullptr ? 1u : 0u, text.len, mostDerived};
    return kit::Record(kEditConstruct, self, values, 8, false);
}

// DDBlt: its arguments and the two DDBLTFX fields that are written.
std::uint32_t __fastcall BltStub(std::uint32_t self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                 std::uint32_t flags, const std::uint8_t* fx) {
    std::uint32_t size = 0, fill = 0;
    std::memcpy(&size, fx, 4);
    std::memcpy(&fill, fx + 0x50, 4);
    const std::uint32_t values[6] = {a, b, c, flags, size, fill};
    return kit::Record(kBlt, self, values, 6, false);
}

// The constructors and destructors of CScreenElement and CControl run for
// real in the tests of the static controls and of CEditControl (which call
// them in C++).
void StubElement(kit::Stubs& stubs) {
    stubs.This<0x00415610, 0>()   // CScreenElement()
        .This<0x00415660, 1>()    // CScreenElement(rect)
        .This<0x004156b0, 0>();   // ~CScreenElement
}

void Stub(kit::Stubs& stubs) {
    stubs.This<0x0041a5a0, 5>()    // CGroupControl(rect, most derived)
        .This<0x0041e210, 0>()    // ~CGroupControl
        .This<0x0041abe0, 7>()    // CImageButton
        .This<0x0041e270, 0>()
        .This<0x0041df70, 3>()    // CVScrollBar
        .This<0x0041eff0, 0>()
        .This<0x0041e380, 3>()    // SetRange
        .This<0x00421f30, 0>()    // ~CEditControl
        .This<0x0041ea20, 6>()    // CListBox (for CDropdown)
        .This<0x00421fa0, 0>()    // ~CListBox
        .This<0x0041f550, 0>()    // CListBox::UpdateLayout
        .This<0x00428c10, 1>()    // the item vector
        .This<0x00409d50, 0>()
        .This<0x00420d90, 0>()    // CTextView::UpdateLayout
        .This<0x00416f10, 1>()    // AddChild
        .This<kLineHeight, 1>()
        .Fast<0x0060b840, 0>()    // NarrowToWideString
        .This<0x005bfab0, 0>()    // COffscreenSurface()
        .This<0x005bfaf0, 2>()    // Create
        .This<0x005bf2b0, 1>()    // SetDirectDraw
        .This<0x00601270, 0>()    // the DirectDraw getter
        .This<0x005b7000, 1>()    // AddSurface
        .This<0x005b70c0, 1>()    // RemoveSurface
        .Cdecl<kDialogSurface, 0>()
        .Cdecl<0x0061f9f0, 5>()   // __RTDynamicCast
        .Cdecl<kOperatorNew, 1>()
        .Cdecl<kOperatorDelete, 1>()
        .Std<0x004168a0, 1>()     // Dialog::Font
        .This<kCheckResult, 2>();
}

// timeGetTime (CControl's constructor) standing still.
DWORD WINAPI FakeTimeGetTime() { return 0x00c10c00u; }
struct FakeClock {
    FakeClock() {
        const void* const clock = reinterpret_cast<const void*>(&FakeTimeGetTime);
        test::PatchBytes(reinterpret_cast<std::uintptr_t>(&g_importTimeGetTime), &clock, sizeof(clock));
    }
    ~FakeClock() { test::UnpatchBytes(reinterpret_cast<std::uintptr_t>(&g_importTimeGetTime)); }
    FakeClock(const FakeClock&) = delete;
    FakeClock& operator=(const FakeClock&) = delete;
};

void RandomRect(test::Rng& r, std::uint8_t* b, std::size_t at) {
    for (int k = 0; k < 4; ++k) {
        kit::Put(b, at + 4 * k, r.Chance(1, 10) ? r.Next32() : static_cast<std::uint32_t>(r.Range(-50, 700)));
    }
}

RECT ReadRect(std::uintptr_t base) {
    RECT rect;
    std::memcpy(&rect, reinterpret_cast<const void*>(base + kRect), sizeof(rect));
    return rect;
}

// The vbptr at +4 (the class's real vbtable), the element's and the
// members' vbptrs into the buffer, the dialog surface.
void Setup(test::Rng& r, std::uint8_t* b, std::uint32_t vbtable, std::int32_t element) {
    RandomRect(r, b, kRect);
    kit::Put(b, kThis + 4, vbtable);
    kit::FakeObject(b, kThis + static_cast<std::size_t>(element));
    std::size_t slot = 3;
    for (const std::size_t vbptr : {0xbc, 0xc4, 0x14c, 0x1cc}) {
        kit::VbPtr(b, kThis + vbptr, 0x40, slot++);
    }
    kit::FakeObject(b, kThis + 0xb8);  // the dropdown's field (its slot 0)
    kit::Link(b, kSurface + 8, kIface);
    kit::Link(b, kIface, kIfaceTable);
    kit::Put(b, kIfaceTable + 0x44, reinterpret_cast<std::uint32_t>(&GetDCStub));
    kit::Put(b, kIfaceTable + 0x68, reinterpret_cast<std::uint32_t>(&ReleaseDCStub));
}

std::uint32_t Most(test::Rng& r) { return r.Chance(1, 4) ? 0 : 1 + r.Below(0x300); }

// A text argument: none, or a buffer in the test buffer that is not shared
// (count byte 0 or frozen), so that erasing it never allocates.
String TextArgument(std::uintptr_t base, test::Rng& r) {
    String text{};
    text.allocator = static_cast<std::uint8_t>(r.Next32());
    if (r.Chance(1, 4)) {
        return text;
    }
    auto* chars = reinterpret_cast<char*>(base + kChars);
    chars[0] = r.Chance(1, 4) ? static_cast<char>(0xff) : 0;
    const std::uint32_t length = r.Below(12);
    for (std::uint32_t i = 0; i < length; ++i) {
        chars[1 + i] = static_cast<char>('a' + r.Below(26));
    }
    chars[1 + length] = 0;
    text.ptr = chars + 1;
    text.len = length;
    text.res = length + r.Below(4);
    return text;
}

struct Members {
    StaticSurfaceConstructFn surface = &CStaticSurface_Construct;
    StaticSurfaceDestroyFn surfaceDestroy = &CStaticSurface_Destroy;
    EditConstructFn edit = &CEditControl_Construct;
    TextViewConstructFn textView = &CTextView_Construct;
    ListBoxConstructFn listBox = &CListBox_Construct;
    DropdownConstructFn dropdown = &CDropdown_Construct;
};

void CompareAll(test::Context& ctx, const Members& ours, const Members& original, int cases) {
    kit::Stubs stubs;
    Stub(stubs);
    test::ScopedJump bltStub(kBlt, reinterpret_cast<const void*>(&BltStub));
    test::ScopedJump throwStub(kThrowWin32Error, reinterpret_cast<const void*>(&ThrowWin32ErrorStub));
    auto surface = [](StaticSurfaceConstructFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            return Planned(r, 9, [&] { fn(reinterpret_cast<s3re::game::ui::CStaticSurface*>(base + kThis), nullptr, reinterpret_cast<const RECT*>(base + kRect)); });
        };
    };
    kit::Compare(
        ctx, "CStaticSurface", cases, [](test::Rng& r, std::uint8_t* b) { RandomRect(r, b, kRect); },
        surface(original.surface), surface(ours.surface), 0xffffffffu, &Effect);
    auto surfaceDestroy = [](StaticSurfaceDestroyFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            std::uint32_t eax = 0;
            Planned(r, 5, [&] { fn(reinterpret_cast<s3re::game::ui::CStaticSurface*>(base + kThis), nullptr); });
            const std::uint32_t thrown = 0;
            return eax ^ thrown;
        };
    };
    kit::Compare(
        ctx, "~CStaticSurface", cases,
        [](test::Rng& r, std::uint8_t* b) {
            if (r.Chance(1, 4)) {
                kit::Put(b, kThis + 0x20, 0);
            } else {
                kit::FakeObject(b, 0x0800);
                kit::Link(b, kThis + 0x20, 0x0800);
            }
            kit::Put(b, kThis + 0x18, 0);  // the container: none, or a fake one (RemoveChild)
            if (r.Chance(1, 2)) {
                kit::FakeObject(b, 0x0900);
                kit::Link(b, kThis + 0x18, 0x0900);
            }
        },
        surfaceDestroy(original.surfaceDestroy), surfaceDestroy(ours.surfaceDestroy), 0xffffffffu, &Effect);
    auto edit = [](EditConstructFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const RECT rect = ReadRect(base);
            const String text = TextArgument(base, r);
            const std::uint32_t most = Most(r);
            return Planned(r, 6, [&] { fn(reinterpret_cast<s3re::game::ui::CEditControl*>(base + kThis), nullptr, rect, text, most); });
        };
    };
    {
        const FakeClock clock;
        kit::Stubs setRect;
        setRect.ThisOut<0x004156e0, 1>();
        kit::Compare(
            ctx, "CEditControl", cases,
            [](test::Rng& r, std::uint8_t* b) { Setup(r, b, vbtables::kCEditControl, 0x70); }, edit(original.edit),
            edit(ours.edit), 0xffffffffu, &Effect);
    }
    StubElement(stubs);
    auto textView = [](TextViewConstructFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t flags = r.Next32(), most = Most(r);
            return Planned(r, 9, [&] { fn(reinterpret_cast<s3re::game::ui::CTextView*>(base + kThis), nullptr, reinterpret_cast<const RECT*>(base + kRect), flags,
                                          most); });
        };
    };
    kit::Compare(
        ctx, "CTextView", cases,
        [](test::Rng& r, std::uint8_t* b) { Setup(r, b, vbtables::kCTextView, 0x434); }, textView(original.textView),
        textView(ours.textView), 0xffffffffu, &Effect);
    auto listBox = [](ListBoxConstructFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const RECT rect = ReadRect(base);
            const std::uint32_t flags = r.Next32(), most = Most(r);
            const int calls = 16;
            return WithFakes(r, [&] { return Planned(r, calls, [&] { fn(reinterpret_cast<s3re::game::ui::CListBox*>(base + kThis), nullptr, rect, flags, most); }); });
        };
    };
    kit::Compare(
        ctx, "CListBox", cases,
        [](test::Rng& r, std::uint8_t* b) { Setup(r, b, vbtables::kCListBox, 0x444); }, listBox(original.listBox),
        listBox(ours.listBox), 0xffffffffu, &Effect);
    auto dropdown = [](DropdownConstructFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t most = Most(r);
            return Planned(r, 12, [&] { fn(reinterpret_cast<s3re::game::CDropdown*>(base + kThis), nullptr, reinterpret_cast<const RECT*>(base + kRect), most); });
        };
    };
    test::ScopedJump editStub(kEditConstruct, reinterpret_cast<const void*>(&EditStub));
    kit::Compare(
        ctx, "CDropdown", cases,
        [](test::Rng& r, std::uint8_t* b) { Setup(r, b, vbtables::kCDropdown, 0x66c); }, dropdown(original.dropdown),
        dropdown(ours.dropdown), 0xffffffffu, &Effect);
}

Members OriginalMembers() {
    Members m;
    m.surface = Original_CStaticSurface_Construct;
    m.surfaceDestroy = Original_CStaticSurface_Destroy;
    m.edit = Original_CEditControl_Construct;
    m.textView = Original_CTextView_Construct;
    m.listBox = Original_CListBox_Construct;
    m.dropdown = Original_CDropdown_Construct;
    return m;
}

// Deliberately wrong versions.
s3re::game::ui::CStaticSurface* __fastcall WrongSurface(ui::CStaticSurface* self, void* edx, const RECT* rect) {
    RECT wider = *rect;
    wider.right += 1;
    return CStaticSurface_Construct(self, edx, &wider);
}
std::uint32_t __fastcall WrongSurfaceDestroy(ui::CStaticSurface* self, void* edx) {
    kit::Put(reinterpret_cast<std::uint8_t*>(self), 0x20, 0);  // forgets the surface
    CStaticSurface_Destroy(self, edx);
    return 0;
}
std::uintptr_t __fastcall WrongEdit(ui::CEditControl* self, void* edx, RECT rect, String text, std::uint32_t most) {
    const std::uintptr_t result = reinterpret_cast<std::uintptr_t>(CEditControl_Construct(self, edx, rect, text, most));
    *reinterpret_cast<std::uint32_t*>(reinterpret_cast<std::uintptr_t>(self) + 0x68) = 0;  // a max length
    return result;
}
s3re::game::ui::CTextView* __fastcall WrongTextView(ui::CTextView* self, void* edx, const RECT* rect, std::uint32_t flags,
                                        std::uint32_t most) {
    return CTextView_Construct(self, edx, rect, flags ^ 1, most);
}
s3re::game::ui::CListBox* __fastcall WrongListBox(ui::CListBox* self, void* edx, RECT rect, std::uint32_t flags,
                                       std::uint32_t most) {
    return CListBox_Construct(self, edx, rect, flags ^ 4, most);
}
std::uintptr_t __fastcall WrongDropdown(CDropdown* self, void* edx, const RECT* rect, std::uint32_t most) {
    const std::uintptr_t result = reinterpret_cast<std::uintptr_t>(CDropdown_Construct(self, edx, rect, most));
    *reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uintptr_t>(self) + 0x660) = 1;
    return result;
}

}  // namespace

S3RE_TEST(UiTextControlConstructors_MatchOriginal) {
    g_caught = 0;
    CompareAll(ctx, Members{}, OriginalMembers(), 400);
    // About a third of the cases throw somewhere: the unwinding is compared.
    S3RE_EXPECT(g_caught > 400);
}

S3RE_TEST(UiTextControlConstructors_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 6; ++k) {
        Members wrong;
        switch (k) {
        case 0: wrong.surface = &WrongSurface; break;
        case 1: wrong.surfaceDestroy = test::AnyFunction(&WrongSurfaceDestroy); break;
        case 2: wrong.edit = test::AnyFunction(&WrongEdit); break;
        case 3: wrong.textView = &WrongTextView; break;
        case 4: wrong.listBox = &WrongListBox; break;
        default: wrong.dropdown = test::AnyFunction(&WrongDropdown); break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, OriginalMembers(), 200);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong constructor %d not caught", k);
        }
    }
}

}  // namespace s3re::game
