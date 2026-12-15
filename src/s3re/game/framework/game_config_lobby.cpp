// Members of the game's configuration object (g_config 0x7a7af0, struct
// GameConfig in game/globals.h; Dirk\ConsoleInit.cpp, wip/console-r13) that
// store the serial number and the lobby login. All thiscall; each
// "assign" is std::string::assign(x, 0, npos) inlined (as 0x401d60 does
// it: shares x's buffer when it can, else copies).
//
// GameConfig::SetSerial (0x00411bc0): (const std::string& serial) ret 4:
//   serial (+4) = serial, serial_unencoded (+0) = 1, then WriteSettings
//   0x40f4a0 (which stores it encoded). Callers: the main menu's serial
//   check (CMainMenu::CheckSerialNumber) and two lobby functions. Was
//   App_sub_411bc0.
// GameConfig::SetLobbyLogin (0x00412380): (bool flag, const std::string& a,
//   const std::string& b, bool c) ret 0x10: +0x98 = flag, +0x9c = a, +0xac
//   = b, +0xbc = c; with the flag, first_logon (+0x6c) = 0. Callers: lobby
//   and menu code (the logon and game-launch dialogs, Menus::CDrawThread::
//   OnGameEnded). Was App_sub_412380.
// GameConfig::GetLobbyLogin (0x004125c0): (std::string* a, std::string* b,
//   bool* c) ret 0xc -> AL = +0x98: *a = +0x9c, *b = +0xac, *c = +0xbc. The
//   rest of EAX is the caller's in the original (ours: zero-extended).
//   Caller: CConsoleThread::vf04. Was App_sub_4125c0.

#include "game/globals.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/framework/game_config_registry.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uintptr_t kWriteSettings = 0x0040f4a0;  // GameConfig::WriteSettings (ours)

void AssignWhole(msvc6::String* target, const msvc6::String* source) {
    msvc6::String_AssignSubstr(target, nullptr, source, 0, msvc6::detail::Npos());
}

}  // namespace

// Purpose: Takes a newly entered serial number and stores the settings
// (with the serial, encoded) in the registry.
std::uint32_t __fastcall GameConfig_SetSerial(GameConfig* self, void*, const msvc6::String* serial) {
    AssignWhole(&self->serial, serial);
    self->serial_unencoded = 1;
    return S3RE_CALL(kWriteSettings, config_registry::GameConfig_WriteSettings)(self, nullptr);
}

// Purpose: Remembers the online lobby's login (probably the account name and
// password and two flags) for the next time.
void __fastcall GameConfig_SetLobbyLogin(GameConfig* self, void*, std::uint32_t flag, const msvc6::String* a,
                                         const msvc6::String* b, std::uint32_t c) {
    self->byte98 = static_cast<std::uint8_t>(flag);
    AssignWhole(&self->string9c, a);
    AssignWhole(&self->stringAC, b);
    self->byteBC = static_cast<std::uint8_t>(c);
    if (static_cast<std::uint8_t>(flag) != 0) {
        self->first_logon = 0;
    }
}

// Purpose: Gives the online lobby's stored login to the startup code.
std::uint32_t __fastcall GameConfig_GetLobbyLogin(const GameConfig* self, void*, msvc6::String* a,
                                                  msvc6::String* b, std::uint8_t* c) {
    AssignWhole(a, &self->string9c);
    AssignWhole(b, &self->stringAC);
    *c = self->byteBC;
    return self->byte98;
}

using SetSerialFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx, const msvc6::String* serial);
using SetLoginFn = void(__fastcall*)(GameConfig* self, void* edx, std::uint32_t flag, const msvc6::String* a,
                                     const msvc6::String* b, std::uint32_t c);
using GetLoginFn = std::uint32_t(__fastcall*)(const GameConfig* self, void* edx, msvc6::String* a,
                                              msvc6::String* b, std::uint8_t* c);
S3RE_HOOK(0x00411bc0, GameConfig_SetSerial, SetSerialFn, Original_GameConfig_SetSerial, GameConfig_SetSerial);
S3RE_HOOK(0x00412380, GameConfig_SetLobbyLogin, SetLoginFn, Original_GameConfig_SetLobbyLogin,
          GameConfig_SetLobbyLogin);
