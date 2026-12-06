// CLogicThread's lobby members (Volker\LogicInit.cpp; b2-part2). Member
// functions are __thiscall (written as __fastcall with the dummy EDX).
//
// CheckLobbyConnections (0x005411b0): no arguments; called by
// ExecuteCommands after 0xf2 / 0xfe / 0xff cleared a player's lobby flag
// (+0x235[p]). When no player's flag is 1 any more and the game is a ladder
// game (GameSettings::Option2A 0x435aa0 on g_gameSettings), it shows the
// graphics text 0x90147 ("All players lost the connection to the lobby!
// Game not valid for ladder."): sprintf (0x61f27e) with the text as the
// format into a 1 KB buffer, `string s = buffer` through two temporaries
// (_Tidy(false), assign(buffer, strlen) 0x4021c0, assign(that, 0, -1)
// 0x401d60, s.assign(copy, 0, npos), both freed), widened (0x60b840) into
// a wide string passed by value to ShowMessage 0x51e440 with the local
// player's colour (g_playerColourIndex[world +0x2d2d4]), then s erased
// (0, npos) and freed inline. EAX is not read (ExecuteCommands jumps on).
// The strings' allocator bytes are uninitialized stack bytes in the
// original (never read; ours: 0).
// EH map 0x67e418: s is freed (_Tidy_free 0x401d20) while it is built
// (states 0..2, with the temporaries freed first, newest first), destroyed
// (~string 0x401b60) while it is widened and shown (state 3), freed while
// it is erased (state 4).

#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

using msvc6::String;

// std::wstring of MSVC 6 (allocator byte, pointer, length, capacity), passed by value.
struct WideString {
    std::uint32_t words[4];
};
static_assert(sizeof(WideString) == 16);

constexpr std::uintptr_t kTextAddress = 0x005faaa0;   // CGraphicsData: text by id (thiscall (id, variant))
constexpr std::uintptr_t kSprintf = 0x0061f27e;
constexpr std::uintptr_t kWiden = 0x0060b840;         // NarrowToWideString, fastcall (wide out, narrow)
constexpr std::uintptr_t kShowMessage = 0x0051e440;   // CLogicThread::ShowMessage (wide by value, colour)
constexpr std::uintptr_t kLadderGame = 0x00435aa0;    // GameSettings::Option2A (AL)

constexpr std::uint32_t kTextLadderConnectionsLost = 0x90147;  // raw-ok: text id, not an offset
constexpr std::uint32_t kCurrentLanguage = 0xffffffff;
constexpr std::uint32_t kPlayers = 20;
constexpr std::uint8_t kConnectedToLobby = 1;
constexpr std::uint32_t kMessageBytes = 0x400;

const char* GfxText(std::uint32_t id) {
    using Fn = const char*(__fastcall*)(void* gfx, void* edx, std::uint32_t id, std::uint32_t variant);
    return reinterpret_cast<Fn>(kTextAddress)(g_gfxData.get(), nullptr, id, kCurrentLanguage);
}

bool IsLadderGame() {
    using Fn = std::uint32_t(__fastcall*)(void* settings, void* edx);
    return static_cast<std::uint8_t>(reinterpret_cast<Fn>(kLadderGame)(&g_gameSettings, nullptr)) != 0;
}

// `s = text` as the original builds it (states 0..2 of its EH map: each
// string built so far freed by _Tidy_free when a callee throws).
void BuildMessageString(String* s, const char* text) {
    framework::MakeEmpty(s, 0);
    __try {
        String fromText;
        framework::MakeEmpty(&fromText, 0);
        __try {
            msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
            String copy;
            framework::MakeEmpty(&copy, 0);
            __try {
                msvc6::String_AssignSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu);
                msvc6::String_AssignSubstr(s, nullptr, &copy, 0, msvc6::detail::Npos());
            } __finally {
                if (AbnormalTermination()) {
                    msvc6::String_TidyFree(&copy, nullptr);
                }
            }
            msvc6::String_Tidy(&copy, nullptr, 1);
        } __finally {
            if (AbnormalTermination()) {
                msvc6::String_TidyFree(&fromText, nullptr);
            }
        }
        msvc6::String_Tidy(&fromText, nullptr, 1);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_TidyFree(s, nullptr);
        }
    }
}

// Widens `s` and shows it in `colour` (state 3: s destroyed on a throw).
void ShowMessageString(CLogicThread* thread, String* s, std::uint32_t colour) {
    __try {
        WideString wide;
        using WidenFn = WideString*(__fastcall*)(WideString*, const String*);
        reinterpret_cast<WidenFn>(kWiden)(&wide, s);
        using ShowFn = void(__fastcall*)(CLogicThread*, void*, WideString, std::uint32_t);
        reinterpret_cast<ShowFn>(kShowMessage)(thread, nullptr, wide, colour);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_Destroy(s, nullptr);
        }
    }
}

// The inlined `erase(0, npos)` and `_Tidy(true)` (state 4: freed on a throw).
void EraseAndFreeMessage(String* s) {
    __try {
        msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            msvc6::String_TidyFree(s, nullptr);
        }
    }
    msvc6::String_Tidy(s, nullptr, 1);
}

}  // namespace

using LogicVoidFn = void(__fastcall*)(CLogicThread* self, void* edx);

void __fastcall CLogicThread_CheckLobbyConnections(CLogicThread* self, void* edx);

S3RE_HOOK(0x005411b0, CLogicThread_CheckLobbyConnections, LogicVoidFn, Original_CLogicThread_CheckLobbyConnections,
          CLogicThread_CheckLobbyConnections);

