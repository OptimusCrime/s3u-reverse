// CDrawer::ShowPeerConnectionMessages (0x0042de80; Dirk\DrawInitSurfaces.cpp):
// the text screens CDrawer::InitSurfaces (0x42e430, ours) shows at the end
// of its set-up while a network game starts. thiscall (CSurface* surface,
// CGraphicsData* graphics) ret 8; EAX is not used by the caller.
//
// One message string grows from screen to screen; each screen is
// ShowTextScreen(surface, a copy of it) (0x42dbb0, the copy passed by
// value and destroyed by the callee):
//   1. Network game (GameSettings::IsMultiplayer 0x4318d0 on g_gameSettings):
//      message = text 0x9013a ("Initiating player2player communication",
//      CGraphicsData::TextAddress(id, -1) 0x5faaa0; a null text gives "") +
//      "\n"; shown. Then for i = 0, 1, ... while i < the length of
//      SortedPlayerIdsOfType1 (0x434cd0; a new vector each time, destroyed
//      at once): the vector is fetched again, its entry i (operator[]'s
//      check 0x428ee0) is a network id, PlayerSetupById (0x435390) gives
//      the setup, 0x5db260 its name; message += name + "\n"; shown;
//      Sleep(250). The vectors get the vtable 0x655a0c before their
//      destructor 0x42f8c0 runs.
//   2. A lobby drawer (+0x5f6d4): Sleep(1000), then with Option2A
//      (0x435aa0) message += "\n" + text 0x9013b + "\n" (null text: ""),
//      else message += "\n" + string(text 0x90145, -1) + "\n" (0x401a10);
//      shown.
//   3. The message destroyed (0x401b60).
// The string temporaries are built and destroyed as the original's: text
// through the two constructed temporaries (0x407a50, 0x4078a0) and
// assign(0, npos), operator+ helpers 0x401c70 / 0x408e50, the out-of-line
// erase 0x407b10 + _Tidy(true), in branch 2b the destructor 0x401b60 for
// two of them, append(x, 0, npos) (0x42f920).
//
// Allocator bytes: the message's, the temporaries' and the screen copies'
// are uninitialized stack bytes in the original (ours use 0; the last
// screen copy of branch 2b is made by 0x408cc0, which takes the low byte
// of the message's address). None is ever read: the strings are freed or
// handed to ShowTextScreen, which frees them.
//
// Known difference: an exception from ShowTextScreen (CSurface::CheckResult
// throws for DirectDraw failures) unwinds through the original's frame,
// which destroys the message and the live temporaries; ours leaks them.

#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Types of the declarations below.
struct DirkPlayer;
}  // namespace s3re::game

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall VectorDestructor_42f8c0(VectorBase* self, void*);  // watcom/bare_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);  // graphics/graphics_helpers.cpp
std::uint32_t __fastcall CDrawer_ShowTextScreen(void* self, void*, void* surface, msvc6::String text);  // graphics/drawer_init_surfaces.cpp
watcom::VectorBase* __fastcall GameSettings_SortedPlayerIdsOfType1(GameSettings* self, void*, watcom::VectorBase* result);  // ui/game_settings_ids.cpp
DirkPlayer* __fastcall GameSettings_PlayerSetupById(GameSettings* self, void*, std::uint32_t id);  // ui/game_settings_players.cpp
std::uint32_t __fastcall LobbyClient_CGroup_GetText(void* self, void*, std::uint32_t result);  // net/lobby_group.cpp
std::uint32_t __fastcall GameSettings_IsMultiplayer(GameSettings* self, void*);  // ui/game_settings_load.cpp
std::uint8_t __fastcall GameSettings_Option2A(const GameSettings* self, void*);  // ui/game_settings_access.cpp

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kIsMultiplayer = 0x004318d0;       // GameSettings::IsMultiplayer
constexpr std::uintptr_t kSortedPlayerIds = 0x00434cd0;     // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kPlayerSetupById = 0x00435390;     // GameSettings::PlayerSetupById(id)
constexpr std::uintptr_t kOption2A = 0x00435aa0;            // GameSettings::Option2A
constexpr std::uintptr_t kPlayerName = 0x005db260;          // DirkPlayer: its name (+0x18) into result
constexpr std::uintptr_t kTextAddress = 0x005faaa0;         // CGraphicsData::TextAddress(id, variant)
constexpr std::uintptr_t kShowTextScreen = 0x0042dbb0;      // CDrawer::ShowTextScreen(surface, string)
constexpr std::uintptr_t kVectorIndex = 0x00428ee0;         // operator[]'s index check
constexpr std::uintptr_t kIntVectorDestroy = 0x0042f8c0;    // ~WCBareVectorBase<int>

