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
// When something throws, the original's EH frame (FuncInfo 0x67e020, 7
// states) destroys what was built, newest first: the timer block (operator
// delete, state 6, while CTimer::CTimer runs), the 20 message lines (`eh
// vector destructor iterator` 0x61f18a with 0x409a50, state 5: the timer's
// new and the out-of-memory throw), the chat wstring (0x409a50, state 4),
// the waitable bag (~CWin32WaitableBag 0x463020 once its list is built,
// state 3; ~CObject 0x610330 while the list constructor runs, state 2), the
// 16 caption strings (the iterator with ~string 0x401b60, state 1) and the
// base (~CGameThread 0x5b60a0 on the CWin32Handle part this + 4, state 0).
// Ours: one __finally per state, in that order (b2-part4).

#include "game/call.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game::framework {
// Types of the declarations below.
struct CTimer;
}  // namespace s3re::game::framework

namespace s3re::msvc6 {
// Types of the declarations below.
struct WString;
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Types of the declarations below.
struct IsvListBase;
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __stdcall EhVector_Construct(char* ptr, std::uint32_t size, std::int32_t count, void (__fastcall*)(void*,void*), void (__fastcall*)(void*,void*));  // msvc6/crt_eh_vector.cpp
void __stdcall EhVector_Destroy(char* ptr, std::uint32_t size, std::int32_t count, void (__fastcall*)(void*,void*));  // msvc6/crt_eh_vector.cpp
void __fastcall WString_Destroy(WString* self, void* edx);  // msvc6/wstring.cpp
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
IsvListBase* __fastcall IsvListConstructor_53ea60(IsvListBase* self, void*);  // watcom/list_iterators.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
framework::CTimer* __fastcall Win32_CTimer_Construct(framework::CTimer* self, void*, std::uint32_t resolution);  // framework/win32_timer.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
void* __fastcall Win32_CObject_Construct(void* self, void*);  // framework/win32_classes.cpp
void* __fastcall DirectX_CGameThread_Construct(void* self, void*);  // framework/win32_thread_members.cpp
std::uint32_t __fastcall DirectX_CGameThread_Destroy(void* self, void*);  // framework/win32_thread_destructors.cpp

namespace {

constexpr std::uintptr_t kGameThreadConstruct = 0x005b5f60;      // DirectX::CGameThread::CGameThread
constexpr std::uintptr_t kEhVectorConstructor = 0x0061ff7f;      // CRT `eh vector constructor iterator' (stdcall)
S3RE_CODE_CONSTANT std::uintptr_t kStringConstruct = S3RE_CODE(0x00523540, String_EmptyHighByteAllocator);          // std::string::string()
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);            // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kMessageLineDestroy = S3RE_CODE(0x00409a50, WString_Destroy);       // the message line's destructor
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

void ConstructArray(void* first, std::uint32_t size, std::uint32_t count, std::uintptr_t constructor,
                    std::uintptr_t destructor) {
    S3RE_CALL_AS(kEhVectorConstructor, msvc6::EhVector_Construct, VectorConstructFn)(first, size, count, constructor, destructor);
}

}  // namespace

using LogicThreadConstructFn = CLogicThread*(__fastcall*)(CLogicThread* self, void* edx);
CLogicThread* __fastcall CLogicThread_Construct(CLogicThread* self, void* edx);

S3RE_HOOK(0x0053c5e0, CLogicThread_Construct, LogicThreadConstructFn, Original_CLogicThread_Construct,
          CLogicThread_Construct);

