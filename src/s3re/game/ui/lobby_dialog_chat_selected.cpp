// CLobbyDialog::OnChatPlayerSelected (0x004447a0, Dirk\LobbyDialogs.cpp;
// a start Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall
// (a, index) ret 8: a functor of the chat player list (a player picked).
//
// index -1: nothing (EAX = -1). Otherwise:
// - the player at the index of the player vector +0x5dfc (its index check
//   WCValOrderedVector<CPlayer>::base_index_check 0x44d200; entries of
//   0x54 bytes): name = its GetName 0x5da3b0;
// - the chat edit control (+0x2a5c) gets "/whisper " + name + ":"
//   (string_concat_cstr_left 0x408e50 with the text 0x69a250, then
//   string_concat_cstr 0x401c70 with 0x69748c; CEditControl::SetText
//   0x418b40);
// - the three strings destroyed inline in reverse order (erase(0, npos)
//   inlined: _Split, memmove, _Grow, _Eos; then _Tidy(true));
// - the player list (+0x2b70) loses its selection (CListView::SelectLine
//   0x425090 (-1, 1)); the edit control's virtual base (vbptr +0x2a60)
//   gets virtual slot 0xc (0) (probably the focus); EAX = its.
// Unwinding (funcinfo 0x6710a8): while a string is live it is destroyed
// with ~string 0x401b60; while one of them is being destroyed inline it is
// freed with _Tidy_free 0x401d20; then the older ones by ~string.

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

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatCharsLeft(String* self, const char* left, const String* right);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// net/lobby_player_records.cpp
msvc6::String* __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void*, msvc6::String* result);
// ui/ui_dropdown_text.cpp
std::uint32_t __fastcall CEditControl_SetText(ui::CEditControl* self, void*, const s3re::msvc6::String* text);
// ui/ui_list_selection.cpp

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uint32_t kNoLine = 0xffffffffu;
constexpr std::uint32_t kNone = 0xffffffffu;

// The inlined destructor: erase(0, npos), _Tidy(true); _Tidy_free when it
// throws (states 3, 4, 5).
void DestroyInline(String* s) {
    S3RE_TRY {
        msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
        msvc6::String_Tidy(s, nullptr, 1);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            s->TidyFree();
        }
    } S3RE_END;
}

void Destroy(String* s) { s->Destroy(); }

// "/whisper " + name + ":" into the chat edit control (0x4447f4..0x44494e).
void PutWhisper(CLobbyDialog* self, String* name) {
    String left;
    msvc6::Join(&left, texts::kChatWhisper.c_str(), name);
    S3RE_TRY {
        String line;
        msvc6::Join(&line, &left, texts::kColon.c_str());
        S3RE_TRY {
            self->chat_edit.SetText(&line);
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                Destroy(&line);
            }
        } S3RE_END;
        DestroyInline(&line);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Destroy(&left);
        }
    } S3RE_END;
    DestroyInline(&left);
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnChatPlayerSelected(CLobbyDialog* self, void* edx, std::uintptr_t a,
                                                           std::uint32_t index);
using OnChatPlayerSelectedFn = decltype(&CLobbyDialog_OnChatPlayerSelected);

S3RE_HOOK(0x004447a0, CLobbyDialog_OnChatPlayerSelected, OnChatPlayerSelectedFn,
          Original_CLobbyDialog_OnChatPlayerSelected, CLobbyDialog_OnChatPlayerSelected);

// Purpose: A player picked in the lobby's chat player list: the chat line
// starts a whisper to that player ("/whisper name:") and gets the focus.
std::uint32_t __fastcall CLobbyDialog_OnChatPlayerSelected(CLobbyDialog* self, void*, std::uintptr_t,
                                                           std::uint32_t index) {
    if (index == kNone) {
        return index;
    }
    const std::uint32_t at = ListOf(self->players).FixIndex(index);
    String name;
    self->players.Elements()[at].GetName(&name);
    S3RE_TRY {
        PutWhisper(self, &name);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Destroy(&name);
        }
    } S3RE_END;
    DestroyInline(&name);
    self->player_list.SelectLine(kNoLine, 1u);
    return self->chat_edit.Element()->SetFocus(nullptr);
}

}  // namespace s3re::game
