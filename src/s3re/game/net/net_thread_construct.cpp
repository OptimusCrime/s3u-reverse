// CNetThread::CNetThread (0x0046a0d0; Dirk\Net.cpp, netb-r17): thiscall ()
// -> this. CNetThread fields: net/net_thread_layout.h (only partly typed;
// the constructor's fields are listed here by offset).
//
//   CNetThreadBase() 0x46a000; bytes +0x88..+0x8a = 0, +0x8c..+0x98 = 0,
//   +0x9c = -1, +0xa0 = 0, byte +0xa4 = 0, +0xa8 = -1; the waitable bag at
//   +0xac: CObject() 0x610320, its list (+0xb0) WCPtrListBase(0, 0)
//   0x4639e0, vtables (list 0x657344, bag 0x65733c, list 0x65732c), +0xb4 =
//   0x7f; the execute-type dictionary +0xc8: WCSkipNonTempBase(3, 8, 0)
//   0x60b9f0, vtable 0x6575f4, its vector +0x144 (10, 5) 0x4728a0, vtable
//   0x6575d8; three vectors (10, 5): +0x160 (0x468330, vtable 0x6575c4),
//   +0x17c (0x4727a0, vtable 0x6575c4), +0x198 (0x462c70, vtable 0x6575ac);
//   +0x1b4 (0x4727a0, vtable 0x657598); byte +0x1d0 = 0, +0x224 = 1, +0x234
//   = 0, byte +0x23c = 0, +0x308 = 30000, byte +0x30c = 0, +0x310 = 0;
//   +0xe70 = timeGetTime(), +0xe74 = 0; the vtables 0x657568 (+0) and
//   0x65755c (+4); the vectors' +4 (+0xcc, +0x164, +0x19c, +0x1b8; not
//   +0x180) = 0x6f; +0x1d4..+0x223 (20 dwords) = 0; bytes +0x89 / +0x8a =
//   the -record / -play options (0x7a800a / 0x7a800b); with either: +0x94
//   = new (0x80) CEventFile 0x49da20 (none: ThrowOutOfMemory("lpEventFile",
//   Net.cpp, 244)); +0x37c = 500; per player (20): +0x380, +0x3d0, +0x420
//   and +0xdd0 (dwords) = 0, the 30 dwords at +0x470 + 0x78 * player = -1;
//   SetTimesFromPing 0x46f100; +0x234 = timeGetTime() - +0x230. EAX: this.

#include "game/framework/thread_layout.h"
#include "game/net/event_file_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/clock.h"
#include "watcom/vector_base.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
net::NetThreadBase* __fastcall CNetThreadBase_Construct(net::NetThreadBase* self,
                                                        void*);  // game/net/net_thread_base.cpp
}  // namespace s3re::game
namespace s3re::game {
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void*);                // game/framework/win32_classes.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // game/framework/win32_errors.cpp
}  // namespace s3re::game
namespace s3re::watcom {
struct SkipNonTempBase;
::s3re::watcom::VectorBase* __fastcall VectorConstructor_4728a0(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_net_thread.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_468330(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_sessions.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_4727a0(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_net_thread.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_462c70(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_sessions.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uintptr_t kSkipNonTempConstruct = 0x0060b9f0;    // WCSkipNonTempBase(probability, levels, dups)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uintptr_t kEventFileConstruct = 0x0049da20;      // CEventFile::CEventFile (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;        // Win32::ThrowOutOfMemory (ours)

constexpr std::uint32_t kVectorGrow = 0x6f;  // the vectors' +4 after construction
constexpr std::uint32_t kVectorLength = 10;
constexpr std::uint32_t kVectorStep = 5;
constexpr std::uint32_t kSkipListProbability = 3;
constexpr std::uint32_t kSkipListLevels = 8;
constexpr std::uint32_t kSlot308Initial = 30000;
constexpr std::uint32_t kSlot37cInitial = 500;
constexpr std::uint32_t kEventFileBytes = sizeof(net::CEventFile);  // 0x80
constexpr std::uint32_t kLineEventFile = 244;
constexpr std::uint32_t kNone = 0xffffffffu;

std::uint32_t Now() {
    return Milliseconds();
}

}  // namespace

s3re::game::net::NetThread* __fastcall CNetThread_Construct(s3re::game::net::NetThread* self, void* edx);

using NetThreadConstructFn = decltype(&CNetThread_Construct);
S3RE_HOOK(0x0046a0d0, CNetThread_Construct, NetThreadConstructFn, Original_CNetThread_Construct, CNetThread_Construct);

// Purpose: builds the network thread object (the lockstep command queues,
// the per-player timing tables and, with -record / -play, the event file).
s3re::game::net::NetThread* __fastcall CNetThread_Construct(net::NetThread* thread, void*) {
    return ::new (thread) net::NetThread;
}

net::ThreadWaits::ThreadWaits() {
    ::new (bag.get()) framework::CWaitableBag;
}

net::NetThread::NetThread()
    : execute_types(kSkipListProbability, kSkipListLevels),
      outgoing(kVectorLength, kVectorStep),
      requests_sorted(kVectorLength, kVectorStep),
      pending(kVectorLength, kVectorStep),
      acknowledge_vector(kVectorLength, kVectorStep) {
    debug_log = 0;
    recording = 0;
    playing = 0;
    play_last_step = 0;
    play_next_step = 0;
    event_file = 0;
    local_player = nullptr;
    local_index = kNone;
    host_player = nullptr;
    is_host = 0;
    host_index = kNone;
    sequence = 0;
    last_step = 1;
    last_transfer = 0;
    step_changed = 0;
    silence_timeout = kSlot308Initial;
    ttp_refused = 0;
    new_host_time = 0;
    last_overdue = Now();
    last_status = 0;
    framework::CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCNetThread);
    S3RE_ORIGINAL_VTABLE(handlePart, kCNetThread_sub4);
    execute_types.exceptions = kVectorGrow;
    outgoing.exceptions = kVectorGrow;
    pending.exceptions = kVectorGrow;
    acknowledge_vector.exceptions = kVectorGrow;
    std::memset(player_steps, 0, sizeof(player_steps));
    // The event file of -record / -play.
    recording = g_optionRecord.get();
    playing = g_optionPlay.get();
    if (recording != 0 || playing != 0) {
        net::CEventFile* file = static_cast<net::CEventFile*>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kEventFileBytes));
        if (file != 0) {
            file = file->Construct();
        }
        event_file = file;
        if (file == 0) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpEventFile, texts::kNetCppFile,
                                                                 kLineEventFile);
        }
    }
    ping = kSlot37cInitial;
    for (std::uint32_t player = 0; player < net::kNetPlayers; ++player) {
        average_ping[player] = 0;
        ping_sum[player] = 0;
        ping_next[player] = 0;
        ping_count[player] = 0;
        for (std::uint32_t& entry : ping_ring[player]) {
            entry = kNone;
        }
    }
    SetTimesFromPing();
    last_transfer = Now() - transfer_interval;
}

}  // namespace s3re::game