namespace {

constexpr std::uintptr_t kEhVectorDestructor = 0x0061f18a;  // CRT `eh vector destructor iterator' (stdcall)
constexpr std::uintptr_t kGameThreadDestroy = 0x005b60a0;   // DirectX::CGameThread::~CGameThread (CWin32Handle part)
S3RE_CODE_CONSTANT std::uintptr_t kObjectDestroy = S3RE_CODE(0x00610330, Win32_CObject_Destroy);       // Win32::CObject::~CObject
S3RE_CODE_CONSTANT std::uintptr_t kWaitableBagDestroy = S3RE_CODE(0x00463020, Win32_CWin32WaitableBag_Waitable_Destructor);  // ~CWin32WaitableBag<CWin32Waitable>
S3RE_CODE_CONSTANT std::uintptr_t kWStringDestroy = S3RE_CODE(0x00409a50, WString_Destroy);      // the chat wstring's / a message line's destructor
constexpr std::size_t kHandlePart = 4;                      // the CWin32Handle part (~CGameThread's `this`)

using VectorDestructFn = void(__stdcall*)(void* first, std::uint32_t size, std::uint32_t count,
                                          std::uintptr_t destructor);

void DestroyArray(void* first, std::uint32_t size, std::uint32_t count, std::uintptr_t destructor) {
    S3RE_CALL_AS(kEhVectorDestructor, msvc6::EhVector_Destroy, VectorDestructFn)(first, size, count, destructor);
}

// 0x53c6bf..0x53c6fb: the chat wstring empty in place, the chat state.
void ConstructChat(CLogicThread* self) {
    auto* chat = reinterpret_cast<WStringFields*>(self->chat_text);
    chat->ptr = 0;
    chat->allocator = 0;  // (an uninitialized stack byte in the original)
    chat->length = 0;
    chat->capacity = 0;
    self->chat_open = 0;
    self->chat_prompt_length = 0;
}

// 0x53c706..0x53c789 (state 5): the remaining fields, the vtables and the
// timer; the timer's block is freed if its constructor throws (state 6).
void ConstructRest(CLogicThread* self) {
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
    void* const block = msvc6::GameOperatorNew(kTimerBytes);
    void* timer = nullptr;
    if (block != nullptr) {
        __try {
            timer = reinterpret_cast<void*>(
                static_cast<std::uintptr_t>(S3RE_CALL_AS(kTimerConstruct, Win32_CTimer_Construct, MemberArgFn)(block, nullptr, 0)));
        } __finally {
            if (AbnormalTermination()) {
                msvc6::GameOperatorDelete(block);
            }
        }
    }
    self->timer = timer;
    if (timer == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpTimer.c_str(), texts::kLogicInitFile.c_str(),
                                                               kTimerCheckLine);
    }
}

// States 2..5: the waitable bag, the chat wstring, the message lines, the
// rest; each part destroyed again when a later one throws.
void ConstructMembers(CLogicThread* self) {
    auto* bag = reinterpret_cast<WaitableBag*>(self->wait_set);
    bool bagBuilt = false;
    S3RE_CALL(kObjectConstruct, Win32_CObject_Construct)(bag, nullptr);
    __try {
        S3RE_CALL_AS(kWaitableListConstruct, watcom::IsvListConstructor_53ea60, MemberFn)(&bag->list_vtable, nullptr);
        bag->list_10 = 0;
        bag->list_14 = 0;
        bag->list_vtable = vtables::kWaitablePtrSListBase;
        bag->vtable = vtables::kCWin32WaitableBag;
        bag->list_vtable = vtables::kWaitablePtrSList;
        bag->list_04 = kListGrowth;
        bagBuilt = true;
        ConstructChat(self);
        __try {
            ConstructArray(self->messages, sizeof(MessageLine), kMessageLines, kStringConstruct, kMessageLineDestroy);
            __try {
                ConstructRest(self);
            } __finally {
                if (AbnormalTermination()) {  // state 5
                    DestroyArray(self->messages, sizeof(MessageLine), kMessageLines, kMessageLineDestroy);
                }
            }
        } __finally {
            if (AbnormalTermination()) {  // state 4
                S3RE_CALL_AS(kWStringDestroy, msvc6::WString_Destroy, MemberFn)(self->chat_text, nullptr);
            }
        }
    } __finally {
        if (AbnormalTermination()) {  // state 3 (the bag) or 2 (its CObject part)
            reinterpret_cast<MemberFn>(bagBuilt ? kWaitableBagDestroy : kObjectDestroy)(bag, nullptr);
        }
    }
}

}  // namespace

// Purpose: Builds the logic thread object (the simulation's thread) with its
// message lines, wait set and 64 ms timer, before the game starts it.
CLogicThread* __fastcall CLogicThread_Construct(CLogicThread* self, void* /*edx*/) {
    S3RE_CALL(kGameThreadConstruct, DirectX_CGameThread_Construct)(self, nullptr);
    __try {
        self->group_selection_changed = 0xffffffffu;  // (+0x4c; ProcessEvents' selection state, -1 before the first)
        self->last_game_end_check = 0;
        ConstructArray(self->save_slot_captions, kStringBytes, kStatusStrings, kStringConstruct, kStringDestroy);
        __try {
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
            ConstructMembers(self);
        } __finally {
            if (AbnormalTermination()) {  // state 1
                DestroyArray(self->save_slot_captions, kStringBytes, kStatusStrings, kStringDestroy);
            }
        }
    } __finally {
        if (AbnormalTermination()) {  // state 0
            S3RE_CALL(kGameThreadDestroy, DirectX_CGameThread_Destroy)(reinterpret_cast<std::uint8_t*>(self) + kHandlePart,
                                                          nullptr);
        }
    }
    return self;
}

