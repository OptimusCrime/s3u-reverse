// CConsoleThread::InstallMissionCDGraphics (0x00409270, Dirk\Console.cpp;
// was App_sub_409270): thiscall, `this` unused, no arguments, void (the
// caller CConsoleThread::OnStart 0x40b3f0 ignores EAX). With the Mission CD
// installed (GameConfig::HasMissionCD 0x413bc0), makes sure its graphics file
// Gfx\Siedler3_60.f8007e01f.dat exists; if not, it copies the file from the
// CD and starts Update.exe to convert the graphics, then ends the game:
//
//   if !g_config.HasMissionCD(): return;
//   temp = g_gameFolder + file (0x401c70); h = FindFirstFileA(temp, &data);
//   temp erased and freed (0x407b10, 0x402170);
//   h != INVALID_HANDLE_VALUE: VERIFY(bResult = FindClose(h)) (line 0x482);
//     return;
//   MessageBoxA(0, "Some files are missing ...", "The Settlers III",
//     MB_OKCANCEL | MB_ICONEXCLAMATION) == IDCANCEL: exit(-1);
//   while !g_config.FindCDByValue(2) (0x4131b0): MessageBoxA("Please insert
//     the Mission CD", same) != IDOK: exit(-1);
//   try {
//     dst = g_gameFolder + file; cd = g_config.PathString(2) (0x412b00, the
//     CD drive); src = cd + "S3Update\S3_60.dat";
//     VERIFY(CopyFileA(src, dst, FALSE)) (line 0x496);
//     src, cd, dst erased and freed;
//   } catch (Win32::CHResult* e) {
//     e's code (0x613900) == 0x80070003 (ERROR_PATH_NOT_FOUND):
//       MessageBoxA(0, "Your installation is corrupt ...", "The Settlers
//       III", MB_OK); e deleted; exit(-1);
//     otherwise rethrown;
//   }
//   p = g_gameFolder + file; VERIFY(SetFileAttributesA(p,
//     FILE_ATTRIBUTE_NORMAL)) (line 0x4a3); p erased and freed;
//   DebugLog "PATCH: Starte Convert";
//   VERIFY(DuplicateHandle(GetCurrentProcess() x3, &handle,
//     PROCESS_ALL_ACCESS, TRUE, 0)) (line 0x4aa; the three calls made in
//     argument order, right to left);
//   sprintf(number, "%u", handle);
//   _execl(g_gameFolder + "update.exe", "\"" + g_gameFolder + "update.exe"
//     + "\"", the same for "s3.exe" and "fileconvert.exe", "gfx",
//     "565to555", number, 0) (each quoted path built by 0x408e50, 0x4077f0,
//     0x401c70 into three temporaries, all destroyed by ~string 0x401b60
//     in reverse order after the call);
//   MessageBoxA(0, "There was an error during execution of FileConvert.exe
//     ...", "Siedler3 Patch Info", MB_ICONHAND); exit(-1).
//
// VERIFY(expr): when false, loc = string("") (string_default 0x407880 and
// two temporaries) and Win32::ThrowWin32Error(expr text, Console.cpp, line,
// GetLastError(), &loc) (0x610de0, throws a Win32::CHResult*); the unwind
// destroys loc (~string 0x401b60) and the strings of the enclosing block
// (~string), as ours does with __finally. The allocator bytes of the local
// strings come from uninitialized frame bytes in the original; ours are 0
// (all are freed before the function ends).
//
// The catch is an SEH __except handler (it runs after the inner frames are
// unwound, as the original's catch block); the rethrow raises the same
// pointer with the same throw info again.

#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "game/call.h"
#include "game/fileformats/map_file_test_support.h"

#include <windows.h>

#include <intrin.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::host {
void __cdecl HostExit(int code);  // ../host/host_mode.cpp
}  // namespace s3re::host

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);     // ../msvc6/crt_support.cpp
void __cdecl Crt_sprintf();                                                    // ../msvc6/crt_format.cpp
std::intptr_t __cdecl HostCrt_Execl(const char* path, const char* arg0, ...);  // ../msvc6/host_crt_files.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall GameConfig_FindCDByValue(GameConfig* self, void*,
                                                  std::int32_t which);  // framework/game_config_fields.cpp
