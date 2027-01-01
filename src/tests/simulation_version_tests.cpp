// Who may play together: programs whose simulations have the same number.

#include "game/net/simulation_version.h"

#include <gtest/gtest.h>

#include <cstdint>

namespace s3re::game::net {
namespace {

TEST(SimulationVersion, OwnIsTheSame) {
    const NetworkBuild& own = OwnNetworkBuild();
    EXPECT_EQ(kSimulationVersion, own[0]);
    const std::uint32_t host[2] = {own[0], own[1]};
    EXPECT_TRUE(SameNetworkBuild(host));
}

TEST(SimulationVersion, AnotherNumberIsNot) {
    for (const std::uint32_t version : {0u, kSimulationVersion - 1, kSimulationVersion + 1, 0xffffffffu}) {
        const NetworkBuild other = NetworkBuildOf(version);
        const std::uint32_t host[2] = {other[0], other[1]};
        EXPECT_FALSE(SameNetworkBuild(host)) << version;
    }
}

TEST(SimulationVersion, TheOriginalsChecksumIsNot) {
    // (The original and our programs until 2026-12-31 sent a checksum of S3.EXE's code: any other second word.)
    const std::uint32_t host[2] = {kSimulationVersion, 0};
    EXPECT_FALSE(SameNetworkBuild(host));
}

}  // namespace
}  // namespace s3re::game::net
