// CLobbyManager::CreateGame (Dirk\LobbyManager.cpp; r19-part3).
//
//   0x004542c0 CLobbyManager::CreateGame       thiscall (settings, const
//              std::string* name, const std::string* password) ret 0xc,
//              EAX unused: opens a game group in the lobby. A local title
//              string (_Tidy(0); allocator byte an uninitialized frame
//              byte).
//              - password != "" (compare_cstr 0x40a0e0): three empty
//                strings A, B, C (each string(alloc) 0x407880, then =
//                string(string(""), 0, npos)), an entry (CGroupEntry
//                0x5e3aa0) and a group CGroup_full 0x5da8a0 (5, 0, &C, &B,
//                0, entry, 0, 0); SwitchGroup 0x452120 (&group, this+0x258,
//                &A); the group (~CGroup 0x5dac50), the entry's string +0x14
//                (0x401b60) and C, B, A (erase(0, npos), _Tidy(1))
//                destroyed. title = "(" + the user name (+0x10) + ") " +
//                name (0x408e50, 0x401c70, 0x4077f0, assign; the three
//                temporaries destroyed newest first); flags 0x301073.
//              - otherwise: title = *name; flags 0x300073.
//              this->client (+4)->CreateGameGroup 0x5dd570 (this+0x258,
//              settings, &title, flags, password, -1, the null GUID
//              0x65c0b8, 0, 0, 0, 0, 0, 0, 0); then ChangeState 0x4520e0
//              (3, a new CGroup() 0x5da750, string("", -1) 0x401a10); the
//              group, that string and the title destroyed.
//              Caller: the lobby's create-game dialog 0x44324c.
// The original's SEH frame only unwinds the locals when a callee throws;
// none of the callees here throws in the lobby (no unwinding mirrored).

#include "game/call.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// net/lobby_client.cpp
std::uint32_t __fastcall LobbyClient_CLobbyClient_CreateGameGroup(lobby::LobbyClient* self, void*, std::uint32_t a0, std::uint32_t a1,
                                                                  std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                                                  std::uint32_t a5, std::uint32_t a6, std::uint32_t a7,
                                                                  std::uint32_t a8, std::uint32_t a9, std::uint32_t a10,
                                                                  std::uint32_t a11, std::uint32_t a12,
                                                                  std::uint32_t a13);
// net/lobby_group.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Construct(void* self, void*);
std::uint32_t __fastcall LobbyClient_CGroup_ConstructFull(void* self, void*, std::uint32_t id, std::uint32_t unk28,
                                                          std::uint32_t name, std::uint32_t text, std::uint32_t unk2c,
                                                          std::uint32_t entry, std::uint32_t data, std::uint32_t size);
std::uint32_t __fastcall LobbyClient_CGroup_Destroy(void* self, void*);
// net/lobby_socket_address.cpp
void* __fastcall Lobby_CGroupEntry_Construct(void* self, void*);
}  // namespace s3re::game

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_members.cpp
std::uint32_t __fastcall CLobbyManager_ChangeState(CLobbyManager* self, void*, std::uint32_t state, std::uint32_t a,
                                                   std::uint32_t b);
std::uint32_t __fastcall CLobbyManager_SwitchGroup(CLobbyManager* self, void*, std::uintptr_t newGroup,
                                                   std::uintptr_t group, std::uint32_t flag);
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace callee {
constexpr std::uint32_t kCompareText = 0x0040a0e0;      // std::string::compare(const char*)
constexpr std::uint32_t kEntryConstruct = 0x005e3aa0;   // Lobby::CGroupEntry::CGroupEntry
constexpr std::uint32_t kGroupConstruct = 0x005da8a0;   // LobbyClient::CGroup::CGroup_full
S3RE_CODE_CONSTANT std::uint32_t kGroupDefault = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);     // LobbyClient::CGroup::CGroup
S3RE_CODE_CONSTANT std::uint32_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);     // LobbyClient::CGroup::~CGroup
constexpr std::uint32_t kSwitchGroup = 0x00452120;      // CLobbyManager::SwitchGroup
S3RE_CODE_CONSTANT std::uint32_t kChangeState = S3RE_CODE(0x004520e0, CLobbyManager_ChangeState);      // CLobbyManager::ChangeState
S3RE_CODE_CONSTANT std::uint32_t kCreateGameGroup = S3RE_CODE(0x005dd570, LobbyClient_CLobbyClient_CreateGameGroup);  // CLobbyClient::CreateGameGroup
}  // namespace callee

