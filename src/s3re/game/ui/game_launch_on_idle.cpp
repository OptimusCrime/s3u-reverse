// Menus::priv::CGameLaunchDialog::OnIdle (0x0048e180; Dirk\netdialogs.cpp,
// c1). thiscall with one unused argument (ret 4); EAX = the last
// _Tidy(true) 0x402170 of the local message string (the caller, the list
// view's idle functor, ignores it).
//
// The dialog: the draw thread +0xc0 (ShowMessageBox 0x496d50), the menu
// shared data +0xc4 (its lock; CMenuSharedData), the graphics +0xc8
// (TextAddress 0x5faaa0), the group part +0x38 (ShowChild 0x417090), the
// flag +0xcc (probably "a local game": no net status, see also
// UpdatePlayerList), the controls (vbptr at their +4): the Amazons option
// +0x88c, the start button +0x9a0, the game flag toggle +0xa34; the static
// texts (embedded, CStaticText::SetText 0x41c810 with a string by value):
// status +0xac8, map +0xb0c, start goods +0xb50, objective +0xb94.
// Shared data: +0 an object whose +8 is an event handle, +8 the requested
// net state, +0xc the net state, +0x6c the error code, +0x70 the error
// flag, +0x78 the status text id, +0x15c a byte (a lobby game), +0x164 the
// CLobbyManager.
//
//   a local string `message` (allocator: a frame byte; ours 0), _Tidy(false);
//   CheckLobbyConnection 0x490f30;
//   the Amazons control shown when GameSettings::RandomRaceAmazons 0x437450;
//   unless +0xcc (0x48e212), under the lock:
//     for the host (IsHost 0x4318a0) of a lobby game (shared +0x15c): the
//       toggle shown when CLobbyManager::CanToggleGameFlag 0x455280, the
//       start button when CanStartGame 0x4552c0;
//     the requested state (+8), error flag (+0x70) and code (+0x6c) read;
//     the status text = text shared +0x78 (the inlined string(const char*)
//     idiom: 0x407a50, 0x4078a0, assign 0x401d60; the argument's allocator
//     byte is the error flag);
//   then (0x48e393) with the error flag set: a message box by the code
//     (0x88770136 0x9001b, 3 0x900a9, 5 0x90027, 6 0x900ad, 4 0x9009c,
//     8 0x9012e, 0x887700f0 0x900a8, 0x8877014a 0x900a9, 0x8877003c
//     0x900a6; 0x88770118 none; any other "DirectPlay error: " +
//     CDirectPlayException::ErrorCodeToString 0x5c0430 through `message`),
//     then (0x48ec27) under the lock: the flag cleared, DebugLog "DLG:
//     Error %i %i" (net state, requested state), the net state = the
//     requested one, OnCancel 0x48c550 (the element) when it is below 4,
//     the event pulsed (ThrowWin32Error 0x610de0 on failure) - and done;
//     without the error flag, a requested state below 4 is done too;
//   otherwise (0x48ed37) the labels:
//     map: MapName 0x436a60 compared (0x40a0e0) with "\Random": the
//       random map's "%s %s_%i_%s" (text 0x90032, the map name, the size
//       0x436ff0, the symmetry text from the table by 0x437020) through
//       sprintf 0x61f27e; otherwise text 0x90032 + " " + the map name
//       (0x401a10, 0x401c70, 0x4077f0, the argument by 0x4078a0);
//     start goods (0x412300): text 0x90039 + " " + 0x90043..0x90046
//       (0x437480); any other value asserts "Invalid resourcetype" (line
//       4508, ThrowAssertmentFailed 0x6119b0);
//     objective: text 0x90169 + " " + 0x90140 (ByClan 0x435ab0), 0x9013f
//       (Option2A 0x435aa0), 0x90162 + " (" + NgoTimeout 0x437470 ("%i")
//       + " min)" (GoodsObjective 0x437460), else 0x9013e; the last three
//       build the argument by _Tidy(false) + assign, the last one erases
//       its temporaries inline;
//     UpdatePlayerList 0x48fb30;
//   `message` erased inline and freed (0x402170).
// The temporaries' allocator bytes are frame garbage in the original
// (except the status text's); ours 0. Unwinding (funcinfo of 0x63f5dc) is
// mirrored only for the shared data's lock (~CLock, EH states 1 and 54):
// the other locals leak when a callee throws (the PulseEvent and start
// goods failures throw on purpose and end the game).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "system/program.h"
#include "system/threads.h"
#include "msvc6/format.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
std::int32_t __cdecl Crt_sprintf(char* buffer, const char* format, ...);
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatChars2(String* self, const String* left, const char* right);
String* __fastcall String_ConcatCharsLeft(String* self, const char* left, const String* right);
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// debug_log.cpp
void __cdecl Hooked_DebugLog(const char*, ...);
// framework/directx_input.cpp
msvc6::String* __fastcall DirectX_CDirectPlayException_ErrorCodeToString(msvc6::String* result, std::int32_t code);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// framework/win32_locks.cpp
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// graphics/graphics_helpers.cpp
// net/menu_shared_data.cpp
// ui/game_launch_lobby_check.cpp
// ui/game_launch_player_list.cpp
// ui/game_settings.cpp
// ui/game_settings_load.cpp
// ui/menu_dialog_members.cpp
// ui/ui_group_members.cpp
// ui/ui_static_text.cpp
void __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kStaticSetText = 0x0041c810;         // CStaticText::SetText (string by value)
constexpr std::uintptr_t kErrorCodeToString = 0x005c0430;     // CDirectPlayException::ErrorCodeToString (fastcall)
constexpr std::uintptr_t kDebugLog = 0x00428720;              // DebugLog (cdecl)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;       // Win32::ThrowWin32Error (fastcall)
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (fastcall)
constexpr std::uintptr_t kConcatChars2 = 0x00437480;          // its twin in GameParams.cpp's unit

