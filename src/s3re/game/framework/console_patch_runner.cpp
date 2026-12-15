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
//   patches.Create(HKLM, g_patchesKeyPath, 0, 0, KEY_ALL_ACCESS, 0, 0)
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
#include "game/framework/framework_layout.h"

#include <windows.h>

#include <intrin.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

// Our replacements called here (S3RE_CALL, game/call.h).
// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __fastcall String_CompareText(const String* self, void* /*edx*/, const char* s);  // ../msvc6/string.cpp
std::int32_t __cdecl Crt_atoi(const char* text);                                               // ../msvc6/crt_misc.cpp
void __cdecl Crt_sprintf();                                                    // ../msvc6/crt_format.cpp
std::intptr_t __cdecl HostCrt_Execl(const char* path, const char* arg0, ...);  // ../msvc6/host_crt_files.cpp
}  // namespace s3re::msvc6

namespace s3re::host {
void __cdecl HostExit(int code);  // ../host/host_mode.cpp
}  // namespace s3re::host

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CRegistryKey_QueryString(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t result,
                                                        std::uint32_t name);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_ValueExists(framework::CRegistryKey* self, void* /*edx*/,
                                                        std::uint32_t name);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_QueryDword(framework::CRegistryKey* self, void* /*edx*/,
                                                       std::uint32_t name);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Open(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t parent, std::uint32_t subKey,
                                                 std::uint32_t sam);  // framework/win32_registry.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);        // framework/folded_getters.cpp
std::uint32_t __fastcall Win32_CRegistryKey_SetDword(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t name,
                                                     std::uint32_t value);  // framework/win32_registry.cpp
void __fastcall CConsoleThread_DeleteDonePatchKeys(void* /*self*/, void*,
                                                   const void* key);  // framework/console_patch_keys.cpp
std::uint32_t __fastcall Win32_CRegistryKey_GetSubKey(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t result,
                                                      std::uint32_t index);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Assign(framework::CRegistryKey* self, void* /*edx*/,
                                                   std::uint32_t other);                // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Destroy(void* self, void* /*edx*/);         // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_GetSubKeyCount(framework::CRegistryKey* self, void* /*edx*/);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_EnumKey(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t index, std::uint32_t name,
                                                    std::uint32_t nameLength, std::uint32_t keyClass,
                                                    std::uint32_t classLength,
                                                    std::uint32_t lastWrite);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Close(framework::CRegistryKey* self, void* /*edx*/);  // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Create(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t parent,
                                                   std::uint32_t subKey, std::uint32_t keyClass, std::uint32_t options,
                                                   std::uint32_t sam, std::uint32_t security,
                                                   std::uint32_t disposition);     // framework/win32_registry.cpp
std::uint32_t __fastcall Win32_CRegistryKey_Construct(void* self, void* /*edx*/);  // framework/framework_small.cpp
std::uint32_t __fastcall Win32_CRegistryKey_SetString(framework::CRegistryKey* self, void* /*edx*/, std::uint32_t name,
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
constexpr std::uintptr_t kKeyHandle = 0x00618250;      // Folded_GetMember4 (the HKEY)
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
constexpr std::uintptr_t kCompareText = 0x0040a0e0;    // std::string::compare_cstr
constexpr std::uintptr_t kFromTextN = 0x00401a10;      // std::string::string_from_cstr (s, n)
constexpr std::uintptr_t kFromSubstrDefault = 0x00408cc0;  // std::string::string_substr_default
constexpr std::uintptr_t kConcatChars = 0x00401c70;    // std::string::string_concat_cstr (fastcall)
constexpr std::uintptr_t kConcatString = 0x004077f0;   // std::string::string_concat_string (fastcall)
constexpr std::uintptr_t kConcatCharsLeft = 0x00408e50;  // std::string::string_concat_cstr_left (fastcall)
constexpr std::uintptr_t kErase = 0x00407b10;          // std::string::erase
constexpr std::uintptr_t kTidy = 0x00402170;           // std::string::_Tidy
constexpr std::uintptr_t kTidyFree = 0x00401d20;       // std::string::_Tidy_free (unwind actions)
constexpr std::uintptr_t kDestroy = 0x00401b60;        // std::string::~string
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;  // Win32::ThrowWin32Error (fastcall)
constexpr std::uintptr_t kAtoi = 0x0061f39d;           // atoi (CRT)
constexpr std::uintptr_t kSprintf = 0x0061f27e;        // sprintf (CRT)
constexpr std::uintptr_t kExecl = 0x0061f2fe;          // _execl (CRT)
constexpr std::uintptr_t kExit = 0x0061f097;           // exit (CRT)

constexpr std::uint32_t kHkeyLocalMachine = 0x80000002u;
constexpr std::uint32_t kKeyAllAccess = KEY_ALL_ACCESS;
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

// Win32::CRegistryKey: its vtable and the HKEY (0: none open).
struct RegistryKey {
    std::uint32_t vtable;
    std::uint32_t hkey;
};
static_assert(sizeof(RegistryKey) == 8);

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, const void* self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

template <typename Target, typename Left, typename Right>
void CallConcat(Target address, String* result, Left left, Right right) {
    using Fn = void*(__fastcall*)(String*, std::uint32_t, std::uint32_t);
    reinterpret_cast<Fn>(address)(result, Word(left), Word(right));
}

const char* CStr(const String* s) { return msvc6::detail::CStr(s); }
std::uint32_t Npos() { return msvc6::detail::Npos(); }
bool AlOf(std::uint32_t eax) { return (eax & 0xff) != 0; }
void Destroy(String* s) { CallThis(S3RE_CALL(kDestroy, msvc6::String_Destroy), s); }
void TidyFree(String* s) { CallThis(S3RE_CALL(kTidyFree, msvc6::String_TidyFree), s); }
// The out-of-line erase (0x407b10), then _Tidy(true).
void EraseAndFree(String* s) {
    CallThis(S3RE_CALL(kErase, msvc6::String_Erase), s, 0, Npos());
    CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), s, 1);
}
void Assign(String* target, const String* source) {
    msvc6::String_AssignSubstr(target, nullptr, source, 0, Npos());
}

