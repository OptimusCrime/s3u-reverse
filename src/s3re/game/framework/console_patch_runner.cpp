// CConsoleThread::RunPatches (0x00407c30, Dirk\Console.cpp; was
// App_sub_407c30, with its false start 0x407f2a, the code after the second
// try block): thiscall, no arguments, void (EAX: ~string's; OnStart and
// OnExit 0x404b10 call it, no caller uses it). Runs the next downloaded
// update (Update.exe) or FileConvert.exe when the registry says so, at
// startup and at exit; skipped with "-nopatch" (g_optionNoPatch).
//
//   Locals: strings fileName, keyName, folder, convertValue; CRegistryKey
//   patches and patch (0x616430); lastIndex = -1 (unsigned compare),
//   converting = false, convertNumber = 0.
//   patches.Create(HKLM, g_patchesKeyPath, nullptr, 0, KEY_ALL_ACCESS, nullptr, nullptr)
//   (0x6164a0);
//   try {                                            (EH states 6..8)
//     inPatch = 0; if ValueExists("InPatch") (0x618030): inPatch =
//     QueryDword("InPatch") (0x617c40);
//     if ValueExists("Convert"): convertValue = QueryString("Convert")
//     (0x617a40, through a temporary); unless it equals "0" (0x40a0e0):
//     converting = true, convertNumber = atoi, DebugLog("PATCH: Run %i").
//   } catch (Win32::CHResult* e) { delete e; }
//   if inPatch: try {                                (states 10..14)
//     keyName = QueryString("KeyName"); patch.Open(patches' HKEY,
//     keyName, KEY_ALL_ACCESS) (0x616900); fileName = patch's "FileName".
//   } catch (CHResult* e) { delete e; inPatch = 0; }
//   (0x407f2a) if inPatch: try {                     (states 16..17)
//     if patch's "Version" == g_versionNumber: patch "Installed" = 1
//       (0x618000), patches "InPatch" = 0, "KeyName" = "" (0x617eb0, a
//       string by value), DeleteFileA(g_gameFolder + fileName), inPatch = 0;
//     else MessageBoxA(kPatchInstallError, MB_YESNO | MB_ICONEXCLAMATION)
//       == IDNO: inPatch = 0, "InPatch" = 0, "KeyName" = "",
//       DeleteDonePatchKeys(&patches) (0x408f10).
//   } catch (CHResult* e) { delete e; inPatch = 0; }
//   if !inPatch: for each sub key i < GetSubKeyCount() (read once): its name
//     (EnumKey 0x616f90, 0x400 bytes; false: next), n = atoi(name),
//     patch = GetSubKey(i) (0x617220, operator= 0x618260, the temporary
//     destroyed); try {                              (states 20..24)
//       if n != 0 && n < lastIndex && patch's "Installed" == 0: "FileName"
//       read and dropped, "Version" read and dropped, lastIndex = n,
//       fileName = "FileName", keyName = name.
//     } catch (CHResult* e) { delete e; }
//   nothing to run (lastIndex == -1 && !inPatch):
//     converting && convertNumber <= 3: patches "Convert" = sprintf("%i",
//       convertNumber), Close (0x616b20), DebugLog("PATCH: Starte
//       Convert"), Update.exe started with FileConvert.exe (as
//       InstallMissionCDGraphics 0x409270 does, VERIFY line 0x41d), then
//       an error box and exit(-1);
//     otherwise convertNumber != 0: the "run FileConvert" box;
//   otherwise: "InPatch" = inPatch + 1, "KeyName" = keyName, "Convert" =
//   "1", Close; CopyFileA(folder + "Patches\" + fileName, folder +
//   fileName, FALSE) (result not checked); Update.exe started with the
//   patch file (VERIFY DuplicateHandle line 0x402); an error box, exit(-1).
//
// The strings' unwind actions (states 0..5, the temporaries of the try
// blocks, the VERIFY's location string) are mirrored with __finally.
//
// Known differences (uninitialized frame bytes): the allocator bytes of
// fileName, keyName and folder (the original's [ebp-0x11] before it is
// cleared), of the sub key's name temporary and of the VERIFY's location
// string ([ebp-0x12]) are 0 in ours; string(keyName, 0, npos) (0x408cc0)
// takes the low byte of keyName's address as its allocator byte, so the
// "KeyName" argument's allocator byte differs (the argument is destroyed by
// SetString; nothing reads it).

