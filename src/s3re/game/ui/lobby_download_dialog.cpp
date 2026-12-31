// Menus::priv::CDownloadDialog::CDownloadDialog (0x0043cad0;
// Dirk\LobbyDialogs.cpp, r20-part1). thiscall (graphics, drawThread,
// sharedData, mostDerived) ret 0x10. EAX = this. Only caller
// CLogonStatusDialog::RunDownloadDialog 0x43bed0 (operator new 0x12c). The
// dialog shown while a game update is downloaded: it starts the FTP thread
// that fetches the patch files.
//
//   most derived: vbptrs +4 = 0x656eac, +0x3c = 0x656ea4, the virtual base
//     CScreenElement() 0x415610 at +0x10c;
//   CDialog(ScaleBy4(50, 40, 150, 90), background GuiImagePointer(0x20010),
//     not most derived) as CLogonStatusDialog's;
//   +0xc8 graphics, +0xc0 drawThread, +0xc4 sharedData (CMenuSharedData*),
//     +0xcc thread, +0xd0 text, +0xd4 button = 0;
//   two member functors (vtable 0x656ea0): +0xd8 {this, 0x43d1e0}, +0xf0
//     {this, 0x43d1a0}; the vtables (+0 0x656e98, +0x38 0x656e8c, the
//     element 0x656e08), the vtordisp (displacement - 0x108);
//   under the shared data's lock (GetLock 0x4672d0, CLock 0x60da00 /
//     ~CLock 0x60da20):
//     DebugLog("PATCH: Using FTP server %s") for each string of the shared
//       data's vector +0x284 and DebugLog("PATCH: Downloading Patchfile %s")
//       for each of +0x2a0 (the length re-read per element; the elements
//       through the inlined WCValOrderedVector<String>::operator[], see
//       StringAt);
//     a CFTPThread (operator new 0xd8; 0x464a10 (&servers[0], &files,
//       sharedData+0x2bc, 0, 1); servers[0] through the inlined operator[]
//       with its resize inlined too) -> +0xcc; null: Win32::
//       ThrowOutOfMemory("lpFTP", LobbyDialogs.cpp, 0x2a0); the block is
//       freed when the constructor throws (the original's unwind state 3);
//     CMessagedThread::Start(the application's thread base) 0x60f390 on it
//       (g_app's virtual base; null without an application);
//   a CTextButton (operator new 0x94; 0x41b640 (ScaleBy4(120, 79, 145, 85),
//     0x90073, 0, 0x20001, 1)) -> +0xd4, a CStaticText (operator new 0x44;
//     0x41c680 (ScaleBy4(55, 45, 145, 75), 0x90074, 0x24)) -> +0xd0 (null
//     when operator new fails; the blocks freed when a constructor throws);
//     the text's SetFormat(0x10) 0x41ca50 (also on null, as the original);
//     the button's +8 = &functor 0xd8, +0x38 = &functor 0xf0;
//   AddChild 0x416f10: the button's element (null for none), the text.
//
// Difference from the original (docs/known_differences.md): the
// label takes its allocator byte from the low byte of its rectangle's
// address (ui_static_text.cpp), a stack address here; never read.
//
// Unwinding (funcinfo 0x63482d): the operator new block being constructed
// is freed (states 3, 5, 6), the lock released (2), the CDialog part and,
// most derived, the element destroyed (1, 0), as the C++ compiler does for
// ours. Not mirrored: state 4's action (a DebugLog inside the inlined
// resize of servers[0], reached only when that resize runs out of memory).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/app_thread.h"
#include "game/globals.h"
#include "game/net/ftp_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using msvc6::String;

namespace dld {
constexpr std::uint32_t kBackground = 0x20010;
constexpr std::uint32_t kButtonTextId = 0x90073;  // raw-ok: text id
constexpr std::uint32_t kTextId = 0x90074;        // raw-ok: text id
constexpr std::uint32_t kButtonGfx = 0x20001;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kTextFormat = 0x10;
constexpr std::uint32_t kAllChars = 0xffffffffu;
}  // namespace dld

const char* CStr(const String* s) { return s->ptr != nullptr ? s->ptr : g_stringNullBuffer.get(); }

// The thread that downloads the patch files (operator new; the block is
// freed when the constructor throws). Null without memory.
menus::CFTPThread* NewDownloadThread(MenuSharedData* shared) {
    return new menus::CFTPThread(&shared->patch_servers.At(0), shared->patch_files, shared->patch_versions, 0);
}

// 0x43cc1f..0x43cf77: under the shared data's lock: the log lines and the
// FTP thread.
void StartDownloadLocked(CDownloadDialog* dialog) {
    MenuSharedData* const& shared = dialog->shared;
    for (const String& server : shared->patch_servers) {
        DebugLog(texts::kPatchUsingFtpServer, CStr(&server));
    }
    for (const String& file : shared->patch_files) {
        DebugLog(texts::kPatchDownloadingPatchfile, CStr(&file));
    }
    dialog->thread = NewDownloadThread(shared);
    dialog->thread->Start(framework::AppThread());
}

}  // namespace

// Purpose: Builds the dialog shown while a game update is downloaded from
// the lobby's FTP servers, and starts the thread that downloads it.
CDownloadDialog::CDownloadDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                 MenuSharedData* sharedData)
    : CDialog(Scaled(50, 40, 150, 90), ui::build::GuiImage(graphicsData, dld::kBackground)),
      draw_thread(drawThread),
      shared(sharedData),
      graphics(graphicsData),
      thread(nullptr),
      text(nullptr),
      button(nullptr),
      poll_functor(this, ui::On<&CDownloadDialog::OnPoll>),
      cancel_functor(this, ui::On<&CDownloadDialog::Cancel>) {
    WithSharedLock(shared, [this] { StartDownloadLocked(this); });

    button = new ui::CTextButton(Place{Scaled(120, 79, 145, 85)}, dld::kButtonTextId, 0, dld::kButtonGfx);
    text = new ui::CStaticText(Place{Scaled(55, 45, 145, 75)}, dld::kTextId, dld::kTextFlags);
    text->SetFormat(dld::kTextFormat);
    button->timer_functor = &poll_functor;
    button->click_functor = &cancel_functor;
    CScreenGroup::AddChild(button->Element());
    CScreenGroup::AddChild(text);
}

}  // namespace s3re::game

namespace s3re::game {
using namespace ui;

S3RE_METHOD(0x0043cad0, CDownloadDialog::CDownloadDialog);

}  // namespace s3re::game