msvc6::String* __fastcall GameConfig_PathString(const GameConfig* self, void*, msvc6::String* out,
                                                std::uint32_t index);  // framework/game_config.cpp
std::uint32_t __fastcall GetMemberDword18(void* self, void* /*edx*/);  // framework/win32_exception_copies.cpp
std::uint32_t __fastcall GameConfig_HasMissionCD(const GameConfig* self, void*);  // framework/game_config.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kMissionCDInstalled = 0x00413bc0;  // GameConfig::HasMissionCD
constexpr std::uintptr_t kFindCDByValue = 0x004131b0;       // GameConfig::FindCDByValue
constexpr std::uintptr_t kPathString = 0x00412b00;          // GameConfig::PathString (2: the CD drive)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;     // Win32::ThrowWin32Error (fastcall)
constexpr std::uintptr_t kExceptionCode = 0x00613900;       // GetMemberDword18 (CHResult's HRESULT)
constexpr std::uintptr_t kConcatChars = 0x00401c70;         // std::string::string_concat_cstr (fastcall)
constexpr std::uintptr_t kConcatString = 0x004077f0;        // std::string::string_concat_string (fastcall)
constexpr std::uintptr_t kConcatCharsLeft = 0x00408e50;     // std::string::string_concat_cstr_left (fastcall)
constexpr std::uintptr_t kErase = 0x00407b10;               // std::string::erase
constexpr std::uintptr_t kTidy = 0x00402170;                // std::string::_Tidy
constexpr std::uintptr_t kDestroy = 0x00401b60;             // std::string::~string
constexpr std::uintptr_t kSprintf = 0x0061f27e;             // sprintf (CRT)
constexpr std::uintptr_t kExecl = 0x0061f2fe;               // _execl (CRT)
constexpr std::uintptr_t kExit = 0x0061f097;                // exit (CRT)
constexpr std::uintptr_t kCxxThrowException = 0x0061f027;

constexpr std::uint32_t kCDDrive = 2;                     // FindCDByValue / PathString: the Mission CD
constexpr std::uint32_t kBoxQuestion = 0x31;              // MB_OKCANCEL | MB_ICONEXCLAMATION
constexpr std::uint32_t kBoxError = 0x10;                 // MB_ICONHAND
constexpr int kIdOk = 1;
constexpr int kIdCancel = 2;
constexpr std::uint32_t kPathNotFound = 0x80070003u;      // HRESULT of ERROR_PATH_NOT_FOUND
constexpr std::uint32_t kFileAttributeNormal = 0x80;
constexpr std::uint32_t kProcessAllAccess = 0x1f0fff;  // raw-ok: PROCESS_ALL_ACCESS of the old SDK
constexpr std::uint32_t kLineFindClose = 0x482;           // the VERIFYs' lines in Console.cpp
constexpr std::uint32_t kLineCopyFile = 0x496;
constexpr std::uint32_t kLineSetAttributes = 0x4a3;
constexpr std::uint32_t kLineDuplicateHandle = 0x4aa;
constexpr std::size_t kNumberBytes = 0x400;
constexpr std::size_t kFindDataBytes = 0x140;             // WIN32_FIND_DATAA
constexpr int kExitFailure = -1;

constexpr char kCHResultPointerName[] = ".PAVCHResult@Win32@@";

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, const void* self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

// The compiler's __fastcall helpers: ECX = result, EDX = left, right on the stack.
template <typename Target, typename Left, typename Right>
void CallConcat(Target address, String* result, Left left, Right right) {
    using Fn = void*(__fastcall*)(String*, std::uint32_t, std::uint32_t);
    reinterpret_cast<Fn>(address)(result, Word(left), Word(right));
}

const char* CStr(const String* s) { return msvc6::detail::CStr(s); }
void Destroy(String* s) { CallThis(S3RE_CALL(kDestroy, msvc6::String_Destroy), s); }
void EraseAndFree(String* s) {
    CallThis(S3RE_CALL(kErase, msvc6::String_Erase), s, 0, msvc6::detail::Npos());
    CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), s, 1);
}
bool AlOf(std::uint32_t eax) { return (eax & 0xff) != 0; }