constexpr std::uint32_t kClient = 0x4;            // LobbyClient::CLobbyClient*
constexpr std::uint32_t kUserName = 0x10;         // std::string
constexpr std::uint32_t kGameGroup = 0x258;       // LobbyClient::CGroup (the game's group)
constexpr std::uint32_t kEntryHost = 0x14;        // CGroupEntry's address host string
constexpr std::uint32_t kGroupBytes = 0x11c;      // sizeof(LobbyClient::CGroup)
constexpr std::uint32_t kEntryBytes = 0x48;       // sizeof(Lobby::CGroupEntry)
constexpr std::uint32_t kNewGroupKind = 5;        // CGroup_full's first argument
constexpr std::uint32_t kFlagsOpen = 0x300073;    // CreateGameGroup's flags without a password  // raw-ok: flag bits, not an offset
constexpr std::uint32_t kFlagsPassword = 0x301073;  // with a password  // raw-ok: flag bits
constexpr std::uint32_t kStateGame = 3;           // the state ChangeState enters
constexpr std::uint32_t kAllChars = 0xffffffffu;

using Dword = std::uint32_t;

Dword Addr(const void* p) { return static_cast<Dword>(reinterpret_cast<std::uintptr_t>(p)); }

template <typename T>
T& Field(std::uint8_t* self, std::uint32_t offset) {
    return *reinterpret_cast<T*>(self + offset);
}

// string s(alloc); s = string(string(""), 0, npos) (0x454327..0x4543b8).
void BuildEmpty(msvc6::String* s) {
    const std::uint8_t allocator = 0;  // an uninitialized frame byte in the original
    msvc6::String_Default(s, nullptr, &allocator);
    const char* empty = texts::kEmpty.c_str();
    if (empty != nullptr) {
        msvc6::String whole;
        msvc6::String_FromText(&whole, nullptr, empty, &allocator);
        msvc6::String part;
        msvc6::String_FromSubstr(&part, nullptr, &whole, 0, kAllChars, &allocator);
        msvc6::String_AssignSubstr(s, nullptr, &part, 0, g_stringNpos.get());
        msvc6::String_Tidy(&part, nullptr, 1);
        msvc6::String_Tidy(&whole, nullptr, 1);
    }
}

void EraseAndTidy(msvc6::String* s) {
    msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(s, nullptr, 1);
}

// Leaves the current group for an empty one and builds the title of a
// password game, "(user) name" (0x454327..0x45468e).
void PreparePasswordGame(std::uint8_t* self, const msvc6::String* name, msvc6::String* title) {
    msvc6::String a;
    BuildEmpty(&a);
    msvc6::String b;
    BuildEmpty(&b);
    msvc6::String c;
    BuildEmpty(&c);
    alignas(4) std::uint8_t entry[kEntryBytes];
    alignas(4) std::uint8_t group[kGroupBytes];
    const Dword entryResult =
        reinterpret_cast<Dword>(S3RE_CALL(callee::kEntryConstruct, Lobby_CGroupEntry_Construct)(entry, nullptr));
    S3RE_CALL(callee::kGroupConstruct, LobbyClient_CGroup_ConstructFull)(group, nullptr, kNewGroupKind, 0, Addr(&c),
                                                                         Addr(&b), 0, entryResult, 0, 0);
    S3RE_CALL(callee::kSwitchGroup, CLobbyManager_SwitchGroup)(reinterpret_cast<CLobbyManager*>(self), nullptr,
                                                               Addr(group), Addr(self + kGameGroup), Addr(&a));
    S3RE_CALL(callee::kGroupDestroy, LobbyClient_CGroup_Destroy)(group, nullptr);
    msvc6::String_Destroy(reinterpret_cast<msvc6::String*>(entry + kEntryHost), nullptr);
    EraseAndTidy(&c);
    EraseAndTidy(&b);
    EraseAndTidy(&a);

    msvc6::String withUser;
    msvc6::String_ConcatCharsLeft(&withUser, texts::kOpenParenthesisOnly.c_str(),
                                  &Field<msvc6::String>(self, kUserName));
    msvc6::String closed;
    msvc6::String_ConcatChars(&closed, &withUser, texts::kCloseParenthesisSpace.c_str());
    msvc6::String full;
    msvc6::String_ConcatString(&full, &closed, name);
    msvc6::String_AssignSubstr(title, nullptr, &full, 0, g_stringNpos.get());
    msvc6::String_Destroy(&full, nullptr);
    msvc6::String_Destroy(&closed, nullptr);
    msvc6::String_Destroy(&withUser, nullptr);
}

}  // namespace

