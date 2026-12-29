// Members of the lobby screens (Dirk\LobbyDialogs.cpp; lobbydialogs-r16).
// All thiscall unless noted.
//
// Lobby helpers:
//   0x0043abc0 Lobby_ClearSerial () (ECX unused): GameConfig::SetSerial
//              (0x411bc0) on g_config with an empty string (a local built
//              from "" through two empty temporaries: no allocations; its
//              allocator byte an uninitialized stack byte, never read), the
//              local destroyed. Called by 0x43b6ec. EAX: what the local's
//              _Tidy left (unused).
//
// CLogonStatusDialog (constructor 0x43a5a0; the lobby log-on progress):
//   0x0043aa30 Close (command) ret 4: +0xcc = -1, CMenuSharedData::
//              DisconnectFromLobby (0x467890) on +0xc0, DebugLog("Survived"),
//              PostCommand(command, 0) (0x416140) to the element (the virtual
//              base: this + 4 + vbtable[1]), then the static text +0x114 shows
//              text 0x9005f (CGraphicsData::TextAddress 0x5faaa0 on +0xc4, -1):
//              CStaticText::SetText (0x41c810) with a string by value, a copy
//              of the text or empty when there is none. The original builds
//              that copy through two temporaries that share one buffer (one
//              allocation, count 0 at the end, as ours); the allocator bytes
//              of its temporaries and of the argument are uninitialized stack
//              (never read; ours 0). EAX unused.
//   0x0043bed0 RunDownloadDialog (): a CDownloadDialog (0x12c bytes, operator
//              new; constructor 0x43cad0(+0xc4, +0xc8, +0xc0, 1)), null:
//              Win32::ThrowOutOfMemory("lpDialog", LobbyDialogs.cpp, 0x237);
//              CDrawThread::RunModalDialog (0x496cd0) on +0xc8; Close(11 when it
//              returned 2, else 1); the dialog deleted through its virtual
//              base's slot 0 (1). The constructor throwing frees the block
//              (the original's unwind, ours a __finally). EAX unused.
//
// CCreatePlayerDialog (constructor 0x43bf90):
//   0x0043c460 GetTexts (name*, password*) ret 8: the two edit controls' texts
//              (+0xc8 and +0x158, CEditControl::GetText 0x418a10 into a local
//              each) copied into the caller's strings: the name with
//              assign(local, 0, npos) (0x401d60), the password with the same
//              assign inlined (npos from 0x655390, the self-assignment branch
//              dead: the source is a local); each local destroyed (_Split
//              0x4020a0, erase, _Tidy(true)). EAX: what the last _Tidy left
//              (the only caller, 0x43a130, ignores it).
//
// CCreateGroupDialog (constructor 0x43d9a0):
//   0x0043e2c0 GetTexts (a*, b*, c*) ret 0xc: the same for three edit controls
//              (+0xc8, +0x158, +0x1e8), each assign(local, 0, npos) through
//              0x401d60. EAX unused (the only caller is 0x442fb0).

#include "game/graphics/gfx_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/menus_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/debug_log.h"
#include "game/ui/controls_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config_lobby.cpp
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/ui_static_text.cpp
void __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(ui::CEditControl* self, void*, msvc6::String* result);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
void* __cdecl Crt_OperatorNew(std::uint32_t size);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

using msvc6::String;

namespace logon_status {
constexpr std::uint32_t kClosedTextId = 0x9005f;  // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::uint32_t kDownloadDialogBytes = sizeof(CDownloadDialog);  // 0x12c
constexpr std::int32_t kOutOfMemoryLine = 0x237;
constexpr std::uint32_t kModalResult2 = 2;
constexpr std::uint32_t kCommandAfterResult2 = 11;
constexpr std::uint32_t kCommandOtherwise = 1;
}  // namespace logon_status

namespace callee {
constexpr std::uint32_t kSetSerial = 0x00411bc0;    // GameConfig::SetSerial(const string&)
constexpr std::uint32_t kStaticSetText = 0x0041c810;  // CStaticText::SetText(string by value)
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
constexpr std::uint32_t kThrowOutOfMemory = 0x00610960;   // Win32::ThrowOutOfMemory
}  // namespace callee

int FreeAndPass(void* block) {
    msvc6::GameOperatorDelete(block);
    return msvc6::kNotCaught;
}

CDownloadDialog* ConstructDownloadDialog(CDownloadDialog* block, CLogonStatusDialog* self) {
    CDownloadDialog* dialog = nullptr;
    S3RE_TRY {
        dialog = block->Construct(self->graphics, self->draw_thread, self->shared, 1u);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            FreeAndPass(block);
        }
    } S3RE_END;
    return dialog;
}

// result = the edit control's text (a local copy, assigned, destroyed).
void CopyEditText(ui::CEditControl& edit, String* result) {
    String text;
    msvc6::String_AssignSubstr(result, nullptr, edit.GetText(&text), 0, g_stringNpos.get());
    msvc6::String_Destroy(&text, nullptr);
}

}  // namespace