[[noreturn]] void Exit(int code) {
    S3RE_CALL(kExit, host::HostExit)(code);
    __assume(0);
}

// VERIFY(expression) failed: loc = string(""), then ThrowWin32Error; the
// unwind destroys loc.
[[noreturn]] void ThrowVerifyFailed(const char* expression, std::uint32_t line) {
    const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
    String location;
    framework::ConstructFromText(&location, texts::kEmpty, &allocator);
    __try {
        const std::uint32_t error = g_importGetLastError.get()();
        using ThrowFn = void(__fastcall*)(const char*, const char*, std::uint32_t, std::uint32_t, const String*);
        S3RE_CALL_AS(kThrowWin32Error, Win32_ThrowWin32Error, ThrowFn)(expression, texts::kConsoleFile, line, error,
                                                                       &location);
    } __finally {
        Destroy(&location);
    }
    __assume(0);
}

// 0x4092ab..0x4093a9: true when the file exists.
bool MissionFileExists() {
    String path{};
    CallConcat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &path, &g_gameFolder.get(),
               texts::kMissionGfxFile.c_str());
    std::uint8_t data[kFindDataBytes];
    void* const find = g_importFindFirstFileA.get()(CStr(&path), data);
    EraseAndFree(&path);
    if (find == INVALID_HANDLE_VALUE) {
        return false;
    }
    if (g_importFindClose.get()(find) == 0) {
        ThrowVerifyFailed(texts::kBResult, kLineFindClose);
    }
    return true;
}

// 0x4093e8..0x409427: the questions; the game ends when the player cancels.
void AskForMissionCD() {
    const MessageBoxAImport box = g_importMessageBoxA.get();
    if (box(nullptr, texts::kMissionFilesMissing, texts::kTheSettlers3, kBoxQuestion) == kIdCancel) {
        Exit(kExitFailure);
    }
    while (!AlOf(CallThis(S3RE_CALL(kFindCDByValue, GameConfig_FindCDByValue), &g_config.get(), kCDDrive))) {
        if (box(nullptr, texts::kInsertMissionCD, texts::kTheSettlers3, kBoxQuestion) != kIdOk) {
            Exit(kExitFailure);
        }
    }
}

// 0x40942d..0x4095d2: the try block (states 6..17).
void CopyMissionFile() {
    String target{};
    CallConcat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &target, &g_gameFolder.get(),
               texts::kMissionGfxFile.c_str());
    __try {
        const char* const targetText = CStr(&target);
        String drive{};
        CallThis(S3RE_CALL(kPathString, GameConfig_PathString), &g_config.get(), Word(&drive), kCDDrive);
        __try {
            String source{};
            CallConcat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &source, &drive,
                       texts::kMissionCDUpdateFile.c_str());
            __try {
                if (g_importCopyFileA.get()(CStr(&source), targetText, FALSE) == 0) {
                    ThrowVerifyFailed(texts::kVerifyCopyMissionFile, kLineCopyFile);
                }
            } __finally {
                if (AbnormalTermination()) {
                    Destroy(&source);
                }
            }
            EraseAndFree(&source);
        } __finally {
            if (AbnormalTermination()) {
                Destroy(&drive);
            }
        }
        EraseAndFree(&drive);
    } __finally {
        if (AbnormalTermination()) {
            Destroy(&target);
        }
    }
    EraseAndFree(&target);
}

struct CaughtHResult {
    void* object = nullptr;
    void* thrown = nullptr;
    std::uintptr_t info = 0;
};

int CatchCHResult(const EXCEPTION_RECORD* record, CaughtHResult* caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCHResultPointer, kCHResultPointerName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    caught->object = match.object;
    caught->thrown = *reinterpret_cast<void* const*>(record->ExceptionInformation[1]);
    caught->info = record->ExceptionInformation[2];
    return EXCEPTION_EXECUTE_HANDLER;
}

// The catch block 0x409a0e.
void HandleCopyError(const CaughtHResult& caught) {
    if (CallThis(S3RE_CALL(kExceptionCode, GetMemberDword18), caught.object) == kPathNotFound) {
        g_importMessageBoxA.get()(nullptr, texts::kInstallationCorrupt, texts::kTheSettlers3, MB_OK);
        msvc6::DeleteCaughtException(caught.object);
        Exit(kExitFailure);
    }
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    void* thrown = caught.thrown;
    S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&thrown,
                                                                            reinterpret_cast<const void*>(caught.info));
}

