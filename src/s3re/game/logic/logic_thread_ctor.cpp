// CLogicThread::CLogicThread (0x0053c5e0), Volker\LogicInit.cpp: () thiscall
// on the full object (unlike the destructor, ECX is the object itself, not
// its CWin32Handle part at +4); returns this. The console thread builds it
// once (new 0x678, console_thread_small.cpp) before calling Setup 0x53c970.
//
// In order:
//   - DirectX::CGameThread::CGameThread (0x5b5f60) on this;
//   - the 16 save-slot caption strings (+0x250) through the CRT's `eh vector
//     constructor iterator' 0x61ff7f (std::string() 0x523540, ~string
//     0x401b60); +0x4c = -1, +0x24c = 0;
//   - world, the draw hand-over and the queues (+0x3a0, +0x3b0, +0x3bc..+0x3d8)
//     = 0, start_state (+0x3ac) = 1;
//   - the waitable bag at +0x3dc: Win32::CObject::CObject (0x610320), its
//     list at +0x3e0 with the WCIsvSListBase constructor (0x53ea60), the
//     list's +0x10/+0x14 = 0, the vtables WCPtrSList<CWin32Waitable>
//     (0x657344), then CWin32WaitableBag (0x65733c, bag) and its list part
//     (0x65732c), the list's +4 = 0x7f;
//   - the chat input wstring (+0x3f8) empty in place (its allocator byte is
//     an uninitialized stack byte in the original; ours writes 0, never
//     read), chat_open = 0, chat_prompt_length = 0;
//   - the 20 message lines (+0x414) through the same iterator (constructor
//     0x523540, destructor 0x409a50);
//   - music_stopped = 0, music_track = -1, volume (+0x664) = 0, the lobby
//     pointers (+0x66c, +0x670) = 0, +0x674 = 0, desync_detected = 0;
//   - the vtables CLogicThread (0x65a14c) and its handle part (0x65a140);
//   - the timer: operator new(0x30) and Win32::CTimer::CTimer(0) (0x60cc70);
//     null: Win32::ThrowOutOfMemory("lpTimer", LogicInit.cpp, 31).
// The original's exception frame destroys the members built so far when a
// constructor throws; ours has none (as the other constructors here:
// docs/todo/known-differences.md).

#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uintptr_t kGameThreadConstruct = 0x005b5f60;      // DirectX::CGameThread::CGameThread
constexpr std::uintptr_t kEhVectorConstructor = 0x0061ff7f;      // CRT `eh vector constructor iterator' (stdcall)
constexpr std::uintptr_t kStringConstruct = 0x00523540;          // std::string::string()
constexpr std::uintptr_t kStringDestroy = 0x00401b60;            // std::string::~string
constexpr std::uintptr_t kMessageLineDestroy = 0x00409a50;       // the message line's destructor
constexpr std::uintptr_t kObjectConstruct = 0x00610320;          // Win32::CObject::CObject (verified)
constexpr std::uintptr_t kWaitableListConstruct = 0x0053ea60;    // WCIsvSListBase<WCNIsvSLink<CWin32Waitable>> (verified)
constexpr std::uintptr_t kTimerConstruct = 0x0060cc70;           // Win32::CTimer::CTimer(int)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;         // Win32::ThrowOutOfMemory (never returns)

constexpr std::uint32_t kTimerBytes = 0x30;
constexpr std::uint32_t kTimerCheckLine = 31;  // the out-of-memory check's line in LogicInit.cpp
constexpr std::uint32_t kStatusStrings = 16;
constexpr std::uint32_t kMessageLines = 20;
constexpr std::uint32_t kStringBytes = 0x10;
constexpr std::uint32_t kListGrowth = 0x7f;  // the waitable list's +4 (as WCPtrSList's constructor sets it)

