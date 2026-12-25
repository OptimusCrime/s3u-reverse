#pragma once

// The settings GOG's installer makes.

#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace s3re::portable {

struct InstallerSetting {
    std::string key;    // "HKEY_LOCAL_MACHINE\SOFTWARE\..."
    std::string name;
    std::uint32_t type = 0;  // Windows' number
    std::vector<std::uint8_t> data;
};

// What the `REG ADD` lines of GOG's regs.cmd would write into Windows' registry; `folder` is the
// game's, without a slash at the end. Lines it doesn't know are left out.
std::vector<InstallerSetting> ReadInstallerSettings(std::istream& script, const std::string& folder);

}  // namespace s3re::portable
