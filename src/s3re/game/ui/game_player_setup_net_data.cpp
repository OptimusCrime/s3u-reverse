// Dirk::CPlayer::ReadNetPlayerData (0x0049fbc0; was Net_sub_49fbc0)
// (Dirk\nethelp.cpp range, r18-part5): thiscall, no arguments. Reads the
// setup's network player's data and copies it into the setup:
//   without a network player (+0x00): nothing; EAX is the caller's
//     exception-registration head (the original's EAX after reading
//     fs:[0] for its own frame).
//   the player's slot 2 (buffer, &size, 0) (GetPlayerData: a 0x400-byte
//     local buffer, size 0x400 before); size 0 afterwards: nothing, EAX 0.
//   otherwise a Dirk::priv::CLMPlayerdata over the data (0x49cb70 (buffer,
//     size)) gives: +0x54 = IsFlagSet (0x49cba0, AL), +0x58 =
//     ReadMessageDword4 (0x5eb160), +0x70 = ReadMessageDword12 (0x5eb1a0),
//     +0x74 = Value4 (0x49cbc0), +0x6c = ReadMessageDword8 (0x5eb180),
//     +0x08 = Value5 (0x49cbe0), +0xb8 = ClanPack (0x49cc00), +0xbc = Text
//     (0x49cc20, a local string; std::string::assign(x, 0, npos) inlined,
//     then the local destroyed inline: _Split, erase, _Tidy); the message
//     destroyed (~CLMGeneric 0x602190). EAX: ~CLMGeneric's.
//   EH: a throw after the message is built destroys it (0x434680, a jump
//   to 0x602190); one from the assign also destroys the local string
//   (0x401b60) first.
// Callers: Dirk::CPlayer::AttachNetPlayer 0x49f190,
// GameSettings::UpdatePlayerFromNet 0x435820 and TakePlayer below.
//
// Dirk::CPlayer::TakePlayer (0x0049ff00; was Net_sub_49ff00) (other*)
// ret 4 (r18-part5): the setup takes over the player of `other` (a waiting
// player moved into a slot, game_team_slots.cpp): +0x00, +0x04, byte
// +0x0c, +0x10, +0x5c, byte +0x60 copied; +0x64 only when byte +0x68 is 0;
// +0x78 = +0xa4 = 0; byte +0x54; the 16-bit string +0x28 =
// other's (assign(x, 0, npos) inlined); +0x6c, +0x58, +0x70, +0x08, +0xb8
// copied; other's SetType(0) (0x49f360); SendSetup (0x49fdf0). With a
// network player: +0x18 = its name (GetName 0x5c0f20; assign inlined),
// then ReadNetPlayerData. EAX: ReadNetPlayerData's, without a network
// player SendSetup's.

#include "common/word_size.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/tables.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "msvc6/wstring.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/directx_play.cpp
// net/lobby_memory_block.cpp
// net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_ReadMessageDword12(s3re::game::framework::CLMGeneric* self, void*);
std::uint32_t __fastcall Lobby_ReadMessageDword4(s3re::game::framework::CLMGeneric* self, void*);
std::uint32_t __fastcall Lobby_ReadMessageDword8(s3re::game::framework::CLMGeneric* self, void*);
// net/net_help_types.cpp
std::uint32_t __fastcall CLMPlayerdata_ClanPack(s3re::game::framework::CLMGeneric* self, void*);
framework::CLMGeneric* __fastcall CLMPlayerdata_ConstructFromData(s3re::game::framework::CLMGeneric* self, void*, const void* data,
                                                         std::uint32_t size);
std::uint32_t __fastcall CLMPlayerdata_IsFlagSet(s3re::game::framework::CLMGeneric* self, void*);
msvc6::String* __fastcall CLMPlayerdata_Text(s3re::game::framework::CLMGeneric* self, void*, msvc6::String* result);
std::uint32_t __fastcall CLMPlayerdata_Value4(s3re::game::framework::CLMGeneric* self, void*);
std::uint32_t __fastcall CLMPlayerdata_Value5(s3re::game::framework::CLMGeneric* self, void*);
// net/net_player_setup_chat.cpp
// ui/game_player_setup_net_data.cpp
void __fastcall DirkPlayer_ReadNetPlayerData(DirkPlayer* self, void*);
// ui/game_settings_local_player.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kPlayerdataConstruct = 0x0049cb70;  // CLMPlayerdata(data, size)
constexpr std::uintptr_t kPlayerdataIsFlagSet = 0x0049cba0;
constexpr std::uintptr_t kPlayerdataValue4 = 0x0049cbc0;
constexpr std::uintptr_t kPlayerdataValue5 = 0x0049cbe0;
constexpr std::uintptr_t kPlayerdataClanPack = 0x0049cc00;
constexpr std::uintptr_t kPlayerdataText = 0x0049cc20;       // (string* result)
constexpr std::uint32_t kSlotGetPlayerData = 0x08;           // the network player's slot 2
constexpr std::uint32_t kDataBytes = 0x400;