[[noreturn]] void Exit(int code) {
    S3RE_CALL(kExit, host::HostExit)(code);
    __assume(0);
}

const String* ValueName(const String& name) { return &name; }

// The by-value string argument of SetString (the callee destroys it).
void SetString(const RegistryKey* key, const String& name, const String& value) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, const String*, String, std::uint32_t);
    S3RE_CALL_AS(kSetString, Win32_CRegistryKey_SetString, Fn)(key, nullptr, ValueName(name), value, 0);
}
void SetText(const RegistryKey* key, const String& name, const char* text) {
    String value{};
    CallThis(S3RE_CALL(kFromTextN, msvc6::String_FromChars), &value, Word(text), 0xFFFFFFFFu);
    SetString(key, name, value);
}

int CatchCHResult(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCHResultPointer, kCHResultPointerName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// target = key's value `name` (QueryString's result in a temporary that
// is assigned, then erased and freed; ~string when the assignment throws,
// _Tidy_free while it is erased: the original's unwind actions).
void ReadString(const RegistryKey* key, const String& name, String* target) {
    String temp{};
    CallThis(S3RE_CALL(kQueryString, Win32_CRegistryKey_QueryString), key, Word(&temp), Word(ValueName(name)));
    __try {
        if (target != nullptr) {
            Assign(target, &temp);
        }
    } __finally {
        if (AbnormalTermination()) {
            Destroy(&temp);
        }
    }
    __try {
        EraseAndFree(&temp);
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(&temp);
        }
    }
}

struct Runner {
    void* self;
    String fileName;      // the patch's file (in the game folder)
    RegistryKey patches;  // the patches' key
    RegistryKey patch;    // one patch's sub key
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
    if (AlOf(CallThis(S3RE_CALL(kValueExists, Win32_CRegistryKey_ValueExists), &r->patches,
                      Word(CStr(&g_patchInPatchValueName.get()))))) {
        r->inPatch = CallThis(S3RE_CALL(kQueryDword, Win32_CRegistryKey_QueryDword), &r->patches,
                              Word(ValueName(g_patchInPatchValueName)));
    }
    if (!AlOf(CallThis(S3RE_CALL(kValueExists, Win32_CRegistryKey_ValueExists), &r->patches,
                       Word(CStr(&g_patchConvertValueName.get()))))) {
        return;
    }
    ReadString(&r->patches, g_patchConvertValueName, &r->convertValue);
    if (CallThis(S3RE_CALL(kCompareText, msvc6::String_CompareText), &r->convertValue,
                 Word(texts::kZeroText.c_str())) != 0) {
        r->converting = true;
        r->convertNumber = S3RE_CALL(kAtoi, msvc6::Crt_atoi)(CStr(&r->convertValue));
        GameDebugLog(texts::kPatchRunLog, r->convertNumber);
    }
}

// 0x407e3a..0x407efb: the patch being installed.
void OpenCurrentPatch(Runner* r) {
    ReadString(&r->patches, g_patchKeyNameValueName, &r->keyName);
    const char* const name = CStr(&r->keyName);
    CallThis(S3RE_CALL(kKeyOpen, Win32_CRegistryKey_Open), &r->patch,
             CallThis(S3RE_CALL(kKeyHandle, Folded_GetMember4), &r->patches), Word(name), kKeyAllAccess);
    ReadString(&r->patch, g_patchFileValueName, &r->fileName);
}

