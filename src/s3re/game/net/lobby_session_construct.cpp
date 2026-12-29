// LobbyClient::priv::CLobbySession::CLobbySession (0x005c4930;
// Dirk\lobbyclient.cpp; r20-part5): thiscall, no arguments; EAX = this.
// Called by CLobbyClient::NewSession (0x5dcbd0) on a 0x24c-byte block.
//
// - The Lobby::CUDPSession base (0x5edfd0), +0x48 the CLMMessageHandler
//   base's vtable (vtables::kCLMMessageHandler while constructing), +0x4c..+0x5c = 0.
// - The members in order (Watcom vectors: constructor (10, 5) unless "bare"
//   (10) with length 0 and grow 5 written after; then their vtable):
//   +0x60 CSocketAddress vector; +0x7c..+0x7e = 0, +0x80 = 0x66; +0x84
//   sorted strings (bare); +0xa0 strings; +0xbc unsigned ints; +0xdc
//   CServerData; +0xf8 CSocketAddress; +0x114, +0x115 = 0, +0x118 = 2;
//   +0x11c sorted CGroups; +0x138 CPrivateChats (bare); +0x154
//   CChatMessages; +0x170 sorted unsigned ints; +0x18c the status message
//   queue (0x5de110; +0x19c, +0x1a0 = 0); +0x1a4 = -1; +0x1a8 a string
//   (_Tidy(false); its allocator byte an uninitialized frame byte, kept by
//   the mirrored frame); +0x1b8 strings; +0x1d4 = 0; +0x1d8 an ofstream
//   (0x61ccc8 (1)); +0x230 CChatMessages. Then the final vtables (vtables::kCLobbySession,
//   +0x48 vtables::kCLobbySession_messageHandler).
// - +0x4c = new CCriticalSection (0x18 bytes, 0x60d650); none:
//   Win32::ThrowOutOfMemory("lpGuard", line 263).
// - The UDP socket, port 3343 upwards:
//     try { while (!bound) {
//         try { CUDPSession::Open (0x5ee280) (port); bound = 1; }
//         catch (Lobby::CSocketError* e) {
//           if (e->code (+0x18, 0x613900) != WSAEADDRINUSE) throw;
//           delete e (slot 0 with 1, if e); ++port; } } }
//     catch (Lobby::CSocketError* e) { DebugLog "LOB: Fehler beim
//       SocketInit %i" (code); +0x7c = 1 (connection lost); delete e; }
//   (the rethrow goes straight to the outer catch: nothing lies between).
// - +0x54 = new CLobbyProtocol (0x858 bytes, 0x606e00 (this + 0x48 (0 for a
//   null this), this + 4, 250)); none: ThrowOutOfMemory("lpProtocol", 296).
// - +0x50 = new CHelperThread (0x4c bytes, 0x5c43c0 (+0x54, this, +0x4c,
//   1)); none: ThrowOutOfMemory("lpHelperThread", 300).
// - The helper thread started (CMessagedThread::Start 0x60f390) with the
//   application's virtual base (g_app + 4 + its vbtable's second entry; 0
//   without an application).
// Unwinding (EH map 0x6832e0): the members newest first, a new block freed
// while its constructor runs.

#include "common/word_size.h"
#include "game/net/protocol_layout.h"
#include "game/net/lobby_udp_session_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/net/lobby_frames.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/string.h"
#include "game/framework/app_thread.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "msvc6/throw.h"

#include <cstddef>
#include <cstdint>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The destructors pushed on the unwind stack here.
namespace s3re::msvc6 {
void __fastcall OfstreamCompleteDestructor(old_ios::Ofstream* self, void*);  // 0x411520
}  // namespace s3re::msvc6

namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {
std::uint32_t __fastcall Win32_CMessagedThread_Start(s3re::game::framework::CMessagedThread* self, void*,
                                                     void* parent);  // game/framework/win32_thread_members.cpp
}  // namespace s3re::game
namespace s3re::msvc6::old_ios {
Ofstream* __fastcall Host_Ofstream_Ctor(
    Ofstream* self, void*, std::int32_t mostDerived);  // msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios
namespace s3re::game {
void __fastcall Ofstream_CompleteDestructor(msvc6::old_ios::Ofstream* self, void*);  // game/net/lobby_session_lifetime.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
void* __fastcall Win32_CCriticalSection_Construct(framework::CCriticalSection* self, void*);  // game/framework/win32_synchronize.cpp
lobby_protocol::LobbyProtocol* __fastcall Lobby_CLobbyProtocol_Construct(lobby_protocol::LobbyProtocol* p, void* edx,
                                                                         lobby::CLMMessageHandler* a,
                                                                         lobby::SocketAddress* b,
                                                                         std::uint32_t c);  // game/net/protocol_lifetime.cpp
lobby::CHelperThread* __fastcall LobbyClient_CHelperThread_Construct(lobby::CHelperThread* thread, void*,
                                                                    lobby_protocol::LobbyProtocol* protocol,
                                                                    lobby::LobbySession* session,
                                                                    framework::CCriticalSection* lock,
                                                                    std::uint32_t mostDerived);  // game/net/lobby_helper_thread_lifetime.cpp
}  // namespace s3re::game
namespace s3re::watcom {
// The members' destructors, for the unwinding (watcom/vectors_*.cpp,
// string_vector.cpp, slist_destructors.cpp).
std::uint32_t __fastcall ElementVectorDestructor_5dd8a0(VectorBase* self, void*);
std::uint32_t __fastcall StringVectorDestructor_44c980(VectorBase* self, void*);
std::uint32_t __fastcall StringVectorDestructor_409d50(VectorBase* self, void*);
std::uint32_t __fastcall VectorDestructor_44caa0(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_5dd9c0(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_44c580(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_44cb20(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_44cbe0(VectorBase* self, void*);
std::uint32_t __fastcall VectorDestructor_457a10(VectorBase* self, void*);
std::uint32_t __fastcall SListDestructor_5ddaf0(IsvSList* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using namespace lobby_frames;
using lobby::LobbySession;
using watcom::VectorBase;

constexpr std::uintptr_t kOfstreamConstruct = 0x0061ccc8;  // ofstream::ofstream (its argument 1)
S3RE_CODE_CONSTANT std::uintptr_t kOfstreamDestroy = S3RE_CODE(0x00411520, OfstreamCompleteDestructor);    // ofstream::vbase_destructor
S3RE_CODE_CONSTANT std::uintptr_t kGuardConstruct = S3RE_CODE(0x0060d650, Win32_CCriticalSection_Construct);     // Win32::CCriticalSection::CCriticalSection
constexpr std::uintptr_t kSocketOpen = 0x005ee280;         // Lobby::CUDPSession::Open (port)
S3RE_CODE_CONSTANT std::uintptr_t kProtocolConstruct = S3RE_CODE(0x00606e00, Lobby_CLobbyProtocol_Construct);  // Lobby::CLobbyProtocol::CLobbyProtocol
S3RE_CODE_CONSTANT std::uintptr_t kHelperConstruct = S3RE_CODE(0x005c43c0, LobbyClient_CHelperThread_Construct);    // LobbyClient::priv::CHelperThread::CHelperThread
constexpr std::uintptr_t kThreadStart = 0x0060f390;        // Win32::CMessagedThread::Start
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;   // Win32::ThrowOutOfMemory (fastcall, line)

constexpr std::uint32_t kFirstPort = 3343;
constexpr std::uint32_t kAddressInUse = 10048;  // WSAEADDRINUSE
constexpr std::uint32_t kProtocolArg = 250;
constexpr std::uint32_t kHelperArg = 1;
constexpr std::uint32_t kOfstreamArg = 1;
constexpr std::uint32_t kGuardBytes = sizeof(framework::CCriticalSection);  // 0x18
constexpr std::uint32_t kProtocolBytes = sizeof(lobby_protocol::LobbyProtocol) + 4;  // 0x858 (its last dword is unknown)
constexpr std::uint32_t kHelperBytes = sizeof(lobby::CHelperThread);  // 0x4c
constexpr std::int32_t kGuardLine = 263;
constexpr std::int32_t kProtocolLine = 296;
constexpr std::int32_t kHelperLine = 300;

constexpr std::size_t kStringAllocatorAt = 0x1f;  // [ebp-11h]: the frame byte the string takes

constexpr std::uint32_t kValue80Initial = 0x66;
constexpr std::uint32_t kValue118Initial = 2;
using VectorDestroyFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx);

// A vector member: constructed, its destructor for the unwinding.
template <typename Vector>
void ConstructMember(Cleanups& c, Vector* vector, VectorDestroyFn destroy) {
    ::new (vector) Vector();
    c.Push(destroy, vector->Plain());
}

// The status message queue.
void ConstructStatusQueue(Cleanups& c, lobby::StatusMessageQueue* queue) {
    ::new (queue) lobby::StatusMessageQueue();
    c.Push(S3RE_CALL(0x005ddaf0, watcom::SListDestructor_5ddaf0), static_cast<watcom::IsvSList*>(queue));
}

std::uint32_t __fastcall FreeBlock(void* block, void*) {
    return msvc6::GameOperatorDelete(block);
}

void ThrowOutOfMemory(const char* what, std::int32_t line) {
    S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(what, texts::kLobbyClientSourceFile.c_str(), line);
}

// new + constructor, the block freed if the constructor throws; null
// without a block.
template <class R, class T, class... Params, class... Args>
R* NewObject(Cleanups& c, std::uint32_t bytes, R*(__fastcall* construct)(T*, void*, Params...), Args... args) {
    void* const block = msvc6::GameOperatorNew(bytes);
    c.Push(&FreeBlock, block);
    R* made = nullptr;
    if (block != nullptr) {
        made = construct(static_cast<T*>(block), nullptr, args...);
    }
    c.Pop();
    return made;
}

int SocketErrorFilter(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCSocketErrorPointer, ".PAVCSocketError@Lobby@@");
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// The inner try: true when the socket is open; else *caught is the error.
bool TryOpen(LobbySession* self, std::uint32_t port, framework::CException** caught) {
    S3RE_TRY_CATCH {
        self->Open(port);
        return true;
    } S3RE_CATCH(SocketErrorFilter(S3RE_THROWN, caught)) {
        return false;
    } S3RE_CATCH_END
}

// The loop; returns the error the inner catch rethrows (none: open).
void* OpenLoop(LobbySession* self) {
    std::uint32_t port = kFirstPort;
    for (;;) {
        framework::CException* error = nullptr;
        if (TryOpen(self, port, &error)) {
            return nullptr;
        }
        if (error->GetCode() != kAddressInUse) {
            return error;  // throw;
        }
        msvc6::DeleteCaughtException(error);
        ++port;
    }
}

void OnSocketInitFailed(LobbySession* self, framework::CException* error) {
    GameDebugLog(texts::kLogSocketInitFailed,
                                                         error->GetCode());
    self->connectionLost = 1;
    msvc6::DeleteCaughtException(error);
}

void OpenSocket(LobbySession* self) {
    framework::CException* caught = nullptr;
    void* rethrown = nullptr;
    S3RE_TRY_CATCH {
        rethrown = OpenLoop(self);
    } S3RE_CATCH(SocketErrorFilter(S3RE_THROWN, &caught)) {
        rethrown = caught;
    } S3RE_CATCH_END
    if (rethrown != nullptr) {
        OnSocketInitFailed(self, static_cast<framework::CException*>(rethrown));  // the outer catch's body (outside its try)
    }
}

}  // namespace

// No stack arguments.
struct SessionConstructArgs {};

LobbySession* __fastcall SessionConstructBody(LobbySession* self, std::uint8_t* frame, const SessionConstructArgs* args);

LobbySession* __fastcall LobbyClient_CLobbySession_Construct(LobbySession* self, void*) {
    return RunInFrame<0x34>(&SessionConstructBody, self, SessionConstructArgs{});
}

using SessionConstructFn = decltype(&LobbyClient_CLobbySession_Construct);

S3RE_HOOK_NAKED(0x005c4930, LobbyClient_CLobbySession_Construct, SessionConstructFn,
                Original_LobbyClient_CLobbySession_Construct, LobbyClient_CLobbySession_Construct);

// Purpose: builds the lobby session: its lists, its lock, the UDP socket
// (first free port from 3343), the protocol on top of it and the helper
// thread that runs it.
LobbySession* __fastcall SessionConstructBody(LobbySession* self, std::uint8_t* frame,
                                              const SessionConstructArgs* /*args*/) {
    return ::new (self) LobbySession(frame[kStringAllocatorAt]);
}

// The UDP socket base is destroyed when the body throws; the members are built and unwound here, as the original's frame does.
lobby::LobbySession::LobbySession(std::uint8_t textAllocator) {
    S3RE_ORIGINAL_VTABLE(static_cast<CUDPSession*>(this), kCUDPSession);
    S3RE_ORIGINAL_VTABLE(static_cast<CLMMessageHandler*>(this), kCLMMessageHandler);
    LobbySession* const session = this;
    Cleanups c;
    const auto buildMembers = [&] {
        session->lock = nullptr;
        session->helperThread = nullptr;
        session->connection = nullptr;
        session->server = 0;
        session->ownPlayer = 0;
        ConstructMember(c, session->indexServerAddresses.get(),
                        S3RE_CALL(0x005dd8a0, watcom::ElementVectorDestructor_5dd8a0));
        session->connectionLost = 0;
        session->protocolPending = 0;
        session->answerReceived = 0;
        session->answerCode = kValue80Initial;
        ConstructMember(c, session->patchFiles.get(), S3RE_CALL(0x0044c980, watcom::StringVectorDestructor_44c980));
        ConstructMember(c, session->patchVersions.get(), S3RE_CALL(0x00409d50, watcom::StringVectorDestructor_409d50));
        ConstructMember(c, session->patchIds.get(), S3RE_CALL(0x0044caa0, watcom::VectorDestructor_44caa0));
        ConstructMember(c, session->serverData.get(), S3RE_CALL(0x005dd9c0, watcom::ElementVectorDestructor_5dd9c0));
        ConstructMember(c, session->serverAddresses.get(),
                        S3RE_CALL(0x005dd8a0, watcom::ElementVectorDestructor_5dd8a0));
        session->indexServer = 0;
        session->lobbyServer = 0;
        session->logonRetval = kValue118Initial;
        ConstructMember(c, watcom::VectorOf<watcom::WCValSortedVector<lobby::Group>>(&session->groups),
                        S3RE_CALL(0x0044c580, watcom::ElementVectorDestructor_44c580));
        ConstructMember(c, watcom::VectorOf<watcom::WCValOrderedVector<lobby::PrivateChat>>(&session->privateChats),
                        S3RE_CALL(0x0044cb20, watcom::ElementVectorDestructor_44cb20));
        ConstructMember(c, watcom::VectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(&session->chatMessages),
                        S3RE_CALL(0x0044cbe0, watcom::ElementVectorDestructor_44cbe0));
        ConstructMember(c, watcom::VectorOf<watcom::WCValSortedVector<std::uint32_t>>(&session->ignoredPlayers),
                        S3RE_CALL(0x00457a10, watcom::VectorDestructor_457a10));
        ConstructStatusQueue(c, session->statusList.get());
        session->textId = 0xFFFFFFFFu;
        String& text = session->text;
        text.allocator = textAllocator;
        text.Tidy(0);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &text);
        ConstructMember(c, session->textArguments.get(), S3RE_CALL(0x00409d50, watcom::StringVectorDestructor_409d50));
        session->chatLogEnabled = 0;
        S3RE_CALL(kOfstreamConstruct, msvc6::old_ios::Host_Ofstream_Ctor)(session->chatLog.get(), nullptr,
                                                                          kOfstreamArg);
        c.Push(S3RE_CALL(kOfstreamDestroy, msvc6::OfstreamCompleteDestructor), session->chatLog.get());
        ConstructMember(c, watcom::VectorOf<watcom::WCValOrderedVector<lobby::ChatMessage>>(&session->chatBacklog),
                        S3RE_CALL(0x0044cbe0, watcom::ElementVectorDestructor_44cbe0));
        S3RE_ORIGINAL_VTABLE(static_cast<CUDPSession*>(session), kCLobbySession);
        S3RE_ORIGINAL_VTABLE(static_cast<CLMMessageHandler*>(session), kCLobbySession_messageHandler);

        session->lock = static_cast<framework::CCriticalSection*>(
            NewObject(c, kGuardBytes, S3RE_CALL(kGuardConstruct, Win32_CCriticalSection_Construct)));
        if (session->lock == nullptr) {
            ThrowOutOfMemory(texts::kLpGuard.c_str(), kGuardLine);
        }
        OpenSocket(session);
        // The protocol's listener is the session's message handler part
        // (+0x48; its virtual functions are the handlers), its second
        // argument the session's own socket address.
        lobby::CLMMessageHandler* const handler = session;
        session->connection =
            NewObject(c, kProtocolBytes, S3RE_CALL(kProtocolConstruct, Lobby_CLobbyProtocol_Construct), handler,
                      session->local.get(), kProtocolArg);
        if (session->connection == nullptr) {
            ThrowOutOfMemory(texts::kLpProtocol.c_str(), kProtocolLine);
        }
        session->helperThread =
            NewObject(c, kHelperBytes, S3RE_CALL(kHelperConstruct, LobbyClient_CHelperThread_Construct),
                      session->connection, session, session->lock, kHelperArg);
        if (session->helperThread == nullptr) {
            ThrowOutOfMemory(texts::kLpHelperThread.c_str(), kHelperLine);
        }
        session->helperThread->CMessagedThread::Start(framework::AppThread());
    };
    msvc6::DestroyingBaseOnFault([&] { Guarded(c, buildMembers); }, [this] { this->CUDPSession::~CUDPSession(); });
}

}  // namespace s3re::game
