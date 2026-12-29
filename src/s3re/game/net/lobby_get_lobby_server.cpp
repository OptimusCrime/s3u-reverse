// LobbyClient::CLobbySession::GetLobbyServer (0x005c5730; Dirk\lobbyclient.cpp;
// r20-part5): thiscall (result) ret 4; returns a WCValSortedVector<
// CLobbyServer> by value (the hidden result; EAX = result).
//
// - A local sorted vector (0x5de090 (10, 5)).
// - Connection lost (IsConnectionLost 0x5cb7d0): the result constructed
//   (0x5dde00 (0, 0)) and assigned the (empty) local
//   (0x5e00a0); the local's base destroyed (0x5e0170).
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
//   Leave (0x60d680); the result constructed (0x5de090 (0, 0)) and assigned the local; the local's base destroyed (0x5dff70).
// Unwinding (EH map 0x6836e0) by stage; the result destroyed (0x5ddba0)
// only once constructed (flag bit 1), the error's text by flag bit 2.
// The locals sit at the original's frame offsets (S3RE_FRAME_THUNK): the
// copies into the vectors take allocator bytes from the addresses of
// their sources.

#include "common/word_size.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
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
}  // namespace s3re::watcom
namespace s3re::game {
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGetLobbyServerList_Construct(s3re::game::framework::CLMGeneric* self,
                                                               void*);  // game/net/lobby_client_objects.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendProtocolMessage(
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
using lobby::LobbyServerVector;
using lobby::LobbySession;
using watcom::VectorBase;

S3RE_CODE_CONSTANT std::uintptr_t kLeave = S3RE_CODE(0x0060d680, Win32_CCriticalSection_Leave);             // Win32::CCriticalSection::Leave
constexpr std::uintptr_t kListAssign = 0x005e00a0;        // operator=
S3RE_CODE_CONSTANT std::uintptr_t kListDestroy = S3RE_CODE(0x005ddba0, ElementVectorDestructor_5ddba0);       // ~WCValSortedVector<CLobbyServer>
S3RE_CODE_CONSTANT std::uintptr_t kListBaseDestroy = S3RE_CODE(0x005e0390, ElementVectorDestructor_5e0390);   // the base's destructor (the EH map's)
constexpr std::uintptr_t kListInsertAt = 0x005e0ea0;      // insertAt (place, server)
constexpr std::uintptr_t kServersResize = 0x005df470;     // the server data list's bare_resize
constexpr std::uintptr_t kServersCheckIndex = 0x005df6b0;
constexpr std::uintptr_t kRequestConstruct = 0x005e16f0;  // Lobby::CLMGetLobbyServerList
S3RE_CODE_CONSTANT std::uintptr_t kMessageUnwind = S3RE_CODE(0x00434680, JmpThunk_434680);
constexpr std::uintptr_t kSendMessage = 0x00606ff0;       // Lobby::CLobbyProtocol::SendProtocolMessage
constexpr std::uintptr_t kServerFromStrings = 0x005c46e0;  // CLobbyServer::CLobbyServer_FromStrings
S3RE_CODE_CONSTANT std::uintptr_t kServerUnwind = S3RE_CODE(0x005c5a70, LobbyClient_CLobbyServer_Destroy);      // ~CLobbyServer (the EH map's)
constexpr std::uintptr_t kErrorConstruct = 0x005d9a30;    // LobbyClient::CLobbyClientError::CLobbyClientError
const msvc6::ThrowInfo* const& kErrorThrowInfo = throw_info::kCLobbyClientErrorPointer;    // CLobbyClientError*

constexpr std::uint32_t kServerSecond = 0x10;
constexpr std::uint32_t kErrorBytes = sizeof(lobby::CLobbyClientError);  // 0x1c
constexpr std::uint32_t kErrorCode = 30;
constexpr std::uint32_t kErrorFlag = 1;

constexpr std::uint32_t kResultBuilt = 1;  // flag bits
constexpr std::uint32_t kTextBuilt = 2;

// The original's frame (F = ESP after its prologue; EBP = F + 0x9c).
struct RequestPlace {
    std::uint8_t unk00[0xc];
    msvc6::ObjectBytes<framework::CLMGeneric> message;
};
struct GetLobbyServerFrame {
    std::uint8_t unk00[0x18];
    msvc6::ObjectBytes<LobbyServerVector> list;  // +0x18
    union {                                      // +0x34 one after the other
        framework::CLobbyServer server;
        RequestPlace request;                    // (the message at +0x40)
    };
    std::uint8_t unk54[0x10];
    String text;                                 // +0x64
};
static_assert(sizeof(void*) != 4 || (offsetof(GetLobbyServerFrame, server) == 0x34 && offsetof(GetLobbyServerFrame, text) == 0x64));
static_assert(sizeof(void*) != 4 || offsetof(GetLobbyServerFrame, request) + offsetof(RequestPlace, message) == 0x40);

std::uint32_t __fastcall FreeBlock(void* block, void*) {
    return msvc6::GameOperatorDelete(block);
}

void EraseAndFree(Cleanups& c, String* s) {
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    s->Erase(0, Npos());
    c.Pop();
    s->Tidy(1);
}

void RequestServerList(Cleanups& c, LobbySession* session, GetLobbyServerFrame* frame) {
    VectorBase* const servers = session->serverData->Plain();
    S3RE_CALL(kServersResize, watcom::LobbyPairVector_BareResize)(servers, nullptr, 0);
    servers->length = 0;
    session->protocolPending = 1;
    session->answerReceived = 0;
    framework::CLMGeneric* const request = frame->request.message.get();
    framework::CLMGeneric* const made = S3RE_CALL(kRequestConstruct, Lobby_CLMGetLobbyServerList_Construct)(request, nullptr);
    c.Push(MessageUnwind(), request);
    session->connection->SendProtocolMessage(session->server, made, 0);
    c.Pop();
    request->Destroy();
}

void ThrowNoServer(Cleanups& c, GetLobbyServerFrame* frame, const LobbyServerVector* result, volatile std::uint32_t& flags) {
    const int base = c.Depth();
    void* const block = msvc6::GameOperatorNew(kErrorBytes);
    c.Push(&FreeBlock, block);
    String* const text = &frame->text;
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

void CollectServers(Cleanups& c, LobbySession* session, GetLobbyServerFrame* frame, volatile std::uint32_t& flags,
                    const LobbyServerVector* result) {
    lobby::ServerDataVector* const servers = session->serverData.get();
    if (servers->length == 0) {
        ThrowNoServer(c, frame, result, flags);
    }
    LobbyServerVector* const list = frame->list.get();
    framework::CLobbyServer* const built = &frame->server;
    String* const server = &built->name;
    String* const second = &built->address;
    for (std::uint32_t i = 0; i < servers->length; ++i) {
        const lobby::ServerData* const a = &(*servers)[S3RE_CALL(
            kServersCheckIndex, watcom::LobbyVector_CheckIndex_5df6b0)(servers->Plain(), nullptr, i)];
        const lobby::ServerData* const b = &(*servers)[S3RE_CALL(
            kServersCheckIndex, watcom::LobbyVector_CheckIndex_5df6b0)(servers->Plain(), nullptr, i)];
        framework::CLobbyServer* const made = S3RE_CALL(kServerFromStrings, LobbyClient_CLobbyServer_ConstructFrom)(
            built, nullptr, &b->name, &a->address);
        c.Push(S3RE_CALL(kServerUnwind, LobbyClient_CLobbyServer_Destroy), built);  // its first string (+0)
        std::int32_t place = 0;
        if (list->length != 0) {
            list->Find(made, watcom::FindMode::AfterLast, &place);
        }
        // (made: the constructor's EAX, the server built in the frame.)
        S3RE_CALL(kListInsertAt, watcom::LobbyPairVector_InsertAt2)(
            list->Plain(), nullptr, place, made);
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
void ReturnList(Cleanups& c, LobbyServerVector* result, LobbyServerVector* list, volatile std::uint32_t& flags,
                int resultDepth) {
    ::new (result) LobbyServerVector(0, 0);
    c.Push(S3RE_CALL(kListBaseDestroy, watcom::ElementVectorDestructor_5e0390), result->Plain());
    S3RE_CALL(kListAssign, watcom::VectorAssign_5e00a0)(result->Plain(), nullptr, list->Plain());
    flags = flags | kResultBuilt;
    c.PopTo(resultDepth);
    watcom::DestroyInPlace(list);
}

}  // namespace

// The stack argument: the hidden result.
struct GetLobbyServerArgs {
    LobbyServerVector* result;
};

LobbyServerVector* __fastcall GetLobbyServerBody(LobbySession* self, GetLobbyServerFrame* frame, const GetLobbyServerArgs* args);

LobbyServerVector* __fastcall LobbyClient_CLobbySession_GetLobbyServer(LobbySession* self, void*,
                                                                       LobbyServerVector* result) {
    return RunInFrame(&GetLobbyServerBody, self, GetLobbyServerArgs{result});
}

using GetLobbyServerFn = decltype(&LobbyClient_CLobbySession_GetLobbyServer);
S3RE_HOOK_NAKED(0x005c5730, LobbyClient_CLobbySession_GetLobbyServer, GetLobbyServerFn,
                Original_LobbyClient_CLobbySession_GetLobbyServer, LobbyClient_CLobbySession_GetLobbyServer);

// Purpose: the list of lobby servers: asks the lobby server list for it
// once, and returns the servers when its answer is there (an error when
// it named none).
LobbyServerVector* __fastcall GetLobbyServerBody(LobbySession* self, GetLobbyServerFrame* frame, const GetLobbyServerArgs* args) {
    LobbySession* const session = self;
    LobbyServerVector* const resultVector = args->result;
    LobbyServerVector* const list = frame->list.get();
    Cleanups c;
    volatile std::uint32_t flags = 0;
    Guarded(c, [&] {
        c.PushIf(S3RE_CALL(kListDestroy, watcom::ElementVectorDestructor_5ddba0), resultVector->Plain(), &flags,
                 kResultBuilt);
        const int resultDepth = c.Depth();
        ::new (list) LobbyServerVector();
        c.Push(S3RE_CALL(kListDestroy, watcom::ElementVectorDestructor_5ddba0), list->Plain());
        if (static_cast<std::uint8_t>(
                session->IsConnectionLost()) != 0) {
            ReturnList(c, resultVector, list, flags, resultDepth);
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
        ReturnList(c, resultVector, list, flags, resultDepth);
    });
    c.PopTo(0);
    return resultVector;
}

}  // namespace s3re::game
