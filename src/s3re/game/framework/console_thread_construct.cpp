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
      logic_90(nullptr),
      menu_draw_thread(nullptr),
      net_thread(nullptr),
      ready_b0(0),
      exiting_b1(0),
      winsock_b3(0),
      steps_b4(kStateB4),
      step_key_b8(0) {
    value_bc = kValueBc;
    g_gameFolder->clear();
}

}  // namespace s3re::game
