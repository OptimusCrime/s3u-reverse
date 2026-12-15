// CConsoleThread::OnStart (0x0040b3f0) (Dirk\ConsoleInit.cpp; r20-part1).
//
// The application's thread slot 4 (Win32::CThread::Execute 0x60e2d0 calls
// it through the this-adjusting thunk 0x40a790), so ECX is the CThread
// virtual base, 0xd8 bytes into the CConsoleThread. () thiscall, EAX: what
// DirectX::CGameAppDraw::OnStart returns. In order:
//   1. g_buildInfo = Win32::CApplication::ChecksumCode 0x60eff0 (EDX:EAX).
//   2. The application mutex (+0xc0, Win32::CMutex::Create 0x60ca30:
//      security 0, initially owned, named g_appMutexName "MutexSiedler3").
//   3. g_mouseTypeChanged = new Win32::CEvent (0x14 bytes, 0x60c510);
//      null: Win32::ThrowOutOfMemory("Dirk::Globals::lpMouseTypeChanged",
//      ConsoleInit.cpp, 165). Then its Create(0, 0, 0, 0) 0x60c530.
//   4. GameConfig::ReadSettings 0x40d700 on g_config.
//   5. g_gameFolder = the program's folder: GetModuleFileNameA(0, path,
//      1024), the text up to and including its last backslash (_mbsrchr;
//      the length (last - path) + 1 taken as it comes, so without a
//      backslash a huge count, i.e. the whole path), through a local string
//      built from two constructed temporaries.
//   6. CConsoleThread::ParseCommandLine 0x405e50, then the command line
//      (+0x14, null: empty) copied into a local string and passed to
//      GameConfig::ParseCommandLine 0x410da0.
//   7. "Siedler3 test run on " + the first 24 characters of asctime(
//      localtime(time())) built and destroyed again (the release build
//      dropped its use).
//   8. DebugLog: "", a line of '=', "VERSION %i.%i", "Siedler3 Version
//      %i.%i: (%x,%x)" with g_buildInfo, the line again, "".
//   9. Win32::CThread::SetPriority(2) 0x60e9d0 on the CThread base found
//      through the vbtable at +4; CConsoleThread members 0x409270,
//      0x406420, 0x407c30.
//  10. Unless GetMemberDword2C(g_config) (the detach flag) is 1:
//      Win32::CApplication::DetachFromMedium(flag == 2) 0x60edb0 (the
//      argument dword keeps the flag's upper three bytes: `sete al`).
//  11. DirectX::CGameAppDraw::OnStart 0x5b5a30 on the subobject at +0x48.
// The local strings' allocator bytes are uninitialized stack bytes in the
// original (0 in ours); none of them leaves the function (assign does not
// copy it into g_gameFolder). If GetModuleFileNameA fails, the original
// reads its uninitialized path buffer; ours starts it empty (the call does
// not fail for the running program). Exceptions (only on the way to a
// fatal error report): the original's EH map 0x66b428 (25 states, handler
// 0x630136) frees the CEvent block (state 0, operator delete) if its
// constructor throws, and the live local strings and the temporaries of
// each "assign through constructors" (_Tidy_free 0x401d20 while a string
// is still being built or erased, ~string 0x401b60 while it is complete);
// ours: one framework::UndoOnUnwind per state, nested as the map chains
// them (c5; the state numbers are in the comments).

#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "game/call.h"
#include "game/fileformats/map_file_test_support.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
const unsigned char* __cdecl HostCrt_Mbsrchr(const unsigned char* text,
                                             std::uint32_t character);  // ../msvc6/host_crt_locale.cpp
}  // namespace s3re::msvc6

// Our replacement called here (S3RE_CALL, game/call.h). Its registration is
// the --lobby tooling hook (tooling/lobby_start.cpp, S3RE_HOOK_ALWAYS): the
// injected build still calls the address and so the tooling; the direct
// build calls the replacement itself.
namespace s3re::game::config_registry {
std::uint32_t __fastcall GameConfig_ReadSettings(GameConfig* self, void*);  // framework/console_config_read_settings.cpp
}  // namespace s3re::game::config_registry

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CMutex_Create(void* self, void* /*edx*/, std::uint32_t security,
                                             std::uint32_t initialOwner,
                                             std::uint32_t name);            // framework/win32_synchronize.cpp
std::uint32_t __fastcall Win32_CEvent_Construct(void* self, void* /*edx*/);  // framework/framework_small.cpp
std::uint32_t __fastcall Win32_CEvent_Create(void* self, void* /*edx*/, std::uint32_t security,
                                             std::uint32_t manualReset, std::uint32_t initialState,
                                             std::uint32_t name);  // framework/win32_synchronize.cpp
