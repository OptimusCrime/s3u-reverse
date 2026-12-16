// LobbyClient::CLobbyClient::~CLobbyClient (0x005dca40; Dirk\lobbyclient.cpp;
// the layout in lobby_client_construct.cpp). thiscall, no arguments.
//   The vtable 0x65d284; with a session (+4): Logout (0x5dd380), then, if
//   the session is still set, its deleting destructor (vtable slot 1, flag
//   1). The strings from +0xa0 down: +0xa0 and +0x90 erased (0x407b10 (0,
//   npos)) and freed by _Tidy(true) (0x402170); +0x80 and +0x6c erased and
//   freed inline. The vectors from +0x40 down, each after storing its bare
//   base's vtable: +0x40 (0x65d28c, ~ 0x5deb60), +0x24 (0x65d1d8, ~
//   0x5dff70), +8 (0x65d28c, ~ 0x5deb60). Then ~Win32::CObject (0x610330),
//   which leaves EAX alone: EAX is the last vector destructor's.
// Unwinding (0x64bb3e): the remaining members on a throw (none of these
// calls throws in practice); ours has none.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void __fastcall Win32_CObject_Destroy(void* self, void*);                     // game/framework/win32_classes.cpp
}  // namespace s3re::game

namespace s3re::game {

using msvc6::String;

namespace {

#pragma pack(push, 1)
struct LobbyClientParts {
    std::uint32_t vtable;          // +0x00
    std::uint32_t session;         // +0x04 LobbyClient::priv::CLobbySession*
    std::uint8_t addresses[0x1c];  // +0x08
    std::uint8_t servers[0x1c];    // +0x24
    std::uint8_t vector40[0x1c];   // +0x40
    std::uint32_t guid[4];         // +0x5c
    String text6c;                 // +0x6c
    std::uint32_t unk7c;           // +0x7c
    String text80;                 // +0x80
    String text90;                 // +0x90
    String textA0;                 // +0xa0
};
#pragma pack(pop)
static_assert(offsetof(LobbyClientParts, textA0) == 0xa0);

constexpr std::uintptr_t kLogout = 0x005dd380;               // CLobbyClient::Logout
S3RE_CODE_CONSTANT std::uintptr_t kAddressVectorDestroy = S3RE_CODE(0x005deb60, ElementVectorDestructor_5deb60);  // ~WCBareVectorBase<CSocketAddress>
S3RE_CODE_CONSTANT std::uintptr_t kServerVectorDestroy = S3RE_CODE(0x005dff70, ElementVectorDestructor_5dff70);   // ~WCBareVectorBase<CLobbyServer>
constexpr std::uintptr_t kObjectDestroy = 0x00610330;         // Win32::CObject::~CObject
constexpr std::uint32_t kDeletingDestructorSlot = 1;
constexpr std::uint32_t kDeleteFlag = 1;

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);

std::uint32_t CallThis(std::uintptr_t address, void* self) { return reinterpret_cast<ThisFn>(address)(self, nullptr); }

std::uint32_t DestroyVector(void* vector, std::uint32_t baseVtable, std::uintptr_t destructor) {
    *static_cast<std::uint32_t*>(vector) = baseVtable;
    return CallThis(destructor, vector);
}

}  // namespace

using LobbyClientDestroyFn = std::uint32_t(__fastcall*)(s3re::game::lobby::LobbyClient* self, void* edx);
std::uint32_t __fastcall LobbyClient_CLobbyClient_Destroy(s3re::game::lobby::LobbyClient* self, void* edx);
S3RE_HOOK(0x005dca40, LobbyClient_CLobbyClient_Destroy, LobbyClientDestroyFn, Original_LobbyClient_CLobbyClient_Destroy,
          LobbyClient_CLobbyClient_Destroy);

