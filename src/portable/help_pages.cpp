#include "help_pages.h"

#include "log.h"

#include <cctype>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>

namespace fs = std::filesystem;

namespace s3re::portable {

namespace {

std::string Small(std::string text) {
    for (char& letter : text) {
        letter = letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter + 0x20) : letter;
    }
    return text;
}

// Whether a file is found by other capitals too.
bool AnyCapitals(const fs::path& page) {
    std::string name = page.filename().string();
    for (char& letter : name) {
        const auto code = static_cast<unsigned char>(letter);
        letter = static_cast<char>(std::islower(code) ? std::toupper(code) : std::tolower(code));
    }
    std::error_code error;
    return fs::exists(page.parent_path() / name, error);
}

bool IsPage(const std::string& name) { return name.ends_with(".htm") || name.ends_with(".html"); }

// The page with the names of files in small letters. A name is what ends with one of the
// help's endings; the addresses of other computers stay.
std::string SmallNames(std::string text) {
    constexpr const char* kEndings[] = {".htm", ".gif", ".jpg", ".jpeg", ".css", ".js", ".class", ".avi", ".wav"};
    const std::string small = Small(text);
    for (const std::string ending : kEndings) {
        for (std::size_t at = small.find(ending); at != std::string::npos; at = small.find(ending, at + 1)) {
            const std::size_t before = small.find_last_of("\"'=<> \t\r\n(,", at);
            const std::size_t start = before == std::string::npos ? 0 : before + 1;
            const std::size_t end =
                at + ending.size() + (ending == ".htm" && small.compare(at, 5, ".html") == 0 ? 1 : 0);
            if (small.find(':', start) >= at) {
                text.replace(start, end - start, small, start, end - start);
            }
        }
    }
    return text;
}

void Copy(const fs::path& from, const fs::path& to) {
    const std::string name = Small(from.filename().string());
    if (!IsPage(name)) {
        fs::copy_file(from, to, fs::copy_options::overwrite_existing);
        return;
    }
    std::ifstream in(from, std::ios::binary);
    const std::string text{std::istreambuf_iterator<char>(in), {}};
    std::ofstream(to, std::ios::binary) << SmallNames(text);
}

}  // namespace

fs::path HelpPage(const fs::path& page) {
    if (AnyCapitals(page)) {
        return page;
    }
    try {
        const fs::path game = page.parent_path().parent_path();
        const fs::path copy = fs::temp_directory_path() / "s3re-help";
        for (const auto& folder : fs::directory_iterator(game)) {  // (the manual has links to the tips)
            const std::string name = Small(folder.path().filename().string());
            if (!folder.is_directory() || (name != "manual" && name != "tips")) {
                continue;
            }
            for (const auto& entry : fs::recursive_directory_iterator(folder)) {
                const fs::path target = copy / Small(entry.path().lexically_relative(game).string());
                if (entry.is_directory()) {
                    fs::create_directories(target);
                } else {
                    fs::create_directories(target.parent_path());
                    Copy(entry.path(), target);
                }
            }
        }
        return copy / Small(page.lexically_relative(game).string());
    } catch (const fs::filesystem_error& error) {
        S3RE_LOG("help: no copy with small letters: %s", error.what());
        return page;
    }
}

}  // namespace s3re::portable
