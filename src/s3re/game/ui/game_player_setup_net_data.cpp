// GamePlayerSetup::ReadNetPlayerData (0x0049fbc0; was Net_sub_49fbc0)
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
// Callers: GamePlayerSetup::AttachNetPlayer 0x49f190,
// GameSettings::UpdatePlayerFromNet 0x435820 and one more.

#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <windows.h>
#include <intrin.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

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
using Member2 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);

std::uint32_t Ptr(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
std::uint32_t Call0(std::uintptr_t fn, void* self) { return reinterpret_cast<Member0>(fn)(self, nullptr); }
std::uint32_t Call1(std::uintptr_t fn, void* self, std::uint32_t a) {
    return reinterpret_cast<Member1>(fn)(self, nullptr, a);
}

int Unwind(std::uintptr_t fn, void* object) {
    Call0(fn, object);
    return EXCEPTION_CONTINUE_SEARCH;
}

// The inlined std::string::operator= (assign(x, 0, npos)); a throw
// destroys the local string first.
void AssignText(String* to, String* local) {
    __try {
        msvc6::String_AssignSubstr(to, nullptr, local, 0, msvc6::detail::Npos());
    } __except (Unwind(kStringDestroy, local)) {
    }
}

// The fields read from the message (EH state 0: a throw destroys it).
void CopyFields(GamePlayerSetup* setup, void* message) {
    __try {
        setup->flag54 = static_cast<std::uint8_t>(Call0(kPlayerdataIsFlagSet, message));
        setup->value58 = Call0(kReadMessageDword4, message);
        setup->party70 = Call0(kReadMessageDword12, message);
        setup->request74 = Call0(kPlayerdataValue4, message);
        setup->race6c = Call0(kReadMessageDword8, message);
        setup->version = Call0(kPlayerdataValue5, message);
        setup->clan = Call0(kPlayerdataClanPack, message);
        String local{};
        const auto* text = reinterpret_cast<String*>(static_cast<std::uintptr_t>(Call1(kPlayerdataText, message,
                                                                                         Ptr(&local))));
        AssignText(&setup->textBC, const_cast<String*>(text));
        // The local destroyed, inlined: _Split, erase(0, npos), _Tidy(true).
        Call0(kStringSplit, &local);
        msvc6::String_Erase(&local, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&local, nullptr, 1);
    } __except (Unwind(kGenericDestroy, message)) {
    }
}

std::uint32_t ReadInto(GamePlayerSetup* setup) {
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
    reinterpret_cast<Member2>(kPlayerdataConstruct)(message, nullptr, Ptr(data), size);
    CopyFields(setup, message);
    return Call0(kGenericDestroy, message);
}

}  // namespace

// Purpose: copies a network player's data (sent by the lobby: flags,
// party, race, clan, name text) into the player setup.
std::uint32_t __fastcall GamePlayerSetup_ReadNetPlayerData(void* self, void*) {
    // (no __try in this frame: the head read is the caller's, as the
    // original's EAX)
    const std::uint32_t head = __readfsdword(0);
    auto* const setup = static_cast<GamePlayerSetup*>(self);
    if (setup->net_player == 0) {
        return head;
    }
    return ReadInto(setup);
}

using ReadNetPlayerDataFn = std::uint32_t(__fastcall*)(void* self, void* edx);
S3RE_HOOK(0x0049fbc0, GamePlayerSetup_ReadNetPlayerData, ReadNetPlayerDataFn,
          Original_GamePlayerSetup_ReadNetPlayerData, GamePlayerSetup_ReadNetPlayerData);

// ---------------------------------------------------------------------------
// Test (scene kit): a GamePlayerSetup at scene 0 (random bytes, its string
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
    if (n >= 0x24 && s.rng.Chance(2, 3)) {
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
        test::scene::PutRandomString(rng, kSetup + offsetof(GamePlayerSetup, textBC), 0x400);
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        if (rng.Chance(1, 4)) {
            options.failAllocation = static_cast<int>(rng.Below(3));
        }
        // EAX without a player: the exception-registration head of the
        // caller (Run's frame: the same for both runs).
        const auto run = [&](ReadNetPlayerDataFn f) {
            return test::scene::Run(initial.data(), options, [&] { return f(test::scene::ScenePtr(kSetup), nullptr); });
        };
        const test::scene::Result a = run(Original_GamePlayerSetup_ReadNetPlayerData);
        const test::scene::Result b = run(fn);
        if (!test::scene::Same(ctx, a, b, 0xffffffffu, "ReadNetPlayerData", n)) {
            ++failures;
        }
    }
    state.thisResult = nullptr;
    return failures;
}

// Wrong: the clan not copied.
std::uint32_t __fastcall WrongRead(void* self, void* edx) {
    auto* const setup = static_cast<GamePlayerSetup*>(self);
    const std::uint32_t clan = setup->clan;
    const std::uint32_t eax = GamePlayerSetup_ReadNetPlayerData(self, edx);
    setup->clan = clan;
    return eax;
}

}  // namespace

S3RE_TEST(GamePlayerSetupReadNetData_MatchOriginal) {
    Compare(ctx, &GamePlayerSetup_ReadNetPlayerData, 3000);
}

S3RE_TEST(GamePlayerSetupReadNetData_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongRead, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