// Purpose: tears the lobby client down: logs out and deletes the session,
// then frees its texts and lists.
std::uint32_t __fastcall LobbyClient_CLobbyClient_Destroy(s3re::game::lobby::LobbyClient* self, void* /*edx*/) {
    auto* const c = reinterpret_cast<LobbyClientParts*>(self);
    c->vtable = vtables::kCLobbyClient;
    if (c->session != 0) {
        self->Logout();
        if (c->session != 0) {
            using DeleteFn = void*(__fastcall*)(std::uint32_t session, void* edx, std::uint32_t flags);
            const auto* const vtable = reinterpret_cast<const DeleteFn*>(
                static_cast<std::uintptr_t>(*reinterpret_cast<const std::uint32_t*>(
                    static_cast<std::uintptr_t>(c->session))));
            vtable[kDeletingDestructorSlot](c->session, nullptr, kDeleteFlag);
        }
    }
    for (String* text : {&c->textA0, &c->text90}) {
        msvc6::String_Erase(text, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(text, nullptr, 1);
    }
    for (String* text : {&c->text80, &c->text6c}) {
        msvc6::String_Erase(text, nullptr, 0, msvc6::detail::Npos());
        msvc6::detail::TidyFreeReturningEax(text);
    }
    DestroyVector(c->vector40, vtables::kWCVectorBase_CSocketAddress, kAddressVectorDestroy);
    DestroyVector(c->servers, vtables::kWCVectorBase_CLobbyServer, kServerVectorDestroy);
    const std::uint32_t eax = DestroyVector(c->addresses, vtables::kWCVectorBase_CSocketAddress, kAddressVectorDestroy);
    S3RE_CALL(kObjectDestroy, Win32_CObject_Destroy)(self, nullptr);  // (leaves EAX unchanged)
    return eax;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Test (scene kit): the object at scene 0 (random bytes) with random
// strings, the three vectors empty with a block in the scene or none, the
// session null or a fake thiscall object (its slots recorded); Logout a
// recording stub that sometimes clears the session. Compared: the scene, the heap calls, the stub and fake-object calls.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kSessionAt = 0x300;

int CompareDestroy(test::Context& ctx, LobbyClientDestroyFn fn, int cases) {
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(kDeletingDestructorSlot * 4, 1);
    state.thisResult = [](int, std::uint32_t, std::uint32_t*) { return test::scene::Current().rng.Next32(); };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int n = 0; n < cases && failures < 3; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(state.scene, test::scene::kSceneBytes);
        auto* const c = reinterpret_cast<LobbyClientParts*>(state.scene);
        test::scene::PutRandomString(rng, offsetof(LobbyClientParts, text6c), 0x1000);
        test::scene::PutRandomString(rng, offsetof(LobbyClientParts, text80), 0x1100);
        test::scene::PutRandomString(rng, offsetof(LobbyClientParts, text90), 0x1200);
        test::scene::PutRandomString(rng, offsetof(LobbyClientParts, textA0), 0x1300);
        for (std::uint8_t* vector : {c->addresses, c->servers, c->vector40}) {
            const std::uint32_t data = rng.Chance(1, 3) ? 0 : test::scene::SceneAt(0x1800 + rng.Below(8) * 0x40);
            std::memcpy(vector + 8, &data, 4);
            const std::uint32_t zero = 0;
            std::memcpy(vector + 0x10, &zero, 4);  // filled
        }
        const bool session = rng.Chance(2, 3);
        c->session = session ? test::scene::SceneAt(kSessionAt) : 0;
        test::scene::Put32(kSessionAt, test::scene::ThisVtableAddress());
        const bool clears = rng.Chance(1, 3);
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        const auto run = [&](LobbyClientDestroyFn f) {
            test::CalleeStubs stubs;
            stubs.Install<0, kLogout>([clears](CGameData*, std::uint32_t self, const std::uint32_t*) {
                if (clears) {
                    test::scene::Put32(self + offsetof(LobbyClientParts, session), 0);
                }
                return 0u;
            });
            return test::scene::Run(initial.data(), options, [&] { return f(test::AnyPointer(test::scene::ScenePtr(0)), nullptr); },
                                    &stubs);
        };
        const test::scene::Result a = run(Original_LobbyClient_CLobbyClient_Destroy);
        const test::scene::Result b = run(fn);
        // EAX not compared here: in-process the original's ~CObject call runs
        // our Win32_CObject_Destroy, which returns `this` instead of leaving
        // EAX alone (the emulator spec runs the original bytes and compares
        // EAX).
        if (!test::scene::Same(ctx, a, b, 0, "~CLobbyClient", n)) {
            ++failures;
        }
    }
    state.thisResult = nullptr;
    return failures;
}

// Wrong: the session's destructor not called.
std::uint32_t __fastcall WrongDestroy(s3re::game::lobby::LobbyClient* self, void* edx) {
    reinterpret_cast<LobbyClientParts*>(self)->session = 0;
    return LobbyClient_CLobbyClient_Destroy(self, edx);
}

}  // namespace

S3RE_TEST(LobbyClientDestroy_MatchOriginal) {
    CompareDestroy(ctx, &LobbyClient_CLobbyClient_Destroy, 600);
}

S3RE_TEST(LobbyClientDestroy_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareDestroy(probe, &WrongDestroy, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
