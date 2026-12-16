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
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall CLMPlayerdata_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t flag, std::uint32_t v1,
                                                 std::uint32_t v2, std::uint32_t v3, std::uint32_t v4,
                                                 std::uint32_t v5, std::uint32_t clanPack,
                                                 std::uint32_t text);  // game/net/net_help_types.cpp
void* __fastcall DirectX_CGameLocalPlayer_Construct(s3re::game::framework::CPlayer* self,
                                                    void*);  // game/framework/directx_netsession_game.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);         // game/framework/folded_getters.cpp
::s3re::game::framework::CMemoryBlock* __fastcall Lobby_CLMGeneric_GetData(
    framework::CLMGeneric* self, void*);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall DirectX_CLocalPlayer_CreateWithDefaultFlags(
    void* self, void*, const s3re::game::framework::DirectPlayName* name, const void* data,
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

constexpr std::uint32_t kLocalPlayerBytes = 0x48;
constexpr std::uint32_t kLineLocalPlayer = 2418;
constexpr std::uint32_t kDpNameBytes = 0x10;
constexpr std::uint32_t kNoParty = 0xffffffffu;

#pragma pack(push, 1)
struct DpName {  // DPNAME
    std::uint32_t size;
    std::uint32_t flags;
    std::uint32_t short_name;
    std::uint32_t long_name;
};
struct PlayerdataLocal {  // Dirk::priv::CLMPlayerdata (a Lobby::CLMGeneric)
    std::uint8_t bytes[0x14];
};
#pragma pack(pop)
static_assert(sizeof(DpName) == kDpNameBytes);

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
// c_str(): the buffer, or the static empty string.
const char* TextOf(const msvc6::String* s) {
    return s->ptr != nullptr ? s->ptr : reinterpret_cast<const char*>(g_stringNullBuffer.address());
}
void CopyText(char* to, const char* from) {
    std::memcpy(to, from, std::strlen(from) + 1);
}

}  // namespace

using CreateLocalPlayerFn = std::uint32_t(__fastcall*)(net::NetSession* self, void* edx, const void* name,
                                                       std::uint32_t clan, std::uint32_t text);
std::uint32_t __fastcall CNetSession_CreateLocalPlayer(net::NetSession* self, void* edx, const s3re::msvc6::String* name,
                                                       std::uint32_t clan, std::uint32_t text);

S3RE_HOOK(0x00470250, CNetSession_CreateLocalPlayer, decltype(&CNetSession_CreateLocalPlayer), Original_CNetSession_CreateLocalPlayer,
          CNetSession_CreateLocalPlayer);

// Purpose: creates the local player in the DirectPlay session under the
// player's name (or the lobby's names), with the player data the others
// receive; the host also sets up its own player slot.
std::uint32_t __fastcall CNetSession_CreateLocalPlayer(net::NetSession* self, void*, const s3re::msvc6::String* name,
                                                       std::uint32_t clan, std::uint32_t text) {
    PlayerdataLocal playerdata;
    const std::uintptr_t data = reinterpret_cast<std::uintptr_t>(&playerdata);
    S3RE_CALL(kPlayerdataConstruct, CLMPlayerdata_Construct)(reinterpret_cast<s3re::game::framework::CLMGeneric*>(data), nullptr, 0, 0, kNoParty, kNoParty, 0, 0, clan,
                                                             text);
    DpName dpname{};
    dpname.size = kDpNameBytes;
    const char* longText = nullptr;
    if (self->game.lobbyConnected != 0) {
        CopyText(self->short_text, TextOf(&self->short_name));
        longText = TextOf(&self->long_name);
    } else {
        const auto* const given = name;
        CopyText(self->short_text, TextOf(given));
        longText = TextOf(given);
    }
    CopyText(self->long_text, longText);
    dpname.short_name = Address(self->short_text);
    dpname.long_name = Address(self->long_text);
    GameDebugLog(texts::kNetNames, self->short_text, self->long_text);
    std::uint32_t player = Address(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kLocalPlayerBytes));
    if (player != 0) {
        player = Address(S3RE_CALL(kLocalPlayerConstruct, DirectX_CGameLocalPlayer_Construct)(
            reinterpret_cast<s3re::game::framework::CPlayer*>(static_cast<std::uintptr_t>(player)), nullptr));
    }
    self->local_player = reinterpret_cast<framework::CLocalPlayer*>(static_cast<std::uintptr_t>(player));
    if (player == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpPlayer, texts::kNetCppFile,
                                                             kLineLocalPlayer);
    }
    self->local_player->SetDirectPlay(
        reinterpret_cast<s3re::game::framework::CDirectPlay*>(reinterpret_cast<std::uint32_t>(self)));
    const std::uint32_t size = (reinterpret_cast<framework::CLMGeneric*>(data))->GetSize();
    const std::uint32_t bytes = S3RE_CALL(kGetMember4, Folded_GetMember4)(
        reinterpret_cast<void*>(S3RE_CALL(kGenericGetData, Lobby_CLMGeneric_GetData)(reinterpret_cast<framework::CLMGeneric*>(data), nullptr)),
        nullptr);
    S3RE_CALL(kCreatePlayer, DirectX_CLocalPlayer_CreateWithDefaultFlags)(
        reinterpret_cast<void*>(self->local_player), nullptr,
        reinterpret_cast<const s3re::game::framework::DirectPlayName*>(&dpname), reinterpret_cast<const void*>(bytes),
        size);
    const std::uintptr_t settings = g_gameSettings.address();
    if ((g_gameSettings->IsHost() & 0xff) != 0) {
        g_gameSettings->SetupLocalPlayer(
            static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->local_player)), clan);
    }
    const std::uint32_t result = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->local_player));
    reinterpret_cast<framework::CLMGeneric*>(data)->Destroy();
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kName = 0x3000;      // the name string
constexpr std::size_t kTexts = 0x3100;     // the three strings' texts (0x40 bytes each)
constexpr std::size_t kNewBlock = 0x3400;  // operator new's block
constexpr std::size_t kChoices = 0x3500;

