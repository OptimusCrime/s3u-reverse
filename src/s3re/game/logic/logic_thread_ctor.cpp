// CLogicThread::CLogicThread (0x0053c5e0), Volker\LogicInit.cpp: () thiscall
// on the full object (unlike the destructor, ECX is the object itself, not
// its CWin32Handle part at +4); returns this. The console thread builds it
// once (new 0x678, console_thread_small.cpp) before calling Setup 0x53c970.
//
// In order:
//   - DirectX::CGameThread::CGameThread (0x5b5f60) on this;
//   - the 16 save-slot caption strings (+0x250) through the CRT's `eh vector
//     constructor iterator' 0x61ff7f (std::string() 0x523540, ~string
//     0x401b60); +0x4c = -1, +0x24c = 0;
//   - world, the draw hand-over and the queues (+0x3a0, +0x3b0, +0x3bc..+0x3d8)
//     = 0, start_state (+0x3ac) = 1;
//   - the waitable bag at +0x3dc: Win32::CObject::CObject (0x610320), its
//     list at +0x3e0 with the WCIsvSListBase constructor (0x53ea60), the
//     list's +0x10/+0x14 = 0, the vtables WCPtrSList<CWin32Waitable>
//     (0x657344), then CWin32WaitableBag (0x65733c, bag) and its list part
//     (0x65732c), the list's +4 = 0x7f;
//   - the chat input wstring (+0x3f8) empty in place (its allocator byte is
//     an uninitialized stack byte in the original; ours writes 0, never
//     read), chat_open = 0, chat_prompt_length = 0;
//   - the 20 message lines (+0x414) through the same iterator (constructor
//     0x523540, destructor 0x409a50);
//   - music_stopped = 0, music_track = -1, volume (+0x664) = 0, the lobby
//     pointers (+0x66c, +0x670) = 0, +0x674 = 0, desync_detected = 0;
//   - the vtables CLogicThread (0x65a14c) and its handle part (0x65a140);
//   - the timer: operator new(0x30) and Win32::CTimer::CTimer(0) (0x60cc70);
//     null: Win32::ThrowOutOfMemory("lpTimer", LogicInit.cpp, 31).
// When something throws, the original's EH frame (FuncInfo 0x67e020, 7
// states) destroys what was built, newest first: the timer block (operator
// delete, state 6, while CTimer::CTimer runs), the 20 message lines (`eh
// vector destructor iterator` 0x61f18a with 0x409a50, state 5: the timer's
// new and the out-of-memory throw), the chat wstring (0x409a50, state 4),
// the waitable bag (~CWin32WaitableBag 0x463020 once its list is built,
// state 3; ~CObject 0x610330 while the list constructor runs, state 2), the
// 16 caption strings (the iterator with ~string 0x401b60, state 1) and the
// base (~CGameThread 0x5b60a0 on the CWin32Handle part this + 4, state 0).
// Ours: one __finally per state, in that order (b2-part4).

#include "game/framework/thread_layout.h"
#include "game/framework/waitable_bag.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/exceptions.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game::framework {
// Types of the declarations below.
struct CTimer;
}  // namespace s3re::game::framework

namespace s3re::msvc6 {
// Types of the declarations below.
struct WString;
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Types of the declarations below.
struct IsvListBase;
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here.
void WString_Destroy(WString* self);  // msvc6/wstring.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here.
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
msvc6::String* String_ConstructEmpty(msvc6::String* self);  // logic/draw_data.cpp
void Win32_CWin32WaitableBag_Waitable_Destructor(framework::CWin32WaitableBag<framework::CWin32Waitable>* self);  // framework/win32_app_destructors.cpp
void Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

namespace {


}  // namespace

S3RE_METHOD(0x0053c5e0, CLogicThread::CLogicThread);

// (what isn't named here starts at 0: the game's heap clears its blocks)
CLogicThread::CLogicThread() {
    group_selection_changed = 0xffffffffu;  // (ProcessEvents' selection state, -1 before the first)
    last_game_end_check = 0;
    world = nullptr;
    start_state = 1;
    step = 0;
    ui_events = nullptr;
    toNet = nullptr;
    fromNet = nullptr;
    draw_slot = nullptr;
    draw_data = nullptr;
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
    timer = new framework::CTimer(0);
}

}  // namespace s3re::game