// Text ids: group << 16 | entry (CGraphicsData's text table).
constexpr std::uint32_t TextId(std::uint32_t group, std::uint32_t entry) {
    return group << 16 | entry;
}
constexpr std::uint32_t kTextInitiating = TextId(9, 314);  // 0x9013a "Initiating player2player communication"
constexpr std::uint32_t kTextLobbyReady = TextId(9, 315);  // 0x9013b, shown with Option2A
constexpr std::uint32_t kTextLobbyOther = TextId(9, 325);  // 0x90145, shown without it
constexpr std::int32_t kAnyVariant = -1;            // TextAddress's second argument
constexpr std::uint32_t kWholeString = 0xFFFFFFFFu;  // the literal -1 of the copies
constexpr std::uint32_t kPlayerPause = 250;          // ms between the player names
constexpr std::uint32_t kLobbyPause = 1000;

using ThisArgFn = std::uint32_t(__fastcall*)(const void* self, void* edx, std::uint32_t arg);
using TextAddressFn = const char*(__fastcall*)(void* self, void* edx, std::uint32_t id, std::int32_t variant);

GameSettings* Settings() {
    return &g_gameSettings;
}

const char* Text(void* graphics, std::uint32_t id) {
    return S3RE_CALL_AS(kTextAddress, CGraphicsData_TextAddress, TextAddressFn)(graphics, nullptr, id, kAnyVariant);
}

// A screen: a copy of the message (string(message, 0, -1) with `make`),
// shown and destroyed by ShowTextScreen.
void Show(CDrawer* self, void* surface, const String& copy) {
    S3RE_CALL(kShowTextScreen, CDrawer_ShowTextScreen)(self, nullptr, surface, copy);
}

void ShowCopy(CDrawer* self, void* surface, const String* message) {
    const std::uint8_t allocator = 0;
    String copy;
    msvc6::String_FromSubstr(&copy, nullptr, message, 0, kWholeString, &allocator);
    Show(self, surface, copy);
}

// A text as `line` = string() then, unless null, the text through the two
// constructed temporaries.
void TextLine(String* line, const char* text) {
    const std::uint8_t allocator = 0;
    msvc6::String_Default(line, nullptr, &allocator);
    if (text != nullptr) {
        framework::AssignThroughConstructors(line, text, &allocator);
    }
}

// The ids vector of the setups (a fresh one, as the original's loop
// condition and body each fetch it), destroyed with the vtable the
// original stores first.
void DestroyIds(VectorBase* ids) {
    ids->vtable = vtables::kWCValSortedVector_int;
    S3RE_CALL(kIntVectorDestroy, watcom::VectorDestructor_42f8c0)(ids, nullptr);
}

bool HasPlayer(std::uint32_t index) {
    VectorBase ids;
    S3RE_CALL_AS(kSortedPlayerIds, GameSettings_SortedPlayerIdsOfType1, ThisArgFn)(Settings(), nullptr, reinterpret_cast<std::uintptr_t>(&ids));
    const bool more = index < ids.length;
    DestroyIds(&ids);
    return more;
}