void TryCopyMissionFile() {
    CaughtHResult caught;
    __try {
        CopyMissionFile();
    } __except (CatchCHResult(GetExceptionInformation()->ExceptionRecord, &caught)) {
        HandleCopyError(caught);
    }
}

// 0x4095da..0x4096fa.
void MakeMissionFileWritable() {
    String path{};
    CallConcat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &path, &g_gameFolder.get(),
               texts::kMissionGfxFile.c_str());
    __try {
        if (g_importSetFileAttributesA.get()(CStr(&path), kFileAttributeNormal) == 0) {
            ThrowVerifyFailed(texts::kVerifySetMissionFileAttributes, kLineSetAttributes);
        }
    } __finally {
        if (AbnormalTermination()) {
            Destroy(&path);
        }
    }
    EraseAndFree(&path);
}

// "\"" + g_gameFolder + name + "\"" through three temporaries.
struct QuotedPath {
    String quote;  // "\"" + folder
    String named;  // + name
    String full;   // + "\""
};

const char* BuildQuotedPath(QuotedPath* path, const String* name) {
    CallConcat(S3RE_CALL(kConcatCharsLeft, msvc6::String_ConcatCharsLeft), &path->quote, texts::kDoubleQuote.c_str(),
               &g_gameFolder.get());
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &path->named, &path->quote, name);
    CallConcat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &path->full, &path->named,
               texts::kDoubleQuote.c_str());
    return CStr(&path->full);
}

void DestroyQuotedPath(QuotedPath* path) {
    Destroy(&path->full);
    Destroy(&path->named);
    Destroy(&path->quote);
}

// 0x4096ff..0x409a09: Update.exe converts the graphics; the game ends.
[[noreturn]] void RunFileConvert() {
    GameDebugLog(texts::kPatchStartConvert);
    const GetCurrentProcessImport current = g_importGetCurrentProcess.get();
    void* const targetProcess = current();
    void* const source = current();
    void* const sourceProcess = current();
    void* handle;  // written by DuplicateHandle
    if (g_importDuplicateHandle.get()(sourceProcess, source, targetProcess, &handle, kProcessAllAccess, TRUE, 0) ==
        0) {
        ThrowVerifyFailed(texts::kVerifyDuplicateHandle, kLineDuplicateHandle);
    }
    char number[kNumberBytes];
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, int(__cdecl*)(char*, const char*, void*))(number, texts::kFormatUnsigned,
                                                                                         handle);
    const char* const mode = CStr(&g_convertGfxArgument.get());
    QuotedPath fileConvert{};
    QuotedPath game{};
    QuotedPath update{};
    const char* const fileConvertText = BuildQuotedPath(&fileConvert, &g_fileConvertExeName.get());
    const char* const gameText = BuildQuotedPath(&game, &g_s3ExeName.get());
    const char* const updateText = BuildQuotedPath(&update, &g_updateExeName.get());
    String program{};
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &program, &g_gameFolder.get(),
               &g_updateExeName.get());
    using ExeclFn = int(__cdecl*)(const char*, const char*, const char*, const char*, const char*, const char*,
                                  const char*, const char*);
    S3RE_CALL_AS(kExecl, msvc6::HostCrt_Execl, ExeclFn)(CStr(&program), updateText, gameText, fileConvertText, mode,
                                                        texts::kConvertMode565to555, number, nullptr);
    Destroy(&program);
    DestroyQuotedPath(&update);
    DestroyQuotedPath(&game);
    DestroyQuotedPath(&fileConvert);
    g_importMessageBoxA.get()(nullptr, texts::kFileConvertError, texts::kSiedler3PatchInfo, kBoxError);
    Exit(kExitFailure);
}

}  // namespace

