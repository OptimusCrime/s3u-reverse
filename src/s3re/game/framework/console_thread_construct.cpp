#include "game/framework/console_thread_layout.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "game/call.h"
#include "game/strings.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/main_window_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/net_session_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/net/menu_shared_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kStateB4 = 1;
constexpr std::uint32_t kValueBc = 13;

}  // namespace

S3RE_METHOD(0x004043d0, CConsoleThread::CConsoleThread);

// The application: its events, mutex and state. The game folder is empty until OnStart has found it.
CConsoleThread::CConsoleThread(void* programInstance, const char* programCommandLine, std::uint32_t show)
    : CThread(0, 0),
      CMessageQueue(nullptr),
      CGameAppDraw(programInstance, programCommandLine, show),
      game_state(0),
      draw_thread(nullptr),
      logic_thread(nullptr),
      menu_draw_thread(nullptr),
      net_thread(nullptr),
      game_running(0),
      exiting(0),
      network_works(0),
      startup_steps(kStateB4),
      game_number(0) {
    menu_start_state = kValueBc;
    g_gameFolder->clear();
}

}  // namespace s3re::game
