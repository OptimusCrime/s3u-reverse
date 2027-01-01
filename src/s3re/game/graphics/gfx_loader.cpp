// Loading the graphics: the folder search, mapping every GFX file and finding its tables, and copying the files into
// memory so that the CD can be taken out. Formats: re/graphics_formats.md.

#include "game/framework/win32_detach.h"
#include "game/framework/win32_mapping.h"
#include "game/framework/win32_throwers.h"
#include "game/graphics/gfx_files.h"
#include "game/graphics/gfx_spans.h"
#include "game/strings.h"
#include "containers/vector.h"
#include "game/framework/virtuals.h"
#include "game/call.h"
#include "msvc6/format.h"
#include "system/files.h"
#include "system/memory.h"
#include "system/program.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/file_view.h"
#include "game/framework/exceptions.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <string>
#include <utility>
#include <memory>

namespace s3re::msvc6 {}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using gfx::CGraphicsData;

// The colour masks of the two 16-bit pixel formats (blue is the same).
constexpr std::uint32_t kRed565 = 0xf800, kGreen565 = 0x7e0;
constexpr std::uint32_t kRed555 = 0x7c00, kGreen555 = 0x3e0;
constexpr std::uint32_t kBlueMask = 0x1f;

constexpr std::uint32_t kPathBuffer = 0x400;       // the folder buffers (MAX_PATH would do)
constexpr std::uint32_t kBadHeaderMagic = 0x1404;  // "Falsche Gfx-Datei" (wrong graphics file)

// Source lines (Dirk\graphicsdata.cpp).
constexpr std::uint32_t kLineSaveDirectory = 309;
constexpr std::uint32_t kLineRestoreDirectory = 317;
constexpr std::uint32_t kLineFoundDirectory = 334;
constexpr std::uint32_t kLineFindClose = 338;
constexpr std::uint32_t kLineBadHeader = 476;
constexpr std::uint32_t kLinePixelFormat = 585;
constexpr std::uint32_t kLineDetach = 691;

// Open's detach modes (third argument).
constexpr std::uint32_t kDetachAlways = 2;
constexpr std::uint32_t kDetachIfRemovable = 3;

// Win32::CFile::Open's arguments in Open.
constexpr std::uint32_t kFileFlags = kFileNormal | kFileSequentialRead;

// The header fields of a GFX file (re/graphics_formats.md).
struct GfxFileHeader {
    std::uint32_t magic;  // +0x00
    std::uint8_t unk04[0x30];
    std::uint32_t textTable;          // +0x34
    std::uint32_t landscapeTable;     // +0x38
    std::uint32_t guiTable;           // +0x3c
    std::uint32_t animationTable;     // +0x40
    std::uint32_t colorIndexedTable;  // +0x44
    std::uint32_t shadowTable;        // +0x48
    std::uint32_t sequenceTable;      // +0x4c
    std::uint32_t paletteTable;       // +0x50
};
static_assert(offsetof(GfxFileHeader, textTable) == 0x34);
static_assert(offsetof(GfxFileHeader, paletteTable) == 0x50);

// VERIFY failed in graphicsdata.cpp: ThrowWin32Error with an empty
// message.
void ThrowWin32Error(const char* expression, std::uint32_t line) {
    std::string message;
    const std::uint32_t error = LastSystemError();
    Win32_ThrowWin32Error(expression, texts::kGraphicsDataFile, static_cast<std::int32_t>(line),
                          static_cast<std::uint32_t>(error), &message);
}

// ---- FindDirectoryContainingFile's try block ----

// The try block: restore the saved directory, VERIFY'd.
void RestoreSavedDirectory(const char* saved) {
    if (SetWorkingFolder(saved) == 0) {
        ThrowWin32Error(texts::kBResult, kLineRestoreDirectory);
    }
}

void RestoreSavedDirectoryGuarded(const char* saved) {
    try {
        RestoreSavedDirectory(saved);
    } catch (framework::CHResult* exception) {
        const std::unique_ptr<framework::CHResult> owned(exception);
    }
}