// Purpose: Ends the lobby log-on status dialog: disconnects from the lobby,
// passes the result on as a command and shows the closing text.
std::uint32_t __fastcall CLogonStatusDialog_Close(CLogonStatusDialog* self, void*, std::uint32_t command) {
    self->state = -1;
    self->shared->DisconnectFromLobby();
    GameDebugLog(texts::kSurvived);
    self->Element()->PostCommand(command, 0u);
    const auto text =
        self->graphics
                                          ->TextAddress(logon_status::kClosedTextId, 0xffffffffu);
    String argument;
    argument.allocator = 0;  // uninitialized stack in the original; never read
    msvc6::detail::Clear(&argument);
    if (text != nullptr) {
        msvc6::String_AssignChars(&argument, nullptr, text, msvc6::detail::Length(text));
    }
    S3RE_CALL(callee::kStaticSetText, CStaticText_SetText)(&self->status_text, nullptr,
                                                           argument);
    return 0;  // EAX unused
}

// Purpose: Shows the download dialog (probably an update offered by the
// lobby) modally, then ends the status dialog with its outcome.
void __fastcall CLogonStatusDialog_RunDownloadDialog(CLogonStatusDialog* self, void*) {
    auto* const block = static_cast<CDownloadDialog*>(
        S3RE_CALL(callee::kOperatorNew, msvc6::Crt_OperatorNew)(logon_status::kDownloadDialogBytes));
    CDownloadDialog* const dialog = block != nullptr ? ConstructDownloadDialog(block, self) : nullptr;
    if (dialog == nullptr) {
        S3RE_CALL(callee::kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpDialog, texts::kLobbyDialogsFile,
                                                                     logon_status::kOutOfMemoryLine);
    }
    const std::uint32_t result =
        self->draw_thread->RunModalDialog(dialog);
    self->Close(result == logon_status::kModalResult2 ? logon_status::kCommandAfterResult2
                                                      : logon_status::kCommandOtherwise);
    if (dialog != nullptr) {
        delete dialog->Element();
    }
}

// Purpose: Reads the player name and password typed into the dialog that
// creates a lobby player account.
std::uint32_t __fastcall CCreatePlayerDialog_GetTexts(CCreatePlayerDialog* self, void*, String* name, String* password) {
    CopyEditText(self->name_edit, name);
    // (The original inlines this assign; the same steps.)
    CopyEditText(self->password_edit, password);
    return 0;  // EAX unused by the caller
}

// Purpose: Forgets the serial number stored in the game's configuration
// (probably after the lobby server rejected it).
void __fastcall Lobby_ClearSerial(CLogonStatusDialog*, void*) {
    String serial;
    serial.allocator = 0;  // uninitialized in the original; never read
    msvc6::detail::Clear(&serial);
    using SetSerialFn = void(__fastcall*)(void*, void*, const String*);
    g_config->SetSerial(&serial);
    msvc6::String_Destroy(&serial, nullptr);
}

// Purpose: Reads the three texts typed into the dialog that creates a lobby
// group: its name, description and password.
std::uint32_t __fastcall CCreateGroupDialog_GetTexts(CCreateGroupDialog* self, void*, String* name, String* description, String* password) {
    CopyEditText(self->name_edit, name);
    CopyEditText(self->description_edit, description);
    CopyEditText(self->password_edit, password);
    return 0;  // EAX unused
}

using GetTextsFn = std::uint32_t(__fastcall*)(CCreatePlayerDialog* self, void* edx, String* name, String* password);
using GetGroupTextsFn = std::uint32_t(__fastcall*)(CCreateGroupDialog* self, void* edx, String* a, String* b, String* c);
using ClearSerialFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using CloseFn = std::uint32_t(__fastcall*)(CLogonStatusDialog* self, void* edx, std::uint32_t command);

S3RE_HOOK(0x0043c460, CCreatePlayerDialog_GetTexts, decltype(&CCreatePlayerDialog_GetTexts), Original_CCreatePlayerDialog_GetTexts,
          CCreatePlayerDialog_GetTexts);
S3RE_HOOK(0x0043e2c0, CCreateGroupDialog_GetTexts, decltype(&CCreateGroupDialog_GetTexts), Original_CCreateGroupDialog_GetTexts,
          CCreateGroupDialog_GetTexts);
S3RE_HOOK(0x0043aa30, CLogonStatusDialog_Close, decltype(&CLogonStatusDialog_Close), Original_CLogonStatusDialog_Close, CLogonStatusDialog_Close);
S3RE_HOOK(0x0043bed0, CLogonStatusDialog_RunDownloadDialog,decltype(&CLogonStatusDialog_RunDownloadDialog), Original_CLogonStatusDialog_RunDownloadDialog,
          CLogonStatusDialog_RunDownloadDialog);
S3RE_HOOK(0x0043abc0, Lobby_ClearSerial, decltype(&Lobby_ClearSerial), Original_Lobby_ClearSerial, Lobby_ClearSerial);

}  // namespace s3re::game::ui
