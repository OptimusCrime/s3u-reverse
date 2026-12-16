// More members of the console thread (CConsoleThread, layout in
// console_thread_layout.h; Dirk\Console.cpp) and the draw data's
// destructor compiled into that file. All thiscall.
//
// CConsoleThread::LeaveState (0x00405380; vtable slot 5, which
//   SetGameState calls before it changes the state): state 0 ->
//   LeaveMenus 0x405600, state 1 -> LeaveGame 0x405990, else the Console.cpp
//   assert "Invalid GameState" (line 0x19f; Win32::ThrowAssertmentFailed
//   throws). Then, only when the thread is exiting (+0xb1, set by OnExit),
//   the objects vf04 made: the mouse +0x5c unacquired
//   (CDirectInputDevice::DIUnacquire 0x5b9fb0) and deleted (vtable slot 0
//   with 1; the pointer stays), the DirectDraw object released
//   (ReleaseDirectDraw) if there is one, then the lobby manager +0xac, the
//   lobby +0xa8 and the main window +0x54 deleted (slot 0 with 1) and
//   cleared, the console queue +0x48 deleted through its +4 subobject and
//   cleared, the net session +0x9c deleted and cleared. Was
//   CConsoleThread::vf05.
// CConsoleThread::ReleaseDirectDraw (0x00405b40): the main window's HWND
//   (its +4, Folded_GetMember4 0x618250; 0 without a window), then in a try
//   block CDirectDraw::DDRestoreDisplayMode 0x5bed50 on +0x58, whose
//   catch (DirectX::CDirectDrawException*) deletes the exception (slot 0
//   with 1) and goes on; then IDirectDraw::SetCooperativeLevel (the
//   interface at the CDirectDraw's +4, COM slot 20) with the HWND and
//   DDSCL_NORMAL (8): a failure throws a new CDirectDrawException(hr,
//   "CDirectDraw::DDSetCooperativeLevel", 1) (0x405bbb..0x405bf5, inlined
//   like DirectX::ThrowIfDDFailed 0x405d10, which we call); then the
//   CDirectDraw deleted (slot 0 with 1) and +0x58 = 0. Callers: LeaveState
//   and CSiedlerMainWindow::vf06. Was App_sub_405b40 (its code after the try
//   block is the row App_sub_405b9d, now CConsoleThread::ReleaseDirectDraw_tail).
// CConsoleThread::SetDisplayMode (0x00405c80): (mode) ret 4 -> AL = 1: mode
//   0 / 1 / 2 set 640x480, 800x600 or 1024x768 at 16 bits per pixel
//   (IDirectDraw::SetDisplayMode, COM slot 21, refresh rate and flags 0) on
//   the interface at +0x58's +4, the result checked by ThrowIfDDFailed with
//   "CDirectDraw::DDSetDisplayMode"; another mode does nothing. The rest of
//   EAX: ThrowIfDDFailed's, or mode - 2 for another mode. Caller:
//   CSiedlerMainWindow::vf30. Was App_sub_405c80.
// DrawData::~DrawData (0x00405a50): the 20 message lines (+0xc66d8, 0x1c
//   bytes each) through the CRT's `eh vector destructor iterator` 0x61f18a
//   with their destructor 0x409a50 (the line's std::wstring freed: a shared
//   buffer loses a reference, else operator delete of the characters - 2;
//   pointer, length, capacity 0), the header line's std::wstring (+0xc66c0)
//   freed the same way inline, then the 16 panel captions (+0xc65c0,
//   std::string) through the iterator with ~string 0x401b60. Callers:
//   LeaveGame, CDrawThread::OnExit, CLogicThread::OnExit. Was App_sub_405a50.
//
// Known difference: the original's exception frames (the try block of
// ReleaseDirectDraw is reimplemented with SEH: the catch runs as an
// __except handler after the inner frames are unwound, which is what the
// original's frame handler does too).

