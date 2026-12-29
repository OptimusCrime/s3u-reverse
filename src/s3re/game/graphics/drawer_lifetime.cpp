// CDrawer's constructor and destructor (Dirk\Draw.cpp). Layout:
// game/graphics/drawer_layout.h.
//
// CDrawer::CDrawer (0x0042c820): (thread, directDraw, lobby) ret 0Ch:
//   DirectX::CGameDrawer's constructor (0x5b6c80) with the second argument;
//   then (the original's unwind state 0: when anything below throws,
//   ~CGameDrawer 0x5b6d70 runs on the way out) the image of every queued
//   shadow and colour layer constructed empty (GfxDword::Construct
//   0x5fc540 (0), 4000 each) and every queued sprite's image zeroed (8000);
//   +0x5f6b4 = -1, the graphics/sound pointers and the four surfaces = 0,
//   +0x5f6d0 = thread (the CDrawThread), byte +0x5f6d4 = lobby, the software-cursor byte =
//   0, mouse surface = 0, cursor = -1, text surface = 0, +0x5f6f8 / +0x5f6fc
//   = 0, vtable 0x656aec; the graphics data (operator new 0xc44,
//   CGraphicsData::CGraphicsData 0x5f67c0; the block freed if that throws;
//   Win32::ThrowOutOfMemory("lpGraphicsData", Draw.cpp line 204) when new
//   failed) and the sound data (0x14c, CSoundData::CSoundData 0x5fdb60;
//   "lpSoundData", line 207); CDrawer::ApplyScreenLayout (0x4c6d40). EAX =
//   this.
// CDrawer::~CDrawer (0x0042ca00): vtable 0x656aec; the sound data and the
//   graphics data deleted (slot 0 with 1, if set; the original's unwind
//   state 0: ~CGameDrawer runs also when one of them throws), then
//   ~CGameDrawer. EAX = its.
//
// The unwind actions are __finally blocks (they run during the unwinding,
// innermost first, as the original's).

#include "game/framework/virtuals.h"
#include "game/graphics/gfx_records.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/drawer_layout.h"
#include "game/graphics/gfx_layout.h"
#include "msvc6/virtual_class.h"

#include "game/sound/sound_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::game::sound {
struct CSoundData;
}  // namespace s3re::game::sound

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
s3re::game::gfx::CGraphicsData* __fastcall CGraphicsData_Construct(s3re::game::gfx::CGraphicsData* self, void*);  // graphics/gfx_loader.cpp
s3re::game::sound::CSoundData* __fastcall CSoundData_Construct(s3re::game::sound::CSoundData* self, void*);  // sound/sound_data.cpp

namespace {

constexpr std::uintptr_t kGraphicsConstruct = 0x005f67c0;      // CGraphicsData::CGraphicsData() ret
constexpr std::uintptr_t kSoundConstruct = 0x005fdb60;         // CSoundData::CSoundData() ret
constexpr std::uintptr_t kApplyScreenLayout = 0x004c6d40;      // CDrawer::ApplyScreenLayout() ret
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;       // Win32::ThrowOutOfMemory(name, file; line)

constexpr std::uint32_t kGraphicsLine = 204;        // Draw.cpp, the lpGraphicsData check
constexpr std::uint32_t kSoundLine = 207;           // Draw.cpp, the lpSoundData check
constexpr std::int32_t kNoCursor = -1;

// operator new, then the constructor on the block (null stays null);
// the block is freed when the constructor throws (unwind states 1 / 2).
template <typename T>
T* NewConstructed(T*(__fastcall* constructor)(T* self, void* edx)) {
    void* const block = msvc6::GameOperatorNew(sizeof(T));
    if (block == nullptr) {
        return nullptr;
    }
    bool constructed = false;
    T* object = nullptr;
    S3RE_TRY {
        object = constructor(static_cast<T*>(block), nullptr);
        constructed = true;
    } S3RE_FINALLY {
        if (!constructed) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return object;
}

}  // namespace

void* __fastcall CDrawer_Construct(CDrawer* self, void* edx, gfx::CDrawThread* thread, const s3re::game::framework::CDirectDraw* directDraw, std::uint32_t lobby);
void __fastcall CDrawer_Destroy(CDrawer* self, void* edx);

using ConstructFn = decltype(&CDrawer_Construct);
using DestroyFn = decltype(&CDrawer_Destroy);

S3RE_HOOK(0x0042c820, CDrawer_Construct, ConstructFn, Original_CDrawer_Construct, CDrawer_Construct);
S3RE_HOOK(0x0042ca00, CDrawer_Destroy, decltype(&CDrawer_Destroy), Original_CDrawer_Destroy, CDrawer_Destroy);

// Purpose: constructor of the in-game drawer: empty draw queues, no
// surfaces yet, and its graphics and sound data objects.
void* __fastcall CDrawer_Construct(CDrawer* self, void* /*edx*/, gfx::CDrawThread* thread, const s3re::game::framework::CDirectDraw* directDraw, std::uint32_t lobby) {
    return ::new (self) CDrawer(thread, directDraw, lobby);
}

CDrawer::CDrawer(gfx::CDrawThread* thread, const framework::CDirectDraw* directDraw, std::uint32_t lobbyFlag)
    : CGameDrawer(directDraw) {
    for (ShadowRecord& record : shadows.records) {
        record.sprite.Construct(0);
    }
    for (SpriteRecord& record : sprites.records) {
        record.sprite.image = 0;  // (GfxDword's constructor inlined)
    }
    for (ColourRecord& record : colour_layers.records) {
        record.sprite.Construct(0);
    }
    unk05f6b4 = -1;
    // The original leaves it unset (DrawLabel in frame_drawer.cpp says what
    // that did); the builds compared with the original do too.
    label_text = kNoLabelText;
    graphics = nullptr;
    sound = nullptr;
    primary_surface = nullptr;
    back_surface = nullptr;
    draw_surface = nullptr;
    surface_5f6cc = nullptr;
    draw_thread = thread;
    lobby = static_cast<std::uint8_t>(lobbyFlag);
    software_cursor = 0;
    mouse_surface = nullptr;
    cursor_id = kNoCursor;
    text_surface = nullptr;
    flip_callback = nullptr;
    landscape_blit = nullptr;
    S3RE_ORIGINAL_VTABLE(this, kCDrawer);
    graphics = NewConstructed(S3RE_CALL(kGraphicsConstruct, CGraphicsData_Construct));
    if (graphics == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kGraphicsDataNotNull, texts::kDrawFile,
                                                                kGraphicsLine);
    }
    sound = NewConstructed(S3RE_CALL(kSoundConstruct, CSoundData_Construct));
    if (sound == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kSoundDataNotNull, texts::kDrawFile,
                                                                kSoundLine);
    }
    ApplyScreenLayout();
}

// Purpose: destructor of the in-game drawer: deletes its sound and
// graphics data, then the framework part.
void __fastcall CDrawer_Destroy(CDrawer* self, void* /*edx*/) {
    self->CDrawer::~CDrawer();
}

CDrawer::~CDrawer() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCDrawer);
    if (sound != nullptr) {
        framework::DestructorOf(sound).DeletingDestructor(1);
    }
    if (graphics != nullptr) {
        framework::DestructorOf(graphics).DeletingDestructor(1);
    }
}

}  // namespace s3re::game
