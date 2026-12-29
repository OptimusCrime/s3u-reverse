// GameSettings::NextRequestStamp (0x00435e90; was GameSetup_sub_435e90)
// (Dirk\GameParams.cpp, wip/neta-r17): () under the settings' lock
// (Win32::CLock on the settings): the largest request stamp (+0x74,
// signed, through the folded getter 0x412300) of the player setups
// 0..length-1 (the length re-read per round), starting from 0; each setup
// through the inlined operator[] (game_settings_vector_access.h; the
// growth paths are unreachable here: the index is always in range), the
// setup looked up again before the stamp is taken over. EAX = that + 1.
// Caller: Dirk::CPlayer::RequestParty 0x49f5a0 (stamps a party request,
// so the host can handle the requests in order).

#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/game_settings_vector_access.h"
#include "game/ui/game_settings_vectors.h"
#include "hooks.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kSetupCopyConstruct = S3RE_CODE(0x0049eaf0, DirkPlayer_CopyConstruct);  // DirkPlayer(const&) (verified)
S3RE_CODE_CONSTANT std::uintptr_t kSetupDestruct = S3RE_CODE(0x0049ec80, DirkPlayer_Destruct);       // ~DirkPlayer (verified)

std::int32_t StampAt(GameSettings* self, std::uint32_t index) {
    const DirkPlayer* setup = InlinedVectorAt(self->player_setups.get(), static_cast<std::int32_t>(index),
                                              S3RE_CALL(kSetupCopyConstruct, DirkPlayer_CopyConstruct),
                                              S3RE_CALL(kSetupDestruct, DirkPlayer_Destruct));
    return static_cast<std::int32_t>(setup->request74);
}

}  // namespace

std::uint32_t __fastcall GameSettings_NextRequestStamp(GameSettings* self, void* edx);
using StampFn = decltype(&GameSettings_NextRequestStamp);
S3RE_HOOK(0x00435e90, GameSettings_NextRequestStamp, StampFn, Original_GameSettings_NextRequestStamp,
          GameSettings_NextRequestStamp);

// Purpose: A new stamp for a player's party (team) request in the game
// setup: one more than the newest stamp any player holds.
std::uint32_t __fastcall GameSettings_NextRequestStamp(GameSettings* self, void*) {
    GameLock lock(&self->lock);
    std::int32_t newest = 0;
    for (std::uint32_t i = 0; i < self->player_setups->length; ++i) {
        if (newest <= StampAt(self, i)) {
            newest = StampAt(self, i);
        }
    }
    return static_cast<std::uint32_t>(newest + 1);
}

}  // namespace s3re::game