std::uint32_t __fastcall CConsoleThread_ParseCommandLine(std::uintptr_t self,
                                                         void*);  // framework/console_command_line.cpp
std::uint32_t __fastcall GameConfig_ParseCommandLine(
    GameConfig* self, void*, const msvc6::String* line);  // framework/console_config_command_line.cpp
std::uint32_t __fastcall Win32_CThread_SetPriority(void* self, void* /*edx*/,
                                                   std::uint32_t priority);      // framework/win32_synchronize.cpp
void __fastcall CConsoleThread_InstallMissionCDGraphics(void* /*self*/, void*);  // framework/console_mission_cd.cpp
void __fastcall CConsoleThread_RenameOldMultiplayerMaps(void* /*self*/, void*);  // framework/console_map_renaming.cpp
void __fastcall CConsoleThread_RunPatches(void* self, void*);                    // framework/console_patch_runner.cpp
std::uint32_t __fastcall GetMemberDword2C(std::uintptr_t self, void*);           // net/net_help_types.cpp
std::uint32_t __fastcall Win32_CApplication_DetachFromMedium(void* self, void* /*edx*/,
                                                             std::uint32_t all);   // framework/win32_thread_members.cpp
std::uint32_t __fastcall DirectX_CGameAppDraw_OnStart(void* self, void* /*edx*/);  // framework/directx_game_app.cpp
std::uint64_t __fastcall Win32_CApplication_ChecksumCode(void* self, void* /*edx*/);  // framework/win32_app_start.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // framework/win32_errors.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kChecksumCode = 0x0060eff0;     // Win32::CApplication::ChecksumCode (EDX:EAX)
constexpr std::uintptr_t kMutexCreate = 0x0060ca30;      // Win32::CMutex::Create(security, owned, name)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uintptr_t kEventConstruct = 0x0060c510;   // Win32::CEvent::CEvent
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960; // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kEventCreate = 0x0060c530;      // Win32::CEvent::Create(security, manual, state, name)
constexpr std::uintptr_t kReadSettings = 0x0040d700;     // GameConfig::ReadSettings
constexpr std::uintptr_t kMbsrchr = 0x0061f783;          // _mbsrchr (CRT)
S3RE_CODE_CONSTANT std::uintptr_t kConstructSubstr = S3RE_CODE(0x004078a0, String_FromSubstr);  // string(x, pos, n, alloc)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;     // assign(x, pos, n)
constexpr std::uintptr_t kErase = 0x00407b10;            // erase(pos, n)
constexpr std::uintptr_t kTidy = 0x00402170;             // _Tidy(built)
constexpr std::uintptr_t kConcat = 0x004077f0;           // string_concat_string (fastcall)
S3RE_CODE_CONSTANT std::uintptr_t kDestroy = S3RE_CODE(0x00401b60, String_Destroy);          // ~string
constexpr std::uintptr_t kTidyFree = 0x00401d20;         // _Tidy_free (_Tidy(true))
constexpr std::uintptr_t kFromText = 0x00407a50;         // string(const char*, alloc)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;
constexpr std::uintptr_t kParseThreadCommandLine = 0x00405e50;  // CConsoleThread::ParseCommandLine
constexpr std::uintptr_t kParseConfigCommandLine = 0x00410da0;  // GameConfig::ParseCommandLine
S3RE_CODE_CONSTANT std::uintptr_t kTime = S3RE_CODE(0x0061f6a7, HostCrt_Time);             // time (CRT)
S3RE_CODE_CONSTANT std::uintptr_t kLocaltime = S3RE_CODE(0x0061f547, HostCrt_Localtime);        // localtime (CRT)
S3RE_CODE_CONSTANT std::uintptr_t kAsctime = S3RE_CODE(0x0061f455, HostCrt_Asctime);          // asctime (CRT)
constexpr std::uintptr_t kSetPriority = 0x0060e9d0;      // Win32::CThread::SetPriority
constexpr std::uintptr_t kConsoleMember409270 = 0x00409270;
constexpr std::uintptr_t kConsoleMember406420 = 0x00406420;
constexpr std::uintptr_t kConsoleMember407c30 = 0x00407c30;
constexpr std::uintptr_t kDetachFlag = 0x0049d8f0;       // GetMemberDword2C
constexpr std::uintptr_t kDetachFromMedium = 0x0060edb0; // Win32::CApplication::DetachFromMedium
constexpr std::uintptr_t kGameAppDrawOnStart = 0x005b5a30;  // DirectX::CGameAppDraw::OnStart

