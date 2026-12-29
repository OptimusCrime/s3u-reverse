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
#include "system/files.h"
#include "system/program.h"
#include "system/threads.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "msvc6/throw.h"
#include "msvc6/format.h"
#include "msvc6/try_finally.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::host {
void __cdecl HostExit(int code);  // ../host/game_start.cpp
}  // namespace s3re::host

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::intptr_t __cdecl HostCrt_Execl(const char* path, const char* arg0, ...);  // ../msvc6/host_crt_files.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kMissionCDInstalled = 0x00413bc0;  // GameConfig::HasMissionCD
constexpr std::uintptr_t kFindCDByValue = 0x004131b0;       // GameConfig::FindCDByValue
constexpr std::uintptr_t kPathString = 0x00412b00;          // GameConfig::PathString (2: the CD drive)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;     // Win32::ThrowWin32Error (fastcall)
constexpr std::uintptr_t kExecl = 0x0061f2fe;               // _execl (CRT)
constexpr std::uintptr_t kExit = 0x0061f097;                // exit (CRT)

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

const char* CStr(const String* s) { return msvc6::detail::CStr(s); }
void Destroy(String* s) { s->Destroy(); }
void EraseAndFree(String* s) {
    s->Erase(0, msvc6::detail::Npos());
    s->Tidy(1);
}
bool AlOf(std::uint32_t eax) { return (eax & 0xff) != 0; }

[[noreturn]] void Exit(int code) {
    S3RE_CALL(kExit, host::HostExit)(code);
    S3RE_UNREACHABLE();
}

// VERIFY(expression) failed: loc = string(""), then ThrowWin32Error; the
// unwind destroys loc.
[[noreturn]] void ThrowVerifyFailed(const char* expression, std::uint32_t line) {
    const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
    String location;
    framework::ConstructFromText(&location, texts::kEmpty, &allocator);
    S3RE_TRY {
        const std::uint32_t error = LastSystemError();
        using ThrowFn = void(__fastcall*)(const char*, const char*, std::uint32_t, std::uint32_t, const String*);
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(expression, texts::kConsoleFile, line, error,
                                                                       &location);
    } S3RE_FINALLY {
        Destroy(&location);
    } S3RE_END;
    S3RE_UNREACHABLE();
}

// 0x4092ab..0x4093a9: true when the file exists.
bool MissionFileExists() {
    String path{};
    msvc6::Join(&path, &g_gameFolder.get(), texts::kMissionGfxFile.c_str());
    std::uint8_t data[kFindDataBytes];
    void* const find = FindFirst(CStr(&path), data);
    EraseAndFree(&path);
    if (find == NoFile()) {
        return false;
    }
    if (FindEnd(find) == 0) {
        ThrowVerifyFailed(texts::kBResult, kLineFindClose);
    }
    return true;
}

// 0x4093e8..0x409427: the questions; the game ends when the player cancels.
void AskForMissionCD() {
    if (AskUser(nullptr, texts::kMissionFilesMissing, texts::kTheSettlers3, kBoxQuestion) == kIdCancel) {
        Exit(kExitFailure);
    }
    while (!AlOf(g_config.get().FindCDByValue(kCDDrive))) {
        if (AskUser(nullptr, texts::kInsertMissionCD, texts::kTheSettlers3, kBoxQuestion) != kIdOk) {
            Exit(kExitFailure);
        }
    }
}

// 0x40942d..0x4095d2: the try block (states 6..17).
void CopyMissionFile() {
    String target{};
    msvc6::Join(&target, &g_gameFolder.get(), texts::kMissionGfxFile.c_str());
    S3RE_TRY {
        const char* const targetText = CStr(&target);
        String drive{};
        g_config.get().PathString(&drive, kCDDrive);
        S3RE_TRY {
            String source{};
            msvc6::Join(&source, &drive, texts::kMissionCDUpdateFile.c_str());
            S3RE_TRY {
                if (CopyFileTo(CStr(&source), targetText, 0) == 0) {
                    ThrowVerifyFailed(texts::kVerifyCopyMissionFile, kLineCopyFile);
                }
            } S3RE_FINALLY {
                if (S3RE_UNWINDING) {
                    Destroy(&source);
                }
            } S3RE_END;
            EraseAndFree(&source);
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                Destroy(&drive);
            }
        } S3RE_END;
        EraseAndFree(&drive);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Destroy(&target);
        }
    } S3RE_END;
    EraseAndFree(&target);
}

