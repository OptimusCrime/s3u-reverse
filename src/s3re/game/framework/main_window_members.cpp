// CSiedlerMainWindow's constructor, destructor and window creation
// (Dirk\mainwindow.cpp; lobbydialogs-r15; layout: main_window_layout.h).
//
// Constructor (0x0045aca0): thiscall (console thread, console queue) ret 8.
//   DirectX::CGameMainWindow::CGameMainWindow 0x5b5cf0, then the fields:
//   +8 / +0xc the arguments, +0x10 0, +0x14 0, +0x18 0x90c80000 (the window
//   style), +0x1c 0, +0x20 0, +0x24 0, +0x25 1, +0x28 0x73, +0x2c 0, +0x30
//   0, +0x3c 0, +0x40 0, +0x44 0 (bytes where the layout has bytes); the
//   cursor cache at +0x48 (WCSkipNonTempBase(3, 8, 0) 0x60b9f0, then vtable
//   0x6572b8 WCValSkipListDict<int, HICON>); vtable 0x657238. EAX = this.
// Destructor (0x0045ad60): the cache's vtable 0x6572d4 (WCSkipListBase),
//   clear 0x60bd80 (the library's empty error hook before it is left out),
//   vtable 0x655438 (WCExcept), then ~CGameMainWindow 0x5b5d30 (its EAX).
// Create (0x0045ade0; slot 1): thiscall (const string* title) ret 4.
//   Win32::CWindow::CreateEx 0x60ff00 with a CREATESTRUCT on the stack:
//   lpCreateParams, hMenu, hwndParent, x, y 0; cx, cy the screen
//   (GetSystemMetrics 0 and 1); style +0x18; the title's characters (or
//   ""); dwExStyle WS_EX_TOPMOST. hInstance and lpszClass are left to
//   CreateEx (uninitialized here). With -demo (g_optionDemo) the system
//   cursor is hidden (ShowCursor(FALSE)). EAX: CreateEx's with AL replaced
//   by the -demo flag, or ShowCursor's.
// GetWindowClass (0x0045aeb0; slot 2): thiscall (WNDCLASS* result) ret 4.
//   +0x2c = LoadCursorA(0, IDC_ARROW), VERIFY("hCursor != NULL", line 118:
//   the location built through _Tidy + assign, its allocator byte the low
//   byte of `result`); then the base class's (Win32::CWindow::GetWindowClass
//   0x60ffa0) into a local copy: style | CS_DBLCLKS, class name "Siedler3
//   Window Class", the brush GetStockObject(NULL_BRUSH), the cursor +0x2c,
//   the icon LoadIconA(the application's instance, 142); copied to
//   *result. EAX = result.

#include "game/framework/exception_strings.h"
#include "game/framework/main_window_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"
#include "game/call.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct SkipNonTempBase;
SkipNonTempBase* __fastcall WCSkipNonTempBase_Construct(SkipNonTempBase* self, void*, std::uint32_t probability,
                                                        std::uint32_t levels,
                                                        std::uint32_t allocatorArg);  // ../watcom/skiplist_base.cpp
std::uint32_t __fastcall WCSkipNonTempBase_Clear(void* self, void* /*edx*/);          // ../watcom/skiplist_ops.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void* __fastcall DirectX_CGameMainWindow_Construct(void* self, void* /*edx*/);  // framework/win32_app_members.cpp
std::uint32_t __fastcall DirectX_CGameMainWindow_Destructor(void* self, void* /*edx*/);  // framework/win32_windows.cpp
std::uint32_t __fastcall Win32_CWindow_CreateEx(void* self, void* /*edx*/,
                                                const void* createStruct);                // framework/win32_windows.cpp
void* __fastcall Win32_CWindow_GetWindowClass(void* /*self*/, void* /*edx*/, void* out);  // framework/win32_windows.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp

namespace {

using msvc6::String;
using Self = CSiedlerMainWindowFields;

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

template <typename T>
T& Field(std::uintptr_t address) {  // raw-ok: the cursor cache after the typed fields
    return *reinterpret_cast<T*>(address);
}

constexpr std::uint32_t kBaseConstruct = 0x005b5cf0;      // DirectX::CGameMainWindow::CGameMainWindow
constexpr std::uint32_t kBaseDestroy = 0x005b5d30;        // DirectX::CGameMainWindow::~CGameMainWindow
constexpr std::uint32_t kSkipListConstruct = 0x0060b9f0;  // WCSkipNonTempBase::WCSkipNonTempBase
constexpr std::uint32_t kSkipListClear = 0x0060bd80;      // WCSkipNonTempBase::clear
constexpr std::uint32_t kCreateEx = 0x0060ff00;           // Win32::CWindow::CreateEx
constexpr std::uint32_t kBaseWindowClass = 0x0060ffa0;    // Win32::CWindow::GetWindowClass
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;

constexpr std::size_t kCursorCache = 0x48;  // WCValSkipListDict<int, HICON>
constexpr std::uint32_t kCacheProbability = 3;  // the skip list's (3, 8, 0)
constexpr std::uint32_t kCacheMaxLevel = 8;
constexpr std::uint32_t kDefaultStyle = 0x90c80000u;  // WS_POPUP | WS_VISIBLE | WS_CAPTION | WS_SYSMENU
constexpr std::uint32_t kDefaultCursorId = 0x73;
constexpr std::uint32_t kArrowCursor = 0x7f00;  // IDC_ARROW
constexpr std::uint32_t kLineWindowClassCursor = 118;
constexpr std::uint32_t kIconId = 142;
constexpr std::uint32_t kAppInstance = 8;  // g_app +8: the HINSTANCE
constexpr std::int32_t kNullBrush = 5;     // NULL_BRUSH
constexpr std::uint32_t kStyleDoubleClicks = 8;  // CS_DBLCLKS
constexpr std::uint32_t kExStyleTopmost = 8;     // WS_EX_TOPMOST

using ThrowWin32ErrorFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                            std::uint32_t error, const String* location);

}  // namespace

// Purpose: Constructs the game's main window object (before the window
// itself exists).
Self* __fastcall CSiedlerMainWindow_Construct(Self* self, void*, std::uint32_t consoleThread,
                                              std::uint32_t consoleQueue) {
    const auto address = reinterpret_cast<std::uintptr_t>(self);
    CallThis(S3RE_CALL(kBaseConstruct, DirectX_CGameMainWindow_Construct), address);
    self->console_thread = consoleThread;
    self->console_queue = consoleQueue;
    self->mouse = 0;
    self->modifiers = 0;
    self->unk18 = kDefaultStyle;
    self->active = 0;
    self->mouse_mode = 0;
    self->close_pending = 0;
    self->signal_queue = 1;
    self->unk28 = kDefaultCursorId;
    self->cursor = 0;
    self->unk30 = 0;
    self->char_bytes[0] = 0;
    self->mouse_surface = 0;
    self->cursor_hidden = 0;
    CallThis(S3RE_CALL(kSkipListConstruct, watcom::WCSkipNonTempBase_Construct), address + kCursorCache,
             kCacheProbability, kCacheMaxLevel, 0u);
    Field<std::uint32_t>(address + kCursorCache) = vtables::kWCValSkipListDict_IntHICON;
    self->vtable = vtables::kCSiedlerMainWindow;
    return self;
}

// Purpose: Destroys the main window object: its cursor cache, then the
// base window.
std::uint32_t __fastcall CSiedlerMainWindow_Destroy(Self* self, void*) {
    const auto address = reinterpret_cast<std::uintptr_t>(self);
    const std::uintptr_t cache = address + kCursorCache;
    Field<std::uint32_t>(cache) = vtables::kWCSkipListBase_IntHICON;
    CallThis(S3RE_CALL(kSkipListClear, watcom::WCSkipNonTempBase_Clear), cache);
    Field<std::uint32_t>(cache) = vtables::kWCExcept;
    return CallThis(S3RE_CALL(kBaseDestroy, DirectX_CGameMainWindow_Destructor), address);
}