constexpr std::uint32_t kEventBytes = 0x14;
constexpr std::uint32_t kEventLine = 165;        // ConsoleInit.cpp line of the out-of-memory check
constexpr std::uint32_t kPathBytes = 0x400;
constexpr std::uint32_t kDateCharacters = 24;    // asctime's text without its "\n"
constexpr std::uint32_t kThreadPriority = 2;     // THREAD_PRIORITY_HIGHEST
constexpr std::uint32_t kDetachNever = 1;        // GameConfig +0x2c
constexpr std::uint32_t kDetachAlways = 2;
constexpr std::uint32_t kWhole = 0xffffffffu;    // the -1 length the original pushes
constexpr std::uint8_t kAllocator = 0;           // uninitialized stack bytes in the original
const std::uint8_t kAllocatorByte = kAllocator;

// The CConsoleThread as OnStart sees it (offsets from the object's start;
// ECX points at `thread`).
#pragma pack(push, 1)
struct ConsoleThreadStart {
    std::uint8_t unk000[4];
    const std::int32_t* vbtable;  // +0x04 its second entry: the CThread base's offset from +4
    std::uint8_t unk008[0x0c];
    const char* commandLine;      // +0x14
    std::uint8_t unk018[0x48 - 0x18];
    std::uint8_t appDraw[0xc0 - 0x48];  // +0x48 the DirectX::CGameAppDraw subobject
    std::uint8_t mutex[0xd8 - 0xc0];    // +0xc0 the application mutex (a Win32::CMutex)
    std::uint8_t thread[4];             // +0xd8 the Win32::CThread base (OnStart's ECX)
};
#pragma pack(pop)
static_assert(offsetof(ConsoleThreadStart, vbtable) == 0x04);
static_assert(offsetof(ConsoleThreadStart, commandLine) == 0x14);
static_assert(offsetof(ConsoleThreadStart, appDraw) == 0x48);
static_assert(offsetof(ConsoleThreadStart, mutex) == 0xc0);
static_assert(offsetof(ConsoleThreadStart, thread) == 0xd8);

template <typename T>
std::uint32_t ArgWord(T value) {
    if constexpr (std::is_pointer_v<T>) {
        return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(value));
    } else {
        return static_cast<std::uint32_t>(value);
    }
}
template <typename T>
using WordOf = std::uint32_t;

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, const void* self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, WordOf<Args>...);
    return reinterpret_cast<Fn>(address)(self, nullptr, ArgWord(args)...);
}
template <typename Target, typename... Args>
std::uint32_t CallCdecl(Target address, Args... args) {
    using Fn = std::uint32_t(__cdecl*)(WordOf<Args>...);
    return reinterpret_cast<Fn>(address)(ArgWord(args)...);
}

void MakeEmpty(String* s) {
    s->allocator = kAllocator;
    CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), s, 0u);
}
void EraseAndFree(String* s) {
    CallThis(S3RE_CALL(kErase, msvc6::String_Erase), s, 0u, msvc6::detail::Npos());
    CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), s, 1u);
}

// The unwind actions of the EH map 0x66b428.
void TidyFreeOnUnwind(String* s) { CallThis(S3RE_CALL(kTidyFree, msvc6::String_TidyFree), s); }
void DestroyOnUnwind(String* s) { CallThis(S3RE_CALL(kDestroy, msvc6::String_Destroy), s); }

// EraseAndFree with the erase's EH state (states 6, 7, 12, 22, 23, 24):
// the string freed with _Tidy_free if the erase throws.
void EraseAndFreeUnwinding(String* s) {
    framework::UndoOnUnwind([&] { CallThis(S3RE_CALL(kErase, msvc6::String_Erase), s, 0u, msvc6::detail::Npos()); },
                            [&] { TidyFreeOnUnwind(s); });
    CallThis(S3RE_CALL(kTidy, msvc6::String_Tidy), s, 1u);
}

// framework::AssignThroughConstructors (the same calls) with the EH states
// of its two temporaries: the text's string (states 2, 9, 14, 19) and its
// copy (3, 10, 15, 20), each freed with _Tidy_free while an exception from
// a later step unwinds. Called inside the target's own state.
void AssignUnwinding(String* target, const char* text) {
    String fromText;
    String copy;
    msvc6::String_FromText(&fromText, nullptr, text, &kAllocatorByte);
    framework::UndoOnUnwind(
        [&] {
            msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, kWhole, &kAllocatorByte);
            framework::UndoOnUnwind(
                [&] { msvc6::String_AssignSubstr(target, nullptr, &copy, 0, msvc6::detail::Npos()); },
                [&] { TidyFreeOnUnwind(&copy); });
            msvc6::String_Tidy(&copy, nullptr, 1);
        },
        [&] { TidyFreeOnUnwind(&fromText); });
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

