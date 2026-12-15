// The lobby manager's game update (Menus::priv::CLobbyManager,
// Dirk\LobbyManager.cpp; r18-part2). Thiscall; field map in
// lobby_manager_members.cpp and re/ui_classes.md.
//
//   0x00454db0 CLobbyManager::UpdateGameGroup (name, value, b, a, c) ret 0x14.
//              Called by CGameLaunchDialog::OnRemovePlayerCell 0x48c8b0 and
//              OnCloseSlotCell 0x48cfd0. EAX: no caller uses it.
//              - a local CLMGameDescription(name, a, b, c) (0x4504e0; the
//                arguments 1, 4, 3, 5 in that order);
//              - three empty local strings, each built from "" (0x7a7868)
//                through two temporaries (0x4021c0 / 0x407a50, then
//                0x4078a0 and assign 0x401d60; all empty, no allocations);
//              - a local CGroupInfo (0x5e2d20);
//              - client (+4)->UpdateGroup (0x5dd5d0)(game group +0x6e8, 0x50,
//                &text3, &text2, &text1, 0, value, &info,
//                GetMember4 (0x618250) of the description's data,
//                the data's Size (0x601270)) with the data from
//                CLMGeneric::GetData (0x602580; Size's first);
//              - the CGroupInfo's host name (+0x14) erased (0x407b10) and
//                freed, the three strings erased and freed in reverse order,
//                then ~CLMGeneric (0x602190) of the description.
//              Unwind states 0..0x11 (0x6384da).
//
// The local strings' allocator bytes come from uninitialized bytes of the
// original's frame ([esp+0fh]..[esp+13h]); they are freed before the function
// returns and the bytes are never read, so ours uses 0
// (docs/reimplementation_notes.md, allocator bytes (b)). UpdateGroup gets
// the strings' addresses; the test records their contents without the
// allocator byte.

#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {

