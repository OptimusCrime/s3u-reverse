// LobbyClient::CLobbySession::GetLobbyServer (0x005c5730; Dirk\lobbyclient.cpp;
// r20-part5): thiscall (result) ret 4; returns a WCValSortedVector<
// CLobbyServer> by value (the hidden result; EAX = result).
//
// - A local sorted vector (0x5de090 (10, 5), vtable vtables::kWCValSortedVector_CLobbyServer).
// - Connection lost (IsConnectionLost 0x5cb7d0): the result constructed
//   (0x5dde00 (0, 0), vtable vtables::kWCValSortedVector_CLobbyServer) and assigned the (empty) local
//   (0x5e00a0); the local's base destroyed (vtable vtables::kWCSortedVectorBase_CLobbyServer, 0x5e0170).
// - Else, inside a try block whose catch (...) leaves the critical section
//   and rethrows: Enter (0x60d670) the session's critical section (+0x4c);
//   - no request pending (+0x7d clear): the server list (+0xdc) emptied
//     (bare_resize(0) 0x5df470, length 0), +0x7d = 1, +0x7e = 0, and a
//     Lobby::CLMGetLobbyServerList (0x5e16f0) sent (SendMessage 0x606ff0
//     (+0x58, message, 0)) and destroyed (~CLMGeneric 0x602190);
//   - the answer there (+0x7e set): +0x7d = +0x7e = 0; with no servers
//     (+0xf0 = 0): throw new LobbyClient::CLobbyClientError (0x1c bytes,
//     0x5d9a30 ("LobbyClient::CLobbySession::GetLobbyServer", 30, 1); the
//     text's allocator byte the high byte of `result`); else for each
//     server i (length re-read): a CLobbyServer (FromStrings 0x5c46e0
//     (record i, record i's second string; the index checked twice by
//     0x5df6b0)) inserted into the local at the place its slot 3 (server,
//     3, &place) finds (0 when empty; 0x5e0ea0 (place, server)), then its
//     two strings erased and _Tidy(true) inline; +0x114 = 0;
//   Leave (0x60d680); the result constructed (0x5de090 (0, 0), vtable
//   vtables::kWCValSortedVector_CLobbyServer) and assigned the local; the local's base destroyed (vtable
//   vtables::kWCVectorBase_CLobbyServer, 0x5dff70).
// Unwinding (EH map 0x6836e0) by stage; the result destroyed (0x5ddba0)
// only once constructed (flag bit 1), the error's text by flag bit 2.
// The locals sit at the original's frame offsets (S3RE_FRAME_THUNK): the
// copies into the vectors take allocator bytes from the addresses of
// their sources.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "watcom/vector_base.h"
#include "msvc6/throw.h"

#include <cstddef>
#include <cstdint>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The destructors pushed on the unwind stack here.
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall ElementVectorDestructor_5ddba0(s3re::watcom::VectorBase* self, void*);  // 0x5ddba0
std::uint32_t __fastcall ElementVectorDestructor_5e0390(s3re::watcom::VectorBase* self, void*);  // 0x5e0390
}  // namespace s3re::watcom

namespace s3re::watcom {
std::uint32_t __fastcall LobbyPairVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                    std::uint32_t n);  // watcom/lobby_pair_vectors.cpp
std::uint32_t __fastcall LobbyVector_CheckIndex_5df6b0(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t index);  // watcom/lobby_vector_members.cpp
std::uint32_t __fastcall LobbyPairVector_InsertAt2(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                                   const ::s3re::game::lobby::ServerData* value);  // watcom/server_data_vector.cpp
void* __fastcall VectorAssign_5e00a0(s3re::watcom::VectorBase* self, void*,
                                             const s3re::watcom::VectorBase* other);  // watcom/lobby_containers.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_5de090(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_5dde00(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_5e0170(::s3re::watcom::VectorBase* self, void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_5dff70(::s3re::watcom::VectorBase* self, void*);  // watcom/element_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::game {
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGetLobbyServerList_Construct(s3re::game::framework::CLMGeneric* self,
                                                               void*);  // game/net/lobby_client_objects.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendMessage(
    lobby_protocol::LobbyProtocol* self, void*, s3re::game::lobby::SocketAddress* key, s3re::game::framework::CLMGeneric* message,
    std::uint32_t direct);                                             // game/net/protocol_send_message.cpp
s3re::game::lobby::CLobbyClientError* __fastcall LobbyClient_CLobbyClientError_Construct(
    s3re::game::lobby::CLobbyClientError* self, void*, msvc6::String* text, std::uint32_t code,
    std::uint32_t mostDerived);  // game/net/lobby_player_records.cpp