#include "game/framework/framework_layout.h"
#include "game/framework/console_thread_layout.h"
#include "game/graphics/draw_data_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/replacements.h"
#include "game/framework/directx_draw.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall EhVector_Destroy(char* ptr, std::uint32_t size, std::int32_t count,
                                void(__fastcall* dtor)(void*, void*));      // ../msvc6/crt_eh_vector.cpp
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // ../msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall CConsoleThread_LeaveMenus(ConsoleThreadFields* self, void*);  // framework/console_thread_small.cpp
void __fastcall CConsoleThread_LeaveGame(ConsoleThreadFields* self, void*);   // framework/console_thread_small.cpp
std::int32_t __fastcall DirectX_CDirectInputDevice_DIUnacquire(void* self,
                                                               void* /*edx*/);  // framework/directx_input.cpp
void __fastcall CConsoleThread_ReleaseDirectDraw(ConsoleThreadFields* self,
                                                 void*);        // framework/console_thread_members.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);  // framework/folded_getters.cpp
std::uint32_t __stdcall DirectX_ThrowIfDDFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp
void* __fastcall DirectX_CDirectDrawException_Construct(void* self, void* /*edx*/, std::int32_t hr, const char* where,
                                                        std::uint32_t mostDerived);  // framework/directx_input.cpp

namespace {

constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (verified)
constexpr std::uintptr_t kLeaveMenus = 0x00405600;             // CConsoleThread::LeaveMenus (ours)
constexpr std::uintptr_t kLeaveGame = 0x00405990;              // CConsoleThread::LeaveGame (ours)
constexpr std::uintptr_t kReleaseDirectDraw = 0x00405b40;      // CConsoleThread::ReleaseDirectDraw (ours)
constexpr std::uintptr_t kDIUnacquire = 0x005b9fb0;            // DirectX::CDirectInputDevice::DIUnacquire
constexpr std::uintptr_t kWindowHandle = 0x00618250;           // Folded_GetMember4 (the window's +4: its HWND)
constexpr std::uintptr_t kRestoreDisplayMode = 0x005bed50;     // CDirectDraw::DDRestoreDisplayMode (verified)
constexpr std::uintptr_t kThrowIfDDFailed = 0x00405d10;        // DirectX::ThrowIfDDFailed (verified)
constexpr std::uintptr_t kVectorDestructorIterator = 0x0061f18a;  // CRT `eh vector destructor iterator` (stdcall)
S3RE_CODE_CONSTANT std::uintptr_t kMessageLineDestroy = S3RE_CODE(0x00409a50, WString_Destroy);     // a message line's destructor (its std::wstring)
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);          // std::string::~string (verified)

constexpr std::uint32_t kStateMenus = 0;
constexpr std::uint32_t kStateGame = 1;
constexpr std::int32_t kInvalidGameStateLine = 0x19f;
constexpr std::uint32_t kComSetCooperativeLevel = 20;  // IDirectDraw's slot (offset 0x50)
constexpr std::uint32_t kComSetDisplayMode = 21;       // IDirectDraw2's slot (offset 0x54)
constexpr std::uint32_t kDdsclNormal = 8;
constexpr std::uint32_t kBitsPerPixel = 16;
constexpr char kDirectDrawExceptionName[] = ".PAVCDirectDrawException@DirectX@@";

// The display modes of SetDisplayMode (mode 0, 1, 2).
struct DisplayMode {
    std::uint32_t width;
    std::uint32_t height;
};
constexpr DisplayMode kDisplayModes[] = {{640, 480}, {800, 600}, {1024, 768}};

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, std::uint32_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

std::uint32_t AddressOf(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

const std::uint32_t* VtableOf(std::uint32_t object) {
    return *reinterpret_cast<const std::uint32_t* const*>(static_cast<std::uintptr_t>(object));
}

// The scalar deleting destructor (vtable slot 0) with 1.
void DeleteObject(std::uint32_t object) {
    CallThis(VtableOf(object)[0], object, 1);
}

// Deletes an object through the vtable of its subobject at +4.
void DeleteThroughSubobject4(std::uint32_t object) {
    DeleteObject(object + 4);
}

// The IDirectDraw interface at the CDirectDraw's +4.
std::uint32_t DirectDrawInterface(std::uint32_t directDraw) {
    return *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(directDraw + 4));
}

