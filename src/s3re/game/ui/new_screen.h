#pragma once

// Making the menus' dialogs on the heap: the game's operator new and the
// dialog's constructor, as `new CMainMenu(...)` does in the original.

#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstdint>
#include <excpt.h>

namespace s3re::game {

// The sizes the original passes to operator new (a dialog with its virtual
// base).
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CMainMenu>) == 0x98c);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CNationSelectDialog>) == 0xc00);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CGameSetupDialog>) == 0x3304);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CGameLaunchDialog>) == 0xd1c);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CConnectionDialog>) == 0x244);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CLobbyDialog>) == 0x60dc);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CLogonDialog>) == 0x5b4);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CLoadGameDialog>) == 0x934);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CCreditsDialog>) == 0x1c8);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CCampaignDialog>) == 0xb0c);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CCampaignEndDialog>) == 0x178);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CBriefingDialog>) == 0xac4);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CGameStatsDialog>) == 0x75c);
static_assert(sizeof(void*) != 4 || sizeof(ui::WithElement<CMessageBox>) == 0x114);

// Runs a dialog's constructor on a block from operator new; the block is
// freed when the constructor throws (the original's unwind action).
template <typename Dialog, typename... Args>
Dialog* ConstructScreen(void* block, Args... args) {
    Dialog* dialog = nullptr;
    S3RE_TRY {
        // (the last argument: also construct the virtual base)
        dialog = static_cast<Dialog*>(block)->Construct(args..., 1u);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return dialog;
}

// new Dialog(args...); null when operator new fails.
template <typename Dialog, typename... Args>
Dialog* NewScreen(Args... args) {
    void* const block = msvc6::GameOperatorNew(sizeof(ui::WithElement<Dialog>));
    return block == nullptr ? nullptr : ConstructScreen<Dialog>(block, args...);
}

}  // namespace s3re::game
