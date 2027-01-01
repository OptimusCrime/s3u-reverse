// The logic thread's constructor. The console thread builds it once, before CLogicThread::Setup.

#include "game/framework/thread_layout.h"
#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "game/graphics/draw_data_slot.h"
#include "game/ai/ai_layout.h"
#include "game/world.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <memory>

namespace s3re::game::framework {
struct CTimer;
}  // namespace s3re::game::framework

namespace s3re::game {

namespace {}  // namespace

S3RE_METHOD(0x0053c5e0, CLogicThread::CLogicThread);

// (what isn't named here starts at 0: the game's heap clears its blocks)
CLogicThread::CLogicThread() : timer(0) {
    group_selection_changed = 0xffffffffu;  // (ProcessEvents' selection state, -1 before the first)
    last_game_end_check = 0;
    start_state = 1;
    step = 0;
    ui_events = nullptr;
    toNet = nullptr;
    fromNet = nullptr;
    draw_slot = nullptr;
    draw_event = nullptr;
    draw_request_event = nullptr;
    chat_open = 0;
    chat_prompt_length = 0;
    music_stopped = 0;
    music_track = -1;
    volume = 0;
    lobby = nullptr;
    lobby_client = nullptr;
    game_status_sent = 0;
    desync_detected = 0;
}

}  // namespace s3re::game
