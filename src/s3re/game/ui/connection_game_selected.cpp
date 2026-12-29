// Menus::priv::CConnectionDialog::OnGameSelected (0x0047ecc0;
// Dirk\netdialogs.cpp, r20-part4): the functor of the connection dialog's
// game list. thiscall (unused, index) ret 8; EAX unused (ours 0).
//
// The shared data is +0xc0 here (the draw thread +0xc4, the graphics data
// +0xc8).
//   While the shared data is busy (byte +0x14): message 0x900b3 (the text
//     (TextAddress 0x5faaa0, variant -1) through two temporaries into a
//     string; ShowMessageBox 0x496d50 (.., 1); erase 0x407b10 and the
//     inlined release; EH states 0..4).
//   Otherwise, under the shared data's lock (GetLock 0x4672d0, CLock
//     0x60da00 / ~ 0x60da20; state 5):
//     index -1: a net state 3 (+0xc) falls back to 2;
//     else the game list's (+0x200) entry (base_index_check 0x499700;
//       0x60-byte records at its +8): its first 0x50 bytes copied to the
//       shared data +0xcc and its string +0x50 assigned to +0x11c
//       (0x401d60); net state 3;
//     PulseEvent on the handle +8 of the shared data's first member; when
//       that fails: the message string "" (through two temporaries; states
//       6..8) and Win32::ThrowWin32Error 0x610de0 ("PulseEvent (hHandle)",
//       "Win32\synchronize.ipp", 289, GetLastError(), &message; state 9),
//       which doesn't return (the string's erase and release after it,
//       state 10, as the original).
// Unwinding (funcinfo 0x677f10): 0 the message, 1 its first temporary,
// 2 the second, 3/4 the message (~string / _Tidy), 5 the lock, 6..8 the
// strings of the error, 9 the error message (when its flag is set), 10 it
// again (_Tidy).

#include "game/framework/critical_section.h"
#include "game/ui/inline_message_kit.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "system/program.h"
#include "system/threads.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "registration.h"
#include "msvc6/string.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_heap.cpp
std::uint32_t Crt_OperatorDelete(void* block);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here.
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
// framework/win32_locks.cpp
// framework/win32_throwers.cpp
void Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                           const msvc6::String* location);
// graphics/graphics_helpers.cpp
// net/menu_shared_data.cpp

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uint32_t kNoGame = 0xffffffffu;
constexpr std::uint32_t kTextBusy = 0x900b3;  // raw-ok: a text id

}  // namespace

S3RE_METHOD(0x0047ecc0, CConnectionDialog::OnGameSelected);

// Purpose: A game was clicked in the connection dialog's list of network
// games: remembers it as the game to join (or none) in the shared menu
// data and wakes the network thread; while the network side is busy only
// a message is shown.
std::uint32_t CConnectionDialog::OnGameSelected(ui::CScreenElement*, std::uint32_t index) {
    if (shared->busy != 0) {
        ui::message::ShowTextMessage(graphics, draw_thread, kTextBusy);
        return 0;
    }
    const GameLock locked(shared->GetLock());
    if (index != kNoGame) {
        shared->session = sessions.Nearest(static_cast<std::int32_t>(index));
        shared->requested_state = static_cast<std::int32_t>(MenuNetState::kSessionSelected);
    } else if (shared->requested_state == static_cast<std::int32_t>(MenuNetState::kSessionSelected)) {
        shared->requested_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
    }
    shared->net_to_event->Pulse();
    return 0;
}

}  // namespace s3re::game
