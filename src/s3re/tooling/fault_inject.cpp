// --fault KIND[,KIND...] (S3RE_FAULT): makes a system call of the game fail,
// so that its own error paths run: the framework's exceptions (Win32\
// Classes.cpp, DirectX\Dsound.cpp), their descriptions, the catches that
// handle them and the error box of an exception nobody catches. Tooling for
// whole-game checks of those paths (tools/check_faults.py), original mode
// alike: only S3.EXE's import address table changes, nothing of the game's
// code.
//
// Kinds:
//   mci-open        mciSendCommandA(MCI_OPEN) (GOG's _INMM.dll) answers
//                   MCIERR_INVALID_DEVICE_NAME: CCDAudio::Open 0x615740
//                   throws through ThrowMCIError 0x6114f0 (CMCIException),
//                   CCDAudio::Init 0x615520 catches it and describes it;
//                   the game goes on without CD music.
//   dsound-create[:N]  the N-th and every later DirectSoundCreate (default
//                   N = 1; GetProcAddress("DirectSoundCreate") hands out a
//                   wrapper) answers DSERR_NODRIVER: CDirectSound::Connect's
//                   CheckDSResult throws a CDirectSoundException, caught by
//                   GameConfig::DetectDirectX (N = 1) or CSoundData::Open
//                   (no sound).
//   mm-timer[:DELAY]  GetProcAddress("CreateWaitableTimerA") answers null, so
//                   every Win32::CTimer uses a multimedia timer
//                   (timeBeginPeriod / timeSetEvent); the first timeSetEvent
//                   with that delay in ms (default 64: the logic thread's
//                   tick timer, CLogicThread::OnStart) answers 0: CTimer::
//                   Start throws through ThrowMMError 0x6112a0 (CMMException),
//                   nobody catches it, the thread's HandleUnhandledException
//                   0x60e5e0 hands it to the application, whose
//                   HandleUnhandledException 0x60f010 shows the error box
//                   and ends the process (exit(-1)).
// With any kind, the game's MessageBoxA import is wrapped: every box is
// logged ("fault: box ...", caption, text and style) and answered IDOK
// without showing it, so a run never waits for a click.
// Every injected failure is logged ("fault: ...").

#include "tooling/fault_inject.h"

#include "game/globals.h"
#include "log.h"

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