S3RE_HOOK(0x004125c0, GameConfig_GetLobbyLogin, GetLoginFn, Original_GameConfig_GetLobbyLogin,
          GameConfig_GetLobbyLogin);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a configuration of random bytes whose strings (+4, +0x9c, +0xac)
// and two outside strings get random texts, some of them sharing one buffer
// (so assign's sharing and its self-assignment path run); WriteSettings is a
// recording stub. The source string is sometimes the target itself.
// Compared: EAX (AL for GetLobbyLogin), the configuration's bytes outside
// the strings, and per string its text, length, reserve, allocator byte,
// count byte and which buffer it shares.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kConfigBytes = sizeof(GameConfig);
std::uint32_t g_writeSettingsCalls = 0;

struct LoginStrings {
    msvc6::String outside[2];
};

std::string RandomText(test::Rng& rng) {
    std::string text(rng.Chance(1, 5) ? 0 : rng.Below(40), 'a');
    for (char& c : text) {
        c = static_cast<char>('a' + rng.Below(26));
    }
    return text;
}

// The strings a case uses: the configuration's three and the two outside.
msvc6::String* Slot(GameConfig* config, LoginStrings* outside, std::uint32_t k) {
    switch (k) {
    case 0:
        return &config->serial;
    case 1:
        return &config->string9c;
    case 2:
        return &config->stringAC;
    case 3:
        return &outside->outside[0];
    default:
        return &outside->outside[1];
    }
}

constexpr std::uint32_t kSlots = 5;

// One side's start, built from the same seed for both sides.
void BuildStart(std::uint64_t seed, GameConfig* config, LoginStrings* outside) {
    test::Rng rng(seed);
    rng.Fill(config, kConfigBytes);
    std::memset(outside, 0, sizeof(*outside));
    for (std::uint32_t k = 0; k < kSlots; ++k) {
        msvc6::String* s = Slot(config, outside, k);
        const auto allocator = static_cast<std::uint8_t>(rng.Next32());
        if (k > 0 && rng.Chance(1, 4)) {
            // Share the buffer of an earlier string (its count byte goes up).
            const msvc6::String* earlier = Slot(config, outside, rng.Below(k));
            s->allocator = allocator;
            msvc6::detail::Clear(s);
            msvc6::String_AssignSubstr(s, nullptr, earlier, 0, msvc6::detail::Npos());
            continue;
        }
        s->allocator = allocator;
        msvc6::detail::Clear(s);
        const std::string text = RandomText(rng);
        if (!text.empty()) {
            msvc6::String_AssignChars(s, nullptr, text.data(), static_cast<std::uint32_t>(text.size()));
        }
    }
}

struct StringState {
    std::string text;
    std::uint32_t len, res;
    std::uint8_t allocator, count;
    int shares;  // the lowest slot with the same buffer
    bool operator==(const StringState& o) const {
        return text == o.text && len == o.len && res == o.res && allocator == o.allocator && count == o.count &&
               shares == o.shares;
    }
};

struct LoginRun {
    std::uint32_t eax = 0;
    std::uint32_t writes = 0;
    std::vector<std::uint8_t> bytes;  // the configuration with its strings zeroed
    std::vector<StringState> strings;
    bool operator==(const LoginRun& o) const {
        return eax == o.eax && writes == o.writes && bytes == o.bytes && strings == o.strings;
    }
};

LoginRun Collect(GameConfig* config, LoginStrings* outside, std::uint32_t eax) {
    LoginRun run;
    run.eax = eax;
    run.writes = g_writeSettingsCalls;
    for (std::uint32_t k = 0; k < kSlots; ++k) {
        const msvc6::String* s = Slot(config, outside, k);
        StringState state{};
        if (s->ptr != nullptr) {
            state.text.assign(s->ptr, s->len);
            state.count = static_cast<std::uint8_t>(s->ptr[-1]);
        }
        state.len = s->len;
        state.res = s->res;
        state.allocator = s->allocator;
        state.shares = static_cast<int>(k);
        for (std::uint32_t j = 0; j < k; ++j) {
            if (s->ptr != nullptr && Slot(config, outside, j)->ptr == s->ptr) {
                state.shares = static_cast<int>(j);
                break;
            }
        }
        run.strings.push_back(state);
    }
    // Free every buffer once (shared ones have their count above 0).
    for (std::uint32_t k = 0; k < kSlots; ++k) {
        msvc6::String_Destroy(Slot(config, outside, k), nullptr);
    }
    run.bytes.assign(reinterpret_cast<const std::uint8_t*>(config),
                     reinterpret_cast<const std::uint8_t*>(config) + kConfigBytes);
    for (std::uint32_t k = 0; k < 3; ++k) {
        const auto offset = static_cast<std::size_t>(reinterpret_cast<const std::uint8_t*>(Slot(config, outside, k)) -
                                                     reinterpret_cast<const std::uint8_t*>(config));
        std::memset(run.bytes.data() + offset, 0, sizeof(msvc6::String));
    }
    return run;
}

