// Menus::priv::CFTPThread::Main (0x00465520; Dirk\MenuNetThread.cpp, the
// VERIFYs name Dirk\MenuPrivTools.cpp; r21-part1; was Menu_sub_465520, with
// its false start 0x465e2d, the code after the inner catch). The thread
// body of the FTP download thread (vtable slot 5 of its Win32::CThread
// part, reached through the thunk 0x466220): thiscall on the CThread part
// (the object - 0xa8 is the CFTPThread, layout in ftp_thread_construct.cpp);
// EAX = 0.
//
//   Locals: CRegistryKey patches (0x616430) and patch; strings folder and
//   file (EH states 0..3). SetPriority(1) 0x60e9d0 on the CThread base.
//   try {                                                (states 4..47)
//     DebugLog("FTP: Run entered");
//     GetCurrentDirectoryA(0x400, saved) VERIFY(dwRetval != 0) (line 0x6d);
//     folder = g_gameFolder + (owner == 0 ? "Patches" : "Banner")
//     (0x401c70, the temporary erased 0x407b10 and freed);
//     unless SetCurrentDirectoryA(folder): VERIFY(CreateDirectoryA(folder,
//     0)) (bRetval, line 0x79); VERIFY(SetCurrentDirectoryA(saved)) (line
//     0x7c);
//     connection (+8).Open("Siedler3", 1, 0, 0, 0) 0x618a90; DebugLogs;
//     host == the patch server (compare 0x40a0e0): DebugLog, FTPConnect
//     0x618cf0 (host, 21, the server's user and password, 0), else
//     FTPConnect(host, 21, 0, 0, 0), both into a temporary: session (+0x18)
//     = it (0x6187c0), session +0x10 = its +0x10, ~CInternetHandle 0x618560;
//     DebugLog("FTP: Session opened");
//     for i < files.length (+0x64, unsigned):
//       progress (+0x88) += session +0x10 (0x49f4d0);
//       file = owner == 0 ? files[i] (IndexCheck 0x428c80) : "Banner.png";
//       a log text "FTP: FTPing from " + path + files[i] + " to " +
//       g_gameFolder + folder + "\" + file, built (0x408e50, 0x4077f0,
//       0x401c70) and dropped (the release DebugLog is gone);
//       session.GetFile(path + files[i], folder + "\" + file, 0, 0x80,
//       0x4000002) 0x619140; the temporaries erased and freed;
//       DebugLog("FTP: File received");
//       owner == 0: patches.Create(HKLM, g_ftpPatchesKeyPath, nullptr, 0,
//       KEY_ALL_ACCESS, nullptr, nullptr) 0x6164a0; id = 1; try { id =
//       patches.QueryDword("PatchId") 0x617c40 } catch (CHResult* e) {
//       delete e } (state 46); count = GetSubKeyCount 0x6171f0 + 1, id =
//       max(id, count) (signed); patches "PatchId" = id + 1 (0x618000);
//       name = sprintf("%i", id); DebugLog("PATCH: File installed in
//       registry with key %i, %s"); patch.Create(patches' HKEY 0x618250,
//       name, nullptr, 0, KEY_ALL_ACCESS, nullptr, nullptr); patch "FileName" =
//       string(file.c_str(), -1) (SetString 0x617eb0, by value),
//       "Installed" = 0, "Version" = sizes[i] (IndexCheck 0x428ee0);
//       Close 0x616b20 both;
//     session.Close(), connection.Close() 0x618580.
//   } catch (Win32::CHResult* e) {                       (states 48..54)
//     error (+0x90) = e +0x18 (0x613900); status (+0x94) = e's message
//     (0x613910) unless it is "", then e->Describe (slot 1); delete e
//     (slot 0 with 1).
//   }
//   done (+0x8c) = 1; file erased (0x407b10) and freed; folder erased
//   (inlined) and freed; ~CRegistryKey 0x616490 both.
// The VERIFYs: location = string("") through two temporaries, then
// ThrowWin32Error 0x610de0 (expression, file, line, GetLastError(),
// &location); the unwind destroys the location when the matching bit of a
// frame flag word is set.
// Unwinding (funcinfo 0x675320, 57 states): the temporaries as the map
// gives them (~string 0x401b60, _Tidy_free 0x401d20, the temporary session
// 0x464de0), mirrored with a state variable; the locals with __finally.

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
#include "msvc6/string.h"
#include "system/files.h"
#include "system/handles.h"
#include "system/program.h"
#include "system/registry.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "msvc6/format.h"
#include "system/compiler.h"

#include <cstddef>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>

// Our replacements called here.
// The functions called here.
namespace s3re::msvc6 {
void JmpThunk_464de0();  // 0x464de0
}  // namespace s3re::msvc6

