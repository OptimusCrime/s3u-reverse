// CNetThread::PlayEventsFromFile (0x0046b080, Dirk\Net.cpp; b2-part2):
// thiscall, no arguments, EAX not read (CNetThread::Step). The game's -play
// option: feeds the packets of the event file (written by -record) to the
// network code as if they had arrived.
//
//   Only with the byte +0x8a (playing). While a packet was read before
//   (+0x90, its ExecuteStep, non-zero) and that step is at most 300 steps
//   past MinActivePlayerStep 0x46dc60 (unsigned difference, +0x90 read
//   again after the call), nothing happens. Otherwise, in a loop:
//   - a packet from the event file (+0x94, CEventFile::ReadEvent 0x49de10;
//     none: done); its ExecuteStep (the unaligned dword at +6) to +0x90;
//     with the byte +0x88 the DebugLog "NET: Event queued for ExecuteStep:
//     %u";
//   - a NetPendingPacket (operator new(0x30); null: 0; else 0x49d820(packet,
//     now +0x378, &player_active +0x23d)), inserted into the sorted pointer
//     vector +0x198 at the index its slot 3 (find(&element, 3, &index))
//     gives (0 for an empty vector), inlined: an index past the length ->
//     the error hook 0x59f200 and the length, a negative one -> the hook
//     and 0; full (length == capacity): the hook, then no growth (grow 0)
//     or a failing resize 0x429a00 -> nothing inserted (the element leaks,
//     as in the original), else the length clamped to the new capacity;
//     the element stored at the end or the tail moved up one; length and
//     filled counted up;
//   - CNetThread::OnNetAnnounce 0x46cbd0(packet), the byte +0x23c = 1;
//   - the next packet only while this one's ExecuteStep is at most
//     MinActivePlayerStep + 300.
//   EH map 0x675e18: the new block deleted when the constructor throws.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacement called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kMinActivePlayerStep = S3RE_CODE(0x0046dc60, CNetThread_MinActivePlayerStep);  // CNetThread::MinActivePlayerStep
S3RE_CODE_CONSTANT std::uintptr_t kReadEvent = S3RE_CODE(0x0049de10, CEventFile_ReadEvent);            // CEventFile::ReadEvent -> packet or null
S3RE_CODE_CONSTANT std::uintptr_t kPendingPacket = S3RE_CODE(0x0049d820, NetPendingPacket_Construct);        // NetPendingPacket(packet, now, active flags)
S3RE_CODE_CONSTANT std::uintptr_t kOnNetAnnounce = S3RE_CODE(0x0046cbd0, Hooked_CNetThread_OnNetAnnounce);        // CNetThread::OnNetAnnounce(packet)
S3RE_CODE_CONSTANT std::uintptr_t kErrorHook = S3RE_CODE(0x0059f200, NoOp);            // the Watcom containers' (empty) error hook
S3RE_CODE_CONSTANT std::uintptr_t kPtrVectorResize = S3RE_CODE(0x00429a00, PtrVector_Resize);      // watcom::PtrVector::resize
constexpr std::uint32_t kPendingPacketBytes = 0x30;
constexpr std::uint32_t kLookAheadSteps = 300;
constexpr std::uint32_t kExecuteStepAt = 6;  // the packet's ExecuteStep (unaligned)
constexpr std::uint32_t kFindSlot = 3;
constexpr std::uint32_t kFindMode = 3;

#pragma pack(push, 1)
struct NetThreadPlayView {
    std::uint8_t unk000[0x88];
    std::uint8_t debug_log;       // +0x88
    std::uint8_t recording;       // +0x89
    std::uint8_t playing;         // +0x8a
    std::uint8_t unk08b[0x90 - 0x8b];
    std::uint32_t play_next_step;  // +0x90 the ExecuteStep of the last packet played
    std::uint32_t event_file;     // +0x94 the CEventFile
    std::uint8_t unk098[0x198 - 0x98];
    watcom::VectorBase pending;   // +0x198 the pending packets (sorted pointer vector)
    std::uint8_t unk1b4[0x23c - 0x1b4];
    std::uint8_t step_changed;    // +0x23c
    std::uint8_t player_active[20];  // +0x23d
    std::uint8_t unk251[0x378 - 0x251];
    std::uint32_t now;            // +0x378
};
#pragma pack(pop)
static_assert(offsetof(NetThreadPlayView, play_next_step) == 0x90);
static_assert(offsetof(NetThreadPlayView, pending) == 0x198);
static_assert(offsetof(NetThreadPlayView, step_changed) == 0x23c);
static_assert(offsetof(NetThreadPlayView, now) == 0x378);

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

template <class... Args>
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(fn)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

std::uint32_t ExecuteStepOf(std::uint32_t packet) {
    std::uint32_t step;
    std::memcpy(&step, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(packet + kExecuteStepAt)), 4);
    return step;
}

std::uint32_t* Data(const watcom::VectorBase& v) {
    return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(v.data));
}

