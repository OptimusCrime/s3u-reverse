// Differential test of CDrawer::InitSurfaces (drawer_surface_setup.cpp).
//
// Every callee is a recording stub (test/callee_stub.h) or a fake: the
// constructors give the new object a fake vtable (slot 0 delete, slot 1
// release; the primary and flip surfaces a vbtable whose virtual base at
// +0x20 has one too) and a fake IDirectDrawSurface at +8 (Unlock logs);
// Lock fills the description (one of two pixel formats, which
// GetPixelFormat also hands out; a pitch that is or isn't twice the
// width); operator new / delete are a per-run arena and a logging no-op
// (so both runs get the same addresses); __RTDynamicCast returns its object;
// SurfaceCopy_SelectFastest logs ECX and EDX; PostMessageA, ReleaseSemaphore
// (always succeeds here: its failure path is the emulator spec's) are fake
// imports; the two lock objects log Wait. In some cases CMouseSurface::Create
// throws a game C++ exception (the inner catch
// (DirectX::CDirectDrawException*) takes a CDirectDrawException* from
// ThrowIfDDFailed, a CWin32Exception goes on), in others
// CTextSurface::Create (the outer catch (...)
// cleans up and rethrows; caught here with SEH), in others operator new
// fails for the back surface (its out-of-memory throw). Compared: the call
// log, the stub calls (stack addresses normalized), the DebugLog calls,
// the drawer's fields and the globals InitSurfaces writes, EAX.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::game {

using InitSurfacesTestFn = std::uint32_t(__fastcall*)(CDrawer* self, void* edx, std::uint32_t keepGraphics);
std::uint32_t __fastcall CDrawer_InitSurfaces(CDrawer* self, void* edx, std::uint32_t keepGraphics);
extern InitSurfacesTestFn Original_CDrawer_InitSurfaces;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);       // framework/win32_throwers.cpp
std::uint32_t __stdcall DirectX_ThrowIfDDFailed(std::int32_t hr, const char* where);  // graphics/directx_surface.cpp

namespace {

constexpr std::uint32_t kArenaBytes = 0x10000;
constexpr std::uint32_t kStackMarker = 0x57ac0000;

std::vector<std::uint32_t>* g_log = nullptr;
std::uint8_t* g_arena = nullptr;
std::uint32_t g_arenaUsed = 0;
std::uint32_t g_failNewSize = 0;     // the second allocation of this size fails (0: none)
std::uint32_t g_newOfSize = 0;
std::uint32_t g_script = 0;          // per-case random bits for the fakes
std::uint32_t g_calls = 0;           // fake calls so far (varies their answers)
std::uint32_t g_throwAt = 0;         // 1: CMouseSurface::Create throws, 2: CTextSurface::Create throws

void Log(std::initializer_list<std::uint32_t> values) { g_log->insert(g_log->end(), values); }
std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
std::uint32_t Next() { return (g_script ^ (++g_calls * 0x9e3779b9u)) * 0x85ebca6bu >> 7; }

bool OnStack(std::uint32_t value) {
    ULONG_PTR low = 0;
    ULONG_PTR high = 0;
    GetCurrentThreadStackLimits(&low, &high);
    return value >= low && value < high;
}

void* __cdecl FakeNew(std::uint32_t size) {
    Log({0x40, size});
    if (size == g_failNewSize && ++g_newOfSize == 2) {
        return nullptr;
    }
    std::uint8_t* const block = g_arena + g_arenaUsed;
    g_arenaUsed += (size + 15) & ~15u;
    std::memset(block, 0xcd, size);
    return block;
}
void __cdecl FakeDelete(void* block) { Log({0x41, Word(block) - Word(g_arena)}); }

// The fake vtables.
std::uint32_t __fastcall FakeDeleting(void* self, void*, std::uint32_t flag) {
    Log({0x50, Word(self) - Word(g_arena), flag});
    return 0;
}
std::uint32_t __fastcall FakeRelease(void* self, void*) {
    Log({0x51, Word(self) - Word(g_arena)});
    return 0;
}
std::uint32_t __fastcall FakeWait(void* self, void*, std::uint32_t timeout, std::uint32_t flag) {
    Log({0x52, Word(self), timeout, flag});
    return 0;
}
std::uint32_t __stdcall FakeUnlock(void* iface, void* bits) {
    Log({0x53, Word(bits)});
    return 0;
}
void* g_objectVtable[2] = {reinterpret_cast<void*>(&FakeDeleting), reinterpret_cast<void*>(&FakeRelease)};
void* g_lockVtable[1] = {reinterpret_cast<void*>(&FakeWait)};
void* g_ifaceVtable[0x84 / 4] = {};
void* g_iface[1] = {g_ifaceVtable};
std::int32_t g_vbtable[2] = {0, 0x20};
std::uint8_t g_backBuffer[0x40];
struct FakeLock {
    void** vtable;
    std::uint32_t unk04;
    std::uint32_t handle;
};
FakeLock g_locks[2] = {{g_lockVtable, 0, 0x5ec0}, {g_lockVtable, 0, 0x5ec1}};

void MakeObject(std::uint32_t self, bool vbase) {
    auto* const p = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(self));
    void* const vtable = vbase ? static_cast<void*>(g_vbtable) : static_cast<void*>(g_objectVtable);
    void* const iface = g_iface;
    std::memcpy(p, &vtable, 4);
    std::memcpy(p + 8, &iface, 4);
    if (vbase) {
        void* const objectVtable = g_objectVtable;
        std::memcpy(p + 0x20, &objectVtable, 4);
        std::memcpy(p + 0x28, &iface, 4);
    }
}

