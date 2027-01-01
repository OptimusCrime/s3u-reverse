#pragma once

// DirectX::CRunningSession (DirectX\netsession.cpp): a network session as its host describes it and a search finds it.

#include "game/framework/guid.h"

#include <cstdint>
#include <string>

namespace s3re::game::framework {

// A session's `flags`. They travel over the network; the numbers are DirectPlay's (DPSESSION_*).
namespace session_flags {
inline constexpr std::uint32_t kSessionNewPlayersDisabled = 0x1;
inline constexpr std::uint32_t kSessionMigrateHost = 0x4;  // another computer takes over when the host leaves
inline constexpr std::uint32_t kSessionJoinDisabled = 0x20;
inline constexpr std::uint32_t kSessionKeepAlive = 0x40;  // (always so; nobody asks)
inline constexpr std::uint32_t kSessionPasswordRequired = 0x400;
}  // namespace session_flags

struct CRunningSession {
    std::string name;
    Guid instance{};  // the session's own number; all 0: no session
    Guid application{};
    std::uint32_t flags = 0;
    std::uint32_t max_players = 0;
    std::uint32_t current_players = 0;
    std::uint32_t build[2] = {};  // the host's net::OwnNetworkBuild
    std::uint32_t version = 0;    // the host's version (major * 100 + minor)
    std::uint32_t options = 0;    // bit 0 an Amazons game

    bool IsNone() const { return instance == Guid{}; }
    // The same session, whatever its host says of it now.
    bool operator==(const CRunningSession& other) const {
        return application == other.application && instance == other.instance;
    }
    bool operator<(const CRunningSession& other) const { return name < other.name; }
};

}  // namespace s3re::game::framework
