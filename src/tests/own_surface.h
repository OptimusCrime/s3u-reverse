#pragma once

// A surface of our own DirectDraw (host/display.cpp) for the code that draws: it needs no window and no screen.

#include "game/framework/framework_layout.h"
#include "game/framework/guid.h"
#include "game/graphics/direct_draw.h"
#include "host/display.h"

#include <cstdint>

namespace s3re::game {

// Gives `surface` the pixels it draws into, 16 bits each. It releases them itself.
inline void GivePixels(framework::CSurface* surface, std::uint32_t width, std::uint32_t height) {
    constexpr std::uint32_t kHeightAndWidth = 0x6;  // DDSD_HEIGHT | DDSD_WIDTH
    // CLSID_DirectDraw
    constexpr framework::Guid kDirectDraw = {{0xd7b70ee0, 0x11cf4340, 0x200063b0, 0x35cdc2af}};
    void* object = nullptr;
    if (!host::NewOwnDisplay(&kDirectDraw, &object)) {
        return;
    }
    auto* const directDraw = static_cast<ddraw::DirectDraw*>(object);
    ddraw::SurfaceDesc desc{};
    desc.size = sizeof(desc);
    desc.flags = kHeightAndWidth;
    desc.width = width;
    desc.height = height;
    if (directDraw->CreateSurface(&desc, &surface->createdInterface, nullptr) == ddraw::kOk) {
        surface->surface = surface->createdInterface;
    }
    directDraw->Release();
}

}  // namespace s3re::game