// Purpose: At startup with the Mission CD installed, checks that its
// graphics file is there; if not, asks for the CD, copies the file and
// starts Update.exe (with FileConvert.exe) to convert it, then ends the
// game.
void __fastcall CConsoleThread_InstallMissionCDGraphics(void* /*self*/, void*) {
    if (!AlOf(CallThis(S3RE_CALL(kMissionCDInstalled, GameConfig_HasMissionCD), &g_config.get()))) {
        return;
    }
    if (MissionFileExists()) {
        return;
    }
    AskForMissionCD();
    TryCopyMissionFile();
    MakeMissionFileWritable();
    RunFileConvert();
}

using InstallMissionFn = void(__fastcall*)(void* self, void* edx);
S3RE_HOOK(0x00409270, CConsoleThread_InstallMissionCDGraphics, InstallMissionFn,
          Original_CConsoleThread_InstallMissionCDGraphics, CConsoleThread_InstallMissionCDGraphics);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: every callee is a recording fake whose answers come from the
// case's seed and the call's index (ScopedJump for the game's functions,
// the import slots for Windows); ThrowWin32Error's fake throws a
// Win32::CHResult* (a scene object, its vtable records the delete) with the
// code's HRESULT, exit's fake raises an SEH exception that ends the run.
// g_gameFolder is a scene string during a run. Strings on the scene heap.
// Compared: the call log (texts by contents), DebugLog, the heap, the
// scene and how the run ended.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kFolderOffset = 0x100;
constexpr std::size_t kFolderTextOffset = 0x200;
constexpr std::size_t kExceptionOffset = 0x400;
constexpr std::uint32_t kExitException = 0xE0E71700u;

struct MissionCase {
    std::uint32_t seed = 0;
};
MissionCase g_missionCase;
std::uint32_t g_missionCalls = 0;
// Set by the exit fake: the original's frame handler (the game's CRT,
// _getptd) then calls GetLastError through the import slot while it
// unwinds; those calls are not the function's own.
bool g_exited = false;
constexpr std::uintptr_t kCrtCodeStart = 0x0061e000;  // the statically linked CRT, to the end of .text
constexpr std::uintptr_t kCrtCodeEnd = 0x00655000;  // raw-ok: the end of .text (a code range)
GetLastErrorImport g_lastErrorImport = nullptr;  // the real one, while the fakes are installed

std::uint32_t MissionHash(std::uint32_t k) {
    std::uint32_t h = g_missionCase.seed ^ (k * 0x9E3779B9u);
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}

std::uint32_t TextHash(const char* text) {
    if (text == nullptr) {
        return 0;
    }
    std::uint32_t h = 2166136261u;
    for (; *text != 0; ++text) {
        h = (h ^ static_cast<std::uint8_t>(*text)) * 16777619u;
    }
    return h;
}

std::uint32_t MissionStep(std::initializer_list<std::uint32_t> words) {
    const std::uint32_t index = ++g_missionCalls;
    scene::Log({0xca110000u | index});
    scene::Log(words);
    return MissionHash(index);
}

