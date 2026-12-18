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
//   the mirrored frame); +0x1b8 strings; +0x1d4 = 0; +0x1d8 an ifstream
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

#include "game/net/lobby_udp_session_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/net/lobby_frames.h"
#include "game/net/lobby_handlers_test.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "game/framework/app_thread.h"
#include "game/framework/framework_layout.h"
#include "msvc6/throw.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The destructors pushed on the unwind stack here.
namespace s3re::msvc6 {
std::uint32_t __fastcall IfstreamCompleteDestructor(std::uintptr_t self, void*);  // 0x411520
}  // namespace s3re::msvc6

namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {
std::uint32_t __fastcall GetMemberDword18(void* self, void*);         // game/framework/win32_exception_copies.cpp
std::uint32_t __fastcall Win32_CMessagedThread_Start(s3re::game::framework::CMessagedThread* self, void*,
                                                     void* parent);  // game/framework/win32_thread_members.cpp
}  // namespace s3re::game
namespace s3re::msvc6::old_ios {
::s3re::msvc6::old_ios::Ostream* __fastcall Host_Ofstream_Ctor(
    ::s3re::msvc6::old_ios::Ostream* self, void*, std::int32_t mostDerived);  // msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios
namespace s3re::game {
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
void* __fastcall Win32_CCriticalSection_Construct(framework::CCriticalSection* self, void*);  // game/framework/win32_synchronize.cpp
lobby_protocol::LobbyProtocol* __fastcall Lobby_CLobbyProtocol_Construct(lobby_protocol::LobbyProtocol* p, void* edx,
                                                                         framework::MessageHandlerVirtuals* a,
                                                                         std::uint32_t b,
                                                                         std::uint32_t c);  // game/net/protocol_lifetime.cpp
lobby::HelperThread* __fastcall LobbyClient_CHelperThread_Construct(lobby::HelperThread* thread, void*,
                                                                    lobby_protocol::LobbyProtocol* protocol,
                                                                    lobby::LobbySession* session,
                                                                    framework::CCriticalSection* lock,
                                                                    std::uint32_t mostDerived);  // game/net/lobby_helper_thread_lifetime.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct IsvListBase;
struct SListObject;
// The members' constructors and destructors (watcom/bare_vectors.cpp, element_vectors.cpp,
// string_vector.cpp, list_iterators.cpp, slist_destructors.cpp).
VectorBase* __fastcall VectorConstructor_5ddf90(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);
VectorBase* __fastcall BareVectorConstructor_428c10(VectorBase* self, void*, std::uint32_t capacity);
VectorBase* __fastcall VectorConstructor_414510(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);
VectorBase* __fastcall VectorConstructor_44ce10(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);
VectorBase* __fastcall VectorConstructor_5de010(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);
VectorBase* __fastcall VectorConstructor_458500(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);
VectorBase* __fastcall BareVectorConstructor_5df8d0(VectorBase* self, void*, std::uint32_t capacity);
VectorBase* __fastcall VectorConstructor_44ce90(VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow);
IsvListBase* __fastcall IsvListConstructor_5de110(IsvListBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_5dd8a0(VectorBase* self, void*);
std::uint32_t __fastcall StringVectorDestructor_44c980(VectorBase* self, void*);
std::uint32_t __fastcall StringVectorDestructor_409d50(VectorBase* self, void*);
std::uint32_t __fastcall VectorDestructor_44caa0(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_5dd9c0(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_44c580(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_44cb20(VectorBase* self, void*);
std::uint32_t __fastcall ElementVectorDestructor_44cbe0(VectorBase* self, void*);
std::uint32_t __fastcall VectorDestructor_457a10(VectorBase* self, void*);
std::uint32_t __fastcall SListDestructor_5ddaf0(SListObject* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using namespace lobby_frames;
using lobby::LobbySession;
using watcom::VectorBase;

constexpr std::uintptr_t kUdpConstruct = 0x005edfd0;   // Lobby::CUDPSession::CUDPSession
S3RE_CODE_CONSTANT std::uintptr_t kUdpDestroy = S3RE_CODE(0x005ee0e0, Lobby_CUDPSession_Destroy);     // Lobby::CUDPSession::~CUDPSession
constexpr std::uintptr_t kIfstreamConstruct = 0x0061ccc8;  // IOS_sub_61ccc8 (an ifstream, (1))
S3RE_CODE_CONSTANT std::uintptr_t kIfstreamDestroy = S3RE_CODE(0x00411520, IfstreamCompleteDestructor);    // ifstream::vbase_destructor
S3RE_CODE_CONSTANT std::uintptr_t kGuardConstruct = S3RE_CODE(0x0060d650, Win32_CCriticalSection_Construct);     // Win32::CCriticalSection::CCriticalSection
constexpr std::uintptr_t kSocketOpen = 0x005ee280;         // Lobby::CUDPSession::Open (port)
S3RE_CODE_CONSTANT std::uintptr_t kProtocolConstruct = S3RE_CODE(0x00606e00, Lobby_CLobbyProtocol_Construct);  // Lobby::CLobbyProtocol::CLobbyProtocol
S3RE_CODE_CONSTANT std::uintptr_t kHelperConstruct = S3RE_CODE(0x005c43c0, LobbyClient_CHelperThread_Construct);    // LobbyClient::priv::CHelperThread::CHelperThread
constexpr std::uintptr_t kThreadStart = 0x0060f390;        // Win32::CMessagedThread::Start
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;   // Win32::ThrowOutOfMemory (fastcall, line)

const std::uint32_t kHandlerVtableConstructing = vtables::kCLMMessageHandler;
const std::uint32_t kSessionVtable = vtables::kCLobbySession;
const std::uint32_t kHandlerVtable = vtables::kCLobbySession_messageHandler;

constexpr std::uint32_t kCapacity = 10;
constexpr std::uint32_t kGrow = 5;
constexpr std::uint32_t kFirstPort = 3343;
constexpr std::uint32_t kAddressInUse = 10048;  // WSAEADDRINUSE
constexpr std::uint32_t kProtocolArg = 250;
constexpr std::uint32_t kHelperArg = 1;
constexpr std::uint32_t kIfstreamArg = 1;
constexpr std::uint32_t kGuardBytes = 0x18;
constexpr std::uint32_t kProtocolBytes = 0x858;
constexpr std::uint32_t kHelperBytes = 0x4c;
constexpr std::int32_t kGuardLine = 263;
constexpr std::int32_t kProtocolLine = 296;
constexpr std::int32_t kHelperLine = 300;

constexpr std::size_t kStringAllocatorAt = 0x1f;  // [ebp-11h]: the frame byte the string takes

constexpr std::uint32_t kValue80Initial = 0x66;
constexpr std::uint32_t kValue118Initial = 2;
enum class Form { CapacityGrow, Bare, List };  // the members' constructors (the tests' stubs)

using VectorConstructFn = VectorBase*(__fastcall*)(VectorBase* self, void* edx, std::uint32_t capacity,
                                                   std::uint32_t grow);
using BareVectorConstructFn = VectorBase*(__fastcall*)(VectorBase* self, void* edx, std::uint32_t capacity);
using VectorDestroyFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx);

// A vector member: constructed (capacity, grow), its vtable set, its
// destructor for the unwinding.
void ConstructMember(Cleanups& c, VectorBase& vector, VectorConstructFn construct, std::uint32_t vtable,
                     VectorDestroyFn destroy) {
    construct(&vector, nullptr, kCapacity, kGrow);
    vector.vtable = vtable;
    c.Push(destroy, &vector);
}

// A vector member whose constructor takes the capacity only (the grow
// step and length set afterwards).
void ConstructMember(Cleanups& c, VectorBase& vector, BareVectorConstructFn construct, std::uint32_t vtable,
                     VectorDestroyFn destroy) {
    construct(&vector, nullptr, kCapacity);
    vector.length = 0;
    vector.grow = kGrow;
    vector.vtable = vtable;
    c.Push(destroy, &vector);
}

// The status message queue (WCQueue<CStatusMessage>, a WCPtrSList). Its
// constructor and destructor are the shared Watcom list members, declared
// with their files' own views of the list (watcom/list_iterators.cpp,
// slist_destructors.cpp; not yet the IsvSList the queue derives from).
void ConstructStatusQueue(Cleanups& c, framework::PtrSList& queue) {
    S3RE_CALL(0x005de110, watcom::IsvListConstructor_5de110)(reinterpret_cast<watcom::IsvListBase*>(&queue), nullptr);
    queue.allocator = nullptr;
    queue.deallocator = nullptr;
    queue.vtable = vtables::kWCQueue_CStatusMessage;
    c.Push(S3RE_CALL(0x005ddaf0, watcom::SListDestructor_5ddaf0), reinterpret_cast<watcom::SListObject*>(&queue));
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

int SocketErrorFilter(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCSocketErrorPointer, ".PAVCSocketError@Lobby@@");
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// The inner try: true when the socket is open; else *caught is the error.
bool TryOpen(LobbySession* self, std::uint32_t port, void** caught) {
    __try {
        self->Open(port);
        return true;
    } __except (SocketErrorFilter(GetExceptionInformation()->ExceptionRecord, caught)) {
        return false;
    }
}

// The loop; returns the error the inner catch rethrows (none: open).
void* OpenLoop(LobbySession* self) {
    std::uint32_t port = kFirstPort;
    for (;;) {
        void* error = nullptr;
        if (TryOpen(self, port, &error)) {
            return nullptr;
        }
        if (reinterpret_cast<framework::CException*>(error)->GetCode() != kAddressInUse) {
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
    void* caught = nullptr;
    void* rethrown = nullptr;
    __try {
        rethrown = OpenLoop(self);
    } __except (SocketErrorFilter(GetExceptionInformation()->ExceptionRecord, &caught)) {
        rethrown = caught;
    }
    if (rethrown != nullptr) {
        OnSocketInitFailed(self, reinterpret_cast<game::framework::CException*>(rethrown));  // the outer catch's body (outside its try)
    }
}

}  // namespace

// No stack arguments.
struct SessionConstructArgs {};

LobbySession* __fastcall SessionConstructBody(LobbySession* self, std::uint8_t* frame, const SessionConstructArgs* args);

__declspec(naked) LobbySession* __fastcall LobbyClient_CLobbySession_Construct(LobbySession* /*self*/, void* /*edx*/)
    S3RE_FRAME_THUNK(SessionConstructBody, 0x34, 0)

using SessionConstructFn = decltype(&LobbyClient_CLobbySession_Construct);

S3RE_HOOK_NAKED(0x005c4930, LobbyClient_CLobbySession_Construct, SessionConstructFn,
                Original_LobbyClient_CLobbySession_Construct, LobbyClient_CLobbySession_Construct);

// Purpose: builds the lobby session: its lists, its lock, the UDP socket
// (first free port from 3343), the protocol on top of it and the helper
// thread that runs it.
LobbySession* __fastcall SessionConstructBody(LobbySession* self, std::uint8_t* frame,
                                              const SessionConstructArgs* /*args*/) {
    LobbySession* const session = self;
    Cleanups c;
    Guarded(c, [&] {
        static_cast<lobby::CUDPSession*>(session)->Construct();
        c.Push(S3RE_CALL(kUdpDestroy, Lobby_CUDPSession_Destroy), session);
        session->handler.vtable = kHandlerVtableConstructing;
        session->lock = nullptr;
        session->helperThread = nullptr;
        session->connection = nullptr;
        session->server = 0;
        session->ownPlayer = 0;
        ConstructMember(c, session->indexServerAddresses, S3RE_CALL(0x005ddf90, watcom::VectorConstructor_5ddf90),
                        vtables::kWCValOrderedVector_CSocketAddress,
                        S3RE_CALL(0x005dd8a0, watcom::ElementVectorDestructor_5dd8a0));
        session->connectionLost = 0;
        session->protocolPending = 0;
        session->answerReceived = 0;
        session->answerCode = kValue80Initial;
        ConstructMember(c, session->patchFiles, S3RE_CALL(0x00428c10, watcom::BareVectorConstructor_428c10),
                        vtables::kWCValSortedVector_String,
                        S3RE_CALL(0x0044c980, watcom::StringVectorDestructor_44c980));
        ConstructMember(c, session->patchVersions, S3RE_CALL(0x00414510, watcom::VectorConstructor_414510),
                        vtables::kWCValOrderedVector_String,
                        S3RE_CALL(0x00409d50, watcom::StringVectorDestructor_409d50));
        ConstructMember(c, session->patchIds, S3RE_CALL(0x0044ce10, watcom::VectorConstructor_44ce10),
                        vtables::kUIntVector, S3RE_CALL(0x0044caa0, watcom::VectorDestructor_44caa0));
        ConstructMember(c, session->serverData, S3RE_CALL(0x005de010, watcom::VectorConstructor_5de010),
                        vtables::kWCValOrderedVector_CServerData,
                        S3RE_CALL(0x005dd9c0, watcom::ElementVectorDestructor_5dd9c0));
        ConstructMember(c, session->serverAddresses, S3RE_CALL(0x005ddf90, watcom::VectorConstructor_5ddf90),
                        vtables::kWCValOrderedVector_CSocketAddress,
                        S3RE_CALL(0x005dd8a0, watcom::ElementVectorDestructor_5dd8a0));
        session->indexServer = 0;
        session->lobbyServer = 0;
        session->logonRetval = kValue118Initial;
        ConstructMember(c, session->groups, S3RE_CALL(0x00458500, watcom::VectorConstructor_458500),
                        vtables::kWCValSortedVector_CGroup,
                        S3RE_CALL(0x0044c580, watcom::ElementVectorDestructor_44c580));
        ConstructMember(c, session->privateChats, S3RE_CALL(0x005df8d0, watcom::BareVectorConstructor_5df8d0),
                        vtables::kWCValOrderedVector_CPrivateChat,
                        S3RE_CALL(0x0044cb20, watcom::ElementVectorDestructor_44cb20));
        ConstructMember(c, session->chatMessages, S3RE_CALL(0x0044ce90, watcom::VectorConstructor_44ce90),
                        vtables::kWCValOrderedVector_CChatMessage,
                        S3RE_CALL(0x0044cbe0, watcom::ElementVectorDestructor_44cbe0));
        ConstructMember(c, session->ignoredPlayers, S3RE_CALL(0x0044ce10, watcom::VectorConstructor_44ce10),
                        vtables::kWCValSortedVector_uint, S3RE_CALL(0x00457a10, watcom::VectorDestructor_457a10));
        ConstructStatusQueue(c, session->statusList);
        session->textId = 0xFFFFFFFFu;
        String& text = session->text;
        text.allocator = frame[kStringAllocatorAt];
        text.Tidy(0);
        c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &text);
        ConstructMember(c, session->textArguments, S3RE_CALL(0x00414510, watcom::VectorConstructor_414510),
                        vtables::kWCValOrderedVector_String,
                        S3RE_CALL(0x00409d50, watcom::StringVectorDestructor_409d50));
        session->chatLogEnabled = 0;
        S3RE_CALL(kIfstreamConstruct, msvc6::old_ios::Host_Ofstream_Ctor)(
            reinterpret_cast<s3re::msvc6::old_ios::Ostream*>(session->chatLog), nullptr, kIfstreamArg);
        c.Push(S3RE_CALL(kIfstreamDestroy, msvc6::IfstreamCompleteDestructor), session->chatLog);
        ConstructMember(c, session->chatBacklog, S3RE_CALL(0x0044ce90, watcom::VectorConstructor_44ce90),
                        vtables::kWCValOrderedVector_CChatMessage,
                        S3RE_CALL(0x0044cbe0, watcom::ElementVectorDestructor_44cbe0));
        session->vtable = kSessionVtable;
        session->handler.vtable = kHandlerVtable;

        session->lock = static_cast<framework::CCriticalSection*>(
            NewObject(c, kGuardBytes, S3RE_CALL(kGuardConstruct, Win32_CCriticalSection_Construct)));
        if (session->lock == nullptr) {
            ThrowOutOfMemory(texts::kLpGuard.c_str(), kGuardLine);
        }
        OpenSocket(session);
        // The protocol's listener is the session's message handler part
        // (+0x48; its virtual functions are the handlers), its second
        // argument the address of the session's own socket address (kept
        // as a number, CLobbyProtocol +0x40).
        auto* const handler = reinterpret_cast<framework::MessageHandlerVirtuals*>(
            session != nullptr ? &session->handler : nullptr);
        const auto local = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&session->local));
        session->connection =
            NewObject(c, kProtocolBytes, S3RE_CALL(kProtocolConstruct, Lobby_CLobbyProtocol_Construct), handler, local,
                      kProtocolArg);
        if (session->connection == nullptr) {
            ThrowOutOfMemory(texts::kLpProtocol.c_str(), kProtocolLine);
        }
        session->helperThread =
            NewObject(c, kHelperBytes, S3RE_CALL(kHelperConstruct, LobbyClient_CHelperThread_Construct),
                      session->connection, self, session->lock, kHelperArg);
        if (session->helperThread == nullptr) {
            ThrowOutOfMemory(texts::kLpHelperThread.c_str(), kHelperLine);
        }
        reinterpret_cast<framework::CMessagedThread*>(session->helperThread)
            ->Start(framework::AppThread());
    });
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the constructor on a random 0x24c-byte block in the scene kit's
// scene. Stubs: every member's constructor (a random word at the member)
// and destructor, the base, the ifstream, the critical section, protocol
// and helper constructors (their block, or 0 one time in sixteen: the
// out-of-memory throws), Open (throws a Lobby::CSocketError* one time in
// three, address in use or another code), the thread start, the thrower.
// The error object is a fake in the scene with a logging deleting
// destructor. Real: operator new / delete (the scene heap), the string's
// _Tidy, the error code, DebugLog. Any stub may throw a CHResult* (one
// throw per run). Compared: EAX, the exception, the stub calls, the heap
// log and arena, the scene.
// ---------------------------------------------------------------------------

namespace {

template <class T>
T& Field(std::uint32_t self, std::uint32_t offset) {
    return *static_cast<T*>(Pointer(self + offset));  // raw-ok
}

using namespace lobby_handlers::testing;

constexpr std::uint32_t kErrorAt = 0x2f00;      // the fake CSocketError in the scene
constexpr std::uint32_t kErrorVtableAt = 0x2f40;

void* __fastcall LoggingDelete(void* self, void*, std::uint32_t flags) {
    test::scene::Log({0xde1e7e00u, test::scene::Norm(Address(self)), flags});
    return self;
}

void ThrowSocketError() {
    test::Rng& rng = test::scene::Current().rng;
    const std::uint32_t error = test::scene::SceneAt(kErrorAt);
    Field<std::uint32_t>(error, 0) = test::scene::SceneAt(kErrorVtableAt);
    Field<std::uint32_t>(test::scene::SceneAt(kErrorVtableAt), 0) = Address(reinterpret_cast<void*>(&LoggingDelete));
    Field<std::uint32_t>(error, 0x18) = rng.Chance(2, 3) ? kAddressInUse : rng.Next32();
    void* thrown = Pointer(error);
    msvc6::ThrowObject(&thrown, throw_info::kCSocketErrorPointer);
}

template <std::uintptr_t Address_>
void InstallMember(test::CalleeStubs& stubs, Form form) {
    using A = const std::uint32_t*;
    auto construct = [](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        Field<std::uint32_t>(Address(w) + s, 4) = test::scene::Current().rng.Next32();
        return Address(w) + s;
    };
    switch (form) {
    case Form::CapacityGrow:
        stubs.Install<2, Address_>(construct);
        break;
    case Form::Bare:
        stubs.Install<1, Address_>(construct);
        break;
    case Form::List:
        stubs.Install<0, Address_>(construct);
        break;
    }
}

void InstallStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    auto blockOrNull = [](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        return test::scene::Current().rng.Chance(1, 16) ? 0u : Address(w) + s;
    };
    stubs.Install<0, kUdpConstruct>(plain);
    stubs.Install<0, kUdpDestroy>(plain);
    InstallMember<0x005ddf90>(stubs, Form::CapacityGrow);
    InstallMember<0x00428c10>(stubs, Form::Bare);
    InstallMember<0x00414510>(stubs, Form::CapacityGrow);
    InstallMember<0x0044ce10>(stubs, Form::CapacityGrow);
    InstallMember<0x005de010>(stubs, Form::CapacityGrow);
    InstallMember<0x00458500>(stubs, Form::CapacityGrow);
    InstallMember<0x005df8d0>(stubs, Form::Bare);
    InstallMember<0x0044ce90>(stubs, Form::CapacityGrow);
    InstallMember<0x005de110>(stubs, Form::List);
    stubs.Install<0, 0x005dd8a0>(plain);
    stubs.Install<0, 0x0044c980>(plain);
    stubs.Install<0, 0x00409d50>(plain);
    stubs.Install<0, 0x0044caa0>(plain);
    stubs.Install<0, 0x005dd9c0>(plain);
    stubs.Install<0, 0x0044c580>(plain);
    stubs.Install<0, 0x0044cb20>(plain);
    stubs.Install<0, 0x0044cbe0>(plain);
    stubs.Install<0, 0x00457a10>(plain);
    stubs.Install<0, 0x005ddaf0>(plain);
    stubs.Install<1, kIfstreamConstruct>(plain);
    stubs.Install<0, kIfstreamDestroy>(plain);
    stubs.Install<0, kGuardConstruct>(blockOrNull);
    stubs.Install<3, kProtocolConstruct>(blockOrNull);
    stubs.Install<4, kHelperConstruct>(blockOrNull);
    stubs.Install<1, kThreadStart>(plain);
    stubs.Install<1, kThrowOutOfMemory>([](CGameData*, std::uint32_t, A) -> std::uint32_t {
        ++g_calls;
        ThrowGameException();
        return 0;
    });
    stubs.Install<1, kSocketOpen>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        if (test::scene::Current().rng.Chance(1, 3)) {
            ThrowSocketError();
        }
        return test::scene::Current().rng.Next32();
    });
}

void Compare(test::Context& ctx, SessionConstructFn original, SessionConstructFn ours, int cases) {
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(40) : 0;
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        auto run = [&](SessionConstructFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs);
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return Address(f(reinterpret_cast<LobbySession*>(test::scene::ScenePtr(0)), nullptr));
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "session constructor", i)) {
            return;
        }
    }
}

// Wrong: +0x80 one higher.
LobbySession* __fastcall WrongConstruct(LobbySession* self, void* edx) {
    LobbySession* const result = LobbyClient_CLobbySession_Construct(self, edx);
    self->answerCode = kValue80Initial + 1;
    return result;
}

}  // namespace

S3RE_TEST(LobbySessionConstruct_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_Construct,
            &LobbyClient_CLobbySession_Construct, 3000);
}

S3RE_TEST(LobbySessionConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_Construct, &WrongConstruct, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