// The dialog.

// The shared data (CMenuSharedData).

constexpr std::int32_t kStateSetup = 4;  // requested states below this end the launch screen
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kButtonsOk = 1;
constexpr std::uint32_t kPulseEventLine = 289;
constexpr std::uint32_t kInvalidGoodsLine = 4508;

// DirectPlay results (0x88770000 | code) and the game's own net errors.
constexpr std::uint32_t kUserCancelled = 0x88770118u;  // DPERR_USERCANCEL: no message
constexpr std::uint32_t kErrorHostLeft = 0x88770136u;
constexpr std::uint32_t kErrorTimeout = 0x887700f0u;   // DPERR_TIMEOUT
constexpr std::uint32_t kErrorConnectionLost = 0x8877014au;
constexpr std::uint32_t kErrorGameFull = 0x8877003cu;
constexpr std::uint32_t kNetError3 = 3;
constexpr std::uint32_t kNetErrorKicked = 5;
constexpr std::uint32_t kNetError6 = 6;
constexpr std::uint32_t kNetError4 = 4;
constexpr std::uint32_t kNetError8 = 8;

// Text ids.
constexpr std::uint32_t kTextHostLeft = 0x9001b;        // raw-ok: a text id
constexpr std::uint32_t kTextConnectionLost = 0x900a9;  // raw-ok: a text id
constexpr std::uint32_t kTextKicked = 0x90027;          // raw-ok: a text id
constexpr std::uint32_t kTextError6 = 0x900ad;          // raw-ok: a text id
constexpr std::uint32_t kTextError4 = 0x9009c;          // raw-ok: a text id
constexpr std::uint32_t kTextError8 = 0x9012e;          // raw-ok: a text id
constexpr std::uint32_t kTextTimeout = 0x900a8;         // raw-ok: a text id
constexpr std::uint32_t kTextGameFull = 0x900a6;        // raw-ok: a text id
constexpr std::uint32_t kTextMap = 0x90032;             // raw-ok: a text id
constexpr std::uint32_t kTextGoods = 0x90039;           // raw-ok: a text id
constexpr std::uint32_t kGoodsTexts[] = {0x90043, 0x90044, 0x90045, 0x90046};
constexpr std::uint32_t kTextObjective = 0x90169;       // raw-ok: a text id
constexpr std::uint32_t kTextByClan = 0x90140;          // raw-ok: a text id
constexpr std::uint32_t kTextOption2A = 0x9013f;        // raw-ok: a text id
constexpr std::uint32_t kTextGoodsObjective = 0x90162;  // raw-ok: a text id
constexpr std::uint32_t kTextOtherObjective = 0x9013e;  // raw-ok: a text id

constexpr std::size_t kLabelBufferSize = 2048;  // the original's frame buffer (esp+0x168) is about as large
constexpr std::size_t kNumberBufferSize = 112;

GameSettings* Settings() { return &g_gameSettings.get(); }

const char* TextOf(CGameLaunchDialog* self, std::uint32_t id) {
    return self->graphics->TextAddress(id, kAnyVariant);
}

void Lock(CGameLaunchDialog* self, framework::CLock* lock) { lock->Lock(self->shared->GetLock()); }

void EraseAndFree(String* s) {
    s->Erase(0u, msvc6::detail::Npos());
    s->Tidy(1u);
}

