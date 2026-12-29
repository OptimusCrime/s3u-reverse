// CListViewFunctor<Dialog>::Invoke (0x00499120; Dirk\netdialogs.cpp,
// wip/netdialogs-r16): slot 0 of CListViewFunctor<CGameLaunchDialog>
// (vtable 0x6581b8) and <CGameSetupDialog> (0x6580f0), the callback of a
// list view's cell. thiscall (list view, line, column) ret 0xc (ui/functors.h). The functor holds the
// dialog (+4) and a pointer to one of its members: the function (+8), the
// `this` adjustment (+0xc) and the offset of the virtual base's entry in
// the dialog's vbtable (+0x10; the vbptr at dialog + 4). The member is
// called on dialog + 4 + vbtable[entry] + adjustment with (a, b, c); EAX
// = its.

#include "game/raw.h"
#include "game/ui/functors.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// The two instances share this code; one stands for both.
using ListViewFunctor = ui::CListViewFunctor<CGameSetupDialog>;

// Purpose: Calls the dialog member a list view cell was bound to (the game
// setup and game launch dialogs' player lists).
std::uint32_t __fastcall CListViewFunctor_Invoke(ui::CListViewFunctor<CGameSetupDialog>* self, void*,
                                                 ui::CScreenElement* sender, std::int32_t line, std::int32_t column) {
    return self->CListViewFunctor::Invoke(sender, line, column);
}

using InvokeFn = decltype(&CListViewFunctor_Invoke);
S3RE_HOOK(0x00499120, CListViewFunctor_Invoke, InvokeFn, Original_CListViewFunctor_Invoke, CListViewFunctor_Invoke);

}  // namespace s3re::game
