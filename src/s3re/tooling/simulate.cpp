// The simulation alone (S3RE_SIMULATE=1, tools/simulate.py): step 2 of
// docs/portable_plan.md. Our program runs the logic thread's own start and
// step in the calling thread and writes the determinism trace, which must
// equal the original game's.
//
// What takes the place of the application (CConsoleThread::EnterGame):
//   - the application object is built (g_app, the message queue the other
//     threads post to) but not executed: no window, no DirectDraw;
//   - the settings and the game folder as CConsoleThread::OnStart reads them;
//   - the graphics data is opened (the simulation asks it for the length of
//     animations and for texts), with a 16-bit pixel format nobody draws in;
//     the sound data stays closed (volume 0);
//   - the game is chosen as the menus do: a savegame, or a new game on the
//     map given with `-map`;
//   - the queues, events and the echo thread's object as in EnterGame. No
//     thread is started: after each logic step the echo thread's step runs
//     when there is something in its queue, and the draw data is taken and
//     asked for again, as the draw thread does.
// CLogicThread::OnStart and Step are the game's, unchanged and complete,
// the check for the CD included.

#include "tooling/simulate.h"

#include "game/framework/console_thread_layout.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/graphics/direct_draw.h"
#include "game/graphics/draw_data_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/net_bounce_thread_layout.h"
#include "game/sound/sound_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/menu_thread_update.h"
#include "game/ui/menus_layout.h"
#include "log.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/c_library.h"
#include "system/environment.h"
#include "system/files.h"
#include "system/threads.h"
#include "tooling/shutdown.h"

#include <windows.h>

#include <cstdint>
#include <new>
#include <string>
#include <utility>

namespace s3re::game {
void __fastcall Hooked_CLogicThread_Step(CLogicThread* self, void* edx);  // game/logic/logic_thread.cpp (with the trace)
void __fastcall CNetThreadBase_SetConnections(net::NetThreadBase* self, void*, net::NetSession* session, MessageQueue* toNetQueue,
                                              MessageQueue* fromNetQueue, std::uint32_t gameCounter);  // net/net_thread_base.cpp
menus::CDrawThread* __fastcall MenusDrawThread_Construct(menus::CDrawThread* self, void*, MessageQueue* eventQueue,
                                                         framework::CDirectDraw* a2, MenuSharedData* a3,
                                                         std::uint32_t startInSetup, std::uint32_t menuState,
                                                         std::uint32_t mostDerived);  // ui/menu_draw_thread_lifetime.cpp
std::uint32_t __stdcall Render_SetScreenLayout(std::uint32_t mode);  // graphics/screen_layout.cpp
void __fastcall DrawData_Destroy(DrawDataView* self, void*);  // framework/console_thread_members.cpp
void* __fastcall Win32_CSemaphore_Create(framework::CWin32Waitable* self, void*, SecurityAttributes* security,
                                         std::uint32_t initial, std::uint32_t maximum,
                                         const char* name);  // framework/win32_synchronize.cpp
}  // namespace s3re::game

namespace s3re::game::config_registry {
void __fastcall GameConfig_ReadSettings(GameConfig* self, void*);  // framework/console_config_read_settings.cpp
}  // namespace s3re::game::config_registry