// 1.-3. (0x40b40f..0x40b4ac)
void CreateSynchronization(ConsoleThreadStart* thread) {
    using ChecksumFn = std::uint64_t(__fastcall*)(const void*, void*);
    const std::uint64_t checksum =
        S3RE_CALL_AS(kChecksumCode, Win32_CApplication_ChecksumCode, ChecksumFn)(thread, nullptr);
    g_buildInfo[0] = static_cast<std::uint32_t>(checksum);
    g_buildInfo[1] = static_cast<std::uint32_t>(checksum >> 32);
    CallThis(S3RE_CALL(kMutexCreate, Win32_CMutex_Create), thread->mutex, 0u, 1u,
             msvc6::detail::CStr(&g_appMutexName.get()));

    void* block = reinterpret_cast<void*>(
        static_cast<std::uintptr_t>(CallCdecl(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew), kEventBytes)));
    void* event = nullptr;
    if (block != nullptr) {
        // State 0: the block freed if the constructor throws.
        framework::UndoOnUnwind(
            [&] {
                event = reinterpret_cast<void*>(
                    static_cast<std::uintptr_t>(CallThis(S3RE_CALL(kEventConstruct, Win32_CEvent_Construct), block)));
            },
            [&] { CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), block); });
    }
    g_mouseTypeChanged = event;
    if (event == nullptr) {
        using ThrowFn = void(__fastcall*)(const char* text, const char* file, std::uint32_t line);
        S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, ThrowFn)(texts::kLpMouseTypeChanged.c_str(),
                                                                         texts::kConsoleInitFile.c_str(), kEventLine);
    }
    CallThis(S3RE_CALL(kEventCreate, Win32_CEvent_Create), g_mouseTypeChanged.get(), 0u, 0u, 0u, 0u);
}

// 5. (0x40b4b6..0x40b61e)
void SetGameFolder() {
    char path[kPathBytes];
    path[0] = 0;  // the original's buffer is uninitialized (only read if the call fails)
    g_importGetModuleFileNameA.get()(nullptr, path, kPathBytes);
    const std::uint32_t lastBackslash =
        CallCdecl(S3RE_CALL(kMbsrchr, msvc6::HostCrt_Mbsrchr), path, static_cast<std::uint32_t>('\\'));
    String program;
    MakeEmpty(&program);
    framework::UndoOnUnwind([&] { AssignUnwinding(&program, path); },  // state 1
                            [&] { TidyFreeOnUnwind(&program); });
    // (last - path) + 1, wrapping as the original's pointer arithmetic does.
    const std::uint32_t folderLength = lastBackslash - ArgWord(&path[0]) + 1;
    String folder;
    framework::UndoOnUnwind(  // state 4
        [&] {
            CallThis(S3RE_CALL(kConstructSubstr, msvc6::String_FromSubstr), &folder, &program, 0u, folderLength,
                     &kAllocatorByte);
            framework::UndoOnUnwind(  // state 5
                [&] {
                    CallThis(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), &g_gameFolder.get(), &folder, 0u,
                             msvc6::detail::Npos());
                },
                [&] { DestroyOnUnwind(&folder); });
            EraseAndFreeUnwinding(&folder);  // state 6
        },
        [&] { DestroyOnUnwind(&program); });
    EraseAndFreeUnwinding(&program);  // state 7
}

// 6. (0x40b623..0x40b705)
void ParseCommandLines(ConsoleThreadStart* thread) {
    CallThis(S3RE_CALL(kParseThreadCommandLine, CConsoleThread_ParseCommandLine), thread);
    const char* commandLine = thread->commandLine;
    String line;
    MakeEmpty(&line);
    if (commandLine != nullptr) {
        framework::UndoOnUnwind([&] { AssignUnwinding(&line, commandLine); },  // state 8
                                [&] { TidyFreeOnUnwind(&line); });
    }
    framework::UndoOnUnwind(
        [&] {
            CallThis(S3RE_CALL(kParseConfigCommandLine, GameConfig_ParseCommandLine), &g_config.get(), &line);
        },  // state 11
        [&] { DestroyOnUnwind(&line); });
    EraseAndFreeUnwinding(&line);  // state 12
}

