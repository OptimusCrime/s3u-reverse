// Menus::priv::CGameSetupDialog::OnTeamSetupSelected (0x00486ea0;
// Dirk\netdialogs.cpp, r20-part4): the dialog's functor for its dropdowns
// (the team setup +0x14c8 among them). thiscall (element, unused) ret 8;
// EAX unused (ours 0).
//
//   a local WCValOrderedVector<String> of capacity 10 (the inlined
//     constructor: operator new(0xa0), capacity 0 when that fails; vtables
//     WCBareVectorBase 0x655454, then WCValOrderedVector 0x655440; EH
//     states 0, 1), never used;
//   unless the dialog is locked (byte +0x3250):
//     ReadControls 0x488ac0;
//     for the team setup's element: +0x31bc = 1 when byte +0x31b7 is set
//       and +0x31b8 is 1, else 0;
//     ApplyTeamSetup 0x48a150, UpdateControls 0x488dc0;
//   the vector destroyed inline (vtable back to 0x655454, state 2 or 3;
//     with a buffer: the empty virtual 0x59f200 called non-virtually, each
//     of its `count` strings ~string 0x401b60, operator delete).
// Unwinding (funcinfo 0x678f78): state 1 ~WCValOrderedVector 0x409d50,
// states 0, 2, 3 ~WCBareVectorBase 0x423a10.

#include "game/call.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/error_hook.h"
#include "watcom/except.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/list_iterators.cpp
void __fastcall WCSkipNonTempBase_Destroy(::s3re::watcom::WCExcept* self, void*);
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_409d50(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// ui/game_setup_apply_teams.cpp
// ui/game_setup_read_controls.cpp
// ui/game_setup_update_controls.cpp

namespace {

using namespace ui::dialog;

constexpr std::uintptr_t kReadControls = 0x00488ac0;    // CGameSetupDialog::ReadControls
constexpr std::uintptr_t kApplyTeamSetup = 0x0048a150;  // CGameSetupDialog::ApplyTeamSetup
constexpr std::uintptr_t kUpdateControls = 0x00488dc0;  // CGameSetupDialog::UpdateControls

constexpr std::size_t kTeamSetup = 0x14c8;  // the team setup dropdown, vbptr at +4
constexpr std::size_t kTeamFlag = 0x31b7;
constexpr std::size_t kTeamSetupIndex = 0x31b8;
constexpr std::size_t kTeamMode = 0x31bc;
constexpr std::size_t kLocked = 0x3250;

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_OnTeamSetupSelected(CGameSetupDialog* self, void* edx, s3re::game::ui::CScreenElement* element,
                                                              std::uint32_t unused);
using TeamSetupFn = decltype(&CGameSetupDialog_OnTeamSetupSelected);

S3RE_HOOK(0x00486ea0, CGameSetupDialog_OnTeamSetupSelected, TeamSetupFn,
          Original_CGameSetupDialog_OnTeamSetupSelected, CGameSetupDialog_OnTeamSetupSelected);

// Purpose: A dropdown of the game setup dialog changed: reads the
// controls into the settings, switches the team mode for the team setup
// dropdown, applies the team setup and refreshes the controls (not while
// the dialog is locked).
std::uint32_t __fastcall CGameSetupDialog_OnTeamSetupSelected(CGameSetupDialog* self, void*, s3re::game::ui::CScreenElement* element,
                                                              std::uint32_t) {
    watcom::WCValOrderedVector<msvc6::String> unused;
    if (self->updating == 0) {
        self->ReadControls();
        if (element == self->team_setup_dropdown.Element()) {
            self->team_variant = 0;
            if (self->single_player != 0 && self->team_setup == 1) {
                self->team_variant = 1;
            }
        }
        self->ApplyTeamSetup();
        self->UpdateControls();
    }
    return 0;
}

}  // namespace s3re::game