// The same with erase(0, npos) inlined, as the last objective branch does.
void EraseInlineAndFree(String* s) {
    msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    s->Tidy(1u);
}

// The inlined string(const char*) idiom: `out` emptied with `allocator`,
// then for a non-null text: string(text) 0x407a50, string(that, 0, npos)
// 0x4078a0, assign 0x401d60, both temporaries freed.
void AssignText(String* out, std::uint8_t allocator, const char* text) {
    out->allocator = allocator;
    out->Tidy(0u);
    if (text == nullptr) {
        return;
    }
    const std::uint8_t frameByte = 0;
    String whole{};
    String part{};
    whole.FromText(text, &frameByte);
    part.FromSubstr(&whole, 0u, kAll, &frameByte);
    out->AssignSubstr(&part, 0u, msvc6::detail::Npos());
    part.Tidy(1u);
    whole.Tidy(1u);
}

// CStaticText::SetText on the embedded text control; the callee owns (and
// destroys) the by-value argument.
void SetLabel(ui::CStaticText& label, const String& argument) {
    S3RE_CALL(kStaticSetText, CStaticText_SetText)(&label, nullptr, argument);
}

// How a label's argument is built from the joined text.
enum class Build { kSubstrConstructor, kTidyAssign };

void BuildArgument(String* argument, const String* text, Build build) {
    if (build == Build::kSubstrConstructor) {
        const std::uint8_t frameByte = 0;
        argument->FromSubstr(text, 0u, kAll, &frameByte);
    } else {
        argument->allocator = 0;
        argument->Tidy(0u);
        argument->AssignSubstr(text, 0u, kAll);
    }
}

// --- 0x48e212: the net status under the lock ----------------------------

struct NetStatus {
    std::int32_t state;
    std::uint8_t errorFlag;
    std::uint32_t errorCode;
};

// The host of a lobby game sees the game flag toggle and the start button
// only while the lobby manager allows them.
void ShowHostButtons(CGameLaunchDialog* self) {
    if ((Settings()->IsHost() & 0xff) == 0 || self->shared->online == 0) {
        return;
    }
    self->ShowChild(self->shared->lobby_manager->CanToggleGameFlag() & 0xff, self->start_button.Element());
    self->ShowChild(self->shared->lobby_manager->CanStartGame() & 0xff, self->warp_button.Element());
}