struct CaughtHResult {
    framework::CException* object = nullptr;
    void* thrown = nullptr;
    const msvc6::ThrowInfo* info = nullptr;
};

int CatchCHResult(msvc6::Thrown record, CaughtHResult* caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCHResultPointer, kCHResultPointerName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    caught->object = match.object;
    caught->thrown = match.thrown;
    caught->info = match.info;
    return msvc6::kCaught;
}

// The catch block 0x409a0e.
void HandleCopyError(const CaughtHResult& caught) {
    if (caught.object->GetCode() == kPathNotFound) {
        AskUser(nullptr, texts::kInstallationCorrupt, texts::kTheSettlers3, kBoxOk);
        msvc6::DeleteCaughtException(caught.object);
        Exit(kExitFailure);
    }
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    void* thrown = caught.thrown;
    msvc6::ThrowObject(&thrown, caught.info);
}

void TryCopyMissionFile() {
    CaughtHResult caught;
    S3RE_TRY_CATCH {
        CopyMissionFile();
    } S3RE_CATCH(CatchCHResult(S3RE_THROWN, &caught)) {
        HandleCopyError(caught);
    } S3RE_CATCH_END
}

// 0x4095da..0x4096fa.
void MakeMissionFileWritable() {
    String path{};
    msvc6::Join(&path, &g_gameFolder.get(), texts::kMissionGfxFile.c_str());
    S3RE_TRY {
        if (SetFileFlags(CStr(&path), kFileAttributeNormal) == 0) {
            ThrowVerifyFailed(texts::kVerifySetMissionFileAttributes, kLineSetAttributes);
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Destroy(&path);
        }
    } S3RE_END;
    EraseAndFree(&path);
}

// "\"" + g_gameFolder + name + "\"" through three temporaries.
struct QuotedPath {
    String quote;  // "\"" + folder
    String named;  // + name
    String full;   // + "\""
};

const char* BuildQuotedPath(QuotedPath* path, const String* name) {
    msvc6::Join(&path->quote, texts::kDoubleQuote.c_str(), &g_gameFolder.get());
    msvc6::Join(&path->named, &path->quote, name);
    msvc6::Join(&path->full, &path->named, texts::kDoubleQuote.c_str());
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
    void* const targetProcess = ThisProgram();
    void* const source = ThisProgram();
    void* const sourceProcess = ThisProgram();
    void* handle;  // written by DuplicateHandle
    if (CopyHandle(sourceProcess, source, targetProcess, &handle, kProcessAllAccess, 1, 0) ==
        0) {
        ThrowVerifyFailed(texts::kVerifyDuplicateHandle, kLineDuplicateHandle);
    }
    char number[kNumberBytes];
    msvc6::Sprintf(number, texts::kFormatUnsigned,
                                                                                         handle);
    const char* const mode = CStr(&g_convertGfxArgument.get());
    QuotedPath fileConvert{};
    QuotedPath game{};
    QuotedPath update{};
    const char* const fileConvertText = BuildQuotedPath(&fileConvert, &g_fileConvertExeName.get());
    const char* const gameText = BuildQuotedPath(&game, &g_s3ExeName.get());
    const char* const updateText = BuildQuotedPath(&update, &g_updateExeName.get());
    String program{};
    msvc6::Join(&program, &g_gameFolder.get(), &g_updateExeName.get());
    S3RE_CALL(kExecl, msvc6::HostCrt_Execl)(CStr(&program), updateText, gameText, fileConvertText, mode,
                                            texts::kConvertMode565to555.c_str(), number, nullptr);
    Destroy(&program);
    DestroyQuotedPath(&update);
    DestroyQuotedPath(&game);
    DestroyQuotedPath(&fileConvert);
    AskUser(nullptr, texts::kFileConvertError, texts::kSiedler3PatchInfo, kBoxError);
    Exit(kExitFailure);
}

}  // namespace

// Purpose: At startup with the Mission CD installed, checks that its
// graphics file is there; if not, asks for the CD, copies the file and
// starts Update.exe (with FileConvert.exe) to convert it, then ends the
// game.
void __fastcall CConsoleThread_InstallMissionCDGraphics(void* /*self*/, void*) {
    if (!AlOf(g_config.get().HasMissionCD())) {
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

using InstallMissionFn = decltype(&CConsoleThread_InstallMissionCDGraphics);
S3RE_HOOK(0x00409270, CConsoleThread_InstallMissionCDGraphics, InstallMissionFn,
          Original_CConsoleThread_InstallMissionCDGraphics, CConsoleThread_InstallMissionCDGraphics);

}  // namespace s3re::game
