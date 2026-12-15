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

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, std::uint32_t a, std::uint32_t c);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/string.cpp
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game::ui::message {

using msvc6::String;

S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);  // string::_Tidy_free
constexpr std::uint32_t kAllChars = 0xffffffffu;        // the literal -1 of the inlined copy
constexpr std::uint8_t kFrozen = 0xff;                  // a buffer's reference count: not shared

inline void TidyFree(String* s) { dialog::CallThis(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), s); }

inline void StartEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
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

inline void BuildMessage(String* message, const char* text, std::uint8_t allocator, HeldBy heldBy = HeldBy::kAssign,
                         CopyBy copyBy = CopyBy::kAssign) {
    String held;
    if (heldBy == HeldBy::kAssign) {
        StartEmpty(&held, allocator);
        msvc6::String_AssignChars(&held, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
    } else {
        msvc6::String_FromText(&held, nullptr, text, &allocator);
    }
    __try {
        String copy;
        if (copyBy == CopyBy::kAssign) {
            StartEmpty(&copy, allocator);
            msvc6::String_AssignSubstr(&copy, nullptr, &held, 0, kAllChars);
        } else {
            msvc6::String_FromSubstr(&copy, nullptr, &held, 0, kAllChars, &allocator);
        }
        __try {
            msvc6::String_AssignSubstr(message, nullptr, &copy, 0, g_stringNpos.get());
            msvc6::String_Tidy(&copy, nullptr, 1);
            msvc6::String_Tidy(&held, nullptr, 1);
        } __finally {
            if (AbnormalTermination()) {
                TidyFree(&copy);
            }
        }
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(&held);
        }
    }
}

// The inlined release of a string's buffer (without clearing the string):
// EAX as the original leaves it: 0 without a buffer, the decremented
// reference count in the buffer address's low byte for a shared buffer,
// else operator delete's.
inline std::uint32_t ReleaseInline(const String* s) {
    if (s->ptr == nullptr) {
        return 0;
    }
    auto* count = reinterpret_cast<std::uint8_t*>(s->ptr) - 1;
    if (*count != 0 && *count != kFrozen) {
        *count = static_cast<std::uint8_t>(*count - 1);
        return (static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(s->ptr)) & 0xffffff00u) | *count;
    }
    return dialog::CallCdecl(S3RE_CALL(dialog::kOperatorDelete, msvc6::Crt_OperatorDelete), count);
}

S3RE_CODE_CONSTANT std::uintptr_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);     // CGraphicsData::TextAddress
S3RE_CODE_CONSTANT std::uintptr_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);  // Menus::CDrawThread::ShowMessageBox
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);   // ~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidy = S3RE_CODE(0x00402170, String_Tidy);      // string::_Tidy
constexpr std::uint32_t kAnyRace = 0xffffffffu;         // TextAddress's second argument
constexpr std::uint32_t kMessageBoxOk = 1;

// How the message is freed at the end: erase(0, npos) 0x407b10 and
// _Tidy(true) (EAX: _Tidy's), or the erase and ReleaseInline (EAX: its).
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
inline std::uint32_t ShowTextMessage(std::uintptr_t graphics, std::uintptr_t drawThread, std::uint32_t textId,
                                     std::uint32_t race, std::uint8_t allocator, MessageForm form) {
    const char* text = reinterpret_cast<const char*>(
        dialog::CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), graphics, textId, race));
    String message;
    StartEmpty(&message, allocator);
    __try {
        if (text != nullptr) {
            BuildMessage(&message, text, allocator, form.held, form.copy);
        }
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(&message);
        }
    }
    __try {
        const std::uint32_t answer = dialog::CallThis(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox),
                                                      drawThread, &message, form.mode);
        if (form.answer != nullptr) {
            *form.answer = answer;
        }
    } __finally {
        if (AbnormalTermination()) {
            dialog::CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &message);
        }
    }
    __try {
        msvc6::String_Erase(&message, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(&message);
        }
    }
    if (form.end == End::kRelease) {
        return ReleaseInline(&message);
    }
    return dialog::CallThis(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &message, 1u);
}

}  // namespace s3re::game::ui::message
