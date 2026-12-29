// WCValListBase<T, WCIsvSListBase<WCNIsvSLink<T>>, WCNIsvSLink<T>>::
// WCListDelete (vtable slot 1; Open Watcom's name): frees one link of a
// value list. thiscall (link) ret 4. A non-null link: the link's destructor
// (folded by the linker into DebugLog's bare `ret` 0x428720: T's destructor
// is empty), then the list's deallocator (+0x14; fastcall, ECX = the link,
// EDX = the link's size) or operator delete. EAX is not used by the callers
// (clearAndDestroy / the list's remove paths); it is left as the callee or
// the caller left it.
//   0x00429000 <MsgConsole>                    link 0x18
//   0x005dfe40 <LobbyClient::CStatusMessage>   link 0x10
//
// The original calls 0x428720 with the caller's saved EDI where DebugLog's
// format argument would be; DebugLog ignores what it can't format (our
// passthrough only formats pointers into S3.EXE's data), so the argument
// is not part of the behaviour. The emulator spec records these calls
// without arguments (Spec.debug_log_bare).

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/ui_message.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/value_slist.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

using ListDeleteFn = std::uint32_t(__fastcall*)(IsvSList* self, void* edx, SLink* link);

// Purpose: Frees a link of the console message queue (MsgConsole list).
std::uint32_t __fastcall ValListDelete_429000(IsvSList* self, void*, SLink* link) {
    using List = WCValListBase<game::ui::Message>;
    return static_cast<List*>(self)->List::DestroyLink(link);
}

// Purpose: Frees a link of the lobby client's status message queue.
std::uint32_t __fastcall ValListDelete_5dfe40(IsvSList* self, void*, SLink* link) {
    using List = WCValListBase<game::lobby::StatusMessage>;
    return static_cast<List*>(self)->List::DestroyLink(link);
}

S3RE_HOOK(0x00429000, ValListDelete_429000, decltype(&ValListDelete_429000), Original_ValListDelete_429000, ValListDelete_429000);
S3RE_HOOK(0x005dfe40, ValListDelete_5dfe40, decltype(&ValListDelete_5dfe40), Original_ValListDelete_5dfe40, ValListDelete_5dfe40);

}  // namespace s3re::watcom
