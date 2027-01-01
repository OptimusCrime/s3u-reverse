#include "game/net/simulation_version.h"

#include "log.h"
#include "system/environment_variables.h"

#include <cstdint>
#include <cstdlib>

namespace s3re::game::net {

namespace {

std::uint32_t VersionOfThisProgram() {
    char text[16] = {};
    const std::uint32_t length = LauncherOption("S3RE_SIMULATION_VERSION", text, sizeof(text));
    if (length == 0 || length >= sizeof(text)) {
        return kSimulationVersion;
    }
    const auto version = static_cast<std::uint32_t>(std::strtoul(text, nullptr, 10));
    S3RE_LOG("network: this program's simulation counts as version %u", version);
    return version;
}

}  // namespace

const NetworkBuild& OwnNetworkBuild() {
    static const NetworkBuild build = NetworkBuildOf(VersionOfThisProgram());
    return build;
}

bool SameNetworkBuild(const std::uint32_t (&build)[2]) {
    return build[0] == OwnNetworkBuild()[0] && build[1] == OwnNetworkBuild()[1];
}

}  // namespace s3re::game::net
