// The display-mode layout and two helpers of the in-game drawer's ambient
// sounds (Volker\DrawBuilding.cpp's object file 0x4c6d40..0x4c85a0).
//
// Render::SetScreenLayout (0x004c6d70, was Render_sub_4c6d70): (mode)
//   ret 4; ECX (the drawer, from 0x4c6d40) not used. For mode 0, 1, 2
//   (640x480, 800x600, 1024x768; 0x4c6d40 reads it from the configuration)
//   sets the layout globals (g_displayMode .. g_drawOriginY, g_layout7dfd58,
//   values below); any other mode changes nothing. EAX: 480 for mode 0, 8
//   for modes 1 and 2, else the mode (the caller ignores it).
// CDrawer::PlayAmbientSounds (0x004c7730, was Render_sub_4c7730;
//   wip/logic-r4): (draw data) thiscall, ret 4; called once per drawn frame
//   (0x4b3f8b). When the draw data's +0x5c is not -1 and sound is on
//   (CSoundData::IsEnabled 0x5ff4d0 on +0x5f6bc): for seven ambient sounds
//   in a fixed order (kAmbientSounds), when the kind's source count is above
//   its minimum (signed) and the CRT's rand() 0x61f802 (called only then)
//   is above its threshold: pan = AmbientSoundPan(kind), volume =
//   AmbientSoundVolume(kind, minimum, full, offset), and the effect
//   GetEffect(id, -1, volume, pan, 0) 0x5ff4f0 plays (CSoundEffect::Play
//   0x5c2fc0). Then, if sound is on (asked again), the draw data's queued
//   sound effects (+0x238: ids, +0x260: count) play with volume and pan 0.
//   EAX not used by the caller.
// CDrawer::ApplyScreenLayout (0x004c6d40, was Render_sub_4c6d40; wip/logic-r4):
//   () thiscall: +0xf0 = -1, then SetScreenLayout(g_config's screen layout,
//   read with the folded getter 0x49dec0); EAX is SetScreenLayout's.
// Render::IsNearView (0x004c7b50, was Render_sub_4c7b50): (x, y) stdcall,
//   ret 8: 1 if the screen position is within 30 pixels around the drawn
//   area (g_drawOriginX - 30 <= x < g_displayWidth + 30 and -30 <= y <=
//   g_displayHeight + 30, signed), else 0. Callers count ambient sound
//   sources with it (0x4d3050, 0x4c85a0).
// CDrawer::AmbientSoundPan (0x004c79f0, was Render_sub_4c79f0): (kind)
//   thiscall, ret 4: the stereo position of an ambient sound in DirectSound
//   pan units, from its sources left and right of the screen centre: with
//   left > right, 10000 - left * 20000 / (left + right), else right * 20000
//   / (left + right) - 10000 (signed 32-bit products and divisions, which
//   fault on left + right == 0, as in the original).
// CDrawer::AmbientSoundVolume (0x004c7a50, was Render_sub_4c7a50): (kind,
//   low, high, offset) thiscall, ret 0x10: the volume in hundredths of a
//   dB: the source count (at most `high`), (count - low) * 1500 / (high -
//   low) + offset - 1500, clamped to -10000..0 (signed).

#include "game/net/event_file_layout.h"
#include "game/call.h"
#include "game/framework/directx_sound_layout.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/graphics/drawer_layout.h"
#include "game/sound/sound_layout.h"
#include "hooks.h"
#include "msvc6/crt_thread_data.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __cdecl Crt_rand();  // msvc6/crt_random.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
framework::CSoundEffect* __fastcall CSoundData_GetEffect(sound::CSoundData* self, void*, std::uint32_t id, std::uint32_t variant);  // sound/sound_effects.cpp

namespace {

// The globals of one display mode, in the order SetScreenLayout writes them
// for mode 0 (the other modes write the same values in another order; no
// global is read in between, so the order doesn't show).
struct ScreenLayout {
    std::int32_t mode, width, height, bitsPerPixel, viewWidth, viewHeight, layout20, sidebarWidth;
    std::int32_t minimapWidth, minimapLeft, minimapTop, minimapBottom, cellSize, originX, originY;
    std::uint32_t result;  // EAX
};

constexpr ScreenLayout kLayouts[] = {
    {1, 640, 480, 16, 504, 480, 437, 136, 128, 5, 10, 142, 3, 8, 152, 480},
    {2, 800, 600, 16, 624, 600, 540, 176, 160, 8, 5, 170, 4, 8, 171, 8},
    {3, 1024, 768, 16, 808, 768, 697, 216, 208, 6, 8, 224, 5, 8, 228, 8},
};

constexpr std::int32_t kViewMargin = 30;  // IsNearView: pixels around the drawn area
constexpr std::int32_t kPanRange = 10000;  // DirectSound: DSBPAN_LEFT..DSBPAN_RIGHT
constexpr std::int32_t kSilence = -10000;  // DirectSound: DSBVOLUME_MIN
constexpr std::int32_t kVolumeSpan = 1500;  // AmbientSoundVolume: count low..high spans 15 dB

}  // namespace

