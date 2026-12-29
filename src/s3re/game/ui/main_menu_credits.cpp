// The main menu's "Credits" button (Dirk\netdialogs.cpp; netdialogs-r17).
//
// Menus::priv::CMainMenu::OnCredits (0x00476770): (sender) ret 4, thiscall,
//   the button's functor. Asks the menu thread (+0xc0) for the CD
//   (Menus::CDrawThread::PromptForCD 0x497040 (result, 6, 1), a String);
//   the answer counts when it differs from the empty text 0x7a7868 (the
//   inlined compare(const char*): memcmp of the shorter length, then the
//   lengths). The answer is destroyed inline (_Split, erase(0, npos),
//   _Tidy(true) with its EAX). When it counted, the dialog's CScreenElement
//   part (vbptr +4) ends the dialog with result 0x18 (0x416140(0x18, 0);
//   the menu thread then opens the credits) and EAX is that call's;
//   otherwise EAX is what the inlined _Tidy(true) left (0, the decremented
//   count over the buffer address, or operator delete's).

#include "game/call.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall MenuDrawThread_PromptForCD(menus::CDrawThread* self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/ui_group_children.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kPromptForCD = 0x00497040;  // Menus::CDrawThread::PromptForCD
constexpr std::uintptr_t kEndDialog = 0x00416140;    // CScreenElement member (result, 0): ends the dialog (ours)
constexpr std::uint32_t kCreditsCD = 6;              // PromptForCD's first argument here
constexpr std::uint32_t kCreditsPromptFlag = 1;      // and its second
constexpr std::uint32_t kResultCredits = 0x18;       // the menu thread's "open the credits"

// 0x4767a4..0x47681c: s.compare(text) != 0, as inlined.
bool DiffersFrom(const String* s, const char* text) {
    const std::uint32_t textLength = msvc6::detail::Length(text);
    const std::uint32_t shorter = s->len < textLength ? s->len : textLength;
    int order = shorter == 0 ? 0 : std::memcmp(s->ptr, text, shorter);
    if (order == 0) {
        order = s->len < textLength ? -1 : (s->len != textLength ? 1 : 0);
    }
    return order != 0;
}

}  // namespace

// Purpose: Opens the credits from the main menu, once the CD the menu
// thread asks for is there.
std::uint32_t __fastcall CMainMenu_OnCredits(CMainMenu* self, void*, std::uintptr_t) {
    String answer;
    self->draw_thread->PromptForCD(&answer, kCreditsCD, kCreditsPromptFlag);
    const bool counts = DiffersFrom(&answer, texts::kEmpty.c_str());
    msvc6::detail::Erase(&answer, 0, msvc6::detail::Npos());
    const std::uint32_t eax = msvc6::detail::TidyFreeReturningEax(&answer);
    if (!counts) {
        return eax;
    }
    return self->Element()->PostCommand(kResultCredits, 0);
}

using OnCreditsFn = std::uint32_t(__fastcall*)(CMainMenu* self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x00476770, CMainMenu_OnCredits, decltype(&CMainMenu_OnCredits), Original_CMainMenu_OnCredits, CMainMenu_OnCredits);

}  // namespace s3re::game