#include "game/framework/console_thread_layout.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "system/files.h"
#include "system/handles.h"
#include "system/program.h"
#include "system/registry.h"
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
#include <cstdio>
#include <cstring>
#include <string>

// Our replacements called here (S3RE_CALL, game/call.h).
// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __cdecl Crt_atoi(const char* text);                                               // ../msvc6/crt_misc.cpp
std::intptr_t __cdecl HostCrt_Execl(const char* path, const char* arg0, ...);  // ../msvc6/host_crt_files.cpp
}  // namespace s3re::msvc6

namespace s3re::host {
void __cdecl HostExit(int code);  // ../host/game_start.cpp
}  // namespace s3re::host

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
s3re::msvc6::String* __fastcall Win32_CRegistryKey_QueryString(framework::CRegistryKey* self, void* /*edx*/, s3re::msvc6::String* result,
                                                        const s3re::msvc6::String* name);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_SetString(framework::CRegistryKey* self, void* /*edx*/, const s3re::msvc6::String* name,
                                                      msvc6::String value,
                                                      std::uint32_t expand);  // framework/win32_registry.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kKeyConstruct = 0x00616430;   // Win32::CRegistryKey::CRegistryKey
constexpr std::uintptr_t kKeyDestruct = 0x00616490;    // Win32::CRegistryKey::~CRegistryKey
constexpr std::uintptr_t kKeyCreate = 0x006164a0;      // Win32::CRegistryKey::Create
constexpr std::uintptr_t kKeyOpen = 0x00616900;        // Win32::CRegistryKey::Open
constexpr std::uintptr_t kKeyClose = 0x00616b20;       // Win32::CRegistryKey::Close
constexpr std::uintptr_t kKeyAssign = 0x00618260;      // Win32::CRegistryKey::operator=
constexpr std::uintptr_t kValueExists = 0x00618030;    // Win32::CRegistryKey::ValueExists
constexpr std::uintptr_t kQueryDword = 0x00617c40;     // Win32::CRegistryKey::QueryDword
constexpr std::uintptr_t kQueryString = 0x00617a40;    // Win32::CRegistryKey::QueryString (by value)
constexpr std::uintptr_t kSetDword = 0x00618000;       // Win32::CRegistryKey::SetDword
constexpr std::uintptr_t kSetString = 0x00617eb0;      // Win32::CRegistryKey::SetString (a string by value)
constexpr std::uintptr_t kSubKeyCount = 0x006171f0;    // Win32::CRegistryKey::GetSubKeyCount
constexpr std::uintptr_t kEnumKey = 0x00616f90;        // Win32::CRegistryKey::EnumKey
constexpr std::uintptr_t kGetSubKey = 0x00617220;      // Win32::CRegistryKey::GetSubKey (by value)
constexpr std::uintptr_t kDeleteDonePatchKeys = 0x00408f10;  // CConsoleThread::DeleteDonePatchKeys
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;  // Win32::ThrowWin32Error (fastcall)
constexpr std::uintptr_t kAtoi = 0x0061f39d;           // atoi (CRT)
constexpr std::uintptr_t kSprintf = 0x0061f27e;        // sprintf (CRT)
constexpr std::uintptr_t kExecl = 0x0061f2fe;          // _execl (CRT)
constexpr std::uintptr_t kExit = 0x0061f097;           // exit (CRT)

constexpr std::uint32_t kKeyAllAccess = kRegistryAllAccess;
constexpr std::uint32_t kNoIndex = 0xFFFFFFFFu;        // lastIndex before a pending patch is found
constexpr std::int32_t kMaxConvertRuns = 3;
constexpr std::uint32_t kBoxYesNoWarning = 0x34;       // MB_YESNO | MB_ICONEXCLAMATION
constexpr std::uint32_t kBoxError = 0x10;              // MB_ICONHAND
constexpr int kIdNo = 7;
constexpr std::uint32_t kProcessAllAccess = 0x1f0fff;  // raw-ok: PROCESS_ALL_ACCESS of the old SDK
constexpr std::uint32_t kLineConvertHandle = 0x41d;    // the VERIFYs' lines in Console.cpp
constexpr std::uint32_t kLinePatchHandle = 0x402;
constexpr std::size_t kKeyNameBytes = 0x400;
constexpr std::size_t kNumberBytes = 0x400;
constexpr int kExitFailure = -1;