struct LoginMembers {
    SetSerialFn setSerial;
    SetLoginFn setLogin;
    GetLoginFn getLogin;
};

// One case of member `which` (0 SetSerial, 1 SetLobbyLogin, 2 GetLobbyLogin).
LoginRun RunCase(const LoginMembers& m, int which, std::uint64_t seed, std::uint64_t argumentSeed) {
    alignas(8) static std::uint8_t bytes[kConfigBytes];
    auto* config = reinterpret_cast<GameConfig*>(bytes);
    LoginStrings outside;
    BuildStart(seed, config, &outside);
    test::Rng args(argumentSeed);
    g_writeSettingsCalls = 0;
    std::uint32_t eax = 0;
    if (which == 0) {
        eax = m.setSerial(config, nullptr, Slot(config, &outside, args.Below(kSlots)));
    } else if (which == 1) {
        const std::uint32_t flag = args.Chance(1, 2) ? 0 : args.Next32();
        const msvc6::String* a = Slot(config, &outside, args.Below(kSlots));
        const msvc6::String* b = Slot(config, &outside, args.Below(kSlots));
        m.setLogin(config, nullptr, flag, a, b, args.Next32());
    } else {
        std::uint8_t c = 0x5a;
        msvc6::String* a = Slot(config, &outside, args.Chance(1, 4) ? args.Below(3) : 3 + args.Below(2));
        msvc6::String* b = Slot(config, &outside, args.Chance(1, 4) ? args.Below(3) : 3 + args.Below(2));
        eax = m.getLogin(config, nullptr, a, b, &c) & 0xff;
        eax |= static_cast<std::uint32_t>(c) << 8;
    }
    return Collect(config, &outside, eax);
}

int CompareLogin(test::Context& ctx, const LoginMembers& ours, int cases) {
    const LoginMembers original{Original_GameConfig_SetSerial, Original_GameConfig_SetLobbyLogin,
                                Original_GameConfig_GetLobbyLogin};
    test::CalleeStubs stubs;
    stubs.Install<0, kWriteSettings>([](CGameData*, std::uint32_t, const std::uint32_t*) -> std::uint32_t {
        ++g_writeSettingsCalls;
        return 0x5e771265u;
    });
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        const int which = static_cast<int>(ctx.rng().Below(3));
        const std::uint64_t seed = ctx.rng().Next64();
        const std::uint64_t argumentSeed = ctx.rng().Next64();
        const LoginRun expected = RunCase(original, which, seed, argumentSeed);
        const LoginRun actual = RunCase(ours, which, seed, argumentSeed);
        if (!S3RE_EXPECT(expected == actual)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (member %d)", i, which);
            ++failures;
        }
    }
    return failures;
}

// Wrong: the flag doesn't clear first_logon.
void __fastcall WrongSetLobbyLogin(GameConfig* self, void* edx, std::uint32_t flag, const msvc6::String* a,
                                   const msvc6::String* b, std::uint32_t c) {
    const std::uint8_t firstLogon = self->first_logon;
    GameConfig_SetLobbyLogin(self, edx, flag, a, b, c);
    self->first_logon = firstLogon;
}

}  // namespace

S3RE_TEST(GameConfigLobby_MatchOriginal) {
    CompareLogin(ctx, {&GameConfig_SetSerial, &GameConfig_SetLobbyLogin, &GameConfig_GetLobbyLogin}, 3000);
}

S3RE_TEST(GameConfigLobby_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareLogin(probe, {&GameConfig_SetSerial, &WrongSetLobbyLogin, &GameConfig_GetLobbyLogin}, 1000) >
                0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
