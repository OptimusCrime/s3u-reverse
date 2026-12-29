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

#include "game/framework/main_window_layout.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/console_thread_layout.h"
#include "game/graphics/draw_data_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/net_session_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/logic/logic_thread_layout.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/replacements.h"
#include "game/framework/directx_draw.h"
#include "game/framework/exceptions.h"
#include "msvc6/throw.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __fastcall WString_Destroy(WString* self, void* edx);  // msvc6/wstring.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall CConsoleThread_ReleaseDirectDraw(CConsoleThread* self,
                                                 void*);        // framework/console_thread_members.cpp
std::uint32_t __stdcall DirectX_ThrowIfDDFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp
s3re::game::framework::CDirectDrawException* __fastcall DirectX_CDirectDrawException_Construct(s3re::game::framework::CDirectDrawException* self, void* /*edx*/, std::int32_t hr, const char* where,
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
S3RE_CODE_CONSTANT std::uintptr_t kMessageLineDestroy = S3RE_CODE(0x00409a50, msvc6::WString_Destroy);     // a message line's destructor (its std::wstring)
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

void ThrowIfDDFailed(std::int32_t hr, const GameText& where) {
    using Fn = std::uint32_t(__stdcall*)(std::int32_t hr, const char* where);
    S3RE_CALL(kThrowIfDDFailed, DirectX_ThrowIfDDFailed)(hr, where.c_str());
}

int DirectDrawExceptionFilter(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCDirectDrawExceptionPointer, kDirectDrawExceptionName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// 0x405b7a..0x405b9a: try { DDRestoreDisplayMode } catch (CDirectDrawException* e) { delete e; }
void RestoreDisplayMode(framework::CDirectDraw* directDraw) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        directDraw->DDRestoreDisplayMode();
    } S3RE_CATCH(DirectDrawExceptionFilter(S3RE_THROWN, &caught)) {
        msvc6::DeleteCaughtException(caught);
    } S3RE_CATCH_END
}

// A std::wstring freed as the original inlines it (and 0x409a50 does).
void FreeWideText(msvc6::WString* text) {
    if (text->ptr != nullptr) {
        auto* references = &text->ReferenceCount();
        if (*references != 0 && *references != 0xff) {
            --*references;
        } else {
            msvc6::GameOperatorDelete(text->Block());
        }
    }
    text->ptr = nullptr;
    text->len = 0;
    text->res = 0;
}

// Destroys an array's elements, the last first (the original's `eh vector
// destructor iterator' 0x61f18a; these destructors don't throw).
template <typename T, std::size_t count, typename Destructor>
void DestroyArray(T (&elements)[count], Destructor destructor) {
    for (std::size_t i = count; i-- > 0;) {
        destructor(&elements[i]);
    }
}

}  // namespace

// Purpose: Leaves the console thread's current state (the menus or a
// game) before it changes to another; when the program is exiting, also
// destroys the window, DirectDraw, the mouse, the lobby and the network
// session objects.
void __fastcall CConsoleThread_LeaveState(CConsoleThread* self, void*) {
    CConsoleThread* const thread = self;
    switch (self->game_state) {
    case kStateMenus:
        thread->LeaveMenus();
        break;
    case kStateGame:
        thread->LeaveGame();
        break;
    default: {
        using ThrowFn = void(__fastcall*)(const char* expression, const char* file, std::int32_t line);
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
            texts::kInvalidGameState, texts::kConsoleFile, kInvalidGameStateLine);
        break;
    }
    }
    if (self->exiting_b1 == 0) {
        return;
    }
    if (self->mouse != 0) {
        self->mouse->DIUnacquire();
    }
    if (self->mouse != 0) {
        delete self->mouse;
    }
    if (self->direct_draw != 0) {
        thread->ReleaseDirectDraw();
    }
    if (self->lobby_manager != 0) {
        delete self->lobby_manager;
    }
    self->lobby_manager = 0;
    if (self->lobby != nullptr) {
        delete self->lobby;
    }
    self->lobby = nullptr;
    delete self->main_window;
    self->main_window = 0;
    if (self->console_queue != 0) {
        delete self->console_queue;
    }
    self->console_queue = 0;
    if (self->net_session != 0) {
        delete self->net_session;
    }
    self->net_session = 0;
}

