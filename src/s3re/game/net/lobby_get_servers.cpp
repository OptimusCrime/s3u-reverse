// Lobby::CLMLobbyServerList::GetServers (0x005e1710, Dirk\Lobby.cpp;
// r20-part5): (hidden result WCValOrderedVector<CServerData>*) ret 4 on the
// lobby server list message; EAX = result. Called by
// CLobbySession::vf22_sub48 (0x5cd310), which stores the list at +0xdc.
//
// A local CServerData (two strings: the first default-constructed
// 0x407880, the second by string_empty 0x523540, whose allocator byte is
// the high byte of its own address), a local vector (0x5f3f40 (10, 5),
// vtable 0x65d0e0, +4 = 0x6a). From offset 4 while it is below GetSize ()
// (signed; nothing for a size up to 4): the first text (the address
// CheckedAt gives; null: assign("", 0)) into the first string through one
// temporary from the text (0x407a50) and assign(temp, 0, npos), the offset
// advanced by its length + 1; ASSERT(i < length) (line 99; both strings by
// _Tidy(false) + two temporaries) unless the offset is still below the
// size; the second text likewise into the second string; the pair appended
// (insertAt 0x5f40f0 (length, &pair)). The result: 0x5f3f40 (0, 0), vtable
// 0x65d0e0, assigned from the local (0x5f40b0); the local (vtable 0x65d0e0)
// destroyed by 0x5df7a0, then the second and the first string (~string).
// Unwinding (EH map 0x687be0): the pair's strings (~CServerData 0x5e1b10
// once both exist), the local vector (0x5dd9c0), the result while it is
// assigned (0x5df7a0) and, once it is finished, by 0x5dd9c0; the assertion's
// strings by stage.
//
// Allocator bytes: the name's comes from an uninitialized frame byte and
// insertAt / operator= take further bytes from the addresses of the pair
// and the local vector; ours keeps both at the original's places in a
// mirrored frame (S3RE_FRAME_THUNK, lobby_frames.h) and reads the name's
// byte where the original does, so the result is the same. Known
// difference (uninitialized stack data): the assertion strings and the
// temporaries take 0 (only ThrowDataError's copies see the former).

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The destructors pushed on the unwind stack here.
namespace s3re::game {
void __fastcall DestroyStringMembers10And00_5e1b10(s3re::game::lobby::ServerData* self, void*);  // 0x5e1b10
}  // namespace s3re::game
namespace s3re::game::lobby {
struct ServerData;
}  // namespace s3re::game::lobby
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall ElementVectorDestructor_5dd9c0(s3re::watcom::VectorBase* self, void*);  // 0x5dd9c0
}  // namespace s3re::watcom

namespace s3re::game {
msvc6::String* __fastcall String_EmptyHighByteAllocator(msvc6::String* self, void*);  // game/logic/draw_data.cpp
}  // namespace s3re::game
namespace s3re::watcom {
::s3re::watcom::VectorBase* __fastcall VectorConstructor_5f3f40(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_lobby.cpp
std::uint32_t __fastcall ServerDataVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                                   const ::s3re::game::lobby::ServerData* value);  // watcom/server_data_vector.cpp
void* __fastcall ServerDataVector_Assign(
    ::s3re::watcom::VectorBase* self, void*, const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t __fastcall ElementVectorDestructor_5df7a0(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/vectors_lobby.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using namespace lobby_frames;
using watcom::VectorBase;

using lobby::ServerData;  // Lobby::CLMLobbyServerList::CServerData
using lobby::ServerDataVector;

constexpr std::uintptr_t kStringEmpty = 0x00523540;       // std::string::string_empty
S3RE_CODE_CONSTANT std::uintptr_t kServerDataDestroy = S3RE_CODE(0x005e1b10, DestroyStringMembers10And00_5e1b10);  // ~CServerData
constexpr std::uintptr_t kServersInsertAt = 0x005f40f0;    // insertAt(index, &value)
constexpr std::uintptr_t kServersAssign = 0x005f40b0;      // operator=
S3RE_CODE_CONSTANT std::uintptr_t kServersBareDestroy = S3RE_CODE(0x005df7a0, ElementVectorDestructor_5df7a0);  // ~WCBareVectorBase<CServerData>
S3RE_CODE_CONSTANT std::uintptr_t kServersUnwind = S3RE_CODE(0x005dd9c0, ElementVectorDestructor_5dd9c0);      // the EH map's destructor

constexpr std::int32_t kListExceptions = 0x6a;  // the errors the local vector would report (WCExcept; unused)
constexpr std::uint32_t kFirstText = 4;
constexpr std::int32_t kInsideLine = 99;     // ASSERT(i < length)

constexpr StringRecipe kTidyTemps{Make::TidyThenTemps, FirstTemp::FromText};

// The text `text` into `target` (null: ""); `allocator`: the
// temporary's allocator byte.
void ReadText(Cleanups& c, String* target, const char* text, const std::uint8_t* allocator) {
    if (text == nullptr) {
        const char* const empty = texts::kEmpty.c_str();
        target->AssignChars(empty, static_cast<std::uint32_t>(std::strlen(empty)));
        return;
    }
    String temp{};
    temp.FromText(text, allocator);
    c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), &temp);
    target->AssignSubstr(&temp, 0, Npos());
    c.Pop();
    temp.Tidy(1);
}

// The original's frame (F = return address slot - 0xe4).
#pragma pack(push, 1)
struct GetServersFrame {
    std::uint8_t unk00[0x0e];
    std::uint8_t nameTempAllocator;             // +0x0e the name's temporary's
    std::uint8_t unk0f[2];
    std::uint8_t addressTempAllocator;          // +0x11 the address's temporary's
    std::uint8_t nameAllocator;                 // +0x12 the name's allocator byte (uninitialized)
    std::uint8_t unk13[0x29];
    ServerData pair;                            // +0x3c
    msvc6::ObjectBytes<ServerDataVector> list;  // +0x5c
};
#pragma pack(pop)
static_assert(offsetof(GetServersFrame, nameAllocator) == 0x12);
static_assert(sizeof(void*) != 4 || (offsetof(GetServersFrame, pair) == 0x3c && offsetof(GetServersFrame, list) == 0x5c));

}  // namespace