// 0x42e04d..0x42e119: message += the name of player `index` + "\n".
void AppendPlayerName(String* message, std::uint32_t index) {
    VectorBase ids;
    S3RE_CALL_AS(kSortedPlayerIds, GameSettings_SortedPlayerIdsOfType1, ThisArgFn)(Settings(), nullptr, reinterpret_cast<std::uintptr_t>(&ids));
    const std::uint32_t at = S3RE_CALL_AS(kVectorIndex, watcom::PtrVector_Index, ThisArgFn)(&ids, nullptr, index);
    const std::uint32_t id = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(ids.data + at * 4));
    const std::uint32_t setup = S3RE_CALL_AS(kPlayerSetupById, GameSettings_PlayerSetupById, ThisArgFn)(Settings(), nullptr, id);
    String name;
    S3RE_CALL(kPlayerName, LobbyClient_CGroup_GetText)(reinterpret_cast<void*>(static_cast<std::uintptr_t>(setup)), nullptr,
                                             reinterpret_cast<std::uintptr_t>(&name));
    String line;
    msvc6::String_ConcatChars(&line, &name, texts::kNewline.c_str());
    msvc6::String_AppendSubstr(message, nullptr, &line, 0, msvc6::detail::Npos());
    framework::CallEraseAndFree(&line);
    framework::CallEraseAndFree(&name);
    DestroyIds(&ids);
}

}  // namespace

void __fastcall CDrawer_ShowPeerConnectionMessages(CDrawer* self, void* edx, void* surface, void* graphics);
using ShowPeerConnectionMessagesFn = decltype(&CDrawer_ShowPeerConnectionMessages);

S3RE_HOOK(0x0042de80, CDrawer_ShowPeerConnectionMessages, ShowPeerConnectionMessagesFn,
          Original_CDrawer_ShowPeerConnectionMessages, CDrawer_ShowPeerConnectionMessages);

