// CDrawThread::OnStart (0x0042c390; Dirk\dialog.cpp's unit, wip/dialog-r12):
// the draw thread's Win32::CThread slot 4 (CThread::Execute calls it once
// before the step loop; its EAX is ignored). Layout of the thread as in
// draw_thread_steps.cpp.
//
// Inside try { }:
//   the base OnStart: DirectX::CGameThread::OnStart 0x5b6160 when +0x68 (no
//   drawer: the menus' thread) is set, else CGameDrawThread::OnStart
//   0x5b65d0; message 0x800 with +0x6c to the application's message thread
//   (g_app + 0xc, CMessagedThread::PostThreadMessage 0x60f480(0x800, +0x6c,
//   0)); SignalFrameDone 0x42c810; DebugLog "CDrawThread::Initialisierung
//   abgeschlossen"; +0x69 (initialized) = 1.
// The catches (FuncInfo 0x66e618), in order:
//   1. DirectX::CAppNotActiveException* e: DebugLog("DRAW: Error during
//      Init %s", e->Describe() (slot 1, into a local string; its text or
//      "")), the string's destructor (inlined ~string), delete e (slot 0
//      with 1, if not null). OnStart ends (the rest of the try is skipped).
//   2. DirectX::CDirectDrawException* e: the same DebugLog; then when its
//      code (+0x18, the folded getter 0x613900) is DDERR_NOEXCLUSIVEMODE:
//      DebugLog "DRAW: DDERR_NOEXCLUSIVEMODE", delete e, end; otherwise
//      rethrown.
//   3. Win32::CException* e: the same DebugLog, rethrown.
//   4. catch (...): DebugLog "DRAW: Error during Init", rethrown.

#include "game/framework/directx_input_layout.h"
#include "game/graphics/draw_thread_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/string.h"
#include "system/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/framework/app_thread.h"
#include "game/framework/exceptions.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here.
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.
void DirectX_CGameThread_OnStart(framework::CGameThread* self);  // framework/directx_com_start.cpp
void DirectX_CGameDrawThread_OnStart(framework::CGameDrawThread* self);  // framework/directx_draw_thread.cpp

namespace {

constexpr std::uint32_t kMessageThreadStarted = 0x800;   // to the application's message thread
constexpr std::uint32_t kDDErrNoExclusiveMode = 0x887600e1u;


using gfx::CDrawThread;

// The try block (0x42c3ba..0x42c3fa).
void StartDrawing(CDrawThread* self) {
    if (self->no_drawer != 0) {
        DirectX_CGameThread_OnStart(self);
    } else {
        DirectX_CGameDrawThread_OnStart(self);
    }
    framework::AppMessagedThread()->Post(kMessageThreadStarted, self->start_wparam, 0);
    self->SignalFrameDone();
    DebugLog(texts::kDrawInitDone);
    self->initialized = 1;
}

// DebugLog("DRAW: Error during Init %s", e->Describe()), the local string
// destroyed.
void LogDescription(framework::CException* caught) {
    msvc6::String text{};
    const msvc6::String* described = caught->Describe(&text);
    DebugLog(texts::kDrawInitErrorText, msvc6::detail::CStr(described));
    text.Destroy();
}

}  // namespace

void gfx::CDrawThread::OnStart() {
    try {
        StartDrawing(this);
    } catch (framework::CAppNotActiveException* exception) {
        LogDescription(exception);
        delete exception;
    } catch (framework::CDirectDrawException* exception) {
        LogDescription(exception);
        if (exception->GetCode() != kDDErrNoExclusiveMode) {
            throw;
        }
        DebugLog(texts::kDrawNoExclusiveMode);
        delete exception;
    } catch (framework::CException* exception) {
        LogDescription(exception);
        throw;
    } catch (...) {
        DebugLog(texts::kDrawInitError);
        throw;
    }
}

}  // namespace s3re::game
