// Which DirectX parts work on this computer (the original's Dirk\ConsoleInit.cpp).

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

// At startup, finds out whether the DirectInput mouse, DirectDraw and DirectSound work, by creating and releasing each
// once.
void GameConfig::DetectDirectX() {
    framework::CDirectDraw draw(nullptr);
    framework::CDirectSound sound;
    framework::CDirectInputDevice input;
    TryInput(this, &input);
    TryDraw(this, &draw);
    TrySound(this, &sound);
}

S3RE_METHOD(0x00411540, GameConfig::DetectDirectX);

}  // namespace s3re::game
