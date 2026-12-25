// --ftp-dir DIR (S3RE_FTP_DIR): keeps the lobby's FTP downloads out of the
// game folder, for the FTP checks (tools/check_lobby.py --banner / --patch,
// docs/tools/runtime_checks.md "FTP runs").
//
// Tooling, not a reimplementation; installed when the DLL loads, also in
// original mode, and it changes only S3.EXE's import address table, so the
// original's code and ours go through the same wrappers.
//
// The lobby downloads to <game folder>Patches\<file> (patches, the download
// dialog) and <game folder>Banner\Banner.png (the lobby banner), both by
// Menus::priv::CFTPThread::Main 0x465520: SetCurrentDirectoryA(folder) to
// see whether the folder exists, CreateDirectoryA(folder) if not, then
// Win32::CFTPSession::GetFile 0x619140 -> wininet's FtpGetFileA(remote,
// folder + "\" + file). The banner is read back by CLobbyDialog::LoadBanner
// 0x4489d0 through PaintLib's CFileSource::Open 0x5a9c60: CreateFileA.
// The wrappers here rewrite every such path that starts with
// <game folder>Banner or <game folder>Patches to DIR\Banner or DIR\Patches:
//   - S3.EXE's imports CreateFileA, CreateDirectoryA, SetCurrentDirectoryA;
//   - FtpGetFileA, which the game takes from wininet.dll with GetProcAddress
//     (Win32::priv::CWininetLoader 0x6182c0): the GetProcAddress import
//     hands out our wrapper for that name.
// Downloaded patches are registered by CFTPThread::Main under
// HKLM\...\Patches\<n> and run by the game at its next start or exit
// (CConsoleThread::RunPatches 0x407c30, Update.exe). So the RegCreateKeyExA
// import refuses (ERROR_ACCESS_DENIED, nothing opened or written) the
// patch key on a thread that has downloaded into Patches: the thread's
// Win32::CRegistryKey::Create throws, CFTPThread::Main's catch stores the
// error, and the download dialog reports it. Nothing downloaded is ever
// registered or run.
//
// The world's debug dumps d:\*.dmp (CGameData::DumpTableToFile 0x4ff6d0, the
// C runtime's fopen -> CreateFileA) go to DIR\*.dmp (--desync-test).
//
// Every redirected call is logged as "ftp-redirect: ..." with the path
// relative to the redirected folder (the same text for the original and
// ours, whatever DIR is).

#include "tooling/ftp_redirect.h"

#include "game/globals.h"
#include "host/host_mode.h"
#include "log.h"
#include "msvc6/string.h"
#include "system/registry.h"

#include <windows.h>

#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::tooling {

namespace {

using game::CreateDirectoryAImport;
using game::CreateFileAImport;
using game::GetProcAddressImport;
using game::RegCreateKeyExAImport;
using game::SetCurrentDirectoryAImport;

using FtpGetFileAFn = BOOL(__stdcall*)(void* connection, const char* remote, const char* local, BOOL failIfExists,
                                       DWORD attributes, DWORD flags, DWORD_PTR context);

std::string g_dir;  // DIR, without a trailing backslash
CreateFileAImport g_realCreateFile = nullptr;
CreateDirectoryAImport g_realCreateDirectory = nullptr;
SetCurrentDirectoryAImport g_realSetCurrentDirectory = nullptr;
GetProcAddressImport g_realGetProcAddress = nullptr;
RegCreateKeyExAImport g_realRegCreateKey = nullptr;
FtpGetFileAFn g_realFtpGetFile = nullptr;
volatile LONG g_patchThread = 0;  // the thread that downloaded into Patches

constexpr const char* kFolders[] = {"Banner", "Patches"};

std::string GameFolder() {
    const msvc6::String& folder = game::g_gameFolder.get();
    return folder.ptr != nullptr ? std::string(folder.ptr, folder.len) : std::string();
}

bool StartsWithNoCase(const char* text, const std::string& prefix) {
    return _strnicmp(text, prefix.c_str(), prefix.size()) == 0;
}

// The redirected path for <game folder>Banner... / <game folder>Patches...
// (the folder itself or something in it); empty for any other path.
// `relative` gets "Banner\..." for the log.
std::string Redirected(const char* path, std::string* relative) {
    if (path == nullptr || g_dir.empty()) {
        return {};
    }
    constexpr std::size_t kDriveLength = 3, kDumpExtensionLength = 4;
    const std::size_t length = std::strlen(path);
    if (length > kDriveLength + kDumpExtensionLength && _strnicmp(path, "d:\\", kDriveLength) == 0 &&
        _stricmp(path + length - kDumpExtensionLength, ".dmp") == 0 && std::strchr(path + kDriveLength, '\\') == nullptr) {
        *relative = path + kDriveLength;
        return RedirectedDump(*relative);
    }
    const std::string game = GameFolder();
    if (game.empty() || !StartsWithNoCase(path, game)) {
        return {};
    }
    const char* rest = path + game.size();
    for (const char* folder : kFolders) {
        const std::size_t n = std::strlen(folder);
        if (_strnicmp(rest, folder, n) == 0 && (rest[n] == '\0' || rest[n] == '\\' || rest[n] == '/')) {
            *relative = rest;
            return g_dir + "\\" + rest;
        }
    }
    return {};
}

}  // namespace

