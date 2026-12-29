// CLobbyDialog::OnChatPlayerCell (0x004440d0, Dirk\LobbyDialogs.cpp; a
// start Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall
// (a, index) ret 8: the functor +0x2c24 of the chat player list (+0x2b70).
//
// index -1: nothing (EAX = -1). Otherwise, with the chat edit control
// +0x2a5c (CEditControl::GetText 0x418a10 into a string, SetText 0x418b40):
// 1. name = GetName 0x5da3b0 of the player at the index (player vector
//    +0x5dfc, base_index_check 0x44d200, entries of 0x54 bytes); the edit
//    gets text + " " + name (string_concat_cstr 0x401c70,
//    string_concat_string 0x4077f0);
// 2. when the upper-cased (Lobby_ToUpperCopy 0x444580) first 9 characters
//    of the text (string(text, 0, 9) 0x4078a0) compare equal
//    (compare_cstr 0x40a0e0) to "/WHISPER ", the edit gets text + ": ";
// 3. the same for the first 3 characters and "/W " (equal_cstr 0x444710);
// 4. the same for the first 5 (string(text, 0, 5) 0x408cc0) and "/MSG ";
// 5. the player list loses its selection (CListView::SelectLine 0x425090
//    (-1, 1)); the edit's virtual base (vbptr +0x2a60) gets virtual slot
//    0xc (0) (probably the focus); EAX = its.
// The strings of parts 1 and 2 are destroyed inline (erase(0, npos)
// 0x407b10, _Tidy(true) 0x402170), those of parts 3 and 4 by ~string
// 0x401b60; part 2's comparison result is kept in the argument slot of
// `a`, whose low byte is also the allocator byte of the 9-character copy
// (the 3-character copy's is an uninitialized frame byte; ours 0).
// Unwinding (funcinfo 0x670f70, 28 states): every live string by ~string,
// one being destroyed inline by _Tidy_free 0x401d20, newest first.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/tables.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/lobby_dialog_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyPlayerVector_FixIndex(VectorBase* self, void*, std::uint32_t index);
}  // namespace s3re::watcom

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_members.cpp
msvc6::String* __fastcall Lobby_ToUpperCopy(const msvc6::String* self, void*, msvc6::String* result);
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
// msvc6/string_search.cpp
std::uint8_t __fastcall String_EqualsText(const String* self, const char* text);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// net/lobby_player_records.cpp
msvc6::String* __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void*, msvc6::String* result);
// ui/ui_dropdown_text.cpp
std::uint32_t __fastcall CEditControl_SetText(ui::CEditControl* self, void*, const s3re::msvc6::String* text);
// ui/ui_list_selection.cpp
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(ui::CEditControl* self, void*, msvc6::String* result);

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kToUpperCopy = 0x00444580;     // Lobby_ToUpperCopy (this: source; result)
constexpr std::uintptr_t kCompareChars = 0x0040a0e0;    // string::compare_cstr
constexpr std::uintptr_t kEqualChars = 0x00444710;      // string::equal_cstr (fastcall: string, text)

constexpr std::uint32_t kNoLine = 0xffffffffu;
constexpr std::uint32_t kNone = 0xffffffffu;

constexpr std::uint32_t kWhisperLength = 9;
constexpr std::uint32_t kWLength = 3;
constexpr std::uint32_t kMsgLength = 5;

void Destroy(String* s) { s->Destroy(); }

// The inlined destructor: erase(0, npos), _Tidy(true); _Tidy_free when the
// erase throws (the _Tidy runs in the outer state).
void DestroyInline(String* s) {
    S3RE_TRY {
        msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            s->TidyFree();
        }
    } S3RE_END;
    msvc6::String_Tidy(s, nullptr, 1);
}

// `body` while s is live (unwinding: ~string), then s destroyed inline.
template <typename F>
void LiveThenInline(String* s, F&& body) {
    S3RE_TRY {
        body();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Destroy(s);
        }
    } S3RE_END;
    DestroyInline(s);
}

// `body` while s is live, then ~string.
template <typename F>
void LiveThenDestroy(String* s, F&& body) {
    S3RE_TRY {
        body();
    } S3RE_FINALLY {
        Destroy(s);
    } S3RE_END;
}

// The edit gets its text + ": " (parts 2..4).
void AppendColon(CLobbyDialog* self, bool inlineDestroy) {
    String text;
    self->chat_edit.GetText(&text);
    auto body = [&] {
        String line;
        msvc6::Join(&line, &text, texts::kColonSpace.c_str());
        auto set = [&] { self->chat_edit.SetText(&line); };
        if (inlineDestroy) {
            LiveThenInline(&line, set);
        } else {
            LiveThenDestroy(&line, set);
        }
    };
    if (inlineDestroy) {
        LiveThenInline(&text, body);
    } else {
        LiveThenDestroy(&text, body);
    }
}

