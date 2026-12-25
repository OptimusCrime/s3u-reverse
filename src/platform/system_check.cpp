// portable_system_check.exe [cases]: the portable program's text and registry functions
// (portable/windows_text.cpp, windows_registry.cpp) against Windows': the same random calls,
// every result compared. Exit code 0 when all is the same. Windows' registry is a file of its
// own (portable_system_check.*, in the current folder), not the user's.

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using Lines = std::vector<std::string>;
struct HKEY__;
Lines OurTexts(unsigned seed);
Lines WindowsTexts(unsigned seed);
Lines OurSettings(unsigned seed, HKEY__* root);
Lines WindowsSettings(unsigned seed, HKEY__* root);
HKEY__* OpenOurSettings();
HKEY__* OpenWindowsSettings(const char* file);

namespace {

int Compare(const char* what, const Lines& ours, const Lines& windows) {
    int different = 0;
    for (std::size_t k = 0; k < windows.size(); ++k) {
        if (k >= ours.size() || ours[k] != windows[k]) {
            if (++different <= 12) {
                std::printf("  Windows %s\n  ours    %s\n", windows[k].c_str(), k < ours.size() ? ours[k].c_str() : "");
            }
        }
    }
    std::printf("%s: %d of %zu calls differ\n", what, different, windows.size());
    return different;
}

}  // namespace

int main(int count, char** arguments) {
    const int cases = count > 1 ? std::atoi(arguments[1]) : 1;
    int different = 0;
    HKEY__* const ours = OpenOurSettings();
    HKEY__* const windows = OpenWindowsSettings("portable_system_check.hive");
    if (windows == nullptr) {
        std::printf("no registry file\n");
        return 2;
    }
    for (int k = 1; k <= cases; ++k) {
        const auto seed = static_cast<unsigned>(k);
        different += Compare("texts", OurTexts(seed), WindowsTexts(seed));
        different += Compare("settings", OurSettings(seed, ours), WindowsSettings(seed, windows));
    }
    return different == 0 ? 0 : 1;
}