constexpr char kCHResultPointerName[] = ".PAVCHResult@Win32@@";

const char* CStr(const String* s) { return msvc6::detail::CStr(s); }
std::uint32_t Npos() { return msvc6::detail::Npos(); }
bool AlOf(std::uint32_t eax) { return (eax & 0xff) != 0; }
void Destroy(String* s) { s->Destroy(); }
void TidyFree(String* s) { s->TidyFree(); }
// The out-of-line erase (0x407b10), then _Tidy(true).
void EraseAndFree(String* s) {
    s->Erase(0, Npos());
    s->Tidy(1);
}
void Assign(String* target, const String* source) {
    msvc6::String_AssignSubstr(target, nullptr, source, 0, Npos());
}

[[noreturn]] void Exit(int code) {
    S3RE_CALL(kExit, host::HostExit)(code);
    S3RE_UNREACHABLE();
}

const String* ValueName(const String& name) { return &name; }

// The by-value string argument of SetString (the callee destroys it).
void SetString(framework::CRegistryKey* key, const String& name, const String& value) {
    S3RE_CALL(kSetString, Win32_CRegistryKey_SetString)(key, nullptr, ValueName(name), value, 0);
}
void SetText(framework::CRegistryKey* key, const String& name, const char* text) {
    String value{};
    value.FromChars(text, 0xFFFFFFFFu);
    SetString(key, name, value);
}

int CatchCHResult(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCHResultPointer, kCHResultPointerName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// target = key's value `name` (QueryString's result in a temporary that
// is assigned, then erased and freed; ~string when the assignment throws,
// _Tidy_free while it is erased: the original's unwind actions).
void ReadString(framework::CRegistryKey* key, const String& name, String* target) {
    String temp{};
    S3RE_CALL(kQueryString, Win32_CRegistryKey_QueryString)(key, nullptr, &temp, ValueName(name));
    S3RE_TRY {
        if (target != nullptr) {
            Assign(target, &temp);
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Destroy(&temp);
        }
    } S3RE_END;
    S3RE_TRY {
        EraseAndFree(&temp);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            TidyFree(&temp);
        }
    } S3RE_END;
}

struct Runner {
    CConsoleThread* self;
    String fileName;      // the patch's file (in the game folder)
    msvc6::ObjectBytes<framework::CRegistryKey> patches;  // the patches' key
    msvc6::ObjectBytes<framework::CRegistryKey> patch;    // one patch's sub key
    String keyName;       // its name
    String folder;        // a copy of g_gameFolder
    String convertValue;  // the "Convert" value
    std::uint32_t lastIndex;
    std::uint32_t inPatch;
    bool converting;
    std::int32_t convertNumber;
};

// 0x407d15..0x407e25: the first try block's body.
void ReadPatchSettings(Runner* r) {
    r->inPatch = 0;
    if (AlOf(r->patches->ValueExists(CStr(&g_patchInPatchValueName.get())))) {
        r->inPatch = r->patches->QueryDword(ValueName(g_patchInPatchValueName));
    }
    if (!AlOf(r->patches->ValueExists(CStr(&g_patchConvertValueName.get())))) {
        return;
    }
    ReadString(r->patches.get(), g_patchConvertValueName, &r->convertValue);
    if (static_cast<std::uint32_t>(r->convertValue.CompareText(texts::kZeroText.c_str())) != 0) {
        r->converting = true;
        r->convertNumber = S3RE_CALL(kAtoi, msvc6::Crt_atoi)(CStr(&r->convertValue));
        GameDebugLog(texts::kPatchRunLog, r->convertNumber);
    }
}

// 0x407e3a..0x407efb: the patch being installed.
void OpenCurrentPatch(Runner* r) {
    ReadString(r->patches.get(), g_patchKeyNameValueName, &r->keyName);
    const char* const name = CStr(&r->keyName);
    r->patch->Open(r->patches->GetHandle(), name, kKeyAllAccess);
    ReadString(r->patch.get(), g_patchFileValueName, &r->fileName);
}

