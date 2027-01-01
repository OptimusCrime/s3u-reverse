// The CD copy protection's loader; its only caller is Menus::CDrawThread::PromptForCD (prompt_for_cd.cpp). The original
// hides it under junk instructions and filler calls without effect (re/picture_code.md); the filler calls are kept.

#include "game/framework/protect_cd.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/clock.h"
#include "system/files.h"
#include "system/program.h"
#include "system/threads.h"
#include "system/version.h"
#include "game/framework/win32_api_idioms.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kPathBytes = 0x104;          // MAX_PATH
constexpr std::uint8_t kFolderFill = 1;              // the temp folder buffer's bytes at first
constexpr std::uint32_t kKeyMask = 0xa42198fau;      // the key is passed xor this
constexpr std::uint32_t kCheckPassed = 0xffcc8c89u;  // the export's answer for a genuine CD
constexpr std::int32_t kCookieFactor = 253;
constexpr std::uint32_t kPlatformNt = 2;           // VER_PLATFORM_WIN32_NT
constexpr std::uint32_t kReadWrite = 0xc0000000u;  // GENERIC_READ | GENERIC_WRITE
constexpr std::uint32_t kCreateAlways = 2;         // CREATE_ALWAYS
constexpr std::uint32_t kTemporaryFile = 0x180;    // FILE_ATTRIBUTE_TEMPORARY | FILE_ATTRIBUTE_NORMAL

using ExportFn = std::uint32_t (*)(const char* marker, std::uint32_t key);

// The obfuscation's filler calls.
void Filler(int rounds) {
    LoadedLibrary(texts::kKernel32DllUpper.c_str());
    LoadedLibrary(texts::kUser32DllUpper.c_str());
    for (int i = 0; i < rounds; ++i) {
        LoadedLibrary(texts::kShell32DllUpper.c_str());
        LoadedLibrary(texts::kGdi32DllUpper.c_str());
        Milliseconds();
    }
}

// Deletes the file, trying until it works.
void DeleteTempFile(const char* name) {
    if (RemoveFile(name) != 0) {
        return;
    }
    do {
        Filler(8);
    } while (RemoveFile(name) == 0);
}

}  // namespace

// The CD copy protection: writes the ProtectCD.dll embedded in the executable to a temporary file, loads it and lets
// its check run; returns the check's cookie when it passed, else 0.
std::int32_t ProtectCD_RunEmbeddedCheck(const char* marker, std::uint32_t key) {
    const std::uint32_t exportOffset = g_protectCdExportOffset.get();
    char folder[kPathBytes];
    char name[kPathBytes];
    std::memset(folder, kFolderFill, sizeof(folder));
    std::memset(name, 0, sizeof(name));

    SystemVersion version{};
    version.bytes = sizeof(version);
    DescribeSystem(&version);
    g_isWindowsNT.get() = version.platform == kPlatformNt ? 1 : 0;

    Filler(13);
    TemporaryFolder(kPathBytes, folder);
    Filler(13);
    if (g_protectCdCookie.get() < 0) {
        CalendarTime now;
        UniversalTime(&now);
        g_protectCdCookie.get() = (static_cast<std::int32_t>(now.weekday) + 1) * kCookieFactor;
    }
    TemporaryFileName(folder, texts::kProtectCdTempPrefix.c_str(), 0, name);
    void* const file = OpenFileHandle(name, kReadWrite, 0, nullptr, kCreateAlways, kTemporaryFile, nullptr);
    Filler(13);
    if (file == nullptr) {
        Filler(11);
        return 0;
    }

    Filler(13);
    std::uint32_t written = 0;
    WriteToFile(file, g_protectCdImage.get(), g_protectCdImageSize.get(), &written, nullptr);
    Filler(11);
    CloseObject(file);
    void* const module = OpenLibrary(name);
    Filler(11);
    if (module == nullptr) {
        Filler(11);
        DeleteTempFile(name);
        Filler(11);
        return 0;
    }
    // (never null for a loaded module, but the original tests it)
    void* const entry = static_cast<std::uint8_t*>(module) + exportOffset;
    if (entry == nullptr) {
        Filler(12);
        CloseLibrary(module);
        Filler(11);
        DeleteTempFile(name);
        Filler(11);
        return 0;
    }

    Filler(13);
    const std::uint32_t result = framework::ProcedureAs<ExportFn>(entry)(marker, key ^ kKeyMask);
    Filler(11);
    Filler(12);
    CloseLibrary(module);
    Filler(11);
    DeleteTempFile(name);
    return result == kCheckPassed ? g_protectCdCookie.get() : 0;
}

S3RE_FUNCTION(0x005b2f70, ProtectCD_RunEmbeddedCheck);

}  // namespace s3re::game
