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

using Member0 = std::uint32_t (*)(void*);
using Member1 = std::uint32_t (*)(void*, std::uint32_t a);

// The fields read from the message.
void CopyFields(DirkPlayer* setup, framework::CLMGeneric* message) {
    setup->flag54 = static_cast<std::uint8_t>(CLMPlayerdata_IsFlagSet(message));
    setup->value58 = message->DwordAt4();
    setup->party70 = message->DwordAt12();
    setup->request74 = CLMPlayerdata_Value4(message);
    setup->race6c = message->DwordAt8();
    setup->version = CLMPlayerdata_Value5(message);
    setup->clan = CLMPlayerdata_ClanPack(message);
    setup->textBC = CLMPlayerdata_Text(message);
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
    setup->value10 = other->value10;
    setup->type = other->type;
    setup->byte60 = other->byte60;
    if (setup->race_byte == 0) {
        setup->race = other->race;
    }
    setup->ping_count = 0;
    setup->ping_next = 0;
    setup->flag54 = other->flag54;
    setup->wtext28 = other->wtext28;
    setup->race6c = other->race6c;
    setup->value58 = other->value58;
    setup->party70 = other->party70;
    setup->version = other->version;
    setup->clan = other->clan;
    other->SetType(kTypeHuman);
    setup->SendSetup();
    if (setup->net_player == nullptr) {
        return;
    }
    const auto* const name = setup->net_player->GetName();
    setup->text18 = *name;
    setup->ReadNetPlayerData();
}

S3RE_METHOD(0x0049ff00, DirkPlayer::TakePlayer);

}  // namespace s3re::game
