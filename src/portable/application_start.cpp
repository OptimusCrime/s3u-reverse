#include "application_start.h"

#ifdef __APPLE__
#include "platform/application.h"
#include "platform/platform.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#include <strings.h>
#endif

namespace s3re::portable {

#ifdef __APPLE__

namespace {

namespace fs = std::filesystem;

constexpr const char* kTitle = "Settlers 3";

// The names on the disk may have other capitals.
bool IsGameFolder(const fs::path& folder) {
    std::error_code error;
    for (fs::directory_iterator at(folder, error), end; at != end && !error; at.increment(error)) {
        if (strcasecmp(at->path().filename().c_str(), "S3.EXE") == 0) {
            return true;
        }
    }
    return false;
}

// The folder of the last time, or the one the user chooses; empty: none.
fs::path GameFolder(const fs::path& remembered) {
    std::string known;
    std::getline(std::ifstream(remembered), known);
    if (!known.empty() && IsGameFolder(known)) {
        return known;
    }
    platform::Message(kTitle,
                      "Please choose the folder The Settlers 3 - Ultimate Collection is installed in, "
                      "the one with the file S3.EXE.",
                      false);
    for (;;) {
        const std::string chosen = platform::ChooseFolder("The folder with S3.EXE");
        if (chosen.empty()) {
            return {};
        }
        if (IsGameFolder(chosen)) {
            std::ofstream(remembered) << chosen << '\n';
            return chosen;
        }
        if (!platform::Message(kTitle, "There is no S3.EXE in this folder. Choose another one?", true)) {
            return {};
        }
    }
}

}  // namespace

bool StartApplication(std::string* program) {
    if (!platform::IsApplication()) {
        return true;
    }
    platform::TakeUserFormats();
    const std::string data = platform::ApplicationData();
    if (data.empty()) {
        ShowStartError("There is no folder for the settings.");
        return false;
    }
    *program = data + "s3re";
    std::error_code ignored;  // (there is none at the first start)
    fs::rename(data + "s3re.log", data + "s3re-previous.log", ignored);
    if (std::getenv("S3RE_HOST_IMAGE") != nullptr) {  // (tools/portable_launcher.py: it knows the folder)
        return true;
    }
    const fs::path folder = GameFolder(fs::path(data) / "game_folder.txt");
    if (folder.empty()) {
        return false;
    }
    std::error_code error;
    fs::current_path(folder, error);
    if (error) {
        ShowStartError("The game's folder can't be opened: " + error.message());
        return false;
    }
    return true;
}

void ShowStartError(const std::string& text) {
    if (platform::IsApplication()) {
        platform::Message(kTitle, text, false);
    }
}

#else

bool StartApplication(std::string*) { return true; }
void ShowStartError(const std::string&) {}

#endif

}  // namespace s3re::portable