#if S3RE_WITH_TESTS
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
int g_throwAt = -1;  // the stubbed constructor call (0..5) that throws (-1: none)
int g_constructorCalls = 0;
std::uint32_t g_thrownValue = 0;

// A stubbed constructor throws a game C++ exception (an int) when its turn
// has come (g_throwAt).
void MaybeThrow() {
    if (g_constructorCalls++ != g_throwAt) {
        return;
    }
    using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t info);
    g_thrownValue = 0x7e57u + static_cast<std::uint32_t>(g_throwAt);
    S3RE_CALL_AS(0x0061f027, msvc6::Crt_CxxThrowException, ThrowFn)(&g_thrownValue, throw_info::kInt);
}

std::uint32_t Rel(const void* p) {
    return g_recorder->Relative(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)));
}

// The unwind actions, recorded (they destroy nothing here: the members are
// stub-built).
std::uint32_t __fastcall StubGameThreadDestroy(void* self, void*) {
    g_recorder->calls.push_back({kGameThreadDestroy, {Rel(self)}});
    return 0;
}
void __stdcall StubVectorDestroy(void* first, std::uint32_t size, std::uint32_t count, std::uintptr_t dtor) {
    g_recorder->calls.push_back({kEhVectorDestructor, {Rel(first), size, count, static_cast<std::uint32_t>(dtor)}});
}
std::uint32_t __fastcall StubObjectDestroy(void* self, void*) {
    g_recorder->calls.push_back({kObjectDestroy, {Rel(self)}});
    return 0;
}
std::uint32_t __fastcall StubBagDestroy(void* self, void*) {
    g_recorder->calls.push_back({kWaitableBagDestroy, {Rel(self)}});
    return 0;
}
std::uint32_t __fastcall StubWStringDestroy(void* self, void*) {
    g_recorder->calls.push_back({kWStringDestroy, {Rel(self)}});
    return 0;
}
// operator delete: recorded (blocks outside the object as one value) and
// left allocated.
std::uint32_t __cdecl StubDelete(void* block) {
    const std::uint32_t relative = Rel(block);
    g_recorder->calls.push_back(
        {0x0061e4ef, {relative >= 0x70000000u && relative < 0x70000000u + kObjectBytes ? relative : 0xb10c0000u}});
    return 0;
}

std::uint32_t __fastcall StubGameThread(void* self, void*) {
    g_recorder->calls.push_back({kGameThreadConstruct, {g_recorder->Relative(static_cast<std::uint32_t>(
                                                                 reinterpret_cast<std::uintptr_t>(self)))}});
    std::memset(static_cast<std::uint8_t*>(self) + 8, 0x11, 0x40);
    MaybeThrow();
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
}
void __stdcall StubVector(void* first, std::uint32_t size, std::uint32_t count, std::uintptr_t ctor,
                          std::uintptr_t dtor) {
    g_recorder->calls.push_back({kEhVectorConstructor,
                                 {g_recorder->Relative(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(first))),
                                  size, count, static_cast<std::uint32_t>(ctor), static_cast<std::uint32_t>(dtor)}});
    std::memset(first, 0x22, size * count);
    MaybeThrow();
}
std::uint32_t __fastcall StubObject(void* self, void*) {
    g_recorder->calls.push_back({kObjectConstruct, {g_recorder->Relative(static_cast<std::uint32_t>(
                                                             reinterpret_cast<std::uintptr_t>(self)))}});
    *static_cast<std::uint32_t*>(self) = 0x33333333u;
    MaybeThrow();
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
}
std::uint32_t __fastcall StubList(void* self, void*) {
    g_recorder->calls.push_back({kWaitableListConstruct, {g_recorder->Relative(static_cast<std::uint32_t>(
                                                                   reinterpret_cast<std::uintptr_t>(self)))}});
    std::memset(self, 0x44, 0x18);
    MaybeThrow();
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
}
std::uint32_t __fastcall StubTimer(void* self, void*, std::uint32_t arg) {
    g_recorder->calls.push_back({kTimerConstruct, {0x7f000000u, arg}});
    std::memset(self, 0x55, kTimerBytes);
    MaybeThrow();
    return g_timerFails ? 0 : static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
}

