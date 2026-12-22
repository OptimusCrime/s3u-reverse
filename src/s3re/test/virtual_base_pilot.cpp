// Pilot of the real C++ classes with virtual bases (docs/virtual_bases_plan.md,
// msvc6/virtual_base.h): small copies of two of the game's hierarchies as
// ordinary C++ classes, compared byte by byte with S3.EXE's own constructors
// and destructors, as a whole object (hidden flag 1) and as a part of a
// larger one (flag 0).
//
// - The old iostreams (statically linked, not hooked: S3.EXE's own bytes
//   run): ios, ostream, istream, ostream_withassign and iostream, whose two
//   parts share one ios.
// - The application classes of Win32\Classes.cpp: CMessagedThread (two
//   virtual bases), CApplication and CWindowedApp, which has both. Their
//   classes override virtual functions of the virtual bases, so there are
//   vtordisp fields. The compared functions run at their trampolines, the
//   ones these call at their (hooked, verified) addresses.
//
// The real classes convert in their own files (the plan's batches); this
// file goes away when they have.

#include "test/difftest.h"

#if S3RE_WITH_TESTS

#include "game/globals.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/virtual_base.h"
#include "test/callee_stub.h"

#include <cstring>
#include <vector>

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

namespace addr = old_ios::addr;

// CWindowedApp and the like get some virtual functions from one of two
// bases that share the virtual base ("dominance"), as the original's.
#pragma warning(push)
#pragma warning(disable : 4250)
#pragma pack(push, 1)

// ---------------------------------------------------------------------------
// The old iostreams
// ---------------------------------------------------------------------------

struct Buffer {
    virtual void* DeletingDestructor(std::uint32_t flags) = 0;  // streambuf's slot 0
};

struct ios {
    explicit ios(FromMostDerived);      // 0x61cb24
    virtual ~ios() noexcept(false);     // 0x61cb9e
    void Init(Buffer* newBuffer);       // 0x61cbe8

    Buffer* buffer;               // 0x04
    std::int32_t state;           // 0x08
    std::int32_t special[4];      // 0x0c the first two are set
    std::int32_t deleteBuffer;    // 0x1c
    void* tie;                    // 0x20
    std::uint32_t flags;          // 0x24
    std::int32_t precision;       // 0x28
    char fill;                    // 0x2c
    std::uint8_t pad2d[3];
    std::int32_t width;           // 0x30
    std::int32_t lockFlag;        // 0x34
    std::uint8_t lock[old_ios::kCriticalSectionSize];  // 0x38
};
static_assert(sizeof(ios) == sizeof(old_ios::Ios));

struct ostream : virtual ios {
    explicit ostream(Buffer* buffer);       // 0x61c78e
    virtual ~ostream() noexcept(false);     // 0x61c7f3
    std::int32_t floatUsed;                 // 0x04
};
static_assert(sizeof(ostream) == old_ios::kOstreamSize);

struct ostream_withassign : ostream {
    explicit ostream_withassign(Buffer* buffer);    // 0x61c82d
    virtual ~ostream_withassign() noexcept(false);  // 0x61c88b
};
static_assert(sizeof(ostream_withassign) == old_ios::kOstreamSize);

struct istream : virtual ios {
    explicit istream(Buffer* buffer);       // 0x61e310
    virtual ~istream() noexcept(false);     // 0x61e386
    std::int32_t getLine;                   // 0x04
    std::int32_t gcount;                    // 0x08
};
static_assert(sizeof(istream) == old_ios::kIstreamSize);

struct iostream : istream, ostream {
    explicit iostream(Buffer* buffer);      // 0x61e1b2
    virtual ~iostream() noexcept(false);    // 0x61e227
};
static_assert(sizeof(iostream) == old_ios::kIostreamSize);

ios::ios(FromMostDerived) {
    S3RE_ORIGINAL_VTABLE(this, kOldIos);
    lockFlag = -1;
    buffer = nullptr;
    special[0] = 0;
    special[1] = 0;
    tie = nullptr;
    flags = 0;
    width = 0;
    deleteBuffer = 0;
    state = old_ios::kBadBit;
    precision = 6;
    fill = ' ';
    old_ios::CallCdecl<void>(addr::kMtLockInit, static_cast<void*>(lock));
    if (game::g_iosStaticLockUsers.get()++ == 0) {
        old_ios::CallCdecl<void>(addr::kMtLockInit, static_cast<void*>(&game::g_iosStaticLock.get()));
    }
}

