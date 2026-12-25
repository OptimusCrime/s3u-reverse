// The direct build has no DLL: s3re.exe's main (src/host/host_main.cpp) calls
// StartProgram here, and the program's TLS callback does the shutdown.
//
// s3re.dll: loaded into the original S3.EXE by s3re_launcher before any game
// code runs. Installs the hooks that redirect original functions to our
// reimplementations.

#include "common/word_size.h"
#include "crash_log.h"
#include "hooks.h"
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
#include <detours.h>

#if !(defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS)
static_assert(sizeof(void*) == 4, "s3re.dll must be built as 32-bit x86");
#endif

namespace {

// Identity of the S3.EXE build the hook addresses belong to. The launcher
// already checks the full SHA-256; this is a cheap second check in case the
// DLL is loaded some other way.
constexpr DWORD kExpectedTimeDateStamp = 0x38E4B1B0;  // 2000-03-31 14:09:52 UTC
constexpr DWORD kExpectedSizeOfImage = 0x003ED000;  // raw-ok: PE header value, not a world offset

bool IsExpectedGameBuild() {
    // S3.EXE's image: the process's own module, or the host's copy.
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
    S3RE_LOG("host image: base=%p timestamp=0x%08lx sizeOfImage=0x%08lx", base,
             nt->FileHeader.TimeDateStamp, nt->OptionalHeader.SizeOfImage);
    return nt->FileHeader.TimeDateStamp == kExpectedTimeDateStamp &&
           nt->OptionalHeader.SizeOfImage == kExpectedSizeOfImage;
}

void Startup(HMODULE self) {
    s3re::log::Open(self);
    // The direct build's game variables (game/global_access.h): filled from
    // S3.EXE's .data before anything else reads or writes one.
    if (s3re::host::Active() && s3re::host::CopyOurData()) {
        S3RE_LOG("host: S3.EXE's data copied to our own (the direct build's variables and tables)");
    }

    char exePath[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    S3RE_LOG("s3re loaded into %s (pid %lu)", exePath, GetCurrentProcessId());
    S3RE_LOG("%s", S3RE_ORIGINAL_TOOLING_VERSION);
    s3re::crash::Install();

    if (!IsExpectedGameBuild()) {
        S3RE_LOG("unexpected host executable; no hooks installed, game runs unmodified");
        return;
    }
    s3re::pristine::SnapshotGameCode();  // before the hooks' jumps are written
    if (!s3re::hooks::InstallAll()) {
        S3RE_LOG("hook installation failed; game runs unmodified");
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
    s3re::hooks::LogCallCounts();
    s3re::hooks::UninstallAll();
    s3re::trace::CloseDeterminismTrace();
    s3re::log::Close();
}

}  // namespace

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS

namespace {
bool g_started = false;
}

namespace s3re {
// Purpose: What loading s3re.dll does in the injected build.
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
#if S3RE_64BIT()  // (C names have no underscore in front there)
#pragma comment(linker, "/INCLUDE:_tls_used")
#pragma comment(linker, "/INCLUDE:s3re_tls_callback")
#else
#pragma comment(linker, "/INCLUDE:__tls_used")
#pragma comment(linker, "/INCLUDE:_s3re_tls_callback")
#endif
#pragma const_seg(".CRT$XLY")
extern "C" extern const PIMAGE_TLS_CALLBACK s3re_tls_callback = &S3reOnProcessEnd;
#pragma const_seg()

#else

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID /*reserved*/) {
    if (DetourIsHelperProcess()) {
        return TRUE;
    }
    switch (reason) {
        case DLL_PROCESS_ATTACH:
            DisableThreadLibraryCalls(instance);
            // Undo the in-memory import table change the launcher made to load us.
            DetourRestoreAfterWith();
            Startup(instance);
            break;
        case DLL_PROCESS_DETACH:
            Shutdown();
            break;
        default:
            break;
    }
    return TRUE;
}

#endif
