// The work of the FTP download thread (Dirk\MenuNetThread.cpp, MenuPrivTools.cpp).

#include "game/framework/folded_getters.h"
#include "game/framework/win32_internet.h"
#include "game/framework/win32_throwers.h"
#include "game/framework/win32_internet_layout.h"
#include "game/call.h"
#include "game/net/ftp_thread_layout.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "system/files.h"
#include "system/handles.h"
#include "system/program.h"
#include "system/registry.h"
#include "msvc6/format.h"
#include "system/compiler.h"

#include <cstddef>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace s3re::game {}  // namespace s3re::game
namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uint32_t kKeyAllAccess = kRegistryAllAccess;
constexpr std::uint32_t kThreadPriorityAboveNormal = 1;
constexpr std::uint32_t kFtpPort = 21;
constexpr std::uint32_t kOpenPreconfig = 1;            // the access type passed to Open
constexpr std::uint32_t kFileAttributesNormal = 0x80;  // GetFile's attributes (FILE_ATTRIBUTE_NORMAL)
constexpr std::uint32_t kGetFileFlags = 0x4000002;     // raw-ok: INTERNET_FLAG_RELOAD | FTP_TRANSFER_TYPE_BINARY
constexpr std::uint32_t kLineGetDirectory = 0x6d;      // the VERIFYs' lines in MenuPrivTools.cpp
constexpr std::uint32_t kLineCreateDirectory = 0x79;
constexpr std::uint32_t kLineRestoreDirectory = 0x7c;
constexpr std::size_t kPathBytes = 0x400;

using menus::CFTPThread;

// A failed VERIFY: a system call failed.
[[noreturn]] void VerifyFailed(const GameText& expression, std::uint32_t line) {
    const std::uint32_t error = LastSystemError();
    const std::string location(texts::kEmpty.c_str());
    Win32_ThrowWin32Error(expression.c_str(), texts::kMenuPrivToolsFile.c_str(), line, error, &location);
    S3RE_UNREACHABLE();
}

// The folder in the game's folder, made when it isn't there.
void MakeFolder(const std::string& folder) {
    char saved[kPathBytes];
    if (WorkingFolder(kPathBytes, saved) == 0) {
        VerifyFailed(texts::kVerifyDwRetval, kLineGetDirectory);
    }
    if (SetWorkingFolder(folder.c_str()) == 0 && CreateFolder(folder.c_str(), nullptr) == 0) {
        VerifyFailed(texts::kVerifyBRetval, kLineCreateDirectory);
    }
    if (SetWorkingFolder(saved) == 0) {
        VerifyFailed(texts::kVerifyBRetval, kLineRestoreDirectory);
    }
}

void Connect(CFTPThread* t, const char* user, const char* password) {
    framework::CFTPSession connected =
        Win32_CInternetConnection_FTPConnect(&t->connection, t->host.c_str(), kFtpPort, user, password, 0);
    t->session.Assign(&connected);
    t->session.bytesReceived = connected.bytesReceived;
}

// The number the next patch gets, before looking at the registered ones.
std::int32_t ReadPatchId(framework::CRegistryKey& patches) {
    try {
        return static_cast<std::int32_t>(patches.QueryDword(&g_ftpPatchIdValueName.get()));
    } catch (framework::CHResult* caught) {
        delete caught;
    }
    return 1;
}

// A downloaded patch noted in the registry; the next start installs it
// (CConsoleThread::RunPatches).
void RegisterPatch(const std::string& file, std::uint32_t version) {
    framework::CRegistryKey patches;
    patches.Create(LocalMachineKey(), g_ftpPatchesKeyPath.get().c_str(), nullptr, 0, kKeyAllAccess, nullptr, nullptr);
    const std::int32_t id = std::max(ReadPatchId(patches), static_cast<std::int32_t>(patches.GetSubKeyCount()) + 1);
    patches.SetDword(&g_ftpPatchIdValueName.get(), static_cast<std::uint32_t>(id + 1));
    char name[kPathBytes];
    msvc6::Sprintf(name, texts::kIntFormat.c_str(), id);
    DebugLog(texts::kPatchInstalledLog, id, name);
    framework::CRegistryKey patch;
    patch.Create(patches.GetHandle(), name, nullptr, 0, kKeyAllAccess, nullptr, nullptr);
    patch.SetString(&g_ftpFileNameValueName.get(), file);
    patch.SetDword(&g_ftpInstalledValueName.get(), 0);
    patch.SetDword(&g_ftpVersionValueName.get(), version);
    patch.Close();
    patches.Close();
}

void DownloadFiles(CFTPThread* t) {
    DebugLog(texts::kFtpRunEntered);
    const bool patches = t->owner == 0;  // (otherwise the lobby's banner)
    const std::string folder =
        g_gameFolder.get() + (patches ? texts::kPatchesFolderName : texts::kBannerFolderName).c_str();
    MakeFolder(folder);
    Win32_CInternetConnection_Open(&t->connection, texts::kSiedler3Agent.c_str(), kOpenPreconfig, nullptr, nullptr, 0);
    DebugLog(texts::kFtpConnectionEstablished);
    DebugLog(texts::kFtpConnecting, t->host.c_str());
    if (t->host == texts::kFtpPatchServer.c_str()) {
        DebugLog(texts::kFtpUsingPassword);
        Connect(t, texts::kFtpPatchUser.c_str(), texts::kFtpPatchPassword.c_str());
    } else {
        Connect(t, nullptr, nullptr);
    }
    DebugLog(texts::kFtpSessionOpened);
    for (std::uint32_t i = 0; i < t->files.size(); ++i) {
        t->progress += CFTPSession_BytesReceived(&t->session);
        const std::string file = patches ? t->files[i] : std::string(texts::kBannerFileName.c_str());
        const std::string local = folder + texts::kBackslash.c_str() + file;
        const std::string remote = t->path + t->files[i];
        t->session.GetFile(remote.c_str(), local.c_str(), 0, kFileAttributesNormal, kGetFileFlags);
        DebugLog(texts::kFtpFileReceived);
        if (patches) {
            RegisterPatch(file, t->versions.At(static_cast<std::int32_t>(i)));
        }
    }
    t->session.Close();
    t->connection.Close();
}

}  // namespace

// The thread that downloads patches or the lobby's banner from an FTP server; an error ends it and is kept for the
// dialog.
std::uint32_t CFTPThread::Main() {
    SetPriority(kThreadPriorityAboveNormal);
    try {
        DownloadFiles(this);
    } catch (framework::CHResult* caught) {
        error = caught->GetCode();
        status = caught->location.empty() ? caught->Describe() : caught->location;
        delete caught;
    }
    done = 1;
    return 0;
}

S3RE_METHOD(0x00465520, CFTPThread::Main);

}  // namespace s3re::game