struct Run {
    std::vector<std::uint8_t> bytes;
    std::vector<Call> calls;
    std::uint32_t eax = 0;
    bool timerOk = false;
    std::uint32_t thrown = 0;  // 1: a game C++ exception came out
};

int CatchCxx(const EXCEPTION_POINTERS* info) {
    return info->ExceptionRecord->ExceptionCode == 0xE06D7363u ? EXCEPTION_EXECUTE_HANDLER
                                                               : EXCEPTION_CONTINUE_SEARCH;
}

bool CallGuarded(LogicThreadConstructFn fn, CLogicThread* self, CLogicThread** result) {
    __try {
        *result = fn(self, nullptr);
        return false;
    } __except (CatchCxx(GetExceptionInformation())) {
        return true;
    }
}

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
    g_constructorCalls = 0;
    CLogicThread* result = nullptr;
    {
        test::ScopedJump gameThreadDestroy{kGameThreadDestroy, reinterpret_cast<const void*>(&StubGameThreadDestroy)};
        test::ScopedJump vectorDestroy{kEhVectorDestructor, reinterpret_cast<const void*>(&StubVectorDestroy)};
        test::ScopedJump objectDestroy{kObjectDestroy, reinterpret_cast<const void*>(&StubObjectDestroy)};
        test::ScopedJump bagDestroy{kWaitableBagDestroy, reinterpret_cast<const void*>(&StubBagDestroy)};
        test::ScopedJump wstringDestroy{kWStringDestroy, reinterpret_cast<const void*>(&StubWStringDestroy)};
        test::ScopedJump deleteBlock{0x0061e4ef, reinterpret_cast<const void*>(&StubDelete)};
        run.thrown = CallGuarded(fn, self, &result) ? 1 : 0;
    }
    run.eax = run.thrown != 0 ? 0 : Rel(result);
    void* timer = self->timer;
    run.timerOk = timer != nullptr;
    if (timer != nullptr && run.thrown == 0) {
        msvc6::GameOperatorDelete(timer);
        self->timer = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x7f000000u));
    } else if (timer != nullptr) {
        self->timer = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x7f000000u));  // (left allocated)
    }
    g_recorder = nullptr;
    buffer[kChatAllocatorOffset] = 0;  // (uninitialized in the original)
    run.bytes = buffer;
    run.calls = recorder.calls;
    return run;
}

bool SameRun(const Run& a, const Run& b) {
    if (a.bytes != b.bytes || a.eax != b.eax || a.timerOk != b.timerOk || a.thrown != b.thrown ||
        a.calls.size() != b.calls.size()) {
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
        // Every second case throws: from one of the six stubbed
        // constructors, or (timer constructor returning null) the
        // out-of-memory check.
        g_throwAt = -1;
        g_timerFails = false;
        if (c % 2 == 1) {
            const std::uint32_t pick = ctx.rng().Below(7);
            g_throwAt = pick < 6 ? static_cast<int>(pick) : -1;
            g_timerFails = pick == 6;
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
            ctx.Fail(__FILE__, __LINE__, "  case %d (throw at %d, timer fails %d): calls or result differ (%zu / %zu calls, thrown %u / %u)", c,
                     g_throwAt, g_timerFails ? 1 : 0, expected.calls.size(), actual.calls.size(), expected.thrown,
                     actual.thrown);
            return;
        }
    }
}

// Wrong: the base destroyed once more while unwinding.
CLogicThread* __fastcall WrongExtraUnwind(CLogicThread* self, void* edx) {
    CLogicThread* result = self;
    __try {
        result = CLogicThread_Construct(self, edx);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kGameThreadDestroy, DirectX_CGameThread_Destroy)(reinterpret_cast<std::uint8_t*>(self) + kHandlePart,
                                                                       nullptr);
        }
    }
    return result;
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
    CompareConstructor(ctx, &CLogicThread_Construct, 200);
    g_throwAt = -1;
    g_timerFails = false;
}

S3RE_TEST(CLogicThread_Construct_ComparisonDetectsWrongImplementation) {
    const LogicThreadConstructFn wrongs[] = {&WrongMusicTrack, &WrongListVtable, &WrongExtraUnwind};
    for (LogicThreadConstructFn wrong : wrongs) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareConstructor(probe, wrong, 20);
        S3RE_EXPECT(probe.failures() > 0);
    }
    g_throwAt = -1;
    g_timerFails = false;
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