NetStatus ShowNetStatus(CGameLaunchDialog* self) {
    framework::CLock lock{};
    Lock(self, &lock);
    NetStatus status;
    S3RE_TRY {
        ShowHostButtons(self);
        const MenuSharedData& shared = *self->shared;
        status.state = shared.net_state;
        status.errorFlag = shared.error_flag;
        status.errorCode = static_cast<std::uint32_t>(shared.last_error);
        const char* text = TextOf(self, shared.status_text);
        String argument{};
        AssignText(&argument, status.errorFlag, text);  // the allocator byte is the flag's frame byte
        SetLabel(self->status_text, argument);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 1
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
    return status;
}

// --- 0x48e39d: the error message ----------------------------------------

// The message text of an error code; 0 for the DirectPlay description.
std::uint32_t ErrorTextId(std::uint32_t code) {
    switch (code) {
        case kErrorHostLeft: return kTextHostLeft;
        case kNetError3: return kTextConnectionLost;
        case kNetErrorKicked: return kTextKicked;
        case kNetError6: return kTextError6;
        case kNetError4: return kTextError4;
        case kNetError8: return kTextError8;
        case kErrorTimeout: return kTextTimeout;
        case kErrorConnectionLost: return kTextConnectionLost;
        case kErrorGameFull: return kTextGameFull;
        default: return 0;
    }
}

void ShowBox(CGameLaunchDialog* self, const String* text) {
    self->draw_thread->ShowMessageBox(text, kButtonsOk);
}

void ShowTextMessage(CGameLaunchDialog* self, std::uint32_t id) {
    const char* text = TextOf(self, id);
    String box{};
    AssignText(&box, 0, text);
    ShowBox(self, &box);
    EraseAndFree(&box);
}

// 0x48eb87: "DirectPlay error: " + the code's name, kept in `message`.
void ShowDirectPlayError(CGameLaunchDialog* self, std::uint32_t code, String* message) {
    String name{};
    String joined{};
    const String* text = S3RE_CALL(kErrorCodeToString, DirectX_CDirectPlayException_ErrorCodeToString)(&name, code);
    const String* full = msvc6::Join(&joined, texts::kDirectPlayErrorPrefix.c_str(), text);
    message->AssignSubstr(full, 0u, msvc6::detail::Npos());
    EraseAndFree(&joined);
    EraseAndFree(&name);
    ShowBox(self, message);
}

void ReportError(CGameLaunchDialog* self, std::uint32_t code, String* message) {
    if (code == kUserCancelled) {
        return;
    }
    const std::uint32_t id = ErrorTextId(code);
    if (id != 0) {
        ShowTextMessage(self, id);
    } else {
        ShowDirectPlayError(self, code, message);
    }
}

// 0x48ec27: under the lock the error is acknowledged: the flag cleared, the
// net state set to the requested one (the screen closed below state 4) and
// the shared event pulsed.
void AcknowledgeError(CGameLaunchDialog* self) {
    framework::CLock lock{};
    Lock(self, &lock);
    S3RE_TRY {
        MenuSharedData& shared = *self->shared;
        shared.error_flag = 0;
        S3RE_CALL(kDebugLog, Hooked_DebugLog)(texts::kDlgErrorLog.c_str(), shared.requested_state, shared.net_state);
        shared.requested_state = shared.net_state;
        if (shared.net_state < kStateSetup) {
            self->OnCancel(self->Element());
        }
        void* const handle = self->shared->net_to_event->handle;
        String location{};
        bool built = false;
        if (PulseSignal(handle) == 0) {
            location.FromChars(texts::kEmpty.c_str(), kAll);
            built = true;
            const std::uint32_t lastError = LastSystemError();
            S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kVerifyPulseEvent.c_str(),
                                                               texts::kSynchronizeIpp.c_str(), kPulseEventLine,
                                                               lastError, &location);
        }
        if (built) {
            location.Destroy();
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {  // ~CLock on the unwind, as the original's EH state 54
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

// --- 0x48ed37: the labels -----------------------------------------------

// 0x48edc2: "<map text> <name>_<size>_<symmetry>".
void ShowRandomMapLabel(CGameLaunchDialog* self) {
    String map{};
    const String* const name = Settings()->MapName(&map);
    const char* chars = name->ptr != nullptr ? name->ptr : &g_stringNullBuffer.get()[0];
    const std::uint32_t symmetry = Settings()->RandomMapSymmetry();
    const char* symmetryText = TextOf(self, (&g_randomMapSymmetryTexts.get()[0])[symmetry]);
    const std::uint32_t size = Settings()->RandomMapSize();
    const char* title = TextOf(self, kTextMap);
    char buffer[kLabelBufferSize];
    msvc6::Sprintf(buffer, texts::kRandomMapLabelFormat.c_str(), title, chars, size, symmetryText);
    EraseAndFree(&map);
    String argument{};
    AssignText(&argument, 0, buffer);
    SetLabel(self->map_text, argument);
}

// 0x48eeff: "<map text> <map name>".
void ShowNamedMapLabel(CGameLaunchDialog* self) {
    String map{};
    String title{};
    String spaced{};
    String joined{};
    String argument{};
    const String* const name = Settings()->MapName(&map);
    title.FromChars(TextOf(self, kTextMap), kAll);
    const String* left = msvc6::Join(&spaced, &title, texts::kSpace.c_str());
    const String* text = msvc6::Join(&joined, left, name);
    BuildArgument(&argument, text, Build::kSubstrConstructor);
    SetLabel(self->map_text, argument);
    EraseAndFree(&joined);
    EraseAndFree(&spaced);
    EraseAndFree(&title);
    EraseAndFree(&map);
}

void ShowMapLabel(CGameLaunchDialog* self) {
    String map{};
    const String* const name = Settings()->MapName(&map);
    const bool random =
        name->CompareText(texts::kRandomMapPath.c_str()) == 0;
    EraseAndFree(&map);
    if (random) {
        ShowRandomMapLabel(self);
    } else {
        ShowNamedMapLabel(self);
    }
}

// "<title> <value>" (TextAddress, string(text, npos) 0x401a10, + " "
// 0x401c70, + value 0x437480) on a label.
void ShowTitledLabel(CGameLaunchDialog* self, ui::CStaticText& label, std::uint32_t titleId, std::uint32_t valueId,
                     Build build, bool eraseInline) {
    String title{};
    String spaced{};
    String joined{};
    String argument{};
    title.FromChars(TextOf(self, titleId), kAll);
    const String* left = msvc6::Join(&spaced, &title, texts::kSpace.c_str());
    const char* value = TextOf(self, valueId);
    const String* text = S3RE_CALL(kConcatChars2, msvc6::String_ConcatChars2)(&joined, left, value);
    BuildArgument(&argument, text, build);
    SetLabel(label, argument);
    if (eraseInline) {
        EraseInlineAndFree(&joined);
        EraseInlineAndFree(&spaced);
        EraseInlineAndFree(&title);
    } else {
        EraseAndFree(&joined);
        EraseAndFree(&spaced);
        EraseAndFree(&title);
    }
}

// 0x48f02a: the start goods.
void ShowGoodsLabel(CGameLaunchDialog* self) {
    const std::uint32_t goods = Settings()->StartGoods();
    if (goods >= sizeof(kGoodsTexts) / sizeof(kGoodsTexts[0])) {
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
            texts::kInvalidResourceType.c_str(), texts::kNetdialogsFile.c_str(), kInvalidGoodsLine);
        return;
    }
    ShowTitledLabel(self, self->goods_text, kTextGoods, kGoodsTexts[goods], Build::kSubstrConstructor, false);
}

// 0x48f6be: "<objective> <goods objective> (<minutes> min)".
void ShowTimedObjectiveLabel(CGameLaunchDialog* self) {
    char minutes[kNumberBufferSize];
    msvc6::Sprintf(minutes, texts::kIntFormat.c_str(), Settings()->NgoTimeout());
    String title{};
    String spaced{};
    String joined{};
    String opened{};
    String counted{};
    String closed{};
    String argument{};
    title.FromChars(TextOf(self, kTextObjective), kAll);
    const String* a = msvc6::Join(&spaced, &title, texts::kSpace.c_str());
    const char* value = TextOf(self, kTextGoodsObjective);
    const String* b = S3RE_CALL(kConcatChars2, msvc6::String_ConcatChars2)(&joined, a, value);
    const String* c = msvc6::Join(&opened, b, texts::kOpenParenthesis.c_str());
    const String* d = msvc6::Join(&counted, c, minutes);
    const String* e = msvc6::Join(&closed, d, texts::kMinutesClose.c_str());
    BuildArgument(&argument, e, Build::kTidyAssign);
    SetLabel(self->objective_text, argument);
    EraseAndFree(&closed);
    EraseAndFree(&counted);
    EraseAndFree(&opened);
    EraseAndFree(&joined);
    EraseAndFree(&spaced);
    EraseAndFree(&title);
}

// 0x48f487: the game's objective.
void ShowObjectiveLabel(CGameLaunchDialog* self) {
    if (Settings()->ByClan() != 0) {
        ShowTitledLabel(self, self->objective_text, kTextObjective, kTextByClan, Build::kSubstrConstructor, false);
    } else if (Settings()->Option2A() != 0) {
        ShowTitledLabel(self, self->objective_text, kTextObjective, kTextOption2A, Build::kTidyAssign, false);
    } else if (Settings()->GoodsObjective() != 0) {
        ShowTimedObjectiveLabel(self);
    } else {
        ShowTitledLabel(self, self->objective_text, kTextObjective, kTextOtherObjective, Build::kTidyAssign, true);
    }
}

}  // namespace

void __fastcall CGameLaunchDialog_OnIdle(CGameLaunchDialog* self, void* edx, std::uintptr_t unused);
using OnIdleFn = decltype(&CGameLaunchDialog_OnIdle);

S3RE_HOOK(0x0048e180, CGameLaunchDialog_OnIdle, decltype(&CGameLaunchDialog_OnIdle), Original_CGameLaunchDialog_OnIdle,
          CGameLaunchDialog_OnIdle);

// Purpose: The game launch screen's idle step: shows the net status and
// reports net errors (closing the screen when the connection is gone),
// shows which options the host may change, and refreshes the map, start
// goods and objective labels and the player list.
void __fastcall CGameLaunchDialog_OnIdle(CGameLaunchDialog* self, void*, std::uintptr_t) {
    String message{};
    message.allocator = 0;
    message.Tidy(0u);
    self->CheckLobbyConnection();
    self->ShowChild(Settings()->RandomRaceAmazons(), self->race_button4.Element());

    bool refresh = true;
    if (self->in_lobby == 0) {
        const NetStatus status = ShowNetStatus(self);
        if (status.errorFlag != 0) {
            ReportError(self, status.errorCode, &message);
            AcknowledgeError(self);
            refresh = false;
        } else if (status.state < kStateSetup) {
            refresh = false;
        }
    }
    if (refresh) {
        ShowMapLabel(self);
        ShowGoodsLabel(self);
        ShowObjectiveLabel(self);
        self->UpdatePlayerList();
    }

    msvc6::detail::Erase(&message, 0, msvc6::detail::Npos());
    message.Tidy(1u);
}

}  // namespace s3re::game