template <typename... Args>
std::int32_t CallCom(std::uint32_t object, std::uint32_t slot, Args... args) {
    using Fn = std::int32_t(__stdcall*)(std::uint32_t, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(VtableOf(object)[slot])(object, static_cast<std::uint32_t>(args)...);
}

void ThrowIfDDFailed(std::int32_t hr, const GameText& where) {
    using Fn = std::uint32_t(__stdcall*)(std::int32_t hr, const char* where);
    S3RE_CALL_AS(kThrowIfDDFailed, DirectX_ThrowIfDDFailed, Fn)(hr, where.c_str());
}

int DirectDrawExceptionFilter(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCDirectDrawExceptionPointer, kDirectDrawExceptionName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// 0x405b7a..0x405b9a: try { DDRestoreDisplayMode } catch (CDirectDrawException* e) { delete e; }
void RestoreDisplayMode(std::uint32_t directDraw) {
    void* caught = nullptr;
    __try {
        reinterpret_cast<framework::CDirectDraw*>(directDraw)->DDRestoreDisplayMode();
    } __except (DirectDrawExceptionFilter(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
}

// A std::wstring freed as the original inlines it (and 0x409a50 does).
void FreeWideText(msvc6::WString* text) {
    if (text->ptr != nullptr) {
        auto* references = reinterpret_cast<std::uint8_t*>(text->ptr) - 1;
        if (*references != 0 && *references != 0xff) {
            --*references;
        } else {
            msvc6::GameOperatorDelete(reinterpret_cast<std::uint8_t*>(text->ptr) - 2);
        }
    }
    text->ptr = nullptr;
    text->len = 0;
    text->res = 0;
}

void DestroyArray(void* first, std::uint32_t size, std::uint32_t count, std::uintptr_t destructor) {
    using Fn = void(__stdcall*)(void*, std::uint32_t, std::uint32_t, std::uintptr_t);
    S3RE_CALL_AS(kVectorDestructorIterator, msvc6::EhVector_Destroy, Fn)(first, size, count, destructor);
}

}  // namespace

// Purpose: Leaves the console thread's current state (the menus or a
// game) before it changes to another; when the program is exiting, also
// destroys the window, DirectDraw, the mouse, the lobby and the network
// session objects.
void __fastcall CConsoleThread_LeaveState(ConsoleThreadFields* self, void*) {
    const std::uint32_t thread = AddressOf(self);
    switch (self->game_state) {
    case kStateMenus:
        CallThis(S3RE_CALL(kLeaveMenus, CConsoleThread_LeaveMenus), thread);
        break;
    case kStateGame:
        CallThis(S3RE_CALL(kLeaveGame, CConsoleThread_LeaveGame), thread);
        break;
    default: {
        using ThrowFn = void(__fastcall*)(const char* expression, const char* file, std::int32_t line);
        S3RE_CALL_AS(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed, ThrowFn)(
            texts::kInvalidGameState, texts::kConsoleFile, kInvalidGameStateLine);
        break;
    }
    }
    if (self->exiting_b1 == 0) {
        return;
    }
    if (self->mouse != 0) {
        CallThis(S3RE_CALL(kDIUnacquire, DirectX_CDirectInputDevice_DIUnacquire), self->mouse);
    }
    if (self->mouse != 0) {
        DeleteObject(self->mouse);
    }
    if (self->direct_draw != 0) {
        CallThis(S3RE_CALL(kReleaseDirectDraw, CConsoleThread_ReleaseDirectDraw), thread);
    }
    if (self->lobby_manager != 0) {
        DeleteObject(self->lobby_manager);
    }
    self->lobby_manager = 0;
    if (self->lobby != nullptr) {
        DeleteObject(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->lobby)));
    }
    self->lobby = nullptr;
    if (self->main_window != 0) {
        DeleteObject(self->main_window);
    }
    self->main_window = 0;
    if (self->console_queue != 0) {
        DeleteThroughSubobject4(self->console_queue);
    }
    self->console_queue = 0;
    if (self->net_session != 0) {
        DeleteObject(self->net_session);
    }
    self->net_session = 0;
}

// Purpose: Gives the screen back to Windows (the desktop's display mode
// and normal cooperation) and destroys the DirectDraw object.
void __fastcall CConsoleThread_ReleaseDirectDraw(ConsoleThreadFields* self, void*) {
    std::uint32_t window = 0;
    if (self->main_window != 0) {
        window = CallThis(S3RE_CALL(kWindowHandle, Folded_GetMember4), self->main_window);
    }
    RestoreDisplayMode(self->direct_draw);
    const std::int32_t hr = CallCom(DirectDrawInterface(self->direct_draw), kComSetCooperativeLevel, window,
                                    kDdsclNormal);
    if (hr < 0) {
        ThrowIfDDFailed(hr, texts::kDDSetCooperativeLevel);
    }
    if (self->direct_draw != 0) {
        DeleteObject(self->direct_draw);
    }
    self->direct_draw = 0;
}

// Purpose: Switches the screen to the resolution of a screen layout (0:
// 640x480, 1: 800x600, 2: 1024x768, 16-bit colour).
std::uint32_t __fastcall CConsoleThread_SetDisplayMode(ConsoleThreadFields* self, void*, std::uint32_t mode) {
    if (mode >= sizeof(kDisplayModes) / sizeof(kDisplayModes[0])) {
        return (mode - 2) & 0xffffff00u | 1;
    }
    const std::int32_t hr = CallCom(DirectDrawInterface(self->direct_draw), kComSetDisplayMode,
                                    kDisplayModes[mode].width, kDisplayModes[mode].height, kBitsPerPixel, 0, 0);
    using Fn = std::uint32_t(__stdcall*)(std::int32_t hr, const char* where);
    const std::uint32_t result =
        S3RE_CALL_AS(kThrowIfDDFailed, DirectX_ThrowIfDDFailed, Fn)(hr, texts::kDDSetDisplayMode.c_str());
    return (result & 0xffffff00u) | 1;
}

// Purpose: Destroys the draw data's texts (the message lines, the line
// above them and the panel captions) when a game's draw data is freed.
void __fastcall DrawData_Destroy(DrawDataView* self, void*) {
    DestroyArray(self->messages, sizeof(DrawMessageLine), kDrawMessageLines, kMessageLineDestroy);
    FreeWideText(&self->message_header.text);
    DestroyArray(self->panel_captions, sizeof(msvc6::String), sizeof(self->panel_captions) / sizeof(msvc6::String),
                 kStringDestroy);
}

using MemberFn = void(__fastcall*)(ConsoleThreadFields* self, void* edx);
using DisplayModeFn = std::uint32_t(__fastcall*)(ConsoleThreadFields* self, void* edx, std::uint32_t mode);
using DrawDataDestroyFn = void(__fastcall*)(DrawDataView* self, void* edx);

S3RE_HOOK(0x00405380, CConsoleThread_LeaveState, MemberFn, Original_CConsoleThread_LeaveState,
          CConsoleThread_LeaveState);
S3RE_HOOK(0x00405b40, CConsoleThread_ReleaseDirectDraw, MemberFn, Original_CConsoleThread_ReleaseDirectDraw,
          CConsoleThread_ReleaseDirectDraw);
S3RE_HOOK(0x00405c80, CConsoleThread_SetDisplayMode, DisplayModeFn, Original_CConsoleThread_SetDisplayMode,
          CConsoleThread_SetDisplayMode);
S3RE_HOOK(0x00405a50, DrawData_Destroy, DrawDataDestroyFn, Original_DrawData_Destroy, DrawData_Destroy);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LeaveState, ReleaseDirectDraw and SetDisplayMode on a fake console
// thread: a buffer whose objects (+0x48 through its +4 subobject, +0x54,
// +0x58, +0x5c, +0x9c, +0xa8, +0xac; some null) have a recording fake
// vtable (slot 0, the deleting destructor), the CDirectDraw's +4 a fake
// IDirectDraw (SetCooperativeLevel, SetDisplayMode: recorded, HRESULTs
// chosen per case). The callees are recording stubs; DDRestoreDisplayMode
// sometimes throws a real CDirectDrawException (both catch it); a failed
// HRESULT throws one out of the function (ThrowIfDDFailed runs; caught by
// the test). Compared: whether it threw, the buffer (pointers into it made
// relative), EAX, the stub calls and the fake calls in order.
// DrawData::~DrawData on two draw data buffers whose texts are empty,
// shared, frozen or own game-heap buffers: compared are the texts' fields
// and the count bytes of the shared buffers (the others are freed).

namespace {

constexpr std::size_t kFakeBytes = 0x400;
constexpr std::uint32_t kFakeObjects = 0x100;  // 7 objects of 0x20 bytes
constexpr std::uint32_t kFakeInterface = 0x300;
constexpr std::uint32_t kObjectOffsets[] = {0x48, 0x54, 0x58, 0x5c, 0x9c, 0xa8, 0xac};
constexpr std::uint32_t kDirectDrawObject = kFakeObjects + 0x20 * 2;  // the object of +0x58

std::vector<std::uint32_t>* g_memberLog = nullptr;
std::uintptr_t g_memberBase = 0;
std::int32_t g_hresults[2] = {};  // SetCooperativeLevel, SetDisplayMode

std::uint32_t Rel(std::uintptr_t p) {
    return static_cast<std::uint32_t>(p - g_memberBase);
}

std::uint32_t __fastcall FakeDelete(std::uintptr_t self, void*, std::uint32_t flags) {
    g_memberLog->insert(g_memberLog->end(), {0xde1u, Rel(self), flags});
    return static_cast<std::uint32_t>(self);
}
std::int32_t __stdcall FakeSetCooperativeLevel(std::uintptr_t self, std::uint32_t window, std::uint32_t flags) {
    g_memberLog->insert(g_memberLog->end(), {0xc00u, Rel(self), window, flags});
    return g_hresults[0];
}
std::int32_t __stdcall FakeSetDisplayMode(std::uintptr_t self, std::uint32_t width, std::uint32_t height,
                                          std::uint32_t bits, std::uint32_t refresh, std::uint32_t flags) {
    g_memberLog->insert(g_memberLog->end(), {0xd15u, Rel(self), width, height, bits, refresh, flags});
    return g_hresults[1];
}

const std::uintptr_t kFakeObjectVtable[1] = {reinterpret_cast<std::uintptr_t>(&FakeDelete)};
std::uintptr_t g_fakeComVtable[22] = {};

// A CDirectDrawException thrown as the game throws it (0x405bbb..0x405bf5).
void ThrowDirectDrawException() {
    void* block = msvc6::GameOperatorNew(0x20);
    using ConstructFn = void*(__fastcall*)(void* self, void* edx, std::int32_t hr, const char* where,
                                           std::uint32_t flag);
    void* exception = S3RE_CALL_AS(0x005be180, DirectX_CDirectDrawException_Construct, ConstructFn)(
        block, nullptr, static_cast<std::int32_t>(0x80004005), texts::kDDSetCooperativeLevel.c_str(), 1);
    using ThrowFn = void(__stdcall*)(void* object, const void* info);
    [[maybe_unused]] constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(
        &exception, reinterpret_cast<const void*>(throw_info::kDirectDrawException));
}

struct MemberOutcome {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<std::uint8_t> image;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
};

using MemberCall = std::function<std::uint32_t(ConsoleThreadFields* thread)>;

// A failed SetCooperativeLevel / SetDisplayMode throws a real
// CDirectDrawException out of the function (ThrowIfDDFailed runs).
bool RunGuarded(const MemberCall* call, ConsoleThreadFields* thread, std::uint32_t* eax) {
    __try {
        *eax = (*call)(thread);
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

MemberOutcome RunMember(const std::vector<std::uint8_t>& start, bool throwInRestore, const MemberCall& call) {
    MemberOutcome out;
    out.image = start;
    std::uint8_t* image = out.image.data();
    g_memberBase = reinterpret_cast<std::uintptr_t>(image);
    g_memberLog = &out.log;
    g_fakeComVtable[kComSetCooperativeLevel] = reinterpret_cast<std::uintptr_t>(&FakeSetCooperativeLevel);
    g_fakeComVtable[kComSetDisplayMode] = reinterpret_cast<std::uintptr_t>(&FakeSetDisplayMode);
    auto put = [image](std::size_t at, std::uintptr_t value) {
        const auto v = static_cast<std::uint32_t>(value);
        std::memcpy(image + at, &v, 4);
    };
    const std::uint8_t nulls = start[0x3ff];
    const bool someNull = start[0x3fe] < 0x60;  // noqa-style: offsets
    for (std::size_t n = 0; n < sizeof(kObjectOffsets) / sizeof(kObjectOffsets[0]); ++n) {
        const std::uint32_t object = kFakeObjects + 0x20 * static_cast<std::uint32_t>(n);
        const bool null = someNull && (nulls >> n & 1) != 0 && kObjectOffsets[n] != 0x58;  // noqa-style: offsets
        put(kObjectOffsets[n], null ? 0 : g_memberBase + object);
        put(object, reinterpret_cast<std::uintptr_t>(kFakeObjectVtable));
        put(object + 4, kObjectOffsets[n] == 0x48 ? reinterpret_cast<std::uintptr_t>(kFakeObjectVtable)  // noqa-style: offsets
                                                  : g_memberBase + kFakeInterface);
    }
    put(kFakeInterface, reinterpret_cast<std::uintptr_t>(g_fakeComVtable));
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(image));
        stubs.Install<0, kLeaveMenus>();
        stubs.Install<0, kLeaveGame>();
        stubs.Install<0, kReleaseDirectDraw>();
        stubs.Install<1, kThrowAssertmentFailed>();
        stubs.Install<0, kDIUnacquire>();
        stubs.Install<0, kWindowHandle>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x1234u; });
        stubs.Install<0, kRestoreDisplayMode>([throwInRestore](CGameData*, std::uint32_t, const std::uint32_t*) {
            if (throwInRestore) {
                ThrowDirectDrawException();
            }
            return 0u;
        });
        out.threw = RunGuarded(&call, reinterpret_cast<ConsoleThreadFields*>(image), &out.eax);
        out.calls = stubs.Take();
    }
    for (test::StubCall& c : out.calls) {
        if (c.callee == kThrowAssertmentFailed) {
            c.self = 0;  // ECX is a text in S3.EXE (the same in both)
        }
        const std::uintptr_t self = g_memberBase + c.self;
        if (c.self != 0 && (self < g_memberBase || self >= g_memberBase + kFakeBytes)) {
            c.self = static_cast<std::uint32_t>(self);
        }
    }
    for (std::size_t at = 0; at + 4 <= kFakeBytes; at += 4) {
        std::uint32_t v = 0;
        std::memcpy(&v, image + at, 4);
        if (v >= g_memberBase && v < g_memberBase + kFakeBytes) {
            v = Rel(v);
            std::memcpy(image + at, &v, 4);
        }
    }
    g_memberLog = nullptr;
    return out;
}

