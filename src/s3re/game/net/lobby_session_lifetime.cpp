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
#include "watcom/vector_base.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"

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

}  // namespace s3re::game
