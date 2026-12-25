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
//   seh-timer[:DELAY]  like mm-timer, but the failing timeSetEvent raises
//                   an access violation (RaiseException, "read from 0x10")
//                   instead of answering 0: the logic thread's SE translator
//                   (Win32::TranslateStructuredException 0x610380) throws a
//                   CStructuredException (constructor 0x614610, Describe
//                   0x614870, RecordExceptionInfo: errorlog.txt), CThread::
//                   Execute 0x60e2d0 catches it by reference (kind 1, the
//                   static copy) and the application shows the error box and
//                   ends the process (exit(-1)).
//   dd-display-mode  (needs --windowed, whose IDirectDraw2::SetDisplayMode
//                   replacement answers) the first SetDisplayMode answers
//                   DDERR_UNSUPPORTED: CConsoleThread::EnterState throws a
//                   CDirectDrawException (0x5be180), nobody catches it, the
//                   error box describes it (GetDescription 0x5be4e0,
//                   ErrorCodeToString 0x5be800) and the process ends.
//   dd-pixel-format  (needs --windowed) every Lock of the front surface
//                   reports RGB 444 (16 bits, neither 565 nor 555). Meant
//                   for the ASSERT at the end of CGraphicsData::Open
//                   0x5f6fd0 (GfxData.cpp line 0x249), but the graphics
//                   file names carry the format ("siedler3_00.f00f0f.dat"),
//                   so Open throws Win32::CFileNotFound first (the error
//                   box "File ... not found!", exit). Run 2026-12-14.
//   dd-overlay-caps  (needs --windowed) IDirectDraw::GetCaps claims what
//                   CMouseSurface::IsOverlaySupported 0x469470 asks for;
//                   with GDIMouse 0 (registry-copy, preset gdi-mouse-off)
//                   CDrawer::InitSurfaces creates the overlay cursor
//                   (CMouseSurface::Create, COverlaySurface::Create), which
//                   DirectDraw refuses (CDirectDrawException); the catch
//                   hides it, and Hide's DDUpdateOverlay on the overlay
//                   that was never made reads address 0 (the original
//                   too): a CStructuredException, the error box, exit.
//   heap-alloc[:BYTES]  the first HeapAlloc (the C runtime's _heap_alloc
//                   0x6217c2, through S3.EXE's import) of exactly BYTES
//                   (default 22258992 = 0x153a130: the world, CGameData's
//                   0x153a128 bytes rounded to 16) answers null: operator
//                   new fails, CLogicThread::OnStart reports it through
//                   Win32::ThrowOutOfMemory 0x610960 (COutOfMemory),
//                   uncaught, the error box, exit.
//   dd-restore      (needs --windowed --focus-loss) the first Restore of a
//                   lost surface answers DDERR_NOEXCLUSIVEMODE: CSurface::
//                   DDRestore 0x5bf400 throws a CAppNotActiveException,
//                   which CGameDrawThread::Step 0x5b66a0 catches and
//                   deletes; the next frame restores.
//   co-create-guid  the first CoCreateGuid (ole32, S3.EXE's import) answers
//                   E_FAIL: GameSettings::NewGame's game GUID (GameParams.cpp
//                   line 171) throws through Win32::ThrowHResult 0x611050
//                   (CHResult); nobody catches it, the error box, exit.
//   registry-copy   (no failure) the game's registry key is a copy:
//                   RegOpenKeyExA / RegCreateKeyExA of HKLM\SOFTWARE\
//                   BlueByte\Siedler3... open HKCU\Software\s3re-
//                   registry-copy\BlueByte\Siedler3... instead, which
//                   tools/registry_copy.py makes (HKLM's values plus a
//                   preset: patch keys, index servers, GDIMouse) for
//                   check_scripted.py --registry-setup; the game's writes
//                   land in the copy too.
//   box-no          (no failure of its own) boxes with MB_YESNO are answered
//                   IDNO instead of IDOK: e.g. RunPatches' "patch could not
//                   be installed" question (tools/virtualstore_setup.py
//                   preset patches), whose IDNO branch calls
//                   DeleteDonePatchKeys 0x408f10.
// With any kind, the game's MessageBoxA import is wrapped: every box is
// logged ("fault: box ...", caption, text and style) and answered IDOK
// (box-no: IDNO for MB_YESNO) without showing it, so a run never waits for
// a click.
// Every injected failure is logged ("fault: ...").

#include "tooling/fault_inject.h"