// Purpose: Creates the game's window: a topmost popup over the whole
// screen with the given title.
std::uint32_t __fastcall CSiedlerMainWindow_Create(Self* self, void*, const String* title) {
    CREATESTRUCTA create;  // hInstance, lpszClass: left to CreateEx (uninitialized in the original)
    create.dwExStyle = kExStyleTopmost;
    create.lpszName = msvc6::detail::CStr(title);  // "" (0x6553a0) without a buffer
    create.style = static_cast<LONG>(self->unk18);
    create.x = 0;
    create.y = 0;
    create.cx = g_importGetSystemMetrics.get()(SM_CXSCREEN);
    create.cy = g_importGetSystemMetrics.get()(SM_CYSCREEN);
    create.hwndParent = nullptr;
    create.hMenu = nullptr;
    create.lpCreateParams = nullptr;
    std::uint32_t eax =
        CallThis(S3RE_CALL(kCreateEx, Win32_CWindow_CreateEx), reinterpret_cast<std::uintptr_t>(self), &create);
    const std::uint8_t demo = g_optionDemo.get();
    eax = (eax & 0xffffff00u) | demo;
    if (demo != 0) {
        eax = static_cast<std::uint32_t>(g_importShowCursor.get()(FALSE));
    }
    return eax;
}

// Purpose: Describes the game's window class (double clicks, no
// background brush, the arrow cursor, the game's icon).
WNDCLASSA* __fastcall CSiedlerMainWindow_GetWindowClass(Self* self, void*, WNDCLASSA* result) {
    self->cursor = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
        g_importLoadCursorA.get()(nullptr, MAKEINTRESOURCEA(kArrowCursor))));
    if (self->cursor == 0) {
        String location;
        framework::MakeEmpty(&location, static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(result)));
        framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(),
                                        static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(result)));
        const std::uint32_t error = g_importGetLastError.get()();
        framework::DestroyedOnUnwind(&location, [&] {  // (the location's EH state, b2-part4)
            S3RE_CALL_AS(kThrowWin32Error, Win32_ThrowWin32Error, ThrowWin32ErrorFn)(
                texts::kVerifyCursorNotNull.c_str(), texts::kMainWindowFile.c_str(), kLineWindowClassCursor, error,
                &location);
        });
    }
    WNDCLASSA windowClass;
    const auto* base =
        reinterpret_cast<const WNDCLASSA*>(CallThis(S3RE_CALL(kBaseWindowClass, Win32_CWindow_GetWindowClass),
                                                    reinterpret_cast<std::uintptr_t>(self), &windowClass));
    std::memcpy(&windowClass, base, sizeof(windowClass));
    windowClass.lpszClassName = texts::kWindowClassName.c_str();
    windowClass.style |= kStyleDoubleClicks;
    windowClass.hbrBackground = static_cast<HBRUSH>(g_importGetStockObject.get()(kNullBrush));
    windowClass.hCursor = reinterpret_cast<HCURSOR>(static_cast<std::uintptr_t>(self->cursor));
    windowClass.hIcon = static_cast<HICON>(g_importLoadIconA.get()(
        reinterpret_cast<void*>(*reinterpret_cast<std::uint32_t*>(g_app.get() + kAppInstance)), kIconId));
    std::memcpy(result, &windowClass, sizeof(windowClass));
    return result;
}

using ConstructFn = Self*(__fastcall*)(Self* self, void* edx, std::uint32_t consoleThread, std::uint32_t queue);
using DestroyFn = std::uint32_t(__fastcall*)(Self* self, void* edx);
using CreateFn = std::uint32_t(__fastcall*)(Self* self, void* edx, const String* title);
using WindowClassFn = WNDCLASSA*(__fastcall*)(Self* self, void* edx, WNDCLASSA* result);

S3RE_HOOK(0x0045aca0, CSiedlerMainWindow_Construct, ConstructFn, Original_CSiedlerMainWindow_Construct,
          CSiedlerMainWindow_Construct);
S3RE_HOOK(0x0045ad60, CSiedlerMainWindow_Destroy, DestroyFn, Original_CSiedlerMainWindow_Destroy,
          CSiedlerMainWindow_Destroy);
S3RE_HOOK(0x0045ade0, CSiedlerMainWindow_Create, CreateFn, Original_CSiedlerMainWindow_Create,
          CSiedlerMainWindow_Create);
S3RE_HOOK(0x0045aeb0, CSiedlerMainWindow_GetWindowClass, WindowClassFn, Original_CSiedlerMainWindow_GetWindowClass,
          CSiedlerMainWindow_GetWindowClass);

