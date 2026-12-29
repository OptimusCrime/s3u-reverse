// A lobby dialog member that shows a fixed message (between
// Dirk\GameParams.cpp and Dirk\LobbyDialogs.cpp; netdialogs-r17).
//
// Lobby_sub_439f40 (0x00439f40): (sender) ret 4, thiscall: the handler of
//   the logon dialog's edit functor (+0x560, 0x438d70). The text 0x90159
//   (CGraphicsData::TextAddress 0x5faaa0 on the graphics data at +0xc4,
//   all variants) is copied into a local String through two temporaries
//   (assign 0x4021c0; the second takes the first over with assign(x, 0,
//   -1) 0x401d60, the local the second with assign(x, 0, npos); the
//   second freed by _Tidy(true) 0x402170, the first by the inlined
//   release); no text: the local stays empty. The menu thread (+0xc8)
//   shows it (Menus::CDrawThread::ShowMessageBox 0x496d50 (&text, 1)), then
//   the local is destroyed inline (_Split, erase(0, npos), release). EAX:
//   what the inlined release leaves (0, the decremented count over the
//   buffer address, or operator delete's).
//   The allocator bytes of the local and the temporaries are uninitialized
//   stack bytes in the original (0 in ours); they never leave the function
//   (ShowMessageBox gets the string by reference and does not read the
//   allocator; docs/reimplementation_notes.md, "Uninitialized stack data in
//   general").

#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/graphics_helpers.cpp
// ui/menu_thread_members.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kTextAddress = 0x005faaa0;     // CGraphicsData::TextAddress (ours)
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;  // Menus::CDrawThread::ShowMessageBox (ours)
constexpr std::uint32_t kMessageText = 0x90159;  // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::int32_t kAllVariants = -1;
constexpr std::uint32_t kAll = 0xffffffffu;             // the literal -1 the original pushes as n
constexpr std::uint32_t kShowFlag = 1;                  // ShowMessageBox's second argument
constexpr std::uint8_t kAllocator = 0;                  // uninitialized stack bytes in the original

void Tidy(String* s, bool built) { s->Tidy(built ? 1 : 0); }

void Empty(String* s) {
    s->allocator = kAllocator;
    Tidy(s, false);
}

}  // namespace

// Purpose: Probably a lobby dialog button that shows a fixed message box
// (text 0x90159) through the menu thread.
void __fastcall Lobby_ShowMessage90159(CLogonDialog* self, void*, ui::CScreenElement* /*sender*/) {
    auto* owner = self;
    const char* text =
        (owner->graphics)
                                          ->TextAddress(kMessageText, static_cast<std::uint32_t>(kAllVariants));
    String message;
    Empty(&message);
    if (text != nullptr) {
        String first;
        Empty(&first);
        first.AssignChars(text, msvc6::detail::Length(text));
        String second;
        Empty(&second);
        second.AssignSubstr(&first, 0, kAll);
        message.AssignSubstr(&second, 0, msvc6::detail::Npos());
        Tidy(&second, true);
        msvc6::detail::TidyFreeReturningEax(&first);
    }
    (owner->draw_thread)
        ->ShowMessageBox(&message,
                         kShowFlag);
    msvc6::detail::Erase(&message, 0, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(&message);
}

using FunctorFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x00439f40, Lobby_ShowMessage90159, decltype(&Lobby_ShowMessage90159), Original_Lobby_ShowMessage90159, Lobby_ShowMessage90159);

}  // namespace s3re::game
