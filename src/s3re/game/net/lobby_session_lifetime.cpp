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
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "msvc6/try_finally.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here.
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t LobbyGroupVector_BareResize(::s3re::watcom::VectorBase* self,
                                          std::uint32_t n);  // watcom/lobby_record_vectors.cpp
// The members' destructors, for the unwinding (watcom/vectors_*.cpp,
// string_vector.cpp, slist_destructors.cpp).
std::uint32_t ElementVectorDestructor_5dd8a0(VectorBase* self);
std::uint32_t StringVectorDestructor_44c980(VectorBase* self);
std::uint32_t StringVectorDestructor_409d50(VectorBase* self);
std::uint32_t VectorDestructor_44caa0(VectorBase* self);
std::uint32_t ElementVectorDestructor_5dd9c0(VectorBase* self);
std::uint32_t ElementVectorDestructor_44c580(VectorBase* self);
std::uint32_t ElementVectorDestructor_44cb20(VectorBase* self);
std::uint32_t ElementVectorDestructor_44cbe0(VectorBase* self);
std::uint32_t VectorDestructor_457a10(VectorBase* self);
std::uint32_t SListDestructor_5ddaf0(IsvSList* self);
}  // namespace s3re::watcom

namespace s3re::game {

using lobby::LobbySession;

namespace {

constexpr std::uint32_t kWmQuit = 0x12;
constexpr std::uint32_t kStopWaitMilliseconds = 5000;

constexpr std::uint32_t kDeleteFlag = 1;

// The quit message and the wait for the thread's end.
void QuitAndWait(framework::CMessagedThread* thread) {
    thread->Post(kWmQuit, 0, 0);
    thread->Wait(kStopWaitMilliseconds, 1);
}

}  // namespace

S3RE_METHOD(0x005c4f30, lobby::LobbySession::StopHelperThread);

// Purpose: stops the session's helper thread (a quit message, up to five
// seconds' wait) and deletes it.
void lobby::LobbySession::StopHelperThread() {
    LobbySession* const session = this;
    if (session->helperThread != nullptr) {
        try {
            QuitAndWait(session->helperThread);
        } catch (framework::CHResult* error) {
            if (error != nullptr) {
                delete error;
            }
        }
        if (session->helperThread != nullptr) {
            delete static_cast<framework::CThread*>(session->helperThread);
        }
    }
    session->helperThread = nullptr;
}

S3RE_METHOD(0x005c4d30, lobby::LobbySession::~LobbySession);

// Purpose: destructor of the lobby client's session: stops its helper
// thread, deletes the connection and the lock, and destroys its lists.
lobby::LobbySession::~LobbySession() noexcept(false) {
    StopHelperThread();
    if (connection != nullptr) {
        framework::DestructorOf(connection).DeletingDestructor(kDeleteFlag);
    }
    connection = nullptr;
    if (lock != nullptr) {
        lock->Destroy();
        msvc6::GameOperatorDelete(lock);
    }
    lock = nullptr;
    Close();
}

}  // namespace s3re::game
