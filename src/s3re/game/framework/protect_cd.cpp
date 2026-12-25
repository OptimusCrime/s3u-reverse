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
#include "system/version.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/framework/win32_api_idioms.h"

#if S3RE_WITH_TESTS
#include <windows.h>
#endif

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
    g_importGetModuleHandleA.get()(texts::kKernel32DllUpper.c_str());
    g_importGetModuleHandleA.get()(texts::kUser32DllUpper.c_str());
    for (int i = 0; i < rounds; ++i) {
        g_importGetModuleHandleA.get()(texts::kShell32DllUpper.c_str());
        g_importGetModuleHandleA.get()(texts::kGdi32DllUpper.c_str());
        g_importTimeGetTime.get()();
    }
}

// DeleteFileA until it works.
void DeleteTempFile(const char* name) {
    if (g_importDeleteFileA.get()(name) != 0) {
        return;
    }
    do {
        Filler(8);
    } while (g_importDeleteFileA.get()(name) == 0);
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
    g_importGetVersionExA.get()(&version);
    g_isWindowsNT.get() = version.platform == kPlatformNt ? 1 : 0;

    Filler(13);
    g_importGetTempPathA.get()(kPathBytes, folder);
    Filler(13);
    if (g_protectCdCookie.get() < 0) {
        CalendarTime now;
        g_importGetSystemTime.get()(&now);
        g_protectCdCookie.get() = (static_cast<std::int32_t>(now.weekday) + 1) * kCookieFactor;
    }
    g_importGetTempFileNameA.get()(folder, texts::kProtectCdTempPrefix.c_str(), 0, name);
    void* const file =
        g_importCreateFileA.get()(name, kReadWrite, 0, nullptr, kCreateAlways, kTemporaryFile, nullptr);
    Filler(13);
    if (file == nullptr) {
        Filler(11);
        return 0;
    }

    Filler(13);
    std::uint32_t written = 0;
    g_importWriteFile.get()(file, g_protectCdImage.get(),
                            g_protectCdImageSize.get(), &written, nullptr);
    Filler(11);
    g_importCloseHandle.get()(file);
    void* const module = g_importLoadLibraryA.get()(name);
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
        g_importFreeLibrary.get()(module);
        Filler(11);
        DeleteTempFile(name);
        Filler(11);
        return 0;
    }

    Filler(13);
    const std::uint32_t result = framework::ProcedureAs<ExportFn>(entry)(marker, key ^ kKeyMask);
    Filler(11);
    Filler(12);
    g_importFreeLibrary.get()(module);
    Filler(11);
    DeleteTempFile(name);
    return result == kCheckPassed ? g_protectCdCookie.get() : 0;
}

using ProtectCdFn = decltype(&ProtectCD_RunEmbeddedCheck);
S3RE_HOOK(0x005b2f70, ProtectCD_RunEmbeddedCheck, ProtectCdFn, Original_ProtectCD_RunEmbeddedCheck,
          ProtectCD_RunEmbeddedCheck);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
//
// The original (its trampoline; the obfuscated code runs as it is) and ours
// with every imported function it calls pointed at a recording fake in
// S3.EXE's import table: GetVersionExA (a platform id), GetTempPathA and
// GetTempFileNameA (write a text or not), GetSystemTime (a day of the week),
// CreateFileA (null now and then), WriteFile, CloseHandle, LoadLibraryA
// (null, a module whose export is our fake, or one whose export address is
// 0), FreeLibrary, DeleteFileA (fails now and then), GetModuleHandleA and
// timeGetTime. Texts are recorded by contents, the buffers' contents when
// they are passed. The cookie starts negative or not; g_isWindowsNT, the
// cookie and the export offset are saved and restored. Compared: EAX, the
// log, the cookie and g_isWindowsNT.

namespace {

struct ProtectScript {
    test::Rng rng{0};
    std::vector<std::uint32_t> log;
    std::uint32_t exportResult = 0;
    std::string tags;  // one letter per call (diagnostics)
};
ProtectScript* g_protect = nullptr;

void LogText(const char* text, std::uint32_t limit) {
    std::uint32_t hash = 2166136261u;
    std::uint32_t length = 0;
    if (text != nullptr) {
        for (; length < limit && text[length] != 0; ++length) {
            hash = (hash ^ static_cast<std::uint8_t>(text[length])) * 16777619u;
        }
    }
    g_protect->log.insert(g_protect->log.end(), {length, hash});
}

void LogBuffer(const char* buffer) {
    std::uint32_t hash = 2166136261u;
    for (std::uint32_t i = 0; i < kPathBytes; ++i) {
        hash = (hash ^ static_cast<std::uint8_t>(buffer[i])) * 16777619u;
    }
    g_protect->log.push_back(hash);
}

void WriteText(char* buffer, std::uint32_t length) {
    for (std::uint32_t i = 0; i < length; ++i) {
        buffer[i] = static_cast<char>('a' + g_protect->rng.Below(26));
    }
    buffer[length] = 0;
}

int __stdcall FakeGetVersionExA(OSVERSIONINFOA* info) {
    g_protect->tags += 'V';
    g_protect->log.insert(g_protect->log.end(), {1, info->dwOSVersionInfoSize});
    info->dwPlatformId = g_protect->rng.Below(4);
    info->dwMajorVersion = g_protect->rng.Next32();
    return 1;
}

void* __stdcall FakeGetModuleHandleA(const char* name) {
    g_protect->tags += 'm';
    g_protect->log.push_back(2);
    LogText(name, 64);
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(g_protect->rng.Next32()));
}