// 0x407f3e..0x407fe3 and 0x40819f..0x4081fa.
void CheckCurrentPatch(Runner* r) {
    if (static_cast<std::int32_t>(r->patch->QueryDword(ValueName(g_patchValue7a7758Name))) == g_versionNumber.get()) {
        r->patch->SetDword(ValueName(g_patchDoneValueName), 1);
        r->patches->SetDword(ValueName(g_patchInPatchValueName), 0);
        SetText(r->patches.get(), g_patchKeyNameValueName, texts::kEmpty);
        String path{};
        msvc6::Join(&path, &g_gameFolder.get(), &r->fileName);
        RemoveFile(CStr(&path));
        S3RE_TRY {
            EraseAndFree(&path);
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                TidyFree(&path);
            }
        } S3RE_END;
        r->inPatch = 0;
        return;
    }
    if (AskUser(nullptr, texts::kPatchInstallError, texts::kSiedler3PatchInfo, kBoxYesNoWarning) !=
        kIdNo) {
        return;
    }
    r->inPatch = 0;
    r->patches->SetDword(ValueName(g_patchInPatchValueName), 0);
    SetText(r->patches.get(), g_patchKeyNameValueName, texts::kEmpty);
    r->self->DeleteDonePatchKeys(r->patches.get());
}

// 0x408079..0x408192: sub key `name` (number n) as the pending patch.
void ConsiderSubKey(Runner* r, std::uint32_t number, const char* name) {
    if (number == 0 || number >= r->lastIndex) {
        return;
    }
    if (r->patch->QueryDword(ValueName(g_patchDoneValueName)) != 0) {
        return;
    }
    ReadString(r->patch.get(), g_patchFileValueName, nullptr);
    r->patch->QueryDword(ValueName(g_patchValue7a7758Name));
    r->lastIndex = number;
    ReadString(r->patch.get(), g_patchFileValueName, &r->fileName);
    const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
    String temp{};
    msvc6::String_FromText(&temp, nullptr, name, &allocator);
    S3RE_TRY {
        Assign(&r->keyName, &temp);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            TidyFree(&temp);
        }
    } S3RE_END;
    temp.Tidy(1);
}

template <typename Body>
bool TryCHResult(Body body) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        body();
    } S3RE_CATCH(CatchCHResult(S3RE_THROWN, &caught)) {
        msvc6::DeleteCaughtException(caught);
        return false;
    } S3RE_CATCH_END
    return true;
}

// 0x408042..0x408074: patch = patches.GetSubKey(index), through a temporary.
void OpenSubKey(Runner* r, std::uint32_t index) {
    msvc6::ObjectBytes<framework::CRegistryKey> temp{};
    r->patches->GetSubKey(temp.get(), index);
    S3RE_TRY {
        r->patch->Assign(temp.get());
    } S3RE_FINALLY {
        temp->Destroy();
    } S3RE_END;
}

// 0x407ff8..0x408264: the lowest-numbered patch not installed yet.
void FindPendingPatch(Runner* r) {
    const std::int32_t count =
        static_cast<std::int32_t>(r->patches->GetSubKeyCount());
    for (std::int32_t i = 0; i < count; ++i) {
        char name[kKeyNameBytes];
        std::uint32_t size = kKeyNameBytes;
        if (!AlOf(r->patches->EnumKey(i, name, &size, nullptr, nullptr, nullptr))) {
            continue;
        }
        const auto number = static_cast<std::uint32_t>(S3RE_CALL(kAtoi, msvc6::Crt_atoi)(name));
        OpenSubKey(r, static_cast<std::uint32_t>(i));
        TryCHResult([&] { ConsiderSubKey(r, number, name); });
    }
}

// VERIFY(expression) failed: location = string(""), then ThrowWin32Error;
// the unwind destroys the location string.
[[noreturn]] void ThrowVerifyFailed(std::uint32_t line) {
    const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
    String location;
    framework::ConstructFromText(&location, texts::kEmpty, &allocator);
    S3RE_TRY {
        const std::uint32_t error = LastSystemError();
        using ThrowFn = void(__fastcall*)(const char*, const char*, std::uint32_t, std::uint32_t, const String*);
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kVerifyDuplicateHandle,
                                                                       texts::kConsoleFile, line, error, &location);
    } S3RE_FINALLY {
        Destroy(&location);
    } S3RE_END;
    S3RE_UNREACHABLE();
}

