// CNetSession::CreateLocalPlayer (0x00470250; was Net_sub_470250; Dirk\Net.cpp,
// netb-r17): thiscall (const std::string* name, clan, text) ret 0xc.
//
//   A local CLMPlayerdata(0, 0, -1, -1, 0, 0, clan, text) 0x49ca80 (the
//   player data sent with the player); a DPNAME on the stack (size 0x10,
//   flags 0). The short name (+0x128, char[0x400]) = the string +0x118's
//   text when the session came from a lobby launch (byte +0x4d set; the
//   long name then from the string +0x108), else name's text (and the long
//   name from it too); the long name (+0x528) = that text (strcpy, the
//   empty string 0x6553a0 for a null buffer). DebugLog "NET: Names %s %s".
//   +0xf8 = new (0x48) CGameLocalPlayer 0x5bd270; none: ThrowOutOfMemory(
//   "lpPlayer", Net.cpp, 2418). SetDirectPlay(this) 0x5c0ee0 on it;
//   CLocalPlayer::CreateWithDefaultFlags(&dpname, data->+4 (0x618250 of
//   GetData 0x602580), GetSize 0x6021b0) 0x5c12b0. When GameSettings::
//   IsHost 0x4318a0 (AL): GameSettings::SetupLocalPlayer(player, clan)
//   0x433e50. ~CLMGeneric 0x602190 on the local. EAX: the player (+0xf8).

#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
framework::CLMGeneric* __fastcall CLMPlayerdata_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t flag, std::uint32_t v1,
                                                 std::uint32_t v2, std::uint32_t v3, std::uint32_t v4,
                                                 std::uint32_t v5, std::uint32_t clanPack,
                                                 const msvc6::String* text);  // game/net/net_help_types.cpp
framework::CPlayer* __fastcall DirectX_CGameLocalPlayer_Construct(s3re::game::framework::CPlayer* self,
                                                    void*);  // game/framework/directx_netsession_game.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
void __fastcall DirectX_CLocalPlayer_CreateWithDefaultFlags(
    framework::CLocalPlayer* self, void*, const s3re::game::framework::DirectPlayName* name, const void* data,
    std::uint32_t size);  // game/framework/directx_play_players.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kPlayerdataConstruct = 0x0049ca80;  // Dirk::priv::CLMPlayerdata::CLMPlayerdata (ours)
constexpr std::uintptr_t kGenericDestruct = 0x00602190;      // Lobby::CLMGeneric::~CLMGeneric (ours)
constexpr std::uintptr_t kGenericGetSize = 0x006021b0;       // Lobby::CLMGeneric::GetSize (ours)
constexpr std::uintptr_t kGenericGetData = 0x00602580;       // Lobby::CLMGeneric::GetData (ours)
constexpr std::uintptr_t kGetMember4 = 0x00618250;           // Folded_GetMember4 (ours)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uintptr_t kLocalPlayerConstruct = 0x005bd270;  // DirectX::CGameLocalPlayer::CGameLocalPlayer (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;      // Win32::ThrowOutOfMemory (ours)
constexpr std::uintptr_t kSetDirectPlay = 0x005c0ee0;         // DirectX::CPlayer::SetDirectPlay (ours)
constexpr std::uintptr_t kCreatePlayer = 0x005c12b0;          // DirectX::CLocalPlayer::CreateWithDefaultFlags (ours)
constexpr std::uintptr_t kIsHost = 0x004318a0;                // GameSettings::IsHost (ours; AL)
constexpr std::uintptr_t kSetupLocalPlayer = 0x00433e50;      // GameSettings::SetupLocalPlayer (ours)

constexpr std::uint32_t kLocalPlayerBytes = sizeof(framework::CGameLocalPlayer);  // 0x48
constexpr std::uint32_t kLineLocalPlayer = 2418;
constexpr std::uint32_t kDpNameBytes = sizeof(framework::DirectPlayName);  // 0x10
constexpr std::uint32_t kNoParty = 0xffffffffu;

static_assert(sizeof(void*) != 4 || sizeof(framework::DirectPlayName) == kDpNameBytes);

// c_str(): the buffer, or the static empty string.
const char* TextOf(const msvc6::String* s) {
    return s->ptr != nullptr ? s->ptr : g_stringNullBuffer.get();
}
void CopyText(char* to, const char* from) {
    std::memcpy(to, from, std::strlen(from) + 1);
}

}  // namespace

using CreateLocalPlayerFn = std::uint32_t(__fastcall*)(net::NetSession* self, void* edx, const void* name,
                                                       std::uint32_t clan, std::uint32_t text);
framework::CLocalPlayer* __fastcall CNetSession_CreateLocalPlayer(net::NetSession* self, void* edx, const s3re::msvc6::String* name,
                                                       std::uint32_t clan, msvc6::String* text);

S3RE_HOOK(0x00470250, CNetSession_CreateLocalPlayer, decltype(&CNetSession_CreateLocalPlayer), Original_CNetSession_CreateLocalPlayer,
          CNetSession_CreateLocalPlayer);

// Purpose: creates the local player in the DirectPlay session under the
// player's name (or the lobby's names), with the player data the others
// receive; the host also sets up its own player slot.
framework::CLocalPlayer* __fastcall CNetSession_CreateLocalPlayer(net::NetSession* self, void*, const s3re::msvc6::String* name,
                                                       std::uint32_t clan, msvc6::String* text) {
    msvc6::ObjectBytes<framework::CLMGeneric> playerdata;  // a Dirk::priv::CLMPlayerdata
    S3RE_CALL(kPlayerdataConstruct, CLMPlayerdata_Construct)(playerdata.get(), nullptr, 0, 0, kNoParty, kNoParty, 0, 0, clan, text);
    framework::DirectPlayName dpname{};
    dpname.size = kDpNameBytes;
    const char* longText = nullptr;
    if (self->lobbyConnected != 0) {
        CopyText(self->short_text, TextOf(&self->short_name));
        longText = TextOf(&self->long_name);
    } else {
        const auto* const given = name;
        CopyText(self->short_text, TextOf(given));
        longText = TextOf(given);
    }
    CopyText(self->long_text, longText);
    dpname.shortName = self->short_text;
    dpname.longName = self->long_text;
    GameDebugLog(texts::kNetNames, self->short_text, self->long_text);
    framework::CLocalPlayer* player = static_cast<framework::CLocalPlayer*>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kLocalPlayerBytes));
    if (player != 0) {
        player = static_cast<framework::CLocalPlayer *>(S3RE_CALL(kLocalPlayerConstruct, DirectX_CGameLocalPlayer_Construct)(
            player, nullptr));
    }
    self->local_player = player;
    if (player == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpPlayer, texts::kNetCppFile,
                                                             kLineLocalPlayer);
    }
    self->local_player->SetDirectPlay(
        self);
    const std::uint32_t size = playerdata->GetSize();
    const std::uint8_t* const bytes = playerdata->GetData()->GetData();
    S3RE_CALL(kCreatePlayer, DirectX_CLocalPlayer_CreateWithDefaultFlags)(
        self->local_player, nullptr,
        &dpname, bytes,
        size);
    if ((g_gameSettings->IsHost() & 0xff) != 0) {
        g_gameSettings->SetupLocalPlayer(self->local_player, clan);
    }
    framework::CLocalPlayer* const result = self->local_player;
    playerdata->Destroy();
    return result;
}

}  // namespace s3re::game