// The waitable bag at +0x3dc (Win32::CWin32WaitableBag): a CObject (vtable)
// with its WCPtrSList at +4.
struct WaitableBag {
    std::uint32_t vtable;       // +0x00
    std::uint32_t list_vtable;  // +0x04 the list (WCIsvSListBase ... WCPtrSList)
    std::uint32_t list_04;      // +0x08 0x7f
    std::uint8_t list_08[8];    // +0x0c (the list's head and count, set by its base constructor)
    std::uint32_t list_10;      // +0x14
    std::uint32_t list_14;      // +0x18
};
static_assert(sizeof(WaitableBag) == 0x1c);

// The chat input's std::wstring (allocator byte, pointer, length, capacity).
struct WStringFields {
    std::uint8_t allocator;
    std::uint8_t pad[3];
    std::uint32_t ptr, length, capacity;
};
static_assert(sizeof(WStringFields) == 0x10);

using MemberFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using MemberArgFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t arg);
using VectorConstructFn = void(__stdcall*)(void* first, std::uint32_t size, std::uint32_t count,
                                           std::uintptr_t constructor, std::uintptr_t destructor);
using ThrowOutOfMemoryFn = void(__fastcall*)(const char* what, const char* file, std::uint32_t line);

void ConstructArray(void* first, std::uint32_t size, std::uint32_t count, std::uintptr_t constructor,
                    std::uintptr_t destructor) {
    reinterpret_cast<VectorConstructFn>(kEhVectorConstructor)(first, size, count, constructor, destructor);
}

// 0x53c634..0x53c6bf: the waitable bag and its list.
void ConstructWaitableBag(CLogicThread* self) {
    auto* bag = reinterpret_cast<WaitableBag*>(self->wait_set);
    reinterpret_cast<MemberFn>(kObjectConstruct)(bag, nullptr);
    reinterpret_cast<MemberFn>(kWaitableListConstruct)(&bag->list_vtable, nullptr);
    bag->list_10 = 0;
    bag->list_14 = 0;
    bag->list_vtable = vtables::kWaitablePtrSListBase;
    bag->vtable = vtables::kCWin32WaitableBag;
    bag->list_vtable = vtables::kWaitablePtrSList;
    bag->list_04 = kListGrowth;
}

}  // namespace

using LogicThreadConstructFn = CLogicThread*(__fastcall*)(CLogicThread* self, void* edx);
CLogicThread* __fastcall CLogicThread_Construct(CLogicThread* self, void* edx);

S3RE_HOOK(0x0053c5e0, CLogicThread_Construct, LogicThreadConstructFn, Original_CLogicThread_Construct,
          CLogicThread_Construct);

// Purpose: Builds the logic thread object (the simulation's thread) with its
// message lines, wait set and 64 ms timer, before the game starts it.
CLogicThread* __fastcall CLogicThread_Construct(CLogicThread* self, void* /*edx*/) {
    reinterpret_cast<MemberFn>(kGameThreadConstruct)(self, nullptr);
    self->group_selection_changed = 0xffffffffu;  // (+0x4c; ProcessEvents' selection state, -1 before the first)
    self->last_game_end_check = 0;
    ConstructArray(self->save_slot_captions, kStringBytes, kStatusStrings, kStringConstruct, kStringDestroy);
    self->world = nullptr;
    self->start_state = 1;
    self->step = 0;
    self->timer = nullptr;
    self->ui_events = nullptr;
    self->toNet = nullptr;
    self->fromNet = nullptr;
    self->draw_slot = nullptr;
    self->draw_data = nullptr;
    self->draw_event = nullptr;
    self->draw_request_event = nullptr;
    ConstructWaitableBag(self);
    auto* chat = reinterpret_cast<WStringFields*>(self->chat_text);
    chat->ptr = 0;
    chat->allocator = 0;  // (an uninitialized stack byte in the original)
    chat->length = 0;
    chat->capacity = 0;
    self->chat_open = 0;
    self->chat_prompt_length = 0;
    ConstructArray(self->messages, sizeof(MessageLine), kMessageLines, kStringConstruct, kMessageLineDestroy);
    self->music_stopped = 0;
    self->music_track = -1;
    self->volume = 0;
    self->lobby = nullptr;
    self->lobby_client = nullptr;
    self->game_status_sent = 0;
    self->desync_detected = 0;
    auto* vtable = reinterpret_cast<std::uint32_t*>(self);
    vtable[0] = vtables::kCLogicThread;
    vtable[1] = vtables::kCLogicThread_sub4;
    void* timer = msvc6::GameOperatorNew(kTimerBytes);
    if (timer != nullptr) {
        timer = reinterpret_cast<void*>(
            static_cast<std::uintptr_t>(reinterpret_cast<MemberArgFn>(kTimerConstruct)(timer, nullptr, 0)));
    }
    self->timer = timer;
    if (timer == nullptr) {
        reinterpret_cast<ThrowOutOfMemoryFn>(kThrowOutOfMemory)(texts::kLpTimer.c_str(), texts::kLogicInitFile.c_str(),
                                                               kTimerCheckLine);
    }
    return self;
}

