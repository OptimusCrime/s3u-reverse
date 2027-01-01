#include "game/ui/ui_static_text.h"
#include "game/net/menu_shared_layout.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "registration.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"

#include <cstddef>
#include <utility>
#include <cstdint>
#include <cstring>
#include <string>
#include <memory>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::uint32_t kResultOk = 2;
constexpr std::uint32_t kChunkMapInfo = 1;
constexpr std::uint32_t kChunkPlayers = 2;
constexpr std::uint32_t kChunkTeamSetup = 3;
constexpr std::uint32_t kRaceAmazons = 3;
constexpr std::uint32_t kCommandCancel = 1;

// The team setup dictionary's pair: the index and the name.

bool IsSavedMultiFolder(const CGameSetupDialog* self) { return self->map_folder == g_mapDirSavedMulti; }

void ReadPlayers(CGameSetupDialog* self) {
    self->max_players =
        static_cast<const fileformats::MapInfoChunk*>(self->map_file->GetChunk(kChunkMapInfo, 0u))->slot_count;
    self->map_file->ReleaseChunk(kChunkMapInfo, 0u);
    self->map_needs_s3 = 0;
    const auto* const players =
        static_cast<const fileformats::MapSlotsChunk*>(self->map_file->GetChunk(kChunkPlayers, 0u));
    if (players == nullptr) {
        return;
    }
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(self->max_players); ++i) {
        if (players->slots[i].race == kRaceAmazons) {
            self->map_needs_s3 = 1;
        }
    }
    self->map_file->ReleaseChunk(kChunkPlayers, 0u);
}

// The map's own team setups: their names.
void ReadTeamSetups(CGameSetupDialog* self) {
    self->team_setups.Clear();
    for (std::uint32_t index = 0;; ++index) {
        const auto* const chunk =
            static_cast<const fileformats::MapTeamSetupChunk*>(self->map_file->GetChunk(kChunkTeamSetup, index));
        if (chunk == nullptr) {
            break;
        }
        self->team_setups.ValueOf(static_cast<std::int32_t>(index)) = chunk->name;
        self->map_file->ReleaseChunk(kChunkTeamSetup, index);
    }
}

void ApplyChosenMap(CGameSetupDialog* self) {
    ReadPlayers(self);
    ReadTeamSetups(self);
    const std::uint8_t selected = self->teams_locked != 0 ? 1 : 0;
    self->computers_locked = selected;
    self->humans_locked = selected;
    self->team_setup = !self->team_setups.empty() ? 0 : 1;
    self->team_variant = 0;
    const bool eligible = self->single_player != 0 || self->shared->online == 0;
    if (eligible && self->team_setup == 1) {
        self->team_variant = 1;
    }
    self->ApplyTeamSetup();
}

std::unique_ptr<CMapSelectDialog> NewMapSelectDialog(CGameSetupDialog* self) {
    const std::uint32_t singlePlayer = self->single_player == 0 ? 1u : 0u;
    return std::make_unique<CMapSelectDialog>(self->graphics, self->draw_thread, singlePlayer);
}

}  // namespace

S3RE_METHOD(0x004878b0, CGameSetupDialog::OnChooseMap);

// Opens the map selection dialog from the game setup screen and, when the player picks a map, takes over its players
// and team setups.
std::uint32_t CGameSetupDialog::OnChooseMap(const ui::CScreenElement* sender) {
    ReadControls();
    const std::unique_ptr<CMapSelectDialog> dialog = NewMapSelectDialog(this);
    dialog->SetCurrentMap(&map_folder, &map_name, std::move(map_file));
    const std::uint32_t result = draw_thread->RunModalDialog(dialog.get());
    map_file = dialog->GetSelectedMap(&map_folder, &map_name, &teams_locked);
    if (result == kResultOk) {
        if (IsSavedMultiFolder(this)) {
            OnOk(Element());
        } else {
            ApplyChosenMap(this);
        }
    } else if (sender == Element()) {
        Element()->PostCommand(kCommandCancel, 0u);
    }
    CStaticText_SetText(&map_folder_text, map_name);
    return UpdateControls();
}

}  // namespace s3re::game
