// ProtectCD_RunEmbeddedCheck (0x005b2f70; s5): the CD copy protection's
// loader. stdcall (const char* marker, int key) ret 8 -> the check's cookie
// or 0. Its only caller is Menus::CDrawThread::PromptForCD 0x497040
// (prompt_for_cd.cpp: marker g_amazonsCdMarker or "", key 0x95; "CHECK.2").
//
// The original is filled with anti-disassembly junk (re/picture_code.md):
// `jmp $+N` over garbage bytes, `push eax; push ebx; call next; pop ax;
// pop bx; pop eax; pop ebx; xchg ebx, eax`, `cmp edi, edi; xchg esi, edi;
// jne (never); xchg edi, esi` and `push eax; cmp eax, eax; jne (never);
// pop eax`, all without effect (the 27 inventory rows
// ProtectCD_RunEmbeddedCheck_junk_* are the `call next` targets). Its
// filler blocks are real code: GetModuleHandleA("KERNEL32.DLL"),
// GetModuleHandleA("USER32.DLL"), then N times GetModuleHandleA
// ("SHELL32.DLL"), GetModuleHandleA("GDI32.DLL") and timeGetTime(), the
// results unused (they only scribble over bytes of their own frame:
// ebp-0x2ec, -0x2eb, -0x2b9, never read otherwise). Followed with a
// recursive-descent disassembly, the real body is:
//   - the export's offset (g_protectCdExportOffset 0x79db68) read first;
//     the temp folder buffer (0x104 bytes) filled with 1, the file name
//     buffer (0x104) with 0;
//   - GetVersionExA (size 0x94); g_isWindowsNT 0x7e8bc0 = (platform id ==
//     VER_PLATFORM_WIN32_NT);
//   - filler 13; GetTempPathA(0x104, folder);
//   - filler 13; when the cookie 0x735b1c (initially -1) is negative:
//     GetSystemTime, cookie = (wDayOfWeek + 1) * 253;
//   - GetTempFileNameA(folder, "swp", 0, name); CreateFileA(name,
//     GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
//     FILE_ATTRIBUTE_TEMPORARY | FILE_ATTRIBUTE_NORMAL, NULL);
//   - filler 13; a null handle (CreateFileA's INVALID_HANDLE_VALUE is not
//     tested): filler 11, 0;
//   - filler 13; WriteFile(handle, the embedded ProtectCD.dll 0x735b58,
//     its size 0x79db58, &written, NULL); filler 11; CloseHandle;
//     LoadLibraryA(name); filler 11;
//   - no module: filler 11, the file deleted (below), filler 11, 0;
//   - the export (module + offset) null: filler 12, FreeLibrary, filler 11,
//     the file deleted, filler 11, 0;
//   - filler 13; result = export(marker, key ^ 0xa42198fa) (stdcall);
//     filler 11, filler 12, FreeLibrary, filler 11, the file deleted; the
//     cookie when the result is 0xffcc8c89, else 0.
//   Deleting: DeleteFileA(name), and while it fails filler 8 and
//   DeleteFileA again.
// Known difference: when GetVersionExA fails, the original reads the
// platform id from uninitialized stack; ours from a zeroed structure (it
// never fails with a correct size).

#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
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
constexpr std::uint8_t kFolderFill = 1;              // the temp folder buffer's bytes before GetTempPathA
constexpr std::uint32_t kKeyMask = 0xa42198fau;      // the key is passed xor this
constexpr std::uint32_t kCheckPassed = 0xffcc8c89u;  // the export's answer for a genuine CD
constexpr std::int32_t kCookieFactor = 253;
constexpr std::uint32_t kPlatformNt = 2;             // VER_PLATFORM_WIN32_NT
constexpr std::uint32_t kReadWrite = 0xc0000000u;    // GENERIC_READ | GENERIC_WRITE
constexpr std::uint32_t kCreateAlways = 2;           // CREATE_ALWAYS
constexpr std::uint32_t kTemporaryFile = 0x180;      // FILE_ATTRIBUTE_TEMPORARY | FILE_ATTRIBUTE_NORMAL

using ExportFn = std::uint32_t(__stdcall*)(const char* marker, std::uint32_t key);

// The obfuscation's filler block (see the header).
void Filler(int rounds) {
    LoadedLibrary(texts::kKernel32DllUpper.c_str());
    LoadedLibrary(texts::kUser32DllUpper.c_str());
    for (int i = 0; i < rounds; ++i) {
        LoadedLibrary(texts::kShell32DllUpper.c_str());
        LoadedLibrary(texts::kGdi32DllUpper.c_str());
        Milliseconds();
    }
}

// DeleteFileA until it works.
void DeleteTempFile(const char* name) {
    if (RemoveFile(name) != 0) {
        return;
    }
    do {
        Filler(8);
    } while (RemoveFile(name) == 0);
}

}  // namespace

// Purpose: The CD copy protection: writes the ProtectCD.dll embedded in
// the executable to a temporary file, loads it and lets its check run;
// returns the check's cookie when it passed, else 0.
std::int32_t __stdcall ProtectCD_RunEmbeddedCheck(const char* marker, std::uint32_t key) {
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
    void* const file =
        OpenFileHandle(name, kReadWrite, 0, nullptr, kCreateAlways, kTemporaryFile, nullptr);
    Filler(13);
    if (file == nullptr) {
        Filler(11);
        return 0;
    }

    Filler(13);
    std::uint32_t written = 0;
    WriteToFile(file, g_protectCdImage.get(),
                            g_protectCdImageSize.get(), &written, nullptr);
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

using ProtectCdFn = decltype(&ProtectCD_RunEmbeddedCheck);
S3RE_HOOK(0x005b2f70, ProtectCD_RunEmbeddedCheck, ProtectCdFn, Original_ProtectCD_RunEmbeddedCheck,
          ProtectCD_RunEmbeddedCheck);

}  // namespace s3re::game