namespace s3re::tooling {

bool SimulationOnly() {
    static const bool value = HasLauncherOption("S3RE_SIMULATE");
    return value;
}

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS

namespace {

using namespace s3re::game;

constexpr std::uint32_t kConsoleQueueDwords = 0x2000;
constexpr std::uint32_t kNetQueueDwords = 0x1000;
constexpr std::size_t kBounceMessageBytes = 0x4000;
constexpr std::uint32_t kRgb = 0x40;  // DDPF_RGB
constexpr std::uint32_t kStartupMap = 0x14;  // the menu thread's state with a `-map` startup map
constexpr int kExitNoGame = 4;

// The objects live until the program ends.
template <typename T, typename... Args>
T* NewInGameHeap(std::size_t bytes, Args&&... args) {
    return ::new (msvc6::GameOperatorNew(static_cast<std::uint32_t>(bytes))) T(std::forward<Args>(args)...);
}

msvc6::String* GameString(msvc6::String* s, const std::string& text) {
    msvc6::String_Tidy(s, nullptr, 0);
    msvc6::String_AssignChars(s, nullptr, text.c_str(), static_cast<std::uint32_t>(text.size()));
    return s;
}

std::string ProgramSetting(const char* name) {
    char value[MAX_PATH * 2] = {};
    const DWORD length = LauncherOption(name, value, sizeof(value));
    return length > 0 && length < sizeof(value) ? std::string(value, length) : std::string();
}

// As CConsoleThread::OnStart: the settings, the game folder (here the
// current one, which the launcher sets to the game's).
void ReadSettings() {
    config_registry::GameConfig_ReadSettings(&g_config.get(), nullptr);
    g_config->bytes58[6] = 0;  // no CD music
    char folder[MAX_PATH] = {};
    WorkingFolder(sizeof(folder), folder);
    GameString(&g_gameFolder.get(), std::string(folder) + "\\");
}

// What the drawer sets: the layout of the chosen resolution, and the colours'
// places in a pixel (CLandscapeSurface::Create; the minimap is made of them).
void SetScreen() {
    Render_SetScreenLayout(g_config->screen_layout);
    PixelFormat& format = g_pixelFormat.get();
    format.shift[0] = 0;
    format.shift[1] = 5;
    format.shift[2] = 11;
    format.scale[0] = 31;
    format.scale[1] = 63;
    format.scale[2] = 31;
}

void OpenGraphicsData() {
    ddraw::PixelFormat format{};
    format.size = sizeof(format);
    format.flags = kRgb;
    format.bit_count = 16;
    format.red_mask = 0xf800;
    format.green_mask = 0x07e0;
    format.blue_mask = 0x001f;
    auto* const graphics = NewInGameHeap<gfx::CGraphicsData>(sizeof(gfx::CGraphicsData));
    graphics->Open(&format, &g_gameFolder.get(), g_config.get().GetDetachFlags(), g_gfxGroupSet.get());
    g_gfxData = graphics;
    graphics->SetLanguage(0);
    g_soundData = NewInGameHeap<sound::CSoundData>(sizeof(sound::CSoundData));
}

framework::CEvent* NewEvent(std::uint32_t signalled) {
    auto* const event = static_cast<framework::CEvent*>(msvc6::GameOperatorNew(sizeof(framework::CEvent)))->Construct();
    event->Create(0, 0, signalled, 0);
    return event;
}

// The savegame of --load-save, or a new game on the map of the command line
// (`-map`, or the random map of --random-map), as the menus set it up.
bool ChooseGame(const char* commandLine) {
    const std::string save = ProgramSetting("S3RE_LOAD_SAVE");
    if (!save.empty()) {
        msvc6::String name{};
        const std::uint32_t failed = g_gameSettings->LoadSaveGame(GameString(&name, save), 0);
        S3RE_LOG("simulate: savegame %s: %s", save.c_str(), failed == 0 ? "loaded" : "can't be loaded");
        return failed == 0;
    }
    msvc6::String line{};
    g_config->ParseCommandLine(GameString(&line, commandLine));
    auto* const menu =
        static_cast<menus::CDrawThread*>(msvc6::GameOperatorNew(sizeof(menus::CDrawThread)));
    auto* const events = NewInGameHeap<MessageQueue>(sizeof(MessageQueue), kConsoleQueueDwords);
    MenusDrawThread_Construct(menu, nullptr, events, nullptr, nullptr, 0, kStartupMap, 1);
    const bool started = StartGameFromStartMap(menu);
    S3RE_LOG("simulate: new game (%s): %s", commandLine, started ? "set up" : "refused (the game's CD?)");
    return started;
}

}  // namespace

int RunSimulation(void* instance, char* commandLine) {
    ConsoleThreadFields application(instance, commandLine, 0);
    ReadSettings();
    SetScreen();
    OpenGraphicsData();

    if (!ChooseGame(commandLine)) {
        return kExitNoGame;
    }

    auto* const uiEvents = NewInGameHeap<MessageQueue>(sizeof(MessageQueue), kConsoleQueueDwords);
    auto* const toNet = NewInGameHeap<MessageQueue>(sizeof(MessageQueue), kNetQueueDwords);
    auto* const fromNet = NewInGameHeap<MessageQueue>(sizeof(MessageQueue), kNetQueueDwords);
    auto* const lock = ::new (msvc6::GameOperatorNew(sizeof(framework::CSemaphore))) framework::CSemaphore;
    Win32_CSemaphore_Create(lock, nullptr, nullptr, 1, 1, nullptr);
    g_graphicsDataLock = lock;
    DrawDataView* drawData = nullptr;

    auto* const echo = NewInGameHeap<net::BounceThread>(sizeof(net::BounceThread) + kBounceMessageBytes);
    CNetThreadBase_SetConnections(echo, nullptr, nullptr, toNet, fromNet, 1);

    auto* const drawRequest = NewEvent(1);
    auto* const logic = NewInGameHeap<CLogicThread>(sizeof(CLogicThread));
    logic->Setup(uiEvents, toNet, fromNet, g_gameSettings->LocalPlayerId() & 0xff, &drawData, NewEvent(0), drawRequest,
                 1, nullptr, nullptr);
    // This thread is the logic thread (OnStart sets its priority).
    logic->Set(ThisThread(), 0);
    logic->OnStart();
    std::uint32_t drawnTick = g_gameTick;
    while (!ShutdownRequested()) {
        Hooked_CLogicThread_Step(logic, nullptr);
        if (toNet->count != 0) {
            echo->BounceThread::Step();
        }
        // The drawing side: the draw data is taken and the next asked for.
        if (drawData != nullptr) {
            DrawData_Destroy(drawData, nullptr);
            msvc6::GameOperatorDelete(drawData);
            drawData = nullptr;
        }
        // (once per tick: a request makes the next step one without a tick)
        if (g_gameTick != drawnTick) {
            drawnTick = g_gameTick;
            drawRequest->Set();
        }
    }
    S3RE_LOG("simulate: done");
    EndProgram(0);  // (nothing is taken apart: the check is over)
}

#else

int RunSimulation(void*, char*) { return 0; }

#endif

}  // namespace s3re::tooling