// The stack argument: the hidden result.
struct GetServersArgs {
    VectorBase* result;
};

VectorBase* __fastcall GetServersBody(s3re::game::framework::CLMGeneric* message, GetServersFrame* frame,
                                      const GetServersArgs* args);

#ifdef _WIN64
VectorBase* __fastcall Lobby_CLMLobbyServerList_GetServers(s3re::game::framework::CLMGeneric* message, void*,
                                                           VectorBase* result) {
    return RunInFrame(&GetServersBody, message, GetServersArgs{result});
}
#else
__declspec(naked) VectorBase* __fastcall Lobby_CLMLobbyServerList_GetServers(s3re::game::framework::CLMGeneric* /*message*/,
                                                                           void* /*edx*/, VectorBase* /*result*/)
    S3RE_FRAME_THUNK(GetServersBody, 0xe4, 4)
#endif  // _WIN64

using GetServersFn = decltype(&Lobby_CLMLobbyServerList_GetServers);
S3RE_HOOK_NAKED(0x005e1710, Lobby_CLMLobbyServerList_GetServers, GetServersFn,
                Original_Lobby_CLMLobbyServerList_GetServers,
                Lobby_CLMLobbyServerList_GetServers);

// Purpose: reads the lobby server list (pairs of texts, probably name and
// address of each server) out of the lobby server's answer to the logon.
VectorBase* __fastcall GetServersBody(s3re::game::framework::CLMGeneric* message, GetServersFrame* frame,
                                      const GetServersArgs* args) {
    ServerDataVector* const result = watcom::VectorOf<ServerDataVector>(args->result);
    ServerData& pair = frame->pair;
    ServerDataVector& list = *frame->list.get();
    Cleanups c;
    volatile std::uint32_t resultConstructed = 0;
    Guarded(c, [&] {
        c.PushIf(S3RE_CALL(kServersUnwind, watcom::ElementVectorDestructor_5dd9c0), result->Plain(),
                 &resultConstructed);
        pair.name.Default(&frame->nameAllocator);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &pair.name);
        S3RE_CALL(kStringEmpty, String_EmptyHighByteAllocator)(&pair.address, nullptr);
        c.Retarget(S3RE_CALL(kServerDataDestroy, DestroyStringMembers10And00_5e1b10));
        ::new (&list) ServerDataVector();
        c.Push(S3RE_CALL(kServersUnwind, watcom::ElementVectorDestructor_5dd9c0), list.Plain());
        list.exceptions = kListExceptions;
        std::uint32_t offset = kFirstText;
        const auto size = static_cast<std::int32_t>(MessageSize(message));
        if (size > static_cast<std::int32_t>(offset)) {
            do {
                ReadText(c, &pair.name, MessageText(message, offset), &frame->nameTempAllocator);
                offset += pair.name.len + 1;
                if (!(static_cast<std::int32_t>(offset) < size)) {
                    AssertFailed({texts::kLobbyFile.c_str(), kTidyTemps, texts::kIBelowLength.c_str(), kTidyTemps,
                                  S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), kInsideLine});
                }
                ReadText(c, &pair.address, MessageText(message, offset), &frame->addressTempAllocator);
                offset += pair.address.len + 1;
                S3RE_CALL(kServersInsertAt, watcom::ServerDataVector_InsertAt)(list.Plain(), nullptr, list.length, &pair);
            } while (static_cast<std::int32_t>(offset) < size);
        }
        ::new (result) ServerDataVector(0, 0);
        c.Push(S3RE_CALL(kServersBareDestroy, watcom::ElementVectorDestructor_5df7a0), result->Plain());
        S3RE_CALL(kServersAssign, watcom::ServerDataVector_Assign)(result->Plain(), nullptr, list.Plain());
        c.Pop();
        resultConstructed = 1;
        c.Pop();
        watcom::DestroyInPlace(&list);
        c.Retarget(S3RE_CALL(kStringDestroy, msvc6::String_Destroy));  // the name is left
        pair.address.Destroy();
        c.Pop();
        pair.name.Destroy();
    });
    return result->Plain();
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h heap; everything real): a message at scene 0x100
// whose block holds the header and 0..5 pairs of texts (an odd text count
// now and then, so the check fails; the size word sometimes 0..6 or cut;
// the block sometimes shorter, so CheckedAt throws). The stack below is
// zeroed before each run (the original's uninitialized allocator bytes
// read 0 like ours). Compared: EAX (relative), the exception, the scene,
// the heap and the logs.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kMessage = 0x100;
constexpr std::size_t kResult = 0x200;
constexpr std::size_t kBuffer = 0x400;