struct MemberFunctions {
    MemberFn leaveState;
    MemberFn releaseDirectDraw;
    DisplayModeFn setDisplayMode;
};

int CompareMembers(test::Context& ctx, const MemberFunctions& candidate, int cases) {
    const MemberFunctions original{Original_CConsoleThread_LeaveState, Original_CConsoleThread_ReleaseDirectDraw,
                                   Original_CConsoleThread_SetDisplayMode};
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        std::vector<std::uint8_t> start(kFakeBytes);
        ctx.rng().Fill(start.data(), start.size());
        for (std::size_t at = 3; at < kFakeBytes; at += 4) {
            start[at] |= 0x80;  // no random dword looks like a pointer into either buffer
        }
        const std::uint32_t states[] = {0, 1, 1, 0, 2, ctx.rng().Next32()};
        const std::uint32_t state = states[ctx.rng().Below(6)];
        std::memcpy(start.data() + 0x44, &state, 4);
        start[0xb1] = static_cast<std::uint8_t>(ctx.rng().Chance(1, 2) ? 0 : ctx.rng().Below(256));
        const std::uint32_t which = ctx.rng().Below(3);
        const std::uint32_t mode = ctx.rng().Chance(4, 5) ? ctx.rng().Below(4) : ctx.rng().Next32();
        const bool throwInRestore = ctx.rng().Chance(1, 4);
        g_hresults[0] = ctx.rng().Chance(2, 3) ? 0 : static_cast<std::int32_t>(0x80000000u | ctx.rng().Next32());
        g_hresults[1] = ctx.rng().Chance(2, 3) ? 0 : static_cast<std::int32_t>(0x80000000u | ctx.rng().Next32());
        auto run = [&](const MemberFunctions& f) {
            return RunMember(start, throwInRestore, [&](ConsoleThreadFields* thread) -> std::uint32_t {
                switch (which) {
                case 0:
                    f.leaveState(thread, nullptr);
                    return 0;
                case 1:
                    f.releaseDirectDraw(thread, nullptr);
                    return 0;
                default:
                    return f.setDisplayMode(thread, nullptr, mode) & 0xff;
                }
            });
        };
        const MemberOutcome expected = run(original);
        const MemberOutcome actual = run(candidate);
        bool same = S3RE_EXPECT_EQ(expected.threw, actual.threw);
        if (!expected.threw) {
            same = S3RE_EXPECT_EQ(expected.eax, actual.eax) && same;
        }
        same = S3RE_EXPECT_MEM_EQ(expected.image.data(), actual.image.data(), kFakeBytes) && same;
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        same = S3RE_EXPECT(expected.calls == actual.calls) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: function %u, state %u, mode %u, throw %d", i, which, state, mode,
                     throwInRestore ? 1 : 0);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: leaves the lobby manager pointer set.
