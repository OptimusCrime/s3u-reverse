// LobbyClient::priv::CLobbySession's destructor and the stop of its helper
// thread (the code between DirectX\Dsound.cpp and Dirk\lobbyclient.cpp;
// layout lobby::LobbySession in lobby_client_layout.h). All thiscall;
// names are ours.
//
// StopHelperThread (0x005c4f30, was Win32_sub_5c4f30; the code at 0x5c4f9e
//   is part of it, a false start after the catch): with a helper thread
//   (+0x50): in a try block, WM_QUIT posted to it (Win32::CMessagedThread::
//   PostThreadMessage 0x60f480 (0x12, 0, 0)) and its CThread base's slot 0
//   (5000, 1) (Win32::CWin32Waitable::Wait: up to 5 s); a Win32::CHResult*
//   caught there is deleted (its slot 0 with 1). Then, with a thread still
//   at +0x50, its deleting destructor (the slot 0 of the vtable 4 bytes
//   after the CThread base, with 1); +0x50 = 0. EAX: the deleting
//   destructor's, or 0 without a thread.
// ~CLobbySession (0x005c4d30): the vtables 0x65d0c4 (+0) and 0x65d01c
//   (+0x48); StopHelperThread; 0x44d4e0 (0) on the group vector at +0x11c
//   and its count +0x130 = 0; the connection (+0x54) deleted (its slot 0
//   with 1) and +0x54 = 0; the critical section (+0x4c) destroyed
//   (Win32::CCriticalSection::~CCriticalSection 0x60d660) and freed
//   (operator delete 0x61e4ef) and +0x4c = 0; 0x5ee520; then the members
//   from the last to the first, each Watcom vector by its base vtable and
//   base destructor (table kMembers below), the string at +0x1a8 by erase
//   (0, npos) and _Tidy(1), the stream at +0x1e0 by 0x61cd79 / ios::~ios
//   0x61cb9e; last Lobby::CUDPSession::~CUDPSession (0x5ee0e0) on the
//   object. EAX: ~CUDPSession's. The original's unwind table (17 states)
//   runs the out-of-line destructors of the members not destroyed yet when
//   one of these calls throws; ours does the same (Unwind, a __finally).

#include "game/framework/thread_layout.h"
#include "game/net/lobby_udp_session_layout.h"
#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"

#if S3RE_WITH_TESTS
#include <excpt.h>
#endif

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __fastcall OfstreamCompleteDestructor(old_ios::Ofstream* self, void*);  // msvc6/deleting_destructors.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
std::uint32_t __fastcall Win32_CMessagedThread_PostThreadMessage(
    s3re::game::framework::CMessagedThread* self, void*, std::uint32_t message, std::uintptr_t wParam,
    std::uintptr_t lParam);  // game/framework/win32_synchronize.cpp