framework::CLobbyServer* __fastcall LobbyClient_CLobbyServer_ConstructFrom(
    s3re::game::framework::CLobbyServer* self, void*, const ::s3re::msvc6::String* first,
    const ::s3re::msvc6::String* second);  // game/net/lobby_server.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Leave(framework::CCriticalSection* self, void*);    // game/framework/win32_locks.cpp
}  // namespace s3re::game
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using namespace lobby_frames;
using lobby::LobbySession;
using watcom::VectorBase;

S3RE_CODE_CONSTANT std::uintptr_t kLeave = S3RE_CODE(0x0060d680, Win32_CCriticalSection_Leave);             // Win32::CCriticalSection::Leave
S3RE_CODE_CONSTANT std::uintptr_t kListConstruct = S3RE_CODE(0x005de090, VectorConstructor_5de090);     // WCVectorBase<CLobbyServer> (capacity, grow)
S3RE_CODE_CONSTANT std::uintptr_t kListConstructLost = S3RE_CODE(0x005dde00, VectorConstructor_5dde00);  // WCSortedVectorBase<CLobbyServer> (capacity, grow)
constexpr std::uintptr_t kListAssign = 0x005e00a0;        // operator=
S3RE_CODE_CONSTANT std::uintptr_t kListDestroy = S3RE_CODE(0x005ddba0, ElementVectorDestructor_5ddba0);       // ~WCValSortedVector<CLobbyServer>
S3RE_CODE_CONSTANT std::uintptr_t kListBaseDestroy = S3RE_CODE(0x005e0390, ElementVectorDestructor_5e0390);   // the base's destructor (the EH map's)
S3RE_CODE_CONSTANT std::uintptr_t kListBaseDestroyLost = S3RE_CODE(0x005e0170, ElementVectorDestructor_5e0170);
S3RE_CODE_CONSTANT std::uintptr_t kListBaseDestroyDone = S3RE_CODE(0x005dff70, ElementVectorDestructor_5dff70);
constexpr std::uintptr_t kListInsertAt = 0x005e0ea0;      // insertAt (place, server)
constexpr std::uintptr_t kServersResize = 0x005df470;     // the server data list's bare_resize
constexpr std::uintptr_t kServersCheckIndex = 0x005df6b0;
constexpr std::uintptr_t kRequestConstruct = 0x005e16f0;  // Lobby::CLMGetLobbyServerList
S3RE_CODE_CONSTANT std::uintptr_t kMessageUnwind = S3RE_CODE(0x00434680, JmpThunk_434680);
constexpr std::uintptr_t kSendMessage = 0x00606ff0;       // Lobby::CLobbyProtocol::SendMessage
constexpr std::uintptr_t kServerFromStrings = 0x005c46e0;  // CLobbyServer::CLobbyServer_FromStrings
S3RE_CODE_CONSTANT std::uintptr_t kServerUnwind = S3RE_CODE(0x005c5a70, LobbyClient_CLobbyServer_Destroy);      // ~CLobbyServer (the EH map's)
constexpr std::uintptr_t kErrorConstruct = 0x005d9a30;    // LobbyClient::CLobbyClientError::CLobbyClientError
const std::uintptr_t kErrorThrowInfo = throw_info::kCLobbyClientErrorPointer;    // CLobbyClientError*

const std::uint32_t kSortedVtable = vtables::kWCValSortedVector_CLobbyServer;
const std::uint32_t kBaseVtableLost = vtables::kWCSortedVectorBase_CLobbyServer;
const std::uint32_t kBaseVtableDone = vtables::kWCVectorBase_CLobbyServer;
constexpr std::uint32_t kCapacity = 10;
constexpr std::uint32_t kGrow = 5;
constexpr std::uint32_t kFindPlace = 3;  // slot 3's mode: the insertion place
constexpr std::uint32_t kServerSecond = 0x10;
constexpr std::uint32_t kErrorBytes = 0x1c;
constexpr std::uint32_t kErrorCode = 30;
constexpr std::uint32_t kErrorFlag = 1;

constexpr std::uint32_t kResultBuilt = 1;  // flag bits
constexpr std::uint32_t kTextBuilt = 2;

// The original's frame (F = ESP after its prologue; EBP = F + 0x9c).
constexpr std::size_t kListAt = 0x18;
constexpr std::size_t kServerAt = 0x34;
constexpr std::size_t kRequestAt = 0x40;
constexpr std::size_t kTextAt = 0x64;

