// Constructor and destructor of the menu thread, Menus::CDrawThread.

#include "game/framework/thread_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/framework/game_new.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "msvc6/virtual_class.h"
#include "registration.h"
#include "game/graphics/gfx_layout.h"
#include "game/sound/sound_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using Member0 = std::uint32_t (*)(std::uintptr_t);
using Member1 = std::uint32_t (*)(std::uintptr_t, std::uint32_t a);

}  // namespace

// The complete object also constructs the CScreen's virtual base. Everything
// is destroyed again when the timer can't be made.
menus::CDrawThread::CDrawThread(MessageQueue* eventQueue, framework::CDirectDraw* directDraw,
                                MenuSharedData* sharedData, std::uint32_t firstState)
    : event_queue(eventQueue),
      direct_draw(directDraw),
      shared(sharedData),
      timer(0),
      menuState(firstState),
      message_box(nullptr),
      unk134(0),
      modal_depth(0),
      exiting(0),
      unk144(g_campaignMission.get() - 1),
      unk148(0) {
    wait_inactive = 1;
}

// Then the list of objects it waits for, its screen's parts and the game
// draw thread; the virtual base only with the complete object.
// 0x493140
menus::CDrawThread::~CDrawThread() noexcept(false) = default;

S3RE_METHOD(0x00492f50, menus::CDrawThread::CDrawThread);

}  // namespace s3re::game
