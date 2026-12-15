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

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/tables.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>
#include <intrin.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_Split(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CPlayer_GetName(framework::CPlayer* self, void*);
// net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);
// net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_ReadMessageDword12(void* self, void*);
std::uint32_t __fastcall Lobby_ReadMessageDword4(void* self, void*);
std::uint32_t __fastcall Lobby_ReadMessageDword8(void* self, void*);
// net/net_help_types.cpp
std::uint32_t __fastcall CLMPlayerdata_ClanPack(std::uintptr_t self, void*);
std::uint32_t __fastcall CLMPlayerdata_ConstructFromData(std::uintptr_t self, void*, std::uint32_t data,
                                                         std::uint32_t size);
std::uint32_t __fastcall CLMPlayerdata_IsFlagSet(std::uintptr_t self, void*);
std::uint32_t __fastcall CLMPlayerdata_Text(std::uintptr_t self, void*, std::uint32_t resultAddress);
std::uint32_t __fastcall CLMPlayerdata_Value4(std::uintptr_t self, void*);
std::uint32_t __fastcall CLMPlayerdata_Value5(std::uintptr_t self, void*);
// net/net_player_setup_chat.cpp
std::uint32_t __fastcall DirkPlayer_SendSetup(DirkPlayer* self, void*);
// ui/game_player_setup_net_data.cpp
std::uint32_t __fastcall DirkPlayer_ReadNetPlayerData(DirkPlayer* self, void*);
// ui/game_settings_local_player.cpp
void __fastcall DirkPlayer_SetType(DirkPlayer* self, void*, std::uint32_t type);

namespace {

using msvc6::String;

constexpr std::uintptr_t kPlayerdataConstruct = 0x0049cb70;  // CLMPlayerdata(data, size)
constexpr std::uintptr_t kPlayerdataIsFlagSet = 0x0049cba0;
constexpr std::uintptr_t kReadMessageDword4 = 0x005eb160;
constexpr std::uintptr_t kReadMessageDword12 = 0x005eb1a0;
constexpr std::uintptr_t kPlayerdataValue4 = 0x0049cbc0;
constexpr std::uintptr_t kReadMessageDword8 = 0x005eb180;
constexpr std::uintptr_t kPlayerdataValue5 = 0x0049cbe0;
constexpr std::uintptr_t kPlayerdataClanPack = 0x0049cc00;
constexpr std::uintptr_t kPlayerdataText = 0x0049cc20;       // (string* result)
constexpr std::uintptr_t kGenericDestroy = 0x00602190;       // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kStringDestroy = 0x00401b60;
constexpr std::uintptr_t kStringSplit = 0x004020a0;
constexpr std::uint32_t kSlotGetPlayerData = 0x08;           // the network player's slot 2
constexpr std::uint32_t kDataBytes = 0x400;
constexpr std::size_t kMessageBytes = 0x18;                  // the CLMPlayerdata local

using Member0 = std::uint32_t(__fastcall*)(void* self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Member3 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);

std::uint32_t Ptr(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
template <typename F>
std::uint32_t Call0(F fn, void* self) {
    return reinterpret_cast<Member0>(fn)(self, nullptr);
}
template <typename F>
std::uint32_t Call1(F fn, void* self, std::uint32_t a) {
    return reinterpret_cast<Member1>(fn)(self, nullptr, a);
}

// The inlined std::string::operator= (assign(x, 0, npos)); a throw
// destroys the local string first.
void AssignText(String* to, String* local) {
    __try {
        msvc6::String_AssignSubstr(to, nullptr, local, 0, msvc6::detail::Npos());
    } __finally {
        // The original's unwind action: runs while the exception unwinds,
        // after the inner frames (e.g. a failed check's strings).
        if (AbnormalTermination()) {
            Call0(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), local);
        }
    }
}

// The fields read from the message (EH state 0: a throw destroys it).
void CopyFields(DirkPlayer* setup, void* message) {
    __try {
        setup->flag54 =
            static_cast<std::uint8_t>(Call0(S3RE_CALL(kPlayerdataIsFlagSet, CLMPlayerdata_IsFlagSet), message));
        setup->value58 = Call0(S3RE_CALL(kReadMessageDword4, Lobby_ReadMessageDword4), message);
        setup->party70 = Call0(S3RE_CALL(kReadMessageDword12, Lobby_ReadMessageDword12), message);
        setup->request74 = Call0(S3RE_CALL(kPlayerdataValue4, CLMPlayerdata_Value4), message);
        setup->race6c = Call0(S3RE_CALL(kReadMessageDword8, Lobby_ReadMessageDword8), message);
        setup->version = Call0(S3RE_CALL(kPlayerdataValue5, CLMPlayerdata_Value5), message);
        setup->clan = Call0(S3RE_CALL(kPlayerdataClanPack, CLMPlayerdata_ClanPack), message);
        String local{};
        const auto* text = reinterpret_cast<String*>(
            static_cast<std::uintptr_t>(Call1(S3RE_CALL(kPlayerdataText, CLMPlayerdata_Text), message, Ptr(&local))));
        AssignText(&setup->textBC, const_cast<String*>(text));
        // The local destroyed, inlined: _Split, erase(0, npos), _Tidy(true).
        Call0(S3RE_CALL(kStringSplit, msvc6::String_Split), &local);
        msvc6::String_Erase(&local, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&local, nullptr, 1);
    } __finally {
        if (AbnormalTermination()) {
            Call0(S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy), message);
        }
    }
}

