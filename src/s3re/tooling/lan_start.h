#pragma once

// LAN game tooling (lan_start.cpp): --lan-host / --lan-join (S3RE_LAN_ROLE,
// S3RE_LAN_NAME, S3RE_LAN_ADDRESS) and --stay-active (S3RE_STAY_ACTIVE).

#include <cstddef>
#include <cstdint>

namespace s3re::game::menus {
struct CDrawThread;
}

namespace s3re::tooling {

// Called by the menu thread's Update hook (savegame_start.cpp) before each
// Menus::CDrawThread::Update: with --lan-host / --lan-join, clicks through
// the menus into a DirectPlay TCP/IP LAN game (main menu -> LAN -> the
// connection dialog -> New Game + OK (host) / Search + Join (join)).
void DriveLanGame(game::menus::CDrawThread* thread);

// Called by the same hook: with --stay-active, clears the menus' draw
// thread's "wait while inactive" byte (+0x29), so that a background
// instance's menus keep running, and logs activation changes.
void KeepMenusStepping(game::menus::CDrawThread* thread);

// One player of the waiting room as CGameLaunchDialog::CanStartGame
// (0x4912d0) checks it.
struct LanPlayerState {
    std::uint32_t value58;  // Dirk::CPlayer::Value58: 0 = synchronized
    std::uint8_t ready;     // Dirk::CPlayer::Flag54 (1 for every player but the local one)
    std::uint32_t filled;   // Dirk::CPlayer +0x5c: 0 = an open slot
};

enum class StartBlocker { None, TooFewPlayers, NotSynchronized, NotReady, SlotOpen };

// What keeps the host from starting: fewer than two players, else the first
// failing check of the first failing player in CanStartGame's order.
StartBlocker FirstStartBlocker(const LanPlayerState* players, std::size_t count);
const char* StartBlockerText(StartBlocker blocker);

}  // namespace s3re::tooling