std::uint32_t __stdcall FakeTimeGetTime() {
    g_protect->tags += 't';
    g_protect->log.push_back(3);
    return g_protect->rng.Next32();
}

std::uint32_t __stdcall FakeGetTempPathA(std::uint32_t size, char* buffer) {
    g_protect->tags += 'P';
    g_protect->log.insert(g_protect->log.end(), {4, size});
    LogBuffer(buffer);
    if (g_protect->rng.Chance(1, 4)) {
        return 0;
    }
    const std::uint32_t length = 1 + g_protect->rng.Below(40);
    WriteText(buffer, length);
    return length;
}

void __stdcall FakeGetSystemTime(CalendarTime* now) {
    g_protect->tags += 'S';
    g_protect->log.push_back(5);
    std::memset(now, 0, sizeof(*now));
    now->weekday = static_cast<WORD>(g_protect->rng.Chance(1, 4) ? g_protect->rng.Next32() : g_protect->rng.Below(7));
}

std::uint32_t __stdcall FakeGetTempFileNameA(const char* folder, const char* prefix, std::uint32_t unique,
                                             char* name) {
    g_protect->tags += 'N';
    g_protect->log.insert(g_protect->log.end(), {6, unique});
    LogText(folder, kPathBytes);
    LogText(prefix, 16);
    LogBuffer(name);
    if (g_protect->rng.Chance(1, 5)) {
        return 0;
    }
    WriteText(name, 1 + g_protect->rng.Below(60));
    return 1 + g_protect->rng.Below(0xffff);
}

void* __stdcall FakeCreateFileA(const char* name, std::uint32_t access, std::uint32_t share, void* security,
                                std::uint32_t disposition, std::uint32_t flags, void* templateFile) {
    g_protect->tags += 'C';
    g_protect->log.insert(g_protect->log.end(),
                          {7, access, share, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(security)),
                           disposition, flags,
                           static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(templateFile))});
    LogText(name, kPathBytes);
    const std::uint32_t roll = g_protect->rng.Below(6);
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(roll == 0 ? 0 : roll == 1 ? 0xffffffffu
                                                                                        : 0x100 + roll));
}

int __stdcall FakeWriteFile(void* file, const void* buffer, std::uint32_t size, std::uint32_t* done,
                            void* overlapped) {
    g_protect->tags += 'W';
    g_protect->log.insert(g_protect->log.end(),
                          {8, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(file)),
                           static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(buffer)), size,
                           static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(overlapped))});
    *done = size;
    return 1;
}

int __stdcall FakeCloseHandle(void* handle) {
    g_protect->tags += 'X';
    g_protect->log.insert(g_protect->log.end(), {9, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(handle))});
    return 1;
}

std::uint32_t __stdcall FakeExport(const char* marker, std::uint32_t key) {
    g_protect->tags += 'E';
    g_protect->log.insert(g_protect->log.end(), {10, key});
    LogText(marker, 64);
    return g_protect->exportResult;
}

void* __stdcall FakeLoadLibraryA(const char* name) {
    g_protect->tags += 'L';
    g_protect->log.push_back(11);
    LogText(name, kPathBytes);
    const std::uint32_t offset = g_protectCdExportOffset.get();
    const std::uint32_t roll = g_protect->rng.Below(5);
    const std::uint32_t module = roll == 0   ? 0
                                 : roll == 1 ? 0u - offset  // the export's address is 0
                                             : static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&FakeExport)) - offset;
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(module));
}

int __stdcall FakeFreeLibrary(void* module) {
    g_protect->tags += 'F';
    g_protect->log.insert(g_protect->log.end(), {12, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(module))});
    return 1;
}

int __stdcall FakeDeleteFileA(const char* name) {
    g_protect->tags += 'D';
    g_protect->log.push_back(13);
    LogText(name, kPathBytes);
    return g_protect->rng.Chance(1, 3) ? 0 : 1;
}

struct ImportPatch {
    std::uintptr_t slot;
    const void* fake;
};