// 0x407f3e..0x407fe3 and 0x40819f..0x4081fa.
void CheckCurrentPatch(Runner* r) {
    if (static_cast<std::int32_t>(CallThis(S3RE_CALL(kQueryDword, Win32_CRegistryKey_QueryDword), &r->patch,
                                           Word(ValueName(g_patchValue7a7758Name)))) == g_versionNumber.get()) {
        CallThis(S3RE_CALL(kSetDword, Win32_CRegistryKey_SetDword), &r->patch, Word(ValueName(g_patchDoneValueName)),
                 1);
        CallThis(S3RE_CALL(kSetDword, Win32_CRegistryKey_SetDword), &r->patches,
                 Word(ValueName(g_patchInPatchValueName)), 0);
        SetText(&r->patches, g_patchKeyNameValueName, texts::kEmpty);
        String path{};
        CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &path, &g_gameFolder.get(), &r->fileName);
        g_importDeleteFileA.get()(CStr(&path));
        __try {
            EraseAndFree(&path);
        } __finally {
            if (AbnormalTermination()) {
                TidyFree(&path);
            }
        }
        r->inPatch = 0;
        return;
    }
    if (g_importMessageBoxA.get()(nullptr, texts::kPatchInstallError, texts::kSiedler3PatchInfo, kBoxYesNoWarning) !=
        kIdNo) {
        return;
    }
    r->inPatch = 0;
    CallThis(S3RE_CALL(kSetDword, Win32_CRegistryKey_SetDword), &r->patches, Word(ValueName(g_patchInPatchValueName)),
             0);
    SetText(&r->patches, g_patchKeyNameValueName, texts::kEmpty);
    CallThis(S3RE_CALL(kDeleteDonePatchKeys, CConsoleThread_DeleteDonePatchKeys), r->self, Word(&r->patches));
}

// 0x408079..0x408192: sub key `name` (number n) as the pending patch.
void ConsiderSubKey(Runner* r, std::uint32_t number, const char* name) {
    if (number == 0 || number >= r->lastIndex) {
        return;
    }
    if (CallThis(S3RE_CALL(kQueryDword, Win32_CRegistryKey_QueryDword), &r->patch,
                 Word(ValueName(g_patchDoneValueName))) != 0) {
        return;
    }
    ReadString(&r->patch, g_patchFileValueName, nullptr);
    CallThis(S3RE_CALL(kQueryDword, Win32_CRegistryKey_QueryDword), &r->patch, Word(ValueName(g_patchValue7a7758Name)));
    r->lastIndex = number;
    ReadString(&r->patch, g_patchFileValueName, &r->fileName);
    const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
    String temp{};
    msvc6::String_FromText(&temp, nullptr, name, &allocator);
    __try {
        Assign(&r->keyName, &temp);
    } __finally {
        if (AbnormalTermination()) {
            TidyFree(&temp);
        }
    }
    CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), &temp, 1);
}

template <typename Body>
bool TryCHResult(Body body) {
    void* caught = nullptr;
    __try {
        body();
    } __except (CatchCHResult(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
        return false;
    }
    return true;
}

// 0x408042..0x408074: patch = patches.GetSubKey(index), through a temporary.
void OpenSubKey(Runner* r, std::uint32_t index) {
    RegistryKey temp{};
    CallThis(S3RE_CALL(kGetSubKey, Win32_CRegistryKey_GetSubKey), &r->patches, Word(&temp), index);
    __try {
        CallThis(S3RE_CALL(kKeyAssign, Win32_CRegistryKey_Assign), &r->patch, Word(&temp));
    } __finally {
        CallThis(S3RE_CALL(kKeyDestruct, Win32_CRegistryKey_Destroy), &temp);
    }
}

// 0x407ff8..0x408264: the lowest-numbered patch not installed yet.
void FindPendingPatch(Runner* r) {
    const std::int32_t count =
        static_cast<std::int32_t>(CallThis(S3RE_CALL(kSubKeyCount, Win32_CRegistryKey_GetSubKeyCount), &r->patches));
    for (std::int32_t i = 0; i < count; ++i) {
        char name[kKeyNameBytes];
        std::uint32_t size = kKeyNameBytes;
        if (!AlOf(CallThis(S3RE_CALL(kEnumKey, Win32_CRegistryKey_EnumKey), &r->patches, i, Word(name), Word(&size), 0,
                           0, 0))) {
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
    __try {
        const std::uint32_t error = g_importGetLastError.get()();
        using ThrowFn = void(__fastcall*)(const char*, const char*, std::uint32_t, std::uint32_t, const String*);
        S3RE_CALL_AS(kThrowWin32Error, Win32_ThrowWin32Error, ThrowFn)(texts::kVerifyDuplicateHandle,
                                                                       texts::kConsoleFile, line, error, &location);
    } __finally {
        Destroy(&location);
    }
    __assume(0);
}

// A handle of this process that the started program inherits, as text.
void InheritableProcessHandle(char* number, std::uint32_t line) {
    const GetCurrentProcessImport current = g_importGetCurrentProcess.get();
    void* const targetProcess = current();
    void* const source = current();
    void* const sourceProcess = current();
    void* handle;  // written by DuplicateHandle
    if (g_importDuplicateHandle.get()(sourceProcess, source, targetProcess, &handle, kProcessAllAccess, TRUE, 0) ==
        0) {
        ThrowVerifyFailed(line);
    }
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, int(__cdecl*)(char*, const char*, void*))(number, texts::kFormatUnsigned,
                                                                                         handle);
}

// "\"" + folder + name + "\"" through three temporaries.
struct QuotedPath {
    String quote;  // "\"" + folder
    String named;  // + name
    String full;   // + "\""
};

const char* BuildQuotedPath(QuotedPath* path, const String* folder, const String* name) {
    CallConcat(S3RE_CALL(kConcatCharsLeft, msvc6::String_ConcatCharsLeft), &path->quote, texts::kDoubleQuote.c_str(),
               folder);
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &path->named, &path->quote, name);
    CallConcat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &path->full, &path->named,
               texts::kDoubleQuote.c_str());
    return CStr(&path->full);
}

