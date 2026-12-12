// Thread and application members of the framework (Win32\Classes.cpp,
// DirectX\Gamebase.cpp; framework-r12).
//
// DirectX::CGameThread::CGameThread (0x005b5f60): () thiscall: CThread::
//   CThread(0, 0) (0x60df70); the bytes +0x28 (active) and +0x29, the
//   dwords +0x2c (requests), +0x34, +0x3c, +0x40 = 0 (+0x30 untouched);
//   vtables 0x65ca04 / 0x65c9f8; +0x38 = new CEvent (0x14 bytes, 0x60c510;
//   null: ThrowOutOfMemory("lpSigActive", Gamebase.cpp, 330)), Create(0, 1,
//   1, 0) (0x60c530: a manual-reset event, initially set); +0x34 = new
//   CCriticalSection (0x18 bytes, 0x60d650; null: ThrowOutOfMemory(
//   "lpSignalGuard", Gamebase.cpp, 337)). EAX = this.
//   Exceptions (FuncInfo 0x6811c8; 2026-12-10, the EH audit): the
//   CThread part is destroyed on any unwind after its constructor (state
//   0: 0x60dff0 on this + 4); a constructor that throws frees its memory
//   (states 1 and 3: operator delete); the Create, the critical section
//   and its check are a try block (states 2..3) whose catch (...)
//   0x5b6053 deletes the event (vtable slot 0 of its handle part +4, with
//   1) and rethrows. Ours: __finally blocks and
//   msvc6::CatchAllCleanUpRethrow, in the original's order.
// Win32::CMessagedThread::Start (0x0060f390): (CThread* parent) ret 4:
//   +4 = new CEvent (null if out of memory, no check), Create(0, 0, 0, 0)
//   (an auto-reset event), CThread::Start(parent) (0x60e060) on the
//   CThread virtual base, then the event's slot 0 Wait(GetTimeout(0), 1)
//   (0x60df50) until the new thread's OnStart (0x60f430) has its message
//   queue, then slot 1 of the event's handle part (+4; probably Close).
//   EAX: that call's.
// Win32::CApplication::DetachFromMedium (0x0060edb0): (bool all) ret 4:
//   DetachModule(hInstance +8, all ? 0x1f1f : 0x1f09) (0x61b190: copies the
//   executable's pages into memory so that the CD can be removed); a
//   negative result: ThrowHResult("error check", Classes.cpp, 290, result,
//   "") (its message string built from "" through two temporaries, the
//   allocator bytes the low byte of `all`). EAX = the result.

#include "game/framework/exception_strings.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "game/call.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CEvent_Construct(void* self, void* /*edx*/);    // framework/framework_small.cpp
void* __fastcall Win32_CCriticalSection_Construct(void* self, void* /*edx*/);  // framework/win32_synchronize.cpp
std::uint32_t __fastcall Win32_CEvent_Create(void* self, void* /*edx*/, std::uint32_t security,
                                             std::uint32_t manualReset, std::uint32_t initialState,
                                             std::uint32_t name);  // framework/win32_synchronize.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // framework/win32_errors.cpp
std::uint32_t __fastcall Win32_CThread_Construct(void* self, void* /*edx*/, std::uint32_t a,
                                                 std::uint32_t b);  // framework/framework_helpers.cpp
std::uint32_t __fastcall Win32_CThread_Destroy(void* self, void*);  // framework/win32_thread_destructors.cpp
std::uint32_t __fastcall Win32_CThread_Start(void* self, void* /*edx*/,
                                             std::uint32_t parameter);          // framework/win32_synchronize.cpp
std::uint32_t __fastcall Win32_GetTimeout(std::uint32_t kind);                  // framework/win32_app_members.cpp
std::uint32_t __stdcall Win32_DetachModule(void* module, std::uint32_t flags);  // framework/win32_detach_module.cpp
void __fastcall Win32_ThrowHResult(const char* text, const char* file, std::int32_t line, std::uint32_t hr,
                                   const msvc6::String* location);  // framework/win32_throwers.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kThreadConstruct = 0x0060df70;   // Win32::CThread::CThread(a, b)
