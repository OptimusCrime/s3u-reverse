// LobbyClient::priv::CLobbySession::CreateGroup (0x005cab50; Dirk\lobbyclient.cpp;
// r20-part5): (group, parent) ret 8, both objects whose id is their +4
// (Folded_GetMember4 0x618250).
//
// Under the session's lock (Win32::CLock 0x60da00 on +0x4c, a local); unless
// IsConnectionLost (0x5cb7d0, AL; then only ~CLock):
// - three "" strings, each _Tidy(false) and assigned through two
//   temporaries (the first one's first temporary by _Tidy(false) +
//   assign(text, strlen), the others' by string(text));
// - a local Lobby::CGroupInfo (0x5e2d20; a CAddress with a host string at
//   +0x14, then 0x14 bytes);
// - Lobby::CLMAddGroupToGroup (0x5e2d60) in a local, with (id of group, id
//   of parent (read first), third string, second, first, 0, 0, &info), sent
//   by the connection (+0x54: CLobbyProtocol::SendMessage 0x606ff0 (+0x58,
//   message, 0)) and destroyed (~CLMGeneric 0x602190);
// - the info's host string, then the third, second and first strings
//   erased and _Tidy(true) (inline); ~CLock. EAX: ~CLock's.
// Unwinding (EH map 0x6843e8) by stage: the message by 0x434680, the info
// by 0x455170, the strings, the lock.
//
// Known difference (uninitialized stack data): the strings' and
// temporaries' allocator bytes are uninitialized frame bytes in the
// original, 0 in ours; the message's constructor only reads the texts.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "game/net/lobby_group_access.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
// The destructors pushed on the unwind stack here.
namespace s3re::game {
void __fastcall DestroyStringMember14_455170(s3re::game::lobby::GroupRecord* self, void*);  // 0x455170
}  // namespace s3re::game
namespace s3re::game::lobby {
struct GroupRecord;
}  // namespace s3re::game::lobby

namespace s3re::game {
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMAddGroupToGroup_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t a, std::uint32_t b, const s3re::msvc6::String* text1, const s3re::msvc6::String* text2, const s3re::msvc6::String* text3, std::uint32_t flags, std::uint32_t d, const s3re::game::lobby::GroupRecord* group);  // 0x5e2d60
}  // namespace s3re::game
namespace s3re::game::framework {
struct CLMGeneric;
}  // namespace s3re::game::framework
namespace s3re::game::lobby {
struct GroupRecord;
}  // namespace s3re::game::lobby
namespace s3re::msvc6 {
struct String;
}  // namespace s3re::msvc6

namespace s3re::game {
std::uint32_t __fastcall LobbyClient_CLobbySession_IsConnectionLost(lobby::LobbySession* self,
                                                                    void*);  // game/net/lobby_client_records.cpp
s3re::game::lobby::GroupRecord* __fastcall Lobby_CGroupInfo_Construct(s3re::game::lobby::GroupRecord* self, void*);              // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);               // game/framework/folded_getters.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendMessage(
    lobby_protocol::LobbyProtocol* self, void*, s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMGeneric* message,
    std::uint32_t direct);                                             // game/net/protocol_send_message.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using namespace lobby_frames;
using lobby::LobbySession;

constexpr std::uintptr_t kLockConstruct = 0x0060da00;     // Win32::CLock::CLock(section)
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);       // Win32::CLock::~CLock
constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;  // CLobbySession::IsConnectionLost (AL)
constexpr std::uintptr_t kInfoConstruct = 0x005e2d20;     // Lobby::CGroupInfo::CGroupInfo
S3RE_CODE_CONSTANT std::uintptr_t kInfoDestroy = S3RE_CODE(0x00455170, DestroyStringMember14_455170);       // ~CGroupInfo (the EH map's)
S3RE_CODE_CONSTANT std::uintptr_t kAddGroupConstruct = S3RE_CODE(0x005e2d60, Lobby_CLMAddGroupToGroup_Construct);  // Lobby::CLMAddGroupToGroup (8 arguments)
S3RE_CODE_CONSTANT std::uintptr_t kMessageUnwind = S3RE_CODE(0x00434680, JmpThunk_434680);     // the message's destructor (the EH map's)
constexpr std::uintptr_t kMessageDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kSendMessage = 0x00606ff0;       // Lobby::CLobbyProtocol::SendMessage

constexpr std::uint32_t kInfoHostOffset = 0x14;

constexpr StringRecipe kFirstRecipe{Make::TidyThenTemps, FirstTemp::TidyAssign};
constexpr StringRecipe kOtherRecipe{Make::TidyThenTemps, FirstTemp::FromText};

// A finished string (top entry, ~string) erased and freed inline.
void EraseAndFree(Cleanups& c, String* s) {
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    s->Erase(0, Npos());
    c.Pop();
    s->Tidy(1);
}

}  // namespace

using CreateGroupFn = std::uint32_t(__fastcall*)(LobbySession* self, void* edx, std::uint32_t group,
                                                 std::uint32_t parent);

