// Looking for the game CD's drive (Dirk\DGlobals.cpp; console-r11).
//
// GameConfig::FindCDDrive (0x004137e0): fastcall (String* result in ECX,
//   const String* file in EDX) -> EAX = result. A root text is built from
//   the template ".\\" (0x697684: '.', '\', '\', 0) whose first character
//   runs from '.' to 'Z' (signed char compare, so also '/', the digits,
//   ':' ... '@'). For each: GetDriveTypeA(root), whose result is not used
//   (its compare jumps to the next instruction either way); then
//   _access(root + file, 0) (CRT 0x61f874; the sum built by 0x408e50, its
//   text or "" (0x6553a0) when it has no buffer, then erased and freed).
//   At the first one that exists: _access(root + file, 2) as well, whose
//   result is not used either (the test of it is overwritten before the
//   jump), and the result is the root text. None: "".
//
// GameConfig::GetCDVideoDirectory (0x00412c30): thiscall (String* result,
//   int which) ret 8 -> EAX = result. The folder of a video set: which 0
//   and 1 take the path of file kind 1 / 3 (PathIndexForFileKind 0x414050,
//   PathString 0x412b00) + "S3\\Add\\002\\" (0x697624) when the
//   configuration is not GfxGroup61 (0x413be0) and its +0x88 is set, else
//   + "S3\\Add\\001\\" (0x697618); 2 gives ""; 3 the path of kind 5 +
//   "S3Qota\\Add\\1\\Datap0_" (0x697600); anything else asserts "Invalid
//   Video" (DGlobals.cpp line 1407, ThrowAssertmentFailed 0x6119b0). Then
//   DebugLog("DGLOB: GetCDVideoDirectory %i %s", which, folder) and the
//   result is a copy of the folder (0x408cc0, whose allocator byte is the
//   low byte of the folder's stack address). The temporaries of the cases
//   0 and 1 are destroyed with the out-of-line erase (0x407b10) and
//   _Tidy(true), those of case 3 with ~string (0x401b60).

#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/string.h"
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

// Our replacements called here.
namespace s3re::msvc6 {
std::int32_t HostCrt_Access(const char* path, std::uint32_t mode);           // ../msvc6/host_crt_files.cpp
std::uint32_t String_NotEqualText(const String* self, const char* text);  // ../msvc6/string_search.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.

namespace {

using msvc6::String;

constexpr char kFirstLetter = '.';
constexpr char kLastLetter = 'Z';
constexpr std::int32_t kAccessFailed = -1;
constexpr std::uint32_t kAccessExists = 0;

constexpr std::int32_t kKindVideoMain = 1;  // file kinds of the video folders
constexpr std::int32_t kKindVideoAddOn = 3;
constexpr std::int32_t kKindVideoQuota = 5;
constexpr std::uint32_t kLineInvalidVideo = 1407;  // Dirk\DGlobals.cpp

// _access(root + file, mode); the sum is destroyed as the original does it
// (the out-of-line erase for the existence test, the inlined one for the
// write test).
bool Accessible(const char* root, const String& file) {
    return msvc6::HostCrt_Access((root + file).CStr(), kAccessExists) != kAccessFailed;
}

}  // namespace

// Purpose: finds the drive (or the current folder, ".") on which a file of
// the game CD exists and returns its root, or "" when there is none.
String GameConfig_FindCDDrive(const String& file) {
    String root = texts::kCDRootTemplate.c_str();
    for (char letter = kFirstLetter; letter <= kLastLetter; ++letter) {
        root.ptr[0] = letter;
        if (Accessible(root.CStr(), file)) {
            return root;
        }
    }
    return String();
}

S3RE_FUNCTION(0x004137e0, GameConfig_FindCDDrive);

// ---------------------------------------------------------------------------
// GameConfig::GetCDVideoDirectory
// ---------------------------------------------------------------------------

namespace {

// folder = PathString(PathIndexForFileKind(kind)) + suffix; the temporaries
// destroyed with erase + _Tidy (callErase) or ~string.
String VideoFolder(const GameConfig& config, std::int32_t kind, const char* suffix) {
    return config.PathString(config.PathIndexForFileKind(kind)) + suffix;
}

// The add-on CD's folder (002) when the configuration says so, else 001.
const char* AddOnSuffix(const GameConfig* config) {
    const bool group61 =
        static_cast<std::uint8_t>(config->GfxGroup61()) != 0;
    const bool secondAddOn = !group61 && config->video_format != 0;  // +0x88
    return secondAddOn ? texts::kVideoFolderAddOn2.c_str() : texts::kVideoFolderAddOn1.c_str();
}

}  // namespace

S3RE_METHOD(0x00412c30, GameConfig::GetCDVideoDirectory);

// Purpose: gives the folder (on the CD or the installation) that holds the
// videos of the main game, the add-on or the quota add-on.
String GameConfig::GetCDVideoDirectory(std::int32_t which) const {
    String folder;
    switch (which) {
    case 0:
        folder = VideoFolder(*this, kKindVideoMain, AddOnSuffix(this));
        break;
    case 1:
        folder = VideoFolder(*this, kKindVideoAddOn, AddOnSuffix(this));
        break;
    case 2:
        break;
    case 3:
        folder = VideoFolder(*this, kKindVideoQuota, texts::kVideoFolderQuota.c_str());
        break;
    default:
        Win32_ThrowAssertmentFailed(
            texts::kInvalidVideo.c_str(), texts::kDGlobalsFile.c_str(), kLineInvalidVideo);
        break;
    }
    DebugLog(texts::kGetCDVideoDirectoryLog, which, folder.CStr());
    return folder;
}

// ---------------------------------------------------------------------------
// GameConfig::SetCDDrive (0x00412830): thiscall (int which, const String&
// path) ret 8. DebugLog("DGLOB: SetCDDrive %i %s", which, path's text or
// ""), then paths[which] = path (assign(path, 0, npos)) for which 0..4,
// paths[5] for anything else. The original calls assign (0x401d60) for 0..2
// and has it inlined for the others (the same steps: erase when assigning
// to itself, share the buffer when its count allows, else _Grow + copy +
// _Eos); callers don't use EAX.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kLastPathSlot = 5;

}  // namespace