// ---------------------------------------------------------------------------
// Tests: the original and ours on two buffers of random bytes; the base
// constructors, the iterator and the timer constructor are stubs that
// record their arguments (relative to the buffer) and write a marker, so
// the order and the fields both write are compared (every byte of the
// object except the chat wstring's allocator byte, see above). Operator
// new is the game's; the timer blocks are compared by contents (they are
// left to the stub) and freed.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kObjectBytes = 0x678;
constexpr std::size_t kChatAllocatorOffset = 0x3f8;

struct Call {
    std::uintptr_t function;
    std::uint32_t args[5];
};

struct Recorder {
    std::uint8_t* base = nullptr;
    std::vector<Call> calls;
    std::uint32_t Relative(std::uint32_t value) const {
        const auto b = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(base));
        return value >= b && value < b + kObjectBytes ? value - b + 0x70000000u : value;
    }
};
Recorder* g_recorder = nullptr;
bool g_timerFails = false;

std::uint32_t __fastcall StubGameThread(void* self, void*) {
    g_recorder->calls.push_back({kGameThreadConstruct, {g_recorder->Relative(static_cast<std::uint32_t>(
                                                                 reinterpret_cast<std::uintptr_t>(self)))}});
    std::memset(static_cast<std::uint8_t*>(self) + 8, 0x11, 0x40);
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
}
void __stdcall StubVector(void* first, std::uint32_t size, std::uint32_t count, std::uintptr_t ctor,
                          std::uintptr_t dtor) {
    g_recorder->calls.push_back({kEhVectorConstructor,
                                 {g_recorder->Relative(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(first))),
                                  size, count, static_cast<std::uint32_t>(ctor), static_cast<std::uint32_t>(dtor)}});
    std::memset(first, 0x22, size * count);
}
std::uint32_t __fastcall StubObject(void* self, void*) {
    g_recorder->calls.push_back({kObjectConstruct, {g_recorder->Relative(static_cast<std::uint32_t>(
                                                             reinterpret_cast<std::uintptr_t>(self)))}});
    *static_cast<std::uint32_t*>(self) = 0x33333333u;
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
}
std::uint32_t __fastcall StubList(void* self, void*) {
    g_recorder->calls.push_back({kWaitableListConstruct, {g_recorder->Relative(static_cast<std::uint32_t>(
                                                                   reinterpret_cast<std::uintptr_t>(self)))}});
    std::memset(self, 0x44, 0x18);
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
}
std::uint32_t __fastcall StubTimer(void* self, void*, std::uint32_t arg) {
    g_recorder->calls.push_back({kTimerConstruct, {0x7f000000u, arg}});
    std::memset(self, 0x55, kTimerBytes);
    return g_timerFails ? 0 : static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
}

struct Run {
    std::vector<std::uint8_t> bytes;
    std::vector<Call> calls;
    std::uint32_t eax = 0;
    bool timerOk = false;
};