std::uint32_t __fastcall FreeBlock(void* block, void*) {
    return msvc6::GameOperatorDelete(block);
}

void EraseAndFree(Cleanups& c, String* s) {
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    s->Erase(0, Npos());
    c.Pop();
    s->Tidy(1);
}


void RequestServerList(Cleanups& c, LobbySession* session, std::uint8_t* frame) {
    VectorBase* const servers = &session->serverData;
    S3RE_CALL(kServersResize, watcom::LobbyPairVector_BareResize)(servers, nullptr, 0);
    servers->length = 0;
    session->protocolPending = 1;
    session->answerReceived = 0;
    framework::CLMGeneric* const request = reinterpret_cast<game::framework::CLMGeneric*>(frame + kRequestAt);
    framework::CLMGeneric* const made = S3RE_CALL(kRequestConstruct, Lobby_CLMGetLobbyServerList_Construct)(request, nullptr);
    c.Push(MessageUnwind(), request);
    session->connection->SendMessage(session->server, made, 0);
    c.Pop();
    request->Destroy();
}

void ThrowNoServer(Cleanups& c, std::uint8_t* frame, const VectorBase* result, volatile std::uint32_t& flags) {
    const int base = c.Depth();
    void* const block = msvc6::GameOperatorNew(kErrorBytes);
    c.Push(&FreeBlock, block);
    String* const text = FrameAt<String>(frame, kTextAt);
    lobby::CLobbyClientError* error = nullptr;
    if (block != nullptr) {
        // The original reads [ebp+0Bh]: the high byte of the result's address.
        text->allocator = msvc6::AllocatorByteFrom(result, msvc6::LeftoverByte::High);
        text->Tidy(0);
        c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), text);
        AssignThroughTemporaries(c, text, texts::kGetLobbyServer.c_str(), FirstTemp::FromText);
        c.Pop();
        flags = flags | kTextBuilt;
        c.PushIf(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), text, &flags, kTextBuilt);
        error = S3RE_CALL(kErrorConstruct, LobbyClient_CLobbyClientError_Construct)(static_cast<lobby::CLobbyClientError*>(block), nullptr, text, kErrorCode, kErrorFlag);
    }
    c.PopTo(base);
    c.PushIf(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), text, &flags, kTextBuilt);
    lobby::CLobbyClientError* thrown = error;
    msvc6::ThrowObject(&thrown, kErrorThrowInfo);
}

void CollectServers(Cleanups& c, LobbySession* session, std::uint8_t* frame, volatile std::uint32_t& flags,
                    const VectorBase* result) {
    watcom::ValueVector<lobby::ServerData>* const servers = &session->serverData;
    if (servers->length == 0) {
        ThrowNoServer(c, frame, result, flags);
    }
    VectorBase* const list = FrameAt<VectorBase>(frame, kListAt);
    framework::CLobbyServer* const built = FrameAt<framework::CLobbyServer>(frame, kServerAt);
    String* const server = &built->first;
    String* const second = &built->second;
    for (std::uint32_t i = 0; i < servers->length; ++i) {
        const lobby::ServerData* const a =
            &(*servers)[S3RE_CALL(kServersCheckIndex, watcom::LobbyVector_CheckIndex_5df6b0)(servers, nullptr, i)];
        const lobby::ServerData* const b =
            &(*servers)[S3RE_CALL(kServersCheckIndex, watcom::LobbyVector_CheckIndex_5df6b0)(servers, nullptr, i)];
        framework::CLobbyServer* const made = S3RE_CALL(kServerFromStrings, LobbyClient_CLobbyServer_ConstructFrom)(
            built, nullptr, &b->name, &a->address);
        c.Push(S3RE_CALL(kServerUnwind, LobbyClient_CLobbyServer_Destroy), built);  // its first string (+0)
        std::uint32_t place = 0;
        if (list->length != 0) {
            list->Find(made, kFindPlace, &place);
        }
        // (made: the constructor's EAX, the server built in the frame; a
        // CLobbyServer has CServerData's layout, two strings.)
        S3RE_CALL(kListInsertAt, watcom::LobbyPairVector_InsertAt2)(
            list, nullptr, place, reinterpret_cast<const lobby::ServerData*>(made));
        c.Pop();
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), server);
        c.Push(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), second);
        second->Erase(0, Npos());
        c.Pop();
        second->Tidy(1);
        EraseAndFree(c, server);
    }
    session->indexServer = 0;
}

