// CLogicThread::ProcessEvents (0x00524fa0), part: menus 8 and 7
// (0x52e1b0..0x52ea09).
//
// Purpose: the buttons of two small panel menus.
//   Menu 8 (a notification, opened by the notification buttons below the
//   menus): its "back" button (columns 17..22, rows 84..89) centres the
//   camera on the tile it showed before the jump (jump_return_x/y) and
//   closes the menu (selection mode 0).
//   Menu 7 (save / quit, the button below the menus), by its page
//   (world ui_special_menu):
//     page 0  "quit" (rows 87..91) opens page 1; "save" (rows 22..29):
//             single player: reads the eight slots' captions
//             (ReadSaveSlotInfo 0x50b670, into the thread's
//             save_slot_captions) and opens page 2; multiplayer: a save
//             requested at most 937 ticks ago, or option2a of the game
//             settings, shows a text; otherwise the request is sent
//             (command SaveAllowed 0xfa) and page 5 shows "requested";
//             "objectives" (rows 52..58, only with objectives_enabled)
//             opens menu 11.
//     page 1  the quit confirmation: "yes" (columns 3..16) finishes the
//             game (FinishGame 0x53e720), "no" (23..36) goes back to page 0.
//     page 2  single player: the eight slot buttons save the game
//             (SaveGameToSlot 0x50ac40) and show page 3 (saved) or 4
//             (failed); after a successful save the last save tick is now.
//     pages 3, 4, 5: no buttons.
// None of these buttons sets a tooltip on the hover event.

#include "game/call.h"
#include "game/logic/events/process_events.h"

#include "game/enums/commands.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __cdecl Crt_sprintf();  // msvc6/crt_format.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
msvc6::WString* __fastcall NarrowToWideString(msvc6::WString* result, const msvc6::String* source);  // framework/wide_strings.cpp
}  // namespace s3re::game

namespace s3re::game::events {

namespace {

using msvc6::String;
using msvc6::WString;

constexpr std::int32_t kMenuClosed = 0;
constexpr std::int32_t kMenuSaveLoad = 7;
constexpr std::int32_t kMenuNotification = 8;
constexpr std::int32_t kMenuObjectives = 11;

// Menu 7's pages (world ui_special_menu).
constexpr std::int32_t kPageMain = 0;
constexpr std::int32_t kPageQuitConfirm = 1;
constexpr std::int32_t kPageSlots = 2;
constexpr std::int32_t kPageSaved = 3;
constexpr std::int32_t kPageSaveFailed = 4;
constexpr std::int32_t kPageSaveRequested = 5;

constexpr std::int32_t kSaveSlots = 8;
constexpr std::int32_t kFirstSlotRow = 28;  // slot k (0..7): rows 28 + 7k .. 33 + 7k
constexpr std::int32_t kSlotRowStep = 7;
constexpr std::int32_t kSlotRowHeight = 5;
// A multiplayer save can't be requested again within this many ticks of
// the last request (thread save_request_tick; ExecuteCommands 0xfa has the
// same limit).
constexpr std::uint32_t kSaveRequestTicks = 0x3a9;

// PushUiFeedback values (probably sounds).
constexpr std::uint32_t kFeedbackQuit = 0x33;
constexpr std::uint32_t kFeedbackSaveRequest = 0x30;

// Game texts shown by the multiplayer save button (group 8 ids, built like a tooltip).
constexpr std::uint32_t kTextSaveRequestPending = Tooltip(0x12d);  // probably "a save was requested just now"
constexpr std::uint32_t kTextSaveNotPossible = Tooltip(0x12c);     // probably "this game can't be saved"
constexpr std::uint32_t kAnyTextVariant = 0xffffffff;       // TextAddress's second argument

// The command SaveAllowed: {0x21, 0xfa, 8, ?, local player}.
constexpr std::uint8_t kSaveAllowedSize = 8;
constexpr std::uint32_t kSaveAllowedDwords = 2;
constexpr std::uint32_t kSignal = 1;

constexpr std::uint32_t kWholeString = 0xffffffff;

// Callees by address.
S3RE_CODE_CONSTANT std::uintptr_t kOption2a = S3RE_CODE(0x00435aa0, GameSettings_Option2A);            // GameSettings +0x2a (NewGame arg 2) -> AL
constexpr std::uintptr_t kSprintf = 0x0061f27e;
S3RE_CODE_CONSTANT std::uintptr_t kStringFromCstr = S3RE_CODE(0x00401a10, String_FromChars);      // (text, n) ret 8
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);       // ~string()
S3RE_CODE_CONSTANT std::uintptr_t kStringEmpty = S3RE_CODE(0x00523540, String_EmptyHighByteAllocator);         // string() (allocator byte from this)
S3RE_CODE_CONSTANT std::uintptr_t kStringAssignSubstr = S3RE_CODE(0x00401d60, String_AssignSubstr);  // (src, pos, n) ret 0xc
constexpr std::uintptr_t kStringConcatCstr = 0x00401c70;    // fastcall (ECX this, EDX left, right text) ret 4
constexpr std::uintptr_t kStringConcatString = 0x004077f0;  // fastcall (ECX this, EDX left, right string) ret 4
S3RE_CODE_CONSTANT std::uintptr_t kStringAssignText = S3RE_CODE(0x00413d70, String_AssignTextOrEmpty);    // (text, or "" when null) ret 4
constexpr std::uintptr_t kNarrowToWide = 0x0060b840;        // (ECX = out wstring, EDX = string)

bool In(std::int32_t value, std::int32_t low, std::int32_t high) {
    return value >= low && value <= high;
}

String* SlotCaption(CLogicThread* thread, std::int32_t slot, std::int32_t line) {
    return reinterpret_cast<String*>(thread->save_slot_captions[slot][line]);
}

// 0x52e45a / 0x52e55f: a game text as a message line.
void ShowTextMessage(Run& run, std::uint32_t textId) {
    char* buffer = run.frame->text;
    const std::uint32_t format = CallOn<callee::kTextAddress>(g_gfxData.get(), textId, kAnyTextVariant);
    using SprintfFn = int(__cdecl*)(char*, std::uint32_t);
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, format);
    String text;
    CallOn<kStringFromCstr>(&text, U(buffer), kWholeString);
    WString wide;
    S3RE_CALL(kNarrowToWide, game::NarrowToWideString)(&wide, &text);
    ShowWideMessage(run, wide);
    CallOn<kStringDestroy>(&text);
}

