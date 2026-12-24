// Compares our own declarations of Windows and DirectX structures with the
// SDK's, in 32 and in 64 bits: Windows reads and writes them, so a wrong size
// or place would show only as a failing call or as damaged memory. Nothing
// here runs.

#include "game/framework/direct_sound.h"
#include "game/graphics/direct_draw.h"

#include <windows.h>

#include <mmsystem.h>

#include <ddraw.h>
#include <dsound.h>

#include <cstddef>

namespace s3re::game {

namespace {

#define S3RE_SAME_PLACE(ours, member, sdk, sdkMember) \
    static_assert(offsetof(ours, member) == offsetof(sdk, sdkMember) && sizeof(ours::member) == sizeof(sdk::sdkMember))

static_assert(sizeof(ddraw::PixelFormat) == sizeof(DDPIXELFORMAT));

static_assert(sizeof(ddraw::SurfaceDesc) == sizeof(DDSURFACEDESC));
S3RE_SAME_PLACE(ddraw::SurfaceDesc, surface, DDSURFACEDESC, lpSurface);
S3RE_SAME_PLACE(ddraw::SurfaceDesc, dest_overlay, DDSURFACEDESC, ddckCKDestOverlay);
S3RE_SAME_PLACE(ddraw::SurfaceDesc, src_blt, DDSURFACEDESC, ddckCKSrcBlt);
S3RE_SAME_PLACE(ddraw::SurfaceDesc, pixel_format, DDSURFACEDESC, ddpfPixelFormat);
S3RE_SAME_PLACE(ddraw::SurfaceDesc, caps, DDSURFACEDESC, ddsCaps);

static_assert(sizeof(ddraw::BltFx) == sizeof(DDBLTFX));
S3RE_SAME_PLACE(ddraw::BltFx, rotation_angle, DDBLTFX, dwRotationAngle);
S3RE_SAME_PLACE(ddraw::BltFx, z_src_depth, DDBLTFX, dwZSrcConstBitDepth);
S3RE_SAME_PLACE(ddraw::BltFx, alpha_src_depth, DDBLTFX, dwAlphaSrcConstBitDepth);
static_assert(offsetof(ddraw::BltFx, fill_colour) == offsetof(DDBLTFX, dwFillColor));
S3RE_SAME_PLACE(ddraw::BltFx, dest_key, DDBLTFX, ddckDestColorkey);
S3RE_SAME_PLACE(ddraw::BltFx, src_key, DDBLTFX, ddckSrcColorkey);

static_assert(sizeof(ddraw::OverlayFx) == sizeof(DDOVERLAYFX));
S3RE_SAME_PLACE(ddraw::OverlayFx, alpha_src_depth, DDOVERLAYFX, dwAlphaSrcConstBitDepth);
S3RE_SAME_PLACE(ddraw::OverlayFx, src_key, DDOVERLAYFX, dckSrcColorkey);
S3RE_SAME_PLACE(ddraw::OverlayFx, flags, DDOVERLAYFX, dwFlags);

static_assert(sizeof(framework::SoundBufferDescription) == sizeof(DSBUFFERDESC1));
S3RE_SAME_PLACE(framework::SoundBufferDescription, format, DSBUFFERDESC1, lpwfxFormat);

#undef S3RE_SAME_PLACE

}  // namespace

}  // namespace s3re::game