// 7. (0x40b70a..0x40b92a): built and dropped.
void BuildTestRunText() {
    std::uint32_t now = 0;
    CallCdecl(kTime, &now);
    const std::uint32_t calendar = CallCdecl(kLocaltime, &now);
    const auto* text = reinterpret_cast<const char*>(static_cast<std::uintptr_t>(CallCdecl(kAsctime, calendar)));
    String date;
    MakeEmpty(&date);
    if (text != nullptr) {
        framework::UndoOnUnwind([&] { AssignUnwinding(&date, text); },  // state 13
                                [&] { TidyFreeOnUnwind(&date); });
    }
    String day;
    String prefix;
    String message;
    framework::UndoOnUnwind(  // state 16
        [&] {
            CallThis(kConstructSubstr, &day, &date, 0u, kDateCharacters, &kAllocatorByte);
            framework::UndoOnUnwind(  // state 17
                [&] {
                    MakeEmpty(&prefix);
                    framework::UndoOnUnwind(  // state 18
                        [&] { AssignUnwinding(&prefix, texts::kTestRunOn.c_str()); },
                        [&] { TidyFreeOnUnwind(&prefix); });
                    framework::UndoOnUnwind(  // state 21
                        [&] {
                            S3RE_CALL(kConcat, msvc6::String_ConcatString)(&message, &prefix, &day);
                            EraseAndFreeUnwinding(&message);  // state 22
                        },
                        [&] { DestroyOnUnwind(&prefix); });
                    EraseAndFreeUnwinding(&prefix);  // state 23
                },
                [&] { DestroyOnUnwind(&day); });
            EraseAndFreeUnwinding(&day);  // state 24
        },
        [&] { DestroyOnUnwind(&date); });
    CallThis(kDestroy, &date);
}

// 8. (0x40b92f..0x40b9b5)
void LogVersion() {
    GameDebugLog(texts::kEmpty);
    GameDebugLog(texts::kLogRule);
    const std::int32_t version = g_versionNumber;
    GameDebugLog(texts::kLogVersion, version / 100, version % 100);
    GameDebugLog(texts::kLogVersionBuild, version / 100, version % 100, g_buildInfo[0], g_buildInfo[1]);
    GameDebugLog(texts::kLogRule);
    GameDebugLog(texts::kEmpty);
}

}  // namespace

// Purpose: The game's startup on the main thread: checksums the program,
// creates the mutex and an event, reads the settings and the command line,
// finds the game folder, logs the version, raises the thread priority,
// runs the console's own setup steps, detaches from the CD if configured,
// then starts the DirectX application.
std::uint32_t __fastcall CConsoleThread_OnStart(std::uint8_t* base, void*) {
    auto* thread = reinterpret_cast<ConsoleThreadStart*>(base - offsetof(ConsoleThreadStart, thread));
    CreateSynchronization(thread);
    CallThis(S3RE_CALL_TOOLED(0x0040d700, GameConfig_ReadSettingsWithTooling, decltype(&config_registry::GameConfig_ReadSettings)), &g_config.get());
    SetGameFolder();
    ParseCommandLines(thread);
    BuildTestRunText();
    LogVersion();

    const auto* vbaseHolder = reinterpret_cast<const std::uint8_t*>(&thread->vbtable);
    CallThis(S3RE_CALL(kSetPriority, Win32_CThread_SetPriority), vbaseHolder + thread->vbtable[1], kThreadPriority);
    CallThis(S3RE_CALL(kConsoleMember409270, CConsoleThread_InstallMissionCDGraphics), thread);
    CallThis(S3RE_CALL(kConsoleMember406420, CConsoleThread_RenameOldMultiplayerMaps), thread);
    CallThis(S3RE_CALL(kConsoleMember407c30, CConsoleThread_RunPatches), thread);

    if (CallThis(S3RE_CALL(kDetachFlag, GetMemberDword2C), &g_config.get()) != kDetachNever) {
        const std::uint32_t flag = CallThis(S3RE_CALL(kDetachFlag, GetMemberDword2C), &g_config.get());
        const std::uint32_t all = (flag & 0xffffff00u) | (flag == kDetachAlways ? 1u : 0u);  // sete al
        CallThis(S3RE_CALL(kDetachFromMedium, Win32_CApplication_DetachFromMedium), thread, all);
    }
    return CallThis(S3RE_CALL(kGameAppDrawOnStart, DirectX_CGameAppDraw_OnStart), thread->appDraw);
}

