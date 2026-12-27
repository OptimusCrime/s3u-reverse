// portable_system_check [cases [FILE]]: the portable program's texts, settings and files
// (portable/system/languages.cpp, registry.cpp, files.cpp) against Windows': the same random calls,
// every result compared. Exit code 0 when all is the same. Windows' registry is a file of its
// own (portable_system_check.*, in the current folder), not the user's. The results also go into FILE:
// on another system, where only ours run, it must be the same as Windows' (tools/check_portable_system.py).

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using Lines = std::vector<std::string>;
Lines OurTexts(unsigned seed);
Lines OurSettings(unsigned seed, void* root);
Lines OurFiles(unsigned seed);
void* OpenOurSettings();
#ifdef _WIN32
Lines WindowsTexts(unsigned seed);
Lines WindowsSettings(unsigned seed, void* root);
Lines WindowsFiles(unsigned seed);
void* OpenWindowsSettings(const char* file);
#endif

namespace {

namespace fs = std::filesystem;

std::ofstream g_results;

int Compare(const char* what, const Lines& ours, const Lines& windows) {
    int different = 0;
    for (std::size_t k = 0; k < windows.size(); ++k) {
        g_results << windows[k] << '\n';
        if (k >= ours.size() || ours[k] != windows[k]) {
            if (++different <= 12) {
                std::printf("  Windows %s\n  ours    %s\n", windows[k].c_str(), k < ours.size() ? ours[k].c_str() : "");
            }
        }
    }
    std::printf("%s: %d of %zu calls differ\n", what, different, windows.size());
    return different;
}

// The calls on files, in a new folder of their own.
Lines InFolder(const char* name, Lines (*run)(unsigned), unsigned seed) {
    const fs::path before = fs::current_path();
    fs::create_directory(name);
    fs::current_path(name);
    Lines lines = run(seed);
    for (const auto& entry : fs::recursive_directory_iterator(".")) {
        if (entry.is_regular_file()) {
            fs::permissions(entry.path(), fs::perms::owner_write, fs::perm_options::add);
        }
    }
    fs::current_path(before);
    fs::remove_all(name);
    return lines;
}

}  // namespace

int main(int count, char** arguments) {
    const int cases = count > 1 ? std::atoi(arguments[1]) : 1;
    int different = 0;
    // (Ours start from this file and write it: neither a program's own settings nor an earlier run's.)
    if (std::ifstream("s3re_settings.txt")) {
        std::printf("start it in an empty folder: here is a s3re_settings.txt\n");
        return 2;
    }
    if (count > 2) {
        g_results.open(arguments[2], std::ios::binary);
    }
    void* const ours = OpenOurSettings();
#ifdef _WIN32
    void* const windows = OpenWindowsSettings("portable_system_check.hive");
    if (windows == nullptr) {
        std::printf("no registry file\n");
        return 2;
    }
#endif
    for (int k = 1; k <= cases; ++k) {
        const auto seed = static_cast<unsigned>(k);
        const Lines texts = OurTexts(seed);
        const Lines settings = OurSettings(seed, ours);
        const Lines files = InFolder("system-check-ours", OurFiles, seed);
#ifdef _WIN32
        different += Compare("texts", texts, WindowsTexts(seed));
        different += Compare("settings", settings, WindowsSettings(seed, windows));
        different += Compare("files", files, InFolder("system-check-windows", WindowsFiles, seed));
#else
        for (const Lines& lines : {texts, settings, files}) {
            different += Compare("ours", lines, lines);
        }
#endif
    }
    return different == 0 ? 0 : 1;
}
