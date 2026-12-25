// s3re_host.exe: runs the game without executing S3.EXE's code (stage 1 of
// docs/standalone_plan.md, "an image host").
//
// S3.EXE's code expects its image at 0x400000: our code reads its data at
// fixed addresses (GameGlobal), builds objects with its vtables and calls
// functions by their original address. This executable provides that
// address range itself:
//
//   1. The range 0x400000..0x7ed000 belongs to our own image: we are linked
//      at 0x100000 (fixed) with a 7 MB uninitialized section `.s3img` that
//      covers it (by the time main runs, Windows has put heaps and stacks
//      at low addresses, so a VirtualAlloc there fails).
//   2. The user's own S3.EXE (its SHA-256 checked) is copied into place as
//      the loader would: headers and every section, the zero-filled tail of
//      .data included. Its import address table is filled from the system
//      DLLs (and GOG's _INMM.dll from the game folder).
//   3. s3re.dll is loaded in host mode (S3RE_HOST=1). It takes its snapshot
//      of the code section (the game checksums its own code), fills the
//      code section with `int 3`, and writes a jump to our replacement at
//      every hooked address; an `int 3` reached anyway is logged with its
//      address and ends the process. Then its HostRun does the C runtime's
//      startup our way and calls WinMain.
//
// In the direct build (S3RE_DIRECT_CALLS, docs/standalone_plan.md stage 3)
// this file is the main of s3re.exe, one program with everything that is
// s3re.dll otherwise. It needs none of those addresses: the image is a block
// of memory wherever Windows puts it (S3RE_HOST_BLOCK tells the rest), our
// functions and data are the program's own, and 0x400000..0x7ed000 is kept
// inaccessible (s3re/host/reserve_range.h).
//
// Started by `s3re_launcher --host` (same options as for S3.EXE); the
// environment variable S3RE_HOST_IMAGE names the S3.EXE to read. Started by
// hand (s3re_host.exe [S3.EXE arguments]), it finds the game folder itself
// (StartFromGameFolder).

#include <windows.h>
#include <bcrypt.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "host/cd_audio.h"
#include "launcher/game_build.h"
#include "s3re/host/image_data.h"
#include "s3re/host/our_data.h"
#include "s3re/host/reserve_range.h"

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
namespace s3re {
void StartProgram();  // s3re/dllmain.cpp
}
extern "C" int __cdecl HostRun();  // s3re/host/game_start.cpp
#endif

namespace {

constexpr std::uintptr_t kImageBase = 0x00400000;
constexpr std::uintptr_t kImageEnd = 0x007ed000;  // SizeOfImage 0x3ed000

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
constexpr const wchar_t* kDataFileName = s3re::host::kGameDataFileName;
std::uint32_t ExpectedContents() { return s3re::host::ContentsStamp(); }
#else
constexpr const wchar_t* kDataFileName = s3re::host::kImageDataFileName;
std::uint32_t ExpectedContents() { return 0; }
#endif

#if !(defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS)
// The reserved range (see 1. above). Uninitialized, so it costs nothing in
// the file. The linker puts it after our code and data, which start at
// 0x101000: 7 MB cover 0x400000..0x7ed000 for any start between 0xed000
// and 0x400000 (Release: 0x119000; Debug, with its 1.2 MB static C runtime,
// about 0x229000).
#pragma bss_seg(".s3img")
unsigned char g_imageRange[0x00700000];
#pragma bss_seg()
#endif

// Where the image goes: its own addresses, or in the direct build a block.
std::uint8_t* g_image = reinterpret_cast<std::uint8_t*>(kImageBase);

// The place of S3.EXE's address `address` in the image.
std::uint8_t* InImage(std::uintptr_t address) {
    return g_image + (address - kImageBase);
}

bool PrepareImageRange() {
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    g_image = static_cast<std::uint8_t*>(
        VirtualAlloc(nullptr, kImageEnd - kImageBase, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (g_image == nullptr) {
        return false;
    }
    wchar_t text[24];
    std::swprintf(text, 24, L"%llx", static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(g_image)));
    SetEnvironmentVariableW(L"S3RE_HOST_BLOCK", text);
    return true;
#else
    DWORD old = 0;
    return VirtualProtect(reinterpret_cast<void*>(kImageBase), kImageEnd - kImageBase, PAGE_EXECUTE_READWRITE,
                          &old) != 0;
#endif
}

FILE* g_log = nullptr;

void Log(const char* format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputc('\n', stderr);
    if (g_log != nullptr) {
        va_start(args, format);
        vfprintf(g_log, format, args);
        va_end(args);
        fputc('\n', g_log);
        fflush(g_log);
    }
}

int Fail(const char* what) {
    Log("s3re_host: %s (error %lu)", what, GetLastError());
    return 1;
}

std::vector<std::uint8_t> ReadFileBytes(const std::wstring& path) {
    std::vector<std::uint8_t> bytes;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return bytes;
    }
    LARGE_INTEGER size{};
    if (GetFileSizeEx(file, &size) && size.QuadPart < 64 * 1024 * 1024) {
        bytes.resize(static_cast<std::size_t>(size.QuadPart));
        DWORD read = 0;
        if (!ReadFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr) ||
            read != bytes.size()) {
            bytes.clear();
        }
    }
    CloseHandle(file);
    return bytes;
}

