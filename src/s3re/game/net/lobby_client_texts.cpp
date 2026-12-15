// LobbyClient::CLobbyClient::SetTexts (0x005dce50, was Lobby_sub_5dce50;
// between Dirk\lobbyclient.cpp and Dirk\Lobby.cpp; the layout in
// lobby_client_construct.cpp). thiscall (const string& a, const string& b,
// const string& c) ret 0xC; the name is ours (its only caller is 0x43b488,
// probably the login texts).
//   +0x6c = a, +0x80 = b, +0x90 = c, each by an inlined operator= (assign(x,
//   0, npos): the self-assignment erases, a whole unshared text is shared,
//   otherwise _Grow(n, true) and a copy). EAX is what the last inlined
//   assign left (the caller ignores it); ours is void.

#include "game/net/lobby_client_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using msvc6::String;

namespace {

constexpr std::uint32_t kTextOffsets[3] = {0x6c, 0x80, 0x90};

}  // namespace

using LobbyClientSetTextsFn = void(__fastcall*)(lobby::LobbyClient* self, void* edx, const String* a, const String* b,
                                                const String* c);
void __fastcall LobbyClient_CLobbyClient_SetTexts(lobby::LobbyClient* self, void* edx, const String* a, const String* b,
                                                  const String* c);
S3RE_HOOK(0x005dce50, LobbyClient_CLobbyClient_SetTexts, decltype(&LobbyClient_CLobbyClient_SetTexts),
          Original_LobbyClient_CLobbyClient_SetTexts, LobbyClient_CLobbyClient_SetTexts);

// Purpose: stores three texts in the lobby client (probably the login
// name, password and a third login field).
void __fastcall LobbyClient_CLobbyClient_SetTexts(lobby::LobbyClient* self, void* /*edx*/, const String* a, const String* b,
                                                  const String* c) {
    auto* const base = reinterpret_cast<std::uint8_t*>(self);
    const String* const sources[3] = {a, b, c};
    for (int i = 0; i < 3; ++i) {
        msvc6::String_AssignSubstr(reinterpret_cast<String*>(base + kTextOffsets[i]), nullptr, sources[i], 0,
                                   msvc6::detail::Npos());
    }
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Test (scene kit): the object at scene 0 with random strings at +0x6c /
// +0x80 / +0x90, three random source strings at 0x200 / 0x210 / 0x220 (each
// sometimes one of the object's own, for the self-assignment); buffers
// shared, frozen or unshared. Compared: the scene and the heap and its
// calls (EAX not: the caller ignores it).
// ---------------------------------------------------------------------------

namespace {

int CompareSetTexts(test::Context& ctx, LobbyClientSetTextsFn fn, int cases) {
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int n = 0; n < cases && failures < 3; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        for (int i = 0; i < 3; ++i) {
            test::scene::PutRandomString(rng, kTextOffsets[i], 0x1000 + 0x100 * i);
            test::scene::PutRandomString(rng, 0x200 + 0x10 * i, 0x1800 + 0x100 * i);
        }
        // Shared buffers: a source sometimes points at a target's buffer.
        if (rng.Chance(1, 3)) {
            std::memcpy(test::scene::ScenePtr(0x200 + 4), test::scene::ScenePtr(kTextOffsets[0] + 4), 12);
        }
        std::uint32_t args[3];
        for (int i = 0; i < 3; ++i) {
            args[i] = rng.Chance(1, 8) ? test::scene::SceneAt(kTextOffsets[rng.Below(3)])
                                       : test::scene::SceneAt(0x200 + 0x10 * i);
        }
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const auto run = [&](LobbyClientSetTextsFn f) {
            return test::scene::Run(initial.data(), options, [&] {
                f(test::AnyPointer(test::scene::ScenePtr(0)), nullptr, reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[0])),
                  reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[1])),
                  reinterpret_cast<const String*>(static_cast<std::uintptr_t>(args[2])));
                return 0u;
            });
        };
        const test::scene::Result a = run(Original_LobbyClient_CLobbyClient_SetTexts);
        const test::scene::Result b = run(fn);
        if (!test::scene::Same(ctx, a, b, 0, "SetTexts", n)) {
            ++failures;
        }
    }
    return failures;
}

// Wrong: the third text not stored.
void __fastcall WrongSetTexts(lobby::LobbyClient* self, void* edx, const String* a, const String* b, const String* c) {
    LobbyClient_CLobbyClient_SetTexts(self, edx, a, b, reinterpret_cast<const String*>(reinterpret_cast<std::uint8_t*>(self) + 0x90));
    static_cast<void>(c);
}

}  // namespace

S3RE_TEST(LobbyClientSetTexts_MatchOriginal) {
    CompareSetTexts(ctx, &LobbyClient_CLobbyClient_SetTexts, 2000);
}

S3RE_TEST(LobbyClientSetTexts_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareSetTexts(probe, &WrongSetTexts, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
