#pragma once

// The inlined message strings of the menu dialogs' handlers
// (Dirk\LobbyDialogs.cpp, Dirk\netdialogs.cpp): `message = string(
// string(text), 0, -1)` as MSVC 6 inlines it, with the unwinding states of
// the original's EH maps, and the inlined release of a string's buffer.
// Used by CLobbyDialog::OnMoveSelectionButton 0x445f90 and
// CGameLaunchDialog::OnRaceButton 0x48ddf0 (and OnRoomListCell's twin
// with the empty text).

#include "game/call.h"
#include "game/tables.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menus_layout.h"
#include "msvc6/string.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {
// Our replacements called here.
// graphics/graphics_helpers.cpp
// ui/menu_thread_members.cpp
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_heap.cpp
std::uint32_t Crt_OperatorDelete(void* block);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game::ui::message {

using msvc6::String;

constexpr std::uint32_t kAllChars = 0xffffffffu;        // the literal -1 of the inlined copy
constexpr std::uint8_t kFrozen = 0xff;                  // a buffer's reference count: not shared

inline void TidyFree(String* s) { s->TidyFree(); }

inline void StartEmpty(String* s) {
    s->Tidy(0);
}

// message (already started empty; its own unwinding is the caller's) =
// string(string(text), 0, -1): the text's temporary (`HeldBy::kAssign`:
// _Tidy(false), assign_cstr_n with strlen; `kConstruct`: string(const
// char*, allocator) 0x407a50) is freed by _Tidy_free from its copy's start
// on, the copy (`CopyBy::kAssign`: _Tidy(false), assign_substr(x, 0, -1);
// `kConstruct`: string(x, 0, -1, allocator) 0x4078a0) from the message's
// assign_substr(x, 0, npos) on; both temporaries get _Tidy(true) in that
// last state (the text's is released inline in some originals: the same
// steps).
enum class HeldBy { kAssign, kConstruct };
enum class CopyBy { kAssign, kConstruct };

inline void BuildMessage(String* message, const char* text, HeldBy heldBy = HeldBy::kAssign,
                         CopyBy copyBy = CopyBy::kAssign) {
    String held;
    if (heldBy == HeldBy::kAssign) {
        StartEmpty(&held);
        held = text;
    } else {
        held.FromText(text);
    }
    String copy;
    if (copyBy == CopyBy::kAssign) {
        StartEmpty(&copy);
        copy = held;
    } else {
        copy.FromSubstr(&held, 0, kAllChars);
    }
    *message = copy;
}

// The inlined release of a string's buffer (without clearing the string).
inline void ReleaseInline(String* s) {
    s->TidyFree();
}

constexpr std::uint32_t kAnyRace = 0xffffffffu;         // TextAddress's second argument
constexpr std::uint32_t kMessageBoxOk = 1;

// How the message is freed at the end: erase(0, npos) 0x407b10 and
// _Tidy(true), or the erase and ReleaseInline.
enum class End { kTidy, kRelease };

struct MessageForm {
    HeldBy held = HeldBy::kAssign;
    CopyBy copy = CopyBy::kAssign;
    End end = End::kTidy;
    std::uint32_t mode = kMessageBoxOk;  // ShowMessageBox's second argument
    std::uint32_t* answer = nullptr;     // receives ShowMessageBox's EAX
};

// A game text (TextAddress (id, race) on `graphics`) in a message box
// (ShowMessageBox (&message, mode) on `drawThread`), the message built inline
// (empty without a text) and destroyed inline: _Tidy_free while built or
// erased, ~string around the message box.
inline void ShowTextMessage(gfx::CGraphicsData* graphics, menus::CDrawThread* drawThread, std::uint32_t textId,
                                     std::uint32_t race, MessageForm form) {
    const char* const text = graphics->TextAddress(textId, race);
    String message;
    if (text != nullptr) {
        BuildMessage(&message, text, form.held, form.copy);
    }
    const std::uint32_t answer = drawThread->ShowMessageBox(&message, form.mode);
    if (form.answer != nullptr) {
        *form.answer = answer;
    }
    if (form.end == End::kRelease) {
    } else {
    }
}

}  // namespace s3re::game::ui::message
