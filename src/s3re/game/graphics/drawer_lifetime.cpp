// CDrawer's constructor and destructor (drawer_layout.h).

#include "game/framework/virtuals.h"
#include "game/graphics/gfx_records.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/drawer_layout.h"
#include "game/graphics/gfx_layout.h"
#include "msvc6/virtual_class.h"

#include "game/sound/sound_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/graphics/text_surface.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game::sound {
struct CSoundData;
}  // namespace s3re::game::sound

namespace s3re::game {

namespace {

constexpr std::int32_t kNoCursor = -1;

}  // namespace

S3RE_METHOD(0x0042c820, CDrawer::CDrawer);
S3RE_METHOD(0x0042ca00, CDrawer::~CDrawer);

// Constructor of the in-game drawer: empty draw queues, no surfaces yet, and its graphics and sound data objects.
CDrawer::CDrawer(gfx::CDrawThread* thread, const framework::CDirectDraw* directDraw, std::uint32_t lobbyFlag)
    : CGameDrawer(directDraw) {
    for (ShadowRecord& record : shadows.records) {
        record.sprite.Construct(nullptr);
    }
    for (SpriteRecord& record : sprites.records) {
        record.sprite.image = nullptr;
    }
    for (ColourRecord& record : colour_layers.records) {
        record.sprite.Construct(nullptr);
    }
    unk05f6b4 = -1;
    // The original leaves it unset (DrawLabel in frame_drawer.cpp says what
    // that did); the builds compared with the original do too.
    label_text = kNoLabelText;
    primary_surface = nullptr;
    back_surface = nullptr;
    draw_surface = nullptr;
    surface_5f6cc = nullptr;
    draw_thread = thread;
    lobby = static_cast<std::uint8_t>(lobbyFlag);
    software_cursor = 0;
    mouse_surface = nullptr;
    cursor_id = kNoCursor;
    flip_callback = nullptr;
    landscape_blit = nullptr;
    graphics = std::make_unique<gfx::CGraphicsData>();
    sound = std::make_unique<sound::CSoundData>();
    ApplyScreenLayout();
}

// Destructor of the in-game drawer: its sound and graphics data go, then the framework part.
CDrawer::~CDrawer() noexcept(false) = default;

}  // namespace s3re::game