constexpr std::uintptr_t kThreadPartDestruct = 0x0060dff0;  // the CThread part's destructor (on this + 4)
constexpr std::uintptr_t kThreadStart = 0x0060e060;       // Win32::CThread::Start(parent)
constexpr std::uintptr_t kEventConstruct = 0x0060c510;    // Win32::CEvent::CEvent
constexpr std::uintptr_t kEventCreate = 0x0060c530;       // Win32::CEvent::Create(a, b, c, d)
constexpr std::uintptr_t kSectionConstruct = 0x0060d650;  // Win32::CCriticalSection::CCriticalSection
constexpr std::uintptr_t kGetTimeout = 0x0060df50;        // Win32::GetTimeout (fastcall kind)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kDetachModule = 0x0061b190;      // Win32::DetachModule (stdcall)
constexpr std::uintptr_t kThrowHResult = 0x00611050;      // Win32::ThrowHResult (never returns)

constexpr std::uint32_t kEventBytes = 0x14;
constexpr std::uint32_t kSectionBytes = 0x18;
constexpr std::uint32_t kLineSigActive = 330;     // Gamebase.cpp
constexpr std::uint32_t kLineSignalGuard = 337;
constexpr std::uint32_t kLineDetach = 290;        // Classes.cpp
constexpr std::uint32_t kTimeoutStart = 0;        // GetTimeout's kind for the thread start
constexpr std::uint32_t kSlotWait = 0;            // the event's
constexpr std::uint32_t kSlotHandleClose = 1;     // its handle part's (+4)
constexpr std::uint32_t kDetachAll = 0x1f1f;      // DetachModule's flags
constexpr std::uint32_t kDetachSome = 0x1f09;

#pragma pack(push, 1)
// DirectX::CGameThread (the fields its constructor sets).
struct GameThreadFields {
    std::uint32_t vtable;        // +0x00
    std::uint32_t handleVtable;  // +0x04
    std::uint8_t unk08[0x28 - 0x08];
    std::uint8_t active;         // +0x28
    std::uint8_t waitInactive;   // +0x29
    std::uint8_t unk2a[2];
    std::uint32_t requests;      // +0x2c
    std::uint32_t unk30;         // +0x30 (not set)
    void* section;               // +0x34 Win32::CCriticalSection*
    void* event;                 // +0x38 Win32::CEvent*
    std::uint32_t stopResult;    // +0x3c
    std::uint32_t unk40;         // +0x40
};
// Win32::CMessagedThread: its vbtable pointer and the started event.
struct MessagedThreadFields {
    const std::int32_t* vbtable;  // +0x00
    std::uint8_t* startedEvent;   // +0x04 Win32::CEvent*
};
#pragma pack(pop)
static_assert(offsetof(GameThreadFields, active) == 0x28);
static_assert(offsetof(GameThreadFields, section) == 0x34);
static_assert(offsetof(GameThreadFields, unk40) == 0x40);

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Arg1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Arg2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using Arg4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                          std::uint32_t d);
using ThrowOutOfMemoryFn = void(__fastcall*)(const char* text, const char* file, std::uint32_t line);

template <typename Fn>
Fn CallAt(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

template <typename T>
T* PointerFrom(std::uint32_t value) {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(value));
}

// new T: operator new, then the constructor (null stays null).
template <typename Target>
void* NewObject(std::uint32_t bytes, Target constructor) {
    void* const memory = msvc6::GameOperatorNew(bytes);
    if (memory == nullptr) {
        return nullptr;
    }
    return PointerFrom<void>(reinterpret_cast<ThisFn>(constructor)(memory, nullptr));
}