void __fastcall Lobby_CUDPSession_Destroy(s3re::game::lobby::CUDPSession* self, void*);  // game/net/lobby_udp_session.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyGroupVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                     std::uint32_t n);  // watcom/lobby_record_vectors.cpp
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
namespace s3re::msvc6::old_ios {
void __fastcall Host_Ofstream_Dtor(IosPlaceOf<Ofstream>* self, void*);    // msvc6/host_crt_iostream.cpp
void __fastcall Host_Ios_Dtor(::s3re::msvc6::old_ios::Ios* self, void*);  // msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios

namespace s3re::game {

using lobby::LobbySession;

using Session0Fn = std::uint32_t(__fastcall*)(s3re::game::lobby::LobbySession* self, void* edx);
using Session1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Session2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);

void __fastcall LobbyClient_CLobbySession_StopHelperThread(lobby::LobbySession* self, void* edx);
void __fastcall LobbyClient_CLobbySession_Destroy(s3re::game::lobby::LobbySession* self, void* edx);

namespace {

constexpr std::uintptr_t kPostThreadMessage = 0x0060f480;  // Win32::CMessagedThread::PostThreadMessage
constexpr std::uint32_t kWmQuit = 0x12;
constexpr std::uint32_t kStopWaitMilliseconds = 5000;
constexpr std::uint32_t kThreadBaseEntry = 1;  // the helper thread's vbtable entry of its CThread base

constexpr std::uintptr_t kGroupsClear = 0x0044d4e0;     // on the group vector at +0x11c (0)
constexpr std::uintptr_t kSession5ee520 = 0x005ee520;   // a Lobby::CUDPSession member (closes the socket?)
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);  // the string's unwind action
constexpr std::uintptr_t kStreamDestroy = 0x0061cd79;   // the stream at +0x1e0: its destructor ...
constexpr std::uintptr_t kIosDestroy = 0x0061cb9e;      // ... and ios::~ios
constexpr std::uint32_t kDeleteFlag = 1;

#if S3RE_WITH_TESTS
std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
std::uint8_t* Bytes(void* p) { return static_cast<std::uint8_t*>(p); }
std::uint32_t& At(void* p, std::int32_t offset) { return *reinterpret_cast<std::uint32_t*>(Bytes(p) + offset); }
#endif  // S3RE_WITH_TESTS

int CatchCHResult(msvc6::Thrown info, framework::CException** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(info, type_descriptor::kCHResultPointer, ".PAVCHResult@Win32@@");
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// The quit message and the wait for the thread's end.
void QuitAndWait(framework::CMessagedThread* thread) {
    thread->Post(kWmQuit, 0, 0);
    thread->Wait(kStopWaitMilliseconds, 1);
}

// The unwind states of the destructor's last part, where the members are
// destroyed (each state: the members Unwind destroys from it on are still alive).
constexpr std::int32_t kStateStart = 15;
constexpr std::int32_t kStateStream = 13;
constexpr std::int32_t kStateTextErase = 16;
constexpr std::int32_t kStateTextTidy = 11;
constexpr std::int32_t kStateDone = -1;

// The unwinding: per state, the member's out-of-line destructor, then on to
// the state before it. (State 0, ~CUDPSession, is the C++ destructor's own,
// see ~LobbySession.)
void Unwind(LobbySession* session, std::int32_t state) {
    if (state == kStateTextErase) {
        session->text.TidyFree();
        state = kStateTextTidy;
    }
    switch (state) {
        case 15:
            S3RE_CALL(0x0044cbe0, watcom::ElementVectorDestructor_44cbe0)(&session->chatBacklog, nullptr);
            [[fallthrough]];
        case 14:
            S3RE_CALL(0x00411520, msvc6::OfstreamCompleteDestructor)(session->chatLog.get(), nullptr);
            [[fallthrough]];
        case 13:
            S3RE_CALL(0x00409d50, watcom::StringVectorDestructor_409d50)(session->textArguments->Plain(), nullptr);
            [[fallthrough]];
        case 12:
            session->text.Destroy();
            [[fallthrough]];
        case 11:
            S3RE_CALL(0x005ddaf0, watcom::SListDestructor_5ddaf0)(session->statusList.get(), nullptr);
            [[fallthrough]];
        case 10:
            S3RE_CALL(0x00457a10, watcom::VectorDestructor_457a10)(&session->ignoredPlayers, nullptr);
            [[fallthrough]];
        case 9:
            S3RE_CALL(0x0044cbe0, watcom::ElementVectorDestructor_44cbe0)(&session->chatMessages, nullptr);
            [[fallthrough]];
        case 8:
            S3RE_CALL(0x0044cb20, watcom::ElementVectorDestructor_44cb20)(&session->privateChats, nullptr);
            [[fallthrough]];
        case 7:
            S3RE_CALL(0x0044c580, watcom::ElementVectorDestructor_44c580)(&session->groups, nullptr);
            [[fallthrough]];
        case 6:
            S3RE_CALL(0x005dd8a0, watcom::ElementVectorDestructor_5dd8a0)(session->serverAddresses->Plain(), nullptr);
            [[fallthrough]];
        case 5:
            S3RE_CALL(0x005dd9c0, watcom::ElementVectorDestructor_5dd9c0)(session->serverData->Plain(), nullptr);
            [[fallthrough]];
        case 4:
            S3RE_CALL(0x0044caa0, watcom::VectorDestructor_44caa0)(session->patchIds->Plain(), nullptr);
            [[fallthrough]];
        case 3:
            S3RE_CALL(0x00409d50, watcom::StringVectorDestructor_409d50)(session->patchVersions->Plain(), nullptr);
            [[fallthrough]];
        case 2:
            S3RE_CALL(0x0044c980, watcom::StringVectorDestructor_44c980)(session->patchFiles->Plain(), nullptr);
            [[fallthrough]];
        case 1:
            S3RE_CALL(0x005dd8a0, watcom::ElementVectorDestructor_5dd8a0)(session->indexServerAddresses->Plain(),
                                                                          nullptr);
            break;
        default:
            break;
    }
}

// A member's own destructor; `left`: the state while it runs.
template <typename Object>
void DestroyMember(volatile std::int32_t* state, std::int32_t left, Object* member) {
    *state = left;
    watcom::DestroyInPlace(member);
}

// The destructor's body up to ~CUDPSession, run with the unwind state in
// *state.
void DestroyMembers(LobbySession* session, volatile std::int32_t* state) {
    session->StopHelperThread();
    S3RE_CALL(kGroupsClear, watcom::LobbyGroupVector_BareResize)(
        &session->groups, nullptr, 0);
    session->groups.length = 0;
    if (session->connection != nullptr) {
        framework::DestructorOf(session->connection).DeletingDestructor(kDeleteFlag);
    }
    framework::CCriticalSection* const section = session->lock;
    session->connection = nullptr;
    if (section != nullptr) {
        section->Destroy();
        msvc6::GameOperatorDelete(section);
    }
    session->lock = nullptr;
    session->Close();
    using ChatVector = watcom::WCValOrderedVector<lobby::ChatMessage>;
    DestroyMember(state, 14, watcom::VectorOf<ChatVector>(&session->chatBacklog));
    *state = kStateStream;
    msvc6::old_ios::Ofstream* const log = session->chatLog.get();
    msvc6::old_ios::DestroyWholeStream(log, S3RE_CALL(kStreamDestroy, msvc6::old_ios::Host_Ofstream_Dtor),
                                       S3RE_CALL(kIosDestroy, msvc6::old_ios::Host_Ios_Dtor));
    DestroyMember(state, 12, session->textArguments.get());
    *state = kStateTextErase;
    session->text.Erase(0, msvc6::detail::Npos());
    *state = kStateTextTidy;
    session->text.Tidy(1);
    DestroyMember(state, 10, session->statusList.get());
    DestroyMember(state, 9, watcom::VectorOf<watcom::WCValSortedVector<std::uint32_t>>(&session->ignoredPlayers));
    DestroyMember(state, 8, watcom::VectorOf<ChatVector>(&session->chatMessages));
    DestroyMember(state, 7, watcom::VectorOf<watcom::WCValOrderedVector<lobby::PrivateChat>>(&session->privateChats));
    DestroyMember(state, 6, watcom::VectorOf<watcom::WCValSortedVector<lobby::Group>>(&session->groups));
    DestroyMember(state, 5, session->serverAddresses.get());
    DestroyMember(state, 4, session->serverData.get());
    DestroyMember(state, 3, session->patchIds.get());
    DestroyMember(state, 2, session->patchVersions.get());
    DestroyMember(state, 1, session->patchFiles.get());
    DestroyMember(state, 0, session->indexServerAddresses.get());
    *state = kStateDone;
}

// The same with the members left when something throws destroyed, as the
// original's frame does.
void DestroySessionMembers(LobbySession* session) {
    volatile std::int32_t state = kStateStart;
    S3RE_TRY {
        DestroyMembers(session, &state);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Unwind(session, state);
        }
    } S3RE_END;
}

}  // namespace

