// The layout of the screen for each display mode, and the sounds of the surroundings. While a frame is drawn, the
// drawer counts the sources of each kind of sound, left and right of the screen's middle.

#include "game/graphics/screen_layout.h"
#include "game/net/event_file_layout.h"
#include "game/call.h"
#include "game/framework/directx_sound_layout.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/graphics/drawer_layout.h"
#include "game/sound/sound_layout.h"
#include "msvc6/random.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

// The globals of one display mode, in the order SetScreenLayout writes them
// for mode 0 (the other modes write the same values in another order; no
// global is read in between, so the order doesn't show).
struct ScreenLayout {
    std::int32_t mode, width, height, bitsPerPixel, viewWidth, viewHeight, layout20, sidebarWidth;
    std::int32_t minimapWidth, minimapLeft, minimapTop, minimapBottom, cellSize, originX, originY;
    std::uint32_t result;
};

constexpr ScreenLayout kLayouts[] = {
    {1, 640, 480, 16, 504, 480, 437, 136, 128, 5, 10, 142, 3, 8, 152, 480},
    {2, 800, 600, 16, 624, 600, 540, 176, 160, 8, 5, 170, 4, 8, 171, 8},
    {3, 1024, 768, 16, 808, 768, 697, 216, 208, 6, 8, 224, 5, 8, 228, 8},
};

constexpr std::int32_t kViewMargin = 30;    // IsNearView: pixels around the drawn area
constexpr std::int32_t kPanRange = 10000;   // DirectSound: DSBPAN_LEFT..DSBPAN_RIGHT
constexpr std::int32_t kSilence = -10000;   // DirectSound: DSBVOLUME_MIN
constexpr std::int32_t kVolumeSpan = 1500;  // AmbientSoundVolume: count low..high spans 15 dB

}  // namespace

// Sets up the screen layout (screen size, view, sidebar, minimap and cell sizes) for the chosen display resolution.
std::uint32_t Render_SetScreenLayout(std::uint32_t mode) {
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

// Whether a screen position is on or just around the visible part of the map (e.g. to count the sources of ambient
// sounds).
std::uint32_t Render_IsNearView(std::int32_t x, std::int32_t y) {
    const auto left = static_cast<std::int32_t>(g_drawOriginX.get()) - kViewMargin;
    if (x < left || x >= g_displayWidth + kViewMargin) {
        return 0;
    }
    if (y < -kViewMargin || y > g_displayHeight + kViewMargin) {
        return 0;
    }
    return 1;
}

// Where between the left and right speaker an ambient sound plays, from where on the screen its sources are.
std::int32_t CDrawer::AmbientSoundPan(std::uint32_t kind) {
    const std::int32_t left = ambient_left[kind];
    const std::int32_t right = ambient_right[kind];
    // (the products wrap around, as in the original)
    const auto total = static_cast<std::int32_t>(static_cast<std::uint32_t>(left) + static_cast<std::uint32_t>(right));
    if (left > right) {
        const auto scaled = static_cast<std::int32_t>(static_cast<std::uint32_t>(left) * 20000u);
        return kPanRange - scaled / total;
    }
    const auto scaled = static_cast<std::int32_t>(static_cast<std::uint32_t>(right) * 20000u);
    return scaled / total - kPanRange;
}

// How loud an ambient sound plays, from how many of its sources are on the screen.
std::int32_t CDrawer::AmbientSoundVolume(std::uint32_t kind, std::int32_t low, std::int32_t high, std::int32_t offset) {
    std::int32_t count = ambient_count[kind];
    if (count > high) {
        count = high;
    }
    const auto scaled =
        static_cast<std::int32_t>((static_cast<std::uint32_t>(count) - static_cast<std::uint32_t>(low)) *
                                  static_cast<std::uint32_t>(kVolumeSpan));
    const auto span = static_cast<std::int32_t>(static_cast<std::uint32_t>(high) - static_cast<std::uint32_t>(low));
    const auto volume =
        static_cast<std::int32_t>(static_cast<std::uint32_t>(scaled / span) + static_cast<std::uint32_t>(offset) -
                                  static_cast<std::uint32_t>(kVolumeSpan));
    if (volume < kSilence) {
        return kSilence;
    }
    return volume > 0 ? 0 : volume;
}

namespace {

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
    {4, 400, 30000, 6000, -2500, 0x43},   {3, 800, 30000, 2000, -2300, 0x44}, {2, 2000, 30000, 10000, -2500, 0x49},
    {0, 8000, 30000, 22000, -2500, 0x4a}, {6, 200, 29000, 2000, -2000, 0x47}, {1, 2000, 32300, 17000, -2000, 0x45},
    {3, 800, 32000, 2000, -2000, 0x46},
};

bool SoundOn(const CDrawer* drawer) { return ((drawer->sound)->IsEnabled() & 0xff) != 0; }

void PlayEffect(const CDrawer* drawer, std::uint32_t id, std::int32_t volume, std::int32_t pan) {
    framework::CSoundEffect* const effect = drawer->sound->GetEffect(id, kAnyVariant);
    (effect)->Play(volume, pan, 0);
}

}  // namespace

// Plays the sounds of the surroundings (birds, sea, ...) now and then, louder the more of their sources are on the
// screen, and the sound effects the game logic queued for this frame.
std::uint32_t CDrawer::PlayAmbientSounds(const DrawDataView* data) {
    if (data->sound_level != -1 && SoundOn(this)) {
        for (const AmbientSound& sound : kAmbientSounds) {
            if (ambient_count[sound.kind] <= sound.minimum) {
                continue;
            }
            if (static_cast<std::int32_t>(msvc6::Rand()) <= sound.chance) {
                continue;
            }
            const std::int32_t pan = AmbientSoundPan(sound.kind);
            const std::int32_t volume = AmbientSoundVolume(sound.kind, sound.minimum, sound.full, sound.offset);
            PlayEffect(this, sound.effect, volume, pan);
        }
    }
    if (SoundOn(this) && data->ui_feedback_count != 0) {
        for (std::uint32_t i = 0; i < data->ui_feedback_count; ++i) {
            PlayEffect(this, data->ui_feedback[i], 0, 0);
        }
    }
    return 0;
}

S3RE_METHOD(0x004c7730, CDrawer::PlayAmbientSounds);

// Sets up the screen layout (sizes of the map view and panels) for the display mode chosen in the configuration.
void CDrawer::ApplyScreenLayout() {
    unk0f0 = -1;
    const std::uint32_t mode = g_config->GetScreenLayout();
    Render_SetScreenLayout(mode);  // Render::SetScreenLayout
}

S3RE_METHOD(0x004c6d40, CDrawer::ApplyScreenLayout);
S3RE_FUNCTION(0x004c6d70, Render_SetScreenLayout);
S3RE_FUNCTION(0x004c7b50, Render_IsNearView);
S3RE_METHOD(0x004c79f0, CDrawer::AmbientSoundPan);
S3RE_METHOD(0x004c7a50, CDrawer::AmbientSoundVolume);

}  // namespace s3re::game
