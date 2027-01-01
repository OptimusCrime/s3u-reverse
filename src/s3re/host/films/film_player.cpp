// The player for films and spoken briefings (system/media.h).
//
// Starting one returns at once; at the end the window gets the players' message (MM_MCINOTIFY) with "successful" and the
// last picture stays; closing it before the end stops it and sends "aborted", as Windows' player did it
// (tools/indeo/player_probe.cpp).
// Known difference: Windows shows the film a little smaller than the screen, because the game gives
// the size 640x480 to the player's own window and the picture gets what is left inside its frame.

#include "game/globals.h"
#include "host/display_screen.h"
#include "host/films/avi_file.h"
#include "host/films/film_picture.h"
#include "host/films/indeo5.h"
#include "host/sound_mixer.h"
#include "log.h"
#include "system/c_library.h"
#include "system/media.h"
#include "system/windowing.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace s3re::films {
namespace {

constexpr std::uint32_t kMciNotify = 0x3b9;  // MM_MCINOTIFY
constexpr std::uint32_t kSuccessful = 1;     // MCI_NOTIFY_SUCCESSFUL
constexpr std::uint32_t kAborted = 4;        // MCI_NOTIFY_ABORTED
constexpr std::int32_t kDevice = 1;
constexpr std::uint32_t kFileNotFound = 275;   // MCIERR_FILE_NOT_FOUND
constexpr std::uint32_t kFileNotUsable = 296;  // MCIERR_INVALID_FILE

// Sound at the output's rate, between the file's samples in a straight line.
class SoundPlayer {
public:
    explicit SoundPlayer(const Sound& sound) : sound_(sound), frames_(sound.samples.size() / 2) {
        if (frames_ != 0) {
            output_.reset(host::OpenSoundOutput([this](std::int16_t* to, std::size_t count) { Fill(to, count); }));
        }
    }
    bool Ended() const { return output_ == nullptr || ended_; }

private:
    void Fill(std::int16_t* to, std::size_t count) {
        for (std::size_t k = 0; k < count; ++k, position_ += sound_.rate) {
            const std::uint64_t frame = position_ / host::kMixRate;
            const auto part = static_cast<std::int32_t>(position_ % host::kMixRate);
            for (std::size_t side = 0; side < 2; ++side) {
                const std::int32_t first = At(frame, side);
                const std::int32_t step = At(frame + 1, side) - first;
                to[2 * k + side] = static_cast<std::int16_t>(first + static_cast<std::int64_t>(step) * part /
                                                                         static_cast<std::int32_t>(host::kMixRate));
            }
        }
        ended_ = position_ / host::kMixRate >= frames_;
    }
    std::int32_t At(std::uint64_t frame, std::size_t side) const {
        return frame < frames_ ? sound_.samples[static_cast<std::size_t>(frame) * 2 + side] : 0;
    }

    const Sound& sound_;
    std::uint64_t frames_;
    std::uint64_t position_ = 0;  // in frames of the file times the output's rate
    std::atomic<bool> ended_{false};
    std::unique_ptr<host::SoundOutput> output_;  // the last member: gone first
};

// A film or a voice that is open; what plays it is a thread of its own.
class Media {
public:
    explicit Media(Film film) : film_(std::move(film)) {}
    explicit Media(Sound sound) { film_.sound = std::move(sound); }
    ~Media() { Stop(); }
    Media(const Media&) = delete;
    Media& operator=(const Media&) = delete;

    void Play(void* notify) {
        Stop();
        stop_ = false;
        thread_ = std::thread([this, notify] {
            const bool ended = Run();
            if (notify != nullptr) {
                PostToWindow(notify, kMciNotify, ended ? kSuccessful : kAborted, kDevice);
            }
        });
    }
    void Stop() {
        {
            const std::lock_guard guard(lock_);
            stop_ = true;
        }
        wake_.notify_all();
        if (thread_.joinable()) {
            thread_.join();
        }
    }

private:
    using Clock = std::chrono::steady_clock;

    // False: stopped before this time.
    bool WaitUntil(Clock::time_point time) {
        std::unique_lock guard(lock_);
        return !wake_.wait_until(guard, time, [this] { return stop_; });
    }