ios::~ios() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kOldIos);
    lockFlag = -1;
    if (--game::g_iosStaticLockUsers.get() == 0) {
        old_ios::CallCdecl<void>(addr::kMtLockTerm, static_cast<void*>(&game::g_iosStaticLock.get()));
    }
    old_ios::CallCdecl<void>(addr::kMtLockTerm, static_cast<void*>(lock));
    if (deleteBuffer != 0 && buffer != nullptr) {
        buffer->DeletingDestructor(1);
    }
    buffer = nullptr;
    state = old_ios::kBadBit;
}

void ios::Init(Buffer* newBuffer) {
    if (deleteBuffer != 0 && buffer != nullptr) {
        buffer->DeletingDestructor(1);
    }
    buffer = newBuffer;
    if (newBuffer != nullptr) {
        state &= ~old_ios::kBadBit;
    } else {
        state |= old_ios::kBadBit;
    }
}

ostream::ostream(Buffer* newBuffer) : ios(S3RE_ORIGINAL_VBTABLE(this, 0, kOldOstream)) {
    S3RE_PART_FUNCTION("@PilotOstream_ConstructPart@16");
    S3RE_ORIGINAL_VTABLE(static_cast<ios*>(this), kOldOstream);
    Init(newBuffer);
    floatUsed = 0;
}
ostream::~ostream() noexcept(false) {
    S3RE_PART_FUNCTION("@PilotOstream_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(static_cast<ios*>(this), kOldOstream);
}

ostream_withassign::ostream_withassign(Buffer* newBuffer)
    : ios(S3RE_ORIGINAL_VBTABLE(this, 0, kOldOstreamWithassign)), ostream(newBuffer) {
    S3RE_PART_FUNCTION("@PilotOstreamWithassign_ConstructPart@16");
    S3RE_ORIGINAL_VTABLE(static_cast<ios*>(this), kOldOstreamWithassign);
}
ostream_withassign::~ostream_withassign() noexcept(false) {
    S3RE_PART_FUNCTION("@PilotOstreamWithassign_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(static_cast<ios*>(this), kOldOstreamWithassign);
}

istream::istream(Buffer* newBuffer) : ios(S3RE_ORIGINAL_VBTABLE(this, 0, kOldIstream)) {
    S3RE_PART_FUNCTION("@PilotIstream_ConstructPart@16");
    S3RE_ORIGINAL_VTABLE(static_cast<ios*>(this), kOldIstream);
    Init(newBuffer);
    flags |= old_ios::kSkipws;
    gcount = 0;
    getLine = 0;
}
istream::~istream() noexcept(false) {
    S3RE_PART_FUNCTION("@PilotIstream_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(static_cast<ios*>(this), kOldIstream);
}

iostream::iostream(Buffer* newBuffer)
    : ios((S3RE_ORIGINAL_VBTABLE(this, 0, kOldIostream),
           S3RE_ORIGINAL_VBTABLE(this, old_ios::kIostreamOstreamPart, kOldIostream_ostream))),
      istream(newBuffer),
      ostream(newBuffer) {
    S3RE_PART_FUNCTION("@PilotIostream_ConstructPart@16");
    S3RE_ORIGINAL_VTABLE(static_cast<ios*>(this), kOldIostream);
}
iostream::~iostream() noexcept(false) {
    S3RE_PART_FUNCTION("@PilotIostream_DestroyPart@4");
    S3RE_ORIGINAL_VTABLE(static_cast<ios*>(this), kOldIostream);
}

// The mistake the plan warns of: the vbtable stored in the body.
struct WrongOstream : virtual ios {
    explicit WrongOstream(Buffer* buffer);
    std::int32_t floatUsed;
};
WrongOstream::WrongOstream(Buffer* newBuffer) : ios(FromMostDerived{}) {
    S3RE_PART_FUNCTION("@PilotWrongOstream_ConstructPart@16");
    S3RE_ORIGINAL_VTABLE(static_cast<ios*>(this), kOldOstream);
    Init(newBuffer);
    floatUsed = 0;
    S3RE_ORIGINAL_VBTABLE(this, 0, kOldOstream);  // last, so that nothing follows it to a random ios
}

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
    virtual ~CMessagedThread() noexcept(false);         // 0x60f340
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
void* __fastcall PilotOstream_ConstructPart(void* self, void* edx, void* buffer, std::uint32_t mostDerived);
void* __fastcall PilotOstreamWithassign_ConstructPart(void* self, void* edx, void* buffer, std::uint32_t mostDerived);
void* __fastcall PilotIstream_ConstructPart(void* self, void* edx, void* buffer, std::uint32_t mostDerived);
void* __fastcall PilotIostream_ConstructPart(void* self, void* edx, void* buffer, std::uint32_t mostDerived);
void* __fastcall PilotWrongOstream_ConstructPart(void* self, void* edx, void* buffer, std::uint32_t mostDerived);
void __fastcall PilotOstream_DestroyPart(void* self);
void __fastcall PilotOstreamWithassign_DestroyPart(void* self);
void __fastcall PilotIstream_DestroyPart(void* self);
void __fastcall PilotIostream_DestroyPart(void* self);
void* __fastcall PilotMessagedThread_ConstructPart(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                   std::uint32_t mostDerived);
void* __fastcall PilotApplication_ConstructPart(void* self, void* edx, std::uint32_t instance,
                                                std::uint32_t mostDerived);
void* __fastcall PilotWindowedApp_ConstructPart(void* self, void* edx, std::uint32_t instance, std::uint32_t b,
                                                std::uint32_t c, std::uint32_t mostDerived);
void __fastcall PilotMessagedThread_DestroyPart(void* self);
void __fastcall PilotApplication_DestroyPart(void* self);
void __fastcall PilotWindowedApp_DestroyPart(void* self);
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

struct Log {
    std::vector<std::uint32_t> calls;
};
Log* g_log = nullptr;

template <std::uint32_t Which>
void __cdecl LockStub(void* lock) {
    g_log->calls.push_back(Which);
    g_log->calls.push_back(reinterpret_cast<std::uint32_t>(lock));
}

struct FakeBuffer final : Buffer {
    void* DeletingDestructor(std::uint32_t flags) override {
        g_log->calls.push_back(3);
        g_log->calls.push_back(flags);
        return this;
    }
};
FakeBuffer g_buffers[2];

using StreamCtor = void*(__fastcall*)(void* self, void* edx, void* buffer, std::uint32_t mostDerived);
using PartDtor = void(__fastcall*)(void* self);

// The whole object, its virtual base too (C++'s explicit destructor call).
template <typename Stream>
void __fastcall DestroyWhole(void* stream) {
    static_cast<Stream*>(stream)->Stream::~Stream();
}

struct StreamClass {
    std::size_t iosOffset;
    std::size_t vbptrs[2];  // the class's vbptrs (the second may repeat the first)
    std::uintptr_t construct, destroy, deleting;  // S3.EXE's functions
    StreamCtor ourConstruct;
    PartDtor ourDestroy;
    PartDtor ourDestroyWhole;
};

std::vector<StreamClass> StreamClasses() {
    return {
        {old_ios::kOstreamIos, {0, 0}, addr::kOstreamCtor, addr::kOstreamDtor, addr::kOstreamDeletingDtor,
         &PilotOstream_ConstructPart, &PilotOstream_DestroyPart, &DestroyWhole<ostream>},
        {old_ios::kOstreamIos, {0, 0}, addr::kOstreamWithassignCtor, addr::kOstreamWithassignDtor,
         addr::kOstreamWithassignDeletingDtor, &PilotOstreamWithassign_ConstructPart,
         &PilotOstreamWithassign_DestroyPart, &DestroyWhole<ostream_withassign>},
        {old_ios::kIstreamIos, {0, 0}, addr::kIstreamCtor, addr::kIstreamDtor, addr::kIstreamDeletingDtor,
         &PilotIstream_ConstructPart, &PilotIstream_DestroyPart, &DestroyWhole<istream>},
        {old_ios::kIostreamIos, {0, old_ios::kIostreamOstreamPart}, addr::kIostreamCtor, addr::kIostreamDtor,
         addr::kIostreamDeletingDtor, &PilotIostream_ConstructPart, &PilotIostream_DestroyPart,
         &DestroyWhole<iostream>},
    };
}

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
    std::vector<std::uint32_t> calls;
    std::uint8_t arena[kArenaBytes];
    std::int32_t users = 0;
};

enum StreamStep : std::uint32_t { kConstructWhole, kConstructPart, kDestroyPart, kConstructAndDestroy, kStreamSteps };

bool CompareStreams(test::Context& ctx, const std::vector<StreamClass>& classes, int cases) {
    test::Rng& rng = ctx.rng();
    const std::int32_t savedUsers = game::g_iosStaticLockUsers.get();
    const test::ScopedJump init(addr::kMtLockInit, reinterpret_cast<const void*>(&LockStub<1>));
    const test::ScopedJump term(addr::kMtLockTerm, reinterpret_cast<const void*>(&LockStub<2>));
    bool same = true;
    for (int i = 0; same && i < cases; ++i) {
        const std::uint32_t which = rng.Below(static_cast<std::uint32_t>(classes.size()));
        const StreamClass& k = classes[which];
        const std::uint32_t step = rng.Below(kStreamSteps);
        alignas(4) std::uint8_t input[kArenaBytes];
        rng.Fill(input, sizeof(input));
        std::size_t iosAt = kObjectAt + k.iosOffset;
        if (step == kConstructPart || step == kDestroyPart) {
            iosAt += 4 * rng.Below(0x20);  // the derived class's own fields before the ios
            const auto distance = static_cast<std::uint32_t>(iosAt - kObjectAt);
            PutDerivedTables(input, k.vbptrs, {distance, distance});
        }
        Put(input, iosAt + offsetof(old_ios::Ios, bp),
            rng.Chance(1, 4) ? 0 : reinterpret_cast<std::uint32_t>(&g_buffers[0]));
        if (rng.Chance(1, 2)) {
            Put(input, iosAt + offsetof(old_ios::Ios, deleteBuffer), 0);
        }
        void* const buffer = rng.Chance(1, 4) ? nullptr : &g_buffers[1];
        const std::int32_t users = rng.Range(0, 2);
        const std::uint32_t mostDerived = step == kConstructPart ? 0 : rng.Next32() | 1;
        Outcome out[2];
        for (int run = 0; run < 2; ++run) {
            const bool ours = run != 0;
            Log log;
            g_log = &log;
            std::memcpy(g_arena, input, kArenaBytes);
            game::g_iosStaticLockUsers.get() = users;
            std::uint8_t* const object = g_arena + kObjectAt;
            if (step != kDestroyPart) {
                const auto construct = ours ? k.ourConstruct : reinterpret_cast<StreamCtor>(k.construct);
                out[run].eax = reinterpret_cast<std::uint32_t>(construct(object, nullptr, buffer, mostDerived));
            }
            if (step == kDestroyPart) {
                // `this` is where the class alone has its ios, wherever the
                // derived object has it.
                const auto destroy = ours ? k.ourDestroy : reinterpret_cast<PartDtor>(k.destroy);
                destroy(object + k.iosOffset);
            } else if (step == kConstructAndDestroy) {
                if (ours) {
                    k.ourDestroyWhole(object);
                } else {
                    old_ios::CallThis<void*>(k.deleting, object + k.iosOffset, 0u);
                }
            }
            g_log = nullptr;
            out[run].calls = log.calls;
            out[run].users = game::g_iosStaticLockUsers.get();
            std::memcpy(out[run].arena, g_arena, kArenaBytes);
        }
        same &= S3RE_EXPECT_EQ(out[0].eax, out[1].eax);
        same &= S3RE_EXPECT(out[0].calls == out[1].calls);
        same &= S3RE_EXPECT_EQ(out[0].users, out[1].users);
        same &= S3RE_EXPECT_MEM_EQ(out[0].arena, out[1].arena, kArenaBytes);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, class %u, step %u", i, which, step);
        }
    }
    game::g_iosStaticLockUsers.get() = savedUsers;
    return same;
}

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

bool CompareApps(test::Context& ctx, int cases) {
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
                out[run].eax = reinterpret_cast<std::uint32_t>(ConstructApp(ours, which, object, arguments, flag));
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

S3RE_TEST(VirtualBasePilot_StreamsMatchOriginal) {
    CompareStreams(ctx, StreamClasses(), 20000);
}

S3RE_TEST(VirtualBasePilot_ApplicationsMatchOriginal) {
    CompareApps(ctx, 20000);
}

S3RE_TEST(VirtualBasePilot_ComparisonDetectsWrongImplementation) {
    std::vector<StreamClass> wrong = StreamClasses();
    wrong[0].ourConstruct = &PilotWrongOstream_ConstructPart;
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(!CompareStreams(probe, wrong, 2000));
}

}  // namespace s3re::msvc6::virtual_base_pilot

#endif  // S3RE_WITH_TESTS
