// The destructor chain of the game's threads (Win32\Classes.cpp,
// Win32\synchronize.ipp, DirectX\Gamebase.cpp): CLogicThread ->
// DirectX::CGameThread -> Win32::CThread -> Win32::CWin32Waitable ->
// Win32::CWin32Handle -> Win32::CObject. The classes have a virtual base
// (CWin32Handle at +4), so each destructor gets ECX = the object + 4 (the
// CWin32Handle part, "self" below) and the scalar deleting destructors
// free self - 4. Offsets in the comments are relative to the full object.
//
// Win32::CWin32Handle::~CWin32Handle (0x0060beb0): vtable 0x65d654, Close
//   0x60bf20 (CloseHandle when owned), then ~CObject 0x610330.
// Win32::CWin32Waitable::~CWin32Waitable (0x0060bfe0): vtables 0x65d660 at
//   +0 / 0x65d670 at +4; with a waitable bag (+0x10): its list (bag + 4)
//   clearAndDestroy 0x60b560, the bag's deleting destructor (slot 0, 1),
//   +0x10 = 0; then ~CWin32Handle on self (null if self - 4 were null, as
//   the compiler's adjustment does).
// Win32::CThread::~CThread (0x0060dff0): vtables 0x65d710 / 0x65d704;
//   with bit 2 of byte +0x18 set (the thread still runs), VERIFY failure
//   "Thread destruction before it's finished" (Classes.cpp line 63,
//   ThrowAssertmentFailed 0x6119b0); then ~CWin32Waitable. When that
//   throws, the original's unwinding still runs ~CWin32Waitable; ours does
//   the same with a guard.
// Win32::CCriticalSection::~CCriticalSection (0x0060d660): DeleteCriticalSection
//   (this) through S3.EXE's import; EAX: its result (nothing).
// DirectX::CGameThread::~CGameThread (0x005b60a0): vtables 0x65ca04 /
//   0x65c9f8; DebugLog "CGameThread::~CGameThread:: iCoInitOpen" when +0x40
//   is set; the object at +0x38: its +4 part's slot 0 (1) (a deleting
//   destructor); the critical section at +0x34: destroyed and freed (game
//   operator delete); then ~CThread.
// (DirectX::CGameThread's scalar deleting destructor 0x5b6070 is in
// msvc6/deleting_destructors.cpp.)

#include "watcom/isv_slist.h"
#include "game/framework/thread_layout.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/replacements.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct IsvSList;
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

