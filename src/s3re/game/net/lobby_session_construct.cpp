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

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
std::uint32_t __fastcall Lobby_CUDPSession_Open(s3re::game::lobby::CUDPSession* self, void*,
                                                std::uint32_t port);  // game/net/lobby_udp_session.cpp
std::uint32_t __fastcall GetMemberDword18(void* self, void*);         // game/framework/win32_exception_copies.cpp
void* __fastcall Lobby_CUDPSession_Construct(s3re::game::lobby::CUDPSession* self, void*);      // game/net/lobby_udp_session.cpp
std::uint32_t __fastcall Win32_CMessagedThread_Start(void* self, void*,
                                                     void* parent);  // game/framework/win32_thread_members.cpp
}  // namespace s3re::game
namespace s3re::msvc6::old_ios {
::s3re::msvc6::old_ios::Ostream* __fastcall Host_Ofstream_Ctor(
    ::s3re::msvc6::old_ios::Ostream* self, void*, std::int32_t mostDerived);  // msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios
namespace s3re::game {
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game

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
constexpr std::uintptr_t kErrorCode = 0x00613900;          // GetMemberDword18 (CSocketError's code)
S3RE_CODE_CONSTANT std::uintptr_t kProtocolConstruct = S3RE_CODE(0x00606e00, Lobby_CLobbyProtocol_Construct);  // Lobby::CLobbyProtocol::CLobbyProtocol
S3RE_CODE_CONSTANT std::uintptr_t kHelperConstruct = S3RE_CODE(0x005c43c0, LobbyClient_CHelperThread_Construct);    // LobbyClient::priv::CHelperThread::CHelperThread
constexpr std::uintptr_t kThreadStart = 0x0060f390;        // Win32::CMessagedThread::Start
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;   // Win32::ThrowOutOfMemory (fastcall, line)
constexpr std::uintptr_t kDebugLog = 0x00428720;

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
enum class Form { CapacityGrow, Bare, List };

struct Member {
    std::uintptr_t construct;
    Form form;
    std::uint32_t vtable;
    std::uintptr_t destroy;
};

const Member kAddresses60{S3RE_CODE(0x005ddf90, VectorConstructor_5ddf90), Form::CapacityGrow, vtables::kWCValOrderedVector_CSocketAddress, S3RE_CODE(0x005dd8a0, ElementVectorDestructor_5dd8a0)};
const Member kStrings84{S3RE_CODE(0x00428c10, BareVectorConstructor_428c10), Form::Bare, vtables::kWCValSortedVector_String, S3RE_CODE(0x0044c980, StringVectorDestructor_44c980)};
const Member kStringsA0{S3RE_CODE(0x00414510, VectorConstructor_414510), Form::CapacityGrow, vtables::kWCValOrderedVector_String, S3RE_CODE(0x00409d50, StringVectorDestructor_409d50)};
const Member kIdsBC{S3RE_CODE(0x0044ce10, VectorConstructor_44ce10), Form::CapacityGrow, vtables::kUIntVector, S3RE_CODE(0x0044caa0, VectorDestructor_44caa0)};
const Member kServersDC{S3RE_CODE(0x005de010, VectorConstructor_5de010), Form::CapacityGrow, vtables::kWCValOrderedVector_CServerData, S3RE_CODE(0x005dd9c0, ElementVectorDestructor_5dd9c0)};
const Member kAddressesF8{S3RE_CODE(0x005ddf90, VectorConstructor_5ddf90), Form::CapacityGrow, vtables::kWCValOrderedVector_CSocketAddress, S3RE_CODE(0x005dd8a0, ElementVectorDestructor_5dd8a0)};
const Member kGroups{S3RE_CODE(0x00458500, VectorConstructor_458500), Form::CapacityGrow, vtables::kWCValSortedVector_CGroup, S3RE_CODE(0x0044c580, ElementVectorDestructor_44c580)};
const Member kPrivateChats{S3RE_CODE(0x005df8d0, BareVectorConstructor_5df8d0), Form::Bare, vtables::kWCValOrderedVector_CPrivateChat, S3RE_CODE(0x0044cb20, ElementVectorDestructor_44cb20)};
const Member kChatMessages{S3RE_CODE(0x0044ce90, VectorConstructor_44ce90), Form::CapacityGrow, vtables::kWCValOrderedVector_CChatMessage, S3RE_CODE(0x0044cbe0, ElementVectorDestructor_44cbe0)};
const Member kIds170{S3RE_CODE(0x0044ce10, VectorConstructor_44ce10), Form::CapacityGrow, vtables::kWCValSortedVector_uint, S3RE_CODE(0x00457a10, VectorDestructor_457a10)};
const Member kStatusMessages{S3RE_CODE(0x005de110, IsvListConstructor_5de110), Form::List, vtables::kWCQueue_CStatusMessage, S3RE_CODE(0x005ddaf0, SListDestructor_5ddaf0)};
const Member kStrings1b8{S3RE_CODE(0x00414510, VectorConstructor_414510), Form::CapacityGrow, vtables::kWCValOrderedVector_String, S3RE_CODE(0x00409d50, StringVectorDestructor_409d50)};
const Member kChatMessages230{S3RE_CODE(0x0044ce90, VectorConstructor_44ce90), Form::CapacityGrow, vtables::kWCValOrderedVector_CChatMessage, S3RE_CODE(0x0044cbe0, ElementVectorDestructor_44cbe0)};

// A vector or the status message queue, with its destructor for the unwinding.
void ConstructMember(Cleanups& c, VectorBase& vector, const Member& m) {
    if (m.form == Form::CapacityGrow) {
        Call(m.construct, &vector, kCapacity, kGrow);
    } else {
        Call(m.construct, &vector, kCapacity);
        vector.length = 0;
        vector.grow = kGrow;
    }
    vector.vtable = m.vtable;
    c.Push(m.destroy, &vector);
}

void ConstructMember(Cleanups& c, framework::PtrSList& queue, const Member& m) {
    Call(m.construct, &queue);
    queue.allocator = nullptr;
    queue.deallocator = nullptr;
    queue.vtable = m.vtable;
    c.Push(m.destroy, &queue);
}

std::uint32_t __fastcall FreeBlock(std::uint32_t block, void*) {
    return msvc6::GameOperatorDelete(Pointer(block));
}

void ThrowOutOfMemory(const char* what, std::int32_t line) {
    S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(what, texts::kLobbyClientSourceFile.c_str(), line);
}

// new + constructor, the block freed if the constructor throws; 0 without a
// block.
template <class... Args>
std::uint32_t NewObject(Cleanups& c, std::uint32_t bytes, std::uintptr_t construct, Args... args) {
    void* const block = msvc6::GameOperatorNew(bytes);
    c.Push(Address(&FreeBlock), block);
    std::uint32_t made = 0;
    if (block != nullptr) {
        made = Call(construct, block, args...);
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
        Call(S3RE_CALL(kSocketOpen, Lobby_CUDPSession_Open), self, port);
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
        if (Call(S3RE_CALL(kErrorCode, GetMemberDword18), error) != kAddressInUse) {
            return error;  // throw;
        }
        msvc6::DeleteCaughtException(error);
        ++port;
    }
}

void OnSocketInitFailed(LobbySession* self, void* error) {
    using DebugLogFn = void(__cdecl*)(const char* format, ...);
    S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, DebugLogFn)(texts::kLogSocketInitFailed.c_str(),
                                                         Call(S3RE_CALL(kErrorCode, GetMemberDword18), error));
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
        OnSocketInitFailed(self, rethrown);  // the outer catch's body (outside its try)
    }
}