void __fastcall WrongLeaveState(ConsoleThreadFields* self, void* edx) {
    const std::uint32_t manager = self->lobby_manager;
    CConsoleThread_LeaveState(self, edx);
    if (self->exiting_b1 != 0) {
        self->lobby_manager = manager;
    }
}

// Wrong: 800x600 for mode 2 as well.
std::uint32_t __fastcall WrongSetDisplayMode(ConsoleThreadFields* self, void* edx, std::uint32_t mode) {
    return CConsoleThread_SetDisplayMode(self, edx, mode == 2 ? 1 : mode);
}

// --- DrawData::~DrawData ---

constexpr std::uint32_t kDrawDataTextsBegin = offsetof(DrawDataView, panel_captions);
constexpr std::uint32_t kDrawDataTextsEnd = offsetof(DrawDataView, messages) + sizeof(DrawMessageLine) * 20;

struct TextPlan {
    std::uint32_t at;   // the text's offset in the draw data
    bool wide;
    std::uint8_t kind;  // 0 empty, 1 own, 2 shared, 3 frozen
    std::uint8_t count;
    std::uint32_t length;
};

std::vector<TextPlan> PlanTexts(test::Rng& rng) {
    std::vector<TextPlan> plans;
    auto add = [&](std::uint32_t at, bool wide) {
        const auto kind = static_cast<std::uint8_t>(rng.Below(4));
        const std::uint8_t count = kind == 2 ? static_cast<std::uint8_t>(1 + rng.Below(0xfe)) : kind == 3 ? 0xff : 0;
        plans.push_back({at, wide, kind, count, rng.Below(8)});
    };
    for (std::uint32_t k = 0; k < 16; ++k) {
        add(kDrawDataTextsBegin + 0x10 * k, false);
    }
    add(offsetof(DrawDataView, message_header), true);
    for (std::uint32_t k = 0; k < 20; ++k) {
        add(offsetof(DrawDataView, messages) + 0x1c * k, true);
    }
    return plans;
}