std::uint32_t __fastcall FakeMissionInstalled(void* self, void*) {
    const std::uint32_t h = MissionStep({1, Word(self)});
    return h % 6 == 0 ? (h & 0xffffff00u) : (h | 1);
}
std::uint32_t __fastcall FakeFindCD(void* self, void*, std::uint32_t which) {
    const std::uint32_t h = MissionStep({2, Word(self), which});
    return h % 3 == 0 ? (h | 1) : (h & 0xffffff00u);
}
String* __fastcall FakePathString(void* self, void*, String* result, std::uint32_t index) {
    const std::uint32_t h = MissionStep({3, Word(self), index});
    const std::string text = h % 5 == 0 ? std::string() : "D:\\" + std::to_string(h % 100) + "\\";
    result->allocator = 0;
    msvc6::String_FromChars(result, nullptr, text.c_str(), static_cast<std::uint32_t>(text.size()));
    return result;
}
void __fastcall FakeThrowWin32Error(const char* expression, const char* file, std::uint32_t line, std::uint32_t code,
                                    const String* location) {
    MissionStep({4, Word(expression), Word(file), line, code, TextHash(CStr(location)), location->len});
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    scene::Put32(kExceptionOffset, scene::ThisVtableAddress());
    scene::Put32(kExceptionOffset + 0x18, code != 0 ? (code & 0xffff) | 0x80070000u : 0);
    void* thrown = scene::ScenePtr(kExceptionOffset);
    S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&thrown, reinterpret_cast<const void*>(throw_info::kCHResultPointer));
}
void __cdecl FakeExit(int code) {
    MissionStep({5, static_cast<std::uint32_t>(code)});
    g_exited = true;
    RaiseException(kExitException, EXCEPTION_NONCONTINUABLE, 0, nullptr);
}
int __cdecl FakeExecl(const char* program, const char* a1, const char* a2, const char* a3, const char* a4,
                      const char* a5, const char* a6, const char* a7) {
    MissionStep({6, TextHash(program), TextHash(a1), TextHash(a2), TextHash(a3), Word(a4), TextHash(a4), Word(a5),
                 TextHash(a6), Word(a7)});
    return -1;
}
void* __stdcall FakeFindFirstFile(const char* name, void* data) {
    const std::uint32_t h = MissionStep({7, TextHash(name)});
    std::memset(data, 0x3c, kFindDataBytes);
    return h % 2 == 0 ? INVALID_HANDLE_VALUE : reinterpret_cast<void*>(static_cast<std::uintptr_t>(h | 0x10));
}
int __stdcall FakeFindClose(void* find) {
    const std::uint32_t h = MissionStep({8, Word(find)});
    return h % 4 == 0 ? 0 : 1;
}
std::uint32_t __stdcall FakeGetLastError() {
    // The game's CRT (its C++ frame handler's _getptd) also calls
    // GetLastError through the import slot: those calls pass through.
    const auto caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
    if (g_exited || (caller >= kCrtCodeStart && caller < kCrtCodeEnd)) {
        return g_lastErrorImport();
    }
    const std::uint32_t h = MissionStep({9});
    static const std::uint32_t kErrors[] = {3, 3, 2, 5, 0, 1234};
    return kErrors[h % 6];
}
int __stdcall FakeMessageBox(void* window, const char* text, const char* caption, std::uint32_t type) {
    const std::uint32_t h = MissionStep({10, Word(window), Word(text), Word(caption), type});
    return h % 4 == 0 ? kIdCancel : (h % 7 == 0 ? 7 : kIdOk);
}
int __stdcall FakeCopyFile(const char* existing, const char* target, int failIfExists) {
    const std::uint32_t h = MissionStep({11, TextHash(existing), TextHash(target), static_cast<std::uint32_t>(failIfExists)});
    return h % 3 == 0 ? 0 : 1;
}
int __stdcall FakeSetFileAttributes(const char* name, std::uint32_t attributes) {
    const std::uint32_t h = MissionStep({12, TextHash(name), attributes});
    return h % 4 == 0 ? 0 : 1;
}
void* __stdcall FakeGetCurrentProcess() {
    const std::uint32_t h = MissionStep({13});
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(h));
}
int __stdcall FakeDuplicateHandle(void* sourceProcess, void* source, void* targetProcess, void** target,
                                  std::uint32_t access, int inherit, std::uint32_t options) {
    const std::uint32_t h = MissionStep({14, Word(sourceProcess), Word(source), Word(targetProcess), access,
                                         static_cast<std::uint32_t>(inherit), options});
    if (h % 4 == 0) {
        return 0;
    }
    *target = reinterpret_cast<void*>(static_cast<std::uintptr_t>(h >> 4));
    return 1;
}

template <typename T>
void SetImport(const GameGlobal<T>& slot, T value) {
    DWORD old = 0;
    VirtualProtect(&slot.get(), sizeof(value), PAGE_READWRITE, &old);
    slot.get() = value;
    VirtualProtect(&slot.get(), sizeof(value), old, &old);
}

struct SavedImports {
    MessageBoxAImport box = g_importMessageBoxA.get();
    FindFirstFileAImport findFirst = g_importFindFirstFileA.get();
    FindCloseImport findClose = g_importFindClose.get();
    GetLastErrorImport lastError = g_importGetLastError.get();
    CopyFileAImport copy = g_importCopyFileA.get();
    SetFileAttributesAImport attributes = g_importSetFileAttributesA.get();
    GetCurrentProcessImport current = g_importGetCurrentProcess.get();
    DuplicateHandleImport duplicate = g_importDuplicateHandle.get();
};