S3RE_HOOK(0x005c4f30, LobbyClient_CLobbySession_StopHelperThread,decltype(&LobbyClient_CLobbySession_StopHelperThread),
          Original_LobbyClient_CLobbySession_StopHelperThread, LobbyClient_CLobbySession_StopHelperThread);

// Purpose: stops the session's helper thread (a quit message, up to five
// seconds' wait) and deletes it.
void __fastcall LobbyClient_CLobbySession_StopHelperThread(lobby::LobbySession* self, void* /*edx*/) {
    LobbySession* const session = self;
    if (session->helperThread != nullptr) {
        framework::CException* error = nullptr;
        S3RE_TRY_CATCH {
            QuitAndWait(session->helperThread);
        } S3RE_CATCH(CatchCHResult(S3RE_THROWN, &error)) {
            if (error != nullptr) {
                msvc6::DeleteCaughtException(error);
            }
        } S3RE_CATCH_END
        if (session->helperThread != nullptr) {
            delete static_cast<framework::CThread*>(session->helperThread);
        }
    }
    session->helperThread = nullptr;
}

S3RE_HOOK(0x005c4d30, LobbyClient_CLobbySession_Destroy, decltype(&LobbyClient_CLobbySession_Destroy), Original_LobbyClient_CLobbySession_Destroy,
          LobbyClient_CLobbySession_Destroy);