std::uint32_t ReadInto(DirkPlayer* setup) {
    std::uint32_t size = kDataBytes;
    std::uint8_t data[kDataBytes];
    void* const player = reinterpret_cast<void*>(static_cast<std::uintptr_t>(setup->net_player));
    const auto vtable = *static_cast<const std::uintptr_t*>(player);
    reinterpret_cast<Member3>(*reinterpret_cast<const std::uintptr_t*>(vtable + kSlotGetPlayerData))(
        player, nullptr, Ptr(data), Ptr(&size), 0);
    if (size == 0) {
        return 0;
    }
    alignas(4) std::uint8_t message[kMessageBytes];
    S3RE_CALL(kPlayerdataConstruct, CLMPlayerdata_ConstructFromData)(reinterpret_cast<std::uintptr_t>(message), nullptr,
                                                                     Ptr(data), size);
    CopyFields(setup, message);
    return Call0(S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy), message);
}

}  // namespace

// Purpose: copies a network player's data (sent by the lobby: flags,
// party, race, clan, name text) into the player setup.
std::uint32_t __fastcall DirkPlayer_ReadNetPlayerData(DirkPlayer* self, void*) {
    // (no __try in this frame: the head read is the caller's, as the
    // original's EAX)
    const std::uint32_t head = __readfsdword(0);
    auto* const setup = reinterpret_cast<DirkPlayer*>(self);
    if (setup->net_player == 0) {
        return head;
    }
    return ReadInto(setup);
}