#include "game/globals.h"
#include "log.h"
#include "system/registry.h"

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
bool g_boxNo = false;     // box-no: MB_YESNO boxes answer IDNO
bool g_sehTimer = false;  // seh-timer: the failing timeSetEvent raises an access violation
std::uint32_t g_mmTimerDelay = 64;
std::atomic<bool> g_ddDisplayMode{false};
bool g_ddPixelFormat = false;
bool g_ddOverlayCaps = false;
std::atomic<bool> g_ddRestore{false};  // dd-restore: armed until the first restore of a lost surface
std::atomic<bool> g_coCreateGuid{false};  // co-create-guid: armed until the first call
game::CoCreateGuidImport g_realCoCreateGuid = nullptr;
bool g_registryCopy = false;
bool g_heapAlloc = false;
std::uint32_t g_heapAllocBytes = 0x153a130;  // the world: 0x153a128 rounded up to 16
std::atomic<bool> g_heapAllocFailed{false};
game::HeapAllocImport g_realHeapAlloc = nullptr;

void* __stdcall FaultHeapAlloc(void* heap, std::uint32_t flags, std::uintptr_t bytes) {
    if (bytes == g_heapAllocBytes && !g_heapAllocFailed.exchange(true)) {
        S3RE_LOG("fault: HeapAlloc(%u bytes) -> null", static_cast<unsigned>(bytes));
        return nullptr;
    }
    return g_realHeapAlloc(heap, flags, bytes);
}
game::RegOpenKeyExAImport g_realRegOpenKeyEx = nullptr;
game::RegCreateKeyExAImport g_realRegCreateKeyEx = nullptr;

constexpr char kGameKeyPrefix[] = "SOFTWARE\\BlueByte\\Siedler3";  // compared without case
constexpr char kCopyRoot[] = "Software\\s3re-registry-copy\\";

// The copy's path for a game key path under HKLM, or "" for any other key.
std::string RegistryCopyPath(RegistryKeyHandle key, const char* subKey) {
    constexpr std::size_t prefixLength = sizeof(kGameKeyPrefix) - 1;
    if (key != LocalMachineKey() || subKey == nullptr || _strnicmp(subKey, kGameKeyPrefix, prefixLength) != 0 ||
        (subKey[prefixLength] != 0 && subKey[prefixLength] != '\\')) {
        return {};
    }
    return std::string(kCopyRoot) + (subKey + sizeof("SOFTWARE\\") - 1);
}

std::int32_t __stdcall CopyRegOpenKeyEx(RegistryKeyHandle key, const char* subKey, std::uint32_t options, std::uint32_t sam,
                                        RegistryKeyHandle* result) {
    const std::string copy = RegistryCopyPath(key, subKey);
    if (copy.empty()) return g_realRegOpenKeyEx(key, subKey, options, sam, result);
    const std::int32_t status = g_realRegOpenKeyEx(reinterpret_cast<RegistryKeyHandle>(HKEY_CURRENT_USER), copy.c_str(), options, sam, result);
    S3RE_LOG("fault: RegOpenKeyExA %s -> the copy (%d)", subKey, status);
    return status;
}

std::int32_t __stdcall CopyRegCreateKeyEx(RegistryKeyHandle key, const char* subKey, std::uint32_t reserved,
                                          const char* keyClass, std::uint32_t options, std::uint32_t sam,
                                          const void* security, RegistryKeyHandle* result, std::uint32_t* disposition) {
    const std::string copy = RegistryCopyPath(key, subKey);
    if (copy.empty()) {
        return g_realRegCreateKeyEx(key, subKey, reserved, keyClass, options, sam, security, result, disposition);
    }
    const std::int32_t status = g_realRegCreateKeyEx(reinterpret_cast<RegistryKeyHandle>(HKEY_CURRENT_USER), copy.c_str(), reserved, keyClass, options, sam,
                                                     security, result, disposition);
    S3RE_LOG("fault: RegCreateKeyExA %s -> the copy (%d)", subKey, status);
    return status;
}

std::atomic<long> g_dsoundCalls{0};
std::atomic<bool> g_mmTimerFailed{false};

game::MciSendCommandAImport g_realMciSendCommand = nullptr;
game::GetProcAddressImport g_realGetProcAddress = nullptr;
game::TimeSetEventImport g_realTimeSetEvent = nullptr;
game::MessageBoxAImport g_realMessageBox = nullptr;

using DirectSoundCreateFn = std::int32_t(__stdcall*)(const GUID* device, void** sound, void* outer);
DirectSoundCreateFn g_realDirectSoundCreate = nullptr;

template <typename T>
T SwapImport(T& slot, T value) {
    DWORD old = 0;
    VirtualProtect(&slot, sizeof(value), PAGE_READWRITE, &old);
    const T previous = slot;
    slot = value;
    VirtualProtect(&slot, sizeof(value), old, &old);
    return previous;
}