namespace {

namespace gu {
constexpr std::int32_t kClient = 0x4;
constexpr std::int32_t kGameGroup = 0x6e8;  // CGroup: the game (state 5)
constexpr std::uint32_t kGameUpdateKind = 0x50;  // UpdateGroup's second argument

S3RE_CODE_CONSTANT std::uint32_t kDescriptionConstruct = S3RE_CODE(0x004504e0, CLMGameDescription_Construct);  // CLMGameDescription(name, a, b, c)
S3RE_CODE_CONSTANT std::uint32_t kGroupInfoConstruct = S3RE_CODE(0x005e2d20, Lobby_CGroupInfo_Construct);    // Lobby::CGroupInfo::CGroupInfo
S3RE_CODE_CONSTANT std::uint32_t kGetData = S3RE_CODE(0x00602580, Lobby_CLMGeneric_GetData);               // Lobby::CLMGeneric::GetData
S3RE_CODE_CONSTANT std::uint32_t kBlockSize = S3RE_CODE(0x00601270, Lobby_MemoryBlock_Size);             // Lobby::CMemoryBlock::Size
S3RE_CODE_CONSTANT std::uint32_t kGetMember4 = S3RE_CODE(0x00618250, Folded_GetMember4);            // Folded_GetMember4
S3RE_CODE_CONSTANT std::uint32_t kUpdateGroup = S3RE_CODE(0x005dd5d0, LobbyClient_CLobbyClient_UpdateGroup);           // CLobbyClient::UpdateGroup (10 args)
S3RE_CODE_CONSTANT std::uint32_t kGenericDestroy = S3RE_CODE(0x00602190, Lobby_CLMGeneric_Destroy);        // Lobby::CLMGeneric::~CLMGeneric
constexpr std::int32_t kInfoHostName = 0x14;                 // CGroupInfo: CSocketAddress's host name
constexpr std::size_t kDescriptionBytes = 0x14;              // the original's local (0x58..0x6c)
constexpr std::size_t kGroupInfoBytes = 0x40;
}  // namespace gu

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: lobby manager fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

std::uintptr_t Address(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

}  // namespace

// Purpose: Sends the lobby server an update of the hosted game's group with
// a new game description (after a player was removed or a slot closed in
// the game launch dialog).
std::uint32_t __fastcall CLobbyManager_UpdateGameGroup(CLobbyManager* self, void*, std::uint32_t name,
                                                       std::uint32_t value, std::uint32_t b, std::uint32_t a,
                                                       std::uint32_t c) {
    alignas(4) std::uint8_t description[gu::kDescriptionBytes];
    CallThis(gu::kDescriptionConstruct, Address(description), name, a, b, c);
    // 0x454df9..0x455000: three empty texts (from "" through temporaries).
    msvc6::String texts[3];
    for (msvc6::String& text : texts) {
        text.allocator = 0;  // the original's are uninitialized frame bytes (see the header)
        msvc6::String_Tidy(&text, nullptr, 0);
    }
    alignas(4) std::uint8_t info[gu::kGroupInfoBytes];
    const std::uint32_t infoResult = CallThis(gu::kGroupInfoConstruct, Address(info));
    const std::uint32_t size =
        reinterpret_cast<framework::CMemoryBlock*>(CallThis(gu::kGetData, Address(description)))->Size();
    const std::uint32_t member4 = CallThis(gu::kGetMember4, CallThis(gu::kGetData, Address(description)));
    CallThis(gu::kUpdateGroup, static_cast<std::uintptr_t>(self->client), reinterpret_cast<std::uintptr_t>(self) + gu::kGameGroup, gu::kGameUpdateKind,
             Address(&texts[2]), Address(&texts[1]), Address(&texts[0]), 0u, value, infoResult, member4, size);
    // 0x455071..0x45512f: the info's host name, then the texts (last first).
    auto* hostName = reinterpret_cast<msvc6::String*>(info + gu::kInfoHostName);
    msvc6::String_Erase(hostName, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(hostName, nullptr, 1);
    for (int k = 2; k >= 0; --k) {
        msvc6::String_Erase(&texts[k], nullptr, 0, g_stringNpos.get());
        msvc6::String_Tidy(&texts[k], nullptr, 1);
    }
    return reinterpret_cast<framework::CLMGeneric*>(description)->Destroy();
}

using UpdateGameGroupFn = std::uint32_t(__fastcall*)(CLobbyManager* self, void* edx, std::uint32_t name,
                                                     std::uint32_t value, std::uint32_t b, std::uint32_t a,
                                                     std::uint32_t c);

S3RE_HOOK(0x00454db0, CLobbyManager_UpdateGameGroup, decltype(&CLobbyManager_UpdateGameGroup), Original_CLobbyManager_UpdateGameGroup,
          CLobbyManager_UpdateGameGroup);

#if S3RE_WITH_TESTS
// ---- tests

namespace {

using kit::kThis;

// UpdateGroup: records its ten arguments plus the three texts' pointer,
// length and capacity (not their allocator bytes, uninitialized in the
// original).
std::uint32_t __fastcall FakeUpdateGroup(std::uintptr_t self, void*, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                         std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9) {
    std::uint32_t args[19] = {a0, a1, a2, a3, a4, a5, a6, a7, a8, a9};
    std::uint32_t n = 10;
    for (const std::uint32_t text : {a2, a3, a4}) {
        const auto* string = reinterpret_cast<const msvc6::String*>(text);
        args[n++] = reinterpret_cast<std::uint32_t>(string->ptr);
        args[n++] = string->len;
        args[n++] = string->res;
    }
    // Record keeps 8 arguments: fold the rest in.
    const std::uint32_t folded[8] = {args[0], args[1], args[5], args[6], args[8], args[9],
                                     args[10] ^ args[13] ^ args[16],
                                     (args[11] | args[14] | args[17]) * 31 + (args[12] | args[15] | args[18])};
    const bool stackTexts = kit::OnStack(a2) && kit::OnStack(a3) && kit::OnStack(a4) && kit::OnStack(a7);
    kit::Record(gu::kUpdateGroup, static_cast<std::uint32_t>(self), folded, 8, /*pointees=*/false);
    return stackTexts ? 1u : 0u;
}

void NoSetup(test::Rng& rng, std::uint8_t* b) {
    kit::Put(b, kThis + gu::kClient, rng.Next32());
}

int CompareUpdateGameGroup(test::Context& ctx, UpdateGameGroupFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<gu::kDescriptionConstruct, 4>()
        .This<gu::kGetData, 0>()
        .This<gu::kBlockSize, 0>()
        .This<gu::kGetMember4, 0>()
        .This<gu::kGenericDestroy, 0>();
    test::PatchJump(gu::kUpdateGroup, reinterpret_cast<const void*>(&FakeUpdateGroup));
    auto run = [](UpdateGameGroupFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            std::uint32_t args[5];
            for (std::uint32_t& arg : args) {
                arg = r.Next32();
            }
            fn(reinterpret_cast<CLobbyManager*>(base + kThis), nullptr, args[0], args[1], args[2], args[3], args[4]);
            return 0u;  // EAX unused by the callers
        };
    };
    const bool ok =
        kit::Compare(ctx, "UpdateGameGroup", cases, NoSetup, run(Original_CLobbyManager_UpdateGameGroup), run(ours));
    test::UnpatchJump(gu::kUpdateGroup);
    return ok ? 0 : 1;
}

// Wrong: passes the texts in source order.
std::uint32_t __fastcall WrongUpdateGameGroup(CLobbyManager* self, void* edx, std::uint32_t name, std::uint32_t value,
                                              std::uint32_t b, std::uint32_t a, std::uint32_t c) {
    return CLobbyManager_UpdateGameGroup(self, edx, name, value, a, b, c);
}

}  // namespace

S3RE_TEST(LobbyManagerUpdateGameGroup_MatchOriginal) {
    CompareUpdateGameGroup(ctx, &CLobbyManager_UpdateGameGroup, 500);
}

S3RE_TEST(LobbyManagerUpdateGameGroup_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareUpdateGameGroup(probe, &WrongUpdateGameGroup, 100) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