using ExeclFn = int(__cdecl*)(const char*, ...);

// 0x40828c..0x4086c1: FileConvert.exe through Update.exe; the game ends.
[[noreturn]] void RunFileConvert(Runner* r) {
    char text[kNumberBytes];
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, int(__cdecl*)(char*, const char*, int))(text, texts::kIntFormat,
                                                                                       r->convertNumber);
    SetText(&r->patches, g_patchConvertValueName, text);
    CallThis(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), &r->patches);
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
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &program, &r->folder, &g_updateExeName.get());
    S3RE_CALL_AS(kExecl, msvc6::HostCrt_Execl, ExeclFn)(CStr(&program), updateText, gameText, fileConvertText, mode,
                                                        texts::kConvertMode565to555.c_str(), number, nullptr);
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
    g_importMessageBoxA.get()(nullptr, texts::kFileConvertError, texts::kSiedler3PatchInfo, kBoxError);
    Exit(kExitFailure);
}

// 0x408743..0x408cb3: the patch through Update.exe; the game ends.
[[noreturn]] void RunPatch(Runner* r) {
    CallThis(S3RE_CALL(kSetDword, Win32_CRegistryKey_SetDword), &r->patches, Word(ValueName(g_patchInPatchValueName)),
             r->inPatch + 1);
    String keyName{};
    CallThis(S3RE_CALL(kFromSubstrDefault, msvc6::String_FromSubstrDefault), &keyName, Word(&r->keyName), 0,
             0xFFFFFFFFu);
    SetString(&r->patches, g_patchKeyNameValueName, keyName);
    SetText(&r->patches, g_patchConvertValueName, texts::kOneText);
    CallThis(S3RE_CALL(kKeyClose, Win32_CRegistryKey_Close), &r->patches);
    Assign(&r->folder, &g_gameFolder.get());
    String target{};
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &target, &r->folder, &r->fileName);
    String patchesFolder{};
    CallConcat(S3RE_CALL(kConcatChars, msvc6::String_ConcatChars), &patchesFolder, &r->folder,
               texts::kPatchesFolder.c_str());
    String source{};
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &source, &patchesFolder, &r->fileName);
    g_importCopyFileA.get()(CStr(&source), CStr(&target), FALSE);
    EraseAndFree(&source);
    EraseAndFree(&patchesFolder);
    EraseAndFree(&target);
    char number[kNumberBytes];
    InheritableProcessHandle(number, kLinePatchHandle);
    String logText{};  // "PATCH: Starte Patch " + file, built and dropped (the log call is not in the build)
    CallConcat(S3RE_CALL(kConcatCharsLeft, msvc6::String_ConcatCharsLeft), &logText, texts::kPatchStartPatch.c_str(),
               &r->fileName);
    EraseAndFree(&logText);
    QuotedPath file{};
    QuotedPath game{};
    QuotedPath update{};
    const char* const fileText = BuildQuotedPath(&file, &r->folder, &r->fileName);
    const char* const gameText = BuildQuotedPath(&game, &r->folder, &g_s3ExeName.get());
    const char* const updateText = BuildQuotedPath(&update, &r->folder, &g_updateExeName.get());
    String program{};
    CallConcat(S3RE_CALL(kConcatString, msvc6::String_ConcatString), &program, &r->folder, &g_updateExeName.get());
    S3RE_CALL_AS(kExecl, msvc6::HostCrt_Execl, ExeclFn)(CStr(&program), updateText, gameText, fileText, number,
                                                        nullptr);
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
    g_importMessageBoxA.get()(nullptr, texts::kUpdateStartError, texts::kSiedler3PatchInfo, kBoxError);
    Exit(kExitFailure);
}

