// --registry-guard (S3RE_REGISTRY_GUARD=1; launcher --registry-guard,
// tools/check_lobby.py): the game cannot change the registry. Tooling, also
// in original mode (`--original`).
//
// S3.EXE changes the registry only through three ADVAPI32 imports, all
// called by Win32::CRegistryKey (win32_registry.cpp): RegSetValueExA
// (SetValue 0x617c80), RegCreateKeyExA (Create 0x6164a0) and RegDeleteKeyA
// (DeleteSubKey 0x6166e0). The guard swaps their import slots for wrappers:
//   RegSetValueExA, RegDeleteKeyA: refused with ERROR_ACCESS_DENIED (the
//     game's CRegistryKey throws its Windows error, as for any failed
//     registry call);
//   RegCreateKeyExA: only an existing key passes (opened with
//     RegOpenKeyExA first: it exists, so creating it changes nothing; then
//     the previous import slot's function, the real one or the FTP
//     redirect's, runs); a missing key is refused.
// Each refusal is logged as "registry-guard: ..." with the value or key
// name (never the data). Lobby runs that reach code which stores the
// settings (GameConfig::WriteSettings 0x40f4a0: its callers are
// GameConfig::SetSerial and the console's clean exit) or the patch key
// would otherwise write the user's settings (HKLM\Software\BlueByte\
// Siedler3\1.0, under Windows' registry virtualization the user's
// VirtualStore). tools/check_lobby.py compares the registry before and
// after each run as well.

#include "tooling/registry_guard.h"

#include "common/word_size.h"
#include "game/globals.h"
#include "log.h"
#include "system/registry.h"

#include <windows.h>

#include <cstdint>

namespace s3re::tooling {

namespace {

using game::RegCreateKeyExAImport;
using game::RegDeleteKeyAImport;
using game::RegSetValueExAImport;

RegCreateKeyExAImport g_previousCreateKey = nullptr;
volatile LONG g_refusals = 0;

const char* Text(const char* name) { return name != nullptr ? name : "(default)"; }

std::int32_t __stdcall GuardSetValue(RegistryKeyHandle /*key*/, const char* name, std::uint32_t /*reserved*/,
                                     std::uint32_t type, const void* /*data*/, std::uint32_t size) {
    const LONG n = InterlockedIncrement(&g_refusals);
    S3RE_LOG("registry-guard: RegSetValueExA %s (type %u, %u bytes) refused (refusal %ld)", Text(name), type, size, n);
    return ERROR_ACCESS_DENIED;
}

std::int32_t __stdcall GuardDeleteKey(RegistryKeyHandle /*key*/, const char* subKey) {
    const LONG n = InterlockedIncrement(&g_refusals);
    S3RE_LOG("registry-guard: RegDeleteKeyA %s refused (refusal %ld)", Text(subKey), n);
    return ERROR_ACCESS_DENIED;
}

std::int32_t __stdcall GuardCreateKey(RegistryKeyHandle key, const char* subKey, std::uint32_t reserved,
                                      const char* keyClass, std::uint32_t options, std::uint32_t sam,
                                      const void* security, RegistryKeyHandle* result, std::uint32_t* disposition) {
    HKEY existing = nullptr;
#if S3RE_64BIT()
    // (the game's own imports see the registry as a 32-bit program: host/registry_view.cpp)
    const LONG opened = game::g_importRegOpenKeyExA.get()(key, subKey, 0, KEY_READ,
                                                               reinterpret_cast<RegistryKeyHandle*>(&existing));
#else
    const LONG opened = RegOpenKeyExA(reinterpret_cast<HKEY>(key), subKey, 0, KEY_READ, &existing);
#endif
    if (opened != ERROR_SUCCESS) {
        const LONG n = InterlockedIncrement(&g_refusals);
        S3RE_LOG("registry-guard: RegCreateKeyExA of the missing key %s refused (refusal %ld)", Text(subKey), n);
        return ERROR_ACCESS_DENIED;
    }
#if S3RE_64BIT()
    game::g_importRegCloseKey.get()(reinterpret_cast<RegistryKeyHandle>(existing));
#else
    RegCloseKey(existing);
#endif
    return g_previousCreateKey(key, subKey, reserved, keyClass, options, sam, security, result, disposition);
}

template <typename T>
T SwapImport(T& slot, T value) {
    DWORD old = 0;
    VirtualProtect(&slot, sizeof(value), PAGE_READWRITE, &old);
    const T previous = slot;
    slot = value;
    VirtualProtect(&slot, sizeof(value), old, &old);
    return previous;
}

}  // namespace

void InstallRegistryGuard() {
    char value[8] = {};
    const DWORD length = GetEnvironmentVariableA("S3RE_REGISTRY_GUARD", value, sizeof(value));
    if (length != 1 || value[0] != '1') {
        return;
    }
    SwapImport<RegSetValueExAImport>(game::g_importRegSetValueExA, &GuardSetValue);
    SwapImport<RegDeleteKeyAImport>(game::g_importRegDeleteKeyA, &GuardDeleteKey);
    g_previousCreateKey = SwapImport<RegCreateKeyExAImport>(game::g_importRegCreateKeyExA, &GuardCreateKey);
    S3RE_LOG("registry-guard: the game's registry writes are refused (S3RE_REGISTRY_GUARD)");
}

}  // namespace s3re::tooling