using ModeFn = std::uint32_t(__stdcall*)(std::uint32_t mode);

// Purpose: Sets up the screen layout (screen size, view, sidebar, minimap and
// cell sizes) for the chosen display resolution.
std::uint32_t __stdcall Render_SetScreenLayout(std::uint32_t mode) {
    if (mode >= sizeof(kLayouts) / sizeof(kLayouts[0])) {
        return mode;
    }
    const ScreenLayout& layout = kLayouts[mode];
    g_displayMode = layout.mode;
    g_displayWidth = layout.width;
    g_displayHeight = layout.height;
    g_displayBitsPerPixel = layout.bitsPerPixel;
    g_screenWidth = static_cast<std::uint32_t>(layout.viewWidth);
    g_screenHeight = static_cast<std::uint32_t>(layout.viewHeight);
    g_layout730f20 = layout.layout20;
    g_sidebarWidth = layout.sidebarWidth;
    g_layout7dfd58 = 0;
    g_minimapWidth = layout.minimapWidth;
    g_minimapLeft = layout.minimapLeft;
    g_minimapTop = layout.minimapTop;
    g_minimapBottom = layout.minimapBottom;
    g_uiCellSize = layout.cellSize;
    g_drawOriginX = static_cast<std::uint32_t>(layout.originX);
    g_drawOriginY = static_cast<std::uint32_t>(layout.originY);
    return layout.result;
}

// Purpose: Whether a screen position is on or just around the visible part
// of the map (e.g. to count the sources of ambient sounds).
std::uint32_t __stdcall Render_IsNearView(std::int32_t x, std::int32_t y) {
    const auto left = static_cast<std::int32_t>(g_drawOriginX.get()) - kViewMargin;
    if (x < left || x >= g_displayWidth + kViewMargin) {
        return 0;
    }
    if (y < -kViewMargin || y > g_displayHeight + kViewMargin) {
        return 0;
    }
    return 1;
}

// Purpose: Where between the left and right speaker an ambient sound plays,
// from where on the screen its sources are.
std::int32_t __fastcall CDrawer_AmbientSoundPan(CDrawer* self, void*, std::uint32_t kind) {
    const std::int32_t left = self->ambient_left[kind];
    const std::int32_t right = self->ambient_right[kind];
    // (32-bit wrapping products, as the original's lea chain computes them.)
    const auto total = static_cast<std::int32_t>(static_cast<std::uint32_t>(left) + static_cast<std::uint32_t>(right));
    if (left > right) {
        const auto scaled = static_cast<std::int32_t>(static_cast<std::uint32_t>(left) * 20000u);
        return kPanRange - scaled / total;
    }
    const auto scaled = static_cast<std::int32_t>(static_cast<std::uint32_t>(right) * 20000u);
    return scaled / total - kPanRange;
}

// Purpose: How loud an ambient sound plays, from how many of its sources are
// on the screen.
std::int32_t __fastcall CDrawer_AmbientSoundVolume(CDrawer* self, void*, std::uint32_t kind, std::int32_t low,
                                                   std::int32_t high, std::int32_t offset) {
    std::int32_t count = self->ambient_count[kind];
    if (count > high) {
        count = high;
    }
    const auto scaled = static_cast<std::int32_t>((static_cast<std::uint32_t>(count) - static_cast<std::uint32_t>(low)) *
                                                  static_cast<std::uint32_t>(kVolumeSpan));
    const auto span = static_cast<std::int32_t>(static_cast<std::uint32_t>(high) - static_cast<std::uint32_t>(low));
    const auto volume = static_cast<std::int32_t>(static_cast<std::uint32_t>(scaled / span) +
                                                  static_cast<std::uint32_t>(offset) -
                                                  static_cast<std::uint32_t>(kVolumeSpan));
    if (volume < kSilence) {
        return kSilence;
    }
    return volume > 0 ? 0 : volume;
}

