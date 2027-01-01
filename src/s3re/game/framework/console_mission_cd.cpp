// The graphics file of the Mission CD, fetched and converted when it is missing (the original's Dirk\Console.cpp).

#include "game/framework/win32_throwers.h"
#include "host/game_start.h"
#include "game/framework/console_thread_layout.h"
#include "game/debug_log.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "msvc6/start_program.h"
#include "registration.h"
#include "system/files.h"
#include "system/program.h"
#include "system/threads.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "msvc6/format.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::host {}  // namespace s3re::host

namespace s3re::game {

namespace {

constexpr std::uint32_t kCDDrive = 2;         // FindCDByValue / PathString: the Mission CD
constexpr std::uint32_t kBoxQuestion = 0x31;  // MB_OKCANCEL | MB_ICONEXCLAMATION
constexpr std::uint32_t kBoxError = 0x10;     // MB_ICONHAND
constexpr int kIdOk = 1;
constexpr int kIdCancel = 2;
constexpr std::uint32_t kPathNotFound = 0x80070003u;  // HRESULT of ERROR_PATH_NOT_FOUND
constexpr std::uint32_t kFileAttributeNormal = 0x80;
constexpr std::uint32_t kProcessAllAccess = 0x1f0fff;  // raw-ok: PROCESS_ALL_ACCESS of the old SDK
constexpr std::uint32_t kLineFindClose = 0x482;        // the VERIFYs' lines in Console.cpp
constexpr std::uint32_t kLineCopyFile = 0x496;
constexpr std::uint32_t kLineSetAttributes = 0x4a3;
constexpr std::uint32_t kLineDuplicateHandle = 0x4aa;
constexpr std::size_t kNumberBytes = 0x400;
constexpr std::size_t kFindDataBytes = 0x140;  // WIN32_FIND_DATAA
constexpr int kExitFailure = -1;

bool AlOf(std::uint32_t eax) { return (eax & 0xff) != 0; }

[[noreturn]] void Exit(int code) {
    host::HostExit(code);
    S3RE_UNREACHABLE();
}

// Reports a failed system function as the original's VERIFY macro does.
[[noreturn]] void ThrowVerifyFailed(const char* expression, std::uint32_t line) {
    const std::uint32_t error = LastSystemError();
    const std::string location(texts::kEmpty.c_str());
    Win32_ThrowWin32Error(expression, texts::kConsoleFile, line, error, &location);
    S3RE_UNREACHABLE();
}

std::string MissionFile() { return g_gameFolder.get() + texts::kMissionGfxFile.c_str(); }

bool MissionFileExists() {
    std::uint8_t data[kFindDataBytes];
    void* const find = FindFirst(MissionFile().c_str(), data);
    if (find == NoFile()) {
        return false;
    }
    if (FindEnd(find) == 0) {
        ThrowVerifyFailed(texts::kBResult, kLineFindClose);
    }
    return true;
}

// Asks for the CD until it is there; the game ends when the player cancels.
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

void CopyMissionFile() {
    const std::string source = g_config.get().PathString(kCDDrive) + texts::kMissionCDUpdateFile.c_str();
    if (CopyFileTo(source.c_str(), MissionFile().c_str(), 0) == 0) {
        ThrowVerifyFailed(texts::kVerifyCopyMissionFile, kLineCopyFile);
    }
}

// Without the folder on the CD the installation is broken: a message, and the game ends.
void HandleCopyError(framework::CHResult* exception) {
    if (exception->GetCode() == kPathNotFound) {
        AskUser(nullptr, texts::kInstallationCorrupt, texts::kTheSettlers3, kBoxOk);
        Exit(kExitFailure);
    }
    throw;
}

void TryCopyMissionFile() {
    try {
        CopyMissionFile();
    } catch (framework::CHResult* exception) {
        HandleCopyError(exception);
    }
}

void MakeMissionFileWritable() {
    if (SetFileFlags(MissionFile().c_str(), kFileAttributeNormal) == 0) {
        ThrowVerifyFailed(texts::kVerifySetMissionFileAttributes, kLineSetAttributes);
    }
}

// The program's path in quotes.
std::string QuotedPath(const std::string& name) {
    return std::string(texts::kDoubleQuote.c_str()) + g_gameFolder.get() + name + texts::kDoubleQuote.c_str();
}

// Update.exe converts the graphics; the game ends.
[[noreturn]] void RunFileConvert() {
    DebugLog(texts::kPatchStartConvert);
    void* const targetProcess = ThisProgram();
    void* const source = ThisProgram();
    void* const sourceProcess = ThisProgram();
    void* handle;  // written by DuplicateHandle
    if (CopyHandle(sourceProcess, source, targetProcess, &handle, kProcessAllAccess, 1, 0) == 0) {
        ThrowVerifyFailed(texts::kVerifyDuplicateHandle, kLineDuplicateHandle);
    }
    char number[kNumberBytes];
    msvc6::Sprintf(number, texts::kFormatUnsigned, handle);
    const char* const mode = g_convertGfxArgument.c_str();
    const std::string fileConvert = QuotedPath(g_fileConvertExeName);
    const std::string game = QuotedPath(g_s3ExeName);
    const std::string update = QuotedPath(g_updateExeName);
    const std::string program = g_gameFolder.get() + g_updateExeName;
    msvc6::ReplaceProgram(program.c_str(), {update.c_str(), game.c_str(), fileConvert.c_str(), mode,
                                            texts::kConvertMode565to555.c_str(), number});
    AskUser(nullptr, texts::kFileConvertError, texts::kSiedler3PatchInfo, kBoxError);
    Exit(kExitFailure);
}

}  // namespace

// At startup with the Mission CD installed, checks that its graphics file (Gfx\Siedler3_60.f8007e01f.dat) is there; if
// not, asks for the CD, copies the file and starts Update.exe (with FileConvert.exe) to convert it, then ends the game.
void CConsoleThread::InstallMissionCDGraphics() {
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

S3RE_METHOD(0x00409270, CConsoleThread::InstallMissionCDGraphics);

}  // namespace s3re::game
