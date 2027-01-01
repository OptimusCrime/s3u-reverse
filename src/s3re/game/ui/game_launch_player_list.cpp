#include "game/strings.h"
#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/framework/critical_section.h"
#include "registration.h"
#include "game/ui/menu_dialogs_layout.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::uint32_t kNone = 0xffffffffu;
constexpr std::uint32_t kAnyRace = 0xffffffffu;
constexpr std::int32_t kMinLineHeight = 16;
constexpr std::uint32_t kSeparatorHeight = 4;

enum Column : std::uint32_t {
    kName = 0,
    kRaceColumn = 2,
    kColourColumn = 3,
    kPing = 4,
    kChat = 5,
    kReady = 6,
    kKick = 7,
    kSlot = 8
};
enum Kind : std::uint32_t { kFree = 0, kHuman = 1, kComputer = 2, kClosed = 4 };

constexpr std::uint32_t kTextPlayer = 0x900c1;    // raw-ok: text ids
constexpr std::uint32_t kTextComputer = 0x90053;  // raw-ok: a text id
constexpr std::uint32_t kTextFree = 0x90054;      // raw-ok: a text id
constexpr std::uint32_t kTextClosed = 0x90055;    // raw-ok: a text id
constexpr std::uint32_t kRaceTexts[] = {0x9002d, 0x9002e, 0x9002f, 0x90155};
constexpr std::uint32_t kTextRaceOther = 0x90030;  // raw-ok: a text id

constexpr std::uint32_t kColourImages = 0x2000d;
constexpr std::uint32_t kPingFrame = 0x2000e;
constexpr std::uint32_t kStateFrame = 0x2000f;
constexpr std::uint32_t kReadyImage = 0x20011;
constexpr std::uint32_t kNotReadyImage = 0x20012;
constexpr std::uint32_t kHumanImage = 0x20017;
constexpr std::uint32_t kOtherImage = 0x20013;
constexpr std::uint32_t kClosedImage = 0x20018;
constexpr std::uint32_t kOpenImage = 0x20019;

GameSettings& Settings() { return g_gameSettings.get(); }

void SetText(CGameLaunchDialog* self, std::uint32_t row, std::uint32_t column, const char* text) {
    const std::string cell = text != nullptr ? std::string(text) : std::string();
    self->player_list.SetCellText(row, column, cell);
}

const char* GameText(CGameLaunchDialog* self, std::uint32_t id) { return self->graphics->TextAddress(id, kAnyRace); }

// The original asks for the kind again before each comparison (0x48fd26,
// 0x49006d, 0x49019d, 0x4902f5).
void SetNameCell(CGameLaunchDialog* self, DirkPlayer& player, std::uint32_t row) {
    if (player.Type() == kHuman) {
        if (self->in_lobby != 0) {
            SetText(self, row, kName, GameText(self, kTextPlayer));
            return;
        }
        const std::string& name = player.Name();
        if (name.empty()) {
            SetText(self, row, kName, texts::kDPlaySync.c_str());
        } else {
            self->player_list.SetCellText(row, kName, name);
        }
    } else if (player.Type() == kComputer) {
        SetText(self, row, kName, GameText(self, kTextComputer));
    } else if (player.Type() == kFree) {
        SetText(self, row, kName, GameText(self, kTextFree));
    } else if (player.Type() == kClosed) {
        SetText(self, row, kName, GameText(self, kTextClosed));
    } else {
        SetText(self, row, kName, texts::kInvalidPlayerType.c_str());
    }
}

void SetRaceCell(CGameLaunchDialog* self, DirkPlayer& player, std::uint32_t row) {
    std::uint32_t id = kTextRaceOther;
    for (std::uint32_t race = 0; race < 4; ++race) {
        if (player.Race() == race) {
            id = kRaceTexts[race];
            break;
        }
    }
    SetText(self, row, kRaceColumn, GameText(self, id));
}

void SetFunctors(CGameLaunchDialog* self, std::uint32_t row, std::uint32_t column) {
    self->player_list.GetCellImageButton(row, column)->press_functor = &self->hover_on_functor;
    self->player_list.GetCellImageButton(row, column)->state_functor = &self->hover_off_functor;
}

