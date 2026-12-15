// GameConfig::DetectDirectX (Dirk\ConsoleInit.cpp; on g_config 0x7a7af0):
// which DirectX parts work on this computer.
//
// GameConfig::DetectDirectX (0x00411540): () void. Constructs on its stack
//   a DirectX::CDirectDraw (0x5bead0 with 0), a CDirectPlay (0x5c0700), a
//   CDirectSound (0x5c1cc0) and a CDirectInputDevice (0x5b9d80), then four
//   try blocks, each with a catch of its exception type that deletes the
//   exception (vtable slot 0 with 1) and goes on:
//   1. the mouse: CDirectInputDevice::Create(GUID_SysMouse 0x65b388),
//      Release 0x5b9f70, +0x38 = 1 (catch CDirectInputException*);
//   2. DirectDraw: Connect(0) 0x5bec00, Disconnect 0x5bec50, +0x30 = 1
//      (catch CDirectDrawException*);
//   3. DirectPlay: 0x5c0770, then the dword its getter 0x601270 returns
//      (Folded: the object's +4; probably the DirectPlay version), 0x5c07d0,
//      +0x34 = that dword (catch CDirectPlayException*);
//   4. DirectSound: Connect(0) 0x5c1d20, Disconnect 0x5c1da0, +0x31 = 1
//      (catch CDirectSoundException*).
//   Then the four objects destroyed: ~CDirectInputDevice 0x5b9e40,
//   ~CDirectSound 0x5c1d00, ~CDirectPlay 0x5c0740, ~CDirectDraw 0x5beb30.
//   The flags are not cleared here (the constructor does). The try blocks'
//   code after the first is in the rows 0x4115cc, 0x411605 and 0x411645
//   (not real function starts). Caller: CConsoleThread::vf04.
//
// The catches are SEH __except handlers (msvc6::MatchPointerCatch); an
// exception of another type passes on, and the objects' destructors run on
// the way (C++ unwinding of DirectXProbes), as in the original.

#include "game/globals.h"
#include "game/tables.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "game/framework/directx_sound.h"
#include "game/framework/framework_layout.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // ../msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall DirectX_CDirectInputDevice_Create(void* self, void* /*edx*/,
                                                           const void* guid);            // framework/directx_input.cpp
std::uint32_t __fastcall DirectX_CDirectInputDevice_Release(void* self, void* /*edx*/);  // framework/directx_input.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_Connect(framework::CDirectPlay* self, void* /*edx*/);         // framework/directx_play.cpp
std::uint32_t __fastcall Lobby_MemoryBlock_Size(framework::CMemoryBlock* self, void* /*edx*/);              // net/lobby_memory_block.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_Disconnect(framework::CDirectPlay* self, void* /*edx*/);      // framework/directx_play.cpp
void* __fastcall DirectX_CDirectPlay_Construct(void* self, void* /*edx*/);               // framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CDirectInputDevice_Construct(void* self,
                                                              void* /*edx*/);            // framework/directx_input.cpp
std::uint32_t __fastcall DirectX_CDirectInputDevice_Destroy(void* self, void* /*edx*/);  // framework/directx_input.cpp
std::uint32_t __fastcall DirectX_CDirectPlay_Destroy(void* self, void* /*edx*/);         // framework/directx_play.cpp