Run RunConstructor(LogicThreadConstructFn fn, const std::vector<std::uint8_t>& start) {
    Run run;
    std::vector<std::uint8_t> buffer = start;
    Recorder recorder;
    recorder.base = buffer.data();
    g_recorder = &recorder;
    test::ScopedJump gameThread{kGameThreadConstruct, reinterpret_cast<const void*>(&StubGameThread)};
    test::ScopedJump vector{kEhVectorConstructor, reinterpret_cast<const void*>(&StubVector)};
    test::ScopedJump object{kObjectConstruct, reinterpret_cast<const void*>(&StubObject)};
    test::ScopedJump list{kWaitableListConstruct, reinterpret_cast<const void*>(&StubList)};
    test::ScopedJump timerConstruct{kTimerConstruct, reinterpret_cast<const void*>(&StubTimer)};
    auto* self = reinterpret_cast<CLogicThread*>(buffer.data());
    run.eax = recorder.Relative(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(fn(self, nullptr))));
    void* timer = self->timer;
    run.timerOk = timer != nullptr;
    if (timer != nullptr) {
        msvc6::GameOperatorDelete(timer);
        self->timer = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x7f000000u));
    }
    g_recorder = nullptr;
    buffer[kChatAllocatorOffset] = 0;  // (uninitialized in the original)
    run.bytes = buffer;
    run.calls = recorder.calls;
    return run;
}

bool SameRun(const Run& a, const Run& b) {
    if (a.bytes != b.bytes || a.eax != b.eax || a.timerOk != b.timerOk || a.calls.size() != b.calls.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.calls.size(); ++i) {
        if (a.calls[i].function != b.calls[i].function ||
            std::memcmp(a.calls[i].args, b.calls[i].args, sizeof(a.calls[i].args)) != 0) {
            return false;
        }
    }
    return true;
}

void CompareConstructor(test::Context& ctx, LogicThreadConstructFn candidate, int cases) {
    for (int c = 0; c < cases; ++c) {
        std::vector<std::uint8_t> start(kObjectBytes);
        for (auto& byte : start) {
            byte = static_cast<std::uint8_t>(ctx.rng().Next32());
        }
        const Run expected = RunConstructor(Original_CLogicThread_Construct, start);
        const Run actual = RunConstructor(candidate, start);
        if (!S3RE_EXPECT(SameRun(expected, actual))) {
            for (std::size_t i = 0; i < kObjectBytes; ++i) {
                if (expected.bytes[i] != actual.bytes[i]) {
                    ctx.Fail(__FILE__, __LINE__, "  case %d: first difference at +0x%zx (%02x / %02x), calls %zu / %zu", c, i,
                             expected.bytes[i], actual.bytes[i], expected.calls.size(), actual.calls.size());
                    return;
                }
            }
            ctx.Fail(__FILE__, __LINE__, "  case %d: calls or result differ (%zu / %zu calls)", c,
                     expected.calls.size(), actual.calls.size());
            return;
        }
    }
}

// Wrong: music_track left alone.
CLogicThread* __fastcall WrongMusicTrack(CLogicThread* self, void* edx) {
    const std::int32_t track = self->music_track;
    CLogicThread_Construct(self, edx);
    self->music_track = track;
    return self;
}

// Wrong: the list vtables in the other order.
CLogicThread* __fastcall WrongListVtable(CLogicThread* self, void* edx) {
    CLogicThread_Construct(self, edx);
    reinterpret_cast<WaitableBag*>(self->wait_set)->list_vtable = vtables::kWaitablePtrSListBase;
    return self;
}

}  // namespace

S3RE_TEST(CLogicThread_Construct_MatchesOriginal) {
    CompareConstructor(ctx, &CLogicThread_Construct, 50);
}

S3RE_TEST(CLogicThread_Construct_ComparisonDetectsWrongImplementation) {
    const LogicThreadConstructFn wrongs[] = {&WrongMusicTrack, &WrongListVtable};
    for (LogicThreadConstructFn wrong : wrongs) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareConstructor(probe, wrong, 3);
        S3RE_EXPECT(probe.failures() > 0);
    }
}

}  // namespace s3re::game