// The application object's virtual base (0 without one).
std::uint32_t AppVirtualBase() {
    std::uint8_t* const app = g_app.get();
    if (app == nullptr) {
        return 0;
    }
    const std::uint32_t vbtable = *reinterpret_cast<const std::uint32_t*>(app + 4);  // raw-ok: its vbtable
    return Address(app) + 4 + *static_cast<const std::uint32_t*>(Pointer(vbtable + 4));
}

}  // namespace

void LobbyClient_CLobbySession_Construct();
std::uint32_t __fastcall SessionConstructBody(std::uint32_t self, std::uint8_t* frame, const std::uint32_t* args);

S3RE_FRAME_THUNK(LobbyClient_CLobbySession_Construct, SessionConstructBody, 0x34, 0)

using SessionConstructFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);

S3RE_HOOK_NAKED(0x005c4930, LobbyClient_CLobbySession_Construct, SessionConstructFn,
                Original_LobbyClient_CLobbySession_Construct, LobbyClient_CLobbySession_Construct);

// Purpose: builds the lobby session: its lists, its lock, the UDP socket
// (first free port from 3343), the protocol on top of it and the helper
// thread that runs it.
std::uint32_t __fastcall SessionConstructBody(std::uint32_t self, std::uint8_t* frame, const std::uint32_t* /*args*/) {
    auto* const session = static_cast<LobbySession*>(Pointer(self));
    Cleanups c;
    Guarded(c, [&] {
        Call(S3RE_CALL(kUdpConstruct, Lobby_CUDPSession_Construct), self);
        c.Push(kUdpDestroy, self);
        session->vtable48 = kHandlerVtableConstructing;
        session->lock = nullptr;
        session->helperThread = nullptr;
        session->connection = nullptr;
        session->connectionArg = 0;
        session->ownPlayer = 0;
        ConstructMember(c, session->indexServerAddresses, kAddresses60);
        session->connectionLost = 0;
        session->protocolPending = 0;
        session->answerReceived = 0;
        session->answerCode = kValue80Initial;
        ConstructMember(c, session->patchFiles, kStrings84);
        ConstructMember(c, session->patchVersions, kStringsA0);
        ConstructMember(c, session->patchIds, kIdsBC);
        ConstructMember(c, session->serverData, kServersDC);
        ConstructMember(c, session->serverAddresses, kAddressesF8);
        session->indexServer = 0;
        session->lobbyServer = 0;
        session->logonRetval = kValue118Initial;
        ConstructMember(c, session->groups, kGroups);
        ConstructMember(c, session->privateChats, kPrivateChats);
        ConstructMember(c, session->chatMessages, kChatMessages);
        ConstructMember(c, session->ignoredPlayers, kIds170);
        ConstructMember(c, session->statusList, kStatusMessages);
        session->textId = 0xFFFFFFFFu;
        String& text = session->text;
        text.allocator = frame[kStringAllocatorAt];
        text.Tidy(0);
        c.Push(kStringDestroy, &text);
        ConstructMember(c, session->textArguments, kStrings1b8);
        session->chatLogEnabled = 0;
        Call(S3RE_CALL(kIfstreamConstruct, msvc6::old_ios::Host_Ofstream_Ctor), session->chatLog, kIfstreamArg);
        c.Push(kIfstreamDestroy, session->chatLog);
        ConstructMember(c, session->chatBacklog, kChatMessages230);
        session->vtable = kSessionVtable;
        session->vtable48 = kHandlerVtable;

        session->lock = static_cast<framework::CCriticalSection*>(Pointer(NewObject(c, kGuardBytes, kGuardConstruct)));
        if (session->lock == nullptr) {
            ThrowOutOfMemory(texts::kLpGuard.c_str(), kGuardLine);
        }
        OpenSocket(session);
        const std::uint32_t handler = session != nullptr ? Address(&session->vtable48) : 0;
        session->connection = static_cast<lobby_protocol::LobbyProtocol*>(
            Pointer(NewObject(c, kProtocolBytes, kProtocolConstruct, handler, Address(session->unk04), kProtocolArg)));
        if (session->connection == nullptr) {
            ThrowOutOfMemory(texts::kLpProtocol.c_str(), kProtocolLine);
        }
        session->helperThread = static_cast<lobby::HelperThread*>(
            Pointer(NewObject(c, kHelperBytes, kHelperConstruct, Address(session->connection), self,
                              Address(session->lock), kHelperArg)));
        if (session->helperThread == nullptr) {
            ThrowOutOfMemory(texts::kLpHelperThread.c_str(), kHelperLine);
        }
        Call(S3RE_CALL(kThreadStart, Win32_CMessagedThread_Start), session->helperThread, AppVirtualBase());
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
    S3RE_CALL(0x0061f027, msvc6::Crt_CxxThrowException)(&thrown,
        reinterpret_cast<const void*>(throw_info::kCSocketErrorPointer));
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
                return f(test::scene::SceneAt(0), nullptr);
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
std::uint32_t __fastcall WrongConstruct(std::uint32_t self, void* edx) {
    const std::uint32_t result = reinterpret_cast<SessionConstructFn>(&LobbyClient_CLobbySession_Construct)(self, edx);
    static_cast<LobbySession*>(Pointer(self))->answerCode = kValue80Initial + 1;
    return result;
}

}  // namespace

S3RE_TEST(LobbySessionConstruct_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_Construct,
            reinterpret_cast<SessionConstructFn>(&LobbyClient_CLobbySession_Construct), 3000);
}

S3RE_TEST(LobbySessionConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_Construct, &WrongConstruct, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