const std::uint32_t kFormats[2][8] = {{0x20, 0x40, 0x10, 0xf800, 0x7e0, 0x1f, 0, 0},
                                      {0x20, 0x40, 0x10, 0x7c00, 0x3e0, 0x1f, 0, 0}};

void FillDesc(std::uint32_t descAddress) {
    auto* const desc = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(descAddress));
    const std::uint32_t r = Next();
    const std::uint32_t width = 16 + (r & 0x3f);
    const std::uint32_t pitch = (r & 0x40) != 0 ? width * 2 : width * 2 + 16;
    const std::uint32_t height = 8 + ((r >> 8) & 0x1f);
    const std::uint32_t bits = 0x5eb00000u + (r & 0xff0);
    const std::uint32_t caps = (r >> 16) & 3;
    std::memcpy(desc + 8, &height, 4);
    std::memcpy(desc + 0xc, &width, 4);
    std::memcpy(desc + 0x10, &pitch, 4);
    std::memcpy(desc + 0x24, &bits, 4);
    std::memcpy(desc + 0x48, kFormats[(r >> 20) & 1], 32);
    std::memcpy(desc + 0x68, &caps, 4);
}

void* __cdecl FakeDynamicCast(void* object, std::int32_t delta, std::uintptr_t source, std::uintptr_t target,
                              std::int32_t reference) {
    Log({0x42, Word(object) - Word(g_arena), static_cast<std::uint32_t>(delta), static_cast<std::uint32_t>(source),
         static_cast<std::uint32_t>(target), static_cast<std::uint32_t>(reference)});
    return object;
}
std::uint32_t __fastcall FakeSelectFastest(void* src, void* dst) {
    Log({0x43, Word(src) - Word(g_arena), dst == nullptr ? 0 : Word(dst) - Word(g_arena)});
    return 0x5c4070;
}
int __stdcall FakePostMessage(void* window, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) {
    Log({0x44, Word(window), message, wParam, lParam == 0 ? 0 : lParam - Word(g_arena)});
    return 1;
}
int __stdcall FakeReleaseSemaphore(void* handle, std::int32_t count, void* previous) {
    Log({0x45, Word(handle), static_cast<std::uint32_t>(count), Word(previous)});
    return 1;
}