using OnStartFn = std::uint32_t(__fastcall*)(std::uint8_t* base, void* edx);
S3RE_HOOK(0x0040b3f0, CConsoleThread_OnStart, OnStartFn, Original_CConsoleThread_OnStart, CConsoleThread_OnStart);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the thread object in the scene (its vbtable, a
// command line of random text or none), every callee a recording stub
// (ScopedJump; GetModuleFileNameA through its import slot) except the
// string members, _mbsrchr and the folded getter GetMemberDword2C (it reads
// g_config's real +0x2c, set per case). The stubs record their arguments
// normalized (scene and heap offsets, stack marker) and strings by
// contents. Compared: EAX, the scene, the heap, the stub log, DebugLog,
// g_buildInfo, g_mouseTypeChanged and g_gameFolder (fields and text); the
// globals are restored after the test. Not in-process: a failing operator
// new (ThrowOutOfMemory does not return; the emulator spec covers it). In
// some cases (c5) the CEvent constructor (EH state 0: the block freed) or
// GameConfig::ParseCommandLine (state 11: the command line string
// destroyed) throws a game exception; scene::Run catches it and the heap
// comparison shows the unwinding's frees.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThread = 0x800;
constexpr std::size_t kVbtable = 0x100;
constexpr std::size_t kCommandLine = 0x400;
constexpr std::uint32_t kStubTag = 0x05000000u;

struct Case {
    std::uint64_t checksum = 0;
    std::uint32_t appResult = 0;
    std::string modulePath;
    std::string asctimeText;
    bool asctimeNull = false;
    std::uint32_t now = 0;
    std::uint32_t throwIn = 0;  // 1: the CEvent constructor throws, 2: GameConfig::ParseCommandLine (c5)
};
Case g_case;

// A stub's throw: a game C++ exception (an int).
void ThrowTestException() {
    static std::uint32_t value = 0x7e57;
    using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t info);
    S3RE_CALL_AS(0x0061f027, msvc6::Crt_CxxThrowException, ThrowFn)(&value, throw_info::kInt);
}

std::uint32_t Hash(const char* text) {
    std::uint32_t h = 2166136261u;
    for (; *text != 0; ++text) {
        h = (h ^ static_cast<std::uint8_t>(*text)) * 16777619u;
    }
    return h;
}

std::uint64_t __fastcall ChecksumStub(const void* self, void*) {
    scene::Log({kStubTag | 1, scene::Norm(scene::Address(self))});
    return g_case.checksum;
}
std::uint32_t __fastcall MutexCreateStub(const void* self, void*, std::uint32_t security, std::uint32_t owned,
                                         const char* name) {
    scene::Log({kStubTag | 2, scene::Norm(scene::Address(self)), security, owned, Hash(name)});
    return 0x3a000000u;
}
std::uint32_t __fastcall EventConstructStub(const void* self, void*) {
    scene::Log({kStubTag | 3, scene::Norm(scene::Address(self))});
    if (g_case.throwIn == 1) {
        ThrowTestException();
    }
    return scene::Address(self);
}
std::uint32_t __fastcall EventCreateStub(const void* self, void*, std::uint32_t a, std::uint32_t b,
                                         std::uint32_t c, std::uint32_t d) {
    scene::Log({kStubTag | 4, scene::Norm(scene::Address(self)), a, b, c, d});
    return 0x3b000000u;
}
std::uint32_t __fastcall MemberStub(const void* self, void*) {
    scene::Log({kStubTag | 5, scene::Norm(scene::Address(self))});
    return 0x3c000000u;
}
std::uint32_t __fastcall MemberStub2(const void* self, void*) {
    scene::Log({kStubTag | 6, scene::Norm(scene::Address(self))});
    return 0x3c100000u;
}
std::uint32_t __fastcall MemberStub3(const void* self, void*) {
    scene::Log({kStubTag | 7, scene::Norm(scene::Address(self))});
    return 0x3c200000u;
}
std::uint32_t __fastcall MemberStub4(const void* self, void*) {
    scene::Log({kStubTag | 8, scene::Norm(scene::Address(self))});
    return 0x3c300000u;
}
std::uint32_t __fastcall MemberStub5(const void* self, void*) {
    scene::Log({kStubTag | 9, scene::Norm(scene::Address(self))});
    return 0x3c400000u;
}
std::uint32_t __fastcall ConfigParseStub(const void* self, void*, const String* line) {
    const char* text = msvc6::detail::CStr(line);
    scene::Log({kStubTag | 10, scene::Norm(scene::Address(self)), scene::Norm(scene::Address(line)), line->len,
                Hash(text)});
    if (g_case.throwIn == 2) {
        ThrowTestException();
    }
    return 0x3d000000u;
}
std::uint32_t __stdcall ModuleFileNameStub(const void* module, char* buffer, std::uint32_t size) {
    scene::Log({kStubTag | 11, scene::Address(module), scene::Norm(scene::Address(buffer)), size});
    std::memcpy(buffer, g_case.modulePath.c_str(), g_case.modulePath.size() + 1);
    return static_cast<std::uint32_t>(g_case.modulePath.size());
}
std::uint32_t __cdecl TimeStub(std::uint32_t* now) {
    scene::Log({kStubTag | 12, scene::Norm(scene::Address(now))});
    if (now != nullptr) {
        *now = g_case.now;
    }
    return g_case.now;
}
std::uint32_t g_calendar[9];
std::uint32_t __cdecl LocaltimeStub(const std::uint32_t* now) {
    scene::Log({kStubTag | 13, scene::Norm(scene::Address(now)), *now});
    return scene::Address(g_calendar);
}
char g_asctime[64];
std::uint32_t __cdecl AsctimeStub(const void* calendar) {
    scene::Log({kStubTag | 14, calendar == g_calendar ? 1u : 0u});
    if (g_case.asctimeNull) {
        return 0;
    }
    std::memcpy(g_asctime, g_case.asctimeText.c_str(), g_case.asctimeText.size() + 1);
    return scene::Address(g_asctime);
}
std::uint32_t __fastcall SetPriorityStub(const void* self, void*, std::uint32_t priority) {
    scene::Log({kStubTag | 15, scene::Norm(scene::Address(self)), priority});
    return 0x3e000000u;
}
std::uint32_t __fastcall DetachStub(const void* self, void*, std::uint32_t all) {
    scene::Log({kStubTag | 16, scene::Norm(scene::Address(self)), all});
    return 0x3f000000u;
}
std::uint32_t __fastcall AppDrawStub(const void* self, void*) {
    scene::Log({kStubTag | 17, scene::Norm(scene::Address(self))});
    return g_case.appResult;
}