// 0x407cec..0x4086d8: with the locals made.
void RunWithLocals(Runner* r) {
    if (g_optionNoPatch.get() != 0) {
        return;
    }
    CallThis(S3RE_CALL(kKeyCreate, Win32_CRegistryKey_Create), &r->patches, kHkeyLocalMachine,
             Word(CStr(&g_patchesKeyPath.get())), 0, 0, kKeyAllAccess, 0, 0);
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
                g_importMessageBoxA.get()(nullptr, texts::kRunFileConvert, texts::kSettlers3PatchInfo, kBoxError);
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
    __try {
        framework::MakeEmpty(&r->folder, allocator);
        __try {
            r->converting = false;
            framework::MakeEmpty(&r->convertValue, 0);
            __try {
                r->convertNumber = 0;
                RunWithLocals(r);
            } __finally {
                Destroy(&r->convertValue);
            }
        } __finally {
            Destroy(&r->folder);
        }
    } __finally {
        Destroy(&r->keyName);
    }
}

}  // namespace

// Purpose: At startup (and at exit) runs the next downloaded update with
// Update.exe, or FileConvert.exe when the registry asks for a graphics
// conversion, and handles an update that failed; the game ends when one
// is started.
void __fastcall CConsoleThread_RunPatches(void* self, void*) {
    Runner r{};
    r.self = self;
    const std::uint8_t allocator = 0;  // the original's: an uninitialized frame byte
    framework::MakeEmpty(&r.fileName, allocator);
    __try {
        r.lastIndex = kNoIndex;
        CallThis(S3RE_CALL(kKeyConstruct, Win32_CRegistryKey_Construct), &r.patches);
        __try {
            CallThis(S3RE_CALL(kKeyConstruct, Win32_CRegistryKey_Construct), &r.patch);
            __try {
                RunWithStrings(&r);
            } __finally {
                CallThis(S3RE_CALL(kKeyDestruct, Win32_CRegistryKey_Destroy), &r.patch);
            }
        } __finally {
            CallThis(S3RE_CALL(kKeyDestruct, Win32_CRegistryKey_Destroy), &r.patches);
        }
    } __finally {
        Destroy(&r.fileName);
    }
}

using RunPatchesFn = void(__fastcall*)(void* self, void* edx);
S3RE_HOOK(0x00407c30, CConsoleThread_RunPatches, RunPatchesFn, Original_CConsoleThread_RunPatches,
          CConsoleThread_RunPatches);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the registry key members, DeleteDonePatchKeys, ThrowWin32Error,
// sprintf, _execl, exit and the Windows imports are recording fakes that
// answer from the case's seed and the call's index; the registry fakes
// sometimes throw a Win32::CHResult* (caught by the try blocks) or another
// exception (it leaves the function, unwinding the locals); exit raises an
// SEH exception. The string members and atoi stay real (scene heap);
// g_gameFolder is a scene string during a run, the -nopatch flag random.
// Compared: the call log (texts by contents), DebugLog, the heap, the
// scene and how the run ended.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kFolderOffset = 0x100;
constexpr std::size_t kFolderTextOffset = 0x200;
constexpr std::size_t kExceptionOffset = 0x400;
constexpr std::uint32_t kExitException = 0xE0E71700u;

struct PatchCase {
    std::uint32_t seed = 0;
    std::uint32_t throwAt = 0;
    bool foreign = false;
    std::uint32_t subKeys = 0;
};
PatchCase g_patchCase;
std::uint32_t g_patchCalls = 0;
// Set by the exit fake: the original's frame handler (the game's CRT,
// _getptd) then calls GetLastError through the import slot while it
// unwinds; those calls are not the function's own.
bool g_exited = false;
constexpr std::uintptr_t kCrtCodeStart = 0x0061e000;  // the statically linked CRT, to the end of .text
constexpr std::uintptr_t kCrtCodeEnd = 0x00655000;  // raw-ok: the end of .text (a code range)
GetLastErrorImport g_lastErrorImport = nullptr;  // the real one, while the fakes are installed