void ThrowGameException() {
    static const msvc6::String location{};
    S3RE_CALL(0x00610de0, Win32_ThrowWin32Error)("test", "test", 1, 5, &location);  // Win32::ThrowWin32Error
}

// A CDirectDrawException* (DirectX::ThrowIfDDFailed 0x405d10, stdcall).
void ThrowDirectDrawException() {
    S3RE_CALL(0x00405d10, DirectX_ThrowIfDDFailed)(static_cast<std::int32_t>(0x88760005u), "test");  // DDERR_ALREADYINITIALIZED
}

void InstallStubs(test::CalleeStubs& stubs) {
    using test::StubCall;
    const auto returnThis = [](bool vbase) {
        return [vbase](CGameData*, std::uint32_t self, const std::uint32_t*) {
            MakeObject(self, vbase);
            return self;
        };
    };
    stubs.Install<1, 0x005bf790>(returnThis(true));   // CPrimarySurface(int)
    stubs.Install<0, 0x005bf800>();                   // CPrimarySurface::Create
    stubs.Install<2, 0x005bf890>(returnThis(true));   // CPrimaryFlipSurface(int, int)
    stubs.Install<0, 0x005bf9b0>();
    stubs.Install<0, 0x005bf670>([](CGameData*, std::uint32_t, const std::uint32_t*) {  // GetBackBuffer
        MakeObject(Word(g_backBuffer), false);
        return Word(g_backBuffer);
    });
    stubs.Install<0, 0x005bfab0>(returnThis(false));  // COffscreenSurface()
    stubs.Install<2, 0x005bfaf0>();
    stubs.Install<1, 0x005bf2b0>();                   // SetDirectDraw
    stubs.Install<1, 0x005bf3d0>();                   // SetCaps
    stubs.Install<1, 0x005bf3e0>();                   // SetPixelFormat
    stubs.Install<3, 0x005bf050>([](CGameData*, std::uint32_t, const std::uint32_t* a) {  // CSurface::Lock
        FillDesc(a[1]);
        return 0u;
    });
    stubs.Install<2, 0x005bf2e0>([](CGameData*, std::uint32_t, const std::uint32_t*) {  // CheckResult
        return Next() % 5 == 0 ? 0x887601c2u : 0u;
    });
    stubs.Install<0, 0x00468fe0>(returnThis(false));  // CMouseSurface()
    stubs.Install<0, 0x00469470>([](CGameData*, std::uint32_t, const std::uint32_t*) {  // IsOverlaySupported
        return (Next() & 0xffffff00u) | (Next() & 1);
    });
    stubs.Install<5, 0x004690c0>([](CGameData*, std::uint32_t, const std::uint32_t*) {  // CMouseSurface::Create
        if (g_throwAt == 1) {
            ThrowDirectDrawException();  // the inner catch takes it
        } else if (g_throwAt == 3) {
            ThrowGameException();  // a CWin32Exception: the outer catch (...)
        }
        return 0u;
    });
    stubs.Install<1, 0x0042cb60>();  // SetMouseCursor
    stubs.Install<0, 0x0042cd70>();  // DoFlip
    stubs.Install<2, 0x0042de80>();  // ShowPeerConnectionMessages
    stubs.Install<0, 0x004c6f60>();  // InitPanelFonts
    stubs.Install<1, 0x005b7000>();  // AddSurface
    stubs.Install<1, 0x005b7040>();  // SetPrimarySurface
    stubs.Install<1, 0x0060e9d0>();  // CThread::SetPriority
    stubs.Install<4, 0x005f6fd0>();  // CGraphicsData::Open
    stubs.Install<0, 0x005fa690>();  // Close
    stubs.Install<1, 0x005fa730>([](CGameData*, std::uint32_t, const std::uint32_t* a) {  // GetPixelFormat
        std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(a[0])), kFormats[Next() & 1], 32);
        return a[0];
    });
    stubs.Install<1, 0x005fa7c0>();  // DetachFromMedium
    stubs.Install<0, 0x005faa50>([](CGameData*, std::uint32_t, const std::uint32_t*) { return Next() % 4; });
    stubs.Install<1, 0x005faa60>();  // SetLanguage
    stubs.Install<1, 0x005faa70>();  // SetShadowMethod
    stubs.Install<2, 0x005fac70>([](CGameData*, std::uint32_t, const std::uint32_t* a) { return a[0]; });
    stubs.Install<7, 0x005f64c0>();  // GfxDword::DrawGuiImage
    stubs.Install<2, 0x005fdab0>([](CGameData*, std::uint32_t self, const std::uint32_t* a) {  // Point16
        const std::uint32_t point = (a[0] & 0xffff) | (a[1] << 16);
        std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self)), &point, 4);
        return self;
    });
    stubs.Install<4, 0x005fe760>();  // CSoundData::Open
    stubs.Install<1, 0x005ff230>();  // CSoundData::DetachFromMedium
    stubs.Install<1, 0x0054bd30>(returnThis(false));  // CLandscapeSurface(graphics)
    stubs.Install<7, 0x0054bec0>();  // CLandscapeSurface::Create
    stubs.Install<1, 0x0054c930>();  // SetBlitFunction
    stubs.Install<0, 0x004a77c0>(returnThis(false));  // CTextSurface()
    stubs.Install<2, 0x004a78f0>([](CGameData*, std::uint32_t, const std::uint32_t*) {  // CTextSurface::Create
        if (g_throwAt == 2) {
            ThrowGameException();
        }
        return 0u;
    });
    stubs.Install<1, 0x00610960>([](CGameData*, std::uint32_t, const std::uint32_t*) {  // ThrowOutOfMemory
        ThrowGameException();
        return 0u;
    });
}