// Purpose: Opens a new game in the lobby: asks the lobby server to create
// the game's group (a game with a password gets the title "(user) name"),
// then switches the lobby screen to the game state.
void __fastcall CLobbyManager_CreateGame(std::uint8_t* self, void* /*edx*/, Dword settings,
                                         const msvc6::String* name, const msvc6::String* password) {
    msvc6::String title;
    title.allocator = 0;  // an uninitialized frame byte in the original
    msvc6::String_Tidy(&title, nullptr, 0);
    Dword flags = kFlagsOpen;
    const bool hasPassword = S3RE_CALL(callee::kCompareText, msvc6::String_CompareText)(
                                 reinterpret_cast<const msvc6::String*>(password), nullptr, texts::kEmpty.c_str()) != 0;
    if (hasPassword) {
        PreparePasswordGame(self, name, &title);
        flags = kFlagsPassword;
    } else {
        msvc6::String_AssignSubstr(&title, nullptr, name, 0, g_stringNpos.get());
    }
    S3RE_CALL(callee::kCreateGameGroup, LobbyClient_CLobbyClient_CreateGameGroup)(reinterpret_cast<lobby::LobbyClient*>(Field<Dword>(self, kClient)), nullptr, Addr(self + kGameGroup), settings, Addr(&title),
        flags, Addr(password), kAllChars, static_cast<Dword>(g_guidNull.address()), 0, 0, 0, 0, 0, 0, 0);
    msvc6::String empty;
    msvc6::String_FromChars(&empty, nullptr, texts::kEmpty.c_str(), kAllChars);
    alignas(4) std::uint8_t group[kGroupBytes];
    const Dword newGroup = S3RE_CALL(callee::kGroupDefault, LobbyClient_CGroup_Construct)(group, nullptr);
    S3RE_CALL(callee::kChangeState, CLobbyManager_ChangeState)(reinterpret_cast<CLobbyManager*>(self), nullptr,
                                                               kStateGame, newGroup, Addr(&empty));
    S3RE_CALL(callee::kGroupDestroy, LobbyClient_CGroup_Destroy)(group, nullptr);
    msvc6::String_Destroy(&empty, nullptr);
    msvc6::String_Destroy(&title, nullptr);
}

using CreateGameFn = void(__fastcall*)(std::uint8_t* self, void* edx, Dword settings, const msvc6::String* name,
                                       const msvc6::String* password);
S3RE_HOOK(0x004542c0, CLobbyManager_CreateGame, CreateGameFn, Original_CLobbyManager_CreateGame,
          CLobbyManager_CreateGame);

namespace {

// --- test -------------------------------------------------------------------------
//
// The lobby manager at scene +0x400 (user name +0x10 with its characters at
// +0x300, client pointer +4 random), name at +0x100 (characters +0x200),
// password at +0x140 (+0x280). SwitchGroup, ChangeState and CreateGameGroup
// are fakes that record their arguments with the contents of the strings
// and groups they get; the string, entry and group code runs.

constexpr std::size_t kThis = 0x400;
constexpr std::size_t kName = 0x100;
constexpr std::size_t kPassword = 0x140;

std::vector<Dword>& Recorded() {
    static std::vector<Dword> log;
    return log;
}

void RecordString(Dword address) {
    const auto* s = reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(address));
    Recorded().push_back(s->len);
    Recorded().push_back(s->ptr == nullptr ? 0 : 1);
    if (s->ptr != nullptr) {
        for (std::uint32_t i = 0; i < s->len; ++i) {
            Recorded().push_back(static_cast<std::uint8_t>(s->ptr[i]));
        }
    }
}

// A group's dwords. Not compared: the words of the strings' allocator bytes
// (+0x08, +0x18 and the entry's address host string +0x44; the byte comes
// from an uninitialized frame byte in the original, the three bytes after it
// are padding), the padding after the byte unk28 (+0x29..+0x2b) and the
// entry's dword +0x0c (+0x3c; CGroupEntry 0x5e3aa0 leaves it unset, so
// CreateGame's group copies a dword of the frame): the group lives in each
// function's own uninitialized frame.
void RecordGroup(Dword address) {
    const auto* words = reinterpret_cast<const Dword*>(static_cast<std::uintptr_t>(address));
    for (std::uint32_t i = 0; i < kGroupBytes / 4; ++i) {
        const std::uint32_t offset = i * 4;
        if (offset == 0x08 || offset == 0x18 || offset == 0x3c || offset == 0x40 || offset == 0x44 || offset == 0x68 ||  // noqa-style: offsets
            offset == 0x6c) {  // noqa-style: offsets
            Recorded().push_back(0);
        } else if (offset == 0x28) {  // noqa-style: offsets
            Recorded().push_back(words[i] & 0xff);
        } else {
            Recorded().push_back(test::scene::Norm(words[i]));
        }
    }
}

