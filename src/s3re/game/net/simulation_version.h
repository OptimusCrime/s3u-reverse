#pragma once

// Which programs may play together: those whose simulations do exactly the same.

#include <array>
#include <cstdint>

namespace s3re::game::net {

// The number of our simulation's behaviour. Raise it by one with every change after which the same map, the same
// random numbers and the same commands give another game (docs/network_layer.md, "Who may play together"). It is not
// the value savegames hold: that is still the original's checksum of its own code (g_buildInfo).
inline constexpr std::uint32_t kSimulationVersion = 1;

// What a host says of its program, in a session's description and in the lobby's record of a game: where the
// original has the checksum of its code.
using NetworkBuild = std::array<std::uint32_t, 2>;

constexpr NetworkBuild NetworkBuildOf(std::uint32_t simulationVersion) {
    constexpr std::uint32_t kOurs = 0x45523353;  // "S3RE"; no build of the original has it
    return {simulationVersion, kOurs};
}

// This program's. S3RE_SIMULATION_VERSION=N: as if it had that number (tools/check_multiplayer.py --other-version).
const NetworkBuild& OwnNetworkBuild();

// Whether a host with this value can play with us. If not, the original's own reaction follows: its game is listed with
// its version behind the name, and joining it is refused ("other patch level").
bool SameNetworkBuild(const std::uint32_t (&build)[2]);

}  // namespace s3re::game::net
