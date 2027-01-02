// The main of the portable program (docs/portable_plan.md, step 2): the
// simulation alone (tooling/simulate.cpp) on any system. The user's own S3.EXE
// is read as data: its sections go into a block of memory our variables and
// tables are filled from (host/our_data.h). None of its code runs.
//
//   s3re [the game's arguments]      in the game's folder; S3RE_HOST_IMAGE names
//                                    another S3.EXE
//
//   s3re --settings [Name=value ...]  shows or changes the settings without a menu (settings_command.h)
//
//   s3re --network-relay HOST[:PORT][#FINGERPRINT]  network games through a relay (launch_options.h)
//   s3re --lobby-server HOST[:PORT][#FINGERPRINT]   another lobby for internet games
//
// The other options are the same environment variables as everywhere (S3RE_LOAD_SAVE,
// S3RE_SEED, S3RE_EXIT_AFTER_TICKS, ...).

#include "game/globals.h"
#include "application_start.h"
#include "host/data_relocation.h"
#include "host/cd_audio.h"
#include "host/host_mode.h"
#include "host/our_data.h"
#include "common/game_build.h"
#include "log.h"
#include "game/framework/exceptions.h"
#include "platform/platform.h"
#include "system/start.h"
#include "system/texts.h"
#include "launch_options.h"
#include "settings_command.h"
#include "tooling/input_inject.h"
#include "tooling/trace/determinism.h"

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <thread>
#include <typeinfo>
#include <utility>
#include <vector>