std::uint32_t CConsoleThread::Shutdown() {
    LeaveState();
    return 0;  // (nobody uses the original's EAX)
}

// Purpose: Gives the screen back to Windows (the desktop's display mode
// and normal cooperation) and destroys the DirectDraw object.
void __fastcall CConsoleThread_ReleaseDirectDraw(CConsoleThread* self, void*) {
    WindowHandle window = nullptr;
    if (self->main_window != 0) {
        window = self->main_window->GetHandle();
    }
    RestoreDisplayMode(self->direct_draw);
    const std::int32_t hr =
        self->direct_draw->directDraw->SetCooperativeLevel(window, kDdsclNormal);
    if (hr < 0) {
        ThrowIfDDFailed(hr, texts::kDDSetCooperativeLevel);
    }
    delete self->direct_draw;
    self->direct_draw = 0;
}

// Purpose: Switches the screen to the resolution of a screen layout (0:
// 640x480, 1: 800x600, 2: 1024x768, 16-bit colour).
std::uint32_t __fastcall CConsoleThread_SetDisplayMode(CConsoleThread* self, void*, std::uint32_t mode) {
    if (mode >= sizeof(kDisplayModes) / sizeof(kDisplayModes[0])) {
        return (mode - 2) & 0xffffff00u | 1;
    }
    const std::int32_t hr =
        self->direct_draw->directDraw
            ->SetDisplayMode(kDisplayModes[mode].width, kDisplayModes[mode].height, kBitsPerPixel, 0, 0);
    using Fn = std::uint32_t(__stdcall*)(std::int32_t hr, const char* where);
    const std::uint32_t result =
        S3RE_CALL(kThrowIfDDFailed, DirectX_ThrowIfDDFailed)(hr, texts::kDDSetDisplayMode.c_str());
    return (result & 0xffffff00u) | 1;
}

// Purpose: Destroys the draw data's texts (the message lines, the line
// above them and the panel captions) when a game's draw data is freed.
void __fastcall DrawData_Destroy(DrawDataView* self, void*) {
    DestroyArray(self->messages, [](MessageLine* line) {
        S3RE_CALL(kMessageLineDestroy, msvc6::WString_Destroy)(&line->text, nullptr);
    });
    FreeWideText(&self->message_header.text);
    DestroyArray(self->panel_captions, [](msvc6::String(*pair)[2]) {
        DestroyArray(*pair, [](msvc6::String* caption) {
            S3RE_CALL(kStringDestroy, msvc6::String_Destroy)(caption, nullptr);
        });
    });
}

using MemberFn = void(__fastcall*)(CConsoleThread* self, void* edx);

S3RE_HOOK(0x00405380, CConsoleThread_LeaveState, decltype(&CConsoleThread_LeaveState), Original_CConsoleThread_LeaveState,
          CConsoleThread_LeaveState);
S3RE_HOOK(0x00405b40, CConsoleThread_ReleaseDirectDraw, decltype(&CConsoleThread_ReleaseDirectDraw), Original_CConsoleThread_ReleaseDirectDraw,
          CConsoleThread_ReleaseDirectDraw);
using DisplayModeFn = decltype(&CConsoleThread_SetDisplayMode);
S3RE_HOOK(0x00405c80, CConsoleThread_SetDisplayMode, DisplayModeFn, Original_CConsoleThread_SetDisplayMode,
          CConsoleThread_SetDisplayMode);
using DrawDataDestroyFn = decltype(&DrawData_Destroy);
S3RE_HOOK(0x00405a50, DrawData_Destroy, DrawDataDestroyFn, Original_DrawData_Destroy, DrawData_Destroy);

}  // namespace s3re::game