S3RE_METHOD(0x00412830, GameConfig::SetCDDrive);

// Purpose: remembers where one of the game's data sets (CD or
// installation folder) was found.
void GameConfig::SetCDDrive(std::int32_t which, const String& path) {
    DebugLog(texts::kSetCDDriveLog, which, path.CStr());
    paths[std::min(static_cast<std::uint32_t>(which), kLastPathSlot)] = path;
}

// ---------------------------------------------------------------------------
// GameConfig::FindCD (0x004131d0): thiscall (int* which) ret 4 -> AL (the
// callers test AL only; ours returns 0 / 1).
//   *which -1, -2, -3: a group; its CDs are tried one by one through
//   FindCDByValue (0x4131b0, which calls FindCD again with a copy) until one
//   is found, and *which becomes that CD: -1: 0, 1, 2 (only with +0x150 set),
//   3 (only with +0x158 set); -2: 0, 3 (with +0x158); -3: 4, 5. AL = the
//   last search's result (0 when +0x150 / +0x158 skip the last ones).
//   Any other value: the CD's marker file (0 "S3CD1.DAT", 1 "S3CD2.DAT", 2
//   "S3MCD1.DAT", 3 "S3QOTA1.DAT" with "S3PLUS1.DAT" as a second one, 4
//   "S3GOLD1.DAT", 5 "S3GOLD2.DAT", others none) is looked for with
//   FindCDDrive (0x4137e0); if that gives "" and there is a second file,
//   FindCDDrive again with it. SetCDDrive(*which, root) (0x412830); AL =
//   the root != "" (0x413ad0).
// ---------------------------------------------------------------------------

namespace {

constexpr std::int32_t kGroupMain = -1;    // CD 1, CD 2, the mission CD, the Amazons CD
constexpr std::int32_t kGroupAmazons = -2;  // CD 1, the Amazons CD
constexpr std::int32_t kGroupGold = -3;    // the two Gold Edition CDs
constexpr std::int32_t kCD1 = 0;
constexpr std::int32_t kCD2 = 1;
constexpr std::int32_t kMissionCD = 2;
constexpr std::int32_t kAmazonsCD = 3;
constexpr std::int32_t kGoldCD1 = 4;
constexpr std::int32_t kGoldCD2 = 5;

bool FindByValue(GameConfig* config, std::int32_t which) {
    return static_cast<std::uint8_t>(
               config->FindCDByValue(which)) != 0;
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

// Purpose: looks for one of the game's CDs (or the first CD of a group) in
// the drives and remembers where it is (the start-up and the "insert CD"
// prompt use it).
std::uint32_t GameConfig::FindCD(std::int32_t* which) {
    String file;
    String secondFile;
    String root;

    const std::int32_t value = *which;
    if (value == kGroupMain || value == kGroupAmazons || value == kGroupGold) {
        bool found = false;
        if (value == kGroupMain) {
            found = FindInGroup(this, which, {{kCD1, true}, {kCD2, true}, {kMissionCD, has_mission_cd != 0},
                                              {kAmazonsCD, has_amazons != 0}});
        } else if (value == kGroupAmazons) {
            found = FindInGroup(this, which, {{kCD1, true}, {kAmazonsCD, has_amazons != 0}});
        } else {
            found = FindInGroup(this, which, {{kGoldCD1, true}, {kGoldCD2, true}});
        }
        // 0x4132b8 / 0x413353 / 0x4133e4: the strings with the out-of-line erase.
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
    if (root.len == 0 && secondFile.len != 0) {
        root = GameConfig_FindCDDrive(secondFile);
    }
    SetCDDrive(*which, root);
    return root.len != 0 ? 1 : 0;
}

}  // namespace s3re::game