constexpr std::uintptr_t kHandleClose = 0x0060bf20;      // Win32::CWin32Handle::Close
constexpr std::uintptr_t kObjectDestroy = 0x00610330;    // Win32::CObject::~CObject
constexpr std::uintptr_t kListClearAndDestroy = 0x0060b560;
constexpr std::uintptr_t kHandleDestroy = 0x0060beb0;
S3RE_CODE_CONSTANT std::uintptr_t kWaitableDestroy = S3RE_CODE(0x0060bfe0, Win32_CWin32Waitable_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kThreadDestroy = S3RE_CODE(0x0060dff0, Win32_CThread_Destroy);
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // fastcall (expression, file; line)
constexpr std::uintptr_t kOperatorDelete = 0x0061e4ef;

constexpr std::uint8_t kThreadRunning = 4;     // CThread +0x18 bit 2
constexpr std::uint32_t kThreadVerifyLine = 63;

// The object whose CWin32Handle part (at +4, the destructors' `this`) is
// `self`.
template <typename Object>
Object* ObjectOf(framework::CWin32Handle* self) {
    return reinterpret_cast<Object*>(reinterpret_cast<std::uint8_t*>(self) - offsetof(framework::CWaitable, handle));
}

template <typename R = std::uint32_t, typename Target, typename... Args>
R CallThis(Target address, const void* self, Args... args) {
    using Fn = R(__fastcall*)(const void*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

constexpr std::uint32_t kDeleteFlag = 1;  // the deleting destructors' "free the memory too"

// Runs a base destructor when it goes out of scope, also during unwinding
// (as the original's exception state does).
struct BaseDestructor {
    std::uintptr_t address;
    framework::CWin32Handle* self;
    ~BaseDestructor() { CallThis(address, self); }
};

}  // namespace

using CriticalSectionDestroyFn = std::uint32_t(__fastcall*)(s3re::game::framework::CCriticalSection* self, void* edx);

// Purpose: Destroys a Windows handle wrapper: closes the handle if the
// object owns it.
void __fastcall Win32_CWin32Handle_Destroy(s3re::game::framework::CWin32Handle* self, void*) {
    msvc6::StoreVtableWord(self, vtables::kCWin32Handle);
    self->Close();
    self->CObject::Destroy();
}

// Purpose: Destroys a waitable object (event, thread...): frees the list
// of objects waited for together with it, then the handle.
void __fastcall Win32_CWin32Waitable_Destroy(s3re::game::framework::CWin32Handle* self, void*) {
    framework::CWaitable* const waitable = ObjectOf<framework::CWaitable>(self);
    waitable->vtable = vtables::kCWin32Waitable;
    msvc6::StoreVtableWord(&waitable->handle, vtables::kCWin32Waitable_sub4);
    if (waitable->bag != nullptr) {
        waitable->bag->waitables->ClearAndDestroy();
        if (waitable->bag != nullptr) {
            waitable->bag->Virtual().DeletingDestructor(kDeleteFlag);
        }
        waitable->bag = nullptr;
    }
    // (A null object would pass null, as the compiler's adjustment does.)
    framework::CWin32Handle* const handle = waitable != nullptr ? self : nullptr;
    handle->Destroy();
}

// Purpose: Destroys a thread object; destroying a thread that still runs
// is a programming error (an assertion).
void __fastcall Win32_CThread_Destroy(s3re::game::framework::CWin32Handle* self, void*) {
    framework::CThread* const thread = ObjectOf<framework::CThread>(self);
    thread->vtable = vtables::kCThread;
    msvc6::StoreVtableWord(&thread->handle, vtables::kCThread_sub4);
    const BaseDestructor base{kWaitableDestroy, self};
    if ((thread->state & kThreadRunning) != 0) {
        using ThrowFn = void(__fastcall*)(const char*, const char*, std::uint32_t);
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
            texts::kThreadDestroyedRunning.c_str(), texts::kClassesFile.c_str(), kThreadVerifyLine);
    }
}

// Purpose: Frees a Windows critical section.
void __fastcall Win32_CCriticalSection_Destroy(s3re::game::framework::CCriticalSection* self, void*) {
    g_importDeleteCriticalSection.get()(self);
}

// Purpose: Destroys one of the game's threads (logic, draw, network): its
// helper objects and critical section, then the thread.
void __fastcall DirectX_CGameThread_Destroy(s3re::game::framework::CWin32Handle* self, void*) {
    framework::CGameThread* const thread = ObjectOf<framework::CGameThread>(self);
    thread->vtable = vtables::kCGameThread;
    msvc6::StoreVtableWord(&thread->handle, vtables::kCGameThread_sub4);
    const BaseDestructor base{kThreadDestroy, self};
    if (thread->com_count != 0) {
        GameDebugLog(texts::kGameThreadCoInitOpen);
    }
    if (thread->event != nullptr) {
        thread->event->handle.Virtual().DeletingDestructor(kDeleteFlag);
    }
    framework::CCriticalSection* const section = thread->section;
    if (section != nullptr) {
        section->Destroy();
        msvc6::GameOperatorDelete(section);
    }
}

S3RE_HOOK(0x0060beb0, Win32_CWin32Handle_Destroy, decltype(&Win32_CWin32Handle_Destroy), Original_Win32_CWin32Handle_Destroy,
          Win32_CWin32Handle_Destroy);
S3RE_HOOK(0x0060bfe0, Win32_CWin32Waitable_Destroy, decltype(&Win32_CWin32Waitable_Destroy), Original_Win32_CWin32Waitable_Destroy,
          Win32_CWin32Waitable_Destroy);
S3RE_HOOK(0x0060dff0, Win32_CThread_Destroy, decltype(&Win32_CThread_Destroy), Original_Win32_CThread_Destroy, Win32_CThread_Destroy);
S3RE_HOOK(0x0060d660, Win32_CCriticalSection_Destroy, decltype(&Win32_CCriticalSection_Destroy),
          Original_Win32_CCriticalSection_Destroy, Win32_CCriticalSection_Destroy);
S3RE_HOOK(0x005b60a0, DirectX_CGameThread_Destroy, decltype(&DirectX_CGameThread_Destroy), Original_DirectX_CGameThread_Destroy,
          DirectX_CGameThread_Destroy);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: each destructor on random object images, with the next base
// destructor and the other callees as recording stubs (thiscall stubs;
// operator delete, DeleteCriticalSection and the assertion thrower as
// recording fakes that return), virtual slots of a recording vtable.
// Compared: the object, EAX where callers use it (the deleting destructor),
// the calls in order (addresses relative to the object image).
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kImageBytes = 0x80;

struct Recorder {
    std::vector<std::uint32_t> log;
    std::uintptr_t base = 0;
    std::uint32_t Rel(std::uintptr_t address) const {
        return static_cast<std::uint32_t>(address - base);
    }
};
Recorder* g_recorder = nullptr;

void __cdecl FakeDelete(std::uint32_t address) {
    g_recorder->log.insert(g_recorder->log.end(), {0xde1u, g_recorder->Rel(address)});
}
void __stdcall FakeDeleteCriticalSection(void* section) {
    g_recorder->log.insert(g_recorder->log.end(), {0xc5u, g_recorder->Rel(reinterpret_cast<std::uintptr_t>(section))});
}
void __fastcall FakeThrowAssertment(const char* expression, const char* file, std::uint32_t line) {
    g_recorder->log.insert(g_recorder->log.end(),
                           {0xa55u, reinterpret_cast<std::uint32_t>(expression), reinterpret_cast<std::uint32_t>(file), line});
}
std::uint32_t __fastcall FakeBase(void* self, void*) {
    g_recorder->log.insert(g_recorder->log.end(), {0xba5eu, g_recorder->Rel(reinterpret_cast<std::uintptr_t>(self))});
    return 0x1234;
}
std::uint32_t __fastcall FakeSlot0(void* self, void*, std::uint32_t flags) {
    g_recorder->log.insert(g_recorder->log.end(), {0x510u, g_recorder->Rel(reinterpret_cast<std::uintptr_t>(self)), flags});
    return 0;
}

struct Outcome {
    std::uint32_t eax;
    std::vector<std::uint8_t> image;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    std::vector<DebugLogCall> logs;
};

using Caller = std::uint32_t (*)(void* self, bool original, std::uint32_t flags);

Outcome Run(const std::vector<std::uint8_t>& start, Caller call, bool original, std::uint32_t flags,
            std::uint32_t pointerMask) {
    Outcome out;
    out.image = start;
    std::uint8_t* image = out.image.data();
    Recorder recorder;
    recorder.base = reinterpret_cast<std::uintptr_t>(image);
    g_recorder = &recorder;
    // A fake vtable for the bag (+0x10), the owned object's part (+0x38 + 4)
    // and the critical section (+0x34): their pointers lead into the image.
    void* vtable[1] = {reinterpret_cast<void*>(&FakeSlot0)};
    auto setPointer = [&](std::size_t at, std::size_t target, std::uint32_t bit) {
        const std::uint32_t value = (pointerMask & bit) != 0 ? static_cast<std::uint32_t>(recorder.base + target) : 0;
        std::memcpy(image + at, &value, 4);
    };
    setPointer(0x10, 0x48, 1);   // bag -> +0x48 (vtable there)
    setPointer(0x34, 0x58, 2);   // critical section -> +0x58
    setPointer(0x38, 0x60, 4);   // owned object -> +0x60 (part at +0x64 has the vtable)
    void* const table = vtable;
    std::memcpy(image + 0x48, &table, 4);
    std::memcpy(image + 0x64, &table, 4);
    const void* fakeDcs = reinterpret_cast<const void*>(&FakeDeleteCriticalSection);
    test::PatchBytes(g_importDeleteCriticalSection.address(), &fakeDcs, sizeof(fakeDcs));
    test::PatchJump(kOperatorDelete, reinterpret_cast<const void*>(&FakeDelete));
    test::PatchJump(kThrowAssertmentFailed, reinterpret_cast<const void*>(&FakeThrowAssertment));
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(image));
        stubs.Install<0, kHandleClose>();
        stubs.Install<0, kObjectDestroy>();
        stubs.Install<0, kListClearAndDestroy>();
        if (call != nullptr) {
            DebugLogRecorder logs;
            out.eax = call(image + 4, original, flags);
            out.logs = logs.Take();
        }
        out.calls = stubs.Take();
    }
    test::UnpatchJump(kThrowAssertmentFailed);
    test::UnpatchJump(kOperatorDelete);
    test::UnpatchBytes(g_importDeleteCriticalSection.address());
    // The fake vtable's address (a local of each run) is not compared.
    std::memset(image + 0x48, 0, 4);
    std::memset(image + 0x64, 0, 4);
    for (std::size_t at : {std::size_t{0x10}, std::size_t{0x34}, std::size_t{0x38}}) {
        std::uint32_t value = 0;
        std::memcpy(&value, image + at, 4);
        if (value != 0) {
            value = static_cast<std::uint32_t>(value - recorder.base);
        }
        std::memcpy(image + at, &value, 4);
    }
    out.log = recorder.log;
    g_recorder = nullptr;
    return out;
}