void Compare(test::Context& ctx, GetServersFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kResult, 0x1c);
        std::vector<std::uint8_t> bytes = {static_cast<std::uint8_t>(rng.Next32()), 0, 0, 0};
        const std::uint32_t texts = 2 * rng.Below(6) + (rng.Chance(1, 10) ? 1 : 0);
        for (std::uint32_t i = 0; i < texts; ++i) {
            const std::uint32_t length = rng.Chance(1, 5) ? 0 : rng.Below(12);
            for (std::uint32_t k = 0; k < length; ++k) {
                bytes.push_back(static_cast<std::uint8_t>(1 + rng.Below(255)));
            }
            bytes.push_back(0);
        }
        std::uint32_t size = static_cast<std::uint32_t>(bytes.size());
        if (rng.Chance(1, 10)) {
            size = rng.Below(7);
        } else if (size > 4 && rng.Chance(1, 8)) {
            size -= 1 + rng.Below(size - 4);
        }
        bytes[2] = static_cast<std::uint8_t>(size);
        bytes[3] = static_cast<std::uint8_t>(size >> 8);
        std::uint32_t used = static_cast<std::uint32_t>(bytes.size());
        if (used > 5 && rng.Chance(1, 10)) {
            used -= 1 + rng.Below(4);
        }
        std::memcpy(initial.data() + kBuffer, bytes.data(), bytes.size());
        auto run = [&](GetServersFn f) {
            return test::scene::Run(initial.data(), test::scene::RunOptions{}, [&] {
                test::scene::Put32(kMessage + 8, test::scene::SceneAt(kBuffer));
                test::scene::Put32(kMessage + 0xc, used);
                test::scene::Put32(kMessage + 0x10, used);
                test::ZeroStackBelow();
                return Address(f(reinterpret_cast<framework::CLMGeneric*>(test::scene::ScenePtr(kMessage)), nullptr,
                                 reinterpret_cast<VectorBase*>(test::scene::ScenePtr(kResult)))) -
                       test::scene::SceneAt(0);
            });
        };
        const test::scene::Result a = run(Original_Lobby_CLMLobbyServerList_GetServers);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, a.caught.threw ? 0 : 0xffffffffu, "GetServers", n)) {
            return;
        }
    }
}

// Wrong: the local vector's +4 left at 0 (it is copied into the result).
VectorBase* __fastcall WrongGetServers(s3re::game::framework::CLMGeneric* message, void* edx, VectorBase* result) {
    Lobby_CLMLobbyServerList_GetServers(message, edx, result);
    result->capacity += 1;
    return result;
}

}  // namespace

S3RE_TEST(LobbyGetServers_MatchOriginal) {
    Compare(ctx, &Lobby_CLMLobbyServerList_GetServers, 2000);
}

S3RE_TEST(LobbyGetServers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongGetServers, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