std::string Sha256(const std::vector<std::uint8_t>& bytes) {
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    unsigned char digest[32] = {};
    std::string hex;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) == 0 &&
        BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0) == 0 &&
        BCryptHashData(hash, const_cast<PUCHAR>(bytes.data()), static_cast<ULONG>(bytes.size()), 0) == 0 &&
        BCryptFinishHash(hash, digest, sizeof(digest), 0) == 0) {
        static const char kDigits[] = "0123456789abcdef";
        for (unsigned char b : digest) {
            hex += kDigits[b >> 4];
            hex += kDigits[b & 15];
        }
    }
    if (hash != nullptr) {
        BCryptDestroyHash(hash);
    }
    if (algorithm != nullptr) {
        BCryptCloseAlgorithmProvider(algorithm, 0);
    }
    return hex;
}

std::wstring Environment(const wchar_t* name) {
    wchar_t value[4096] = {};
    const DWORD length = GetEnvironmentVariableW(name, value, 4096);
    return length > 0 && length < 4096 ? std::wstring(value, length) : std::wstring();
}

std::wstring DirectoryOf(const std::wstring& path) {
    const std::size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? std::wstring(L".") : path.substr(0, slash);
}

// Where the image data file lives (user decision 2026-12-12): S3RE_IMAGE_DATA
// if set; a file next to the host if one is there (development builds);
// otherwise the user profile, %LOCALAPPDATA%\s3re\, so that the game also
// runs from a folder it cannot write to (Program Files). Without
// LOCALAPPDATA it falls back to the host's folder.
std::wstring ImageDataPath(const std::wstring& selfDir) {
    const std::wstring configured = Environment(L"S3RE_IMAGE_DATA");
    if (!configured.empty()) {
        return configured;
    }
    const std::wstring besideHost = selfDir + L"\\" + kDataFileName;
    if (GetFileAttributesW(besideHost.c_str()) != INVALID_FILE_ATTRIBUTES) {
        return besideHost;
    }
    const std::wstring localAppData = Environment(L"LOCALAPPDATA");
    if (localAppData.empty()) {
        return besideHost;
    }
    const std::wstring folder = localAppData + L"\\s3re";
    CreateDirectoryW(folder.c_str(), nullptr);  // fails harmlessly when it exists
    return folder + L"\\" + kDataFileName;
}

