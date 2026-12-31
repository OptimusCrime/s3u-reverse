// The start of the program with Windows' functions: s3re.exe's main (src/host/host_main.cpp) calls
// StartProgram, which opens the log, fills the game's variables and starts the tooling before any game code
// runs. The program's TLS callback does the shutdown.

#include "crash_log.h"
#include "host/host_mode.h"
#include "host/our_data.h"
#include "log.h"
#include "pristine_code.h"
#include "tooling/exit_timer.h"
#include "tooling/fault_inject.h"
#include "tooling/input_inject.h"
#include "tooling/ftp_redirect.h"
#include "tooling/registry_guard.h"
#include "tooling/version.h"
#include "tooling/windowed.h"
#include "tooling/trace/determinism.h"

#include <windows.h>

namespace {

// The S3.EXE build our addresses belong to (host_main.cpp checks the whole file's SHA-256).
constexpr DWORD kExpectedTimeDateStamp = 0x38E4B1B0;  // 2000-03-31 14:09:52 UTC
constexpr DWORD kExpectedSizeOfImage = 0x003ED000;    // raw-ok: PE header value, not a world offset

bool IsExpectedGameBuild() {
    const auto* base = reinterpret_cast<const BYTE*>(s3re::host::ImageBase());
    MEMORY_BASIC_INFORMATION region{};
    if (VirtualQuery(base, &region, sizeof(region)) == 0 || region.State != MEM_COMMIT) {
        return false;
    }
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
        return false;
    }
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) {
        return false;
    }
    S3RE_LOG("host image: base=%p timestamp=0x%08lx sizeOfImage=0x%08lx", base, nt->FileHeader.TimeDateStamp,
             nt->OptionalHeader.SizeOfImage);
    return nt->FileHeader.TimeDateStamp == kExpectedTimeDateStamp &&
           nt->OptionalHeader.SizeOfImage == kExpectedSizeOfImage;
}

void Startup(HMODULE self) {
    s3re::log::Open(self);
    // The game's variables (game/global_access.h): filled from
    // S3.EXE's .data before anything else reads or writes one.
    if (s3re::host::CopyOurData()) {
        S3RE_LOG("host: S3.EXE's data copied to our own");
    }

    char exePath[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    S3RE_LOG("s3re loaded into %s (pid %lu)", exePath, GetCurrentProcessId());
    S3RE_LOG("%s", S3RE_ORIGINAL_TOOLING_VERSION);
    s3re::crash::Install();

    if (!IsExpectedGameBuild()) {
        S3RE_LOG("not the expected S3.EXE; the tooling is not started");
        return;
    }
    s3re::pristine::SnapshotGameCode();
    if (!s3re::host::Start()) {
        S3RE_LOG("the start failed");
    }
    s3re::tooling::StartExitTimer();
    s3re::tooling::InstallWindowedMode();
    s3re::tooling::InstallInputInjection();
    s3re::tooling::InstallFtpRedirect();
    s3re::tooling::InstallRegistryGuard();
    s3re::tooling::InstallFaultInjection();  // after the FTP redirect: it wraps GetProcAddress too
}

void Shutdown() {
    S3RE_LOG("process detaching");
    s3re::trace::CloseDeterminismTrace();
    s3re::log::Close();
}

}  // namespace

namespace {
bool g_started = false;
}

namespace s3re {
// Purpose: Everything that has to be ready before the game starts.
void StartProgram() {
    g_started = true;
    Startup(GetModuleHandleW(nullptr));
}
}  // namespace s3re

// Called by Windows when the process ends, after its other threads are gone:
// the program's counterpart of DLL_PROCESS_DETACH.
extern "C" void NTAPI S3reOnProcessEnd(void*, DWORD reason, void*) {
    if (reason == DLL_PROCESS_DETACH && g_started) {
        s3re::host::CheckVariables();
        Shutdown();
    }
}
#pragma comment(linker, "/INCLUDE:_tls_used")
#pragma comment(linker, "/INCLUDE:s3re_tls_callback")
#pragma const_seg(".CRT$XLY")
extern "C" extern const PIMAGE_TLS_CALLBACK s3re_tls_callback = &S3reOnProcessEnd;
#pragma const_seg()
