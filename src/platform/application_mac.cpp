// application.h for macOS, what SDL has no function for: with Apple's Core Foundation.

#include "platform/application.h"

#include <CoreFoundation/CoreFoundation.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

namespace s3re::platform {

namespace {

std::string TextOf(CFStringRef text) {
    char buffer[64] = {};
    return text != nullptr && CFStringGetCString(text, buffer, sizeof(buffer), kCFStringEncodingUTF8) ? buffer : "";
}

}  // namespace

bool IsApplication() {
    const CFBundleRef bundle = CFBundleGetMainBundle();
    return bundle != nullptr && CFBundleGetIdentifier(bundle) != nullptr;  // (a plain file has none)
}

// macOS lets the user combine any language with any region, the C library has only the usual
// pairs. The formats belong to the region, so that one counts first.
void TakeUserFormats() {
    if (std::getenv("LANG") != nullptr || std::getenv("LC_ALL") != nullptr) {
        return;
    }
    const CFLocaleRef user = CFLocaleCopyCurrent();
    const std::string language = TextOf(static_cast<CFStringRef>(CFLocaleGetValue(user, kCFLocaleLanguageCode)));
    const std::string region = TextOf(static_cast<CFStringRef>(CFLocaleGetValue(user, kCFLocaleCountryCode)));
    CFRelease(user);

    std::vector<std::string> names;
    std::error_code error;
    for (std::filesystem::directory_iterator at("/usr/share/locale", error), end; at != end && !error;
         at.increment(error)) {
        names.push_back(at->path().filename().string());
    }
    std::sort(names.begin(), names.end());
    const std::string ending = "_" + region + ".UTF-8";
    const auto take = [&](const auto& fits) {
        const auto found = std::find_if(names.begin(), names.end(), fits);
        return found != names.end() && setenv("LANG", found->c_str(), 1) == 0;
    };
    take([&](const std::string& name) { return name == language + ending; }) ||
        take([&](const std::string& name) { return name == "en" + ending; }) ||
        take([&](const std::string& name) { return !region.empty() && name.ends_with(ending); }) ||
        take([&](const std::string& name) { return name.starts_with(language + "_") && name.ends_with(".UTF-8"); });
}

}  // namespace s3re::platform
