// Looking for the game CDs' drives (the original's Dirk\DGlobals.cpp).

#include "game/framework/game_config_cd.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "system/c_library.h"
#include "system/compiler.h"
#include "system/files.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/replacements.h"

#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace s3re::game {

namespace {

constexpr char kFirstLetter = '.';
constexpr char kLastLetter = 'Z';

constexpr std::int32_t kKindVideoMain = 1;  // file kinds of the video folders
constexpr std::int32_t kKindVideoAddOn = 3;
constexpr std::int32_t kKindVideoQuota = 5;
constexpr std::uint32_t kLineInvalidVideo = 1407;  // Dirk\DGlobals.cpp

bool Accessible(const char* root, const std::string& file) {
    return FileAttributes((root + file).c_str()) != kNoAttributes;
}

}  // namespace

// Finds the drive (or the current folder, ".") on which a file of the game CD exists and returns its root, or "" when
// there is none. Tries every character from '.' to 'Z' as a drive.
std::string GameConfig_FindCDDrive(const std::string& file) {
    std::string root = texts::kCDRootTemplate.c_str();
    for (char letter = kFirstLetter; letter <= kLastLetter; ++letter) {
        root[0] = letter;
        if (Accessible(root.c_str(), file)) {
            return root;
        }
    }
    return std::string();
}

S3RE_FUNCTION(0x004137e0, GameConfig_FindCDDrive);

namespace {

std::string VideoFolder(const GameConfig& config, std::int32_t kind, const char* suffix) {
    return config.PathString(config.PathIndexForFileKind(kind)) + suffix;
}

// The add-on CD's folder (002) when the configuration says so, else 001.
const char* AddOnSuffix(const GameConfig* config) {
    const bool group61 = static_cast<std::uint8_t>(config->GfxGroup61()) != 0;
    const bool secondAddOn = !group61 && config->video_format != 0;
    return secondAddOn ? texts::kVideoFolderAddOn2.c_str() : texts::kVideoFolderAddOn1.c_str();
}

}  // namespace

S3RE_METHOD(0x00412c30, GameConfig::GetCDVideoDirectory);

// The folder (on the CD or the installation) of the videos: 0 and 1 the main game's two sets, 3 the Amazons'.
std::string GameConfig::GetCDVideoDirectory(std::int32_t which) const {
    std::string folder;
    switch (which) {
    case 0: folder = VideoFolder(*this, kKindVideoMain, AddOnSuffix(this)); break;
    case 1: folder = VideoFolder(*this, kKindVideoAddOn, AddOnSuffix(this)); break;
    case 2: break;
    case 3: folder = VideoFolder(*this, kKindVideoQuota, texts::kVideoFolderQuota.c_str()); break;
    default:
        Win32_ThrowAssertmentFailed(texts::kInvalidVideo.c_str(), texts::kDGlobalsFile.c_str(), kLineInvalidVideo);
        break;
    }
    DebugLog(texts::kGetCDVideoDirectoryLog, which, folder.c_str());
    return folder;
}

namespace {

constexpr std::uint32_t kLastPathSlot = 5;

}  // namespace

S3RE_METHOD(0x00412830, GameConfig::SetCDDrive);

// Remembers where one of the game's data sets (CD or installation folder) was found.
void GameConfig::SetCDDrive(std::int32_t which, const std::string& path) {
    DebugLog(texts::kSetCDDriveLog, which, path.c_str());
    paths[std::min(static_cast<std::uint32_t>(which), kLastPathSlot)] = path;
}

// What FindCD looks for; the negative ones are groups, of which the first CD found counts.

namespace {

constexpr std::int32_t kGroupMain = -1;     // CD 1, CD 2, the mission CD, the Amazons CD
constexpr std::int32_t kGroupAmazons = -2;  // CD 1, the Amazons CD
constexpr std::int32_t kGroupGold = -3;     // the two Gold Edition CDs
constexpr std::int32_t kCD1 = 0;
constexpr std::int32_t kCD2 = 1;
constexpr std::int32_t kMissionCD = 2;
constexpr std::int32_t kAmazonsCD = 3;
constexpr std::int32_t kGoldCD1 = 4;
constexpr std::int32_t kGoldCD2 = 5;

bool FindByValue(GameConfig* config, std::int32_t which) {
    return static_cast<std::uint8_t>(config->FindCDByValue(which)) != 0;
}

// Tries the CDs of a group in order (each only when its flag allows), sets
// *which to the first one found; the last search's result.
bool FindInGroup(GameConfig* config, std::int32_t* which, std::initializer_list<std::pair<std::int32_t, bool>> cds) {
    bool found = false;
    for (const auto& [cd, allowed] : cds) {
        if (!allowed) {
            continue;
        }
        found = FindByValue(config, cd);
        if (found) {
            *which = cd;
            break;
        }
    }
    return found;
}

}  // namespace

S3RE_METHOD(0x004131d0, GameConfig::FindCD);

// Looks for one of the game's CDs (or the first CD of a group) in the drives by its marker file and remembers where it
// is.
std::uint32_t GameConfig::FindCD(std::int32_t* which) {
    std::string file;
    std::string secondFile;
    std::string root;

    const std::int32_t value = *which;
    if (value == kGroupMain || value == kGroupAmazons || value == kGroupGold) {
        bool found = false;
        if (value == kGroupMain) {
            found = FindInGroup(
                this, which,
                {{kCD1, true}, {kCD2, true}, {kMissionCD, has_mission_cd != 0}, {kAmazonsCD, has_amazons != 0}});
        } else if (value == kGroupAmazons) {
            found = FindInGroup(this, which, {{kCD1, true}, {kAmazonsCD, has_amazons != 0}});
        } else {
            found = FindInGroup(this, which, {{kGoldCD1, true}, {kGoldCD2, true}});
        }
        return found ? 1 : 0;
    }

    switch (value) {
    case kCD1: file = texts::kMarkerCD1.c_str(); break;
    case kCD2: file = texts::kMarkerCD2.c_str(); break;
    case kMissionCD: file = texts::kMarkerMissionCD.c_str(); break;
    case kAmazonsCD:
        file = texts::kMarkerAmazonsCD.c_str();
        secondFile = texts::kMarkerPlusCD.c_str();
        break;
    case kGoldCD1: file = texts::kMarkerGoldCD1.c_str(); break;
    case kGoldCD2: file = texts::kMarkerGoldCD2.c_str(); break;
    default: break;
    }
    root = GameConfig_FindCDDrive(file);
    if (root.empty() && !secondFile.empty()) {
        root = GameConfig_FindCDDrive(secondFile);
    }
    SetCDDrive(*which, root);
    return root.empty() ? 0 : 1;
}

}  // namespace s3re::game