// 0x52e2ac..0x52e433: single player: the captions of the eight save slots
// (two lines each: the slot's label, then its two other texts with "  "
// between them), "-------------" and "" for a slot without a valid save.
void ReadSaveSlotCaptions(Run& run) {
    CLogicThread* thread = run.thread;
    for (std::int32_t slot = 0; slot < kSaveSlots; ++slot) {
        String second;  // [F+0x1b0] (constructed in the original's order)
        String third;   // [F+0x1a0]
        String label;   // [F+0x190]
        CallOn<kStringEmpty>(&second);
        CallOn<kStringEmpty>(&third);
        CallOn<kStringEmpty>(&label);
        const auto valid = static_cast<std::uint8_t>(
            CallThread<callee::kReadSaveSlotInfo>(thread, slot + 1, 0, U(&label), U(&second), U(&third)));
        if (valid != 0) {
            CallOn<kStringAssignSubstr>(SlotCaption(thread, slot, 0), U(&label), 0, g_stringNpos.get());
            String withSeparator;  // [F+0x260]
            const String* joined = S3RE_CALL(kStringConcatCstr, msvc6::String_ConcatChars)(
                &withSeparator, &third, texts::kSaveSlotSeparator.c_str());
            String line;  // [F+0x2c0]
            const String* full = S3RE_CALL(kStringConcatString, msvc6::String_ConcatString)(&line, joined, &second);
            CallOn<kStringAssignSubstr>(SlotCaption(thread, slot, 1), U(full), 0, g_stringNpos.get());
            CallOn<kStringDestroy>(&line);
            CallOn<kStringDestroy>(&withSeparator);
        } else {
            CallOn<kStringAssignText>(SlotCaption(thread, slot, 0), U(texts::kEmptySaveSlot.c_str()));
            CallOn<kStringAssignText>(SlotCaption(thread, slot, 1), U(texts::kEmpty.c_str()));
        }
        CallOn<kStringDestroy>(&label);
        CallOn<kStringDestroy>(&third);
        CallOn<kStringDestroy>(&second);
    }
    run.world()->ui_special_menu = kPageSlots;
    RefreshUi(run);
}