#if S3RE_WITH_TESTS
// ---- tests
//
// The member test kit (game/ui/member_test_kit.h): the window at kThis in
// a random buffer, the callees recording stubs, the imports recording
// stdcall stubs (patched into the import table; LoadCursorA returns 0 in a
// third of the calls); CreateEx records only the CREATESTRUCT's defined
// fields; the base GetWindowClass returns a WNDCLASS in the buffer. The
// VERIFY's throw (the real ThrowWin32Error) is caught; the thrown object's
// record lands in the buffer, which is compared.

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kTitle = 0x100;
constexpr std::size_t kTitleText = 0x140;
constexpr std::size_t kBaseClass = 0x200;
constexpr std::size_t kResult = 0x300;
constexpr std::size_t kCaught = 0x380;
constexpr std::size_t kFakeApp = 0x3a0;
constexpr std::uint32_t kImportId = 0xa0000000u;

std::uint32_t __fastcall FakeCreateEx(std::uintptr_t self, void*, const CREATESTRUCTA* cs) {
    const std::uint32_t fields[] = {
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(cs->lpCreateParams)),
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(cs->hMenu)),
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(cs->hwndParent)),
        static_cast<std::uint32_t>(cs->cy), static_cast<std::uint32_t>(cs->cx), static_cast<std::uint32_t>(cs->y),
        static_cast<std::uint32_t>(cs->x), static_cast<std::uint32_t>(cs->style),
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(cs->lpszName)), cs->dwExStyle,
    };
    return kit::Record(kCreateEx, static_cast<std::uint32_t>(self), fields, 8, false) ^
           kit::Record(kCreateEx + 1, 0, fields + 8, 2, false);
}

std::uint32_t __fastcall FakeBaseWindowClass(std::uintptr_t self, void*, std::uint32_t local) {
    kit::Record(kBaseWindowClass, static_cast<std::uint32_t>(self), &local, 1, false);
    return static_cast<std::uint32_t>(kit::Current().base + kBaseClass);
}

// LoadCursorA fails in a third of the calls.
std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = 0x9e3779b9u ^ call.callee;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = hash * 31 + call.args[i];
    }
    hash ^= hash >> 11;
    return call.callee == kImportId + 1 && hash % 3 == 0 ? 0 : hash;
}

struct ImportPatch {
    std::uintptr_t slot;
    std::uint32_t stub;
};

void PatchImports() {
    const ImportPatch patches[] = {
        {g_importGetSystemMetrics.address(), reinterpret_cast<std::uint32_t>(&kit::StdStub<kImportId + 0, 0>)},
        {g_importLoadCursorA.address(), reinterpret_cast<std::uint32_t>(&kit::StdStub<kImportId + 1, 0, 1>)},
        {g_importShowCursor.address(), reinterpret_cast<std::uint32_t>(&kit::StdStub<kImportId + 2, 0>)},
        {g_importGetLastError.address(), reinterpret_cast<std::uint32_t>(&kit::StdStub<kImportId + 3>)},
        {g_importGetStockObject.address(), reinterpret_cast<std::uint32_t>(&kit::StdStub<kImportId + 4, 0>)},
        {g_importLoadIconA.address(), reinterpret_cast<std::uint32_t>(&kit::StdStub<kImportId + 5, 0, 1>)},
    };
    for (const ImportPatch& p : patches) {
        test::PatchBytes(p.slot, &p.stub, 4);
    }
}

void UnpatchImports() {
    for (std::uintptr_t slot : {g_importLoadIconA.address(), g_importGetStockObject.address(),
                                g_importGetLastError.address(), g_importShowCursor.address(),
                                g_importLoadCursorA.address(), g_importGetSystemMetrics.address()}) {
        test::UnpatchBytes(slot);
    }
}

void NoSetup(test::Rng&, std::uint8_t*) {}

void CreateSetup(test::Rng& rng, std::uint8_t* b) {
    if (rng.Below(3) == 0) {
        kit::Put(b, kTitle + 4, 0);
    } else {
        kit::Link(b, kTitle + 4, kTitleText);
    }
    g_optionDemo.get() = static_cast<std::uint8_t>(rng.Below(2));
}

void ClassSetup(test::Rng&, std::uint8_t* b) {
    std::memset(b + kCaught, 0, sizeof(test::CaughtException));
    g_app.get() = b + kFakeApp;
}