using ReadNetPlayerDataFn = std::uint32_t(__fastcall*)(DirkPlayer* self, void* edx);
S3RE_HOOK(0x0049fbc0, DirkPlayer_ReadNetPlayerData, decltype(&DirkPlayer_ReadNetPlayerData),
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
std::uint32_t __fastcall DirkPlayer_TakePlayer(DirkPlayer* self, void*, DirkPlayer* other) {
    auto* const setup = reinterpret_cast<DirkPlayer*>(self);
    setup->net_player = other->net_player;
    setup->id04 = other->id04;
    setup->attach_flag = other->attach_flag;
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
    Call1(S3RE_CALL(kSetupSetType, DirkPlayer_SetType), other, kTypeHuman);
    const std::uint32_t eax = Call0(S3RE_CALL(kSetupSendSetup, DirkPlayer_SendSetup), setup);
    if (setup->net_player == 0) {
        return eax;
    }
    const auto* const name = reinterpret_cast<const String*>(
        static_cast<std::uintptr_t>(Call0(S3RE_CALL(kPlayerGetName, DirectX_CPlayer_GetName),
                                          reinterpret_cast<void*>(static_cast<std::uintptr_t>(setup->net_player)))));
    msvc6::String_AssignSubstr(&setup->text18, nullptr, name, 0, msvc6::detail::Npos());
    return Call0(S3RE_CALL(kSetupReadNetPlayerData, DirkPlayer_ReadNetPlayerData), setup);
}

using TakePlayerFn = std::uint32_t(__fastcall*)(DirkPlayer* self, void* edx, DirkPlayer* other);
S3RE_HOOK(0x0049ff00, DirkPlayer_TakePlayer, decltype(&DirkPlayer_TakePlayer), Original_DirkPlayer_TakePlayer,
          DirkPlayer_TakePlayer);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Test (scene kit): a DirkPlayer at scene 0 (random bytes, its string
// +0xbc empty or a scene buffer), the network player at 0x200 (the fake
// thiscall vtable: slot 2 fills the buffer with random bytes, sometimes a
// plausible text at 0x1c, and sets a random size, sometimes 0), or none.
// Compared: EAX, the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kSetup = 0x000;
constexpr std::size_t kPlayer = 0x200;

std::uint32_t PlayerDataEffect(int slot, std::uint32_t, std::uint32_t* args) {
    test::scene::State& s = test::scene::Current();
    if (slot != static_cast<int>(kSlotGetPlayerData)) {
        return 0;
    }
    auto* const buffer = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(args[0]));
    auto* const size = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[1]));
    const std::uint32_t n = s.rng.Chance(1, 6) ? 0 : s.rng.Below(0x60);
    for (std::uint32_t i = 0; i < n; ++i) {
        buffer[i] = static_cast<std::uint8_t>(s.rng.Next32());
    }
    if (n >= 0x24 && s.rng.Chance(2, 3)) {  // noqa-style: offsets
        // A string at 0x1c: a length dword and that many characters.
        const std::uint32_t length = s.rng.Below(n - 0x20 + 1);
        std::memcpy(buffer + 0x1c, &length, 4);
        for (std::uint32_t i = 0; i < length && 0x20 + i < n; ++i) {
            buffer[0x20 + i] = static_cast<std::uint8_t>('a' + s.rng.Below(26));
        }
    }
    *size = n;
    return s.rng.Next32();
}

int Compare(test::Context& ctx, ReadNetPlayerDataFn fn, int cases) {
    test::scene::State& state = test::scene::Current();
    state.thisResult = PlayerDataEffect;
    test::scene::ThisSlot(kSlotGetPlayerData, 3);
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int n = 0; n < cases && failures < 3; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        test::scene::Put32(kSetup, rng.Chance(1, 8) ? 0 : test::scene::SceneAt(kPlayer));
        test::scene::Put32(kPlayer, test::scene::ThisVtableAddress());
        test::scene::PutRandomString(rng, kSetup + offsetof(DirkPlayer, textBC), 0x400);
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        if (rng.Chance(1, 4)) {
            options.failAllocation = static_cast<int>(rng.Below(3));
        }
        // EAX without a player: the exception-registration head of the
        // caller (Run's frame: the same for both runs).
        const auto run = [&](ReadNetPlayerDataFn f) {
            return test::scene::Run(initial.data(), options, [&] { return f(test::AnyPointer(test::scene::ScenePtr(kSetup)), nullptr); });
        };
        const test::scene::Result a = run(Original_DirkPlayer_ReadNetPlayerData);
        const test::scene::Result b = run(fn);
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "ReadNetPlayerData", n)) {
            ++failures;
        }
    }
    state.thisResult = nullptr;
    return failures;
}

// Wrong: the clan not copied.
std::uint32_t __fastcall WrongRead(DirkPlayer* self, void* edx) {
    auto* const setup = static_cast<DirkPlayer*>(self);
    const std::uint32_t clan = setup->clan;
    const std::uint32_t eax = DirkPlayer_ReadNetPlayerData(self, edx);
    setup->clan = clan;
    return eax;
}

}  // namespace

// ---------------------------------------------------------------------------
// TakePlayer's test (scene kit): the setup at 0x000 and `other` at 0x100
// (random bytes; their strings +0x18 and +0x28 random, the wide one empty
// or a buffer with its count byte), the network player 0x300 or none; the
// callees stubbed (SetType, SendSetup, GetName returning a random string
// at 0x380, ReadNetPlayerData). Compared: EAX, the scene, the heap and the
// stub calls.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kOther = 0x100;
constexpr std::size_t kNetPlayer = 0x300;
constexpr std::size_t kName = 0x380;

