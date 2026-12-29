// CConsoleThread::CConsoleThread (0x004043d0; Console.cpp; b3-part4).
// thiscall (instance, cmdLine, showCmd, mostDerived) ret 10h, EAX = this.
// WinMain 0x45a120 constructs the application object on its stack.
//
// - mostDerived: the vbptrs +4 = 0x655428, +0xc = 0x65541c, the virtual
//   bases CThread(+0xd8)(0, 0) 0x60df70 and CMessageQueue(+0x104)(0)
//   0x60d690;
// - DirectX::CGameAppDraw(instance, cmdLine, showCmd, 0) 0x5b58d0;
// - +0x44..+0x60 = 0; the events +0x64 and +0x78 (Win32::CEvent 0x60c510);
//   +0x8c, +0x90, +0x94, +0x9c, +0xa0, +0xa8, +0xac = 0, the bytes
//   +0xb0..+0xb3 = 0, +0xb4 = 1, +0xb8 = 0; the mutex +0xc0
//   (Win32::CMutex 0x60c9e0);
// - the vtables (the primary 0x6553fc, the CThread part's 0x6553d4 /
//   0x6553c8, the CMessageQueue part's 0x6553b8) and the vtordisps (entry
//   - 0xd4 / entry - 0x100), as the other application constructors
//   (win32_app_constructors.cpp); +0xbc = 13;
// - the game folder g_gameFolder (0x7a7c80): the original stores the
//   placeholder "fjkdsfjdskfsdkjfsd" (0x695cd0), then the first 150
//   characters of a local buffer that nothing writes: whatever text the
//   stack held there, in practice none, so the paths are relative to the
//   current directory. Ours leaves it empty.

#include "common/word_size.h"
#include "game/framework/console_thread_layout.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "registration.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"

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

S3RE_METHOD(0x004043d0, CConsoleThread::Construct);

// Purpose: constructor of the application object (CConsoleThread): the
// framework bases, its events, mutex and state, and the game folder.
void* CConsoleThread::Construct(void* instance, const char* cmdLine,
                                std::uint32_t showCmd) {
    return ::new (static_cast<void*>(this)) CConsoleThread(instance, cmdLine, showCmd);
}

CConsoleThread::CConsoleThread(void* programInstance, const char* programCommandLine, std::uint32_t show)
    : CThread(0, 0),
      CMessageQueue(nullptr),
      CGameAppDraw(programInstance, programCommandLine, show),
      game_state(0),
      console_queue(nullptr),
      object4c(nullptr),
      object50(nullptr),
      main_window(nullptr),
      direct_draw(nullptr),
      mouse(nullptr),
      object60(nullptr),
      draw_thread(nullptr),
      logic_90(nullptr),
      menu_draw_thread(nullptr),
      net_session(nullptr),
      net_thread(nullptr),
      lobby(nullptr),
      lobby_manager(nullptr),
      ready_b0(0),
      exiting_b1(0),
      network_b2(0),
      winsock_b3(0),
      steps_b4(kStateB4),
      step_key_b8(0) {
    value_bc = kValueBc;
    g_gameFolder->AssignChars("", 0);
}

}  // namespace s3re::game
