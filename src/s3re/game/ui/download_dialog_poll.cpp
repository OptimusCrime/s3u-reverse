#include "game/strings.h"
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
#include "registration.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::int32_t kAllVariants = -1;
constexpr std::uint32_t kShowFlag = 1;
constexpr std::uint32_t kDoneCommand = 2;    // PostCommand(2, 0): downloaded
constexpr std::uint32_t kFailedCommand = 1;  // PostCommand(1, 0): after the error message
constexpr std::size_t kLineBytes = 0x400;

// Text ids (CGraphicsData::TextAddress).
constexpr std::uint32_t kTextProgress = 0x90075;         // raw-ok: text ids
constexpr std::uint32_t kTextOf = 0x90076;               // raw-ok
constexpr std::uint32_t kTextUnit = 0x90077;             // raw-ok
constexpr std::uint32_t kTextCannotConnect = 0x900bb;    // raw-ok
constexpr std::uint32_t kTextResponse = 0x900bc;         // raw-ok
constexpr std::uint32_t kTextTimeout = 0x900bd;          // raw-ok
constexpr std::uint32_t kTextConnectionLost = 0x900be;   // raw-ok
constexpr std::uint32_t kTextNameNotResolved = 0x900bf;  // raw-ok
constexpr std::uint32_t kTextModuleNotFound = 0x900f1;   // raw-ok

// WinINet / Win32 error codes (HRESULTs as the FTP thread stores them).
constexpr std::uint32_t kErrorCannotConnect = 0x80072efd;      // ERROR_INTERNET_CANNOT_CONNECT
constexpr std::uint32_t kErrorConnectionReset = 0x80072eff;    // ERROR_INTERNET_CONNECTION_RESET
constexpr std::uint32_t kErrorTimeout2 = 0x80072ee2;           // ERROR_INTERNET_TIMEOUT
constexpr std::uint32_t kErrorLoginFailure = 0x80072eef;       // ERROR_INTERNET_LOGIN_FAILURE
constexpr std::uint32_t kErrorIncorrectPassword = 0x80072eee;  // ERROR_INTERNET_INCORRECT_PASSWORD
constexpr std::uint32_t kErrorIncorrectUser = 0x80072eed;      // ERROR_INTERNET_INCORRECT_USER_NAME
constexpr std::uint32_t kErrorExtended = 0x80072ee3;           // ERROR_INTERNET_EXTENDED_ERROR
constexpr std::uint32_t kErrorFtpDropped = 0x80072f4f;         // ERROR_FTP_DROPPED
constexpr std::uint32_t kErrorModNotFound = 0x8007007e;        // ERROR_MOD_NOT_FOUND

const char* Text(CDownloadDialog* dialog, std::uint32_t id) { return dialog->graphics->TextAddress(id, kAllVariants); }
std::uint32_t Error(CDownloadDialog* dialog) { return dialog->thread->GetError(); }

void SetProgressLine(CDownloadDialog* dialog) {
    const char* unit = Text(dialog, kTextUnit);
    const std::uint32_t total = dialog->shared->patch_offered;  // probably the download's size
    const char* of = Text(dialog, kTextOf);
    const std::uint32_t position = dialog->thread->Position();
    const char* progress = Text(dialog, kTextProgress);
    char line[kLineBytes];
    msvc6::Sprintf(line, texts::kDownloadProgressFormat.c_str(), progress, position, of, total, unit);
    std::string argument = static_cast<const char*>(line);
    dialog->text->SetText(argument);
}

// The error message for the FTP thread's error code.
std::string ErrorMessage(CDownloadDialog* dialog) {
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
            return OrEmpty(Text(dialog, entry.text));
        }
    }
    std::uint32_t text = 0;
    if (Error(dialog) == kErrorIncorrectPassword || Error(dialog) == kErrorIncorrectUser) {
        text = kTextTimeout;
    } else if (Error(dialog) == kErrorExtended) {
        return OrEmpty(Text(dialog, kTextResponse)) + dialog->thread->ResponseText();
    } else if (Error(dialog) == kErrorFtpDropped) {
        text = kTextConnectionLost;
    } else if (Error(dialog) == kErrorModNotFound) {
        text = kTextModuleNotFound;
    } else {
        return dialog->thread->ResponseText();
    }
    return OrEmpty(Text(dialog, text));
}

}  // namespace

// Updates the lobby's update-download dialog: shows the progress and, when the download has ended, closes the dialog
// (on an error after showing a message for it).
void CDownloadDialog::OnPoll(ui::CScreenElement*) {
    std::string message;
    framework::CLock lock{};
    lock.Lock(shared->GetLock());
    SetProgressLine(this);
    if (static_cast<std::uint8_t>(thread->IsDone()) != 0) {
        if (Error(this) == 0) {
            Element()->PostCommand(kDoneCommand, 0u);
        } else {
            message = ErrorMessage(this);
            draw_thread->ShowMessageBox(message, kShowFlag);
            Element()->PostCommand(kFailedCommand, 0u);
        }
    }
    lock.Unlock();
}

S3RE_METHOD(0x0043d1e0, CDownloadDialog::OnPoll);
S3RE_METHOD(0x0043d1a0, CDownloadDialog::Cancel);

// Cancels the download dialog: closes the FTP transfer if it is still open and posts the cancel command to the dialog.
void CDownloadDialog::Cancel(ui::CScreenElement*) {
    if (static_cast<std::uint8_t>(thread->IsDone()) == 0) {
        thread->CloseConnection();
    }
    Element()->PostCommand(1u /* cancel */, 0u);
}

}  // namespace s3re::game