// Started by hand (no S3RE_HOST_IMAGE from s3re_launcher --host): the game
// folder is S3RE_GAME_DIR or the one the build was configured with (as for
// the launcher); the host starts itself again with the launcher's setup,
// the game folder as its working directory and the compatibility layer
// Windows applies to S3.EXE by its path (it only takes effect when set at
// process start; without it DirectDraw fails, docs/tools/game_lock.md),
// and returns that run's exit code.
int StartFromGameFolder(const std::wstring& selfPath) {
    std::wstring gameDir = Environment(L"S3RE_GAME_DIR");
    if (gameDir.empty()) {
        gameDir = S3RE_DEFAULT_GAME_DIR;
    }
    const std::wstring imagePath = gameDir + L"\\S3.EXE";
    if (GetFileAttributesW(imagePath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::fwprintf(stderr, L"s3re_host: no S3.EXE in %ls (set S3RE_GAME_DIR to the game folder)\n",
                      gameDir.c_str());
        return 1;
    }
    SetEnvironmentVariableW(L"S3RE_HOST_IMAGE", imagePath.c_str());
    SetEnvironmentVariableW(L"__COMPAT_LAYER", L"DWM8And16BitMitigation");
    std::wstring commandLine = GetCommandLineW();
    STARTUPINFOW startup = {};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process = {};
    if (!CreateProcessW(selfPath.c_str(), commandLine.data(), nullptr, nullptr, FALSE,
                        CREATE_DEFAULT_ERROR_MODE | CREATE_SUSPENDED, nullptr, gameDir.c_str(), &startup, &process)) {
        std::fwprintf(stderr, L"s3re_host: cannot start itself in %ls (error %lu)\n", gameDir.c_str(),
                      GetLastError());
        return 1;
    }
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    s3re::host::ReserveGuardRange(process.hProcess);  // the new process logs whether it worked
#endif
    ResumeThread(process.hThread);
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return static_cast<int>(code);
}

// Maps the image data file (s3re/host/image_data.h) made from the expected
// S3.EXE and hands its code checksum to s3re.dll. False when there is no
// such file (or it is from another build or version): then S3.EXE is read.
bool LoadImageData(const std::wstring& path, const std::string& expectedSha256) {
    const std::vector<std::uint8_t> file = ReadFileBytes(path);
    using s3re::host::ImageDataHeader;
    using s3re::host::ImageDataRange;
    if (file.size() < sizeof(ImageDataHeader)) {
        return false;
    }
    ImageDataHeader header;
    std::memcpy(&header, file.data(), sizeof(header));
    if (std::memcmp(header.magic, s3re::host::kImageDataMagic, sizeof(header.magic)) != 0 ||
        header.version != s3re::host::kImageDataVersion || header.contents != ExpectedContents() ||
        expectedSha256.size() != sizeof(header.sha256) ||
        std::memcmp(header.sha256, expectedSha256.data(), sizeof(header.sha256)) != 0) {
        Log("s3re_host: %ls is not image data of the expected S3.EXE; made again", path.c_str());
        return false;
    }
    // Check every range before writing any.
    std::size_t at = sizeof(header);
    for (std::uint32_t k = 0; k < header.ranges; ++k) {
        ImageDataRange range;
        if (file.size() - at < sizeof(range)) {
            return false;
        }
        std::memcpy(&range, file.data() + at, sizeof(range));
        at += sizeof(range);
        if (range.address < kImageBase || range.address > kImageEnd || range.bytes > kImageEnd - range.address ||
            file.size() - at < range.bytes) {
            Log("s3re_host: %ls is damaged; made again", path.c_str());
            return false;
        }
        at += range.bytes;
    }
    std::memset(g_image, 0, kImageEnd - kImageBase);
    at = sizeof(header);
    for (std::uint32_t k = 0; k < header.ranges; ++k) {
        ImageDataRange range;
        std::memcpy(&range, file.data() + at, sizeof(range));
        at += sizeof(range);
        std::memcpy(InImage(range.address), file.data() + at,
                    range.bytes);
        at += range.bytes;
    }
    wchar_t checksum[64];
    std::swprintf(checksum, 64, L"%x %x %llx", header.codeStart, header.codeSize,
                  static_cast<unsigned long long>(header.codeChecksum));
    SetEnvironmentVariableW(L"S3RE_HOST_CODE_CHECKSUM", checksum);
    return true;
}

// Copies S3.EXE's headers and sections to their addresses.
bool MapImage(const std::vector<std::uint8_t>& file) {
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(file.data());
    if (file.size() < 0x1000 || dos->e_magic != IMAGE_DOS_SIGNATURE) {
        return false;
    }
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(file.data() + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.ImageBase != kImageBase ||
        kImageBase + nt->OptionalHeader.SizeOfImage != kImageEnd) {
        return false;
    }
    auto* image = g_image;
    std::memcpy(image, file.data(), nt->OptionalHeader.SizeOfHeaders);
    const IMAGE_SECTION_HEADER* section = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
        const std::size_t raw = (std::min)(section->SizeOfRawData, section->Misc.VirtualSize);
        if (section->PointerToRawData + raw > file.size()) {
            return false;
        }
        std::memcpy(image + section->VirtualAddress, file.data() + section->PointerToRawData, raw);
    }
    return true;
}

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
// The game calls Windows through our own program's imports
// (s3re/host/game_imports.cpp); only the CD music needs setting up.
bool ResolveImports(const std::wstring& gameDir) {
    s3re::host_exe::CdAudioSetup(gameDir, &Log);
    s3re::host_exe::CdAudioSetLoggedTarget(&s3re::host_exe::CdAudioSendCommand);
    Log("s3re_host: CD music from MUSIC\\TrackNN.ogg (our cdaudio device)");
    return true;
}
#else
// Fills S3.EXE's import address table, as the loader would.
bool ResolveImports(const std::wstring& gameDir) {
    const bool gogInmm = Environment(L"S3RE_GOG_INMM") == L"1";
    s3re::host_exe::CdAudioSetup(gameDir, &Log);
    Log("s3re_host: CD music from %s", gogInmm ? "GOG's _INMM.dll" : "MUSIC\\TrackNN.ogg (our cdaudio device)");
    const std::uint8_t* const base = g_image;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(
        base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
    const IMAGE_DATA_DIRECTORY& directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    for (auto* entry = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + directory.VirtualAddress);
         entry->Name != 0; ++entry) {
        const char* dllName = reinterpret_cast<const char*>(base + entry->Name);
        HMODULE module = nullptr;
        const bool inmm = _stricmp(dllName, "_INMM.dll") == 0;
        if (inmm && gogInmm) {
            // GOG's CD-audio emulation, shipped in the game folder: only for
            // comparisons (S3RE_GOG_INMM=1).
            module = LoadLibraryW((gameDir + L"\\_INMM.dll").c_str());
        } else if (inmm) {
            // Plain winmm; mciSendCommandA is ours (cd_audio.cpp).
            module = LoadLibraryW(L"winmm.dll");
        } else {
            module = LoadLibraryA(dllName);
        }
        if (module == nullptr) {
            Log("s3re_host: cannot load %s", dllName);
            return false;
        }
        const auto* names = reinterpret_cast<const IMAGE_THUNK_DATA32*>(
            base + (entry->OriginalFirstThunk != 0 ? entry->OriginalFirstThunk : entry->FirstThunk));
        auto* slots = reinterpret_cast<IMAGE_THUNK_DATA32*>(g_image + entry->FirstThunk);
        for (; names->u1.AddressOfData != 0; ++names, ++slots) {
            FARPROC function = nullptr;
            if (IMAGE_SNAP_BY_ORDINAL32(names->u1.Ordinal)) {
                function = GetProcAddress(module, MAKEINTRESOURCEA(IMAGE_ORDINAL32(names->u1.Ordinal)));
            } else {
                const auto* byName = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData);
                function = GetProcAddress(module, byName->Name);
                if (inmm && std::strcmp(byName->Name, "mciSendCommandA") == 0) {
                    // Every call logged ("mci: ..."), to ours or GOG's.
                    s3re::host_exe::CdAudioSetLoggedTarget(
                        gogInmm ? reinterpret_cast<s3re::host_exe::SendCommandFn>(function)
                                : &s3re::host_exe::CdAudioSendCommand);
                    function = reinterpret_cast<FARPROC>(&s3re::host_exe::CdAudioLoggedSendCommand);
                }
                if (function == nullptr) {
                    Log("s3re_host: %s has no %s", dllName, byName->Name);
                    return false;
                }
            }
            slots->u1.Function = reinterpret_cast<DWORD>(function);
        }
    }
    return true;
}
#endif

}  // namespace