const ImportPatch kImportPatches[] = {
    {g_importGetVersionExA.address(), reinterpret_cast<const void*>(&FakeGetVersionExA)},
    {g_importGetModuleHandleA.address(), reinterpret_cast<const void*>(&FakeGetModuleHandleA)},
    {g_importTimeGetTime.address(), reinterpret_cast<const void*>(&FakeTimeGetTime)},
    {g_importGetTempPathA.address(), reinterpret_cast<const void*>(&FakeGetTempPathA)},
    {g_importGetSystemTime.address(), reinterpret_cast<const void*>(&FakeGetSystemTime)},
    {g_importGetTempFileNameA.address(), reinterpret_cast<const void*>(&FakeGetTempFileNameA)},
    {g_importCreateFileA.address(), reinterpret_cast<const void*>(&FakeCreateFileA)},
    {g_importWriteFile.address(), reinterpret_cast<const void*>(&FakeWriteFile)},
    {g_importCloseHandle.address(), reinterpret_cast<const void*>(&FakeCloseHandle)},
    {g_importLoadLibraryA.address(), reinterpret_cast<const void*>(&FakeLoadLibraryA)},
    {g_importFreeLibrary.address(), reinterpret_cast<const void*>(&FakeFreeLibrary)},
    {g_importDeleteFileA.address(), reinterpret_cast<const void*>(&FakeDeleteFileA)},
};

struct ProtectRun {
    std::int32_t eax = 0;
    std::vector<std::uint32_t> log;
    std::int32_t cookie = 0;
    std::uint8_t isNt = 0;
    std::string tags;
    bool operator==(const ProtectRun& o) const {
        return eax == o.eax && log == o.log && cookie == o.cookie && isNt == o.isNt;
    }
};

struct ProtectCase {
    std::uint64_t seed;
    std::int32_t cookie;
    std::uint8_t isNt;
    std::uint32_t exportOffset;
    std::uint32_t exportResult;
    const char* marker;
    std::uint32_t key;
};

ProtectRun RunProtect(ProtectCdFn fn, const ProtectCase& c) {
    ProtectScript script;
    script.rng = test::Rng(c.seed);
    script.exportResult = c.exportResult;
    g_protect = &script;
    g_protectCdCookie.get() = c.cookie;
    g_isWindowsNT.get() = c.isNt;
    g_protectCdExportOffset.get() = c.exportOffset;
    ProtectRun run;
    run.eax = fn(c.marker, c.key);
    run.cookie = g_protectCdCookie.get();
    run.isNt = g_isWindowsNT.get();
    run.log = script.log;
    run.tags = script.tags;
    g_protect = nullptr;
    return run;
}

int CompareProtect(test::Context& ctx, ProtectCdFn ours, int cases) {
    const std::int32_t savedCookie = g_protectCdCookie.get();
    const std::uint8_t savedNt = g_isWindowsNT.get();
    const std::uint32_t savedOffset = g_protectCdExportOffset.get();
    for (const ImportPatch& patch : kImportPatches) {
        test::PatchBytes(patch.slot, &patch.fake, 4);
    }
    static const char kMarkers[][16] = {"", "AMAZONS", "S3CD"};
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        ProtectCase c{};
        c.seed = ctx.rng().Next64();
        c.cookie = ctx.rng().Chance(1, 2) ? -1 : static_cast<std::int32_t>(ctx.rng().Next32());
        c.isNt = static_cast<std::uint8_t>(ctx.rng().Below(3));
        c.exportOffset = ctx.rng().Chance(3, 4) ? savedOffset : ctx.rng().Next32();
        c.exportResult = ctx.rng().Chance(1, 2) ? kCheckPassed : ctx.rng().Next32();
        c.marker = kMarkers[ctx.rng().Below(3)];
        c.key = ctx.rng().Chance(1, 2) ? 0x95 : ctx.rng().Next32();
        const ProtectRun expected = RunProtect(Original_ProtectCD_RunEmbeddedCheck, c);
        const ProtectRun actual = RunProtect(ours, c);
        if (!S3RE_EXPECT(expected == actual)) {
            std::size_t k = 0;
            while (k < expected.log.size() && k < actual.log.size() && expected.log[k] == actual.log[k]) {
                ++k;
            }
            ctx.Fail(__FILE__, __LINE__, "  case %d: eax %d / %d, cookie %d / %d, nt %u / %u, log %zu / %zu, differ at %zu",
                     i, expected.eax, actual.eax, expected.cookie, actual.cookie, expected.isNt, actual.isNt,
                     expected.log.size(), actual.log.size(), k);
            ctx.Fail(__FILE__, __LINE__, "    %s", expected.tags.c_str());
            ctx.Fail(__FILE__, __LINE__, "    %s", actual.tags.c_str());
            ++failures;
        }
    }
    for (auto it = std::rbegin(kImportPatches); it != std::rend(kImportPatches); ++it) {
        test::UnpatchBytes(it->slot);
    }
    g_protectCdCookie.get() = savedCookie;
    g_isWindowsNT.get() = savedNt;
    g_protectCdExportOffset.get() = savedOffset;
    return failures;
}

// Wrong: one filler round fewer before the export is called.
std::int32_t __stdcall WrongProtect(const char* marker, std::uint32_t key) {
    g_importGetModuleHandleA.get()(texts::kKernel32DllUpper.c_str());
    return ProtectCD_RunEmbeddedCheck(marker, key);
}

}  // namespace

S3RE_TEST(ProtectCD_MatchOriginal) {
    CompareProtect(ctx, &ProtectCD_RunEmbeddedCheck, 1500);
}

S3RE_TEST(ProtectCD_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareProtect(probe, &WrongProtect, 100) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