const char* const kPaths[] = {"C:\\Spiele\\Siedler3\\S3.EXE", "D:\\S3.EXE", "S3.EXE", "", "\\\\srv\\s3\\",
                              "C:\\a\\b\\c\\d\\e\\f\\g\\h\\Siedler 3 Ultimate Collection\\S3.EXE"};
const char* const kDates[] = {"Sat Dec 05 17:30:00 2026\n", "Mon Jan 01 00:00:00 2001\n", "short\n", "",
                              "Thu Mar 30 23:59:59 2000\nand more text"};

// The globals OnStart writes and the tests compare.
struct Globals {
    std::uint32_t buildInfo[2];
    void* mouseTypeChanged;
    String gameFolder;
    std::uint32_t detachFlag;
};
Globals Save() {
    Globals g{};
    g.buildInfo[0] = g_buildInfo[0];
    g.buildInfo[1] = g_buildInfo[1];
    g.mouseTypeChanged = g_mouseTypeChanged;
    std::memcpy(&g.gameFolder, &g_gameFolder.get(), sizeof(String));
    g.detachFlag = g_config->dword2c;
    return g;
}
void Restore(const Globals& g) {
    g_buildInfo[0] = g.buildInfo[0];
    g_buildInfo[1] = g.buildInfo[1];
    g_mouseTypeChanged = g.mouseTypeChanged;
    std::memcpy(&g_gameFolder.get(), &g.gameFolder, sizeof(String));
    g_config->dword2c = g.detachFlag;
}

struct After {
    std::uint32_t words[7];
    std::string folder;
    bool operator==(const After& o) const {
        return std::memcmp(words, o.words, sizeof(words)) == 0 && folder == o.folder;
    }
};
After g_after;

void Prepare(std::uint32_t detachFlag) {
    g_buildInfo[0] = 0x11111111u;
    g_buildInfo[1] = 0x22222222u;
    g_mouseTypeChanged = nullptr;
    msvc6::detail::Clear(&g_gameFolder.get());
    g_gameFolder->allocator = 0x5a;
    g_config->dword2c = detachFlag;
}
After ReadAfter() {
    After a{};
    const String& folder = g_gameFolder.get();
    a.words[0] = g_buildInfo[0];
    a.words[1] = g_buildInfo[1];
    a.words[2] = scene::Norm(scene::Address(g_mouseTypeChanged.get()));
    a.words[3] = scene::Norm(scene::Address(folder.ptr));
    a.words[4] = folder.len;
    a.words[5] = folder.res;
    a.words[6] = folder.allocator;
    a.folder = folder.ptr != nullptr ? std::string(folder.ptr, folder.len) : std::string("<null>");
    return a;
}