    // Plays from the beginning; true when the end was reached.
    bool Run() {
        const SoundPlayer sound(film_.sound);
        const Clock::time_point start = Clock::now();
        const std::chrono::microseconds each(film_.microsecondsPerFrame);
        Indeo5Decoder decoder;
        std::vector<std::uint16_t> pixels;
        unsigned damaged = 0;
        unsigned shown = 0;
        for (std::size_t k = 0; k < film_.frames.size(); ++k) {
            damaged += decoder.Decode(film_.Frame(k)) ? 0 : 1;
            // A picture whose time is over is decoded (the next ones need it) but not shown.
            const bool late = Clock::now() >= start + each * (k + 1);
            const Picture* const picture = decoder.Current();
            if (picture != nullptr && !late) {
                DrawDoubled(*picture, pixels);
            }
            if (!WaitUntil(start + each * k)) {
                return false;
            }
            if (picture != nullptr && !late) {
                const std::lock_guard guard(host::screen::Lock());
                host::screen::Show(reinterpret_cast<const std::uint8_t*>(pixels.data()),
                                   {static_cast<std::uint32_t>(picture->planes[0].width * 2),
                                    static_cast<std::uint32_t>(picture->planes[0].height * 2)});
                ++shown;
            }
        }
        if (!film_.frames.empty()) {
            S3RE_LOG("film: %u of %u pictures shown, %u damaged", shown, static_cast<unsigned>(film_.frames.size()),
                     damaged);
            return WaitUntil(start + each * film_.frames.size());
        }
        while (!sound.Ended()) {
            if (!WaitUntil(Clock::now() + std::chrono::milliseconds(20))) {
                return false;
            }
        }
        return true;
    }

    Film film_;
    std::mutex lock_;
    std::condition_variable wake_;
    bool stop_ = false;
    std::thread thread_;
};

// What is open: one film and one voice.
std::mutex g_lock;
std::unique_ptr<Media> g_film;
std::unique_ptr<Media> g_voice;

// Opens `path` with `read` (giving an optional Film or Sound) in place of what `media` has, and plays it.
template <typename Read>
std::uint32_t OpenAndPlay(std::unique_ptr<Media>& media, const std::string& path, void* notify, Read read) {
    std::vector<std::uint8_t> file = ReadWholeFile(path);
    if (file.empty()) {
        S3RE_LOG("film: no file %s", path.c_str());
        return kFileNotFound;
    }
    auto content = read(std::move(file));
    if (!content) {
        S3RE_LOG("film: %s: not a file of the game's kind", path.c_str());
        return kFileNotUsable;
    }
    const std::lock_guard guard(g_lock);
    media = std::make_unique<Media>(std::move(*content));
    media->Play(notify);
    return 0;
}

void Close(std::unique_ptr<Media>& media) {
    const std::lock_guard guard(g_lock);
    media.reset();
}

}  // namespace
}  // namespace s3re::films

namespace s3re {

std::uint32_t PlayFilm(const std::string& path, void* window) {
    return films::OpenAndPlay(films::g_film, path, window, [&path](std::vector<std::uint8_t> file) {
        std::optional<films::Film> film = films::ReadFilm(std::move(file));
        if (film) {
            S3RE_LOG("film: %s, %u pictures, %u Hz", path.c_str(), static_cast<unsigned>(film->frames.size()),
                     film->sound.rate);
        }
        return film;
    });
}

void CloseFilm() { films::Close(films::g_film); }

std::uint32_t PlayVoice(const std::string& path) {
    return films::OpenAndPlay(films::g_voice, path, nullptr, [&path](const std::vector<std::uint8_t>& file) {
        std::optional<films::Sound> sound = films::ReadWave(file);
        if (sound) {
            S3RE_LOG("film: voice %s, %u ms", path.c_str(),
                     static_cast<unsigned>(sound->samples.size() / 2 * 1000ull / sound->rate));
        }
        return sound;
    });
}

void CloseVoice() { films::Close(films::g_voice); }

int PlayerErrorText(std::uint32_t error, char* text, std::uint32_t size) {
    const char* const said = error == films::kFileNotFound    ? "The film or sound file was not found."
                             : error == films::kFileNotUsable ? "The film or sound file cannot be played."
                                                              : "The film or sound cannot be played.";
    std::snprintf(text, size, "%s", said);
    return 1;
}

}  // namespace s3re
