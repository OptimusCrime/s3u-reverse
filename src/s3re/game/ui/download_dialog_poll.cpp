// CDownloadDialog::OnPoll (0x0043d1e0, was Lobby_sub_43d1e0)
// (Dirk\LobbyDialogs.cpp; r18-part1).
//
// (sender) ret 4, thiscall; the dialog's poll while the lobby downloads an
// update by FTP. Fields: +0x04 vbptr (the element), +0xc0 the menu thread,
// +0xc4 the shared menu data (CMenuSharedData), +0xc8 CGraphicsData, +0xcc
// the FTP thread, +0xd0 the progress line (a CStaticText*).
// - Under the shared data's lock (CMenuSharedData::GetLock 0x4672d0,
//   Win32::CLock 0x60da00 / ~CLock 0x60da20, a local): the progress line
//   sprintf(buffer, "%s %i %s %i %s", text 0x90075, the FTP position
//   (Menu_FtpPosition 0x4653a0), text 0x90076, the shared data's +0x2d8,
//   text 0x90077) (texts through CGraphicsData::TextAddress 0x5faaa0, -1;
//   asked in the order 0x90077, 0x90076, position, 0x90075) is set
//   (CStaticText::SetText 0x41c810 with a string by value: emptied, then a
//   copy of the buffer through string(const char*, alloc) 0x407a50 and
//   string(x, 0, -1, alloc) 0x4078a0, assign(x, 0, npos) 0x401d60).
// - When the transfer has ended (Menu_FtpByte8C 0x4653c0, AL): error code
//   0 (GetMemberDword90 0x412360 on the FTP thread; called again for every
//   comparison) -> PostCommand(2, 0) 0x416140 to the element. Otherwise a
//   message by code: 0x80072efd and 0x80072eef text 0x900bb, 0x80072eff
//   text 0x900be, 0x80072ee2 text 0x900bf (each copied through a local
//   emptied by _Tidy(false) and assign(s, n) 0x4021c0); 0x80072eee and
//   0x80072eed text 0x900bd, 0x80072f4f text 0x900be, 0x8007007e text
//   0x900f1 (each through string(const char*, alloc)); a missing text: ""
//   (assign(s, n)). 0x80072ee3: text 0x900bc + the FTP response
//   (Menu_FtpResponseText 0x4653f0 into a local; operator+(const char*,
//   const string&) 0x43d8e0); other codes: the FTP response alone. The
//   message is shown (ShowMessageBox 0x496d50 (&text, 1) on the menu
//   thread), then PostCommand(1, 0).
// - The lock released; the message destroyed (erase(0, npos) 0x407b10,
//   _Tidy(true) 0x402170, whose EAX is the function's).
// The allocator bytes of the locals and the argument are uninitialized
// stack bytes in the original (0 in ours), never read; the argument's
// padding bytes are the original's leftover sprintf arguments (never read).

#include "game/globals.h"
#include "game/net/ftp_thread_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/texts.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
// msvc6/string.cpp
String* __fastcall String_ConcatCharsLeft2(String* self, const char* left, const String* right);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config_fields.cpp
// framework/win32_locks.cpp
// graphics/graphics_helpers.cpp
const char* __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// net/menu_net_thread_lists.cpp
msvc6::String* __fastcall Menu_FtpResponseText(s3re::game::menus::CFTPThread* self, void*, msvc6::String* result);
// net/menu_shared_data.cpp
// net/net_small.cpp
std::uint8_t __fastcall Menu_FtpByte8C(menus::CFTPThread* self, void*);
std::uint32_t __fastcall Menu_FtpPosition(s3re::game::menus::CFTPThread* self, void*);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, const msvc6::String* a, std::uint32_t c);
// ui/ui_group_children.cpp
// ui/ui_static_text.cpp
void __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