void InstallImports() {
    g_lastErrorImport = g_importGetLastError.get();
    SetImport<MessageBoxAImport>(g_importMessageBoxA, &FakeMessageBox);
    SetImport<FindFirstFileAImport>(g_importFindFirstFileA, &FakeFindFirstFile);
    SetImport<FindCloseImport>(g_importFindClose, &FakeFindClose);
    SetImport<GetLastErrorImport>(g_importGetLastError, &FakeGetLastError);
    SetImport<CopyFileAImport>(g_importCopyFileA, &FakeCopyFile);
    SetImport<SetFileAttributesAImport>(g_importSetFileAttributesA, &FakeSetFileAttributes);
    SetImport<GetCurrentProcessImport>(g_importGetCurrentProcess, &FakeGetCurrentProcess);
    SetImport<DuplicateHandleImport>(g_importDuplicateHandle, &FakeDuplicateHandle);
}

void RestoreImports(const SavedImports& saved) {
    SetImport(g_importMessageBoxA, saved.box);
    SetImport(g_importFindFirstFileA, saved.findFirst);
    SetImport(g_importFindClose, saved.findClose);
    SetImport(g_importGetLastError, saved.lastError);
    SetImport(g_importCopyFileA, saved.copy);
    SetImport(g_importSetFileAttributesA, saved.attributes);
    SetImport(g_importGetCurrentProcess, saved.current);
    SetImport(g_importDuplicateHandle, saved.duplicate);
}

void MissionCompare(test::Context& ctx, InstallMissionFn ours, int cases) {
    test::ScopedJump j1(kMissionCDInstalled, reinterpret_cast<const void*>(&FakeMissionInstalled));
    test::ScopedJump j2(kFindCDByValue, reinterpret_cast<const void*>(&FakeFindCD));
    test::ScopedJump j3(kPathString, reinterpret_cast<const void*>(&FakePathString));
    test::ScopedJump j4(kThrowWin32Error, reinterpret_cast<const void*>(&FakeThrowWin32Error));
    test::ScopedJump j5(kExit, reinterpret_cast<const void*>(&FakeExit));
    test::ScopedJump j6(kExecl, reinterpret_cast<const void*>(&FakeExecl));
    const SavedImports saved;
    InstallImports();
    scene::ThisSlot(0, 1);  // the exception's deleting destructor (flags)
    String& folder = g_gameFolder.get();
    const String savedFolder = folder;
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        if (fill.Chance(1, 4)) {
            scene::PutString(fill, kFolderOffset, kFolderTextOffset, 0xFFFFFFFFu, 0);
        } else {
            scene::PutString(fill, kFolderOffset, kFolderTextOffset, 1 + fill.Below(30), 0);
        }
        std::memcpy(initial, s, sizeof(initial));
        g_missionCase.seed = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](InstallMissionFn fn) {
            return scene::Run(initial, options, [&] {
                g_missionCalls = 0;
                g_exited = false;
                std::memcpy(&folder, scene::ScenePtr(kFolderOffset), sizeof(String));
                fn(nullptr, nullptr);
                return 0u;
            });
        };
        const scene::Result a = run(Original_CConsoleThread_InstallMissionCDGraphics);
        folder = savedFolder;
        const scene::Result b = run(ours);
        folder = savedFolder;
        if (!scene::Same(ctx, a, b, 0, "CConsoleThread_InstallMissionCDGraphics", i)) {
            break;
        }
    }
    folder = savedFolder;
    RestoreImports(saved);
}

// Wrong: the corrupt installation is reported for every copy error.
void __fastcall WrongInstallMission(void* self, void* edx) {
    __try {
        CConsoleThread_InstallMissionCDGraphics(self, edx);
    } __except (GetExceptionCode() == 0xE06D7363 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        g_importMessageBoxA.get()(nullptr, texts::kInstallationCorrupt, texts::kTheSettlers3, MB_OK);
    }
}

}  // namespace

S3RE_TEST(ConsoleMissionCD_MatchOriginal) {
    MissionCompare(ctx, &CConsoleThread_InstallMissionCDGraphics, 3000);
}

S3RE_TEST(ConsoleMissionCD_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    MissionCompare(probe, &WrongInstallMission, 600);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