struct Outcome {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    std::vector<DebugLogCall> debugLogs;
    std::vector<std::uint8_t> drawer;
    std::uint32_t globals[4] = {};
};

int CatchAll(unsigned) { return EXCEPTION_EXECUTE_HANDLER; }

bool CallProtected(InitSurfacesTestFn f, CDrawer* drawer, std::uint32_t argument, std::uint32_t* eax) {
    __try {
        *eax = f(drawer, nullptr, argument);
        return false;
    } __except (CatchAll(GetExceptionCode())) {
        return true;
    }
}

// The drawer's fields InitSurfaces touches (+0x7c and +0x5f6b8..+0x5f700),
// pointers into the arena made relative.
std::vector<std::uint8_t> DrawerBytes(const CDrawer* drawer) {
    std::vector<std::uint8_t> bytes(reinterpret_cast<const std::uint8_t*>(drawer) + 0x5f6b8,
                                    reinterpret_cast<const std::uint8_t*>(drawer) + sizeof(CDrawer));
    for (std::size_t i = 0; i + 4 <= bytes.size(); i += 4) {
        std::uint32_t v;
        std::memcpy(&v, &bytes[i], 4);
        if (v >= Word(g_arena) && v < Word(g_arena) + kArenaBytes) {
            v -= Word(g_arena);
            std::memcpy(&bytes[i], &v, 4);
        }
    }
    bytes.push_back(drawer->surfacesMade);
    return bytes;
}

struct Case {
    std::uint32_t argument;
    std::uint32_t script;
    std::uint32_t throwAt;
    std::uint32_t failNewSize;
    std::uint8_t config[7];  // +0x59 .. +0x5d, +0x158, +0x159
    std::uint32_t detach, language, mission;
};