namespace {

constexpr std::uintptr_t kSoundIsEnabled = 0x005ff4d0;  // CSoundData::IsEnabled
constexpr std::uintptr_t kSoundGetEffect = 0x005ff4f0;  // CSoundData::GetEffect(id, variant)
constexpr std::uintptr_t kEffectPlay = 0x005c2fc0;      // DirectX::CSoundEffect::Play(volume, pan, flags)
constexpr std::uintptr_t kCrtRand = 0x0061f802;         // the C runtime's rand()
constexpr std::int32_t kAnyVariant = -1;

// One ambient sound: the source kind, the count it needs, the rand()
// threshold, the count of full volume, the volume offset (hundredths of a
// dB) and the effect id.
struct AmbientSound {
    std::uint32_t kind;
    std::int32_t minimum;
    std::int32_t chance;
    std::int32_t full;
    std::int32_t offset;
    std::uint32_t effect;
};

constexpr AmbientSound kAmbientSounds[] = {
    {4, 400, 30000, 6000, -2500, 0x43},  {3, 800, 30000, 2000, -2300, 0x44},
    {2, 2000, 30000, 10000, -2500, 0x49}, {0, 8000, 30000, 22000, -2500, 0x4a},
    {6, 200, 29000, 2000, -2000, 0x47},   {1, 2000, 32300, 17000, -2000, 0x45},
    {3, 800, 32000, 2000, -2000, 0x46},
};

bool SoundOn(const CDrawer* drawer) {
    return ((drawer->sound)->IsEnabled() & 0xff) != 0;
}

// The original pushes (id, -1, volume, pan, 0) for one call to GetEffect,
// which takes (id, variant) and pops only those; the three left on the
// stack are the arguments of the following Play(volume, pan, flags).
void PlayEffect(const CDrawer* drawer, std::uint32_t id, std::int32_t volume, std::int32_t pan) {
    framework::CSoundEffect* const effect =
        drawer->sound->GetEffect(id, kAnyVariant);
    (effect)->Play(volume, pan, 0);
}

}  // namespace

// Purpose: Plays the sounds of the surroundings (birds, sea, ...) now and
// then, louder the more of their sources are on the screen, and the sound
// effects the game logic queued for this frame.
std::uint32_t __fastcall CDrawer_PlayAmbientSounds(CDrawer* self, void*, const DrawDataView* data) {
    if (data->sound_level != -1 && SoundOn(self)) {
        for (const AmbientSound& sound : kAmbientSounds) {
            if (self->ambient_count[sound.kind] <= sound.minimum) {
                continue;
            }
            if (static_cast<std::int32_t>(S3RE_CALL(kCrtRand, msvc6::Crt_rand)()) <= sound.chance) {
                continue;
            }
            const std::int32_t pan = self->AmbientSoundPan(sound.kind);
            const std::int32_t volume = self->AmbientSoundVolume(sound.kind, sound.minimum, sound.full, sound.offset);
            PlayEffect(self, sound.effect, volume, pan);
        }
    }
    if (SoundOn(self) && data->ui_feedback_count != 0) {
        for (std::uint32_t i = 0; i < data->ui_feedback_count; ++i) {
            PlayEffect(self, data->ui_feedback[i], 0, 0);
        }
    }
    return 0;
}

using PlayAmbientFn = decltype(&CDrawer_PlayAmbientSounds);
S3RE_HOOK(0x004c7730, CDrawer_PlayAmbientSounds, PlayAmbientFn, Original_CDrawer_PlayAmbientSounds,
          CDrawer_PlayAmbientSounds);

using ApplyLayoutFn = std::uint32_t(__fastcall*)(CDrawer* self, void* edx);

// Purpose: Sets up the screen layout (sizes of the map view and panels) for
// the display mode chosen in the configuration.
void __fastcall CDrawer_ApplyScreenLayout(CDrawer* self, void*) {
    self->unk0f0 = -1;
    const std::uint32_t mode = g_config->GetScreenLayout();
    S3RE_CALL(0x004c6d70, Render_SetScreenLayout)(mode);  // Render::SetScreenLayout
}

S3RE_HOOK(0x004c6d40, CDrawer_ApplyScreenLayout, decltype(&CDrawer_ApplyScreenLayout), Original_CDrawer_ApplyScreenLayout,
          CDrawer_ApplyScreenLayout);
S3RE_HOOK(0x004c6d70, Render_SetScreenLayout, decltype(&Render_SetScreenLayout), Original_Render_SetScreenLayout, Render_SetScreenLayout);
using NearViewFn = decltype(&Render_IsNearView);
S3RE_HOOK(0x004c7b50, Render_IsNearView, NearViewFn, Original_Render_IsNearView, Render_IsNearView);
using PanFn = decltype(&CDrawer_AmbientSoundPan);
S3RE_HOOK(0x004c79f0, CDrawer_AmbientSoundPan, PanFn, Original_CDrawer_AmbientSoundPan, CDrawer_AmbientSoundPan);
using VolumeFn = decltype(&CDrawer_AmbientSoundVolume);
S3RE_HOOK(0x004c7a50, CDrawer_AmbientSoundVolume, VolumeFn, Original_CDrawer_AmbientSoundVolume,
          CDrawer_AmbientSoundVolume);

}  // namespace s3re::game
