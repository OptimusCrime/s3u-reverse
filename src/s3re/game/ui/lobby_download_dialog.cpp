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
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

namespace dld {
constexpr std::uint32_t kBackground = 0x20010;
constexpr std::uint32_t kButtonTextId = 0x90073;  // raw-ok: text id
constexpr std::uint32_t kTextId = 0x90074;        // raw-ok: text id
constexpr std::uint32_t kButtonGfx = 0x20001;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kTextFormat = 0x10;
}  // namespace dld

// The thread that downloads the patch files.
menus::CFTPThread* NewDownloadThread(MenuSharedData* shared) {
    return new menus::CFTPThread(&shared->patch_servers.At(0), shared->patch_files, shared->patch_versions, 0);
}

// 0x43cc1f..0x43cf77: under the shared data's lock: the log lines and the
// FTP thread.
void StartDownloadLocked(CDownloadDialog* dialog) {
    MenuSharedData* const& shared = dialog->shared;
    for (const std::string& server : shared->patch_servers) {
        DebugLog(texts::kPatchUsingFtpServer, server.c_str());
    }
    for (const std::string& file : shared->patch_files) {
        DebugLog(texts::kPatchDownloadingPatchfile, file.c_str());
    }
    dialog->thread = NewDownloadThread(shared);
    dialog->thread->Start(framework::AppThread());
}

}  // namespace

// Builds the dialog shown while a game update is downloaded from the lobby's FTP servers, and starts the thread that
// downloads it.
CDownloadDialog::CDownloadDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                 MenuSharedData* sharedData)
    : CDialog(Scaled(50, 40, 150, 90), ui::build::GuiImage(graphicsData, dld::kBackground)),
      draw_thread(drawThread),
      shared(sharedData),
      graphics(graphicsData),
      thread(nullptr),
      poll_functor(this, ui::On<&CDownloadDialog::OnPoll>),
      cancel_functor(this, ui::On<&CDownloadDialog::Cancel>) {
    WithSharedLock(shared, [this] { StartDownloadLocked(this); });

    button = std::make_unique<ui::CTextButton>(Place{Scaled(120, 79, 145, 85)}, dld::kButtonTextId, 0, dld::kButtonGfx);
    text = std::make_unique<ui::CStaticText>(Place{Scaled(55, 45, 145, 75)}, dld::kTextId, dld::kTextFlags);
    text->SetFormat(dld::kTextFormat);
    button->timer_functor = &poll_functor;
    button->click_functor = &cancel_functor;
    CScreenGroup::AddChild(button->Element());
    CScreenGroup::AddChild(text.get());
}

}  // namespace s3re::game

namespace s3re::game {
using namespace ui;

S3RE_METHOD(0x0043cad0, CDownloadDialog::CDownloadDialog);

}  // namespace s3re::game
