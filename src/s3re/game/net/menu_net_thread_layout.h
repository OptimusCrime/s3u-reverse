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
struct CLocalPlayer;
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

struct CNetThread : framework::CGameThread {
    // (fromSession: the thread starts with a session)
    CNetThread(net::NetSession* session, MenuSharedData* shared, std::uint32_t fromSession);  // 0x45eee0
    ~CNetThread() noexcept(false) override;   // 0x45f170; the handle part's slot 0: 0x45f030
    void OnStart() override;                  // slot 4: 0x45f380
    void OnExit() override;                   // slot 6: 0x45f4a0
    std::uint32_t Step() override;            // slot 9: 0x45f4c0

    s3re::game::MenuSharedData* shared;  // +0x44 MenuSharedData*
    s3re::game::net::NetSession* session;  // +0x48 net::NetSession*
    s3re::game::framework::CLocalPlayer* local_player;  // +0x4c (null: none)
    msvc6::ObjectBytes<framework::CWaitableBag> waits;     // +0x50 what Step waits for
    s3re::game::framework::CTimer* timer;  // +0x6c framework::CTimer* every 500 ms
    framework::CRunningSession chosen;          // +0x70 the chosen session
    msvc6::String game_name;           // +0xd0
    msvc6::String password;            // +0xe0
    std::uint8_t in_session;           // +0xf0 the thread starts with a session (OnStart calls EnterSession)
    std::uint8_t unk0f1[3];
    std::int32_t poll_countdown;       // +0xf4 PollSession: polls left without waiting
    std::uint32_t poll_time;           // +0xf8 PollSession: the last poll

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::menus::CNetThread* Construct(s3re::game::net::NetSession* session, s3re::game::MenuSharedData* shared, std::uint32_t flag);
    void CreateSession(const s3re::msvc6::String* playerName, const s3re::msvc6::String* sessionName, const s3re::msvc6::String* password);
    void EnterSession();
    void LeaveSession(std::uint32_t state, std::uint32_t setRequest);
    void PollSession();
    void RefreshConnectionShortcuts();
    void RefreshSessionLists();
    void ResetSessions(std::uint32_t state);
    void SendTypedKeys();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CNetThread, shared) == 0x44);
static_assert(sizeof(void*) != 4 || offsetof(CNetThread, waits) == 0x50);
static_assert(sizeof(void*) != 4 || offsetof(CNetThread, timer) == 0x6c);
static_assert(sizeof(void*) != 4 || offsetof(CNetThread, chosen) == 0x70);
static_assert(sizeof(void*) != 4 || offsetof(CNetThread, game_name) == 0xd0);
static_assert(sizeof(void*) != 4 || offsetof(CNetThread, poll_countdown) == 0xf4);
static_assert(sizeof(void*) != 4 || sizeof(CNetThread) == 0xfc);

#pragma pack(pop)

}  // namespace s3re::game::menus

#include "game/net/menu_net_thread_methods.h"