// new T whose constructor may throw: the memory is freed on the unwind
// (the original's EH state while the constructor runs).
template <typename Target>
void* NewObjectFreedOnUnwind(std::uint32_t bytes, Target constructor) {
    void* const memory = msvc6::GameOperatorNew(bytes);
    if (memory == nullptr) {
        return nullptr;
    }
    void* object = nullptr;
    __try {
        object = PointerFrom<void>(reinterpret_cast<ThisFn>(constructor)(memory, nullptr));
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(memory);
        }
    }
    return object;
}

std::uint32_t CallVirtual(void* object, std::uint32_t slot) {
    const auto* vtable = *static_cast<const std::uintptr_t* const*>(object);
    return CallAt<ThisFn>(vtable[slot])(object, nullptr);
}

std::uint32_t CallVirtual(void* object, std::uint32_t slot, std::uint32_t a) {
    const auto* vtable = *static_cast<const std::uintptr_t* const*>(object);
    return CallAt<Arg1Fn>(vtable[slot])(object, nullptr, a);
}

std::uint32_t CallVirtual(void* object, std::uint32_t slot, std::uint32_t a, std::uint32_t b) {
    const auto* vtable = *static_cast<const std::uintptr_t* const*>(object);
    return CallAt<Arg2Fn>(vtable[slot])(object, nullptr, a, b);
}

}  // namespace

void* __fastcall DirectX_CGameThread_Construct(void* self, void* edx);
std::uint32_t __fastcall Win32_CMessagedThread_Start(void* self, void* edx, void* parent);
std::uint32_t __fastcall Win32_CApplication_DetachFromMedium(void* self, void* edx, std::uint32_t all);
using GameThreadCtorFn = decltype(&DirectX_CGameThread_Construct);
using MessagedStartFn = decltype(&Win32_CMessagedThread_Start);
using DetachFromMediumFn = decltype(&Win32_CApplication_DetachFromMedium);

S3RE_HOOK(0x005b5f60, DirectX_CGameThread_Construct, GameThreadCtorFn, Original_DirectX_CGameThread_Construct,
          DirectX_CGameThread_Construct);
S3RE_HOOK(0x0060f390, Win32_CMessagedThread_Start, MessagedStartFn, Original_Win32_CMessagedThread_Start,
          Win32_CMessagedThread_Start);
S3RE_HOOK(0x0060edb0, Win32_CApplication_DetachFromMedium, DetachFromMediumFn,
          Original_Win32_CApplication_DetachFromMedium, Win32_CApplication_DetachFromMedium);

namespace {

constexpr std::uint32_t kSlotScalarDelete = 0;  // of the event's handle part (+4)

// 0x5b5ff2..0x5b603b, the try block: Create, the critical section.
void CreateEventAndSection(GameThreadFields* thread) {
    S3RE_CALL_AS(kEventCreate, Win32_CEvent_Create, Arg4Fn)(thread->event, nullptr, 0, 1, 1, 0);
    thread->section =
        NewObjectFreedOnUnwind(kSectionBytes, S3RE_CALL(kSectionConstruct, Win32_CCriticalSection_Construct));
    if (thread->section == nullptr) {
        S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, ThrowOutOfMemoryFn)(
            texts::kLpSignalGuard.c_str(), texts::kGamebaseFile.c_str(), kLineSignalGuard);
    }
}

// 0x5b5f8f..: everything after the CThread part.
void ConstructGameThreadParts(GameThreadFields* thread) {
    thread->active = 0;
    thread->waitInactive = 0;
    thread->requests = 0;
    thread->section = nullptr;
    thread->stopResult = 0;
    thread->unk40 = 0;
    thread->vtable = vtables::kCGameThread;
    thread->handleVtable = vtables::kCGameThread_sub4;

    thread->event = NewObjectFreedOnUnwind(kEventBytes, S3RE_CALL(kEventConstruct, Win32_CEvent_Construct));
    if (thread->event == nullptr) {
        S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, ThrowOutOfMemoryFn)(
            texts::kLpSigActive.c_str(), texts::kGamebaseFile.c_str(), kLineSigActive);
    }
    msvc6::CatchAllCleanUpRethrow([&] { CreateEventAndSection(thread); },
                                  [&] {
                                      // catch (...) 0x5b6053: delete the event, throw;
                                      if (thread->event != nullptr) {
                                          CallVirtual(static_cast<std::uint8_t*>(thread->event) + 4,
                                                      kSlotScalarDelete, 1);
                                      }
                                  });
}

}  // namespace