// operator new + NetPendingPacket(packet, now, flags); the block deleted
// when the constructor throws.
std::uint32_t NewPendingPacket(NetThreadPlayView* thread, std::uint32_t packet) {
    void* const block = msvc6::GameOperatorNew(kPendingPacketBytes);
    if (block == nullptr) {
        return 0;
    }
    std::uint32_t element = 0;
    __try {
        element = Call(kPendingPacket, Address(block), packet, thread->now, Address(thread->player_active));
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(block);
        }
    }
    return element;
}

// The inlined insert of the sorted pointer vector.
void InsertSorted(watcom::VectorBase& v, std::uint32_t element) {
    std::uint32_t found = 0;
    if (v.length > 0) {
        const auto* const vtable = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(v.vtable));
        Call(vtable[kFindSlot], Address(&v), Address(&element), kFindMode, Address(&found));
    }
    auto index = static_cast<std::int32_t>(found);
    if (index > static_cast<std::int32_t>(v.length)) {
        Call(kErrorHook, Address(&v));
        index = static_cast<std::int32_t>(v.length);
    } else if (index < 0) {
        Call(kErrorHook, Address(&v));
        index = 0;
    }
    if (v.length == v.capacity) {
        Call(kErrorHook, Address(&v));
        if (v.grow == 0) {
            return;
        }
        const std::uint32_t size = v.capacity + v.grow;
        if (Call(kPtrVectorResize, Address(&v), size) == 0) {
            return;
        }
        if (v.length > size) {
            v.length = size;
        }
    }
    const auto length = static_cast<std::int32_t>(v.length);
    if (index == length) {
        std::uint32_t* const slot = Data(v) + index;
        if (slot != nullptr) {
            *slot = element;
        }
    } else {
        std::uint32_t* const end = Data(v) + length;
        if (end != nullptr) {
            *end = end[-1];
        }
        for (std::int32_t k = length - 2; k >= index; --k) {
            Data(v)[k + 1] = Data(v)[k];
        }
        Data(v)[index] = element;
    }
    ++v.length;
    ++v.filled;
}

}  // namespace

using PlayEventsFn = void(__fastcall*)(std::uint32_t self, void* edx);

void __fastcall CNetThread_PlayEventsFromFile(std::uint32_t self, void* edx);

S3RE_HOOK(0x0046b080, CNetThread_PlayEventsFromFile, PlayEventsFn, Original_CNetThread_PlayEventsFromFile,
          CNetThread_PlayEventsFromFile);

// Purpose: The -play option: replays the packets recorded by -record, each
// handed to the network code as if it had just arrived, up to 300 steps
// ahead of the slowest player.
void __fastcall CNetThread_PlayEventsFromFile(std::uint32_t self, void*) {
    auto* const thread = reinterpret_cast<NetThreadPlayView*>(static_cast<std::uintptr_t>(self));
    if (thread->playing == 0) {
        return;
    }
    if (thread->play_next_step != 0) {
        const std::uint32_t step = Call(kMinActivePlayerStep, self);
        if (thread->play_next_step - step <= kLookAheadSteps) {
            return;
        }
    }
    for (;;) {
        const std::uint32_t packet = Call(kReadEvent, thread->event_file);
        if (packet == 0) {
            return;
        }
        thread->play_next_step = ExecuteStepOf(packet);
        if (thread->debug_log != 0) {
            GameDebugLog(texts::kNetEventQueued, ExecuteStepOf(packet));
        }
        InsertSorted(thread->pending, NewPendingPacket(thread, packet));
        Call(kOnNetAnnounce, self, packet);
        thread->step_changed = 1;
        const std::uint32_t limit = Call(kMinActivePlayerStep, self) + kLookAheadSteps;
        if (ExecuteStepOf(packet) > limit) {
            return;
        }
    }
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// The thread at the scene's start (playing set 7 times in 8, debug log,
// +0x90 0 or a step near the current one); the pending vector's block at
// kBlockAt (capacity 2..8 with room for 16, length up to the capacity,
// grow 0 or not) and its vtable a table of our own whose slot 3 writes a
// random index (-1..length+1); MinActivePlayerStep, ReadEvent (packets at
// kPacketsAt with steps around the current one; null after 0..5),
// NetPendingPacket, OnNetAnnounce, resize (sets the capacity, keeps the
// block) and the error hook are recording stubs; any of them may throw.
// operator new comes from the scene (fails now and then). Compared
// (scene::Same): the exception, the stub calls, the heap log, the DebugLog
// calls, the scene.

namespace {

constexpr std::size_t kBlockAt = 0x2000;
constexpr std::size_t kPacketsAt = 0x2100;
constexpr std::size_t kPacketBytes = 0x20;
constexpr std::size_t kVtableAt = 0x2300;

struct PlayTest {
    std::uint32_t calls = 0;
    std::uint32_t throwAt = 0;
    std::uint32_t packetsLeft = 0;
    std::uint32_t packetIndex = 0;
    std::uint32_t current = 0;
};
PlayTest g_play;

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

void MaybeThrow() {
    if (++g_play.calls != g_play.throwAt) {
        return;
    }
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(&thrown,
        reinterpret_cast<const void*>(throw_info::kCHResultPointer));
}

std::uint32_t __fastcall FakeFind(std::uint32_t self, void*, std::uint32_t element, std::uint32_t mode,
                                  std::uint32_t out) {
    test::scene::Log({0xf14d0000u, test::scene::Norm(self), *reinterpret_cast<const std::uint32_t*>(
                                                                 static_cast<std::uintptr_t>(element)),
                      mode});
    MaybeThrow();
    test::Rng& rng = test::scene::Current().rng;
    const auto* const v = reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(self));
    const std::int32_t index = static_cast<std::int32_t>(rng.Below(v->length + 3)) - 1;
    std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(out)), &index, 4);
    return rng.Next32();
}