[[noreturn]] void ThrowFileNotFound(const char* name) { throw new framework::CFileNotFound(name); }

// ---- Open's strings ----

// The group names, by group (null: no group; "" then).
const char* GroupNameText(std::size_t group) {
    // The literals sit 4 bytes apart in S3.EXE, from "61" up to "00".
    static const std::uint8_t kGroups[] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14,
                                           15, 16, 17, 20, 21, 22, 23, 24, 25, 26, 27, 30, 31, 32, 33,
                                           34, 35, 36, 37, 40, 41, 42, 43, 44, 45, 46, 47, 48, 60, 61};
    constexpr std::size_t kCount = sizeof(kGroups);
    static_assert(kCount == kGfxGroupNameCount);
    for (std::size_t i = 0; i < kCount; ++i) {
        if (kGroups[i] == group) {
            return g_gfxGroupNames[kCount - 1 - i];
        }
    }
    return nullptr;
}

// file = "siedler3_" + group + "." + format + ".dat".
std::string GroupFileName(const std::string& group, const std::string& format) {
    return texts::kSiedler3Prefix.c_str() + group + texts::kFullStop.c_str() + format + texts::kDatExtension.c_str();
}

}  // namespace

S3RE_METHOD(0x005f67c0, gfx::CGraphicsData::CGraphicsData);

gfx::CGraphicsData::CGraphicsData() {
    languageCount = 0;
    language = 0;
    for (std::size_t group = 0; group < gfx::kGroups; ++group) {
        views[group] = nullptr;
    }
}

S3RE_METHOD(0x005f68b0, gfx::CGraphicsData::~CGraphicsData);

// Destructor of the graphics data: unmaps the files.
gfx::CGraphicsData::~CGraphicsData() noexcept(false) {
    if (views[0] != nullptr) {
        Close();
    }
}

S3RE_METHOD(0x005f6a10, gfx::CGraphicsData::FindDirectoryContainingFile);

// Finds the folder (of a list of candidates) that holds a graphics file: the game can run from the install folder or
// the CD.
std::string gfx::CGraphicsData::FindDirectoryContainingFile(containers::Vector<std::string>& folders,
                                                            const std::string* file) {
    std::string found;
    char saved[kPathBuffer];
    if (WorkingFolder(kPathBuffer, saved) == 0) {
        ThrowWin32Error(texts::kDwResultNotZero, kLineSaveDirectory);
    }
    std::uint32_t index = 0;
    do {
        RestoreSavedDirectoryGuarded(saved);
        if (SetWorkingFolder(folders.At(static_cast<std::int32_t>(index)).c_str()) != 0) {
            FoundFile data;
            void* const search = FindFirst(file->c_str(), &data);
            if (search != NoFile()) {
                char current[kPathBuffer];
                if (WorkingFolder(kPathBuffer, current) == 0) {
                    ThrowWin32Error(texts::kDwResultNotZero, kLineFoundDirectory);
                }
                found = current;
                if (FindEnd(search) == 0) {
                    ThrowWin32Error(texts::kBResult, kLineFindClose);
                }
            }
        }
        ++index;
    } while (index < folders.size() && found.empty());
    SetWorkingFolder(saved);
    if (found.empty()) {
        ThrowFileNotFound(file->c_str());
    }
    return found + '\\';
}

S3RE_METHOD(0x005fa7c0, gfx::CGraphicsData::DetachFromMedium);

// When the graphics come from a CD (or removable drive), copies all mapped files into memory so the CD can be taken
// out.
void gfx::CGraphicsData::DetachFromMedium(std::uint32_t otherwise) {
    CGraphicsData* const gfx = this;
    const std::uint32_t removable = IsPathOnRemovableDrive(this, &gfx->name, otherwise);
    if ((removable & 0xff) == 0) {
        return;
    }
    DebugLog(texts::kGfxDetaching);
    for (std::size_t group = 0; group < gfx::kGroups; ++group) {
        if (gfx->views[group] == nullptr) {
            continue;
        }
        const std::int32_t result =
            static_cast<std::int32_t>(Win32_DetachMemory(gfx->views[group], gfx->fileSizes[group]));
        if (result < 0) {
            std::string message;
            Win32_ThrowHResult(texts::kErrorCheck, texts::kGraphicsDataFile, kLineDetach,
                               static_cast<std::uint32_t>(result), &message);
        }
    }
}