void Compare(test::Context& ctx, OnStartFn ours, int cases) {
    const Globals saved = Save();
    test::ScopedJump j1(kChecksumCode, reinterpret_cast<const void*>(&ChecksumStub));
    test::ScopedJump j2(kMutexCreate, reinterpret_cast<const void*>(&MutexCreateStub));
    test::ScopedJump j3(kEventConstruct, reinterpret_cast<const void*>(&EventConstructStub));
    test::ScopedJump j4(kEventCreate, reinterpret_cast<const void*>(&EventCreateStub));
    test::ScopedJump j5(kReadSettings, reinterpret_cast<const void*>(&MemberStub));
    test::ScopedJump j6(kParseThreadCommandLine, reinterpret_cast<const void*>(&MemberStub2));
    test::ScopedJump j7(kParseConfigCommandLine, reinterpret_cast<const void*>(&ConfigParseStub));
    test::ScopedJump j8(kTime, reinterpret_cast<const void*>(&TimeStub));
    test::ScopedJump j9(kLocaltime, reinterpret_cast<const void*>(&LocaltimeStub));
    test::ScopedJump j10(kAsctime, reinterpret_cast<const void*>(&AsctimeStub));
    test::ScopedJump j11(kSetPriority, reinterpret_cast<const void*>(&SetPriorityStub));
    test::ScopedJump j12(kConsoleMember409270, reinterpret_cast<const void*>(&MemberStub3));
    test::ScopedJump j13(kConsoleMember406420, reinterpret_cast<const void*>(&MemberStub4));
    test::ScopedJump j14(kConsoleMember407c30, reinterpret_cast<const void*>(&MemberStub5));
    test::ScopedJump j15(kDetachFromMedium, reinterpret_cast<const void*>(&DetachStub));
    test::ScopedJump j16(kGameAppDrawOnStart, reinterpret_cast<const void*>(&AppDrawStub));
    const std::uint32_t moduleStub = scene::Address(reinterpret_cast<const void*>(&ModuleFileNameStub));
    test::PatchBytes(g_importGetModuleFileNameA.address(), &moduleStub, 4);

    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        g_case.checksum = fill.Next64();
        g_case.appResult = fill.Next32();
        g_case.modulePath = kPaths[fill.Below(6)];
        g_case.asctimeText = kDates[fill.Below(5)];
        g_case.asctimeNull = fill.Chance(1, 8);
        g_case.now = fill.Next32();
        g_case.throwIn = fill.Chance(1, 8) ? 1 + fill.Below(2) : 0;
        static const std::uint32_t kFlags[] = {0, 1, 2, 3, 0x101, 0x102, 0xffffff02u};
        const std::uint32_t detachFlag = kFlags[fill.Below(7)];
        // The vbtable (+4) and the command line (+0x14).
        scene::Put32(kThread + 4, scene::SceneAt(kVbtable));
        scene::Put32(kVbtable + 4, 0x40u + 4u * fill.Below(64));
        if (fill.Chance(1, 6)) {
            scene::Put32(kThread + 0x14, 0);
        } else {
            scene::PutText(fill, kCommandLine);
            scene::Put32(kThread + 0x14, scene::SceneAt(kCommandLine));
        }
        std::memcpy(initial, s, sizeof(initial));
        auto* base = scene::ScenePtr(kThread + 0xd8);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            Prepare(detachFlag);
            const std::uint32_t eax = Original_CConsoleThread_OnStart(base, nullptr);
            g_after = ReadAfter();
            return eax;
        });
        const After afterOriginal = g_after;
        const scene::Result b = scene::Run(initial, options, [&] {
            Prepare(detachFlag);
            const std::uint32_t eax = ours(base, nullptr);
            g_after = ReadAfter();
            return eax;
        });
        if (!S3RE_EXPECT(afterOriginal == g_after) ||
            !scene::Same(ctx, a, b, 0xffffffffu, "CConsoleThread_OnStart", i)) {
            break;
        }
    }
    test::UnpatchBytes(g_importGetModuleFileNameA.address());
    Restore(saved);
}

// Wrong: the folder keeps one character less.
std::uint32_t __fastcall WrongOnStart(std::uint8_t* base, void* edx) {
    const std::uint32_t eax = CConsoleThread_OnStart(base, edx);
    String& folder = g_gameFolder.get();
    if (folder.len > 0) {
        folder.ptr[--folder.len] = 0;
    }
    return eax;
}

}  // namespace

S3RE_TEST(ConsoleOnStart_MatchOriginal) {
    Compare(ctx, &CConsoleThread_OnStart, 1000);
}

S3RE_TEST(ConsoleOnStart_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnStart, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
