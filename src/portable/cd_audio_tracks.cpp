// The CD music's files and sound in the portable program (host/cd_audio_tracks.h): decoded
// by stb_vorbis, heard through src/platform.

#include "host/cd_audio_tracks.h"

#include "system/objects.h"
#include "system/texts.h"
#include "platform/platform.h"
#include "system/cd_audio.h"
#include "system/windowing.h"

#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <thread>
#include <vector>

namespace s3re::host_exe {

namespace {

std::filesystem::path TrackPath(int track) {
    char name[32];
    std::snprintf(name, sizeof(name), "MUSIC\\Track%02d.ogg", track);
    return portable::FileOf(name);
}

struct CloseTrack {
    void operator()(stb_vorbis* track) const { stb_vorbis_close(track); }
};

}  // namespace

void SetGameFolder(const std::filesystem::path&) {}  // (the current folder)

bool TrackExists(int track) {
    std::error_code error;
    return std::filesystem::exists(TrackPath(track), error);
}

std::uint32_t OtherDevice(std::uint32_t, std::uint32_t, std::uintptr_t, std::uintptr_t) {
    return cd_audio::kUnsupportedFunction;
}

void TellWindow(void* window, std::uint32_t message, std::uintptr_t how, std::uintptr_t device) {
    PostToWindow(window, message, how, device);
}

bool PlayTrack(int track, const std::atomic<bool>& stop) {
    std::ifstream stream(TrackPath(track), std::ios::binary);
    const std::vector<unsigned char> file{std::istreambuf_iterator<char>(stream), {}};
    int error = 0;
    const std::unique_ptr<stb_vorbis, CloseTrack> vorbis(
        stb_vorbis_open_memory(file.data(), static_cast<int>(file.size()), &error, nullptr));
    if (vorbis == nullptr) {
        CdAudioLog("cdaudio: track %d: no file", track);
        return !stop;
    }
    const stb_vorbis_info info = stb_vorbis_get_info(vorbis.get());
    if (info.sample_rate != 44100) {
        CdAudioLog("cdaudio: track %d: %u Hz, not 44100", track, info.sample_rate);
        return !stop;
    }
    std::atomic<bool> ended{false};
    const std::unique_ptr<platform::SoundOutput> output(
        platform::OpenSound([&](std::int16_t* samples, std::size_t frames) {
            const int read = ended ? 0
                                   : stb_vorbis_get_samples_short_interleaved(vorbis.get(), 2, samples,
                                                                              static_cast<int>(frames * 2));
            std::fill(samples + read * 2, samples + frames * 2, std::int16_t{0});
            if (read == 0) {
                ended = true;
            }
        }));
    if (output == nullptr) {
        CdAudioLog("cdaudio: track %d: no sound device", track);
        return !stop;
    }
    CdAudioLog("cdaudio: track %d playing (%u Hz, %d channel(s))", track, info.sample_rate, info.channels);
    while (!stop && !ended) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    return !stop;
}

}  // namespace s3re::host_exe
