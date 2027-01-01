// Small members of the framework, UI and graphics classes: handles, protocol blocks, and where a picture is in the
// loaded graphics.

#include "game/framework/framework_helpers.h"
#include "game/framework/framework_small.h"
#include "game/net/lobby_message_classes.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using framework::CLMMessageBlock;
using framework::CWin32Waitable;

}  // namespace

PixelRect* Lobby_ScaleBy4_44c450(PixelRect* out, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d);
char16_t* UI_CopyWords_418fb0(char16_t* to, const char16_t* from, std::uint32_t count);

S3RE_METHOD(0x00601470, framework::CLMMessageBlock::CLMMessageBlock);

framework::CLMMessageBlock::CLMMessageBlock(const CLMMessageBlock& other) : block(other.block) {
    key = other.key;
    firstSent = other.firstSent;
    resendAt = other.resendAt;
    resends = other.resends;
}

S3RE_FUNCTION(0x0044c450, Lobby_ScaleBy4_44c450);

// A rectangle of four values times 4 (finer units for the menus).
PixelRect* Lobby_ScaleBy4_44c450(PixelRect* out, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d) {
    out->left = static_cast<std::int32_t>(a * 4);
    out->top = static_cast<std::int32_t>(b * 4);
    out->right = static_cast<std::int32_t>(c * 4);
    out->bottom = static_cast<std::int32_t>(d * 4);
    return out;
}

S3RE_METHOD(0x0060bf00, framework::CWin32Handle::Set);

// Sets a Windows handle wrapper's handle and whether it owns it.
void* framework::CWin32Handle::Set(void* handle, std::uint32_t owned) {
    this->handle = handle;
    this->owned = owned;
    return handle;
}

S3RE_METHOD(0x00600e80, framework::CMemoryBlock::Assign);

s3re::game::framework::CMemoryBlock* framework::CMemoryBlock::Assign(const s3re::game::framework::CMemoryBlock* other) {
    if (this != other) {
        Lobby_FreeBlock_601250(this);
        Append(other);
    }
    return this;
}

S3RE_METHOD(0x00616430, framework::CRegistryKey::CRegistryKey);

framework::CRegistryKey::CRegistryKey() : key(nullptr) {}

S3RE_METHOD(0x0060c510, framework::CEvent::CEvent);

framework::CEvent::CEvent() : CWin32Waitable(nullptr, 0) {}

S3RE_FUNCTION(0x00418fb0, UI_CopyWords_418fb0);

// Copies 16-bit characters.
char16_t* UI_CopyWords_418fb0(char16_t* to, const char16_t* from, std::uint32_t count) {
    for (std::uint32_t i = 0; i < count; ++i) {
        to[i] = from[i];
    }
    return to;
}

S3RE_METHOD(0x005fac70, gfx::CGraphicsData::GuiImagePointer);

// The address of a GUI image (menus, buttons) in the loaded graphics (id: group << 16 | index).
s3re::game::gfx::GfxDword* gfx::CGraphicsData::GuiImagePointer(s3re::game::gfx::GfxDword* out, std::uint32_t id) {
    const std::uint32_t group = id >> 16;
    const std::uint32_t frame = id & 0xffff;
    const gfx::CGraphicsData* const gfx = this;
    const std::uint32_t offset = gfx->guiImageTables[group]->offsets[frame];
    out->image = gfx::ImageAddress(gfx->views[group], offset);
    return out;
}

S3RE_METHOD(0x005faaf0, gfx::CGraphicsData::AnimationPointer);

// The address of an animation's data in the loaded graphics; one out of range is only logged, as in the original.
s3re::game::gfx::GfxDword* gfx::CGraphicsData::AnimationPointer(s3re::game::gfx::GfxDword* out, std::uint32_t id) {
    const std::uint32_t group = id >> 16;
    const std::uint32_t frame = id & 0xffff;
    const gfx::CGraphicsData* const gfx = this;
    if (frame >= gfx->animationTables[group]->count) {
        DebugLog(texts::kAnimationNotFound, group, frame);
    }
    const std::uint32_t offset = gfx->animationTables[group]->offsets[frame];
    out->image = gfx::ImageAddress(gfx->views[group], offset);
    return out;
}

}  // namespace s3re::game