// Part 1: text + " " + name.
void AppendName(CLobbyDialog* self, std::uint32_t index) {
    const std::uint32_t at = ListOf(self->players).FixIndex(index);
    String name;
    self->players.Elements()[at].GetName(&name);
    LiveThenInline(&name, [&] {
        String text;
        self->chat_edit.GetText(&text);
        LiveThenInline(&text, [&] {
            String spaced;
            msvc6::Join(&spaced, &text, texts::kSpace.c_str());
            LiveThenInline(&spaced, [&] {
                String line;
                msvc6::Join(&line, &spaced, &name);
                LiveThenInline(&line, [&] { self->chat_edit.SetText(&line); });
            });
        });
    });
}

// Part 2: the first 9 characters upper-cased compare equal to "/WHISPER ".
bool StartsWithWhisper(CLobbyDialog* self, const std::uint8_t* allocator) {
    bool equal = false;
    String text;
    self->chat_edit.GetText(&text);
    LiveThenInline(&text, [&] {
        String head;
        msvc6::String_FromSubstr(&head, nullptr, &text, 0, kWhisperLength, allocator);
        LiveThenInline(&head, [&] {
            String upper;
            S3RE_CALL(kToUpperCopy, game::ui::Lobby_ToUpperCopy)(&head, nullptr, &upper);
            LiveThenInline(&upper, [&] {
                equal = static_cast<std::uint32_t>(S3RE_CALL(kCompareChars, msvc6::String_CompareText)(&upper, nullptr, texts::kWhisperCommandSpace.c_str())) == 0;
            });
        });
    });
    return equal;
}

// Parts 3 and 4: the first `length` characters upper-cased equal `prefix`.
bool StartsWith(CLobbyDialog* self, std::uint32_t length, const char* prefix) {
    std::uint8_t equal = 0;
    String text;
    self->chat_edit.GetText(&text);
    LiveThenDestroy(&text, [&] {
        String head;
        if (length == kWLength) {
            const std::uint8_t allocator = 0;  // an uninitialized frame byte in the original
            msvc6::String_FromSubstr(&head, nullptr, &text, 0, length, &allocator);
        } else {
            msvc6::String_FromSubstrDefault(&head, nullptr, &text, 0, length);
        }
        LiveThenDestroy(&head, [&] {
            String upper;
            S3RE_CALL(kToUpperCopy, game::ui::Lobby_ToUpperCopy)(&head, nullptr, &upper);
            LiveThenDestroy(&upper, [&] {
                equal = static_cast<std::uint8_t>(
                    S3RE_CALL(kEqualChars, msvc6::String_EqualsText)(&upper, prefix));
            });
        });
    });
    return equal != 0;
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnChatPlayerCell(CLobbyDialog* self, void* edx, std::uintptr_t a,
                                                       std::uint32_t index);
using OnChatPlayerCellFn = decltype(&CLobbyDialog_OnChatPlayerCell);

S3RE_HOOK(0x004440d0, CLobbyDialog_OnChatPlayerCell, OnChatPlayerCellFn, Original_CLobbyDialog_OnChatPlayerCell,
          CLobbyDialog_OnChatPlayerCell);

// Purpose: A click on a player in the lobby's chat player list: the name is
// appended to the chat line; after a whisper command ("/whisper ", "/w ",
// "/msg ") a ": " follows it, so the message can be typed right away.
std::uint32_t __fastcall CLobbyDialog_OnChatPlayerCell(CLobbyDialog* self, void*, std::uintptr_t a,
                                                       std::uint32_t index) {
    if (index == kNone) {
        return index;
    }
    AppendName(self, index);
    const auto allocator = static_cast<std::uint8_t>(a);  // the copy's allocator byte is the low byte of `a`
    if (StartsWithWhisper(self, &allocator)) {
        AppendColon(self, true);
    }
    if (StartsWith(self, kWLength, texts::kWCommand.c_str())) {
        AppendColon(self, false);
    }
    if (StartsWith(self, kMsgLength, texts::kMsgCommand.c_str())) {
        AppendColon(self, false);
    }
    self->player_list.SelectLine(kNoLine, 1u);
    return self->chat_edit.Element()->SetFocus(nullptr);
}

}  // namespace s3re::game