// Purpose: destructor of the lobby client's session: stops its helper
// thread, deletes the connection and the lock, and destroys its lists.
void __fastcall LobbyClient_CLobbySession_Destroy(LobbySession* session, void* /*edx*/) {
    session->LobbySession::~LobbySession();
}

lobby::LobbySession::~LobbySession() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(static_cast<CUDPSession*>(this), kCLobbySession);
    S3RE_ORIGINAL_VTABLE(static_cast<CLMMessageHandler*>(this), kCLobbySession_messageHandler);
    msvc6::DestroyingBaseOnFault([this] { DestroySessionMembers(this); },
                                 [this] { this->CUDPSession::~CUDPSession(); });
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbySessionLifetime: both functions on a session at world + 0x40 (random
// bytes, 0x300 of them; its lists see kLists) with recording callee stubs
// for every callee but the lists' destructors and the UDP socket base's; the
// helper thread at world + 0x400 with a vbtable of random offsets and
// vtables of ours (recorded), the connection's vtable likewise. The lock
// pointer: a block of the game's heap or 0 (the free compared by the
// calls' ECX, relative to the block). One call per case may throw (a
// CHResult*, which StopHelperThread catches, or a CTimeout*); the test
// catches what comes out. Compared: EAX (relative), whether it threw, the
// calls in order, the world.

namespace {

constexpr std::uintptr_t kStringTidy = 0x00402170;      // std::string::_Tidy(free)

constexpr std::uintptr_t kStringErase = 0x00407b10;     // std::string::erase(pos, n)

constexpr std::uintptr_t kSectionDestroy = 0x0060d660;  // Win32::CCriticalSection::~CCriticalSection

constexpr std::uintptr_t kStopHelperThread = 0x005c4f30;   // CLobbySession::StopHelperThread (ours)

constexpr std::uintptr_t kWSACleanup = 0x005ec900;  // ~CUDPSession's WinSock wrapper

constexpr std::uint32_t kWorldBytes = 0x600;
constexpr std::uint32_t kObjectAt = 0x40;
constexpr std::uint32_t kThreadAt = 0x400;
constexpr std::uint32_t kThreadVbtableAt = 0x4c0;
constexpr std::uint32_t kVtableAt = 0x500;
constexpr std::uint32_t kConnectionAt = 0x540;

struct Case {
    std::uint32_t results[2];
    std::uint32_t throwAt;
    const msvc6::ThrowInfo* throwInfo;
};

Case g_case;
std::uint32_t g_callIndex = 0;
std::uint8_t* g_world = nullptr;
std::uint8_t* g_block = nullptr;
std::vector<std::uint32_t>* g_log = nullptr;

std::uint32_t Relative(std::uint32_t value) {
    if (g_block != nullptr && value == Word(g_block)) {
        return 0xb10c;
    }
    return value - Word(g_world) < kWorldBytes ? value - Word(g_world) : value;
}

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

void ThrowTestException(const msvc6::ThrowInfo* info) {
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    msvc6::ThrowObject(&thrown, info);
}

void Tick() {
    if (++g_callIndex == g_case.throwAt) {
        ThrowTestException(g_case.throwInfo);
    }
}

std::uint32_t __fastcall FakeSlot1(void* self, void*, std::uint32_t a) {
    g_log->insert(g_log->end(), {0x5101, Relative(Word(self)), a});
    Tick();
    return g_case.results[0] ^ 0x5101;
}

std::uint32_t __fastcall FakeSlot2(void* self, void*, std::uint32_t a, std::uint32_t b) {
    g_log->insert(g_log->end(), {0x5102, Relative(Word(self)), a, b});
    Tick();
    return g_case.results[0] ^ 0x5102;
}

struct Run {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> log;
    std::vector<std::uint8_t> world;
};

bool RunGuarded(void* fn, lobby::LobbySession* self, std::uint32_t* eax) {
    __try {
        *eax = reinterpret_cast<Session0Fn>(fn)(self, nullptr);
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

// The session's lists, destroyed for real (~WCBareVectorBase 0x44de40 and so
// on, inlined in ours): empty ones, with a block of the game's heap or none;
// the dwords' lists may hold some (their destructor doesn't look at them).
// Destroying elements is the job of the tests of those destructors
// (WatcomVectorsLobby).
struct List {
    std::uint32_t offset;
    bool ofDwords;
};
constexpr List kLists[] = {
    {offsetof(LobbySession, indexServerAddresses), false}, {offsetof(LobbySession, patchFiles), false},
    {offsetof(LobbySession, patchVersions), false},        {offsetof(LobbySession, patchIds), true},
    {offsetof(LobbySession, serverData), false},           {offsetof(LobbySession, serverAddresses), false},
    {offsetof(LobbySession, groups), false},               {offsetof(LobbySession, privateChats), false},
    {offsetof(LobbySession, chatMessages), false},         {offsetof(LobbySession, ignoredPlayers), true},
    {offsetof(LobbySession, textArguments), false},        {offsetof(LobbySession, chatBacklog), false},
};
constexpr std::uint32_t kListBlockBytes = 16;

watcom::VectorBase& ListAt(std::uint8_t* object, const List& list) {
    return *reinterpret_cast<watcom::VectorBase*>(object + list.offset);
}

// The starting world has a non-null `data` where a list gets a block.
void AllocateLists(std::uint8_t* object) {
    for (const List& list : kLists) {
        watcom::VectorBase& vector = ListAt(object, list);
        vector.data = vector.data != nullptr ? msvc6::GameOperatorNew(kListBlockBytes) : nullptr;
    }
}

// After the run: the blocks of the lists not destroyed (a throw before)
// freed; the pointers, different in both runs, made comparable.
void ReleaseLists(std::uint8_t* object) {
    for (const List& list : kLists) {
        watcom::VectorBase& vector = ListAt(object, list);
        if (vector.data != nullptr) {
            if (vector.vtable != vtables::kWCExcept) {
                msvc6::GameOperatorDelete(vector.data);
            }
            vector.data = object;
        }
    }
}

constexpr std::uintptr_t kStubbed0[] = {
    kSectionDestroy, kSession5ee520, kStreamDestroy, kIosDestroy, kStringTidyFree,
    0x005dd8a0, 0x0044c980, 0x00409d50, 0x0044caa0, 0x005dd9c0,
    0x0044c580, 0x0044cb20, 0x0044cbe0, 0x00457a10, 0x005ddaf0, 0x00401b60, 0x00411520};

template <std::size_t... I>
void InstallStubbed0(test::CalleeStubs& stubs, const test::StubEffect& effect, std::index_sequence<I...>) {
    (stubs.Install<0, kStubbed0[I]>(effect), ...);
}

Run RunOne(void* fn, bool destroy, const std::vector<std::uint8_t>& start, bool withLock, bool stopStubbed) {
    Run run;
    static std::vector<std::uint8_t> scratch;  // one address for both runs (the world holds pointers into it)
    scratch = start;
    std::uint8_t* const base = scratch.data();
    g_world = base;
    g_log = &run.log;
    g_callIndex = 0;
    std::uint8_t* const object = base + kObjectAt;
    LobbySession* const session = reinterpret_cast<LobbySession*>(object);
    // The helper thread: its vbtable, the vtables at its CThread base and 4
    // bytes after it (slot 0 of each: ours).
    if (session->helperThread != nullptr) {
        session->helperThread = reinterpret_cast<lobby::CHelperThread*>(base + kThreadAt);
        At(base + kThreadAt, 0) = Word(base + kThreadVbtableAt);
        framework::CThread* const threadBase = session->helperThread;
        At(threadBase, 0) = Word(base + kVtableAt);
        At(threadBase, 4) = Word(base + kVtableAt + 8);
    }
    At(base + kVtableAt, 0) = Word(reinterpret_cast<void*>(&FakeSlot2));
    At(base + kVtableAt, 8) = Word(reinterpret_cast<void*>(&FakeSlot1));
    if (session->connection != nullptr) {
        session->connection = reinterpret_cast<lobby_protocol::LobbyProtocol*>(base + kConnectionAt);
        At(base + kConnectionAt, 0) = Word(base + kVtableAt + 8);
    }
    g_block = withLock ? static_cast<std::uint8_t*>(msvc6::GameOperatorNew(0x18)) : nullptr;
    session->lock = reinterpret_cast<framework::CCriticalSection*>(g_block);
    AllocateLists(object);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(base));
        const test::StubEffect plain = [](CGameData*, std::uint32_t, const std::uint32_t*) {
            Tick();
            return g_case.results[1];
        };
        InstallStubbed0(stubs, plain, std::make_index_sequence<std::size(kStubbed0)>{});
        stubs.Install<0, kWSACleanup>([](CGameData*, std::uint32_t, const std::uint32_t*) {
            Tick();
            return 0u;
        });
        stubs.Install<3, kPostThreadMessage>(plain);
        stubs.Install<1, kGroupsClear>(plain);
        stubs.Install<2, kStringErase>(plain);
        stubs.Install<1, kStringTidy>(plain);
        if (stopStubbed) {
            stubs.Install<0, kStopHelperThread>(plain);
        }
        run.threw = RunGuarded(fn, reinterpret_cast<game::lobby::LobbySession*>(object), &run.eax);
        run.calls = stubs.Take();
    }
    ReleaseLists(object);
    for (auto& call : run.calls) {
        call.self = Relative(call.self + Word(base));
    }
    if (g_block != nullptr && (static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(session->lock)) == Word(g_block))) {
        msvc6::GameOperatorDelete(g_block);  // not freed (a throw before)
    }
    if (static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(session->lock)) == Word(g_block) && g_block != nullptr) {
        session->lock = reinterpret_cast<framework::CCriticalSection*>(static_cast<std::uintptr_t>(0xb10c));
    }
    g_block = nullptr;
    g_log = nullptr;
    run.eax = Relative(run.eax);
    (void)destroy;
    run.world = scratch;
    return run;
}