// A handle of this process that the started program inherits, as text.
void InheritableProcessHandle(char* number, std::uint32_t line) {
    void* const targetProcess = ThisProgram();
    void* const source = ThisProgram();
    void* const sourceProcess = ThisProgram();
    void* handle;  // written by DuplicateHandle
    if (CopyHandle(sourceProcess, source, targetProcess, &handle, kProcessAllAccess, 1, 0) ==
        0) {
        ThrowVerifyFailed(line);
    }
    msvc6::Sprintf(number, texts::kFormatUnsigned,
                                                                                         handle);
}

// "\"" + folder + name + "\"" through three temporaries.
struct QuotedPath {
    String quote;  // "\"" + folder
    String named;  // + name
    String full;   // + "\""
};

const char* BuildQuotedPath(QuotedPath* path, const String* folder, const String* name) {
    msvc6::Join(&path->quote, texts::kDoubleQuote.c_str(), folder);
    msvc6::Join(&path->named, &path->quote, name);
    msvc6::Join(&path->full, &path->named, texts::kDoubleQuote.c_str());
    return CStr(&path->full);
}

// 0x40828c..0x4086c1: FileConvert.exe through Update.exe; the game ends.
[[noreturn]] void RunFileConvert(Runner* r) {
    char text[kNumberBytes];
    msvc6::Sprintf(text, texts::kIntFormat,
                                                                                       r->convertNumber);
    SetText(r->patches.get(), g_patchConvertValueName, text);
    r->patches->Close();
    GameDebugLog(texts::kPatchStartConvert);
    Assign(&r->folder, &g_gameFolder.get());
    char number[kNumberBytes];
    InheritableProcessHandle(number, kLineConvertHandle);
    const char* const mode = CStr(&g_convertGfxArgument.get());
    QuotedPath fileConvert{};
    QuotedPath game{};
    QuotedPath update{};
    const char* const fileConvertText = BuildQuotedPath(&fileConvert, &r->folder, &g_fileConvertExeName.get());
    const char* const gameText = BuildQuotedPath(&game, &r->folder, &g_s3ExeName.get());
    const char* const updateText = BuildQuotedPath(&update, &r->folder, &g_updateExeName.get());
    String program{};
    msvc6::Join(&program, &r->folder, &g_updateExeName.get());
    S3RE_CALL(kExecl, msvc6::HostCrt_Execl)(CStr(&program), updateText, gameText, fileConvertText, mode, texts::kConvertMode565to555.c_str(), number, nullptr);
    EraseAndFree(&program);
    EraseAndFree(&update.full);
    EraseAndFree(&update.named);
    EraseAndFree(&update.quote);
    EraseAndFree(&game.full);
    EraseAndFree(&game.named);
    EraseAndFree(&game.quote);
    EraseAndFree(&fileConvert.full);
    Destroy(&fileConvert.named);
    Destroy(&fileConvert.quote);
    AskUser(nullptr, texts::kFileConvertError, texts::kSiedler3PatchInfo, kBoxError);
    Exit(kExitFailure);
}

// 0x408743..0x408cb3: the patch through Update.exe; the game ends.
[[noreturn]] void RunPatch(Runner* r) {
    r->patches->SetDword(ValueName(g_patchInPatchValueName), r->inPatch + 1);
    String keyName{};
    keyName.FromSubstrDefault(&r->keyName, 0, 0xFFFFFFFFu);
    SetString(r->patches.get(), g_patchKeyNameValueName, keyName);
    SetText(r->patches.get(), g_patchConvertValueName, texts::kOneText);
    r->patches->Close();
    Assign(&r->folder, &g_gameFolder.get());
    String target{};
    msvc6::Join(&target, &r->folder, &r->fileName);
    String patchesFolder{};
    msvc6::Join(&patchesFolder, &r->folder, texts::kPatchesFolder.c_str());
    String source{};
    msvc6::Join(&source, &patchesFolder, &r->fileName);
    CopyFileTo(CStr(&source), CStr(&target), 0);
    EraseAndFree(&source);
    EraseAndFree(&patchesFolder);
    EraseAndFree(&target);
    char number[kNumberBytes];
    InheritableProcessHandle(number, kLinePatchHandle);
    String logText{};  // "PATCH: Starte Patch " + file, built and dropped (the log call is not in the build)
    msvc6::Join(&logText, texts::kPatchStartPatch.c_str(), &r->fileName);
    EraseAndFree(&logText);
    QuotedPath file{};
    QuotedPath game{};
    QuotedPath update{};
    const char* const fileText = BuildQuotedPath(&file, &r->folder, &r->fileName);
    const char* const gameText = BuildQuotedPath(&game, &r->folder, &g_s3ExeName.get());
    const char* const updateText = BuildQuotedPath(&update, &r->folder, &g_updateExeName.get());
    String program{};
    msvc6::Join(&program, &r->folder, &g_updateExeName.get());
    S3RE_CALL(kExecl, msvc6::HostCrt_Execl)(CStr(&program), updateText, gameText, fileText, number, nullptr);
    EraseAndFree(&program);
    EraseAndFree(&update.full);
    EraseAndFree(&update.named);
    EraseAndFree(&update.quote);
    EraseAndFree(&game.full);
    EraseAndFree(&game.named);
    EraseAndFree(&game.quote);
    EraseAndFree(&file.full);
    EraseAndFree(&file.named);
    EraseAndFree(&file.quote);
    AskUser(nullptr, texts::kUpdateStartError, texts::kSiedler3PatchInfo, kBoxError);
    Exit(kExitFailure);
}