void CompareDestructor(test::Context& ctx, Caller call, std::uintptr_t nextBase, int cases) {
    for (int i = 0; i < cases; ++i) {
        std::vector<std::uint8_t> start(kImageBytes);
        ctx.rng().Fill(start.data(), start.size());
        const std::uint32_t pointerMask = ctx.rng().Below(8);
        if (ctx.rng().Chance(1, 2)) {
            std::memset(start.data() + 0x40, 0, 4);  // co_init_open
        }
        const std::uint32_t flags = ctx.rng().Below(4);
        Outcome expected, actual;
        if (nextBase != 0) {
            test::PatchJump(nextBase, reinterpret_cast<const void*>(&FakeBase));
        }
        expected = Run(start, call, true, flags, pointerMask);
        actual = Run(start, call, false, flags, pointerMask);
        if (nextBase != 0) {
            test::UnpatchJump(nextBase);
        }
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same &= S3RE_EXPECT_MEM_EQ(expected.image.data(), actual.image.data(), kImageBytes);
        same &= S3RE_EXPECT(expected.log == actual.log);
        same &= S3RE_EXPECT(expected.calls == actual.calls);
        same &= S3RE_EXPECT(expected.logs == actual.logs);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (pointers %u, flags %u)", i, pointerMask, flags);
            return;
        }
    }
}