namespace {

using namespace s3re::portable;

// (On ARM a plain char is unsigned unless the compiler is told otherwise: -fsigned-char.)
static_assert(static_cast<char>(-1) < 0, "the original's char is signed");

constexpr std::size_t kImageBytes = 0x003ed000;  // raw-ok: S3.EXE's SizeOfImage

// SHA-256 (FIPS 180-4) as lower-case hex.
std::string Sha256(std::vector<std::uint8_t> data) {
    static constexpr std::uint32_t kRound[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    std::uint32_t state[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                              0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    const std::uint64_t bits = static_cast<std::uint64_t>(data.size()) * 8;
    data.push_back(0x80);
    while (data.size() % 64 != 56) {
        data.push_back(0);
    }
    for (int shift = 56; shift >= 0; shift -= 8) {
        data.push_back(static_cast<std::uint8_t>(bits >> shift));
    }
    const auto turn = [](std::uint32_t x, int n) { return x >> n | x << (32 - n); };
    for (std::size_t at = 0; at < data.size(); at += 64) {
        std::uint32_t w[64];
        for (int k = 0; k < 16; ++k) {
            const std::uint8_t* const p = &data[at + static_cast<std::size_t>(k) * 4];
            w[k] = static_cast<std::uint32_t>(p[0]) << 24 | static_cast<std::uint32_t>(p[1]) << 16 |
                   static_cast<std::uint32_t>(p[2]) << 8 | p[3];
        }
        for (int k = 16; k < 64; ++k) {
            w[k] = w[k - 16] + (turn(w[k - 15], 7) ^ turn(w[k - 15], 18) ^ w[k - 15] >> 3) + w[k - 7] +
                   (turn(w[k - 2], 17) ^ turn(w[k - 2], 19) ^ w[k - 2] >> 10);
        }
        std::uint32_t v[8];
        std::memcpy(v, state, sizeof(v));
        for (int k = 0; k < 64; ++k) {
            const std::uint32_t a = v[7] + (turn(v[4], 6) ^ turn(v[4], 11) ^ turn(v[4], 25)) +
                                    ((v[4] & v[5]) ^ (~v[4] & v[6])) + kRound[k] + w[k];
            const std::uint32_t b =
                (turn(v[0], 2) ^ turn(v[0], 13) ^ turn(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
            std::memmove(v + 1, v, 7 * sizeof(v[0]));
            v[4] += a;
            v[0] = a + b;
        }
        for (int k = 0; k < 8; ++k) {
            state[k] += v[k];
        }
    }
    std::string hex;
    for (const std::uint32_t word : state) {
        char text[9];
        std::snprintf(text, sizeof(text), "%08x", static_cast<unsigned>(word));
        hex += text;
    }
    return hex;
}

template <typename T>
T At(const std::vector<std::uint8_t>& bytes, std::size_t offset) {
    T value{};
    if (offset + sizeof(T) <= bytes.size()) {
        std::memcpy(&value, bytes.data() + offset, sizeof(T));
    }
    return value;
}

// S3.EXE's headers and sections at their places in a block of memory.
std::uint8_t* PlaceImage(const std::vector<std::uint8_t>& file) {
    auto* const image = static_cast<std::uint8_t*>(std::calloc(1, kImageBytes));
    const std::size_t header = At<std::uint32_t>(file, 0x3c);
    const std::size_t optional = header + 24;
    const std::size_t sections = optional + At<std::uint16_t>(file, header + 20);
    std::memcpy(image, file.data(), At<std::uint32_t>(file, optional + 60));  // SizeOfHeaders
    for (unsigned k = 0; k < At<std::uint16_t>(file, header + 6); ++k) {
        const std::size_t section = sections + k * 40;
        const auto size = At<std::uint32_t>(file, section + 8);
        const auto address = At<std::uint32_t>(file, section + 12);
        const auto stored = At<std::uint32_t>(file, section + 16);
        const auto offset = At<std::uint32_t>(file, section + 20);
        std::memcpy(image + address, file.data() + offset, stored < size ? stored : size);
    }
    return image;
}

void AtEnd() {
    s3re::host::CheckVariables();
    s3re::trace::CloseDeterminismTrace();
    s3re::log::Close();
}

// An exception nobody takes: into the log, then the end (on Windows without the
// C library's message box).
[[noreturn]] void Uncaught() {
    std::string what = "no exception";
    if (std::current_exception() != nullptr) {
        try {
            throw;
        } catch (const std::exception& error) {
            what = error.what();
        } catch (const s3re::game::framework::CException& exception) {
            what = typeid(exception).name();
            what += std::string(": ") + exception.Describe();
        } catch (...) {
            what = "of a type unknown here";
        }
    }
    S3RE_LOG("ended by std::terminate, exception: %s", what.c_str());
    std::fprintf(stderr, "s3re: ended by an exception: %s\n", what.c_str());
    s3re::log::Close();
    std::_Exit(3);
}

// S3RE_EXIT_AFTER_SECONDS: for checks that hang.
void StartExitTimer() {
    const char* const seconds = std::getenv("S3RE_EXIT_AFTER_SECONDS");
    if (seconds == nullptr || std::atoi(seconds) <= 0) {
        return;
    }
    std::thread([after = std::chrono::seconds(std::atoi(seconds))] {
        std::this_thread::sleep_for(after);
        S3RE_LOG("exit-after-seconds: %d seconds passed; ending the game (exit code 0)",
                 static_cast<int>(after.count()));
        AtEnd();
        std::_Exit(0);
    }).detach();
}

// An environment variable, as the launcher sets them.
void SetOption(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

// Without any font the game would run without a single word.
void CheckFonts() {
    const std::unique_ptr<s3re::platform::Font> font(s3re::platform::OpenFont({}));
    if (font->Name().empty()) {
        S3RE_LOG("no font found on this computer");
        s3re::platform::Message("Settlers 3",
                                "No fonts were found on this computer, so the game can't show any texts. Please "
                                "install some, for example the package \"fonts-liberation\".",
                                false);
    }
}

int Fail(const char* what) {
    std::fprintf(stderr, "s3re: %s\n", what);
    ShowStartError(std::string("The game can't start: ") + what);
    return 1;
}

}  // namespace

int main(int count, char** arguments) {
    std::string program = arguments[0];
    if (!StartApplication(&program)) {
        return 1;
    }
    std::vector<std::string> words(arguments, arguments + count);
    words[0] = program;
    std::vector<std::pair<std::string, std::string>> variables;
    const std::string wrong = TakeLaunchOptions(&words, &variables);
    std::vector<char*> left;
    for (std::string& word : words) {
        left.push_back(word.data());
    }
    count = static_cast<int>(left.size());
    arguments = left.data();
    SetCommandLine(count, arguments);
    if (!wrong.empty()) {
        return Fail(wrong.c_str());
    }
    for (const auto& [name, value] : variables) {
        SetOption(name.c_str(), value.c_str());
    }
    int settingsCode = 0;
    if (SettingsCommand(count, arguments, &settingsCode)) {
        return settingsCode;
    }
    s3re::log::Open(nullptr);
    SetExitHandler(&AtEnd);
    std::set_terminate(&Uncaught);

    s3re::host_exe::CdAudioSetup({}, &s3re::log::Write);
    s3re::host_exe::CdAudioSetLoggedTarget(&s3re::host_exe::CdAudioSendCommand);

    const char* const named = std::getenv("S3RE_HOST_IMAGE");
    const std::filesystem::path path = std::filesystem::absolute(FileOf(named != nullptr ? named : "S3.EXE"));
    SetGameFile(GamePath(path));
    std::ifstream stream(path, std::ios::binary);
    const std::vector<std::uint8_t> file{std::istreambuf_iterator<char>(stream), {}};
    if (file.empty()) {
        return Fail("no S3.EXE here (start it in the game's folder, or name it in S3RE_HOST_IMAGE)");
    }
    if (Sha256(file) != s3re::kExpectedExeSha256) {
        return Fail("S3.EXE is not the expected build");
    }
    char block[24];
    std::snprintf(block, sizeof(block), "%llx",
                  static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(PlaceImage(file))));
    SetOption("S3RE_HOST_BLOCK", block);

    s3re::host::CopyOurData();
    if (!s3re::host::RelocateOurData()) {
        return Fail("the game's data does not fit this program");
    }
    // An update that a lobby server offers is a Windows program for S3.EXE: as with "-nopatch", it is never started.
    s3re::game::g_optionNoPatch = 1;
    s3re::tooling::InstallInputInjection();
    StartExitTimer();
    if (std::getenv("S3RE_SIMULATE") == nullptr) {
        CheckFonts();
    }
    return HostRun();
}
