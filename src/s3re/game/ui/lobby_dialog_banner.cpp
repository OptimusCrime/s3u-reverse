// The lobby's advertising banner, a downloaded picture.
//
// CLobbyDialog::LoadBanner (0x004489d0, Dirk\LobbyDialogs.cpp). Callers: the lobby dialog's setup and
// CloseDownloadDialog 0x448960 (after the download).

#include "game/net/ftp_thread_layout.h"
#include "game/framework/surface_access.h"
#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/ui/banner_picture.h"
#include "game/ui/lobby_dialog_layout.h"
#include "registration.h"
#include "msvc6/string.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
using namespace ui;

namespace {

using msvc6::String;
using Dword = std::uint32_t;

constexpr std::uint32_t kRedMask565 = 0xf800;

std::uint16_t Pixel16(const std::uint8_t* rgba, bool is565) {
    const std::uint32_t r = rgba[0] & 0xf8u;
    const std::uint32_t b = static_cast<std::uint32_t>(rgba[2] >> 3);
    if (is565) {
        return static_cast<std::uint16_t>((((r << 5) + (rgba[1] & 0xfcu)) << 3) | b);
    }
    return static_cast<std::uint16_t>((((r << 5) + (rgba[1] & 0xf8u)) << 2) | b);
}

void CopyPixels(const BannerPicture& picture, const ddraw::SurfaceDesc& desc) {
    auto* const pixels = static_cast<std::uint16_t*>(desc.surface);
    const bool is565 = desc.pixel_format.red_mask == kRedMask565;
    for (Dword y = 0; y < std::min<Dword>(picture.height, desc.height); ++y) {
        const std::uint8_t* row = picture.Row(y);
        const Dword rowStart = static_cast<Dword>(static_cast<std::int32_t>(desc.pitch * y) >> 1);  // in words
        for (Dword x = 0; x < std::min<Dword>(picture.width, desc.width); ++x) {
            pixels[rowStart + x] = Pixel16(row + x * 4, is565);
        }
    }
}

}  // namespace

S3RE_METHOD(0x004489d0, CLobbyDialog::LoadBanner);
S3RE_METHOD(0x00448960, CLobbyDialog::CloseDownloadDialog);

// Purpose: When the lobby's download dialog has finished (its FTP transfer
// closed without error), saves the lobby pair in the game config, deletes
// the dialog and continues (0x4489d0).
void CLobbyDialog::CloseDownloadDialog() {
    if (download == nullptr) {
        return;
    }
    if (download->IsDone() == 0) {
        return;
    }
    if (download->GetError() != 0) {
        return;
    }
    g_config.get().SetLobbyPair148(banner_image.id, banner_image.second);
    if (download != nullptr) {
        download->Delete();
    }
    download = nullptr;
    LoadBanner();
}

// Purpose: Loads the lobby's advertising banner (Banner\Banner.png, the
// downloaded picture) into the lobby dialog's banner surface; when there is no
// such file the remembered banner pair is reset (probably so the next lobby
// visit downloads it again). A broken file changes nothing.
void CLobbyDialog::LoadBanner() {
    const String path = g_gameFolder.get() + texts::kBannerFile.c_str();
    BannerPicture picture;
    switch (picture.Read(path.CStr())) {
    case BannerPicture::Result::kRead: {
        auto* const surface = banner.GetSurface();
        ddraw::SurfaceDesc desc;  // Lock fills it
        surface->Lock(nullptr, &desc, 0);
        CopyPixels(picture, desc);
        ddraw::UnlockChecked(surface, desc.surface);
        break;
    }
    case BannerPicture::Result::kNoFile: {
        const lobby::ImageDescription none{};
        banner_image.id = none.id;
        banner_image.second = none.second;
        banner_image.name = none.name;
        break;
    }
    case BannerPicture::Result::kBroken: break;
    }
}

}  // namespace s3re::game