Dword __fastcall FakeSwitchGroup(void* self, void*, Dword newGroup, Dword group, Dword flag) {
    Recorded().insert(Recorded().end(), {0x5317c4u, test::scene::Norm(test::scene::Address(self)),
                                         test::scene::Norm(group)});
    RecordGroup(newGroup);
    RecordString(flag);
    return 0;
}

Dword __fastcall FakeChangeState(void* self, void*, Dword state, Dword group, Dword text) {
    Recorded().insert(Recorded().end(), {0xc4a6e0u, test::scene::Norm(test::scene::Address(self)), state});
    RecordGroup(group);
    RecordString(text);
    return 0;
}

Dword __fastcall FakeCreateGameGroup(Dword self, void*, Dword group, Dword settings, Dword title, Dword flags,
                                     Dword password, Dword a5, Dword a6, Dword a7, Dword a8, Dword a9, Dword a10,
                                     Dword a11, Dword a12, Dword a13) {
    Recorded().insert(Recorded().end(), {0xc2ea7eu, self, test::scene::Norm(group), settings, flags,
                                         test::scene::Norm(password), a5, a6, a7, a8, a9, a10, a11, a12, a13});
    RecordString(title);
    return 0;
}

void PutPassword(test::Rng& rng) {
    if (rng.Chance(1, 2)) {
        test::scene::PutString(rng, kPassword, 0x280, rng.Chance(1, 2) ? 0xffffffffu : 0, 0);
    } else {
        test::scene::PutRandomString(rng, kPassword, 0x280);
    }
}

int CompareCreateGame(test::Context& ctx, CreateGameFn ours, int cases) {
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    test::PatchJump(callee::kSwitchGroup, reinterpret_cast<const void*>(&FakeSwitchGroup));
    test::PatchJump(callee::kChangeState, reinterpret_cast<const void*>(&FakeChangeState));
    test::PatchJump(callee::kCreateGameGroup, reinterpret_cast<const void*>(&FakeCreateGameGroup));
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        test::scene::PutRandomString(rng, kName, 0x200);
        PutPassword(rng);
        test::scene::PutRandomString(rng, kThis + kUserName, 0x300);
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const Dword settings = rng.Next32();
        std::vector<Dword> recorded[2];
        const auto run = [&](CreateGameFn f, std::vector<Dword>* out) {
            Recorded().clear();
            test::scene::Result result = test::scene::Run(initial.data(), options, [&] {
                f(test::scene::ScenePtr(kThis), nullptr, settings,
                  reinterpret_cast<const msvc6::String*>(test::scene::ScenePtr(kName)),
                  reinterpret_cast<const msvc6::String*>(test::scene::ScenePtr(kPassword)));
                return 0u;
            });
            *out = Recorded();
            return result;
        };
        const test::scene::Result a = run(Original_CLobbyManager_CreateGame, &recorded[0]);
        const test::scene::Result b = run(ours, &recorded[1]);
        bool same = test::scene::Same(ctx, a, b, 0, "CreateGame", i);
        if (!S3RE_EXPECT(recorded[0] == recorded[1])) {
            same = false;
            for (std::size_t k = 0; k < recorded[0].size() && k < recorded[1].size(); ++k) {
                if (recorded[0][k] != recorded[1][k]) {
                    ctx.Fail(__FILE__, __LINE__, "  recorded word %u: %08x / %08x (sizes %u / %u)",
                             static_cast<unsigned>(k), recorded[0][k], recorded[1][k],
                             static_cast<unsigned>(recorded[0].size()), static_cast<unsigned>(recorded[1].size()));
                    break;
                }
            }
        }
        if (!same) {
            ++failures;
        }
    }
    test::UnpatchJump(callee::kCreateGameGroup);
    test::UnpatchJump(callee::kChangeState);
    test::UnpatchJump(callee::kSwitchGroup);
    return failures;
}

// Wrong: the password game's title leaves out the user name.
void __fastcall WrongCreateGame(std::uint8_t* self, void*, Dword settings, const msvc6::String* name,
                                const msvc6::String* password) {
    std::uint8_t saved[16];
    std::memcpy(saved, self + kUserName, 16);
    std::memset(self + kUserName, 0, 16);
    CLobbyManager_CreateGame(self, nullptr, settings, name, password);
    std::memcpy(self + kUserName, saved, 16);
}

}  // namespace

S3RE_TEST(LobbyCreateGame_MatchOriginal) {
    CompareCreateGame(ctx, &CLobbyManager_CreateGame, 2000);
}

S3RE_TEST(LobbyCreateGame_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareCreateGame(probe, &WrongCreateGame, 300) > 0);
}

}  // namespace s3re::game::ui