void SetOtherCells(CGameLaunchDialog* self, DirkPlayer& player, std::uint32_t row) {
    auto* list = &self->player_list;
    std::uint32_t colour = kNone;
    if (self->show_colour != 0) {
        colour = player.RequestedParty();
    }
    if (colour == kNone) {
        colour = player.Party();
    }
    if (colour != kNone) {
        list->GetCellImageButton(row, kColourColumn)->SetImages(kColourImages, colour * 2, colour * 2 + 1, kNone);
    }
    SetFunctors(self, row, kColourColumn);

    std::uint32_t frame;
    std::uint32_t value;
    if (player.Value58() == 0) {
        value = player.PingBars();
        frame = kPingFrame;
    } else {
        value = (player.Value58() & 1) != 0 ? 2u : 1u;
        frame = kStateFrame;
    }
    list->GetCellStaticFrame(row, static_cast<std::uint32_t>(kPing))->SetFrame(frame, value);

    std::u16string line = player.ChatLine();
    const std::string narrow = WideToNarrowString(line);
    list->SetCellText(row, static_cast<std::uint32_t>(kChat), narrow);
    const auto chat = static_cast<std::uint32_t>(kChat);
    list->GetCellEdit(row, chat)->Element()->MakeTransparent();
    list->GetCellEdit(row, chat)->clear_on_delete = 1;
    const std::uint32_t local = Settings().LocalPlayerId();
    if (player.PlayerId() == local) {
        list->GetCellEdit(row, chat)->cursor_keys = 0;
        list->GetCellEdit(row, chat)->SetEnabled(true);
        if (self->hover == 0) {
            list->GetCell(row, chat)->SetFocus(nullptr);
        }
    } else {
        list->GetCellEdit(row, chat)->SetEnabled(false);
    }

    if (self->in_lobby != 0) {
        return;
    }
    list->SetCellImage(row, static_cast<std::uint32_t>(kReady),
                       (player.Flag54() & 0xff) != 0 ? kReadyImage : kNotReadyImage);
    SetFunctors(self, row, kReady);
    if ((Settings().IsHost() & 0xff) == 0) {
        return;
    }
    list->SetCellImage(row, static_cast<std::uint32_t>(kKick), player.Type() == kHuman ? kHumanImage : kOtherImage);
    SetFunctors(self, row, kKick);
    if (Settings().IsSavegame() != 0) {
        return;
    }
    list->SetCellImage(row, static_cast<std::uint32_t>(kSlot), player.Type() == kClosed ? kClosedImage : kOpenImage);
    SetFunctors(self, row, kSlot);
}

void RebuildRows(CGameLaunchDialog* self) {
    auto* list = &self->player_list;
    const std::int32_t wanted = static_cast<std::int32_t>(Settings().TeamCount() + Settings().PlayerCount() - 1);
    if (static_cast<std::int32_t>(list->GetLineCount()) == wanted) {
        return;
    }
    list->RemoveAllLines();
    std::uint32_t team = 0;
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(Settings().PlayerCount()); ++i) {
        const DirkPlayer& player = *Settings().PlayerSetup(i);
        if (player.Party() != kNone && player.Party() != team) {
            list->AddLine(kSeparatorHeight, 1u);
            ++team;
        }
        std::int32_t height = self->Element()->GetLineHeight(1);
        if (height < kMinLineHeight) {
            height = kMinLineHeight;
        } else {
            height = self->Element()->GetLineHeight(1);
        }
        list->AddLine(height, 0u);
    }
}

void Fill(CGameLaunchDialog* self) {
    RebuildRows(self);
    std::uint32_t row = 0;
    std::uint32_t team = 0;
    for (std::int32_t slot = 0; slot < static_cast<std::int32_t>(Settings().PlayerCount()); ++slot) {
        DirkPlayer player(*Settings().PlayerSetup(slot));
        if (player.Party() != kNone && player.Party() != team) {
            ++team;
            ++row;
        }
        SetNameCell(self, player, row);
        SetRaceCell(self, player, row);
        SetOtherCells(self, player, row);
        ++row;
    }
    self->show_colour = self->show_colour == 0 ? 1 : 0;
}

}  // namespace

S3RE_METHOD(0x0048fb30, CGameLaunchDialog::UpdatePlayerList);

// Refreshes the game launch screen's player list: one row per player slot (grouped by team) with name or slot state,
// race, colour, connection quality, chat line and the host's buttons.
void CGameLaunchDialog::UpdatePlayerList() {
    const GameLock locked(shared->GetLock());
    if ((Settings().FirstSetupHasParty() & 0xff) != 0) {
        Fill(this);
    }
}

}  // namespace s3re::game