// Without S3.EXE's code (host mode, the direct build) the C runtime's fopen is
// the system's and does not come through the import table.
bool RedirectsDumps() { return g_realCreateFile != nullptr && !host::Active(); }

std::string RedirectedDump(const std::string& name) { return g_dir + "\\" + name; }

namespace {

HANDLE __stdcall RedirectCreateFile(const char* name, std::uint32_t access, std::uint32_t share, void* security,
                                    std::uint32_t disposition, std::uint32_t flags, void* templateFile) {
    std::string relative;
    const std::string target = Redirected(name, &relative);
    HANDLE result = g_realCreateFile(target.empty() ? name : target.c_str(), access, share, security, disposition,
                                     flags, templateFile);
    if (!target.empty()) {
        const DWORD error = GetLastError();
        S3RE_LOG("ftp-redirect: CreateFileA %s (access 0x%x, disposition %u): %s %lu", relative.c_str(), access,
                 disposition, result == INVALID_HANDLE_VALUE ? "error" : "opened",
                 result == INVALID_HANDLE_VALUE ? error : 0ul);
        SetLastError(error);
    }
    return result;
}

int __stdcall RedirectCreateDirectory(const char* path, void* security) {
    std::string relative;
    const std::string target = Redirected(path, &relative);
    const int result = g_realCreateDirectory(target.empty() ? path : target.c_str(), security);
    if (!target.empty()) {
        const DWORD error = GetLastError();
        S3RE_LOG("ftp-redirect: CreateDirectoryA %s: %d (error %lu)", relative.c_str(), result, result ? 0ul : error);
        SetLastError(error);
    }
    return result;
}

int __stdcall RedirectSetCurrentDirectory(const char* path) {
    std::string relative;
    const std::string target = Redirected(path, &relative);
    const int result = g_realSetCurrentDirectory(target.empty() ? path : target.c_str());
    if (!target.empty()) {
        const DWORD error = GetLastError();
        S3RE_LOG("ftp-redirect: SetCurrentDirectoryA %s: %d", relative.c_str(), result);
        SetLastError(error);
    }
    return result;
}

BOOL __stdcall RedirectFtpGetFile(void* connection, const char* remote, const char* local, BOOL failIfExists,
                                  DWORD attributes, DWORD flags, DWORD_PTR context) {
    std::string relative;
    const std::string target = Redirected(local, &relative);
    if (target.empty()) {
        // Never into the game folder: anything else is refused.
        S3RE_LOG("ftp-redirect: FtpGetFileA %s to an unexpected local path; refused", remote ? remote : "(null)");
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    if (_strnicmp(relative.c_str(), "Patches", 7) == 0) {
        InterlockedExchange(&g_patchThread, static_cast<LONG>(GetCurrentThreadId()));
    }
    const BOOL result = g_realFtpGetFile(connection, remote, target.c_str(), failIfExists, attributes, flags, context);
    const DWORD error = GetLastError();
    S3RE_LOG("ftp-redirect: FtpGetFileA %s -> %s (fail if exists %d, attributes 0x%lx, flags 0x%lx): %d (error %lu)",
             remote ? remote : "(null)", relative.c_str(), failIfExists, attributes, flags, result,
             result ? 0ul : error);
    SetLastError(error);
    return result;
}

void* __stdcall RedirectGetProcAddress(void* module, const char* name) {
    void* result = g_realGetProcAddress(module, name);
    if (result != nullptr && (reinterpret_cast<std::uintptr_t>(name) >> 16) != 0 &&
        std::strcmp(name, "FtpGetFileA") == 0) {
        g_realFtpGetFile = reinterpret_cast<FtpGetFileAFn>(result);
        S3RE_LOG("ftp-redirect: FtpGetFileA wrapped");
        return reinterpret_cast<void*>(&RedirectFtpGetFile);
    }
    return result;
}

std::int32_t __stdcall RedirectRegCreateKey(RegistryKeyHandle key, const char* subKey, std::uint32_t reserved,
                                            const char* keyClass, std::uint32_t options, std::uint32_t sam,
                                            const void* security, RegistryKeyHandle* result,
                                            std::uint32_t* disposition) {
    const LONG patchThread = g_patchThread;
    if (patchThread != 0 && static_cast<DWORD>(patchThread) == GetCurrentThreadId() && subKey != nullptr) {
        const msvc6::String& patches = game::g_ftpPatchesKeyPath.get();
        const std::string patchKey = patches.ptr != nullptr ? std::string(patches.ptr, patches.len) : std::string();
        if (!patchKey.empty() && _stricmp(subKey, patchKey.c_str()) == 0) {
            S3RE_LOG("ftp-redirect: RegCreateKeyExA of the patch key %s refused (the download is never "
                     "registered, so the game never runs it)",
                     subKey);
            return ERROR_ACCESS_DENIED;
        }
    }
    return g_realRegCreateKey(key, subKey, reserved, keyClass, options, sam, security, result, disposition);
}

template <typename T>
T SwapImport(T& slot, T value) {
    DWORD old = 0;
    VirtualProtect(&slot, sizeof(value), PAGE_READWRITE, &old);
    const T previous = slot;
    slot = value;
    VirtualProtect(&slot, sizeof(value), old, &old);
    return previous;
}

}  // namespace

void InstallFtpRedirect() {
    char dir[MAX_PATH] = {};
    const DWORD length = GetEnvironmentVariableA("S3RE_FTP_DIR", dir, sizeof(dir));
    if (length == 0 || length >= sizeof(dir)) {
        return;
    }
    g_dir.assign(dir, length);
    while (!g_dir.empty() && (g_dir.back() == '\\' || g_dir.back() == '/')) {
        g_dir.pop_back();
    }
    if (g_dir.empty()) {
        return;
    }
    g_realCreateFile = SwapImport<CreateFileAImport>(game::g_importCreateFileA, &RedirectCreateFile);
    g_realCreateDirectory =
        SwapImport<CreateDirectoryAImport>(game::g_importCreateDirectoryA, &RedirectCreateDirectory);
    g_realSetCurrentDirectory =
        SwapImport<SetCurrentDirectoryAImport>(game::g_importSetCurrentDirectoryA, &RedirectSetCurrentDirectory);
    g_realGetProcAddress = SwapImport<GetProcAddressImport>(game::g_importGetProcAddress, &RedirectGetProcAddress);
    g_realRegCreateKey = SwapImport<RegCreateKeyExAImport>(game::g_importRegCreateKeyExA, &RedirectRegCreateKey);
    S3RE_LOG("ftp-redirect: the game folder's Banner and Patches folders are redirected (S3RE_FTP_DIR); "
             "patch registration is refused");
}

}  // namespace s3re::tooling
