// LoadLibrary, GetProcAddress and CoCreateInstance: the parts of DirectX the game looks up
// by name are our own; every other library "isn't installed", which the game copes with.

#include "dinput.h"
#include "objects.h"

#include "host/sound_mixer.h"
#include "log.h"
#include "platform/platform.h"

#include <cstring>
#include <memory>
#include <utility>

namespace {

using namespace s3re::portable;

constexpr const char* kLibraries[] = {"ddraw.dll", "dinput.dll", "dsound.dll"};

// DirectDrawEnumerateA: the primary display and no other.
HRESULT __stdcall EnumerateDisplays(BOOL(__stdcall* callback)(GUID*, char*, char*, void*), void* context) {
    char description[] = "Primary Display Driver";
    char name[] = "display";
    callback(nullptr, description, name, context);
    return 0;
}

class PlatformSound final : public s3re::host::SoundOutput {
public:
    explicit PlatformSound(s3re::host::FillSound fill) : output_(s3re::platform::OpenSound(std::move(fill))) {}
    bool Works() const { return output_ != nullptr; }

private:
    std::unique_ptr<s3re::platform::SoundOutput> output_;
};

std::int32_t __stdcall CreateDirectSound(const void*, void** object, void*) {
    constexpr std::int32_t kNoDriver = static_cast<std::int32_t>(0x88780078);  // DSERR_NODRIVER
    *object = s3re::host::CreateOwnDirectSound(
        [](s3re::host::FillSound fill) -> s3re::host::SoundOutput* {
            auto* const output = new PlatformSound(std::move(fill));
            if (output->Works()) {
                return output;
            }
            delete output;
            return nullptr;
        },
        [](void*) { return s3re::platform::IsActive(); });
    return *object != nullptr ? 0 : kNoDriver;
}

}  // namespace

HMODULE LoadLibraryA(LPCSTR name) {
    for (const char* const& library : kLibraries) {
        if (SameLetters(name, library)) {
            return reinterpret_cast<HMODULE>(const_cast<const char**>(&library));
        }
    }
    SetLastError(126);  // ERROR_MOD_NOT_FOUND
    return nullptr;
}

BOOL FreeLibrary(HMODULE) { return TRUE; }

FARPROC GetProcAddress(HMODULE, LPCSTR name) {
    if (std::strcmp(name, "DirectDrawEnumerateA") == 0) {
        return reinterpret_cast<FARPROC>(&EnumerateDisplays);
    }
    if (std::strcmp(name, "DirectInputCreateA") == 0) {
        return reinterpret_cast<FARPROC>(&DirectInputCreateA);
    }
    if (std::strcmp(name, "DirectSoundCreate") == 0) {
        return reinterpret_cast<FARPROC>(&CreateDirectSound);
    }
    SetLastError(127);  // ERROR_PROC_NOT_FOUND
    return nullptr;
}

// (DirectDraw's answer comes before this one: host/display.cpp.)
HRESULT CoCreateInstance(REFGUID, IUnknown*, DWORD, REFIID, void** object) {
    *object = nullptr;
    return static_cast<HRESULT>(0x80040154);  // REGDB_E_CLASSNOTREG
}
