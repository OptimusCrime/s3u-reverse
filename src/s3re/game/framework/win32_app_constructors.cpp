// Constructors of the application and messaged-thread classes (thread_layout.h).

#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/threads.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/replacements.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::int32_t kLineSecondApplication = 245;

using framework::CApplication;
using framework::CDirectXApplication;
using framework::CGameApp;
using framework::CGameAppDraw;
using framework::CMessagedThread;
using framework::CMessageQueue;
using framework::CThread;
using framework::CWindowedApp;

}  // namespace

// --- The constructors

namespace framework {

// Constructor of a thread with a message queue.
CMessagedThread::CMessagedThread(std::uint32_t a, std::uint32_t b) : CThread(a, b), CMessageQueue(nullptr) {}

// Constructor of the (one) application object: a second one is an error. Remembers it in the application pointer and
// makes the current thread its thread.
CApplication::CApplication(void* programInstance) : CThread(0, 0), instance(programInstance) {
    if (g_app.get() != nullptr) {
        Win32_ThrowAssertmentFailed(texts::kOnlyOneApplication.c_str(), texts::kClassesFile.c_str(),
                                    kLineSecondApplication);
        return;  // (not reached: the assertion throws)
    }
    g_app = this;
    Set(ThisThread(), 0);
    threadId = ThisThreadNumber();
}

CWindowedApp::CWindowedApp(void* programInstance, const char* programCommandLine, std::uint32_t show)
    : CThread(0, 0),
      CMessageQueue(nullptr),
      CApplication(programInstance),
      CMessagedThread(0, 0),
      commandLine(programCommandLine),
      showCommand(show) {}

CDirectXApplication::CDirectXApplication(void* programInstance, const char* programCommandLine, std::uint32_t show)
    : CThread(0, 0), CMessageQueue(nullptr), CWindowedApp(programInstance, programCommandLine, show), active(0) {}

CGameApp::CGameApp(void* programInstance, const char* programCommandLine, std::uint32_t show)
    : CThread(0, 0), CMessageQueue(nullptr), CDirectXApplication(programInstance, programCommandLine, show) {}

CGameAppDraw::CGameAppDraw(void* programInstance, const char* programCommandLine, std::uint32_t show)
    : CGameApp(programInstance, programCommandLine, show), mainWindow(nullptr) {}

// A complete CGameAppDraw, whose class is abstract (nobody in the game asks for one).
struct CGameAppDrawAlone final : CGameAppDraw {
    CGameAppDrawAlone(void* programInstance, const char* programCommandLine, std::uint32_t show)
        : CThread(0, 0), CMessageQueue(nullptr), CGameAppDraw(programInstance, programCommandLine, show) {}
    CWindow* CreateMainWindow() override { return nullptr; }       // (pure in CGameAppDraw)
    CGameDrawThread* GetDrawThread() override { return nullptr; }  // (pure in CGameAppDraw)
};
static_assert(sizeof(CGameAppDrawAlone) == sizeof(CGameAppDraw));

}  // namespace framework

S3RE_METHOD(0x0060f290, framework::CMessagedThread::CMessagedThread);
S3RE_METHOD(0x0060ec50, framework::CApplication::CApplication);

}  // namespace s3re::game