void InstallPlayStubs(test::CalleeStubs& stubs) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    stubs.Install<0, kMinActivePlayerStep>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return g_play.current + test::scene::Current().rng.Below(3);
    });
    stubs.Install<0, kReadEvent>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        if (g_play.packetsLeft == 0) {
            return 0u;
        }
        --g_play.packetsLeft;
        return test::scene::SceneAt(kPacketsAt + (g_play.packetIndex++ % 8) * kPacketBytes);
    });
    stubs.Install<3, kPendingPacket>([](CGameData*, std::uint32_t self, A) {
        MaybeThrow();
        return self + test::scene::SceneAt(0);
    });
    stubs.Install<1, kOnNetAnnounce>(plain);
    stubs.Install<0, kErrorHook>(plain);
    stubs.Install<1, kPtrVectorResize>([](CGameData*, std::uint32_t self, A a) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        if (rng.Chance(1, 4) || a[0] > 16) {
            return 0u;
        }
        reinterpret_cast<watcom::VectorBase*>(test::scene::ScenePtr(0) + self)->capacity = a[0];
        return 1u;
    });
}

void ComparePlay(test::Context& ctx, PlayEventsFn ours, int cases) {
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const thread = reinterpret_cast<NetThreadPlayView*>(initial.data());
        const std::uint32_t current = rng.Chance(1, 2) ? rng.Below(1000) : rng.Next32();
        thread->playing = static_cast<std::uint8_t>(rng.Chance(7, 8) ? 1 + rng.Below(255) : 0);
        thread->debug_log = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1);
        thread->play_next_step = rng.Chance(1, 3) ? 0 : current + rng.Below(700) - 200;
        for (std::uint32_t p = 0; p < 8; ++p) {
            const std::uint32_t step = current + rng.Below(700) - 100;
            std::memcpy(initial.data() + kPacketsAt + p * kPacketBytes + kExecuteStepAt, &step, 4);
        }
        watcom::VectorBase& v = thread->pending;
        v.capacity = 2 + rng.Below(7);
        v.length = rng.Below(v.capacity + 1);
        v.filled = static_cast<std::int32_t>(v.length);
        v.grow = rng.Chance(1, 4) ? 0 : 1 + rng.Below(4);
        v.data = test::scene::SceneAt(kBlockAt);
        const std::uint32_t packets = rng.Below(6);
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        options.failSize = rng.Chance(1, 8) ? kPendingPacketBytes : 0;
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(30) : 0;
        auto run = [&](PlayEventsFn fn) {
            g_play = PlayTest{0, throwAt, packets, 0, current};
            test::CalleeStubs stubs;
            InstallPlayStubs(stubs);
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    auto* const t = reinterpret_cast<NetThreadPlayView*>(test::scene::ScenePtr(0));
                    auto* const table = reinterpret_cast<std::uint32_t*>(test::scene::ScenePtr(kVtableAt));
                    for (std::uint32_t s = 0; s < 8; ++s) {
                        table[s] = 0;
                    }
                    table[kFindSlot] = Address(reinterpret_cast<const void*>(&FakeFind));
                    t->pending.vtable = Address(table);
                    fn(Address(t), nullptr);
                    return 0u;
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_CNetThread_PlayEventsFromFile);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0, "play events", i)) {
            return;
        }
    }
}

// Wrong: the look-ahead off by one.
void __fastcall WrongPlay(std::uint32_t self, void* edx) {
    auto* const thread = reinterpret_cast<NetThreadPlayView*>(static_cast<std::uintptr_t>(self));
    if (thread->play_next_step != 0) {
        ++thread->play_next_step;
    }
    CNetThread_PlayEventsFromFile(self, edx);
}

}  // namespace

S3RE_TEST(NetPlayEvents_MatchOriginal) {
    ComparePlay(ctx, &CNetThread_PlayEventsFromFile, 4000);
}

S3RE_TEST(NetPlayEvents_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    ComparePlay(probe, &WrongPlay, 400);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