WNDCLASSA* RunWindowClass(WindowClassFn fn, std::uintptr_t base) {
    auto* caught = reinterpret_cast<test::CaughtException*>(base + kCaught);
    __try {
        return fn(reinterpret_cast<Self*>(base + kThis), nullptr, reinterpret_cast<WNDCLASSA*>(base + kResult));
    } __except (test::CatchGameException(GetExceptionInformation(), caught)) {
        return nullptr;
    }
}

struct Members {
    ConstructFn construct = &CSiedlerMainWindow_Construct;
    CreateFn create = &CSiedlerMainWindow_Create;
    WindowClassFn windowClass = &CSiedlerMainWindow_GetWindowClass;
};

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kBaseConstruct, 0>()
        .This<kBaseDestroy, 0>()
        .This<kSkipListConstruct, 3>()
        .This<kSkipListClear, 0>();
    test::PatchJump(kCreateEx, reinterpret_cast<const void*>(&FakeCreateEx));
    test::PatchJump(kBaseWindowClass, reinterpret_cast<const void*>(&FakeBaseWindowClass));
    PatchImports();
    const std::uint8_t savedDemo = g_optionDemo.get();
    std::uint8_t* const savedApp = g_app.get();

    kit::Compare(
        ctx, "Construct", cases, NoSetup,
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = r.Next32();
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                Original_CSiedlerMainWindow_Construct(reinterpret_cast<Self*>(base + kThis), nullptr, a, r.Next32())));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t a = r.Next32();
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                ours.construct(reinterpret_cast<Self*>(base + kThis), nullptr, a, r.Next32())));
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "Destroy", cases, NoSetup,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_CSiedlerMainWindow_Destroy(reinterpret_cast<Self*>(base + kThis), nullptr);
        },
        [&](std::uintptr_t base, test::Rng&) {
            return CSiedlerMainWindow_Destroy(reinterpret_cast<Self*>(base + kThis), nullptr);
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "Create", cases, CreateSetup,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_CSiedlerMainWindow_Create(reinterpret_cast<Self*>(base + kThis), nullptr,
                                                      reinterpret_cast<const String*>(base + kTitle));
        },
        [&](std::uintptr_t base, test::Rng&) {
            return ours.create(reinterpret_cast<Self*>(base + kThis), nullptr,
                               reinterpret_cast<const String*>(base + kTitle));
        },
        0xffffffffu, &Effect);
    kit::Compare(
        ctx, "GetWindowClass", cases, ClassSetup,
        [&](std::uintptr_t base, test::Rng&) {
            return static_cast<std::uint32_t>(
                reinterpret_cast<std::uintptr_t>(RunWindowClass(Original_CSiedlerMainWindow_GetWindowClass, base)));
        },
        [&](std::uintptr_t base, test::Rng&) {
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(RunWindowClass(ours.windowClass, base)));
        },
        0xffffffffu, &Effect);

    g_app.get() = savedApp;
    g_optionDemo.get() = savedDemo;
    UnpatchImports();
    test::UnpatchJump(kBaseWindowClass);
    test::UnpatchJump(kCreateEx);
}

// Wrong implementations.
Self* __fastcall WrongConstruct(Self* self, void* edx, std::uint32_t thread, std::uint32_t queue) {
    CSiedlerMainWindow_Construct(self, edx, thread, queue);
    self->signal_queue = 0;
    return self;
}
std::uint32_t __fastcall WrongCreate(Self* self, void* edx, const String* title) {
    g_optionDemo.get() = 0;  // the cursor never hidden
    return CSiedlerMainWindow_Create(self, edx, title) & 0xffffff00u;
}
WNDCLASSA* __fastcall WrongWindowClass(Self* self, void* edx, WNDCLASSA* result) {
    CSiedlerMainWindow_GetWindowClass(self, edx, result);
    result->style &= ~kStyleDoubleClicks;
    return result;
}

}  // namespace

S3RE_TEST(MainWindowMembers_MatchOriginal) {
    CompareAll(ctx, Members{}, 300);
}

S3RE_TEST(MainWindowMembers_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 3; ++k) {
        Members wrong;
        switch (k) {
        case 0: wrong.construct = &WrongConstruct; break;
        case 1: wrong.create = &WrongCreate; break;
        default: wrong.windowClass = &WrongWindowClass; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 60);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