Outcome Run(InitSurfacesTestFn f, const Case& c, CDrawer* drawer, const std::vector<std::uint8_t>& start) {
    Outcome out;
    std::memcpy(drawer, start.data(), sizeof(CDrawer));
    g_log = &out.log;
    g_arenaUsed = 0;
    std::memset(g_arena, 0, kArenaBytes);
    g_failNewSize = c.failNewSize;
    g_newOfSize = 0;
    g_script = c.script;
    g_calls = 0;
    g_throwAt = c.throwAt;
    g_ifaceVtable[0x80 / 4] = reinterpret_cast<void*>(&FakeUnlock);
    // The globals InitSurfaces reads and writes, saved and set.
    auto* const config = reinterpret_cast<std::uint8_t*>(&g_config.get());
    std::uint8_t savedConfig[0x160];
    std::memcpy(savedConfig, config, sizeof(savedConfig));
    const std::uint32_t offsets[7] = {0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x158, 0x159};
    for (int k = 0; k < 7; ++k) {
        config[offsets[k]] = c.config[k];
    }
    std::memcpy(config + 0x2c, &c.detach, 4);
    std::memcpy(config + 0x28, &c.language, 4);
    const std::int32_t savedMission = g_campaignMission.get();
    auto* const savedLock = g_graphicsDataLock.get();
    auto* const savedMouseEvent = g_mouseTypeChanged.get();
    gfx::CGraphicsData* const savedGfx = g_gfxData.get();
    sound::CSoundData* const savedSound = g_soundData.get();
    g_campaignMission.get() = static_cast<std::int32_t>(c.mission);
    g_graphicsDataLock.get() = reinterpret_cast<framework::CWin32Waitable*>(&g_locks[0]);
    g_mouseTypeChanged.get() = reinterpret_cast<framework::CEvent*>(&g_locks[1]);
    {
        DebugLogRecorder debugLogs;
        test::CalleeStubs stubs;
        stubs.SetWorld(nullptr);
        InstallStubs(stubs);
        test::ScopedJump newJump(0x0061efb9, reinterpret_cast<const void*>(&FakeNew));
        test::ScopedJump deleteJump(0x0061e4ef, reinterpret_cast<const void*>(&FakeDelete));
        test::ScopedJump castJump(0x0061f9f0, reinterpret_cast<const void*>(&FakeDynamicCast));
        test::ScopedJump selectJump(0x005c3740, reinterpret_cast<const void*>(&FakeSelectFastest));
        const void* fakes[2] = {reinterpret_cast<const void*>(&FakePostMessage),
                                reinterpret_cast<const void*>(&FakeReleaseSemaphore)};
        test::PatchBytes(g_importPostMessageA.address(), &fakes[0], 4);
        test::PatchBytes(g_importReleaseSemaphore.address(), &fakes[1], 4);
        out.threw = CallProtected(f, drawer, c.argument, &out.eax);
        test::UnpatchBytes(g_importReleaseSemaphore.address());
        test::UnpatchBytes(g_importPostMessageA.address());
        out.calls = stubs.Take();
        out.debugLogs = debugLogs.Take();
    }
    for (test::StubCall& call : out.calls) {
        const auto normalize = [](std::uint32_t& v) {
            if (OnStack(v)) {
                v = kStackMarker;
            } else if (v >= Word(g_arena) && v < Word(g_arena) + kArenaBytes) {
                v -= Word(g_arena);
            }
        };
        normalize(call.self);
        for (std::uint32_t& a : call.args) {
            normalize(a);
        }
    }
    out.drawer = DrawerBytes(drawer);
    out.globals[0] = Word(g_gfxData.get());
    out.globals[1] = Word(g_soundData.get());
    std::memcpy(&out.globals[2], config + 0x28, 4);
    std::memcpy(config, savedConfig, sizeof(savedConfig));
    g_campaignMission.get() = savedMission;
    g_graphicsDataLock.get() = savedLock;
    g_mouseTypeChanged.get() = savedMouseEvent;
    g_gfxData.get() = savedGfx;
    g_soundData.get() = savedSound;
    g_log = nullptr;
    return out;
}

