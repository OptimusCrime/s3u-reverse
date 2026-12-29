// Menus::priv::CGameSetupDialog::UpdateGameTypeOptions (0x004887d0;
// Dirk\netdialogs.cpp, wip/r19-part5). thiscall, no arguments; EAX is not
// used by the callers (ours leaves 0).
//
// Remembers the three game type flags (+0x31c4, +0x31c5, +0x31e2), probes
// setup kind 2 / index 4 (+0x31b8 = 2, +0x31bc = 4, ApplyTeamSetup
// 0x48a150) and decides from the result which of three options are
// possible (A, B, C, all true at first):
//   +0x31e2 set: A = B = false; +0x31c4 set: C = false;
//   team count +0x31c8 != 2: all false; otherwise, with P the players per
//   team vector (+0x31e8) and Q the computers per team vector (+0x3204),
//   all false when P[0] != P[1] (operator[] 0x428ee0; P[0]'s address taken
//   before P[1]'s index check), Q[0] != 0 or Q[1] != 0; A false when
//   P[0] > 1 or P[1] > 1; B false when P[1] < 2 (signed).
// Then, for the remembered flags: +0x31c4 was set: without +0x31c5, A sets
// +0x31c4; with it, B sets +0x31c4 and +0x31c5. +0x31e2 was set and C:
// sets +0x31e2. (So the flags are set again only where still possible;
// clearing them is ApplyTeamSetup's.)
// The index checks from Q[1] on are inlined copies of the vectors'
// operator[] (watcom::CheckedIndex): Q[1] and P[0] grow an empty vector
// with resize 0x437fe0, the two P[1] with 0x429a00.

#include "game/call.h"
#include "game/ui/menu_dialogs_layout.h"
#include "hooks.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/game_setup_apply_teams.cpp

namespace {

constexpr std::uint32_t kProbeKind = 2;
constexpr std::uint32_t kProbeIndex = 4;
constexpr std::int32_t kTwoTeams = 2;

// The entry address after the real operator[] check (0x428ee0).
const std::int32_t* EntryChecked(watcom::PtrVector& vector, std::int32_t index) {
    const std::uint32_t i = vector.Index(index);
    return static_cast<const std::int32_t*>(vector.data) + i;
}

// The entry after an inlined check that grows with `resize`.
std::int32_t EntryInlined(watcom::PtrVector& vector, std::int32_t index, watcom::PtrVectorResizeFn resize) {
    const std::uint32_t i = watcom::CheckedIndex(static_cast<watcom::VectorBase *>(&vector), index,
                                                 [&] { return resize(&vector, nullptr, 1); });
    return static_cast<const std::int32_t*>(vector.data)[i];
}

}  // namespace

void __fastcall CGameSetupDialog_UpdateGameTypeOptions(CGameSetupDialog* self, void* edx);
using UpdateGameTypeOptionsFn = decltype(&CGameSetupDialog_UpdateGameTypeOptions);

S3RE_HOOK(0x004887d0, CGameSetupDialog_UpdateGameTypeOptions, decltype(&CGameSetupDialog_UpdateGameTypeOptions),
          Original_CGameSetupDialog_UpdateGameTypeOptions, CGameSetupDialog_UpdateGameTypeOptions);

// Purpose: Checks which game types the chosen map's team setup allows and
// sets the game type flags again where they are still possible.
void __fastcall CGameSetupDialog_UpdateGameTypeOptions(CGameSetupDialog* self, void*) {
    const bool hadTeams = self->by_clan != 0;
    const bool hadLadder = self->ladder != 0;
    const bool hadCoop = self->goods_objective != 0;
    bool optionA = true;
    bool optionB = true;
    bool optionC = true;
    self->team_setup = kProbeKind;
    self->team_variant = kProbeIndex;
    self->ApplyTeamSetup();
    if (self->goods_objective != 0) {
        optionA = false;
        optionB = false;
    }
    if (self->ladder != 0) {
        optionC = false;
    }
    if (self->team_count != kTwoTeams) {
        optionA = false;
        optionB = false;
        optionC = false;
    } else {
        watcom::PtrVector& players = *self->humans_per_team.Plain();
        watcom::PtrVector& computers = *self->computers_per_team.Plain();
        const std::int32_t* first = EntryChecked(players, 0);
        const std::int32_t* second = EntryChecked(players, 1);
        if (*first != *second) {
            optionA = optionB = optionC = false;
        }
        if (*EntryChecked(computers, 0) != 0) {
            optionA = optionB = optionC = false;
        }
        if (EntryInlined(computers, 1, &watcom::PtrVector_ResizeClampLength) != 0) {
            optionA = optionB = optionC = false;
        }
        if (EntryInlined(players, 0, &watcom::PtrVector_ResizeClampLength) > 1) {
            optionA = false;
        }
        if (EntryInlined(players, 1, &watcom::PtrVector_Resize) > 1) {
            optionA = false;
        }
        if (EntryInlined(players, 1, &watcom::PtrVector_Resize) < 2) {
            optionB = false;
        }
    }
    // 0x488a5a
    if (hadLadder) {
        if (!hadTeams) {
            if (optionA) {
                self->ladder = 1;
            }
        } else if (optionB) {
            self->ladder = 1;
            self->by_clan = 1;
        }
    }
    if (hadCoop && optionC) {
        self->goods_objective = 1;
    }
}

}  // namespace s3re::game
