#pragma once

// Menus::CNetThread (0xfc bytes; constructor 0x45eee0): the menus' network
// thread. It carries out what the menus ask for in CMenuSharedData (open a
// connection, search, create, join and leave sessions).

#include "game/framework/thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {
struct MenuSharedData;
}
namespace s3re::game::framework {
struct CPlayer;
struct CTimer;
}
namespace s3re::game::net {
struct NetSession;
}

namespace s3re::game::framework {
struct CPlayer;
struct CTimer;
}  // namespace s3re::game::framework
namespace s3re::game::net {
struct NetSession;
}

namespace s3re::game::menus {

#pragma pack(push, 1)

// The list of a Win32::CWin32WaitableBag: a Watcom WCPtrSList.
struct WaitableList {
    std::uint32_t vtable;       // +0x00
    std::uint32_t unk04;        // +0x04
    std::uint32_t last;         // +0x08 the last link (0: empty)
    std::uint32_t count;        // +0x0c
    std::uint32_t allocator;    // +0x10 (__fastcall size)
    std::uint32_t deallocator;  // +0x14
};
static_assert(sizeof(WaitableList) == 0x18);

struct CNetThread : framework::CGameThread {
    s3re::game::MenuSharedData* shared;  // +0x44 MenuSharedData*
    s3re::game::net::NetSession* session;  // +0x48 net::NetSession*
    s3re::game::framework::CPlayer* local_player;  // +0x4c framework::CPlayer*, a DirectX::CLocalPlayer (null: none)
    std::uint32_t bag_vtable;          // +0x50 a CWin32WaitableBag<CWin32Waitable>: what Step waits for
    WaitableList waitables;            // +0x54
    s3re::game::framework::CTimer* timer;  // +0x6c framework::CTimer* every 500 ms
    framework::CRunningSession chosen;          // +0x70 the chosen session
    msvc6::String game_name;           // +0xd0
    msvc6::String password;            // +0xe0
    std::uint8_t in_session;           // +0xf0 the thread starts with a session (OnStart calls EnterSession)
    std::uint8_t unk0f1[3];
    std::int32_t poll_countdown;       // +0xf4 PollSession: polls left without waiting
    std::uint32_t poll_time;           // +0xf8 PollSession: the last poll

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Construct(std::uint32_t session, std::uint32_t shared, std::uint32_t flag);
    std::uint32_t CreateSession(std::uint32_t playerName, const s3re::msvc6::String* sessionName, const s3re::msvc6::String* password);
    std::uint32_t EnterSession();
    std::uint32_t LeaveSession(std::uint32_t state, std::uint32_t setRequest);
    std::uint32_t OnExit();
    std::uint32_t OnStart();
    std::uint32_t PollSession();
    std::uint32_t RefreshConnectionShortcuts();
    std::uint32_t RefreshSessionLists();
    std::uint32_t ResetSessions(std::uint32_t state);
    std::uint32_t ScalarDeletingDestructor(std::uint32_t flags);
    std::uint32_t SendTypedKeys();
    std::uint32_t Step();
    // </generated methods>
};
static_assert(offsetof(CNetThread, shared) == 0x44);
static_assert(offsetof(CNetThread, waitables) == 0x54);
static_assert(offsetof(CNetThread, timer) == 0x6c);
static_assert(offsetof(CNetThread, chosen) == 0x70);
static_assert(offsetof(CNetThread, game_name) == 0xd0);
static_assert(offsetof(CNetThread, poll_countdown) == 0xf4);
static_assert(sizeof(CNetThread) == 0xfc);

#pragma pack(pop)

}  // namespace s3re::game::menus

#include "game/net/menu_net_thread_methods.h"