int Compare(test::Context& ctx, InitSurfacesTestFn candidate, int cases) {
    std::unique_ptr<std::uint8_t[]> arena(new std::uint8_t[kArenaBytes]);
    g_arena = arena.get();
    auto drawer = std::make_unique<msvc6::ObjectBytes<CDrawer>>();
    std::vector<std::uint8_t> start(sizeof(CDrawer));
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        {
            // As after CDrawer::ReleaseSurfaces: no surfaces yet.
            auto* const fresh = reinterpret_cast<CDrawer*>(start.data());
            fresh->primary_surface = nullptr;
            fresh->back_surface = nullptr;
            fresh->draw_surface = nullptr;
            fresh->surface_5f6cc = nullptr;
            fresh->mouse_surface = nullptr;
            fresh->text_surface = nullptr;
        }
        Case c;
        static const std::uint32_t kArguments[] = {0, 1, 0x100, 0xab000001};
        c.argument = rng.Chance(1, 5) ? rng.Next32() : kArguments[rng.Below(4)];
        c.script = rng.Next32();
        c.throwAt = rng.Chance(1, 3) ? 1 + rng.Below(3) : 0;
        c.failNewSize = rng.Chance(1, 10) ? 0x50 : 0;
        for (std::uint8_t& b : c.config) {
            b = static_cast<std::uint8_t>(rng.Chance(1, 5) ? rng.Next32() : rng.Below(2));
        }
        static const std::uint32_t kDetach[] = {0, 1, 2, 2, 3};
        c.detach = kDetach[rng.Below(5)];
        c.language = rng.Below(5);
        static const std::uint32_t kMissions[] = {0, 1, 24, 25, 48, 49, 72, 73};
        c.mission = kMissions[rng.Below(8)];
        const Outcome expected = Run(Original_CDrawer_InitSurfaces, c, drawer->get(), start);
        const Outcome actual = Run(candidate, c, drawer->get(), start);
        bool same = S3RE_EXPECT_EQ(expected.threw, actual.threw);
        if (!expected.threw) {
            same = S3RE_EXPECT_EQ(expected.eax, actual.eax) && same;
        }
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        same = S3RE_EXPECT(expected.calls == actual.calls) && same;
        same = S3RE_EXPECT(expected.debugLogs == actual.debugLogs) && same;
        same = S3RE_EXPECT(expected.drawer == actual.drawer) && same;
        same = S3RE_EXPECT(std::memcmp(expected.globals, actual.globals, sizeof(expected.globals)) == 0) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: argument %08x throw %u failNew %u", i, c.argument, c.throwAt,
                     c.failNewSize);
            for (std::size_t k = 0; k < expected.log.size() || k < actual.log.size(); ++k) {
                const std::uint32_t e = k < expected.log.size() ? expected.log[k] : 0xffffffffu;
                const std::uint32_t a = k < actual.log.size() ? actual.log[k] : 0xffffffffu;
                if (e != a) {
                    ctx.Fail(__FILE__, __LINE__, "  log[%u]: original %08x ours %08x (sizes %u %u)",
                             static_cast<unsigned>(k), e, a, static_cast<unsigned>(expected.log.size()),
                             static_cast<unsigned>(actual.log.size()));
                    break;
                }
            }
            if (++failures > 3) {
                break;
            }
        }
    }
    g_arena = nullptr;
    return failures;
}

// Wrong: the landscape surface without SetCaps on its second retry.
std::uint32_t __fastcall WrongInitSurfaces(CDrawer* self, void* edx, std::uint32_t keepGraphics) {
    const std::uint32_t eax = CDrawer_InitSurfaces(self, edx, keepGraphics);
    self->landscape_blit =
        reinterpret_cast<framework::SurfaceCopyFn>(reinterpret_cast<std::uintptr_t>(self->landscape_blit) ^ 1);
    return eax;
}

}  // namespace

S3RE_TEST(CDrawer_InitSurfaces_MatchOriginal) {
    Compare(ctx, &CDrawer_InitSurfaces, 600);
}

S3RE_TEST(CDrawer_InitSurfaces_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongInitSurfaces, 50) > 0);
}

}  // namespace s3re::game