// Purpose: constructor of the game's threads' base class (logic, draw,
// network): not active, no requests, the event it waits on while inactive
// and the critical section that guards the requests.
void* __fastcall DirectX_CGameThread_Construct(void* self, void* /*edx*/) {
    auto* const thread = static_cast<GameThreadFields*>(self);
    S3RE_CALL_AS(kThreadConstruct, Win32_CThread_Construct, Arg2Fn)(self, nullptr, 0, 0);
    __try {
        ConstructGameThreadParts(thread);
    } __finally {
        if (AbnormalTermination()) {  // EH state 0
            S3RE_CALL_AS(kThreadPartDestruct, Win32_CThread_Destroy, ThisFn)(static_cast<std::uint8_t*>(self) + 4,
                                                                             nullptr);
        }
    }
    return self;
}

// Purpose: starts a thread that has a message queue and waits until the
// new thread has created it (so that messages can be posted to it at once).
std::uint32_t __fastcall Win32_CMessagedThread_Start(void* self, void* /*edx*/, void* parent) {
    auto* const thread = static_cast<MessagedThreadFields*>(self);
    thread->startedEvent =
        static_cast<std::uint8_t*>(NewObject(kEventBytes, S3RE_CALL(kEventConstruct, Win32_CEvent_Construct)));
    S3RE_CALL_AS(kEventCreate, Win32_CEvent_Create, Arg4Fn)(thread->startedEvent, nullptr, 0, 0, 0, 0);
    std::uint8_t* const threadPart = static_cast<std::uint8_t*>(self) + thread->vbtable[1];
    S3RE_CALL_AS(kThreadStart, Win32_CThread_Start, Arg1Fn)(
        threadPart, nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(parent)));
    using TimeoutFn = std::uint32_t(__fastcall*)(std::uint32_t kind);
    const std::uint32_t timeout = S3RE_CALL_AS(kGetTimeout, Win32_GetTimeout, TimeoutFn)(kTimeoutStart);
    CallVirtual(thread->startedEvent, kSlotWait, timeout, 1);
    return CallVirtual(thread->startedEvent + 4, kSlotHandleClose);
}

// Purpose: copies the game's executable into memory (all of it, or only
// some sections) so that the CD can be taken out while the game runs.
std::uint32_t __fastcall Win32_CApplication_DetachFromMedium(void* self, void* /*edx*/, std::uint32_t all) {
    const std::uint32_t instance = static_cast<const std::uint32_t*>(self)[2];  // +8 hInstance
    using DetachModuleFn = std::int32_t(__stdcall*)(std::uint32_t module, std::uint32_t flags);
    const std::int32_t result = S3RE_CALL_AS(kDetachModule, Win32_DetachModule, DetachModuleFn)(
        instance, static_cast<std::uint8_t>(all) != 0 ? kDetachAll : kDetachSome);
    if (result < 0) {
        const auto allocator = static_cast<std::uint8_t>(all);
        String message;
        framework::MakeEmpty(&message, allocator);
        framework::AssignThroughAssigns(&message, texts::kEmpty.c_str(), allocator);
        using ThrowHResultFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                                 std::int32_t result, const String* message);
        S3RE_CALL_AS(kThrowHResult, Win32_ThrowHResult, ThrowHResultFn)(
            texts::kErrorCheck.c_str(), texts::kClassesFile.c_str(), kLineDetach, result, &message);
        msvc6::String_Tidy(&message, nullptr, 1);  // (not reached: ThrowHResult never returns)
    }
    return static_cast<std::uint32_t>(result);
}

}  // namespace s3re::game