namespace s3re::game {
framework::CFTPSession Win32_CInternetConnection_FTPConnect(s3re::game::framework::CInternetHandle* self, const char* server,
                                                      std::uint32_t port, const char* user, const char* password,
                                                      std::uint32_t flags);  // game/framework/win32_internet.cpp
std::uint32_t Win32_CInternetConnection_Open(s3re::game::framework::CInternetHandle* self, const char* agent,
                                             std::uint32_t accessType, const char* proxy,
                                             const char* proxyBypass,
                                             std::uint32_t flags);  // game/framework/win32_internet.cpp
std::uint32_t CFTPSession_BytesReceived(const framework::CFTPSession* self);                  // game/framework/folded_getters.cpp
::s3re::msvc6::String* GetMemberString1c(
    const framework::CHResult* self, ::s3re::msvc6::String* result);  // game/framework/win32_exception_copies.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
}  // namespace s3re::msvc6
namespace s3re::game {
void Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                           const ::s3re::msvc6::String* location);  // game/framework/win32_throwers.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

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


// The test fakes see a CFTPSession by value as its five dwords.
using menus::CFTPThread;

const char* CStr(const String& s) { return msvc6::detail::CStr(&s); }

// The original's VERIFY: a Windows function failed.
[[noreturn]] void VerifyFailed(const GameText& expression, std::uint32_t line) {
    const std::uint32_t error = LastSystemError();
    const String location(texts::kEmpty.c_str());
    Win32_ThrowWin32Error(expression.c_str(), texts::kMenuPrivToolsFile.c_str(), line, error, &location);
    S3RE_UNREACHABLE();
}

// The folder in the game's folder, made when it isn't there.
void MakeFolder(const String& folder) {
    char saved[kPathBytes];
    if (WorkingFolder(kPathBytes, saved) == 0) {
        VerifyFailed(texts::kVerifyDwRetval, kLineGetDirectory);
    }
    if (SetWorkingFolder(CStr(folder)) == 0 && CreateFolder(CStr(folder), nullptr) == 0) {
        VerifyFailed(texts::kVerifyBRetval, kLineCreateDirectory);
    }
    if (SetWorkingFolder(saved) == 0) {
        VerifyFailed(texts::kVerifyBRetval, kLineRestoreDirectory);
    }
}

void Connect(CFTPThread* t, const char* user, const char* password) {
    framework::CFTPSession connected =
        Win32_CInternetConnection_FTPConnect(&t->connection, CStr(t->host), kFtpPort, user, password, 0);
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
void RegisterPatch(const String& file, std::uint32_t version) {
    framework::CRegistryKey patches;
    patches.Create(LocalMachineKey(), CStr(g_ftpPatchesKeyPath.get()), nullptr, 0, kKeyAllAccess, nullptr, nullptr);
    const std::int32_t id =
        std::max(ReadPatchId(patches), static_cast<std::int32_t>(patches.GetSubKeyCount()) + 1);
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
    const String folder = g_gameFolder.get() + (patches ? texts::kPatchesFolderName : texts::kBannerFolderName).c_str();
    MakeFolder(folder);
    Win32_CInternetConnection_Open(&t->connection, texts::kSiedler3Agent.c_str(),
                                   kOpenPreconfig, nullptr, nullptr, 0);
    DebugLog(texts::kFtpConnectionEstablished);
    DebugLog(texts::kFtpConnecting, CStr(t->host));
    if (t->host.CompareText(texts::kFtpPatchServer.c_str()) == 0) {
        DebugLog(texts::kFtpUsingPassword);
        Connect(t, texts::kFtpPatchUser.c_str(), texts::kFtpPatchPassword.c_str());
    } else {
        Connect(t, nullptr, nullptr);
    }
    DebugLog(texts::kFtpSessionOpened);
    for (std::uint32_t i = 0; i < t->files.length; ++i) {
        t->progress += CFTPSession_BytesReceived(&t->session);
        const String file = patches ? t->files[i] : String(texts::kBannerFileName.c_str());
        const String local = folder + texts::kBackslash.c_str() + file;
        const String remote = t->path + t->files[i];
        t->session.GetFile(CStr(remote), CStr(local), 0, kFileAttributesNormal, kGetFileFlags);
        DebugLog(texts::kFtpFileReceived);
        if (patches) {
            RegisterPatch(file, t->versions.Checked(static_cast<std::int32_t>(i)));
        }
    }
    t->session.Close();
    t->connection.Close();
}

}  // namespace

// Purpose: The thread that downloads patches or the lobby's banner from an
// FTP server; an error ends it and is kept for the dialog.
std::uint32_t CFTPThread::Main() {
    SetPriority(kThreadPriorityAboveNormal);
    try {
        DownloadFiles(this);
    } catch (framework::CHResult* caught) {
        error = caught->GetCode();
        String message;
        GetMemberString1c(caught, &message);
        if (message.CompareText(texts::kEmpty.c_str()) == 0) {
            caught->Describe(&message);
        }
        status = message;
        delete caught;
    }
    done = 1;
    return 0;
}

S3RE_METHOD(0x00465520, CFTPThread::Main);

}  // namespace s3re::game