// Fills the texts of `data` by the plans; returns the buffers that stay
// (the shared ones).
std::vector<std::uint8_t*> FillTexts(std::uint8_t* data, const std::vector<TextPlan>& plans) {
    std::vector<std::uint8_t*> kept;
    for (const TextPlan& plan : plans) {
        std::uint32_t fields[3] = {0, 0, 0};
        if (plan.kind != 0) {
            const std::uint32_t unit = plan.wide ? 2 : 1;
            const std::uint32_t bytes = (plan.length + 2) * unit + 2;
            auto* block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(bytes));
            std::memset(block, 0x41, bytes);
            std::uint8_t* text = block + unit;
            text[-1] = plan.count;
            fields[0] = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(text));
            fields[1] = plan.length;
            fields[2] = plan.length + 1;
            if (plan.kind == 2) {  // frozen (0xff) buffers are freed like own ones
                kept.push_back(block);
            }
        }
        std::memcpy(data + plan.at + 4, fields, sizeof(fields));
    }
    return kept;
}

int CompareDrawDataDestroy(test::Context& ctx, DrawDataDestroyFn candidate, int cases) {
    int failures = 0;
    std::vector<std::uint8_t> a(sizeof(DrawDataView));
    std::vector<std::uint8_t> b(sizeof(DrawDataView));
    const std::uint32_t textBytes = kDrawDataTextsEnd - kDrawDataTextsBegin;
    for (int i = 0; i < cases; ++i) {
        const std::vector<TextPlan> plans = PlanTexts(ctx.rng());
        ctx.rng().Fill(a.data() + kDrawDataTextsBegin, textBytes);
        std::memcpy(b.data() + kDrawDataTextsBegin, a.data() + kDrawDataTextsBegin, textBytes);
        const std::vector<std::uint8_t*> keptA = FillTexts(a.data(), plans);
        const std::vector<std::uint8_t*> keptB = FillTexts(b.data(), plans);
        Original_DrawData_Destroy(reinterpret_cast<DrawDataView*>(a.data()), nullptr);
        candidate(reinterpret_cast<DrawDataView*>(b.data()), nullptr);
        bool same = S3RE_EXPECT_MEM_EQ(a.data() + kDrawDataTextsBegin, b.data() + kDrawDataTextsBegin, textBytes);
        for (std::size_t k = 0; k < keptA.size(); ++k) {
            // The count byte is the block's byte 0 (std::string) or 1 (std::wstring).
            same = S3RE_EXPECT_MEM_EQ(keptA[k], keptB[k], 2) && same;
            msvc6::GameOperatorDelete(keptA[k]);
            msvc6::GameOperatorDelete(keptB[k]);
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  draw data case %d", i);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: leaves the last message line alone.
void __fastcall WrongDrawDataDestroy(DrawDataView* self, void*) {
    DestroyArray(self->messages, sizeof(DrawMessageLine), kDrawMessageLines - 1, kMessageLineDestroy);
    FreeWideText(&self->message_header.text);
    DestroyArray(self->panel_captions, sizeof(msvc6::String), 16, kStringDestroy);
}

}  // namespace

S3RE_TEST(ConsoleThreadMembers_MatchOriginal) {
    CompareMembers(ctx, {&CConsoleThread_LeaveState, &CConsoleThread_ReleaseDirectDraw, &CConsoleThread_SetDisplayMode},
                   1500);
    CompareDrawDataDestroy(ctx, &DrawData_Destroy, 200);
}

S3RE_TEST(ConsoleThreadMembers_ComparisonDetectsWrongImplementation) {
    const MemberFunctions wrongs[] = {
        {&WrongLeaveState, &CConsoleThread_ReleaseDirectDraw, &CConsoleThread_SetDisplayMode},
        {&CConsoleThread_LeaveState, &CConsoleThread_ReleaseDirectDraw, &WrongSetDisplayMode},
    };
    for (const MemberFunctions& wrong : wrongs) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        S3RE_EXPECT(CompareMembers(probe, wrong, 300) > 0);
    }
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareDrawDataDestroy(probe, &WrongDrawDataDestroy, 30) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
