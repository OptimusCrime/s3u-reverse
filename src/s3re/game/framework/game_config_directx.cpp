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

#include "game/framework/directx_sound_layout.h"
#include "game/framework/directx_input_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "registration.h"
#include "game/call.h"
#include "game/framework/directx_draw.h"
#include "game/framework/directx_sound.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <vector>
#include <memory>

namespace s3re::game {

namespace {

void TryInput(GameConfig* self, framework::CDirectInputDevice* input) {
    try {
        input->Create(&g_guidSysMouse.get());
        input->Release();
        self->has_direct_input = 1;
    } catch (framework::CDirectInputException* exception) {
        const std::unique_ptr<framework::CDirectInputException> owned(exception);
    }
}

void TryDraw(GameConfig* self, framework::CDirectDraw* draw) {
    try {
        draw->framework::CDirectDraw::Connect(nullptr);
        draw->framework::CDirectDraw::Disconnect();
        self->has_direct_draw = 1;
    } catch (framework::CDirectDrawException* exception) {
        const std::unique_ptr<framework::CDirectDrawException> owned(exception);
    }
}

void TryPlay(GameConfig* self, framework::CDirectPlay* play) {
    try {
        play->Connect();
        const std::uint32_t version = play->version;
        play->Disconnect();
        self->directplay = version;
    } catch (framework::CDirectPlayException* exception) {
        const std::unique_ptr<framework::CDirectPlayException> owned(exception);
    }
}

void TrySound(GameConfig* self, framework::CDirectSound* sound) {
    try {
        sound->Connect(nullptr);
        sound->Disconnect();
        self->has_direct_sound = 1;
    } catch (framework::CDirectSoundException* exception) {
        const std::unique_ptr<framework::CDirectSoundException> owned(exception);
    }
}

}  // namespace

// Purpose: At startup, finds out whether the DirectInput mouse, DirectDraw,
// DirectPlay (its version) and DirectSound work, by creating and releasing
// each once.
void GameConfig::DetectDirectX() {
    framework::CDirectDraw draw(nullptr);
    framework::CDirectPlay play;
    framework::CDirectSound sound;
    framework::CDirectInputDevice input;
    TryInput(this, &input);
    TryDraw(this, &draw);
    TryPlay(this, &play);
    TrySound(this, &sound);
}

S3RE_METHOD(0x00411540, GameConfig::DetectDirectX);

}  // namespace s3re::game