// ---- CLobbyManager::HostGame 0x454780 (r19-part3)
//
//   0x00454780 CLobbyManager::HostGame         thiscall (a1..a9) ret 0x24, EAX
//              unused: opens the game group of a game the player hosts. A
//              CLMGameDescription 0x4504e0 (a4, a7, a6, a8 != 0) and a group
//              G (CGroup() 0x5da750); state 3: G = the chat group +0x490
//              (CGroup::operator= 0x5db590); state 4: SetOptionMask 0x457030
//              (a1), G = the first group of the vector +0x6c8 (index check
//              0x44d600 (0)); otherwise ASSERT "Invalid Zone" line 740
//              (ThrowAssertmentFailed 0x6119b0; the unwinding destroys G and
//              the description). Two empty strings S_a, S_b (_Tidy(0), then
//              = string(string(""), 0, npos)); client->CreateGameGroup 0x5dd570
//              (&G, a2, &S_b, 0x840401, &S_a, a5, a3, a8, the two build values
//              0x7a8000 / 0x7a8004, the version 0x6970f0, a9 != 0, the
//              description's data (GetData 0x602580 -> GetMember4 0x618250)
//              and size (GetData -> CMemoryBlock::Size 0x601270; read first));
//              S_b, S_a erased and released. The game list +0x804: bare
//              resize 0x44d4e0 (0), length 0 (its find through slot 3 is dead
//              code: the length was just set to 0), insertAt 0x4591f0 (0, &G).
//              An empty string S_c (_Tidy(0), assign("", 0) 0x4021c0, then
//              = string(that, 0, npos)); ChangeState 0x4520e0 (5, a new
//              CGroup(), &S_c); that group and S_c destroyed; +0x821 = 0,
//              +0x820 = 1; G (~CGroup) and the description (~CLMGeneric
//              0x602190) destroyed. Caller: CNetThread 0x461872.
// The strings' allocator bytes are uninitialized frame bytes in the
// original (they never leave the frame).