// 0x52e438..0x52e5ed: multiplayer: the save request.
void RequestMultiplayerSave(Run& run) {
    CLogicThread* thread = run.thread;
    const std::uint32_t requested = thread->save_request_tick;
    if (g_gameTick - requested <= kSaveRequestTicks && requested != 0) {
        ShowTextMessage(run, kTextSaveRequestPending);
        return;
    }
    if (static_cast<std::uint8_t>(CallOn<kOption2a>(&g_gameSettings)) != 0) {
        ShowTextMessage(run, kTextSaveNotPossible);
        return;
    }
    if (g_gameOutcome == 0) {
        return;
    }
    Feedback(run, kFeedbackSaveRequest);
    std::uint8_t* command = run.frame->command;
    command[0] = static_cast<std::uint8_t>(NetMessage::CommandRequest);
    command[1] = static_cast<std::uint8_t>(CommandId::SaveAllowed);
    command[2] = kSaveAllowedSize;
    command[4] = static_cast<std::uint8_t>(run.world()->local_player);
    PushCommand(run, kSaveAllowedDwords, kSignal);
    CallThread<callee::kClearSelection>(thread);
    run.world()->ui_special_menu = kPageSaveRequested;
    RefreshUi(run);
}

// 0x52e235..0x52e63e: page 0.
void MainPage(Run& run) {
    const std::int32_t column = run.column;
    const std::int32_t row = run.row;
    if (!In(column, 3, 37)) {
        return;
    }
    CGameData* world = run.world();
    if (In(row, 87, 91)) {  // quit
        if (run.Acting()) {
            world->ui_special_menu = kPageQuitConfirm;
            RefreshUi(run);
        }
        return;
    }
    if (In(row, 22, 29)) {  // save
        if (!run.Acting()) {
            return;
        }
        if (!IsMultiplayer()) {
            ReadSaveSlotCaptions(run);
        } else {
            RequestMultiplayerSave(run);
        }
        return;
    }
    if (In(row, 52, 58) && world->objectives_enabled != 0 && run.Acting()) {  // objectives
        world->ui_selection_mode = kMenuObjectives;
        RefreshUi(run);
    }
}

// 0x52e667..0x52e96a: page 2 (single player): the slot buttons.
void SlotsPage(Run& run) {
    if (IsMultiplayer()) {
        return;
    }
    const std::int32_t column = run.column;
    const std::int32_t row = run.row;
    if (In(column, 3, 37)) {
        for (std::int32_t slot = 0; slot < kSaveSlots; ++slot) {
            const std::int32_t top = kFirstSlotRow + kSlotRowStep * slot;
            if (!In(row, top, top + kSlotRowHeight) || !run.Acting()) {
                continue;
            }
            const auto saved = static_cast<std::uint8_t>(CallThread<callee::kSaveGameToSlot>(run.thread, 0, slot + 1));
            run.world()->ui_special_menu = saved == 1 ? kPageSaved : kPageSaveFailed;
            RefreshUi(run);
        }
    }
    if (run.world()->ui_special_menu == kPageSaved) {
        g_global7deb50 = 0;
        g_lastSaveTick.get() = g_gameTick.get();
    }
}

// 0x52e96f..0x52e9fa: page 1: the quit confirmation.
void QuitConfirmPage(Run& run) {
    const std::int32_t column = run.column;
    const std::int32_t row = run.row;
    if (In(column, 3, 16) && In(row, 87, 91) && run.Acting()) {  // yes
        CallThread<callee::kFinishGame>(run.thread);
        Feedback(run, kFeedbackQuit);
        run.world()->ui_special_menu = kPageMain;
        RefreshUi(run);
    }
    if (In(column, 23, 36) && In(row, 87, 91) && run.Acting()) {  // no
        Feedback(run);
        run.world()->ui_special_menu = kPageMain;
        RefreshUi(run);
    }
}

}  // namespace

void MessageMenusClick(Run& run) {
    // 0x52e1b0: menu 8, the "back" button.
    if (run.world()->ui_selection_mode == kMenuNotification && In(run.column, 17, 22) && In(run.row, 84, 89) &&
        run.Acting()) {
        Feedback(run);
        CGameData* world = run.world();
        Call<callee::kCenterCameraOnTile>(world, world->jump_return_x, world->jump_return_y);
        run.world()->ui_selection_mode = kMenuClosed;
        RefreshUi(run);
    }
    // 0x52e21a: menu 7.
    CGameData* world = run.world();
    if (world->ui_selection_mode != kMenuSaveLoad) {
        return;
    }
    switch (world->ui_special_menu) {
    case kPageMain: MainPage(run); break;
    case kPageQuitConfirm: QuitConfirmPage(run); break;
    case kPageSlots: SlotsPage(run); break;
    default: break;  // pages 3, 4, 5 and others: no buttons
    }
}

}  // namespace s3re::game::events