namespace s3re::tooling {

namespace {

constexpr std::uint32_t kMciOpen = 0x0803;                       // MCI_OPEN
constexpr std::uint32_t kMciErrInvalidDeviceName = 256 + 7;      // MCIERR_INVALID_DEVICE_NAME
constexpr std::int32_t kDsErrNoDriver = static_cast<std::int32_t>(0x88780078);  // DSERR_NODRIVER

bool g_mciOpen = false;
bool g_dsound = false;
long g_dsoundFrom = 1;
bool g_mmTimer = false;
std::uint32_t g_mmTimerDelay = 64;

std::atomic<long> g_dsoundCalls{0};
std::atomic<bool> g_mmTimerFailed{false};

game::MciSendCommandAImport g_realMciSendCommand = nullptr;
game::GetProcAddressImport g_realGetProcAddress = nullptr;
game::TimeSetEventImport g_realTimeSetEvent = nullptr;
game::MessageBoxAImport g_realMessageBox = nullptr;

using DirectSoundCreateFn = std::int32_t(__stdcall*)(const GUID* device, void** sound, void* outer);
DirectSoundCreateFn g_realDirectSoundCreate = nullptr;

template <typename T>
T SwapImport(const game::GameGlobal<T>& slot, T value) {
    DWORD old = 0;
    VirtualProtect(&slot.get(), sizeof(value), PAGE_READWRITE, &old);
    const T previous = slot.get();
    slot.get() = value;
    VirtualProtect(&slot.get(), sizeof(value), old, &old);
    return previous;
}

std::uint32_t __stdcall FaultMciSendCommand(std::uint32_t device, std::uint32_t message, std::uint32_t flags,
                                            void* parameters) {
    if (message == kMciOpen) {
        S3RE_LOG("fault: mciSendCommandA(MCI_OPEN, flags 0x%x) -> MCIERR_INVALID_DEVICE_NAME (%u)", flags,
                 kMciErrInvalidDeviceName);
        return kMciErrInvalidDeviceName;
    }
    return g_realMciSendCommand(device, message, flags, parameters);
}

std::int32_t __stdcall FaultDirectSoundCreate(const GUID* device, void** sound, void* outer) {
    const long call = ++g_dsoundCalls;
    if (call >= g_dsoundFrom) {
        S3RE_LOG("fault: DirectSoundCreate call %ld -> DSERR_NODRIVER", call);
        return kDsErrNoDriver;
    }
    S3RE_LOG("fault: DirectSoundCreate call %ld passed on", call);
    return g_realDirectSoundCreate(device, sound, outer);
}

void* __stdcall FaultGetProcAddress(void* module, const char* name) {
    void* const result = g_realGetProcAddress(module, name);
    if ((reinterpret_cast<std::uintptr_t>(name) >> 16) == 0) {
        return result;  // an ordinal
    }
    if (g_mmTimer && std::strcmp(name, "CreateWaitableTimerA") == 0) {
        S3RE_LOG("fault: GetProcAddress(CreateWaitableTimerA) -> null (multimedia timers)");
        return nullptr;
    }
    if (g_dsound && result != nullptr && std::strcmp(name, "DirectSoundCreate") == 0) {
        g_realDirectSoundCreate = reinterpret_cast<DirectSoundCreateFn>(result);
        return reinterpret_cast<void*>(&FaultDirectSoundCreate);
    }
    return result;
}

std::uint32_t __stdcall FaultTimeSetEvent(std::uint32_t delay, std::uint32_t resolution, void* proc,
                                          std::uint32_t user, std::uint32_t flags) {
    if (delay == g_mmTimerDelay && !g_mmTimerFailed.exchange(true)) {
        S3RE_LOG("fault: timeSetEvent(%u ms, resolution %u, flags 0x%x) -> 0", delay, resolution, flags);
        return 0;
    }
    return g_realTimeSetEvent(delay, resolution, proc, user, flags);
}

std::string OneLine(const char* text) {
    std::string out = text != nullptr ? text : "(null)";
    for (char& c : out) {
        if (c == '\r' || c == '\n') c = '|';
    }
    return out;
}

int __stdcall FaultMessageBox(void* window, const char* text, const char* caption, std::uint32_t type) {
    S3RE_LOG("fault: box '%s': '%s' (style 0x%x, window %s) -> IDOK", OneLine(caption).c_str(), OneLine(text).c_str(),
             type, window != nullptr ? "set" : "none");
    return IDOK;
}

}  // namespace

void InstallFaultInjection() {
    char value[256] = {};
    const DWORD length = GetEnvironmentVariableA("S3RE_FAULT", value, sizeof(value));
    if (length == 0 || length >= sizeof(value)) {
        return;
    }
    std::string list(value, length);
    std::size_t start = 0;
    while (start <= list.size()) {
        const std::size_t comma = list.find(',', start);
        std::string item = list.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        std::string argument;
        const std::size_t colon = item.find(':');
        if (colon != std::string::npos) {
            argument = item.substr(colon + 1);
            item = item.substr(0, colon);
        }
        if (item == "mci-open") {
            g_mciOpen = true;
        } else if (item == "dsound-create") {
            g_dsound = true;
            if (!argument.empty()) g_dsoundFrom = std::atol(argument.c_str());
        } else if (item == "mm-timer") {
            g_mmTimer = true;
            if (!argument.empty()) g_mmTimerDelay = static_cast<std::uint32_t>(std::atol(argument.c_str()));
        } else if (!item.empty()) {
            S3RE_LOG("fault: unknown kind '%s' ignored", item.c_str());
        }
        if (comma == std::string::npos) break;
        start = comma + 1;
    }
    g_realMessageBox = SwapImport<game::MessageBoxAImport>(game::g_importMessageBoxA, &FaultMessageBox);
    if (g_mciOpen) {
        g_realMciSendCommand =
            SwapImport<game::MciSendCommandAImport>(game::g_importMciSendCommandA, &FaultMciSendCommand);
    }
    if (g_dsound || g_mmTimer) {
        g_realGetProcAddress =
            SwapImport<game::GetProcAddressImport>(game::g_importGetProcAddress, &FaultGetProcAddress);
    }
    if (g_mmTimer) {
        g_realTimeSetEvent = SwapImport<game::TimeSetEventImport>(game::g_importTimeSetEvent, &FaultTimeSetEvent);
    }
    S3RE_LOG("fault: %s (mci-open %d, dsound-create %d from call %ld, mm-timer %d delay %u); message boxes are "
             "logged and answered IDOK",
             list.c_str(), g_mciOpen, g_dsound, g_dsoundFrom, g_mmTimer, g_mmTimerDelay);
}

}  // namespace s3re::tooling