// 0x407cec..0x4086d8: with the locals made.
void RunWithLocals(Runner* r) {
    if (g_optionNoPatch.get() != 0) {
        return;
    }
    r->patches->Create(LocalMachineKey(), CStr(&g_patchesKeyPath.get()), nullptr, 0, kKeyAllAccess, nullptr, nullptr);
    TryCHResult([r] { ReadPatchSettings(r); });
    if (r->inPatch != 0 && !TryCHResult([r] { OpenCurrentPatch(r); })) {
        r->inPatch = 0;
    }
    if (r->inPatch != 0 && !TryCHResult([r] { CheckCurrentPatch(r); })) {
        r->inPatch = 0;
    }
    if (r->inPatch == 0) {
        FindPendingPatch(r);
        if (r->lastIndex == kNoIndex && r->inPatch == 0) {
            if (r->converting && r->convertNumber <= kMaxConvertRuns) {
                RunFileConvert(r);
            }
            if (r->convertNumber != 0) {
                AskUser(nullptr, texts::kRunFileConvert, texts::kSettlers3PatchInfo, kBoxError);
            }
            return;
        }
    }
    RunPatch(r);
}

// The locals in the original's order (EH states 0..5): each destroyed
// when the function ends, also by an exception.
void RunWithStrings(Runner* r) {
    const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
    framework::MakeEmpty(&r->keyName, allocator);
    S3RE_TRY {
        framework::MakeEmpty(&r->folder, allocator);
        S3RE_TRY {
            r->converting = false;
            framework::MakeEmpty(&r->convertValue, 0);
            S3RE_TRY {
                r->convertNumber = 0;
                RunWithLocals(r);
            } S3RE_FINALLY {
                Destroy(&r->convertValue);
            } S3RE_END;
        } S3RE_FINALLY {
            Destroy(&r->folder);
        } S3RE_END;
    } S3RE_FINALLY {
        Destroy(&r->keyName);
    } S3RE_END;
}

}  // namespace

// Purpose: At startup (and at exit) runs the next downloaded update with
// Update.exe, or FileConvert.exe when the registry asks for a graphics
// conversion, and handles an update that failed; the game ends when one
// is started.
void __fastcall CConsoleThread_RunPatches(s3re::game::CConsoleThread* self, void*) {
    Runner r{};
    r.self = self;
    const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
    framework::MakeEmpty(&r.fileName, allocator);
    S3RE_TRY {
        r.lastIndex = kNoIndex;
        r.patches->Construct();
        S3RE_TRY {
            r.patch->Construct();
            S3RE_TRY {
                RunWithStrings(&r);
            } S3RE_FINALLY {
                r.patch->Destroy();
            } S3RE_END;
        } S3RE_FINALLY {
            r.patches->Destroy();
        } S3RE_END;
    } S3RE_FINALLY {
        Destroy(&r.fileName);
    } S3RE_END;
}

using RunPatchesFn = decltype(&CConsoleThread_RunPatches);
S3RE_HOOK(0x00407c30, CConsoleThread_RunPatches, RunPatchesFn, Original_CConsoleThread_RunPatches,
          CConsoleThread_RunPatches);

}  // namespace s3re::game