// The result: constructed, assigned the local; returns with the local's
// base destroyed.
void ReturnList(Cleanups& c, VectorBase* result, VectorBase* list, decltype(&watcom::VectorConstructor_5de090) construct,
                decltype(&watcom::ElementVectorDestructor_5e0170) baseDestroy, std::uint32_t baseVtable,
                volatile std::uint32_t& flags, int resultDepth) {
    construct(result, nullptr, 0, 0);
    c.Push(S3RE_CALL(kListBaseDestroy, watcom::ElementVectorDestructor_5e0390), result);
    result->vtable = kSortedVtable;
    S3RE_CALL(kListAssign, watcom::VectorAssign_5e00a0)(result, nullptr, list);
    flags = flags | kResultBuilt;
    c.PopTo(resultDepth);
    list->vtable = baseVtable;
    baseDestroy(list, nullptr);
}

}  // namespace

// The stack argument: the hidden result.
struct GetLobbyServerArgs {
    VectorBase* result;
};

VectorBase* __fastcall GetLobbyServerBody(LobbySession* self, std::uint8_t* frame, const GetLobbyServerArgs* args);

__declspec(naked) VectorBase* __fastcall LobbyClient_CLobbySession_GetLobbyServer(LobbySession* /*self*/, void* /*edx*/,
                                                                                VectorBase* /*result*/)
    S3RE_FRAME_THUNK(GetLobbyServerBody, 0xa0, 4)

using GetLobbyServerFn = decltype(&LobbyClient_CLobbySession_GetLobbyServer);
S3RE_HOOK_NAKED(0x005c5730, LobbyClient_CLobbySession_GetLobbyServer, GetLobbyServerFn,
                Original_LobbyClient_CLobbySession_GetLobbyServer, LobbyClient_CLobbySession_GetLobbyServer);

