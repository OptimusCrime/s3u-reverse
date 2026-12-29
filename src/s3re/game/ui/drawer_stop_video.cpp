// The end of a menu video (Dirk\netdialogs.cpp; netdialogs-r17).
//
// Menus::priv::CDrawer::StopVideo (0x00498d60): () thiscall. A local
//   String alias = "test" (built through two temporaries: assign 0x4021c0,
//   assign(x, 0, -1) 0x401d60, then the local takes the second over with
//   assign(x, 0, npos); the temporaries freed second first, _Tidy(true)
//   0x402170). DebugLog "STOPAVI"; wsprintfA(command, "close %s wait",
//   alias) into a 0x100-byte local; mciSendStringA(command, a 0x80-byte
//   local for the answer, 0x80, the window +0xc); DebugLog "STOPAVI end
//   1"; SendMessageTimeoutA(window, 0x804, 1, 0, SMTO_BLOCK |
//   SMTO_ABORTIFHUNG, 10000, null): 0 -> throw new
//   CAppNotActiveException(string(""), 1) (framework::ThrowAppNotActive,
//   the same calls); otherwise virtual slot 11 (+0x2c) (1) (the drawer
//   restores its surfaces), DebugLog "STOPAVI end 2", SetCursor(0)
//   0x4986b0, DebugLog "STOPAVI end 3"; the alias destroyed (erase(0,
//   npos) 0x407b10, _Tidy(true)). On the throw the original's unwinding
//   frees the alias; ours does it in a destructor (our frame's unwinding
//   runs it as well). The allocator bytes of the alias and its temporaries
//   are uninitialized stack bytes in the original (0 in ours); they never
//   leave the function (docs/reimplementation_notes.md, "Uninitialized
//   stack data in general").

#include "game/call.h"
#include "game/ui/menus_layout.h"
#include "game/framework/app_not_active.h"
#include "game/globals.h"
#include "game/debug_log.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "system/media.h"
#include "system/text_format.h"
#include "system/windowing.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/menu_drawer_cursor.cpp
std::uint32_t __fastcall MenuDrawer_SetCursor(game::menus::CDrawer* self, void*, std::int32_t cursor);

namespace {

using msvc6::String;

constexpr std::uintptr_t kSetCursor = 0x004986b0;     // Menus::priv::CDrawer::SetCursor
constexpr std::uint32_t kAll = 0xffffffffu;           // the literal -1 the original pushes as n
constexpr std::uint8_t kAllocator = 0;                // uninitialized stack bytes in the original
constexpr std::uint32_t kCommandBytes = 0x100;        // the original's command buffer (esp+0x158..)
constexpr std::uint32_t kAnswerBytes = 0x80;
constexpr std::uint32_t kMessageVideoEnded = 0x804;   // to the window thread
constexpr std::uint32_t kBlock = 1;        // SMTO_BLOCK
constexpr std::uint32_t kAbortIfHung = 2;  // SMTO_ABORTIFHUNG
constexpr std::uint32_t kSendFlags = kBlock | kAbortIfHung;
constexpr std::uint32_t kSendTimeout = 10000;         // milliseconds
constexpr std::uint32_t kSlotRestore = 11;            // +0x2c CreateSurfaces: (1) re-creates the drawer's surfaces
constexpr std::int32_t kDefaultCursor = 0;

void Tidy(String* s, bool built) { s->Tidy(built ? 1 : 0); }

void Empty(String* s) {
    s->allocator = kAllocator;
    Tidy(s, false);
}

// The alias: destroyed (erase, _Tidy(true)) when the function ends or a
// throw unwinds it, like the original's local.
struct AliasString {
    String text;
    AliasString() { Empty(&text); }
    ~AliasString() {
        text.Erase(0, msvc6::detail::Npos());
        Tidy(&text, true);
    }
    AliasString(const AliasString&) = delete;
    AliasString& operator=(const AliasString&) = delete;
};

}  // namespace

// Purpose: Ends a video shown in the menus (intro, mission videos): closes
// the MCI device, waits for the window thread, restores the drawer's
// surfaces and the mouse cursor.
void __fastcall MenuDrawer_StopVideo(menus::CDrawer* self, void*) {
    AliasString alias;
    {
        String first;
        Empty(&first);
        const char* name = texts::kVideoAlias.c_str();
        first.AssignChars(name, msvc6::detail::Length(name));
        String second;
        Empty(&second);
        second.AssignSubstr(&first, 0, kAll);
        alias.text.AssignSubstr(&second, 0, msvc6::detail::Npos());
        Tidy(&second, true);
        Tidy(&first, true);
    }
    GameDebugLog(texts::kStopAvi);
    char command[kCommandBytes];
    char answer[kAnswerBytes];
    FormatShortText(command, texts::kMciCloseWait.c_str(), msvc6::detail::CStr(&alias.text));
    SendPlayerText(command, answer, kAnswerBytes, self->window);
    GameDebugLog(texts::kStopAviEnd1);
    if (SendToWindowWithin(self->window, kMessageVideoEnded, 1, 0, kSendFlags, kSendTimeout, nullptr) ==
        0) {
        framework::ThrowAppNotActive();
    }
    self->CreateSurfaces(1);
    GameDebugLog(texts::kStopAviEnd2);
    self->SetCursor(kDefaultCursor);
    GameDebugLog(texts::kStopAviEnd3);
}

using StopVideoFn = decltype(&MenuDrawer_StopVideo);
S3RE_HOOK(0x00498d60, MenuDrawer_StopVideo, StopVideoFn, Original_MenuDrawer_StopVideo, MenuDrawer_StopVideo);

}  // namespace s3re::game