// Purpose: While a network game starts, shows the connection progress on
// the screen: "initiating player-to-player communication", then the name
// of each player as it is listed, and in the lobby a closing message.
void __fastcall CDrawer_ShowPeerConnectionMessages(CDrawer* self, void* /*edx*/, void* surface, void* graphics) {
    const std::uint8_t allocator = 0;
    String message;
    msvc6::String_Default(&message, nullptr, &allocator);
    if ((S3RE_CALL(kIsMultiplayer, GameSettings_IsMultiplayer)(Settings(), nullptr) & 0xff) != 0) {
        // 1. The heading, then one line per player.
        String line;
        TextLine(&line, Text(graphics, kTextInitiating));
        String withNewline;
        msvc6::String_ConcatChars(&withNewline, &line, texts::kNewline.c_str());
        msvc6::String_AssignSubstr(&message, nullptr, &withNewline, 0, msvc6::detail::Npos());
        framework::CallEraseAndFree(&withNewline);
        framework::CallEraseAndFree(&line);
        ShowCopy(self, surface, &message);
        for (std::uint32_t i = 0; HasPlayer(i); ++i) {
            AppendPlayerName(&message, i);
            ShowCopy(self, surface, &message);
            g_importSleep.get()(kPlayerPause);
        }
    }
    if (self->lobby != 0) {
        // 2. The lobby's closing message.
        if ((S3RE_CALL_AS(kOption2A, GameSettings_Option2A, std::uint32_t(__fastcall*)(const void* self, void* edx))(Settings(), nullptr) & 0xff) != 0) {
            g_importSleep.get()(kLobbyPause);
            const char* text = Text(graphics, kTextLobbyReady);
            String line;
            TextLine(&line, text);
            String withLead, whole;
            msvc6::String_ConcatCharsLeft(&withLead, texts::kNewline.c_str(), &line);
            msvc6::String_ConcatChars(&whole, &withLead, texts::kNewline.c_str());
            msvc6::String_AppendSubstr(&message, nullptr, &whole, 0, msvc6::detail::Npos());
            framework::CallEraseAndFree(&whole);
            framework::CallEraseAndFree(&withLead);
            framework::CallEraseAndFree(&line);
            ShowCopy(self, surface, &message);
        } else {
            g_importSleep.get()(kLobbyPause);
            const char* text = Text(graphics, kTextLobbyOther);
            String line;
            msvc6::String_FromChars(&line, nullptr, text, kWholeString);
            String withLead, whole;
            msvc6::String_ConcatCharsLeft(&withLead, texts::kNewline.c_str(), &line);
            msvc6::String_ConcatChars(&whole, &withLead, texts::kNewline.c_str());
            msvc6::String_AppendSubstr(&message, nullptr, &whole, 0, msvc6::detail::Npos());
            framework::CallEraseAndFree(&whole);
            msvc6::String_Destroy(&withLead, nullptr);
            msvc6::String_Destroy(&line, nullptr);
            String copy;
            msvc6::String_FromSubstrDefault(&copy, nullptr, &message, 0, kWholeString);
            Show(self, surface, copy);
        }
    }
    msvc6::String_Destroy(&message, nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: every callee is a recording stub with scripted results (the same
// script for both runs): IsMultiplayer, Option2A, TextAddress (a text of
// 0..30 characters or null), SortedPlayerIdsOfType1 (a vector of 0..5 ids,
// the same each time in a case), PlayerSetupById, the name getter (a new
// string of 0..20 characters), ShowTextScreen (records the text it gets)
// and Sleep (its import slot). The lobby byte is 0 or not. Compared: the
// calls (pointer arguments to our stack as 0) with the texts shown, the
// names and texts handed out, and Sleep's arguments.
// ---------------------------------------------------------------------------

namespace {

struct Script {
    std::uint32_t multiplayer, option, players;
    std::uint32_t ids[5];
    char texts[3][32];
    bool nullText[3];
    std::uint32_t nameLength[8];
};
Script g_script;
std::vector<std::uint32_t> g_peerLog;
std::vector<char> g_textsShown;
std::uint32_t g_namesHanded = 0;

void __stdcall FakeSleep(std::uint32_t ms) {
    g_peerLog.insert(g_peerLog.end(), {0x51ee, ms});
}

std::uint32_t TextIndex(std::uint32_t id) {
    return id == kTextInitiating ? 0 : id == kTextLobbyReady ? 1 : 2;
}

struct PeerRun {
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> log;
    std::vector<char> shown;
};

PeerRun RunPeer(ShowPeerConnectionMessagesFn fn, std::uint8_t lobby) {
    PeerRun run;
    g_peerLog.clear();
    g_textsShown.clear();
    g_namesHanded = 0;
    static CDrawer drawer;  // (0x5f6d8 bytes: not on the stack)
    drawer.lobby = lobby;
    const auto sleep = reinterpret_cast<std::uintptr_t>(&FakeSleep);
    test::PatchBytes(g_importSleep.address(), &sleep, 4);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(nullptr);
        stubs.Install<0, kIsMultiplayer>([](CGameData*, std::uint32_t, const std::uint32_t*) {
            return g_script.multiplayer;
        });
        stubs.Install<0, kOption2A>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_script.option; });
        stubs.Install<2, kTextAddress>([](CGameData*, std::uint32_t, const std::uint32_t* a) {
            const std::uint32_t k = TextIndex(a[0]);
            return g_script.nullText[k] ? 0u : static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_script.texts[k]));
        });
        stubs.Install<1, kSortedPlayerIds>([](CGameData*, std::uint32_t, const std::uint32_t* a) {
            auto* ids = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(a[0]));
            std::memset(ids, 0, sizeof(*ids));
            ids->vtable = vtables::kWCValSortedVector_int;
            ids->capacity = g_script.players;
            ids->length = g_script.players;
            ids->filled = static_cast<std::int32_t>(g_script.players);
            if (g_script.players != 0) {
                auto* data = static_cast<std::uint32_t*>(msvc6::GameOperatorNew(g_script.players * 4));
                std::memcpy(data, g_script.ids, g_script.players * 4);
                ids->data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(data));
            }
            g_peerLog.insert(g_peerLog.end(), {0x1d5, g_script.players});
            return a[0];
        });
        stubs.Install<1, kPlayerSetupById>([](CGameData*, std::uint32_t, const std::uint32_t* a) {
            return 0x5e700000u + a[0];
        });
        stubs.Install<1, kPlayerName>([](CGameData*, std::uint32_t self, const std::uint32_t* a) {
            auto* name = reinterpret_cast<String*>(static_cast<std::uintptr_t>(a[0]));
            const std::uint32_t length = g_script.nameLength[g_namesHanded++ % 8];
            auto* block = static_cast<char*>(msvc6::GameOperatorNew(length + 2));
            block[0] = 0;
            for (std::uint32_t k = 0; k < length; ++k) {
                block[1 + k] = static_cast<char>('A' + (self + k) % 26);
            }
            block[1 + length] = 0;
            name->allocator = 0;
            name->ptr = block + 1;
            name->len = length;
            name->res = length;
            g_peerLog.insert(g_peerLog.end(), {0xa3e, self, length});
            return a[0];
        });
        stubs.Install<5, kShowTextScreen>([](CGameData*, std::uint32_t, const std::uint32_t* a) {
            const char* ptr = reinterpret_cast<const char*>(static_cast<std::uintptr_t>(a[2]));
            g_peerLog.insert(g_peerLog.end(), {0x5c4, a[0], a[3], a[4], ptr != nullptr ? 1u : 0u});
            if (ptr != nullptr) {
                g_textsShown.insert(g_textsShown.end(), ptr, ptr + a[3] + 1);
                g_peerLog.push_back(static_cast<std::uint8_t>(ptr[-1]));
            }
            return 0u;
        });
        fn(&drawer, nullptr, reinterpret_cast<void*>(0x5fac0000), reinterpret_cast<void*>(0x0bad0000));  // fake graphics object
        run.calls = stubs.Take();
    }
    test::UnpatchBytes(g_importSleep.address());
    // Pointer arguments into the frames (the vectors, the names) as 0; the
    // screen copy's allocator dword (uninitialized in the original) and
    // buffer address (heap) as 0: its text is recorded by the stub.
    for (test::StubCall& call : run.calls) {
        if (call.callee == kSortedPlayerIds || call.callee == kPlayerName) {
            call.args[0] = 0;
        }
        if (call.callee == kShowTextScreen) {
            call.args[1] = 0;
            call.args[2] = 0;
        }
    }
    run.log = g_peerLog;
    run.shown = g_textsShown;
    return run;
}