struct Op {
    const char* name;
    void* original;
    void* ours;
    bool destroy;
};

void Compare(test::Context& ctx, const Op& op, int cases) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        auto* const vbtable = reinterpret_cast<std::int32_t*>(start.data() + kThreadVbtableAt);
        vbtable[kThreadBaseEntry] = static_cast<std::int32_t>(8 + rng.Below(0x18) * 4);
        auto* const session = reinterpret_cast<LobbySession*>(start.data() + kObjectAt);
        if (rng.Chance(1, 4)) {
            session->helperThread = nullptr;
        }
        if (rng.Chance(1, 4)) {
            session->connection = nullptr;
        }
        for (const List& list : kLists) {
            watcom::VectorBase& vector = ListAt(start.data() + kObjectAt, list);
            vector.vtable = 0;
            vector.filled = list.ofDwords ? static_cast<std::int32_t>(rng.Below(4)) : 0;
            if (rng.Chance(1, 3)) {
                vector.data = nullptr;
            }
        }
        session->statusList->last = nullptr;  // no status messages
        // The UDP base, destroyed for real: no socket, no senders, no host name.
        session->socket = ~std::uintptr_t{0};
        watcom::VectorBase& senders = session->senders;
        senders.data = nullptr;
        senders.capacity = 0;
        senders.length = 0;
        senders.filled = 0;
        session->local->host.ptr = nullptr;
        session->local->host.len = 0;
        session->local->host.res = 0;
        const bool withLock = rng.Chance(3, 4);
        g_case.results[0] = rng.Next32();
        g_case.results[1] = rng.Next32();
        g_case.throwAt = rng.Chance(1, 2) ? 1 + rng.Below(op.destroy ? 24 : 4) : 0;
        g_case.throwInfo = rng.Chance(1, 2) ? throw_info::kCHResultPointer : throw_info::kCTimeoutPointer;
        const bool stopStubbed = op.destroy && rng.Chance(1, 2);
        const Run a = RunOne(op.original, op.destroy, start, withLock, stopStubbed);
        const Run b = RunOne(op.ours, op.destroy, start, withLock, stopStubbed);
        bool same = S3RE_EXPECT_EQ(a.threw, b.threw);
        if (!a.threw) {
            same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        }
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT(a.log == b.log);
        same &= S3RE_EXPECT(a.world == b.world);
        if (!same) {
            std::size_t first = 0;
            while (first < a.calls.size() && first < b.calls.size() && a.calls[first] == b.calls[first]) {
                ++first;
            }
            for (std::size_t i = first; i < first + 3; ++i) {
                for (const Run* r : {&a, &b}) {
                    if (i < r->calls.size()) {
                        const auto& c = r->calls[i];
                        ctx.Fail(__FILE__, __LINE__, "    %zu %s %06x %x %x %x %x", i, r == &a ? "orig" : "ours",
                                 static_cast<unsigned>(c.callee), c.self, c.args[0], c.args[1], c.args[2]);
                    }
                }
            }
            for (std::size_t i = 0; i < a.world.size(); ++i) {
                if (a.world[i] != b.world[i]) {
                    ctx.Fail(__FILE__, __LINE__, "    world +%zx %02x %02x", i, a.world[i], b.world[i]);
                    break;
                }
            }
            ctx.Fail(__FILE__, __LINE__, "  %s case %d (throw at %u, %zu / %zu calls)", op.name, n,
                     static_cast<unsigned>(g_case.throwAt), a.calls.size(), b.calls.size());
            return;
        }
    }
}