S3RE_METHOD(0x005f6fd0, gfx::CGraphicsData::Open);

// Loads the graphics: finds the GFX folder, maps every graphics file of the screen's pixel format into memory and
// records where its tables are.
void gfx::CGraphicsData::Open(const void* format, const std::string* basePath, std::uint32_t detachMode,
                              std::uint32_t groupSet) {
    CGraphicsData* const gfx = this;

    // The searched file name and the 70 group names.
    std::string file;
    std::string names[gfx::kGroups];
    for (std::size_t group = 0; group < gfx::kGroups; ++group) {
        names[group] = OrEmpty(GroupNameText(group));
    }
    containers::Vector<std::string> folders;

    // The installed content: groups left out by groupSet and g_config.
    constexpr std::size_t kGroupExtra = 60;
    constexpr std::size_t kGroupAddOn = 61;
    constexpr std::size_t kGroupsRace4 = 40;
    if (groupSet == 0 || groupSet == 1 || groupSet == 3) {
        names[kGroupExtra] = texts::kEmpty;
    }
    if (groupSet != 3 && groupSet != 4 && groupSet != 1) {
        for (std::size_t group = kGroupsRace4; group < kGroupsRace4 + 10; ++group) {
            names[group] = texts::kEmpty;
        }
    }
    if (g_config->gfx_group61 == 0) {
        names[kGroupAddOn] = texts::kEmpty;
    }

    // The pixel format and its name (the R, G and B masks in hex).
    std::memcpy(&gfx->pixelFormat, format, sizeof(gfx->pixelFormat));
    const std::string formatName = msvc6::HexText(gfx->pixelFormat.red_mask) +
                                   msvc6::HexText(gfx->pixelFormat.green_mask) +
                                   msvc6::HexText(gfx->pixelFormat.blue_mask);

    // The file to search for: group 0's.
    file = GroupFileName(names[0], formatName);

    // The folders to look in.
    {
        std::string folder = texts::kFullStop.c_str();
        folders.Append(folder);
        folder = *basePath + texts::kGfxFolder.c_str();
        folders.Append(folder);
        folder = texts::kDotGfxFolder.c_str();
        folders.Append(folder);
        folders.Append(*basePath);
        folder = *basePath + texts::kParentFolder.c_str();
        folders.Append(folder);
    }
    {
        gfx->name = FindDirectoryContainingFile(folders, &file);
    }

    bool detach = false;
    if (detachMode == kDetachAlways) {
        detach = true;
    } else if (detachMode == kDetachIfRemovable) {
        detach = (IsPathOnRemovableDrive(this, &gfx->name, 0) & 0xff) != 0;
    }
    if (detach) {
        DebugLog(texts::kGfxPreparingDetach);
    }

    // Map every group.
    for (std::int32_t group = 0; group < static_cast<std::int32_t>(gfx::kGroups); ++group) {
        if (names[group].empty()) {
            continue;
        }
        auto fileObject = std::make_unique<framework::CFile>();
        file = GroupFileName(names[group], formatName);
        std::string path = gfx->name + file;
        Win32_CFile_Open(fileObject.get(), path.c_str(), static_cast<std::uint32_t>(kFileReadAccess),
                         static_cast<std::uint32_t>(kFileShareRead), nullptr,
                         static_cast<std::uint32_t>(kFileOpenExisting), kFileFlags, nullptr);
        gfx->fileSizes[group] = Win32_CFile_GetSize(fileObject.get(), nullptr);
        gfx->mappings[group].Create(std::move(fileObject), nullptr, detach ? kPagePrivateCopy : kPageReadOnly, 0, 0,
                                    nullptr);
        std::uint8_t* const view =
            gfx->mappings[group].MapView(static_cast<std::uint32_t>(detach ? kViewPrivateCopy : kViewRead), 0, 0, 0);
        gfx->views[group] = view;
        const auto* const header = AtFileOffset<GfxFileHeader>(view, 0);
        if (header->magic == kBadHeaderMagic) {
            DebugLog(texts::kWrongGfxFile, group);
            Win32_ThrowAssertmentFailed(texts::kGfxHeaderAssert, texts::kGraphicsDataFile, kLineBadHeader);
        }
        // The tables, in the original's order (each adds the view read again).
        gfx->textTables[group] = AtFileOffset<gfx::TextTable>(gfx->views[group], header->textTable);
        gfx->animationTables[group] = AtFileOffset<gfx::OffsetTable>(gfx->views[group], header->animationTable);
        gfx->colorIndexedTables[group] = AtFileOffset<gfx::OffsetTable>(gfx->views[group], header->colorIndexedTable);
        gfx->shadowTables[group] = AtFileOffset<gfx::OffsetTable>(gfx->views[group], header->shadowTable);
        gfx->paletteTables[group] = AtFileOffset<gfx::PaletteTable>(gfx->views[group], header->paletteTable);
        gfx->guiImageTables[group] = AtFileOffset<gfx::OffsetTable>(gfx->views[group], header->guiTable);
        gfx->landscapeTextureTables[group] = AtFileOffset<gfx::OffsetTable>(gfx->views[group], header->landscapeTable);
        gfx->sequenceTables[group] = AtFileOffset<gfx::SequenceTable>(gfx->views[group], header->sequenceTable);
        const std::uint16_t languages = gfx->textTables[group]->languages;
        if (languages != 0 && gfx->languageCount == 0) {
            gfx->languageCount = languages;
        }
    }

    // The shading masks of the pixel format.
    if (gfx->pixelFormat.red_mask == kRed565 && gfx->pixelFormat.green_mask == kGreen565 &&
        gfx->pixelFormat.blue_mask == kBlueMask) {
        g_shadeMasks->pixel[0] = 0x7bef;
        g_shadeMasks->pixel[1] = 0x39e7;
        g_shadeMasks->pixel[2] = 0x18e3;
        g_shadeMasks->pixel[3] = 0x861;
        g_shadeMasks->pixel[4] = 0x20;
        g_shadeMasks->pair[0] = 0x7bef7bef;
        g_shadeMasks->pair[1] = 0x39e739e7;
        g_shadeMasks->pair[2] = 0x18e318e3;
        g_shadeMasks->pair[3] = 0x8610861;
        g_shadeMasks->pair[4] = 0x200020;
        g_shadeMasks->shadow[0] = 0x7bef7bef;
        g_shadeMasks->shadow[1] = 0x7bef7bef;
    } else if (gfx->pixelFormat.red_mask == kRed555 && gfx->pixelFormat.green_mask == kGreen555 &&
               gfx->pixelFormat.blue_mask == kBlueMask) {
        g_shadeMasks->pixel[0] = 0x3def;
        g_shadeMasks->pixel[1] = 0x1ce7;
        g_shadeMasks->pixel[2] = 0xc63;
        g_shadeMasks->pixel[3] = 0x421;
        g_shadeMasks->pixel[4] = 0;
        g_shadeMasks->pair[0] = 0x3def3def;
        g_shadeMasks->pair[1] = 0x1ce71ce7;
        g_shadeMasks->pair[2] = 0xc630c63;
        g_shadeMasks->pair[3] = 0x4210421;
        g_shadeMasks->pair[4] = 0;
        g_shadeMasks->shadow[0] = 0x3def3def;
        g_shadeMasks->shadow[1] = 0x3def3def;
    } else {
        Win32_ThrowAssertmentFailed(texts::kGfxPixelFormatAssert, texts::kGraphicsDataFile, kLinePixelFormat);
    }
    SetShadowSpan(g_shadeMasks->pixel[0], g_shadeMasks->pair[0], g_shadeMasks->shadow[0], g_shadeMasks->shadow[1], 0);

    // The locals' destructors, in the original's order.
}

}  // namespace s3re::game
