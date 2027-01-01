// Closing the graphics files and the question whether they are on a removable drive. Formats: re/graphics_formats.md.

#include "game/graphics/gfx_files.h"
#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "registration.h"
#include "msvc6/virtual_class.h"
#include "system/files.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

using gfx::CGraphicsData;

constexpr std::uint32_t kDriveRemovable = 2;  // DRIVE_REMOVABLE
constexpr std::uint32_t kDriveCdrom = 5;      // DRIVE_CDROM

}  // namespace

std::uint32_t IsPathOnRemovableDrive(void* self, const std::string* path, std::uint32_t otherwise);

S3RE_METHOD(0x005fa690, gfx::CGraphicsData::Close);

// Unmaps the graphics files (when the drawing surfaces are released or the game ends) and forgets every table.
void gfx::CGraphicsData::Close() {
    CGraphicsData* const gfx = this;
    if (gfx->views[0] != nullptr) {
        for (std::size_t group = 0; group < gfx::kGroups; ++group) {
            if (gfx->views[group] != nullptr) {
                gfx->mappings[group].UnmapView(gfx->views[group]);
                // Read again: the mapping pointer after the call, as the original.
                gfx->mappings[group].Close();
            }
            gfx->views[group] = nullptr;
            gfx->textTables[group] = nullptr;
            gfx->animationTables[group] = nullptr;
            gfx->colorIndexedTables[group] = nullptr;
            gfx->shadowTables[group] = nullptr;
            gfx->paletteTables[group] = nullptr;
            gfx->guiImageTables[group] = nullptr;
            gfx->landscapeTextureTables[group] = nullptr;
            gfx->sequenceTables[group] = nullptr;
        }
    }
    gfx->languageCount = 0;
    gfx->language = 0;
}

S3RE_FUNCTION(0x005fa750, IsPathOnRemovableDrive);

// Whether the graphics folder is on a removable drive or CD (the "detach" option then copies the mapped files into
// memory, so the CD can be taken out).
std::uint32_t IsPathOnRemovableDrive(void* /*self*/, const std::string* path, std::uint32_t otherwise) {
    char root[4];
    root[0] = !path->empty() ? (*path)[0] : '\0';
    root[1] = path->size() > 1 ? (*path)[1] : '\0';
    root[2] = path->size() > 2 ? (*path)[2] : '\0';
    root[3] = 0;
    const std::uint32_t type = KindOfDrive(root);
    const std::uint32_t result = type == kDriveRemovable || type == kDriveCdrom ? 1 : (otherwise & 0xff);
    return (type & 0xffffff00u) | result;
}

}  // namespace s3re::game
