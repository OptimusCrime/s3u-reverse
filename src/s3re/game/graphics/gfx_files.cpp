// The graphics data files (Dirk\graphicsdata.cpp): closing them and the
// removable-drive check of the "detach" option. Formats and the load call
// tree: re/graphics_formats.md.
//
// CGraphicsData::Close (0x5fa690): thiscall, ret. Only if group 0 has a
//   mapped view: for every one of the 70 groups with a view, UnmapView
//   (0x61aa40, thiscall on the group's Win32::CFileMapping, the view) and
//   the mapping's virtual slot 1 (+4, probably its close); then (for every
//   group, mapped or not) the view and the eight table pointers are zeroed.
//   Always: languageCount and language = 0. So with group 0 not loaded
//   nothing is unmapped (kept). The mapping objects stay (the destructor
//   deletes them).
// IsPathOnRemovableDrive (0x5fa750): thiscall (path (std::string*),
//   otherwise), ret 8; this is unused. GetDriveTypeA (import 0x6550a4) of
//   the root made of the path's first three characters (each read from the
//   empty-string buffer 0x6553a0 when the string has no buffer; no length
//   check); DRIVE_REMOVABLE (2) or DRIVE_CDROM (5) give AL = 1, anything
//   else AL = the low byte of `otherwise`; the rest of EAX is the drive
//   type's (0 for every type Windows returns).

#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "system/files.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

using gfx::CGraphicsData;

constexpr std::uint32_t kDriveRemovable = 2;  // DRIVE_REMOVABLE
constexpr std::uint32_t kDriveCdrom = 5;      // DRIVE_CDROM

using VirtualFn = void(__fastcall*)(void* self, void* edx);

}  // namespace

void __fastcall CGraphicsData_Close(gfx::CGraphicsData* self, void* edx);
std::uint32_t __fastcall IsPathOnRemovableDrive(void* self, void* edx, const msvc6::String* path,
                                                std::uint32_t otherwise);

using CloseFn = void(__fastcall*)(gfx::CGraphicsData* self, void* edx);

S3RE_HOOK(0x005fa690, CGraphicsData_Close, decltype(&CGraphicsData_Close), Original_CGraphicsData_Close, CGraphicsData_Close);

// Purpose: unmaps the graphics files (when the drawing surfaces are
// released or the game ends) and forgets every table.
void __fastcall CGraphicsData_Close(gfx::CGraphicsData* self, void* /*edx*/) {
    CGraphicsData* const gfx = self;
    if (gfx->views[0] != nullptr) {
        for (std::size_t group = 0; group < gfx::kGroups; ++group) {
            if (gfx->views[group] != nullptr) {
                gfx->mappings[group]->UnmapView(gfx->views[group]);
                // Read again: the mapping pointer after the call, as the original.
                gfx->mappings[group]->Close();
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

using RemovableFn = decltype(&IsPathOnRemovableDrive);
S3RE_HOOK(0x005fa750, IsPathOnRemovableDrive, RemovableFn, Original_IsPathOnRemovableDrive, IsPathOnRemovableDrive);

// Purpose: whether the graphics folder is on a removable drive or CD (the
// "detach" option then copies the mapped files into memory, so the CD can
// be taken out).
std::uint32_t __fastcall IsPathOnRemovableDrive(void* /*self*/, void* /*edx*/, const msvc6::String* path,
                                                std::uint32_t otherwise) {
    const char* const text = path->ptr;
    const char* const empty = &g_stringNullBuffer[0];
    char root[4];
    root[0] = text != nullptr ? text[0] : empty[0];
    root[1] = text != nullptr ? text[1] : empty[0];
    root[2] = text != nullptr ? text[2] : empty[0];
    root[3] = 0;
    const std::uint32_t type = KindOfDrive(root);
    const std::uint32_t result = type == kDriveRemovable || type == kDriveCdrom ? 1 : (otherwise & 0xff);
    return (type & 0xffffff00u) | result;
}

}  // namespace s3re::game