void __fastcall LobbyClient_CLobbySession_CreateGroup(LobbySession* self, void* edx, const s3re::game::lobby::Group* group,
                                                               const s3re::game::lobby::Group* parent);

S3RE_HOOK(0x005cab50, LobbyClient_CLobbySession_CreateGroup, decltype(&LobbyClient_CLobbySession_CreateGroup), Original_LobbyClient_CLobbySession_CreateGroup,
          LobbyClient_CLobbySession_CreateGroup);

// Purpose: asks the lobby server to add a group (probably a new game or
// chat room) to a parent group.
void __fastcall LobbyClient_CLobbySession_CreateGroup(LobbySession* self, void* /*edx*/, const s3re::game::lobby::Group* group,
                                                               const s3re::game::lobby::Group* parent) {
    Cleanups c;
    framework::CLock lock{};
    String first{};
    String second{};
    String third{};
    lobby::GroupRecord info{};
    msvc6::ObjectBytes<framework::CLMGeneric> message{};
    Guarded(c, [&] {
        lock.Lock(self->lock);
        c.Push(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
        if (static_cast<std::uint8_t>(
                self->IsConnectionLost()) != 0) {
            c.Pop();
            lock.Unlock();
            return;
        }
        const char* const empty = texts::kEmpty.c_str();
        BuildString(c, &first, empty, kFirstRecipe);
        BuildString(c, &second, empty, kOtherRecipe);
        BuildString(c, &third, empty, kOtherRecipe);
        const lobby::GroupRecord* const madeInfo = info.ConstructInfo();
        c.Push(S3RE_CALL(kInfoDestroy, DestroyStringMember14_455170), &info);
        const std::uint32_t parentId = parent->GetId();
        const std::uint32_t groupId = group->GetId();
        framework::CLMGeneric* const made = S3RE_CALL(0x005e2d60, Lobby_CLMAddGroupToGroup_Construct)(
            message.get(), nullptr, groupId, parentId, &third, &second, &first, 0, 0, madeInfo);
        c.Push(MessageUnwind(), message.get());
        self->connection->SendMessage(self->server, made, 0);
        c.Pop();
        message->Destroy();
        c.Pop();
        String* const host = &info.address->host;
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), host);
        EraseAndFree(c, host);
        EraseAndFree(c, &third);
        EraseAndFree(c, &second);
        EraseAndFree(c, &first);
        c.Pop();
        lock.Unlock();
    });
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a random session in the scene kit's scene; group and parent
// objects over the scene (their ids read for real); stubs for the lock,
// IsConnectionLost (lost one time in eight), the info (a random host
// string over a scene buffer), the message's constructor and destructors,
// SendMessage. The string members run for real. Any stub may throw (one
// throw per run). Compared: EAX, the exception, the stub calls, the heap
// log and arena, the scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

void InstallStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    stubs.Install<1, kLockConstruct>(plain);
    stubs.Install<0, kLockDestroy>(plain);
    stubs.Install<0, kIsConnectionLost>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return (rng.Next32() & ~0xFFu) | (rng.Chance(1, 8) ? 1u + rng.Below(255) : 0u);
    });
    stubs.Install<0, kInfoConstruct>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        const std::uint32_t info = Address(w) + s;
        PutRandomString(static_cast<String*>(Pointer(info + kInfoHostOffset)), 0x3200);
        return info;
    });
    stubs.Install<0, kInfoDestroy>(plain);
    stubs.Install<8, kAddGroupConstruct>(plain);
    stubs.Install<0, kMessageUnwind>(plain);
    stubs.Install<0, kMessageDestroy>(plain);
    stubs.Install<3, kSendMessage>(plain);
}

void Compare(test::Context& ctx, CreateGroupFn original, CreateGroupFn ours, int cases) {
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(14) : 0;
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        auto run = [&](CreateGroupFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return f(reinterpret_cast<LobbySession*>(test::scene::ScenePtr(0)), nullptr,
                         test::scene::SceneAt(0x2000), test::scene::SceneAt(0x2100));
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "create group", i)) {
            return;
        }
    }
}

// Wrong: group and parent swapped.
std::uint32_t __fastcall WrongCreateGroup(LobbySession* self, void* edx, std::uint32_t group, std::uint32_t parent) {
    LobbyClient_CLobbySession_CreateGroup(self, edx, reinterpret_cast<lobby::Group*>(parent), reinterpret_cast<lobby::Group*>(group));
    return 0;
}

}  // namespace

S3RE_TEST(LobbyCreateGroup_MatchOriginal) {
    Compare(ctx, test::AnyFunction(Original_LobbyClient_CLobbySession_CreateGroup), test::AnyFunction(&LobbyClient_CLobbySession_CreateGroup), 3000);
}

S3RE_TEST(LobbyCreateGroup_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, test::AnyFunction(Original_LobbyClient_CLobbySession_CreateGroup), &WrongCreateGroup, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