// Wrong: the unwinding after a throw in the string's erase forgets the
// string.
std::uint32_t __fastcall WrongDestroy(void* self, void* /*edx*/) {
    std::uint8_t* const object = Bytes(self);
    At(object, 0) = vtables::kCLobbySession;
    At(object, lobby::kSessionHandlerAt) = vtables::kCLobbySession_messageHandler;
    volatile std::int32_t state = kStateStart;
    __try {
        DestroyMembers(reinterpret_cast<LobbySession*>(object), &state);
    } __finally {
        if (AbnormalTermination()) {
            Unwind(reinterpret_cast<LobbySession*>(object), state == kStateTextErase ? kStateTextTidy : state);
            reinterpret_cast<LobbySession*>(object)->CUDPSession::~CUDPSession();
        }
    }
    reinterpret_cast<LobbySession*>(object)->CUDPSession::~CUDPSession();
    return 0;
}

}  // namespace

S3RE_TEST(LobbySessionLifetime_MatchOriginal) {
    Compare(ctx,
            {"StopHelperThread", reinterpret_cast<void*>(test::AnyFunction(Original_LobbyClient_CLobbySession_StopHelperThread).address()),
             reinterpret_cast<void*>(test::AnyFunction(&LobbyClient_CLobbySession_StopHelperThread).address()), false},
            1500);
    Compare(ctx,
            {"Destroy", reinterpret_cast<void*>(test::AnyFunction(Original_LobbyClient_CLobbySession_Destroy).address()),
             reinterpret_cast<void*>(test::AnyFunction(&LobbyClient_CLobbySession_Destroy).address()), true},
            3000);
}

S3RE_TEST(LobbySessionLifetime_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe,
            {"WrongDestroy", reinterpret_cast<void*>(test::AnyFunction(Original_LobbyClient_CLobbySession_Destroy).address()),
             reinterpret_cast<void*>(test::AnyFunction(&WrongDestroy).address()), true},
            1500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