namespace s3re::game::ui {

namespace {

namespace hostcallee {
S3RE_CODE_CONSTANT std::uint32_t kDescription = S3RE_CODE(0x004504e0, CLMGameDescription_Construct);     // CLMGameDescription(name, a, b, c)
S3RE_CODE_CONSTANT std::uint32_t kGroupAssign = S3RE_CODE(0x005db590, LobbyClient_CGroup_Assign);     // CGroup::operator=
S3RE_CODE_CONSTANT std::uint32_t kSetOptionMask = S3RE_CODE(0x00457030, CLobbyManager_SetOptionMask);   // CLobbyManager::SetOptionMask
S3RE_CODE_CONSTANT std::uint32_t kGroupIndex = S3RE_CODE(0x0044d600, LobbyGroupVector_FixIndex);      // WCValOrderedVector<CGroup>::base_index_check
S3RE_CODE_CONSTANT std::uint32_t kThrowAssert = S3RE_CODE(0x006119b0, Win32_ThrowAssertmentFailed);     // Win32::ThrowAssertmentFailed
S3RE_CODE_CONSTANT std::uint32_t kGetData = S3RE_CODE(0x00602580, Lobby_CLMGeneric_GetData);         // Lobby::CLMGeneric::GetData
S3RE_CODE_CONSTANT std::uint32_t kBlockSize = S3RE_CODE(0x00601270, Lobby_MemoryBlock_Size);       // Lobby::CMemoryBlock::Size
S3RE_CODE_CONSTANT std::uint32_t kGetMember4 = S3RE_CODE(0x00618250, Folded_GetMember4);      // Folded_GetMember4
S3RE_CODE_CONSTANT std::uint32_t kBareResize = S3RE_CODE(0x0044d4e0, LobbyGroupVector_BareResize);      // WCValVector<CGroup>::bare_resize
S3RE_CODE_CONSTANT std::uint32_t kInsertAt = S3RE_CODE(0x004591f0, LobbyGroupVector_InsertAt);        // WCValOrderedVector<CGroup>::insertAt
S3RE_CODE_CONSTANT std::uint32_t kDescriptionDestroy = S3RE_CODE(0x00602190, Lobby_CLMGeneric_Destroy);  // Lobby::CLMGeneric::~CLMGeneric
}  // namespace hostcallee

constexpr std::uint32_t kState = 0xc;
constexpr std::uint32_t kChatGroup = 0x490;     // CGroup (state 3)
constexpr std::uint32_t kZoneGroups = 0x6c8;    // WCValOrderedVector<CGroup> (state 4)
constexpr std::uint32_t kGames = 0x804;         // WCValOrderedVector<CGroup>
constexpr std::uint32_t kGamesLength = kGames + 0x14;
constexpr std::uint32_t kVectorData = 8;
constexpr std::uint32_t kGameFlagA = 0x820;     // byte
constexpr std::uint32_t kGameFlagB = 0x821;     // byte
constexpr std::uint32_t kStateZoneChat = 3;
constexpr std::uint32_t kStateZoneList = 4;
constexpr std::uint32_t kStateHosting = 5;
constexpr std::int32_t kInvalidZoneLine = 740;
constexpr std::uint32_t kHostFlags = 0x840401;  // raw-ok: flag bits, not an offset
constexpr std::uint32_t kDescriptionBytes = 0x44;

Dword CallThis0(std::uint32_t f, const void* self) {
    return reinterpret_cast<Dword(__fastcall*)(const void*, void*)>(f)(self, nullptr);
}
Dword CallThis1(std::uint32_t f, const void* self, Dword a) {
    return reinterpret_cast<Dword(__fastcall*)(const void*, void*, Dword)>(f)(self, nullptr, a);
}
Dword CallThis2(std::uint32_t f, const void* self, Dword a, Dword b) {
    return reinterpret_cast<Dword(__fastcall*)(const void*, void*, Dword, Dword)>(f)(self, nullptr, a, b);
}

struct HostFrame {
    alignas(4) std::uint8_t description[kDescriptionBytes];
    alignas(4) std::uint8_t group[kGroupBytes];
    alignas(4) std::uint8_t newGroup[kGroupBytes];
    msvc6::String a;
    msvc6::String b;
};

// s = "" through string(string(""), 0, npos) after _Tidy(0) (0x45486c..0x4548f9).
void EmptyThroughTemporaries(msvc6::String* s) {
    const std::uint8_t allocator = 0;  // an uninitialized frame byte in the original
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
    const char* empty = texts::kEmpty.c_str();
    if (empty != nullptr) {
        msvc6::String whole;
        msvc6::String_FromText(&whole, nullptr, empty, &allocator);
        msvc6::String part;
        msvc6::String_FromSubstr(&part, nullptr, &whole, 0, kAllChars, &allocator);
        msvc6::String_AssignSubstr(s, nullptr, &part, 0, g_stringNpos.get());
        msvc6::String_Tidy(&part, nullptr, 1);
        msvc6::String_Tidy(&whole, nullptr, 1);
    }
}

void HostGameSteps(HostFrame* frame, std::uint8_t* self, const Dword* args, volatile int* stage) {
    reinterpret_cast<Dword(__fastcall*)(void*, void*, Dword, Dword, Dword, Dword)>(hostcallee::kDescription)(
        frame->description, nullptr, args[3], args[6], args[5], args[7] != 0 ? 1u : 0u);
    *stage = 0;
    CallThis0(callee::kGroupDefault, frame->group);
    *stage = 1;
    switch (Field<Dword>(self, kState)) {
    case kStateZoneChat:
        CallThis1(hostcallee::kGroupAssign, frame->group, Addr(self + kChatGroup));
        break;
    case kStateZoneList: {
        CallThis1(hostcallee::kSetOptionMask, self, args[0]);
        const Dword index = CallThis1(hostcallee::kGroupIndex, self + kZoneGroups, 0);
        const Dword data = Field<Dword>(self, kZoneGroups + kVectorData);
        CallThis1(hostcallee::kGroupAssign, frame->group, data + index * kGroupBytes);
        break;
    }
    default:
        reinterpret_cast<Dword(__fastcall*)(const char*, const char*, std::int32_t)>(hostcallee::kThrowAssert)(
            texts::kInvalidZoneCapital.c_str(), texts::kLobbyManagerFile.c_str(), kInvalidZoneLine);
        break;
    }
    const Dword hostFlag = static_cast<std::uint8_t>(args[8]) != 0 ? 1u : 0u;
    EmptyThroughTemporaries(&frame->a);
    EmptyThroughTemporaries(&frame->b);
    const Dword size = CallThis0(hostcallee::kBlockSize,
                                 reinterpret_cast<void*>(CallThis0(hostcallee::kGetData, frame->description)));
    const Dword data = CallThis0(hostcallee::kGetMember4,
                                 reinterpret_cast<void*>(CallThis0(hostcallee::kGetData, frame->description)));
    reinterpret_cast<Dword(__fastcall*)(Dword, void*, Dword, Dword, Dword, Dword, Dword, Dword, Dword, Dword, Dword,
                                        Dword, Dword, Dword, Dword, Dword)>(callee::kCreateGameGroup)(
        Field<Dword>(self, kClient), nullptr, Addr(frame->group), args[1], Addr(&frame->b), kHostFlags,
        Addr(&frame->a), args[4], args[2], args[7], g_buildInfo.get()[0], g_buildInfo.get()[1],
        static_cast<Dword>(g_versionNumber.get()), hostFlag, data, size);
    EraseAndTidy(&frame->b);
    EraseAndTidy(&frame->a);
    // 0x454a68: the game list emptied, the group inserted at 0.
    CallThis1(hostcallee::kBareResize, self + kGames, 0);
    Field<Dword>(self, kGamesLength) = 0;
    CallThis2(hostcallee::kInsertAt, self + kGames, 0, Addr(frame->group));
    // 0x454aad: S_c = "" (assign("", 0), then a copy through a temporary).
    msvc6::String* c = &frame->a;
    const std::uint8_t allocator = 0;  // an uninitialized frame byte in the original
    c->allocator = allocator;
    msvc6::String_Tidy(c, nullptr, 0);
    const char* empty = texts::kEmpty.c_str();
    if (empty != nullptr) {
        msvc6::String text;
        text.allocator = allocator;
        msvc6::String_Tidy(&text, nullptr, 0);
        msvc6::String_AssignChars(&text, nullptr, empty, static_cast<std::uint32_t>(std::strlen(empty)));
        msvc6::String part;
        msvc6::String_FromSubstr(&part, nullptr, &text, 0, kAllChars, &allocator);
        msvc6::String_AssignSubstr(c, nullptr, &part, 0, g_stringNpos.get());
        msvc6::String_Tidy(&part, nullptr, 1);
        msvc6::String_Tidy(&text, nullptr, 1);
    }
    const Dword newGroup = CallThis0(callee::kGroupDefault, frame->newGroup);
    reinterpret_cast<Dword(__fastcall*)(void*, void*, Dword, Dword, Dword)>(callee::kChangeState)(
        self, nullptr, kStateHosting, newGroup, Addr(c));
    CallThis0(callee::kGroupDestroy, frame->newGroup);
    EraseAndTidy(c);
    Field<std::uint8_t>(self, kGameFlagB) = 0;
    Field<std::uint8_t>(self, kGameFlagA) = 1;
    *stage = 0;
    CallThis0(callee::kGroupDestroy, frame->group);
    *stage = -1;
    CallThis0(hostcallee::kDescriptionDestroy, frame->description);
}

}  // namespace

// Purpose: Opens the lobby game group of a game the player hosts (with the
// game's description as its data) from a zone's chat or game list, and
// switches the lobby screen to the hosting state.
void __fastcall CLobbyManager_HostGame(std::uint8_t* self, void* /*edx*/, Dword a1, Dword a2, Dword a3, Dword a4,
                                       Dword a5, Dword a6, Dword a7, Dword a8, Dword a9) {
    const Dword args[9] = {a1, a2, a3, a4, a5, a6, a7, a8, a9};
    HostFrame frame;
    volatile int stage = -1;
    __try {
        HostGameSteps(&frame, self, args, &stage);
    } __finally {
        if (AbnormalTermination()) {
            // The EH map's states 1 and 0 (only the ASSERT throws).
            if (stage >= 1) {
                CallThis0(callee::kGroupDestroy, frame.group);
            }
            if (stage >= 0) {
                CallThis0(hostcallee::kDescriptionDestroy, frame.description);
            }
        }
    }
}

using HostGameFn = void(__fastcall*)(std::uint8_t* self, void* edx, Dword a1, Dword a2, Dword a3, Dword a4, Dword a5,
                                     Dword a6, Dword a7, Dword a8, Dword a9);
S3RE_HOOK(0x00454780, CLobbyManager_HostGame, HostGameFn, Original_CLobbyManager_HostGame, CLobbyManager_HostGame);

namespace {

// The lobby manager at +0x400 (state 3, 4 or another). The group copies,
// the zone vector's index check, the game list's resize and insert,
// SetOptionMask, SwitchGroup, ChangeState and CreateGameGroup are fakes that
// record their arguments (groups and strings by contents); the
// description, group construction and destruction, the string code and the
// ASSERT run. The description's name (a4) is a string at +0x100.
Dword __fastcall FakeSetOptionMask(void* self, void*, Dword mask) {
    Recorded().insert(Recorded().end(), {0x5e70u, test::scene::Norm(test::scene::Address(self)), mask});
    return 0;
}

Dword __fastcall FakeGroupIndex(void* self, void*, Dword index) {
    Recorded().insert(Recorded().end(), {0x1d3u, test::scene::Norm(test::scene::Address(self)), index});
    return 2;
}

Dword __fastcall FakeGroupAssign(void* self, void*, Dword source) {
    Recorded().insert(Recorded().end(), {0xa551u, test::scene::Norm(test::scene::Address(self)),
                                         test::scene::Norm(source)});
    return test::scene::Address(self);
}

Dword __fastcall FakeBareResize(void* self, void*, Dword count) {
    Recorded().insert(Recorded().end(), {0xb4eu, test::scene::Norm(test::scene::Address(self)), count});
    return 1;
}

Dword __fastcall FakeInsertAt(void* self, void*, Dword index, Dword element) {
    Recorded().insert(Recorded().end(), {0x125e47u, test::scene::Norm(test::scene::Address(self)), index});
    RecordGroup(element);
    return 1;
}

void HostScene(test::Rng& rng) {
    test::scene::PutRandomString(rng, kName, 0x200);
    const Dword states[] = {kStateZoneChat, kStateZoneList, kStateZoneChat, kStateZoneList, rng.Below(8)};
    test::scene::Put32(kThis + kState, states[rng.Below(5)]);
}

bool SameRecorded(test::Context& ctx, const std::vector<Dword>& a, const std::vector<Dword>& b) {
    if (S3RE_EXPECT(a == b)) {
        return true;
    }
    for (std::size_t k = 0; k < a.size() && k < b.size(); ++k) {
        if (a[k] != b[k]) {
            ctx.Fail(__FILE__, __LINE__, "  recorded word %u: %08x / %08x (sizes %u / %u)", static_cast<unsigned>(k),
                     a[k], b[k], static_cast<unsigned>(a.size()), static_cast<unsigned>(b.size()));
            break;
        }
    }
    return false;
}

int CompareHostGame(test::Context& ctx, HostGameFn ours, int cases) {
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    test::PatchJump(callee::kSwitchGroup, reinterpret_cast<const void*>(&FakeSwitchGroup));
    test::PatchJump(callee::kChangeState, reinterpret_cast<const void*>(&FakeChangeState));
    test::PatchJump(callee::kCreateGameGroup, reinterpret_cast<const void*>(&FakeCreateGameGroup));
    test::PatchJump(hostcallee::kSetOptionMask, reinterpret_cast<const void*>(&FakeSetOptionMask));
    test::PatchJump(hostcallee::kGroupIndex, reinterpret_cast<const void*>(&FakeGroupIndex));
    test::PatchJump(hostcallee::kGroupAssign, reinterpret_cast<const void*>(&FakeGroupAssign));
    test::PatchJump(hostcallee::kBareResize, reinterpret_cast<const void*>(&FakeBareResize));
    test::PatchJump(hostcallee::kInsertAt, reinterpret_cast<const void*>(&FakeInsertAt));
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        HostScene(rng);
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        Dword args[9];
        for (Dword& a : args) {
            a = rng.Chance(1, 3) ? rng.Below(2) : rng.Next32();
        }
        args[3] = test::scene::SceneAt(kName);
        std::vector<Dword> recorded[2];
        const auto run = [&](HostGameFn f, std::vector<Dword>* out) {
            Recorded().clear();
            test::scene::Result result = test::scene::Run(initial.data(), options, [&] {
                f(test::scene::ScenePtr(kThis), nullptr, args[0], args[1], args[2], args[3], args[4], args[5],
                  args[6], args[7], args[8]);
                return 0u;
            });
            *out = Recorded();
            return result;
        };
        const test::scene::Result a = run(Original_CLobbyManager_HostGame, &recorded[0]);
        const test::scene::Result b = run(ours, &recorded[1]);
        bool same = test::scene::Same(ctx, a, b, 0, "HostGame", i);
        same &= SameRecorded(ctx, recorded[0], recorded[1]);
        if (!same) {
            ++failures;
        }
    }
    test::UnpatchJump(hostcallee::kInsertAt);
    test::UnpatchJump(hostcallee::kBareResize);
    test::UnpatchJump(hostcallee::kGroupAssign);
    test::UnpatchJump(hostcallee::kGroupIndex);
    test::UnpatchJump(hostcallee::kSetOptionMask);
    test::UnpatchJump(callee::kCreateGameGroup);
    test::UnpatchJump(callee::kChangeState);
    test::UnpatchJump(callee::kSwitchGroup);
    return failures;
}

// Wrong: the hosting flag is not passed on.
void __fastcall WrongHostGame(std::uint8_t* self, void*, Dword a1, Dword a2, Dword a3, Dword a4, Dword a5, Dword a6,
                              Dword a7, Dword a8, Dword /*a9*/) {
    CLobbyManager_HostGame(self, nullptr, a1, a2, a3, a4, a5, a6, a7, a8, 0);
}

}  // namespace

S3RE_TEST(LobbyHostGame_MatchOriginal) {
    CompareHostGame(ctx, &CLobbyManager_HostGame, 1500);
}

S3RE_TEST(LobbyHostGame_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareHostGame(probe, &WrongHostGame, 300) > 0);
}

}  // namespace s3re::game::ui
