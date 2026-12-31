// Libraries and components (system/program.h): the parts of DirectX the game looks up
// by name and the lobby's "wsock32.dll" and "wininet.dll" are our own; every other library "isn't installed", which the game copes with.

#include "system/program.h"

#include "direct_input.h"
#include "host/components.h"
#include "host/our_data.h"
#include "host/sound_mixer.h"
#include "host/wave_file.h"
#include "log.h"
#include "platform/platform.h"
#include "system/download_library.h"
#include "system/internet_library.h"
#include "system/numbers.h"
#include "system/start.h"
#include "system/texts.h"

#include <chrono>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <utility>

namespace s3re {
namespace portable {

namespace {

constexpr const char* kLibraries[] = {"ddraw.dll", "dinput.dll", "dsound.dll", "wsock32.dll", "wininet.dll"};

std::string& GameFile() {
    static std::string path;
    return path;
}

// DirectDrawEnumerateA: the primary display and no other.
std::int32_t EnumerateDisplays(std::int32_t (*callback)(const void*, char*, char*, void*), void* context) {
    char description[] = "Primary Display Driver";
    char name[] = "display";
    callback(nullptr, description, name, context);
    return 0;
}

class PlatformSound final : public host::SoundOutput {
public:
    explicit PlatformSound(host::FillSound fill)
        : fill_(std::move(fill)),
          dump_(DumpPath()),
          output_(platform::OpenSound([this](std::int16_t* samples, std::size_t frames) {
              LookForGap();
              fill_(samples, frames);
              dump_.Add(samples, frames);
          })) {}
    bool Works() const { return output_ != nullptr; }

private:
    // The system asks every few hundredths of a second. A longer pause was probably heard as a gap.
    void LookForGap() {
        using Clock = std::chrono::steady_clock;
        constexpr auto kLate = std::chrono::milliseconds(100);
        const Clock::time_point now = Clock::now();
        if (last_asked_ != Clock::time_point{} && now - last_asked_ > kLate) {
            S3RE_LOG(
                "sound: nothing asked for during %d ms",
                static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(now - last_asked_).count()));
        }
        last_asked_ = now;
    }

    static const char* DumpPath() {
        const char* const path = std::getenv("S3RE_SOUND_DUMP");
        return path != nullptr ? path : "";
    }

    host::FillSound fill_;
    host::WaveFile dump_;
    std::chrono::steady_clock::time_point last_asked_{};
    std::unique_ptr<platform::SoundOutput> output_;  // (last: it ends first)
};

std::int32_t CreateDirectSound(const void*, void** object, void*) {
    constexpr std::int32_t kNoDriver = static_cast<std::int32_t>(0x88780078);  // DSERR_NODRIVER
    *object = host::CreateOwnDirectSound(&host::OpenSoundOutput, [](void*) { return platform::IsActive(); });
    return *object != nullptr ? 0 : kNoDriver;
}

}  // namespace

void SetGameFile(const std::string& path) { GameFile() = path; }

}  // namespace portable

host::SoundOutput* host::OpenSoundOutput(FillSound fill) {
    auto output = std::make_unique<portable::PlatformSound>(std::move(fill));
    return output->Works() ? output.release() : nullptr;
}

using namespace portable;

void* OpenLibrary(const char* name) {
    for (const char* const& library : kLibraries) {
        if (SameLetters(name, library)) {
            return const_cast<const char**>(&library);
        }
    }
    SetLastSystemError(kErrorLibraryNotFound);
    return nullptr;
}

int CloseLibrary(void*) { return 1; }

void* FunctionInLibrary(void*, const char* name) {
    if (std::strcmp(name, "DirectDrawEnumerateA") == 0) {
        return reinterpret_cast<void*>(&EnumerateDisplays);
    }
    if (std::strcmp(name, "DirectInputCreateA") == 0) {
        return reinterpret_cast<void*>(&CreateMouseInput);
    }
    if (std::strcmp(name, "DirectSoundCreate") == 0) {
        return reinterpret_cast<void*>(&CreateDirectSound);
    }
    if (void* const function = InternetFunction(name)) {
        return function;
    }
    if (void* const function = DownloadFunction(name)) {
        return function;
    }
    SetLastSystemError(kErrorFunctionNotFound);
    return nullptr;
}

// The game's module is S3.EXE, wherever it was read from. Any other is there but
// has none of the functions asked for (FunctionInLibrary): the timers
// (game/framework/win32_timer.cpp) then use the game's own way without them.
void* LoadedLibrary(const char* name) {
    static char other = 0;
    return name == nullptr ? reinterpret_cast<void*>(host::ImageBase()) : &other;
}

// (S3.EXE's, not this program's own: that is ProgramPath.)
std::uint32_t FileOfLibrary(const void*, char* buffer, std::uint32_t size) { return CopyOut(GameFile(), buffer, size); }

// (There is nothing to start; its objects are our own.)
std::int32_t StartComponents(void*) { return 0; }
void StopComponents() {}

// Our DirectDraw and DirectPlay (host/components.h) are all there is.
std::int32_t NewComponent(const void* clsid, void*, std::uint32_t, const void*, void** out) {
    constexpr std::int32_t kNoSuchClass = static_cast<std::int32_t>(0x80040154);  // REGDB_E_CLASSNOTREG
    if (host::NewOwnObject(clsid, out)) {
        return 0;
    }
    *out = nullptr;
    return kNoSuchClass;
}

}  // namespace s3re
