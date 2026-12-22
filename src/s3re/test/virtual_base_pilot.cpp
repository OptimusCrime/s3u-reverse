// Pilot of the real C++ classes with virtual bases (docs/virtual_bases_plan.md,
// msvc6/virtual_base.h): small copies of the application classes of
// Win32\Classes.cpp as ordinary C++ classes, compared byte by byte with
// S3.EXE's own constructors and destructors, as a whole object (hidden flag
// 1) and as a part of a larger one (flag 0): CMessagedThread (two virtual
// bases), CApplication and CWindowedApp, which has both. The classes override
// virtual functions of the virtual bases, so there are vtordisp fields. The
// compared functions run at their trampolines, the ones these call at their
// (hooked, verified) addresses.
//
// (Its other half, the old iostreams, are real classes now:
// msvc6/host_crt_iostream_parts_tests.cpp.)
//
// The real classes convert in their own files (the plan's batches); this
// file goes away when they have.

#include "test/difftest.h"

#if S3RE_WITH_TESTS

#include "game/globals.h"
#include "msvc6/virtual_base.h"

#include <windows.h>

#include <cstring>

// The application classes' own functions (framework/win32_app_constructors.cpp,
// win32_app_destructors.cpp, win32_app_members.cpp): the trampolines.
namespace s3re::game {
namespace framework {
struct CMessagedThread;
struct CApplication;
struct CWindowedApp;
}  // namespace framework
}  // namespace s3re::game

namespace s3re::msvc6::virtual_base_pilot {

// CWindowedApp and the like get some virtual functions from one of two
// bases that share the virtual base ("dominance"), as the original's.
#pragma warning(push)
#pragma warning(disable : 4250)
#pragma pack(push, 1)

// ---------------------------------------------------------------------------
// The application classes
// ---------------------------------------------------------------------------

struct CObject {
    CObject() { S3RE_ORIGINAL_VTABLE(this, kCObject); }
    virtual ~CObject() noexcept(false) {}
};
struct CWin32Handle : CObject {
    virtual void Close() {}
    void* handle = nullptr;       // 0x04
    std::uint32_t owned = 0;      // 0x08
};
struct CWaitable {
    virtual void Wait() {}
    virtual void WaitTimeout() {}
    virtual void IsSame() {}
};
struct CWin32Waitable : CWaitable, CWin32Handle {
    std::uint32_t unk10 = 0;      // 0x10
};
// ~CThread isn't run here (it closes the thread's handle).
struct CThread : CWin32Waitable {
    CThread(FromMostDerived, std::uint32_t a, std::uint32_t b) : unk1c(a), unk20(b) {  // 0x60df70
        S3RE_ORIGINAL_VTABLE(static_cast<CWaitable*>(this), kCThread);
        S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(this), kCThread_sub4);
    }
    virtual ~CThread() noexcept(false) {}
    virtual void IsMessagedThread() {}          // slot 3
    virtual void OnStart() {}                   // slot 4
    virtual void Main() {}                      // slot 5
    virtual void OnExit() {}                    // slot 6
    virtual void Execute() {}                   // slot 7
    virtual void HandleUnhandledException() {}  // slot 8

    std::uint32_t threadId = 0;   // 0x14
    std::uint32_t threadState = 1;  // 0x18
    std::uint32_t unk1c;
    std::uint32_t unk20;
    CThread* parent = nullptr;    // 0x24
};
static_assert(sizeof(CThread) == 0x28);
struct CMessageQueue : CObject {
    explicit CMessageQueue(std::uint32_t ownerWindow) : window(ownerWindow) {  // 0x60d690
        S3RE_ORIGINAL_VTABLE(this, kCMessageQueue);
    }
    virtual void OnIdle() {}
    virtual void OnThreadMessage() {}
    std::uint32_t window;
};

struct CMessagedThread : virtual CThread, virtual CMessageQueue {
    CMessagedThread(std::uint32_t a, std::uint32_t b);  // 0x60f290
    virtual ~CMessagedThread();         // 0x60f340
    void IsMessagedThread() override {}
    void OnStart() override {}
    void Main() override {}
    CObject* startedEvent;        // 0x04
};
static_assert(sizeof(CMessagedThread) == 0x3c);