namespace {

using msvc6::String;

constexpr std::uintptr_t kGetLock = 0x004672d0;         // CMenuSharedData::GetLock (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060da00;   // Win32::CLock::CLock (ours)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;     // Win32::CLock::~CLock (ours)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;     // CGraphicsData::TextAddress (ours)
constexpr std::uintptr_t kFtpPosition = 0x004653a0;     // Menu_FtpPosition (ours)
constexpr std::uintptr_t kFtpEnded = 0x004653c0;        // Menu_FtpByte8C (ours, AL)
constexpr std::uintptr_t kFtpError = 0x00412360;        // GetMemberDword90 (ours)
constexpr std::uintptr_t kFtpResponse = 0x004653f0;     // Menu_FtpResponseText(result) (ours)
constexpr std::uintptr_t kStaticSetText = 0x0041c810;   // CStaticText::SetText(string by value) (ours)
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;  // Menus::CDrawThread::ShowMessageBox (ours)
constexpr std::uintptr_t kPostCommand = 0x00416140;     // CScreenElement::PostCommand (ours)
constexpr std::uintptr_t kConcatLeft = 0x0043d8e0;      // operator+(const char*, const string&) (ours)
constexpr std::int32_t kAllVariants = -1;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kShowFlag = 1;
constexpr std::uint32_t kDoneCommand = 2;    // PostCommand(2, 0): downloaded
constexpr std::uint32_t kFailedCommand = 1;  // PostCommand(1, 0): after the error message
constexpr std::size_t kLineBytes = 0x400;
constexpr std::uint8_t kAllocator = 0;  // uninitialized stack bytes in the original
const std::uint8_t kAllocatorByte = kAllocator;

// Text ids (CGraphicsData::TextAddress).
constexpr std::uint32_t kTextProgress = 0x90075;  // raw-ok: text ids
constexpr std::uint32_t kTextOf = 0x90076;        // raw-ok
constexpr std::uint32_t kTextUnit = 0x90077;      // raw-ok
constexpr std::uint32_t kTextCannotConnect = 0x900bb;  // raw-ok
constexpr std::uint32_t kTextResponse = 0x900bc;       // raw-ok
constexpr std::uint32_t kTextTimeout = 0x900bd;        // raw-ok
constexpr std::uint32_t kTextConnectionLost = 0x900be; // raw-ok
constexpr std::uint32_t kTextNameNotResolved = 0x900bf;  // raw-ok
constexpr std::uint32_t kTextModuleNotFound = 0x900f1;   // raw-ok

// WinINet / Win32 error codes (HRESULTs as the FTP thread stores them).
constexpr std::uint32_t kErrorCannotConnect = 0x80072efd;     // ERROR_INTERNET_CANNOT_CONNECT
constexpr std::uint32_t kErrorConnectionReset = 0x80072eff;   // ERROR_INTERNET_CONNECTION_RESET
constexpr std::uint32_t kErrorTimeout2 = 0x80072ee2;          // ERROR_INTERNET_TIMEOUT
constexpr std::uint32_t kErrorLoginFailure = 0x80072eef;      // ERROR_INTERNET_LOGIN_FAILURE
constexpr std::uint32_t kErrorIncorrectPassword = 0x80072eee; // ERROR_INTERNET_INCORRECT_PASSWORD
constexpr std::uint32_t kErrorIncorrectUser = 0x80072eed;     // ERROR_INTERNET_INCORRECT_USER_NAME
constexpr std::uint32_t kErrorExtended = 0x80072ee3;          // ERROR_INTERNET_EXTENDED_ERROR
constexpr std::uint32_t kErrorFtpDropped = 0x80072f4f;        // ERROR_FTP_DROPPED
constexpr std::uint32_t kErrorModNotFound = 0x8007007e;       // ERROR_MOD_NOT_FOUND

void Tidy(String* s, std::uint32_t built) { s->Tidy(built); }
void Empty(String* s) {
    s->allocator = kAllocator;
    Tidy(s, 0);
}
const char* Text(CDownloadDialog* dialog, std::uint32_t id) {
    return dialog->graphics->TextAddress(id, kAllVariants);
}
std::uint32_t Error(CDownloadDialog* dialog) {
    return dialog->thread->GetError();
}

void SetProgressLine(CDownloadDialog* dialog) {
    const char* unit = Text(dialog, kTextUnit);
    const std::uint32_t total = dialog->shared->patch_offered;  // probably the download's size
    const char* of = Text(dialog, kTextOf);
    const std::uint32_t position = dialog->thread->Position();
    const char* progress = Text(dialog, kTextProgress);
    char line[kLineBytes];
    msvc6::Sprintf(line, texts::kDownloadProgressFormat.c_str(), progress,
                                                          position, of, total, unit);
    String argument;
    Empty(&argument);
    String first;
    first.FromText(static_cast<const char*>(line),
                      &kAllocatorByte);
    String second;
    second.FromSubstr(static_cast<const String*>(&first), 0u, kAll, &kAllocatorByte);
    argument.AssignSubstr(static_cast<const String*>(&second), 0u, msvc6::detail::Npos());
    Tidy(&second, 1);
    Tidy(&first, 1);
    S3RE_CALL(kStaticSetText, CStaticText_SetText)(dialog->text, nullptr, argument);
}

// The text `id` into `message` through a local made with assign(s, n).
void AssignThroughChars(String* message, const char* text) {
    String local;
    Empty(&local);
    local.AssignChars(text, msvc6::detail::Length(text));
    message->AssignSubstr(static_cast<const String*>(&local), 0u, msvc6::detail::Npos());
    Tidy(&local, 1);
}

// The text `id` into `message` through a constructed local.
void AssignThroughConstruct(String* message, const char* text) {
    String local;
    local.FromText(text, &kAllocatorByte);
    message->AssignSubstr(static_cast<const String*>(&local), 0u, msvc6::detail::Npos());
    Tidy(&local, 1);
}

void AssignEmpty(String* message) {
    const char* empty = texts::kEmpty.c_str();
    message->AssignChars(empty, msvc6::detail::Length(empty));
}

void EraseAndTidy(String* s) {
    s->Erase(0u, msvc6::detail::Npos());
    Tidy(s, 1);
}

// The error message for the FTP thread's error code into `message`.
void BuildErrorMessage(CDownloadDialog* dialog, String* message) {
    struct ByChars {
        std::uint32_t code;
        std::uint32_t text;
    };
    static constexpr ByChars kByChars[] = {{kErrorCannotConnect, kTextCannotConnect},
                                           {kErrorConnectionReset, kTextConnectionLost},
                                           {kErrorTimeout2, kTextNameNotResolved},
                                           {kErrorLoginFailure, kTextCannotConnect}};
    for (const ByChars& entry : kByChars) {
        if (Error(dialog) == entry.code) {
            const char* text = Text(dialog, entry.text);
            if (text == nullptr) {
                AssignEmpty(message);
            } else {
                AssignThroughChars(message, text);
            }
            return;
        }
    }
    std::uint32_t constructed = 0;
    if (Error(dialog) == kErrorIncorrectPassword || Error(dialog) == kErrorIncorrectUser) {
        constructed = kTextTimeout;
    } else if (Error(dialog) == kErrorExtended) {
        String response;
        String* text = dialog->thread->ResponseText(&response);
        const char* prefix = Text(dialog, kTextResponse);
        String joined;
        S3RE_CALL(kConcatLeft, msvc6::String_ConcatCharsLeft2)(&joined, prefix, text);
        message->AssignSubstr(static_cast<const String*>(&joined), 0u, msvc6::detail::Npos());
        EraseAndTidy(&joined);
        EraseAndTidy(&response);
        return;
    } else if (Error(dialog) == kErrorFtpDropped) {
        constructed = kTextConnectionLost;
    } else if (Error(dialog) == kErrorModNotFound) {
        constructed = kTextModuleNotFound;
    } else {
        String response;
        String* text = dialog->thread->ResponseText(&response);
        message->AssignSubstr(static_cast<const String*>(text), 0u, msvc6::detail::Npos());
        EraseAndTidy(&response);
        return;
    }
    const char* text = Text(dialog, constructed);
    if (text == nullptr) {
        AssignEmpty(message);
    } else {
        AssignThroughConstruct(message, text);
    }
}

}  // namespace