void PutRandomWide(test::Rng& rng, std::size_t offset, std::size_t bufferOffset) {
    auto* const w = reinterpret_cast<msvc6::WString*>(test::scene::ScenePtr(offset));
    if (rng.Chance(1, 4)) {
        w->ptr = nullptr;
        w->len = 0;
        w->res = 0;
        return;
    }
    const std::uint32_t length = rng.Below(20);
    std::uint8_t* const buffer = test::scene::ScenePtr(bufferOffset);
    buffer[0] = static_cast<std::uint8_t>(rng.Chance(3, 4) ? 0 : rng.Chance(1, 2) ? 0xFF : 1 + rng.Below(4));
    auto* const chars = reinterpret_cast<std::uint16_t*>(buffer + 1);
    for (std::uint32_t i = 0; i < length; ++i) {
        chars[i] = static_cast<std::uint16_t>('A' + rng.Below(26));
    }
    chars[length] = 0;
    w->ptr = chars;
    w->len = length;
    w->res = length + rng.Below(4);
}

std::uint32_t StubReturns(game::CGameData*, std::uint32_t, const std::uint32_t*) {
    return test::scene::Current().rng.Next32();
}
std::uint32_t StubName(game::CGameData*, std::uint32_t, const std::uint32_t*) {
    return test::scene::SceneAt(kName);
}

int CompareTake(test::Context& ctx, TakePlayerFn fn, int cases) {
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int n = 0; n < cases && failures < 3; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        for (const std::size_t at : {kSetup, kOther}) {
            test::scene::PutRandomString(rng, at + offsetof(DirkPlayer, text18), 0x400 + at);
            PutRandomWide(rng, at + offsetof(DirkPlayer, wtext28), 0x480 + at);
        }
        test::scene::PutRandomString(rng, kName, 0x600);
        if (rng.Chance(1, 8)) {
            // the name is the setup's own string
            std::memcpy(test::scene::ScenePtr(kName), test::scene::ScenePtr(kSetup + 0x18), sizeof(String));
        }
        test::scene::Put32(kOther, rng.Chance(1, 4) ? 0 : test::scene::SceneAt(kNetPlayer));
        test::scene::ScenePtr(kSetup)[offsetof(DirkPlayer, race_byte)] =
            static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : rng.Next32());
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        if (rng.Chance(1, 4)) {
            options.failAllocation = static_cast<int>(rng.Below(3));
        }
        const auto run = [&](TakePlayerFn f) {
            test::CalleeStubs stubs;
            stubs.Install<1, kSetupSetType>(StubReturns);
            stubs.Install<0, kSetupSendSetup>(StubReturns);
            stubs.Install<0, kPlayerGetName>(StubName);
            stubs.Install<0, kSetupReadNetPlayerData>(StubReturns);
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    return f(test::AnyPointer(test::scene::ScenePtr(kSetup)), nullptr,
                             reinterpret_cast<DirkPlayer*>(test::scene::ScenePtr(kOther)));
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_DirkPlayer_TakePlayer);
        const test::scene::Result b = run(fn);
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "TakePlayer", n)) {
            ++failures;
        }
    }
    return failures;
}

// Wrong: the race always copied.
std::uint32_t __fastcall WrongTake(DirkPlayer* self, void* edx, DirkPlayer* other) {
    const std::uint32_t eax = DirkPlayer_TakePlayer(self, edx, other);
    static_cast<DirkPlayer*>(self)->race = other->race;
    return eax;
}

}  // namespace

S3RE_TEST(DirkPlayerTakePlayer_MatchOriginal) {
    CompareTake(ctx, &DirkPlayer_TakePlayer, 3000);
}

S3RE_TEST(DirkPlayerTakePlayer_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareTake(probe, &WrongTake, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(DirkPlayerReadNetData_MatchOriginal) {
    Compare(ctx, &DirkPlayer_ReadNetPlayerData, 3000);
}

S3RE_TEST(DirkPlayerReadNetData_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongRead, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