namespace {

constexpr std::uintptr_t kDrawConstruct = 0x005bead0;    // DirectX::CDirectDraw::CDirectDraw (verified)
constexpr std::uintptr_t kPlayConstruct = 0x005c0700;    // DirectX::CDirectPlay::CDirectPlay
constexpr std::uintptr_t kSoundConstruct = 0x005c1cc0;   // DirectX::CDirectSound::CDirectSound (verified)
constexpr std::uintptr_t kInputConstruct = 0x005b9d80;   // DirectX::CDirectInputDevice::CDirectInputDevice
constexpr std::uintptr_t kInputCreate = 0x005b9ec0;      // CDirectInputDevice::Create
constexpr std::uintptr_t kInputRelease = 0x005b9f70;     // CDirectInputDevice::Release
constexpr std::uintptr_t kDrawConnect = 0x005bec00;      // CDirectDraw::Connect (verified)
constexpr std::uintptr_t kDrawDisconnect = 0x005bec50;   // CDirectDraw::Disconnect (verified)
constexpr std::uintptr_t kPlayOpen = 0x005c0770;         // Render_sub_5c0770 (a CDirectPlay member)
constexpr std::uintptr_t kPlayVersion = 0x00601270;      // the folded +4 getter (Lobby::CMemoryBlock::Size)
constexpr std::uintptr_t kPlayClose = 0x005c07d0;        // Render_sub_5c07d0 (a CDirectPlay member)
constexpr std::uintptr_t kSoundConnect = 0x005c1d20;     // CDirectSound::Connect (verified)
constexpr std::uintptr_t kSoundDisconnect = 0x005c1da0;  // CDirectSound::Disconnect (verified)
constexpr std::uintptr_t kInputDestroy = 0x005b9e40;     // ~CDirectInputDevice
constexpr std::uintptr_t kSoundDestroy = 0x005c1d00;     // ~CDirectSound (verified)
constexpr std::uintptr_t kPlayDestroy = 0x005c0740;      // ~CDirectPlay
constexpr std::uintptr_t kDrawDestroy = 0x005beb30;      // ~CDirectDraw (verified)

// The objects' sizes (the original's frame slots).
constexpr std::size_t kInputBytes = 0x20;
constexpr std::size_t kPlayBytes = 0x10;
constexpr std::size_t kDrawBytes = 0x0c;
constexpr std::size_t kSoundBytes = 0x08;

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, const void* self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

struct Catch {
    std::uintptr_t descriptor;
    const char* name;
};
const Catch kInputCatch{type_descriptor::kCDirectInputExceptionPointer, ".PAVCDirectInputException@DirectX@@"};
const Catch kDrawCatch{type_descriptor::kCDirectDrawExceptionPointer, ".PAVCDirectDrawException@DirectX@@"};
const Catch kPlayCatch{type_descriptor::kCDirectPlayExceptionPointer, ".PAVCDirectPlayException@DirectX@@"};
const Catch kSoundCatch{type_descriptor::kCDirectSoundExceptionPointer, ".PAVCDirectSoundException@DirectX@@"};

int Filter(const EXCEPTION_RECORD* record, const Catch& clause, void** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(record, clause.descriptor, clause.name);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

void TryInput(GameConfig* self, void* input) {
    void* caught = nullptr;
    __try {
        CallThis(S3RE_CALL(kInputCreate, DirectX_CDirectInputDevice_Create), input,
                 static_cast<std::uint32_t>(g_guidSysMouse.address()));
        CallThis(S3RE_CALL(kInputRelease, DirectX_CDirectInputDevice_Release), input);
        self->has_direct_input = 1;
    } __except (Filter(GetExceptionInformation()->ExceptionRecord, kInputCatch, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
}

void TryDraw(GameConfig* self, void* draw) {
    void* caught = nullptr;
    __try {
        CallThis(S3RE_CALL(kDrawConnect, DirectX_CDirectDraw_Connect), draw, 0);
        CallThis(S3RE_CALL(kDrawDisconnect, DirectX_CDirectDraw_Disconnect), draw);
        self->has_direct_draw = 1;
    } __except (Filter(GetExceptionInformation()->ExceptionRecord, kDrawCatch, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
}

void TryPlay(GameConfig* self, void* play) {
    void* caught = nullptr;
    __try {
        CallThis(S3RE_CALL(kPlayOpen, DirectX_CDirectPlay_Connect), play);
        const std::uint32_t version = CallThis(S3RE_CALL(kPlayVersion, Lobby_MemoryBlock_Size), play);
        CallThis(S3RE_CALL(kPlayClose, DirectX_CDirectPlay_Disconnect), play);
        self->directplay = version;
    } __except (Filter(GetExceptionInformation()->ExceptionRecord, kPlayCatch, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
}

void TrySound(GameConfig* self, void* sound) {
    void* caught = nullptr;
    __try {
        CallThis(S3RE_CALL(kSoundConnect, DirectX_CDirectSound_Connect), sound, 0);
        CallThis(S3RE_CALL(kSoundDisconnect, DirectX_CDirectSound_Disconnect), sound);
        self->has_direct_sound = 1;
    } __except (Filter(GetExceptionInformation()->ExceptionRecord, kSoundCatch, &caught)) {
        msvc6::DeleteCaughtException(caught);
    }
}

}  // namespace

// The four DirectX objects on the stack. The destructor runs at the end, and
// also when an exception nobody here catches passes (as the original's
// unwind map does: in the reverse order of construction).
class DirectXProbes {
public:
    DirectXProbes() {
        CallThis(S3RE_CALL(kDrawConstruct, DirectX_CDirectDraw_Construct), draw, 0);
        CallThis(S3RE_CALL(kPlayConstruct, DirectX_CDirectPlay_Construct), play);
        CallThis(S3RE_CALL(kSoundConstruct, DirectX_CDirectSound_Construct), sound);
        CallThis(S3RE_CALL(kInputConstruct, DirectX_CDirectInputDevice_Construct), input);
    }
    ~DirectXProbes() {
        CallThis(S3RE_CALL(kInputDestroy, DirectX_CDirectInputDevice_Destroy), input);
        CallThis(S3RE_CALL(kSoundDestroy, DirectX_CDirectSound_Destroy), sound);
        CallThis(S3RE_CALL(kPlayDestroy, DirectX_CDirectPlay_Destroy), play);
        CallThis(S3RE_CALL(kDrawDestroy, DirectX_CDirectDraw_Destroy), draw);
    }
    DirectXProbes(const DirectXProbes&) = delete;
    DirectXProbes& operator=(const DirectXProbes&) = delete;

    alignas(4) std::uint8_t draw[kDrawBytes];
    alignas(4) std::uint8_t play[kPlayBytes];
    alignas(4) std::uint8_t sound[kSoundBytes];
    alignas(4) std::uint8_t input[kInputBytes];
};

// Purpose: At startup, finds out whether the DirectInput mouse, DirectDraw,
// DirectPlay (its version) and DirectSound work, by creating and releasing
// each once.
void __fastcall GameConfig_DetectDirectX(GameConfig* self, void*) {
    DirectXProbes probes;
    TryInput(self, probes.input);
    TryDraw(self, probes.draw);
    TryPlay(self, probes.play);
    TrySound(self, probes.sound);
}

using DetectFn = void(__fastcall*)(GameConfig* self, void* edx);
S3RE_HOOK(0x00411540, GameConfig_DetectDirectX, DetectFn, Original_GameConfig_DetectDirectX,
          GameConfig_DetectDirectX);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// On a random configuration buffer with every callee a recording stub (the
// objects' addresses are each function's own stack, so ECX is recorded by
// which object it is). Per case each of the four try blocks may throw: a
// stub inside it throws a real exception of the block's type (caught by
// both) or, rarely, of another block's type (it passes through both;
// caught by the test). Compared: the buffer, whether it threw, and the
// calls (callee, object, arguments).

namespace {

struct DetectRun {
    std::vector<std::uint8_t> config;
    std::vector<std::uint32_t> calls;  // (callee, object index) pairs
    bool threw = false;
};

std::vector<std::uint32_t>* g_detectCalls = nullptr;
std::uint32_t g_throwAt = 0;     // the callee that throws (0: none)
std::uintptr_t g_throwInfo = 0;  // the exception type it throws
std::uintptr_t g_objects[4] = {};

// The dummy exception object's scalar deleting destructor (deletes nothing).
void* __fastcall DummyDelete(void* self, void*, std::uint32_t) {
    return self;
}

void ThrowGameException(std::uintptr_t info) {
    // A pointer to a dummy object with a vtable whose slot 0 deletes nothing.
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    void* thrown = nullptr;
    if (info != 0) {
        object[0] = reinterpret_cast<std::uintptr_t>(vtable);
        thrown = object;
    }
    S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&thrown,
                                                                            reinterpret_cast<const void*>(info));
}

std::uint32_t ObjectIndex(std::uintptr_t self) {
    for (std::uint32_t k = 0; k < 4; ++k) {
        if (self == g_objects[k]) {  // every call gets the object's start
            return k;
        }
    }
    return 0xff;
}

bool RunGuardedDetect(DetectFn fn, GameConfig* config) {
    __try {
        fn(config, nullptr);
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

template <std::uintptr_t Address, int N>
void InstallRecorder(test::CalleeStubs& stubs) {
    stubs.Install<N, Address>([](CGameData* world, std::uint32_t self, const std::uint32_t* args) -> std::uint32_t {
        const std::uintptr_t object = reinterpret_cast<std::uintptr_t>(world) + self;
        if (Address == kDrawConstruct || Address == kPlayConstruct || Address == kSoundConstruct ||
            Address == kInputConstruct) {
            const std::uint32_t slot = Address == kDrawConstruct ? 0 : Address == kPlayConstruct ? 1
                                       : Address == kSoundConstruct ? 2 : 3;
            g_objects[slot] = object;
        }
        g_detectCalls->insert(g_detectCalls->end(),
                              {static_cast<std::uint32_t>(Address), ObjectIndex(object), N > 0 ? args[0] : 0});
        if (g_throwAt == Address) {
            ThrowGameException(g_throwInfo);
        }
        return Address == kPlayVersion ? 0x0600u + static_cast<std::uint32_t>(g_detectCalls->size()) : 0u;
    });
}

DetectRun RunDetect(DetectFn fn, const std::vector<std::uint8_t>& start) {
    DetectRun run;
    run.config = start;
    g_detectCalls = &run.calls;
    std::memset(g_objects, 0, sizeof(g_objects));
    {
        test::CalleeStubs stubs;  // world 0: ECX recorded as it is
        InstallRecorder<kDrawConstruct, 1>(stubs);
        InstallRecorder<kPlayConstruct, 0>(stubs);
        InstallRecorder<kSoundConstruct, 0>(stubs);
        InstallRecorder<kInputConstruct, 0>(stubs);
        InstallRecorder<kInputCreate, 1>(stubs);
        InstallRecorder<kInputRelease, 0>(stubs);
        InstallRecorder<kDrawConnect, 1>(stubs);
        InstallRecorder<kDrawDisconnect, 0>(stubs);
        InstallRecorder<kPlayOpen, 0>(stubs);
        InstallRecorder<kPlayVersion, 0>(stubs);
        InstallRecorder<kPlayClose, 0>(stubs);
        InstallRecorder<kSoundConnect, 1>(stubs);
        InstallRecorder<kSoundDisconnect, 0>(stubs);
        InstallRecorder<kInputDestroy, 0>(stubs);
        InstallRecorder<kSoundDestroy, 0>(stubs);
        InstallRecorder<kPlayDestroy, 0>(stubs);
        InstallRecorder<kDrawDestroy, 0>(stubs);
        run.threw = RunGuardedDetect(fn, reinterpret_cast<GameConfig*>(run.config.data()));
    }
    g_detectCalls = nullptr;
    return run;
}

int CompareDetect(test::Context& ctx, DetectFn candidate, int cases) {
    constexpr std::uintptr_t kThrowers[] = {kInputCreate, kInputRelease, kDrawConnect, kDrawDisconnect,
                                            kPlayOpen,    kPlayVersion,  kPlayClose,   kSoundConnect,
                                            kSoundDisconnect};
    const std::uintptr_t kInfos[] = {throw_info::kDirectInputException, throw_info::kDirectInputException,
                                         throw_info::kDirectDrawException,  throw_info::kDirectDrawException,
                                         throw_info::kDirectPlayException,  throw_info::kDirectPlayException,
                                         throw_info::kDirectPlayException,  throw_info::kDirectSoundException,
                                         throw_info::kDirectSoundException};
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        std::vector<std::uint8_t> start(sizeof(GameConfig));
        ctx.rng().Fill(start.data(), start.size());
        g_throwAt = 0;
        g_throwInfo = 0;
        if (ctx.rng().Chance(3, 4)) {
            const std::uint32_t k = ctx.rng().Below(9);
            g_throwAt = kThrowers[k];
            // Mostly the block's own type, sometimes another block's (not caught there).
            g_throwInfo = ctx.rng().Chance(7, 8) ? kInfos[k] : kInfos[(k + 3) % 9];
        }
        const DetectRun expected = RunDetect(Original_GameConfig_DetectDirectX, start);
        const DetectRun actual = RunDetect(candidate, start);
        bool same = S3RE_EXPECT(expected.config == actual.config);
        same = S3RE_EXPECT_EQ(expected.threw, actual.threw) && same;
        same = S3RE_EXPECT(expected.calls == actual.calls) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: thrower 0x%x", i, static_cast<unsigned>(g_throwAt));
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: DirectSound found even when its Connect throws.
void __fastcall WrongDetect(GameConfig* self, void* edx) {
    GameConfig_DetectDirectX(self, edx);
    self->has_direct_sound = 1;
}

}  // namespace

S3RE_TEST(GameConfigDetectDirectX_MatchesOriginal) {
    CompareDetect(ctx, &GameConfig_DetectDirectX, 1000);
}

S3RE_TEST(GameConfigDetectDirectX_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareDetect(probe, &WrongDetect, 200) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