bool ComparePeer(test::Context& ctx, ShowPeerConnectionMessagesFn ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        Script& s = g_script;
        s.multiplayer = rng.Chance(1, 4) ? rng.Next32() & 0xFFFFFF00u : rng.Next32() | 1;
        s.option = rng.Chance(1, 2) ? rng.Next32() & 0xFFFFFF00u : rng.Next32();
        s.players = rng.Below(6);
        for (auto& id : s.ids) {
            id = rng.Below(20);
        }
        for (int k = 0; k < 3; ++k) {
            const std::uint32_t length = rng.Below(31);
            for (std::uint32_t c = 0; c < length; ++c) {
                s.texts[k][c] = static_cast<char>('a' + rng.Below(26));
            }
            s.texts[k][length] = 0;
            s.nullText[k] = rng.Chance(1, 6);
        }
        for (auto& length : s.nameLength) {
            length = rng.Below(21);
        }
        const std::uint8_t lobby = rng.Chance(1, 3) ? 0 : static_cast<std::uint8_t>(1 + rng.Below(255));
        const PeerRun a = RunPeer(Original_CDrawer_ShowPeerConnectionMessages, lobby);
        const PeerRun b = RunPeer(ours, lobby);
        if (!S3RE_EXPECT(a.calls == b.calls) || !S3RE_EXPECT(a.log == b.log) || !S3RE_EXPECT(a.shown == b.shown)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: players %u, lobby %u", i, s.players, lobby);
            return false;
        }
    }
    return true;
}

// Wrong: an empty player name becomes one character.
void __fastcall WrongShowPeerConnectionMessages(CDrawer* self, void* edx, void* surface, void* graphics) {
    for (auto& length : g_script.nameLength) {
        length = length == 0 ? 1 : length;
    }
    CDrawer_ShowPeerConnectionMessages(self, edx, surface, graphics);
}

}  // namespace

S3RE_TEST(ShowPeerConnectionMessages_MatchOriginal) {
    ComparePeer(ctx, &CDrawer_ShowPeerConnectionMessages, 1500);
}

S3RE_TEST(ShowPeerConnectionMessages_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    ComparePeer(probe, &WrongShowPeerConnectionMessages, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