std::uint32_t __stdcall FaultMciSendCommand(std::uint32_t device, std::uint32_t message, std::uintptr_t flags,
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

std::uint32_t __stdcall FaultTimeSetEvent(std::uint32_t delay, std::uint32_t resolution, game::TimerProcedure proc,
                                          std::uintptr_t user, std::uint32_t flags) {
    if (delay == g_mmTimerDelay && !g_mmTimerFailed.exchange(true)) {
        if (g_sehTimer) {
            S3RE_LOG("fault: timeSetEvent(%u ms, resolution %u, flags 0x%x) -> access violation (read from 0x10)",
                     delay, resolution, flags);
            const ULONG_PTR information[2] = {0, 0x10};  // a read from address 0x10
            RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 2, information);
            return 0;
        }
        S3RE_LOG("fault: timeSetEvent(%u ms, resolution %u, flags 0x%x) -> 0", delay, resolution, flags);
        return 0;
    }
    return g_realTimeSetEvent(delay, resolution, proc, user, flags);
}

std::int32_t __stdcall FaultCoCreateGuid(void* guid) {
    if (g_coCreateGuid.exchange(false)) {
        S3RE_LOG("fault: CoCreateGuid -> E_FAIL");
        return static_cast<std::int32_t>(0x80004005);  // E_FAIL
    }
    return g_realCoCreateGuid(guid);
}

std::string OneLine(const char* text) {
    std::string out = text != nullptr ? text : "(null)";
    for (char& c : out) {
        if (c == '\r' || c == '\n') c = '|';
    }
    return out;
}

int __stdcall FaultMessageBox(void* window, const char* text, const char* caption, std::uint32_t type) {
    const bool no = g_boxNo && (type & MB_TYPEMASK) == MB_YESNO;
    S3RE_LOG("fault: box '%s': '%s' (style 0x%x, window %s) -> %s", OneLine(caption).c_str(), OneLine(text).c_str(),
             type, window != nullptr ? "set" : "none", no ? "IDNO" : "IDOK");
    return no ? IDNO : IDOK;
}

}  // namespace

bool PixelFormatFault() {
    return g_ddPixelFormat;
}

bool TakeRestoreFault() {
    return g_ddRestore.exchange(false);
}

bool OverlayCapsFault() {
    return g_ddOverlayCaps;
}

bool TakeDisplayModeFault() {
    return g_ddDisplayMode.exchange(false);
}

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
        } else if (item == "seh-timer") {
            g_mmTimer = true;
            g_sehTimer = true;
            if (!argument.empty()) g_mmTimerDelay = static_cast<std::uint32_t>(std::atol(argument.c_str()));
        } else if (item == "co-create-guid") {
            g_coCreateGuid = true;
        } else if (item == "heap-alloc") {
            g_heapAlloc = true;
            if (!argument.empty()) g_heapAllocBytes = static_cast<std::uint32_t>(std::atol(argument.c_str()));
        } else if (item == "registry-copy") {
            g_registryCopy = true;
        } else if (item == "box-no") {
            g_boxNo = true;
        } else if (item == "dd-restore") {
            g_ddRestore = true;
        } else if (item == "dd-overlay-caps") {
            g_ddOverlayCaps = true;
        } else if (item == "dd-pixel-format") {
            g_ddPixelFormat = true;
        } else if (item == "dd-display-mode") {
            g_ddDisplayMode = true;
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
    if (g_heapAlloc) {
        g_realHeapAlloc = SwapImport<game::HeapAllocImport>(game::g_importHeapAlloc, &FaultHeapAlloc);
    }
    if (g_registryCopy) {
        g_realRegOpenKeyEx = SwapImport<game::RegOpenKeyExAImport>(game::g_importRegOpenKeyExA, &CopyRegOpenKeyEx);
        g_realRegCreateKeyEx =
            SwapImport<game::RegCreateKeyExAImport>(game::g_importRegCreateKeyExA, &CopyRegCreateKeyEx);
    }
    if (g_coCreateGuid) {
        g_realCoCreateGuid = SwapImport<game::CoCreateGuidImport>(game::g_importCoCreateGuid, &FaultCoCreateGuid);
    }
    if (g_mmTimer) {
        g_realTimeSetEvent = SwapImport<game::TimeSetEventImport>(game::g_importTimeSetEvent, &FaultTimeSetEvent);
    }
    S3RE_LOG("fault: %s (mci-open %d, dsound-create %d from call %ld, mm-timer %d delay %u, seh-timer %d, "
             "dd-display-mode %d, box-no %d, co-create-guid %d, registry-copy %d, dd-pixel-format %d, "
             "dd-overlay-caps %d, heap-alloc %d (%u bytes)); message boxes are logged and answered IDOK",
             list.c_str(), g_mciOpen, g_dsound, g_dsoundFrom, g_mmTimer, g_mmTimerDelay, g_sehTimer,
             g_ddDisplayMode.load(), g_boxNo, g_coCreateGuid.load(),
             g_registryCopy, g_ddPixelFormat, g_ddOverlayCaps,
             g_heapAlloc, g_heapAllocBytes);
}

}  // namespace s3re::tooling
