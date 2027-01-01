#include "game/net/net_help_types.h"
#include "game/net/lobby_message_classes.h"
#include "game/framework/framework_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstdint>
#include <vector>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

// The fields read from the message.
void CopyFields(DirkPlayer* setup, framework::CLMGeneric* message) {
    setup->ready = static_cast<std::uint8_t>(CLMPlayerdata_IsFlagSet(message));
    setup->sync_flags = message->DwordAt4();
    setup->requested_party = message->DwordAt12();
    setup->request_stamp = CLMPlayerdata_Value4(message);
    setup->requested_race = message->DwordAt8();
    setup->version = CLMPlayerdata_Value5(message);
    setup->clan = CLMPlayerdata_ClanPack(message);
    setup->clan_text = CLMPlayerdata_Text(message);
}

void ReadInto(DirkPlayer* setup) {
    const std::vector<std::uint8_t> data = setup->net_player->GetPlayerData();
    if (data.empty()) {
        return;
    }
    lobby::CLMPlayerdata message(data.data(), static_cast<std::uint32_t>(data.size()));
    CopyFields(setup, &message);
}

}  // namespace

// Copies a network player's data (sent by the lobby: flags, party, race, clan, name text) into the player setup.
void DirkPlayer::ReadNetPlayerData() {
    auto* const setup = this;
    if (setup->net_player == nullptr) {
        return;
    }
    ReadInto(setup);
}

S3RE_METHOD(0x0049fbc0, DirkPlayer::ReadNetPlayerData);

namespace {

constexpr std::uint32_t kTypeHuman = 0;

}  // namespace

// Moves a player (probably a waiting one) from another setup into this slot: ids, type, race, party, name and the
// network player's data.
void DirkPlayer::TakePlayer(DirkPlayer* other) {
    auto* const setup = this;
    setup->net_player = other->net_player;
    setup->id04 = other->id04;
    setup->is_local = other->is_local;
    setup->player_id = other->player_id;
    setup->type = other->type;
    setup->slot_locked = other->slot_locked;
    if (setup->race_locked == 0) {
        setup->race = other->race;
    }
    setup->ping_count = 0;
    setup->ping_next = 0;
    setup->ready = other->ready;
    setup->chat_line = other->chat_line;
    setup->requested_race = other->requested_race;
    setup->sync_flags = other->sync_flags;
    setup->requested_party = other->requested_party;
    setup->version = other->version;
    setup->clan = other->clan;
    other->SetType(kTypeHuman);
    setup->SendSetup();
    if (setup->net_player == nullptr) {
        return;
    }
    const auto* const name = setup->net_player->GetName();
    setup->name = *name;
    setup->ReadNetPlayerData();
}

S3RE_METHOD(0x0049ff00, DirkPlayer::TakePlayer);

}  // namespace s3re::game