// Purpose: After a player left a ladder game: when no player is connected
// to the lobby any more, tells the player that the game no longer counts
// for the ladder.
void __fastcall CLogicThread_CheckLobbyConnections(CLogicThread* self, void*) {
    for (std::uint32_t player = 0; player < kPlayers; ++player) {
        if (self->player_flags[player] == kConnectedToLobby) {
            return;
        }
    }
    if (!IsLadderGame()) {
        return;
    }
    char buffer[kMessageBytes];
    using SprintfFn = int(__cdecl*)(char*, const char*, ...);
    reinterpret_cast<SprintfFn>(kSprintf)(buffer, GfxText(kTextLadderConnectionsLost));
    String message;
    BuildMessageString(&message, buffer);
    const std::uint32_t colour = g_playerColourIndex[self->world->local_player];
    ShowMessageString(self, &message, colour);
    EraseAndFreeMessage(&message);
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// A fake logic thread (random bytes; the world pointer at a buffer whose
// local player is 0..19; the lobby flags 0, 1 or random, all but one often
// clear) with the ladder byte of g_gameSettings (+0x2a) set or not. The
// graphics text and ShowMessage are replaced by recorders (the text a
// fixed format with a "%%"); ShowMessage records the wide text, its length
// and the colour and frees the wide buffer. Compared: the call logs and
// the thread's bytes; the heap's own checks catch a string freed twice or
// not at all (S3RE_TEST_HEAPCHECK).

namespace {

std::vector<std::string>* g_log = nullptr;

const char* __fastcall FakeGfxText(void*, void*, std::uint32_t id, std::uint32_t variant) {
    char line[64];
    std::snprintf(line, sizeof(line), "text %x/%x", id, variant);
    g_log->push_back(line);
    return "Ladder lost 100%% (%%s)";
}

void __fastcall FakeShowMessage(CLogicThread*, void*, WideString text, std::uint32_t colour) {
    std::string line = "show ";
    const auto* chars = reinterpret_cast<const wchar_t*>(static_cast<std::uintptr_t>(text.words[1]));
    for (std::uint32_t i = 0; chars != nullptr && i < text.words[2] && i < 200; ++i) {
        line += static_cast<char>(chars[i]);
    }
    line += " len " + std::to_string(text.words[2]) + " colour " + std::to_string(colour);
    g_log->push_back(line);
    if (chars != nullptr) {
        msvc6::GameOperatorDelete(reinterpret_cast<std::uint8_t*>(text.words[1]) - 2);
    }
}

bool CompareCheck(test::Context& ctx, LogicVoidFn ours, int cases) {
    alignas(8) static std::uint8_t worldBytes[sizeof(CGameData)];  // only local_player is read
    std::uint8_t& ladder = *(reinterpret_cast<std::uint8_t*>(&g_gameSettings) + 0x2a);  // raw-ok: Option2A's byte
    const std::uint8_t savedLadder = ladder;
    test::ScopedJump gfx(kTextAddress, reinterpret_cast<const void*>(&FakeGfxText));
    test::ScopedJump show(kShowMessage, reinterpret_cast<const void*>(&FakeShowMessage));
    bool same = true;
    for (int i = 0; i < cases && same; ++i) {
        test::Rng& rng = ctx.rng();
        alignas(8) static std::uint8_t initial[sizeof(CLogicThread)];
        rng.Fill(initial, sizeof(initial));
        auto* thread = reinterpret_cast<CLogicThread*>(initial);
        thread->world = reinterpret_cast<CGameData*>(worldBytes);
        reinterpret_cast<CGameData*>(worldBytes)->local_player = static_cast<std::int32_t>(rng.Below(20));
        for (std::uint8_t& flag : thread->player_flags) {
            flag = rng.Chance(9, 10) ? 0 : static_cast<std::uint8_t>(rng.Chance(1, 2) ? 1 : rng.Next32());
        }
        ladder = static_cast<std::uint8_t>(rng.Chance(3, 4) ? 1 : 0);
        alignas(8) static std::uint8_t a[sizeof(CLogicThread)];
        alignas(8) static std::uint8_t b[sizeof(CLogicThread)];
        std::vector<std::string> logA;
        std::vector<std::string> logB;
        std::memcpy(a, initial, sizeof(a));
        g_log = &logA;
        Original_CLogicThread_CheckLobbyConnections(reinterpret_cast<CLogicThread*>(a), nullptr);
        std::memcpy(b, initial, sizeof(b));
        g_log = &logB;
        ours(reinterpret_cast<CLogicThread*>(b), nullptr);
        g_log = nullptr;
        same = S3RE_EXPECT(logA == logB) && S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
        }
    }
    ladder = savedLadder;
    return same;
}

// Wrong: ignores the ladder setting.
void __fastcall WrongCheck(CLogicThread* self, void* edx) {
    std::uint8_t& ladder = *(reinterpret_cast<std::uint8_t*>(&g_gameSettings) + 0x2a);  // raw-ok: Option2A's byte
    const std::uint8_t saved = ladder;
    ladder = 1;
    CLogicThread_CheckLobbyConnections(self, edx);
    ladder = saved;
}

}  // namespace

S3RE_TEST(LogicLobby_MatchOriginal) {
    CompareCheck(ctx, &CLogicThread_CheckLobbyConnections, 400);
}

S3RE_TEST(LogicLobby_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareCheck(probe, &WrongCheck, 400);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