std::uint32_t CallHandle(void* self, bool original, std::uint32_t) {
    (original ? Original_Win32_CWin32Handle_Destroy : &Win32_CWin32Handle_Destroy)(static_cast<s3re::game::framework::CWin32Handle*>(self), nullptr);
    return 0;
}
std::uint32_t CallWaitable(void* self, bool original, std::uint32_t) {
    (original ? Original_Win32_CWin32Waitable_Destroy : &Win32_CWin32Waitable_Destroy)(static_cast<s3re::game::framework::CWin32Handle*>(self), nullptr);
    return 0;
}
std::uint32_t CallThread(void* self, bool original, std::uint32_t) {
    (original ? Original_Win32_CThread_Destroy : &Win32_CThread_Destroy)(static_cast<s3re::game::framework::CWin32Handle*>(self), nullptr);
    return 0;  // (EAX not used by the callers)
}
std::uint32_t CallCriticalSection(void* self, bool original, std::uint32_t) {
    (original ? Original_Win32_CCriticalSection_Destroy : test::AnyFunction(&Win32_CCriticalSection_Destroy))(static_cast<s3re::game::framework::CCriticalSection*>(self), nullptr);
    return 0;
}
std::uint32_t CallGameThread(void* self, bool original, std::uint32_t) {
    (original ? Original_DirectX_CGameThread_Destroy : &DirectX_CGameThread_Destroy)(static_cast<s3re::game::framework::CWin32Handle*>(self), nullptr);
    return 0;
}

// Wrong: the bag pointer is left set.
std::uint32_t CallWrongWaitable(void* self, bool original, std::uint32_t flags) {
    if (original) {
        return CallWaitable(self, true, flags);
    }
    auto* const handle = static_cast<framework::CWin32Handle*>(self);
    framework::CWaitableBag* const bag = ObjectOf<framework::CWaitable>(handle)->bag;
    Win32_CWin32Waitable_Destroy(handle, nullptr);
    ObjectOf<framework::CWaitable>(handle)->bag = bag;
    return 0;
}

}  // namespace

S3RE_TEST(ThreadDestructors_MatchOriginal) {
    CompareDestructor(ctx, &CallHandle, 0, 300);
    CompareDestructor(ctx, &CallWaitable, kHandleDestroy, 300);
    CompareDestructor(ctx, &CallThread, kWaitableDestroy, 300);
    CompareDestructor(ctx, &CallCriticalSection, 0, 100);
    CompareDestructor(ctx, &CallGameThread, kThreadDestroy, 300);
}

S3RE_TEST(ThreadDestructors_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareDestructor(probe, &CallWrongWaitable, kHandleDestroy, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
