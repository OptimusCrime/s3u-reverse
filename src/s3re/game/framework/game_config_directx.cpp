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
//      (folded: the object's +0xc, the DirectPlay version), 0x5c07d0,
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

#include "game/framework/directx_input_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "game/framework/directx_sound.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall DirectX_CDirectInputDevice_Create(s3re::game::framework::CDirectInputDevice* self, void* /*edx*/,
                                                           const framework::Guid* guid);            // framework/directx_input.cpp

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
constexpr std::uintptr_t kPlayClose = 0x005c07d0;        // Render_sub_5c07d0 (a CDirectPlay member)
constexpr std::uintptr_t kSoundConnect = 0x005c1d20;     // CDirectSound::Connect (verified)
constexpr std::uintptr_t kSoundDisconnect = 0x005c1da0;  // CDirectSound::Disconnect (verified)
constexpr std::uintptr_t kInputDestroy = 0x005b9e40;     // ~CDirectInputDevice
constexpr std::uintptr_t kSoundDestroy = 0x005c1d00;     // ~CDirectSound (verified)
constexpr std::uintptr_t kPlayDestroy = 0x005c0740;      // ~CDirectPlay
constexpr std::uintptr_t kDrawDestroy = 0x005beb30;      // ~CDirectDraw (verified)

struct Catch {
    const msvc6::rtti::TypeDescriptor* const& descriptor;  // (a reference: filled in by another file at the start)
    const char* name;
};
const Catch kInputCatch{type_descriptor::kCDirectInputExceptionPointer, ".PAVCDirectInputException@DirectX@@"};
const Catch kDrawCatch{type_descriptor::kCDirectDrawExceptionPointer, ".PAVCDirectDrawException@DirectX@@"};
const Catch kPlayCatch{type_descriptor::kCDirectPlayExceptionPointer, ".PAVCDirectPlayException@DirectX@@"};
const Catch kSoundCatch{type_descriptor::kCDirectSoundExceptionPointer, ".PAVCDirectSoundException@DirectX@@"};

int Filter(msvc6::Thrown record, const Catch& clause, framework::CException** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(record, clause.descriptor, clause.name);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

void TryInput(GameConfig* self, framework::CDirectInputDevice* input) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        input->Create(&g_guidSysMouse.get());
        input->Release();
        self->has_direct_input = 1;
    } S3RE_CATCH(Filter(S3RE_THROWN, kInputCatch, &caught)) {
        msvc6::DeleteCaughtException(caught);
    } S3RE_CATCH_END
}

void TryDraw(GameConfig* self, framework::CDirectDraw* draw) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        S3RE_CALL(kDrawConnect, DirectX_CDirectDraw_Connect)(draw, nullptr, nullptr);
        S3RE_CALL(kDrawDisconnect, DirectX_CDirectDraw_Disconnect)(draw, nullptr);
        self->has_direct_draw = 1;
    } S3RE_CATCH(Filter(S3RE_THROWN, kDrawCatch, &caught)) {
        msvc6::DeleteCaughtException(caught);
    } S3RE_CATCH_END
}

void TryPlay(GameConfig* self, framework::CDirectPlay* play) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        play->Connect();
        const std::uint32_t version = play->version;
        play->Disconnect();
        self->directplay = version;
    } S3RE_CATCH(Filter(S3RE_THROWN, kPlayCatch, &caught)) {
        msvc6::DeleteCaughtException(caught);
    } S3RE_CATCH_END
}

void TrySound(GameConfig* self, framework::CDirectSound* sound) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        sound->Connect(0);
        sound->Disconnect();
        self->has_direct_sound = 1;
    } S3RE_CATCH(Filter(S3RE_THROWN, kSoundCatch, &caught)) {
        msvc6::DeleteCaughtException(caught);
    } S3RE_CATCH_END
}

}  // namespace

// The four DirectX objects on the stack. The destructor runs at the end, and
// also when an exception nobody here catches passes (as the original's
// unwind map does: in the reverse order of construction).
class DirectXProbes {
public:
    DirectXProbes() {
        draw->Construct(0);
        play->Construct();
        sound->Construct();
        input->Construct();
    }
    ~DirectXProbes() {
        input->Destroy();
        sound->Destroy();
        play->Destroy();
        draw->Destroy();
    }
    DirectXProbes(const DirectXProbes&) = delete;
    DirectXProbes& operator=(const DirectXProbes&) = delete;

    msvc6::ObjectBytes<framework::CDirectDraw> draw;
    msvc6::ObjectBytes<framework::CDirectPlay> play;
    msvc6::ObjectBytes<framework::CDirectSound> sound;
    msvc6::ObjectBytes<framework::CDirectInputDevice> input;
};

// Purpose: At startup, finds out whether the DirectInput mouse, DirectDraw,
// DirectPlay (its version) and DirectSound work, by creating and releasing
// each once.
void __fastcall GameConfig_DetectDirectX(GameConfig* self, void*) {
    DirectXProbes probes;
    TryInput(self, probes.input.get());
    TryDraw(self, probes.draw.get());
    TryPlay(self, probes.play.get());
    TrySound(self, probes.sound.get());
}

using DetectFn = decltype(&GameConfig_DetectDirectX);
S3RE_HOOK(0x00411540, GameConfig_DetectDirectX, DetectFn, Original_GameConfig_DetectDirectX,
          GameConfig_DetectDirectX);

}  // namespace s3re::game