// Purpose: the list of lobby servers: asks the lobby server list for it
// once, and returns the servers when its answer is there (an error when
// it named none).
VectorBase* __fastcall GetLobbyServerBody(LobbySession* self, std::uint8_t* frame, const GetLobbyServerArgs* args) {
    LobbySession* const session = self;
    VectorBase* const resultVector = args->result;
    VectorBase* const list = FrameAt<VectorBase>(frame, kListAt);
    Cleanups c;
    volatile std::uint32_t flags = 0;
    Guarded(c, [&] {
        c.PushIf(S3RE_CALL(kListDestroy, watcom::ElementVectorDestructor_5ddba0), resultVector, &flags, kResultBuilt);
        const int resultDepth = c.Depth();
        S3RE_CALL(kListConstruct, watcom::VectorConstructor_5de090)(list, nullptr, kCapacity, kGrow);
        list->vtable = kSortedVtable;
        c.Push(S3RE_CALL(kListDestroy, watcom::ElementVectorDestructor_5ddba0), list);
        if (static_cast<std::uint8_t>(
                session->IsConnectionLost()) != 0) {
            ReturnList(c, resultVector, list, S3RE_CALL(kListConstructLost, watcom::VectorConstructor_5dde00),
                       S3RE_CALL(kListBaseDestroyLost, watcom::ElementVectorDestructor_5e0170), kBaseVtableLost, flags,
                       resultDepth);
            return;
        }
        session->lock->Enter();
        c.Push(S3RE_CALL(kLeave, Win32_CCriticalSection_Leave), session->lock);  // the catch (...)
        if (session->protocolPending == 0) {
            RequestServerList(c, session, frame);
        }
        if (session->answerReceived != 0) {
            session->protocolPending = 0;
            session->answerReceived = 0;
            CollectServers(c, session, frame, flags, resultVector);
        }
        c.Pop();
        session->lock->Leave();
        ReturnList(c, resultVector, list, S3RE_CALL(kListConstruct, watcom::VectorConstructor_5de090),
                   S3RE_CALL(kListBaseDestroyDone, watcom::ElementVectorDestructor_5dff70), kBaseVtableDone, flags,
                   resultDepth);
    });
    c.PopTo(0);
    return resultVector;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a random session in the scene kit's scene, its server data list
// (+0xdc; up to 3 records over the scene) and its flags random. Stubs:
// the vector members (the local's constructor leaves a random length
// below 3; slot 3 of vtable vtables::kWCValSortedVector_CLobbyServer, 0x5e0280, writes a random place),
// the lock, IsConnectionLost (lost one time in eight), the request and
// its destructors, SendMessage, the index check (the index),
// FromStrings (two random strings over scene buffers), the error's
// constructor. Real: operator new / delete (the scene heap), the string
// members, the throw. Any stub may throw (one throw per run). Compared:
// EAX, the exception, the stub calls, the heap log and arena, the scene.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kMessageDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric

constexpr std::uintptr_t kEnter = 0x0060d670;             // Win32::CCriticalSection::Enter

constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;

using namespace lobby_handlers::testing;

constexpr std::uintptr_t kSortedFind = 0x005e0280;  // vtable vtables::kWCValSortedVector_CLobbyServer's slot 3

void InstallStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    auto self = [](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        return Address(w) + s;
    };
    stubs.Install<2, kListConstruct>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        auto* const list = static_cast<VectorBase*>(Pointer(Address(w) + s));
        list->length = test::scene::Current().rng.Below(3);
        return Address(list);
    });
    stubs.Install<2, kListConstructLost>(self);
    stubs.Install<1, kListAssign>(self);
    stubs.Install<0, kListDestroy>(plain);
    stubs.Install<0, kListBaseDestroy>(plain);
    stubs.Install<0, kListBaseDestroyLost>(plain);
    stubs.Install<0, kListBaseDestroyDone>(plain);
    stubs.Install<2, kListInsertAt>(plain);
    stubs.Install<3, kSortedFind>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        *static_cast<std::uint32_t*>(Pointer(a[2])) = rng.Below(4);
        return rng.Next32();
    });
    stubs.Install<0, kIsConnectionLost>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return (rng.Next32() & ~0xFFu) | (rng.Chance(1, 8) ? 1u + rng.Below(255) : 0u);
    });
    stubs.Install<0, kEnter>(plain);
    // Leave never throws: in the original it also runs as the catch (...)
    // block's first statement, and a throw there (a new exception out of a
    // catch block) is not modelled by the cleanup stack (LeaveCriticalSection
    // cannot throw).
    stubs.Install<0, kLeave>([](CGameData*, std::uint32_t, A) { return test::scene::Current().rng.Next32(); });
    stubs.Install<1, kServersResize>(plain);
    stubs.Install<1, kServersCheckIndex>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        return a[0];
    });
    stubs.Install<0, kRequestConstruct>(self);
    stubs.Install<0, kMessageUnwind>(plain);
    stubs.Install<0, kMessageDestroy>(plain);
    stubs.Install<3, kSendMessage>(plain);
    stubs.Install<2, kServerFromStrings>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        const std::uint32_t server = Address(w) + s;
        PutRandomString(static_cast<String*>(Pointer(server)), 0x3200);
        PutRandomString(static_cast<String*>(Pointer(server + kServerSecond)), 0x3300);
        return server;
    });
    stubs.Install<0, kServerUnwind>(plain);
    // The error is thrown right after its constructor: no stub throws after
    // it (a destructor throwing while that exception unwinds would end the
    // original in terminate()).
    stubs.Install<3, kErrorConstruct>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        g_throwAt = 0;
        return Address(w) + s;
    });
}

void Compare(test::Context& ctx, GetLobbyServerFn original, GetLobbyServerFn ours, int cases) {
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        const std::uint32_t self = 0;
        auto* const servers = reinterpret_cast<VectorBase*>(initial.data() + offsetof(LobbySession, serverData));
        servers->data = test::scene::ScenePtr(0x1000);
        servers->length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(3);
        initial[self + offsetof(LobbySession, protocolPending)] = rng.Chance(1, 2) ? 0 : 1;
        initial[self + offsetof(LobbySession, answerReceived)] = rng.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + rng.Below(255));
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(30) : 0;
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        auto run = [&](GetLobbyServerFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return Address(f(reinterpret_cast<LobbySession*>(test::scene::ScenePtr(0)), nullptr,
                                 reinterpret_cast<VectorBase*>(test::scene::ScenePtr(0x2800))));
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "get lobby server", i)) {
            return;
        }
    }
}

// Wrong: the request sent even while one is pending.
VectorBase* __fastcall WrongGetLobbyServer(LobbySession* self, void* edx, VectorBase* result) {
    self->protocolPending = 0;
    return LobbyClient_CLobbySession_GetLobbyServer(self, edx, result);
}

}  // namespace

S3RE_TEST(LobbyGetLobbyServer_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_GetLobbyServer,
            &LobbyClient_CLobbySession_GetLobbyServer, 3000);
}

S3RE_TEST(LobbyGetLobbyServer_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_GetLobbyServer, &WrongGetLobbyServer, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