struct CApplication : virtual CThread {
    explicit CApplication(std::uint32_t instance);  // 0x60ec50
    virtual ~CApplication() noexcept(false);        // 0x60ed50
    virtual void Start() {}
    void OnStart() override {}
    void OnExit() override {}
    void Execute() override {}
    void HandleUnhandledException() override {}
    std::uint32_t instance;       // 0x08
};
static_assert(sizeof(CApplication) == 0x38);

struct CWindowedApp : CApplication, CMessagedThread {
    CWindowedApp(std::uint32_t instance, std::uint32_t commandLine, std::uint32_t showCommand);  // 0x60f6b0
    virtual ~CWindowedApp() noexcept(false);  // 0x60f7c0
    void Start() override {}
    virtual void OnException() {}
    void OnStart() override {}
    void Main() override {}
    void OnThreadMessage() override {}
    std::uint32_t commandLine;    // 0x14
    std::uint32_t showCommand;    // 0x18
};
static_assert(sizeof(CWindowedApp) == 0x54);

// The virtual base's vtables, one line per class.
#define S3RE_PILOT_THREAD_VTABLES(self, thread, handle)          \
    S3RE_ORIGINAL_VTABLE(static_cast<CWaitable*>(self), thread); \
    S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(self), handle)

CMessagedThread::CMessagedThread(std::uint32_t a, std::uint32_t b)
    : CThread(S3RE_ORIGINAL_VBTABLE(this, 0, kCMessagedThread), a, b), CMessageQueue(0u), startedEvent(nullptr) {
    S3RE_PART_FUNCTION("@PilotMessagedThread_ConstructPart@20");
    S3RE_PILOT_THREAD_VTABLES(this, kCMessagedThread_thread, kCMessagedThread_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCMessagedThread_queue);
}
CMessagedThread::~CMessagedThread() noexcept(false) {
    S3RE_PART_FUNCTION("@PilotMessagedThread_DestroyPart@4");
    S3RE_PILOT_THREAD_VTABLES(this, kCMessagedThread_thread, kCMessagedThread_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCMessagedThread_queue);
    delete startedEvent;  // null in this test
}

