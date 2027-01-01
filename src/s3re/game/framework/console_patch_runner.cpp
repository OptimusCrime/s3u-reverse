// The downloaded updates and the conversion of the graphics, both done by other programs of the original (Update.exe,
// FileConvert.exe) when the registry says so (the original's Dirk\Console.cpp).

#include "game/framework/win32_throwers.h"
#include "host/game_start.h"
#include "game/framework/console_thread_layout.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "msvc6/start_program.h"
#include "registration.h"
#include "system/files.h"
#include "system/handles.h"
#include "system/program.h"
#include "system/registry.h"
#include "system/threads.h"
#include "system/windowing.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "msvc6/format.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <memory>

namespace s3re::host {}  // namespace s3re::host

namespace s3re::game {

namespace {

constexpr std::uint32_t kKeyAllAccess = kRegistryAllAccess;
constexpr std::uint32_t kNoIndex = 0xFFFFFFFFu;  // lastIndex before a pending patch is found
constexpr std::int32_t kMaxConvertRuns = 3;
constexpr std::uint32_t kBoxYesNoWarning = 0x34;  // MB_YESNO | MB_ICONEXCLAMATION
constexpr std::uint32_t kBoxError = 0x10;         // MB_ICONHAND
constexpr int kIdNo = 7;
constexpr std::uint32_t kProcessAllAccess = 0x1f0fff;  // raw-ok: PROCESS_ALL_ACCESS of the old SDK
constexpr std::uint32_t kLineConvertHandle = 0x41d;    // the VERIFYs' lines in Console.cpp
constexpr std::uint32_t kLinePatchHandle = 0x402;
constexpr std::size_t kKeyNameBytes = 0x400;
constexpr std::size_t kNumberBytes = 0x400;
constexpr int kExitFailure = -1;

bool AlOf(std::uint32_t eax) { return (eax & 0xff) != 0; }
[[noreturn]] void Exit(int code) {
    host::HostExit(code);
    S3RE_UNREACHABLE();
}

const std::string* ValueName(const std::string& name) { return &name; }

void SetString(framework::CRegistryKey* key, const std::string& name, const std::string& value) {
    key->SetString(&name, value);
}
void SetText(framework::CRegistryKey* key, const std::string& name, const char* text) {
    std::string value(text);
    SetString(key, name, value);
}

// The value `name` into `target`; without one it is only checked that it exists.
void ReadString(framework::CRegistryKey* key, const std::string& name, std::string* target) {
    const std::string value = key->QueryString(&name);
    if (target != nullptr) {
        *target = value;
    }
}

struct Runner {
    CConsoleThread* self;
    std::string fileName;             // the patch's file (in the game folder)
    framework::CRegistryKey patches;  // the patches' key
    framework::CRegistryKey patch;    // one patch's sub key
    std::string keyName;              // its name
    std::string folder;               // a copy of g_gameFolder
    std::string convertValue;         // the "Convert" value
    std::uint32_t lastIndex;
    std::uint32_t inPatch;
    bool converting;
    std::int32_t convertNumber;
};

// The patch under way and the number of conversions tried.
void ReadPatchSettings(Runner* r) {
    r->inPatch = 0;
    if (AlOf(r->patches.ValueExists(g_patchInPatchValueName.c_str()))) {
        r->inPatch = r->patches.QueryDword(ValueName(g_patchInPatchValueName));
    }
    if (!AlOf(r->patches.ValueExists(g_patchConvertValueName.c_str()))) {
        return;
    }
    ReadString(&r->patches, g_patchConvertValueName, &r->convertValue);
    if (r->convertValue != texts::kZeroText.c_str()) {
        r->converting = true;
        r->convertNumber = msvc6::NumberOf(r->convertValue.c_str());
        DebugLog(texts::kPatchRunLog, r->convertNumber);
    }
}

// Opens the key of the patch under way.
void OpenCurrentPatch(Runner* r) {
    ReadString(&r->patches, g_patchKeyNameValueName, &r->keyName);
    const char* const name = r->keyName.c_str();
    r->patch.Open(r->patches.GetHandle(), name, kKeyAllAccess);
    ReadString(&r->patch, g_patchFileValueName, &r->fileName);
}

// The patch under way is done when the program has its version by now; otherwise the player may give it up.
void CheckCurrentPatch(Runner* r) {
    if (static_cast<std::int32_t>(r->patch.QueryDword(ValueName(g_patchValue7a7758Name))) == g_versionNumber.get()) {
        r->patch.SetDword(ValueName(g_patchDoneValueName), 1);
        r->patches.SetDword(ValueName(g_patchInPatchValueName), 0);
        SetText(&r->patches, g_patchKeyNameValueName, texts::kEmpty);
        std::string path = g_gameFolder.get() + r->fileName;
        RemoveFile(path.c_str());
        r->inPatch = 0;
        return;
    }
    if (AskUser(nullptr, texts::kPatchInstallError, texts::kSiedler3PatchInfo, kBoxYesNoWarning) != kIdNo) {
        return;
    }
    r->inPatch = 0;
    r->patches.SetDword(ValueName(g_patchInPatchValueName), 0);
    SetText(&r->patches, g_patchKeyNameValueName, texts::kEmpty);
    r->self->DeleteDonePatchKeys(&r->patches);
}

// Takes sub key `name` as the pending patch if it has the lowest number so far and is not installed.
void ConsiderSubKey(Runner* r, std::uint32_t number, const char* name) {
    if (number == 0 || number >= r->lastIndex) {
        return;
    }
    if (r->patch.QueryDword(ValueName(g_patchDoneValueName)) != 0) {
        return;
    }
    ReadString(&r->patch, g_patchFileValueName, nullptr);
    r->patch.QueryDword(ValueName(g_patchValue7a7758Name));
    r->lastIndex = number;
    ReadString(&r->patch, g_patchFileValueName, &r->fileName);
    r->keyName = name;
}

template <typename Body>
bool TryCHResult(Body body) {
    try {
        body();
    } catch (framework::CHResult* caught) {
        const std::unique_ptr<framework::CHResult> owned(caught);
        return false;
    }
    return true;
}

// The lowest-numbered patch not installed yet.
void FindPendingPatch(Runner* r) {
    const std::int32_t count = static_cast<std::int32_t>(r->patches.GetSubKeyCount());
    for (std::int32_t i = 0; i < count; ++i) {
        char name[kKeyNameBytes];
        std::uint32_t size = kKeyNameBytes;
        if (!AlOf(r->patches.EnumKey(i, name, &size, nullptr, nullptr, nullptr))) {
            continue;
        }
        const auto number = static_cast<std::uint32_t>(msvc6::NumberOf(name));
        r->patch = r->patches.GetSubKey(static_cast<std::uint32_t>(i));
        TryCHResult([&] { ConsiderSubKey(r, number, name); });
    }
}

// Reports a failed system function as the original's VERIFY macro does.
[[noreturn]] void ThrowVerifyFailed(std::uint32_t line) {
    const std::uint32_t error = LastSystemError();
    const std::string location(texts::kEmpty.c_str());
    Win32_ThrowWin32Error(texts::kVerifyDuplicateHandle, texts::kConsoleFile, line, error, &location);
    S3RE_UNREACHABLE();
}

// A handle of this process that the started program inherits, as text.
void InheritableProcessHandle(char* number, std::uint32_t line) {
    void* const targetProcess = ThisProgram();
    void* const source = ThisProgram();
    void* const sourceProcess = ThisProgram();
    void* handle;  // written by DuplicateHandle
    if (CopyHandle(sourceProcess, source, targetProcess, &handle, kProcessAllAccess, 1, 0) == 0) {
        ThrowVerifyFailed(line);
    }
    msvc6::Sprintf(number, texts::kFormatUnsigned, handle);
}

std::string QuotedPath(const std::string* folder, const std::string* name) {
    return texts::kDoubleQuote.c_str() + *folder + *name + texts::kDoubleQuote.c_str();
}

// Starts FileConvert.exe through Update.exe; the game ends.
[[noreturn]] void RunFileConvert(Runner* r) {
    char text[kNumberBytes];
    msvc6::Sprintf(text, texts::kIntFormat, r->convertNumber);
    SetText(&r->patches, g_patchConvertValueName, text);
    r->patches.Close();
    DebugLog(texts::kPatchStartConvert);
    r->folder = g_gameFolder.get();
    char number[kNumberBytes];
    InheritableProcessHandle(number, kLineConvertHandle);
    const char* const mode = g_convertGfxArgument.c_str();
    const std::string fileConvert = QuotedPath(&r->folder, &g_fileConvertExeName);
    const std::string game = QuotedPath(&r->folder, &g_s3ExeName);
    const std::string update = QuotedPath(&r->folder, &g_updateExeName);
    std::string program = r->folder + g_updateExeName;
    msvc6::ReplaceProgram(program.c_str(), {update.c_str(), game.c_str(), fileConvert.c_str(), mode,
                                            texts::kConvertMode565to555.c_str(), number});
    AskUser(nullptr, texts::kFileConvertError, texts::kSiedler3PatchInfo, kBoxError);
    Exit(kExitFailure);
}

// Starts the patch through Update.exe; the game ends.
[[noreturn]] void RunPatch(Runner* r) {
    r->patches.SetDword(ValueName(g_patchInPatchValueName), r->inPatch + 1);
    SetString(&r->patches, g_patchKeyNameValueName, r->keyName);
    SetText(&r->patches, g_patchConvertValueName, texts::kOneText);
    r->patches.Close();
    r->folder = g_gameFolder.get();
    std::string target = r->folder + r->fileName;
    std::string patchesFolder = r->folder + texts::kPatchesFolder.c_str();
    std::string source = patchesFolder + r->fileName;
    CopyFileTo(source.c_str(), target.c_str(), 0);
    char number[kNumberBytes];
    InheritableProcessHandle(number, kLinePatchHandle);
    const std::string file = QuotedPath(&r->folder, &r->fileName);
    const std::string game = QuotedPath(&r->folder, &g_s3ExeName);
    const std::string update = QuotedPath(&r->folder, &g_updateExeName);
    std::string program = r->folder + g_updateExeName;
    msvc6::ReplaceProgram(program.c_str(), {update.c_str(), game.c_str(), file.c_str(), number});
    AskUser(nullptr, texts::kUpdateStartError, texts::kSiedler3PatchInfo, kBoxError);
    Exit(kExitFailure);
}

void RunWithLocals(Runner* r) {
    if (g_optionNoPatch.get() != 0) {
        return;
    }
    r->patches.Create(LocalMachineKey(), g_patchesKeyPath.c_str(), nullptr, 0, kKeyAllAccess, nullptr, nullptr);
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

}  // namespace

// At startup (and at exit) runs the next downloaded update with Update.exe, or FileConvert.exe when the registry asks
// for a graphics conversion, and handles an update that failed; the game ends when one is started. Skipped with
// -nopatch.
void CConsoleThread::RunPatches() {
    Runner r{};
    r.self = this;
    r.lastIndex = kNoIndex;
    RunWithLocals(&r);
}

S3RE_METHOD(0x00407c30, CConsoleThread::RunPatches);

}  // namespace s3re::game
