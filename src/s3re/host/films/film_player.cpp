// The player for films and spoken briefings (film_player.h).
//
// As Windows' player does it for the same commands (tools/indeo/player_probe.cpp): "play ... notify"
// returns at once; at the end the window gets MM_MCINOTIFY with "successful" and the last picture
// stays; a "close" before the end stops it and sends "aborted".
// Known difference: Windows shows the film a little smaller than the screen, because the game gives
// the size 640x480 to the player's own window and the picture gets what is left inside its frame.

#include "host/films/film_player.h"

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS

#include "host/display_screen.h"
#include "host/films/avi_file.h"
#include "host/films/film_picture.h"
#include "host/films/indeo5.h"
#include "host/sound_mixer.h"
#include "log.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>

namespace s3re::films {
namespace {

constexpr UINT kMciNotify = 0x3b9;  // MM_MCINOTIFY
constexpr WPARAM kSuccessful = 1;   // MCI_NOTIFY_SUCCESSFUL
constexpr WPARAM kAborted = 4;      // MCI_NOTIFY_ABORTED
constexpr LPARAM kDevice = 1;
constexpr DWORD kUnknownDevice = 263;     // MCIERR_INVALID_DEVICE_NAME
constexpr DWORD kUnknownCommand = 261;    // MCIERR_UNRECOGNIZED_COMMAND
constexpr DWORD kFileNotFound = 275;      // MCIERR_FILE_NOT_FOUND
constexpr DWORD kFileNotUsable = 296;     // MCIERR_INVALID_FILE
constexpr DWORD kNoSuchValue = 274;       // MCIERR_UNSUPPORTED_FUNCTION

std::vector<std::uint8_t> ReadWhole(const std::string& path) {
    std::vector<std::uint8_t> bytes;
    const HANDLE file = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return bytes;
    }
    bytes.resize(GetFileSize(file, nullptr));
    DWORD read = 0;
    if (ReadFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr) == 0) {
        read = 0;
    }
    bytes.resize(read);
    CloseHandle(file);
    return bytes;
}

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
                to[2 * k + side] = static_cast<std::int16_t>(
                    first + static_cast<std::int64_t>(step) * part / static_cast<std::int32_t>(host::kMixRate));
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

    void Play(HWND notify) {
        Stop();
        stop_ = false;
        thread_ = std::thread([this, notify] {
            const bool ended = Run();
            if (notify != nullptr) {
                PostMessageA(notify, kMciNotify, ended ? kSuccessful : kAborted, kDevice);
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

std::mutex g_lock;
auto& OpenMedia() {
    static auto* const media = new std::map<std::string, std::unique_ptr<Media>>;  // by alias
    return *media;
}

// "open AVIVideo!<file> alias <name>" or "open <file> alias <name>"; a file name may have blanks.
DWORD Open(std::string_view rest) {
    constexpr std::string_view kFilm = "AVIVideo!";
    constexpr std::string_view kAlias = " alias ";
    const std::size_t alias = rest.rfind(kAlias);
    if (alias == std::string_view::npos) {
        return kUnknownCommand;
    }
    const std::string name(rest.substr(alias + kAlias.size()));
    const bool isFilm = rest.starts_with(kFilm);
    const std::string path(rest.substr(0, alias).substr(isFilm ? kFilm.size() : 0));
    std::vector<std::uint8_t> file = ReadWhole(path);
    if (file.empty()) {
        S3RE_LOG("film: no file %s", path.c_str());
        return kFileNotFound;
    }
    std::unique_ptr<Media> media;
    if (isFilm) {
        std::optional<Film> film = ReadFilm(std::move(file));
        if (film) {
            S3RE_LOG("film: %s, %u pictures, %u Hz", path.c_str(), static_cast<unsigned>(film->frames.size()),
                    film->sound.rate);
            media = std::make_unique<Media>(std::move(*film));
        }
    } else if (std::optional<Sound> sound = ReadWave(file)) {
        S3RE_LOG("film: voice %s, %u ms", path.c_str(),
                 static_cast<unsigned>(sound->samples.size() / 2 * 1000ull / sound->rate));
        media = std::make_unique<Media>(std::move(*sound));
    }
    if (media == nullptr) {
        S3RE_LOG("film: %s: not a file of the game's kind", path.c_str());
        return kFileNotUsable;
    }
    OpenMedia()[name] = std::move(media);
    return 0;
}

std::string_view NextWord(std::string_view& rest) {
    const std::size_t end = std::min(rest.find(' '), rest.size());
    const std::string_view word = rest.substr(0, end);
    rest.remove_prefix(std::min(end + 1, rest.size()));
    return word;
}

}  // namespace

DWORD __stdcall SendStringA(const char* command, char* answer, UINT size, HWND window) {
    if (answer != nullptr && size != 0) {
        answer[0] = '\0';
    }
    const std::lock_guard guard(g_lock);
    std::string_view rest(command);
    const std::string_view verb = NextWord(rest);
    if (verb == "open") {
        return Open(rest);
    }
    const auto found = OpenMedia().find(std::string(NextWord(rest)));
    if (found == OpenMedia().end()) {
        return kUnknownDevice;
    }
    if (verb == "play") {
        found->second->Play(rest.find("notify") != std::string_view::npos ? window : nullptr);
    } else if (verb == "stop") {
        found->second->Stop();
    } else if (verb == "close") {
        OpenMedia().erase(found);
    } else if (verb == "status") {
        return kNoSuchValue;  // (it has no window of its own to be placed)
    } else if (verb != "window") {
        return kUnknownCommand;
    }
    return 0;
}

BOOL __stdcall GetErrorStringA(DWORD error, char* text, UINT size) {
    const char* const said = error == kFileNotFound    ? "The film or sound file was not found."
                             : error == kFileNotUsable ? "The film or sound file cannot be played."
                                                       : "The film or sound cannot be played.";
    std::snprintf(text, size, "%s", said);
    return TRUE;
}

bool UseOwnFilms() {
    char wish[8] = "";
    GetEnvironmentVariableA("S3RE_OWN_FILMS", wish, sizeof(wish));
    return sizeof(void*) == 8 ? wish[0] != '0' : wish[0] == '1';
}

}  // namespace s3re::films

#endif  // S3RE_DIRECT_CALLS