std::uint32_t PatchHash(std::uint32_t k) {
    std::uint32_t h = g_patchCase.seed ^ (k * 0x9E3779B9u);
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

std::uint32_t N(std::uint32_t value) { return scene::Norm(value); }
std::uint32_t N(const void* p) { return scene::Norm(Word(p)); }

[[noreturn]] void ThrowSceneObject(std::uintptr_t info, std::uint32_t code) {
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    scene::Put32(kExceptionOffset, scene::ThisVtableAddress());
    scene::Put32(kExceptionOffset + 0x18, code);
    void* thrown = scene::ScenePtr(kExceptionOffset);
    S3RE_CALL_AS(0x0061f027, msvc6::Crt_CxxThrowException, ThrowFn)(&thrown, reinterpret_cast<const void*>(info));
    __assume(0);
}

std::uint32_t PatchStep(std::initializer_list<std::uint32_t> words, bool mayThrow = false) {
    const std::uint32_t index = ++g_patchCalls;
    scene::Log({0xca110000u | index});
    scene::Log(words);
    const std::uint32_t h = PatchHash(index);
    if (mayThrow && (index == g_patchCase.throwAt || h % 61 == 0)) {
        ThrowSceneObject(g_patchCase.foreign && index == g_patchCase.throwAt ? throw_info::kCOutOfMemory
                                                                              : throw_info::kCHResultPointer,
                         h);
    }
    return h;
}

std::uint32_t __fastcall FakeKeyConstruct(RegistryKey* self, void*) {
    PatchStep({1, N(self)});
    self->vtable = 0x4b455931u;
    self->hkey = 0;
    return Word(self);
}
std::uint32_t __fastcall FakeKeyDestruct(RegistryKey* self, void*) {
    return PatchStep({2, N(self), self->vtable, self->hkey});
}
std::uint32_t __fastcall FakeKeyCreate(RegistryKey* self, void*, std::uint32_t parent, const char* path,
                                       std::uint32_t a, std::uint32_t b, std::uint32_t access, std::uint32_t c,
                                       std::uint32_t d) {
    const std::uint32_t h = PatchStep({3, N(self), parent, TextHash(path), a, b, access, c, d}, true);
    self->hkey = h | 1;
    return h;
}
std::uint32_t __fastcall FakeKeyOpen(RegistryKey* self, void*, std::uint32_t parent, const char* name,
                                     std::uint32_t access) {
    const std::uint32_t h = PatchStep({4, N(self), parent, TextHash(name), access}, true);
    self->hkey = h | 2;
    return h;
}
std::uint32_t __fastcall FakeKeyClose(RegistryKey* self, void*) {
    return PatchStep({5, N(self), self->hkey}, true);
}
std::uint32_t __fastcall FakeKeyAssign(RegistryKey* self, void*, const RegistryKey* other) {
    PatchStep({6, N(self), N(other), other->hkey}, true);
    self->hkey = other->hkey;
    return Word(self);
}
std::uint32_t __fastcall FakeValueExists(RegistryKey* self, void*, const char* name) {
    const std::uint32_t h = PatchStep({7, N(self), self->hkey, TextHash(name)}, true);
    return h % 4 == 0 ? (h & 0xffffff00u) : (h | 1);
}
std::uint32_t __fastcall FakeQueryDword(RegistryKey* self, void*, const String* name) {
    const std::uint32_t h = PatchStep({8, N(self), self->hkey, N(name)}, true);
    if (name == &g_patchValue7a7758Name.get() && h % 3 != 0) {
        return static_cast<std::uint32_t>(g_versionNumber.get());
    }
    return h % 3 == 0 ? h : h % 3 - 1;  // mostly 0 or 1
}
String* __fastcall FakeQueryString(RegistryKey* self, void*, String* result, const String* name) {
    const std::uint32_t h = PatchStep({9, N(self), self->hkey, N(name)}, true);
    static const char* const kValues[] = {"0", "1", "2", "3", "4", "", "patch01.exe", "17", "x", "-1"};
    const char* text = kValues[h % 10];
    result->allocator = 0;
    msvc6::String_FromChars(result, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
    return result;
}
std::uint32_t __fastcall FakeSetDword(RegistryKey* self, void*, const String* name, std::uint32_t value) {
    return PatchStep({10, N(self), self->hkey, N(name), value}, true);
}
std::uint32_t __fastcall FakeSetString(RegistryKey* self, void*, const String* name, String value,
                                       std::uint32_t expand) {
    std::uint32_t h = 0;
    __try {
        h = PatchStep({11, N(self), self->hkey, N(name), TextHash(CStr(&value)), value.len, expand}, true);
    } __finally {
        framework::EraseAndFree(&value);  // the by-value argument dies in the callee
    }
    return h;
}
std::uint32_t __fastcall FakeSubKeyCount(RegistryKey* self, void*) {
    PatchStep({12, N(self), self->hkey}, true);
    return g_patchCase.subKeys;
}
std::uint32_t __fastcall FakeEnumKey(RegistryKey* self, void*, std::uint32_t index, char* name, std::uint32_t* size,
                                     std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const std::uint32_t h = PatchStep({13, N(self), index, *size, a, b, c}, true);
    if (h % 7 == 0) {
        return h & 0xffffff00u;
    }
    static const char* const kNames[] = {"1", "2", "3", "0", "12", "abc", "-5", "4"};
    std::strcpy(name, kNames[(h >> 3) % 8]);
    *size = static_cast<std::uint32_t>(std::strlen(name));
    return h | 1;
}
RegistryKey* __fastcall FakeGetSubKey(RegistryKey* self, void*, RegistryKey* result, std::uint32_t index) {
    const std::uint32_t h = PatchStep({14, N(self), index}, true);
    result->vtable = 0x4b455932u;
    result->hkey = h;
    return result;
}
void __fastcall FakeDeleteDonePatchKeys(void* self, void*, const RegistryKey* key) {
    PatchStep({15, N(self), N(key), key->hkey}, true);
}
void __fastcall FakeThrowWin32Error(const char* expression, const char* file, std::uint32_t line, std::uint32_t code,
                                    const String* location) {
    PatchStep({16, Word(expression), Word(file), line, code, TextHash(CStr(location)), location->len});
    ThrowSceneObject(throw_info::kCHResultPointer, code);
}
void __cdecl FakeExit(int code) {
    PatchStep({17, static_cast<std::uint32_t>(code)});
    g_exited = true;
    RaiseException(kExitException, EXCEPTION_NONCONTINUABLE, 0, nullptr);
}
int __cdecl FakeExecl(const char* program, const char* a1, const char* a2, const char* a3, const char* a4,
                      const char* a5, const char* a6, const char* a7) {
    // The patch run passes 5 arguments, the convert run 7 (then null).
    const bool convert = a5 != nullptr;
    PatchStep({18, TextHash(program), TextHash(a1), TextHash(a2), TextHash(a3), TextHash(a4), Word(a5),
               convert ? TextHash(a6) : 0, convert ? Word(a7) : 0});
    return -1;
}
int __cdecl FakeSprintf(char* buffer, const char* format, std::uint32_t value) {
    PatchStep({19, Word(format), value});
    return std::sprintf(buffer, "%u", value * 7 + 1);
}
int __stdcall FakeMessageBox(void* window, const char* text, const char* caption, std::uint32_t type) {
    const std::uint32_t h = PatchStep({20, Word(window), Word(text), Word(caption), type});
    return h % 2 == 0 ? kIdNo : 6;
}
int __stdcall FakeDeleteFile(const char* path) {
    return static_cast<int>(PatchStep({21, TextHash(path)}) & 1);
}
int __stdcall FakeCopyFile(const char* existing, const char* target, int failIfExists) {
    return static_cast<int>(
        PatchStep({22, TextHash(existing), TextHash(target), static_cast<std::uint32_t>(failIfExists)}) & 1);
}
std::uint32_t __stdcall FakeGetLastError() {
    // The game's CRT (its C++ frame handler's _getptd) also calls
    // GetLastError through the import slot: those calls pass through.
    const auto caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
    if (g_exited || (caller >= kCrtCodeStart && caller < kCrtCodeEnd)) {
        return g_lastErrorImport();
    }
    return PatchStep({23}) % 7;
}
void* __stdcall FakeGetCurrentProcess() {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(PatchStep({24})));
}
int __stdcall FakeDuplicateHandle(void* sourceProcess, void* source, void* targetProcess, void** target,
                                  std::uint32_t access, int inherit, std::uint32_t options) {
    const std::uint32_t h = PatchStep({25, Word(sourceProcess), Word(source), Word(targetProcess), access,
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
    DeleteFileAImport deleteFile = g_importDeleteFileA.get();
    CopyFileAImport copy = g_importCopyFileA.get();
    GetLastErrorImport lastError = g_importGetLastError.get();
    GetCurrentProcessImport current = g_importGetCurrentProcess.get();
    DuplicateHandleImport duplicate = g_importDuplicateHandle.get();
};

void InstallImports() {
    g_lastErrorImport = g_importGetLastError.get();
    SetImport<MessageBoxAImport>(g_importMessageBoxA, &FakeMessageBox);
    SetImport<DeleteFileAImport>(g_importDeleteFileA, &FakeDeleteFile);
    SetImport<CopyFileAImport>(g_importCopyFileA, &FakeCopyFile);
    SetImport<GetLastErrorImport>(g_importGetLastError, &FakeGetLastError);
    SetImport<GetCurrentProcessImport>(g_importGetCurrentProcess, &FakeGetCurrentProcess);
    SetImport<DuplicateHandleImport>(g_importDuplicateHandle, &FakeDuplicateHandle);
}

void RestoreImports(const SavedImports& saved) {
    SetImport(g_importMessageBoxA, saved.box);
    SetImport(g_importDeleteFileA, saved.deleteFile);
    SetImport(g_importCopyFileA, saved.copy);
    SetImport(g_importGetLastError, saved.lastError);
    SetImport(g_importGetCurrentProcess, saved.current);
    SetImport(g_importDuplicateHandle, saved.duplicate);
}

void PatchRunnerCompare(test::Context& ctx, RunPatchesFn ours, int cases) {
    test::ScopedJump j1(kKeyConstruct, reinterpret_cast<const void*>(&FakeKeyConstruct));
    test::ScopedJump j2(kKeyDestruct, reinterpret_cast<const void*>(&FakeKeyDestruct));
    test::ScopedJump j3(kKeyCreate, reinterpret_cast<const void*>(&FakeKeyCreate));
    test::ScopedJump j4(kKeyOpen, reinterpret_cast<const void*>(&FakeKeyOpen));
    test::ScopedJump j5(kKeyClose, reinterpret_cast<const void*>(&FakeKeyClose));
    test::ScopedJump j6(kKeyAssign, reinterpret_cast<const void*>(&FakeKeyAssign));
    test::ScopedJump j7(kValueExists, reinterpret_cast<const void*>(&FakeValueExists));
    test::ScopedJump j8(kQueryDword, reinterpret_cast<const void*>(&FakeQueryDword));
    test::ScopedJump j9(kQueryString, reinterpret_cast<const void*>(&FakeQueryString));
    test::ScopedJump j10(kSetDword, reinterpret_cast<const void*>(&FakeSetDword));
    test::ScopedJump j11(kSetString, reinterpret_cast<const void*>(&FakeSetString));
    test::ScopedJump j12(kSubKeyCount, reinterpret_cast<const void*>(&FakeSubKeyCount));
    test::ScopedJump j13(kEnumKey, reinterpret_cast<const void*>(&FakeEnumKey));
    test::ScopedJump j14(kGetSubKey, reinterpret_cast<const void*>(&FakeGetSubKey));
    test::ScopedJump j15(kDeleteDonePatchKeys, reinterpret_cast<const void*>(&FakeDeleteDonePatchKeys));
    test::ScopedJump j16(kThrowWin32Error, reinterpret_cast<const void*>(&FakeThrowWin32Error));
    test::ScopedJump j17(kExit, reinterpret_cast<const void*>(&FakeExit));
    test::ScopedJump j18(kExecl, reinterpret_cast<const void*>(&FakeExecl));
    test::ScopedJump j19(kSprintf, reinterpret_cast<const void*>(&FakeSprintf));
    const SavedImports saved;
    InstallImports();
    scene::ThisSlot(0, 1);  // the exceptions' deleting destructors (flags)
    String& folder = g_gameFolder.get();
    const String savedFolder = folder;
    std::uint8_t& noPatch = g_optionNoPatch.get();
    const std::uint8_t savedNoPatch = noPatch;
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::PutString(fill, kFolderOffset, kFolderTextOffset, fill.Chance(1, 4) ? 0xFFFFFFFFu : 1 + fill.Below(30),
                         0);
        std::memcpy(initial, s, sizeof(initial));
        g_patchCase.seed = fill.Next32();
        g_patchCase.throwAt = fill.Chance(1, 3) ? 1 + fill.Below(40) : 0;
        g_patchCase.foreign = fill.Chance(1, 3);
        g_patchCase.subKeys = fill.Below(6);
        const std::uint8_t caseNoPatch = fill.Chance(1, 10) ? 1 : 0;
        scene::RunOptions options;
        options.seed = fill.Next64();
        void* const self = scene::ScenePtr(0x40);
        const auto run = [&](RunPatchesFn fn) {
            return scene::Run(initial, options, [&] {
                g_patchCalls = 0;
                g_exited = false;
                noPatch = caseNoPatch;
                std::memcpy(&folder, scene::ScenePtr(kFolderOffset), sizeof(String));
                fn(self, nullptr);
                return 0u;
            });
        };
        const scene::Result a = run(Original_CConsoleThread_RunPatches);
        folder = savedFolder;
        noPatch = savedNoPatch;
        const scene::Result b = run(ours);
        folder = savedFolder;
        noPatch = savedNoPatch;
        if (!scene::Same(ctx, a, b, 0, "CConsoleThread_RunPatches", i)) {
            break;
        }
    }
    folder = savedFolder;
    noPatch = savedNoPatch;
    RestoreImports(saved);
}

// Wrong: one more DebugLog line after a normal return.
void __fastcall WrongRunPatches(void* self, void* edx) {
    CConsoleThread_RunPatches(self, edx);
    GameDebugLog(texts::kPatchRunLog, 4);
}

}  // namespace

S3RE_TEST(ConsolePatchRunner_MatchOriginal) {
    PatchRunnerCompare(ctx, &CConsoleThread_RunPatches, 3000);
}

S3RE_TEST(ConsolePatchRunner_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    PatchRunnerCompare(probe, &WrongRunPatches, 600);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