int main() {
#if !(defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS)
    const auto rangeStart = reinterpret_cast<std::uintptr_t>(g_imageRange);
    if (rangeStart > kImageBase || rangeStart + sizeof(g_imageRange) < kImageEnd) {
        std::fprintf(stderr, "s3re_host: the reserved range %p..%p does not cover S3.EXE's image\n",
                     g_imageRange, g_imageRange + sizeof(g_imageRange));
        return 1;
    }
#endif
    wchar_t selfPath[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, selfPath, MAX_PATH);
    const std::wstring selfDir = DirectoryOf(selfPath);
    const std::wstring imagePath = Environment(L"S3RE_HOST_IMAGE");
    if (imagePath.empty()) {
        return StartFromGameFolder(selfPath);
    }
    _wfopen_s(&g_log, (selfDir + L"\\s3re_host.log").c_str(), L"w");

    const std::string expected = [] {
        std::string value;
        wchar_t text[80] = {};
        const DWORD length = GetEnvironmentVariableW(L"S3RE_HOST_SHA256", text, 80);
        for (DWORD k = 0; k < length; ++k) {
            value += static_cast<char>(text[k]);
        }
        return value.empty() ? std::string(s3re::kExpectedExeSha256) : value;
    }();
    SetEnvironmentVariableW(L"S3RE_HOST_SHA256", std::wstring(expected.begin(), expected.end()).c_str());

    if (!PrepareImageRange()) {
        return Fail("no memory for S3.EXE's image");
    }
    const std::wstring dataPath = ImageDataPath(selfDir);
    if (LoadImageData(dataPath, expected)) {
        Log("s3re_host: S3.EXE's image data from %ls", dataPath.c_str());
    } else {
        // The import run: S3.EXE itself; s3re.dll writes the data file for
        // the next start (S3RE_HOST_DATA_OUT).
        const std::vector<std::uint8_t> file = ReadFileBytes(imagePath);
        if (file.empty()) {
            return Fail("cannot read S3.EXE");
        }
        if (Sha256(file) != expected) {
            Log("s3re_host: S3.EXE is not the expected build");
            return 1;
        }
        if (!MapImage(file)) {
            Log("s3re_host: S3.EXE's headers are not as expected");
            return 1;
        }
        SetEnvironmentVariableW(L"S3RE_HOST_DATA_OUT", dataPath.c_str());
        Log("s3re_host: S3.EXE read; the image data file is made from it");
    }
    if (!ResolveImports(DirectoryOf(imagePath))) {
        return 1;
    }
    Log("s3re_host: S3.EXE's image is in place at %p", g_image);

    SetEnvironmentVariableW(L"S3RE_HOST", L"1");
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    Log("s3re_host: S3.EXE's address range is %s",
        s3re::host::GuardRangeIsReserved() ? "reserved, nothing in it" : "NOT reserved: stray uses may go unnoticed");
    s3re::StartProgram();
    return HostRun();
#else
    HMODULE dll = LoadLibraryW((selfDir + L"\\s3re.dll").c_str());
    if (dll == nullptr) {
        return Fail("cannot load s3re.dll");
    }
    using HostRunFn = int(__cdecl*)();
    const auto run = reinterpret_cast<HostRunFn>(GetProcAddress(dll, "HostRun"));
    if (run == nullptr) {
        return Fail("s3re.dll has no HostRun");
    }
    const int code = run();
    Log("s3re_host: HostRun returned %d", code);
    return code;
#endif
}