// Random printable text of up to 0x3f characters, terminated.
void PutText(test::Rng& r, std::uint8_t* b, std::size_t at) {
    const std::int32_t length = r.Range(0, 0x3f);
    for (std::int32_t i = 0; i < length; ++i) {
        b[at + i] = static_cast<std::uint8_t>(r.Range(0x20, 0x7e));
    }
    b[at + length] = 0;
}

void Setup(test::Rng& r, std::uint8_t* b) {
    b[kThis + 0x4d] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(r.Range(1, 255));
    const std::size_t strings[] = {kName, kThis + 0x108, kThis + 0x118};
    for (int i = 0; i < 3; ++i) {
        if (r.Chance(1, 5)) {
            kit::Put(b, strings[i] + 4, 0);
        } else {
            kit::Link(b, strings[i] + 4, kTexts + 0x40 * i);
            PutText(r, b, kTexts + 0x40 * i);
        }
    }
}

// operator new: the block or (rarely) none; IsHost: AL from the choices;
// CreateWithDefaultFlags: the DPNAME's names hashed into the buffer.
std::uint32_t Effects(const kit::Call& call, const std::uint32_t* raw) {
    const std::uint8_t* const choices = reinterpret_cast<const std::uint8_t*>(kit::Current().base + kChoices);
    const std::uint32_t h = call.callee * 2654435761u ^ call.args[0] ^ call.self * 40503u;
    switch (call.callee) {
    case kOperatorNew:
        return choices[0] % 8 == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kNewBlock);
    case kLocalPlayerConstruct:
        return call.self == 0 ? 0 : kit::Current().base + kNewBlock;
    case kIsHost:
        return choices[1] & 1 ? (h & 0xffffff00u) : (h | 1);
    case kCreatePlayer: {
        const auto* const dpname = reinterpret_cast<const DpName*>(static_cast<std::uintptr_t>(raw[0]));
        std::uint32_t hash = 0x811c9dc5u;
        for (const std::uint32_t text : {dpname->short_name, dpname->long_name}) {
            hash = (hash ^ kit::Normalize(text)) * 16777619u;
        }
        hash = (hash ^ dpname->size ^ (dpname->flags << 8)) * 16777619u;
        *reinterpret_cast<std::uint32_t*>(kit::Current().base + kChoices + 0x10) = hash;
        return h;
    }
    default:
        return h;
    }
}

int Compare(test::Context& ctx, CreateLocalPlayerFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.ThisOut<kPlayerdataConstruct, 8>()
        .This<kGenericDestruct, 0>()
        .This<kGenericGetSize, 0>()
        .This<kGenericGetData, 0>()
        .This<kGetMember4, 0>()
        .Cdecl<kOperatorNew, 1>()
        .This<kLocalPlayerConstruct, 0>()
        .Fast<kThrowOutOfMemory, 1>()
        .This<kSetDirectPlay, 1>()
        .ThisOut<kCreatePlayer, 3>()
        .This<kIsHost, 0>()
        .This<kSetupLocalPlayer, 2>()
        .Cdecl<0x00428720, 3>();
    const auto call = [](CreateLocalPlayerFn fn, std::uintptr_t base, test::Rng& r) {
        const std::uint32_t clan = r.Next32();
        const std::uint32_t text = r.Next32();
        return fn(test::AnyPointer(base + kThis), nullptr, reinterpret_cast<const void*>(base + kName), clan, text);
    };
    kit::Compare(
        ctx, "CreateLocalPlayer", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) { return call(test::AnyFunction(Original_CNetSession_CreateLocalPlayer), base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, 0xffffffffu, &Effects);
    return ctx.failures() - before;
}

// Wrong: ignores the lobby flag.
std::uint32_t __fastcall WrongCreateLocalPlayer(net::NetSession* self, void* edx, const s3re::msvc6::String* name, std::uint32_t clan,
                                                std::uint32_t text) {
    auto* const session = self;
    const std::uint8_t flag = session->game.lobbyConnected;
    session->game.lobbyConnected = 0;
    const std::uint32_t eax = CNetSession_CreateLocalPlayer(self, edx, name, clan, text);
    session->game.lobbyConnected = flag;
    return eax;
}

}  // namespace

S3RE_TEST(NetSessionLocalPlayer_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, test::AnyFunction(&CNetSession_CreateLocalPlayer), 2000), 0);
}

S3RE_TEST(NetSessionLocalPlayer_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, test::AnyFunction(&WrongCreateLocalPlayer), 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