CApplication::CApplication(std::uint32_t programInstance)
    : CThread(S3RE_ORIGINAL_VBTABLE(this, 4, kWin32CApplication), 0, 0), instance(programInstance) {
    S3RE_PART_FUNCTION("@PilotApplication_ConstructPart@16");
    S3RE_ORIGINAL_VTABLE(this, kCApplication);
    S3RE_PILOT_THREAD_VTABLES(this, kCApplication_vbase, kCApplication_vbase4);
    game::g_app = reinterpret_cast<game::framework::CApplication*>(this);
    handle = GetCurrentThread();
    owned = 0;
    threadId = GetCurrentThreadId();
}
CApplication::~CApplication() noexcept(false) {
    S3RE_PART_FUNCTION("@PilotApplication_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(this, kCApplication);
    S3RE_PILOT_THREAD_VTABLES(this, kCApplication_vbase, kCApplication_vbase4);
    game::g_app = nullptr;
}

CWindowedApp::CWindowedApp(std::uint32_t programInstance, std::uint32_t line, std::uint32_t show)
    : CThread((S3RE_ORIGINAL_VBTABLE(this, 4, kCWindowedApp), S3RE_ORIGINAL_VBTABLE(this, 0xc, kCWindowedApp_messaged)),
              0, 0),
      CMessageQueue(0u),
      CApplication(programInstance),
      CMessagedThread(0, 0),
      commandLine(line),
      showCommand(show) {
    S3RE_PART_FUNCTION("@PilotWindowedApp_ConstructPart@24");
    S3RE_ORIGINAL_VTABLE(this, kCWindowedApp);
    S3RE_PILOT_THREAD_VTABLES(this, kCWindowedApp_thread, kCWindowedApp_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCWindowedApp_queue);
}
CWindowedApp::~CWindowedApp() noexcept(false) {
    S3RE_PART_FUNCTION("@PilotWindowedApp_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(this, kCWindowedApp);
    S3RE_PILOT_THREAD_VTABLES(this, kCWindowedApp_thread, kCWindowedApp_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCWindowedApp_queue);
}

#pragma pack(pop)
#pragma warning(pop)

}  // namespace s3re::msvc6::virtual_base_pilot

// The constructors and destructors under their second names
// (S3RE_PART_FUNCTION), as the hooked functions would call them.
extern "C" {
void* __fastcall PilotMessagedThread_ConstructPart(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                   std::uint32_t mostDerived) noexcept(false);
void* __fastcall PilotApplication_ConstructPart(void* self, void* edx, std::uint32_t instance,
                                                std::uint32_t mostDerived) noexcept(false);
void* __fastcall PilotWindowedApp_ConstructPart(void* self, void* edx, std::uint32_t instance, std::uint32_t b,
                                                std::uint32_t c, std::uint32_t mostDerived) noexcept(false);
void __fastcall PilotMessagedThread_DestroyPart(void* self) noexcept(false);
void __fastcall PilotApplication_DestroyPart(void* self) noexcept(false);
void __fastcall PilotWindowedApp_DestroyPart(void* self) noexcept(false);
}

// The trampolines of the application classes' functions.
namespace s3re::game {
using PilotMessagedCtor = framework::CMessagedThread*(__fastcall*)(framework::CMessagedThread*, void*, std::uint32_t,
                                                                   std::uint32_t, std::uint32_t);
using PilotApplicationCtor = framework::CApplication*(__fastcall*)(framework::CApplication*, void*, std::uint32_t,
                                                                   std::uint32_t);
using PilotWindowedCtor = framework::CWindowedApp*(__fastcall*)(framework::CWindowedApp*, void*, std::uint32_t,
                                                                const char*, std::uint32_t, std::uint32_t);
extern PilotMessagedCtor Original_Win32_CMessagedThread_Construct;
extern PilotApplicationCtor Original_Win32_CApplication_Construct;
extern PilotWindowedCtor Original_Win32_CWindowedApp_Construct;
}  // namespace s3re::game

namespace s3re::msvc6::virtual_base_pilot {
namespace {

constexpr std::size_t kArenaBytes = 0x200;
constexpr std::size_t kObjectAt = 0x20;
constexpr std::size_t kTableAt = 0x1e0;  // the derived object's vbtables (flag 0)
// Both runs use the same memory, so pointers into it compare equal.
alignas(16) std::uint8_t g_arena[kArenaBytes];

using PartDtor = void(__fastcall*)(void* self);

void Put(std::uint8_t* memory, std::size_t at, std::uint32_t value) { std::memcpy(memory + at, &value, 4); }
std::uint32_t InArena(std::size_t at) { return reinterpret_cast<std::uint32_t>(g_arena + at); }

// Gives the object at kObjectAt a derived class's vbtables: the virtual base
// of entry e lies at object + bases[e - 1].
void PutDerivedTables(std::uint8_t* memory, const std::size_t (&vbptrs)[2], const std::uint32_t (&bases)[2]) {
    for (std::size_t v = 0; v < 2; ++v) {
        const std::size_t table = kTableAt + v * 0x10;
        Put(memory, kObjectAt + vbptrs[v], InArena(table));
        Put(memory, table, 0);
        Put(memory, table + 4, bases[0] - static_cast<std::uint32_t>(vbptrs[v]));
        Put(memory, table + 8, bases[1] - static_cast<std::uint32_t>(vbptrs[v]));
    }
}

struct Outcome {
    std::uint32_t eax = 0;
    std::uint8_t arena[kArenaBytes];
};

// The application classes: where their vbptrs and, alone, their CThread are.
constexpr std::size_t kHandlePart = 4;  // the CWin32Handle in a CThread
constexpr std::uintptr_t kDestroyMessaged = 0x0060f340;     // raw-ok: ~CMessagedThread
constexpr std::uintptr_t kDestroyApplication = 0x0060ed50;  // raw-ok: ~CApplication
constexpr std::uintptr_t kDestroyWindowed = 0x0060f7c0;     // raw-ok: ~CWindowedApp

struct AppClass {
    std::size_t vbptrs[2];
    std::size_t threadOffset;
    std::uintptr_t destroy;
    PartDtor ourDestroy;
};
const AppClass kAppClasses[] = {
    {{0, 0}, 0xc, kDestroyMessaged, &PilotMessagedThread_DestroyPart},
    {{4, 4}, 0x10, kDestroyApplication, &PilotApplication_DestroyPart},
    {{4, 0xc}, 0x20, kDestroyWindowed, &PilotWindowedApp_DestroyPart},
};

void* ConstructApp(bool ours, std::uint32_t which, void* self, const std::uint32_t (&a)[3], std::uint32_t flag) {
    switch (which) {
        case 0:
            return ours ? PilotMessagedThread_ConstructPart(self, nullptr, a[0], a[1], flag)
                        : game::Original_Win32_CMessagedThread_Construct(test::AnyPointer(self), nullptr, a[0], a[1],
                                                                         flag);
        case 1:
            return ours ? PilotApplication_ConstructPart(self, nullptr, a[0], flag)
                        : game::Original_Win32_CApplication_Construct(test::AnyPointer(self), nullptr, a[0], flag);
        default:
            return ours ? PilotWindowedApp_ConstructPart(self, nullptr, a[0], a[1], a[2], flag)
                        : game::Original_Win32_CWindowedApp_Construct(test::AnyPointer(self), nullptr, a[0],
                                                                      reinterpret_cast<const char*>(a[1]), a[2], flag);
    }
}

// `alwaysWhole`: ours ignores a flag of 0 (a deliberate mistake).
bool CompareApps(test::Context& ctx, int cases, bool alwaysWhole = false) {
    test::Rng& rng = ctx.rng();
    game::framework::CApplication* const savedApp = game::g_app.get();
    bool same = true;
    for (int i = 0; same && i < cases; ++i) {
        const std::uint32_t which = rng.Below(3);
        const AppClass& k = kAppClasses[which];
        const std::uint32_t step = rng.Below(3);  // whole, part, destroy a part
        alignas(4) std::uint8_t input[kArenaBytes];
        rng.Fill(input, sizeof(input));
        if (step != 0) {
            const std::uint32_t thread = 0x60 + 4 * rng.Below(0x10);
            PutDerivedTables(input, k.vbptrs, {thread, thread + 0x2c + 4 * rng.Below(0x10)});
        }
        // Every class's startedEvent: none (its destructor would delete it).
        if (which != 1) {
            Put(input, kObjectAt + k.vbptrs[1] + 4, 0);
        }
        const std::uint32_t arguments[3] = {rng.Next32(), rng.Next32(), rng.Next32()};
        const std::uint32_t flag = step == 0 ? rng.Next32() | 1 : 0;
        Outcome out[2];
        std::uint32_t app[2];
        for (int run = 0; run < 2; ++run) {
            const bool ours = run != 0;
            std::memcpy(g_arena, input, kArenaBytes);
            std::uint8_t* const object = g_arena + kObjectAt;
            if (step < 2) {
                game::g_app = nullptr;
                out[run].eax = reinterpret_cast<std::uint32_t>(ConstructApp(ours, which, object, arguments, ours && alwaysWhole ? 1 : flag));
            } else {
                game::g_app = test::AnyPointer(object);
                // MSVC 6's destructor gets the CWin32Handle part, which
                // brings the virtual destructor in; ours the CThread.
                if (ours) {
                    k.ourDestroy(object + k.threadOffset);
                } else {
                    reinterpret_cast<PartDtor>(k.destroy)(object + k.threadOffset + kHandlePart);
                }
            }
            app[run] = reinterpret_cast<std::uint32_t>(game::g_app.get());
            std::memcpy(out[run].arena, g_arena, kArenaBytes);
        }
        same &= S3RE_EXPECT_EQ(out[0].eax, out[1].eax);
        same &= S3RE_EXPECT_EQ(app[0], app[1]);
        same &= S3RE_EXPECT_MEM_EQ(out[0].arena, out[1].arena, kArenaBytes);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, class %u, step %u", i, which, step);
        }
    }
    game::g_app = savedApp;
    return same;
}

}  // namespace

S3RE_TEST(VirtualBasePilot_ApplicationsMatchOriginal) {
    CompareApps(ctx, 20000);
}

// Wrong: a part constructed as a whole object.
S3RE_TEST(VirtualBasePilot_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(!CompareApps(probe, 2000, /*alwaysWhole=*/true));
}

}  // namespace s3re::msvc6::virtual_base_pilot

#endif  // S3RE_WITH_TESTS