using Member0 = std::uint32_t(__fastcall*)(void* self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

// The inlined std::string::operator= (assign(x, 0, npos)); a throw
// destroys the local string first.
void AssignText(String* to, String* local) {
    S3RE_TRY {
        msvc6::String_AssignSubstr(to, nullptr, local, 0, msvc6::detail::Npos());
    } S3RE_FINALLY {
        // The original's unwind action: runs while the exception unwinds,
        // after the inner frames (e.g. a failed check's strings).
        if (S3RE_UNWINDING) {
            local->Destroy();
        }
    } S3RE_END;
}

// The fields read from the message (EH state 0: a throw destroys it).
void CopyFields(DirkPlayer* setup, framework::CLMGeneric* message) {
    S3RE_TRY {
        setup->flag54 =
            static_cast<std::uint8_t>(S3RE_CALL(kPlayerdataIsFlagSet, CLMPlayerdata_IsFlagSet)(message, nullptr));
        setup->value58 = message->DwordAt4();
        setup->party70 = message->DwordAt12();
        setup->request74 = S3RE_CALL(kPlayerdataValue4, CLMPlayerdata_Value4)(message, nullptr);
        setup->race6c = message->DwordAt8();
        setup->version = S3RE_CALL(kPlayerdataValue5, CLMPlayerdata_Value5)(message, nullptr);
        setup->clan = S3RE_CALL(kPlayerdataClanPack, CLMPlayerdata_ClanPack)(message, nullptr);
        String local{};
        AssignText(&setup->textBC, S3RE_CALL(kPlayerdataText, CLMPlayerdata_Text)(message, nullptr, &local));
        // The local destroyed, inlined: _Split, erase(0, npos), _Tidy(true).
        local.Split();
        msvc6::String_Erase(&local, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&local, nullptr, 1);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            message->Destroy();
        }
    } S3RE_END;
}

void ReadInto(DirkPlayer* setup) {
    std::uint32_t size = kDataBytes;
    std::uint8_t data[kDataBytes];
    setup->net_player->GetPlayerData(data, &size, 0);
    if (size == 0) {
        return;
    }
    msvc6::ObjectBytes<framework::CLMGeneric> message;  // Dirk::priv::CLMPlayerdata (a Lobby::CLMGeneric)
    S3RE_CALL(kPlayerdataConstruct, CLMPlayerdata_ConstructFromData)(message.get(), nullptr, data, size);
    CopyFields(setup, message.get());
    message->Destroy();
}

}  // namespace

// Purpose: copies a network player's data (sent by the lobby: flags,
// party, race, clan, name text) into the player setup.
void __fastcall DirkPlayer_ReadNetPlayerData(DirkPlayer* self, void*) {
    auto* const setup = self;
    if (setup->net_player == nullptr) {
        return;
    }
    ReadInto(setup);
}

using ReadNetPlayerDataFn = std::uint32_t(__fastcall*)(DirkPlayer* self, void* edx);
S3RE_HOOK(0x0049fbc0, DirkPlayer_ReadNetPlayerData,decltype(&DirkPlayer_ReadNetPlayerData),
          Original_DirkPlayer_ReadNetPlayerData, DirkPlayer_ReadNetPlayerData);

namespace {

constexpr std::uintptr_t kSetupSetType = 0x0049f360;
constexpr std::uintptr_t kSetupSendSetup = 0x0049fdf0;
constexpr std::uintptr_t kSetupReadNetPlayerData = 0x0049fbc0;
constexpr std::uintptr_t kPlayerGetName = 0x005c0f20;  // DirectX::CPlayer::GetName: const string*
constexpr std::uint32_t kTypeHuman = 0;

}  // namespace

// Purpose: moves a player (probably a waiting one) from another setup into
// this slot: ids, type, race, party, name and the network player's data.
void __fastcall DirkPlayer_TakePlayer(DirkPlayer* self, void*, DirkPlayer* other) {
    auto* const setup = self;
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
    msvc6::WString_AssignSubstr(&setup->wtext28, nullptr, &other->wtext28, 0, static_cast<std::uint32_t>(g_wstringNpos));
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
    msvc6::String_AssignSubstr(&setup->text18, nullptr, name, 0, msvc6::detail::Npos());
    setup->ReadNetPlayerData();
}

using TakePlayerFn = std::uint32_t(__fastcall*)(DirkPlayer* self, void* edx, DirkPlayer* other);
S3RE_HOOK(0x0049ff00, DirkPlayer_TakePlayer,decltype(&DirkPlayer_TakePlayer), Original_DirkPlayer_TakePlayer,
          DirkPlayer_TakePlayer);

}  // namespace s3re::game
