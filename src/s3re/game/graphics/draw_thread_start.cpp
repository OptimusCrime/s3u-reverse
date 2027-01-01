#include "game/framework/directx_input_layout.h"
#include "game/graphics/draw_thread_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "game/framework/framework_layout.h"
#include "game/framework/app_thread.h"
#include "game/framework/exceptions.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <memory>

namespace s3re::game {

namespace {

constexpr std::uint32_t kMessageThreadStarted = 0x800;  // to the application's message thread
constexpr std::uint32_t kDDErrNoExclusiveMode = 0x887600e1u;

using gfx::CDrawThread;

// The try block (0x42c3ba..0x42c3fa).
void StartDrawing(CDrawThread* self) {
    if (self->no_drawer != 0) {
        self->framework::CGameThread::OnStart();
    } else {
        self->framework::CGameDrawThread::OnStart();
    }
    framework::AppMessagedThread()->Post(kMessageThreadStarted, self->start_wparam, 0);
    self->SignalFrameDone();
    DebugLog(texts::kDrawInitDone);
    self->initialized = 1;
}

// DebugLog("DRAW: Error during Init %s", e->Describe()).
void LogDescription(framework::CException* caught) { DebugLog(texts::kDrawInitErrorText, caught->Describe().c_str()); }

}  // namespace

// 0x42c390
void gfx::CDrawThread::OnStart() {
    try {
        StartDrawing(this);
    } catch (framework::CAppNotActiveException* exception) {
        LogDescription(exception);
        const std::unique_ptr<framework::CAppNotActiveException> owned(exception);
    } catch (framework::CDirectDrawException* exception) {
        LogDescription(exception);
        if (exception->GetCode() != kDDErrNoExclusiveMode) {
            throw;
        }
        DebugLog(texts::kDrawNoExclusiveMode);
        const std::unique_ptr<framework::CDirectDrawException> owned(exception);
    } catch (framework::CException* exception) {
        LogDescription(exception);
        throw;
    } catch (...) {
        DebugLog(texts::kDrawInitError);
        throw;
    }
}

}  // namespace s3re::game