// Purpose: Updates the lobby's update-download dialog: shows the progress
// and, when the download has ended, closes the dialog (on an error after
// showing a message for it).
std::uint32_t __fastcall CDownloadDialog_OnPoll(CDownloadDialog* dialog, void*, std::uintptr_t) {
    String message;
    Empty(&message);
    framework::CLock lock{};
    lock.Lock(dialog->shared->GetLock());
    SetProgressLine(dialog);
    if (static_cast<std::uint8_t>(dialog->thread->IsDone()) != 0) {
        if (Error(dialog) == 0) {
            dialog->Element()->PostCommand(kDoneCommand, 0u);
        } else {
            BuildErrorMessage(dialog, &message);
            dialog->draw_thread
                ->ShowMessageBox(&message, kShowFlag);
            dialog->Element()->PostCommand(kFailedCommand, 0u);
        }
    }
    lock.Unlock();
    message.Erase(0u, msvc6::detail::Npos());
    message.Tidy(1);
    return 0;  // the original leaves _Tidy's EAX; the only caller, CControl::OnTimer, ignores it
}

using PollFn = std::uint32_t(__fastcall*)(CDownloadDialog* self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x0043d1e0, CDownloadDialog_OnPoll, decltype(&CDownloadDialog_OnPoll), Original_CDownloadDialog_OnPoll, CDownloadDialog_OnPoll);

}  // namespace s3re::game
