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
//   jump), and the result is the root text. None: "". The result string's
//   allocator byte is the character reached ('[' after the loop), the
//   temporaries get the same byte (the second copy of the root text an
//   uninitialized one in the original; temporaries' allocator bytes never
//   leave the function).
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
//   _Tidy(true), those of case 3 with ~string (0x401b60). The folder's
//   allocator byte is an uninitialized local in the original, 0 in ours (it
//   never leaves the function).

#include "game/framework/exception_strings.h"
#include "msvc6/allocator_byte.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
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

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __cdecl HostCrt_Access(const char* path, std::uint32_t mode);           // ../msvc6/host_crt_files.cpp
std::uint32_t __fastcall String_NotEqualText(const String* self, const char* text);  // ../msvc6/string_search.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::int32_t __fastcall GameConfig_PathIndexForFileKind(const GameConfig*, void*,
                                                        std::int32_t kind);  // framework/game_config.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kAccess = 0x0061f874;            // CRT _access(path, mode)

constexpr char kFirstLetter = '.';
constexpr char kLastLetter = 'Z';
constexpr std::int32_t kAccessFailed = -1;
constexpr std::uint32_t kAccessExists = 0;
constexpr std::uint32_t kAccessWrite = 2;

constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;
constexpr std::uintptr_t kDebugLog = 0x00428720;

constexpr std::int32_t kKindVideoMain = 1;  // file kinds of the video folders
constexpr std::int32_t kKindVideoAddOn = 3;
constexpr std::int32_t kKindVideoQuota = 5;
constexpr std::uint32_t kLineInvalidVideo = 1407;  // Dirk\DGlobals.cpp
constexpr std::uint32_t kStringNposLiteral = 0xFFFFFFFFu;
constexpr std::uintptr_t kFolderBelowReturnAddress = 0xc0;  // GetCDVideoDirectory's folder (esp+0x10 in its frame)

const char* TextOf(const String& s) {
    return s.ptr != nullptr ? s.ptr : g_stringNullBuffer.get();
}

// _access(root + file, mode); the sum is destroyed as the original does it
// (the out-of-line erase for the existence test, the inlined one for the
// write test).
std::int32_t AccessJoined(const char* root, const String* file, std::uint32_t mode, bool callErase) {
    String path;
    msvc6::Join(&path, root, file);
    const std::int32_t result = S3RE_CALL(kAccess, msvc6::HostCrt_Access)(TextOf(path), mode);
    if (callErase) {
        framework::CallEraseAndFree(&path);
    } else {
        framework::EraseAndFree(&path);
    }
    return result;
}

}  // namespace

String* __fastcall GameConfig_FindCDDrive(String* result, const String* file);
using FindCDDriveFn = decltype(&GameConfig_FindCDDrive);

S3RE_HOOK(0x004137e0, GameConfig_FindCDDrive, FindCDDriveFn, Original_GameConfig_FindCDDrive, GameConfig_FindCDDrive);

// Purpose: finds the drive (or the current folder, ".") on which a file of
// the game CD exists and returns its root, or "" when there is none.
String* __fastcall GameConfig_FindCDDrive(String* result, const String* file) {
    char root[4];
    std::memcpy(root, texts::kCDRootTemplate.c_str(), sizeof(root));
    char letter = kFirstLetter;
    bool found = false;
    for (; letter <= kLastLetter; ++letter) {
        root[0] = letter;
        KindOfDrive(root);  // result not used (see the header)
        if (AccessJoined(root, file, kAccessExists, true) != kAccessFailed) {
            AccessJoined(root, file, kAccessWrite, false);  // result not used
            found = true;
            break;
        }
    }
    const auto allocator = static_cast<std::uint8_t>(letter);
    framework::MakeEmpty(result, allocator);
    if (found) {
        framework::AssignThroughConstructors(result, root, &allocator);
    } else {
        framework::AssignThroughAssigns(result, texts::kEmpty.c_str(), allocator);
    }
    return result;
}

// ---------------------------------------------------------------------------
// GameConfig::GetCDVideoDirectory
// ---------------------------------------------------------------------------

namespace {

using PathIndexFn = std::int32_t(__fastcall*)(const GameConfig* self, void* edx, std::int32_t kind);
using AssertFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line);

// folder = PathString(PathIndexForFileKind(kind)) + suffix; the temporaries
// destroyed with erase + _Tidy (callErase) or ~string.
void AssignPathPlus(const GameConfig* config, String* folder, std::int32_t kind, const char* suffix,
                    bool callErase) {
    const std::int32_t index =
        config->PathIndexForFileKind(kind);
    String path;
    config->PathString(&path, index);
    String joined;
    msvc6::String_ConcatChars(&joined, &path, suffix);
    msvc6::String_AssignSubstr(folder, nullptr, &joined, 0, msvc6::detail::Npos());
    if (callErase) {
        framework::CallEraseAndFree(&joined);
        framework::CallEraseAndFree(&path);
    } else {
        msvc6::String_Destroy(&joined, nullptr);
        msvc6::String_Destroy(&path, nullptr);
    }
}

// The add-on CD's folder (002) when the configuration says so, else 001.
const char* AddOnSuffix(const GameConfig* config) {
    const bool group61 =
        static_cast<std::uint8_t>(config->GfxGroup61()) != 0;
    const bool secondAddOn = !group61 && config->video_format != 0;  // +0x88
    return secondAddOn ? texts::kVideoFolderAddOn2.c_str() : texts::kVideoFolderAddOn1.c_str();
}

}  // namespace

String* __fastcall GameConfig_GetCDVideoDirectory(const GameConfig* self, void* edx, String* result,
                                                   std::int32_t which);
using GetCDVideoDirectoryFn = decltype(&GameConfig_GetCDVideoDirectory);

S3RE_HOOK(0x00412c30, GameConfig_GetCDVideoDirectory, GetCDVideoDirectoryFn, Original_GameConfig_GetCDVideoDirectory,
          GameConfig_GetCDVideoDirectory);

// Purpose: gives the folder (on the CD or the installation) that holds the
// videos of the main game, the add-on or the quota add-on.
String* __fastcall GameConfig_GetCDVideoDirectory(const GameConfig* self, void*, String* result, std::int32_t which) {
    const std::uint8_t allocator = 0;
    String folder;
    msvc6::String_Default(&folder, nullptr, &allocator);
    switch (static_cast<std::uint32_t>(which)) {
    case 0:
        AssignPathPlus(self, &folder, kKindVideoMain, AddOnSuffix(self), true);
        break;
    case 1:
        AssignPathPlus(self, &folder, kKindVideoAddOn, AddOnSuffix(self), true);
        break;
    case 2:
        break;
    case 3:
        AssignPathPlus(self, &folder, kKindVideoQuota, texts::kVideoFolderQuota.c_str(), false);
        break;
    default:
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
            texts::kInvalidVideo.c_str(), texts::kDGlobalsFile.c_str(), kLineInvalidVideo);
        break;
    }
    const char* text = folder.ptr != nullptr ? folder.ptr : g_stringNullBuffer.get();
    GameDebugLog(texts::kGetCDVideoDirectoryLog, which, text);
    // The copy constructor with the default allocator (0x408cc0) takes the
    // low byte of the folder's address as the result's allocator byte; the
    // original's folder lies 0xc0 bytes below its return address slot, so
    // that byte is reproduced from ours (deterministic: the same caller
    // gives the same stack).
    const auto copyAllocator = msvc6::AllocatorByteFrom(static_cast<const char*>(S3RE_RETURN_ADDRESS_SLOT()) - kFolderBelowReturnAddress);
    msvc6::String_FromSubstr(result, nullptr, &folder, 0, kStringNposLiteral, &copyAllocator);
    msvc6::String_Destroy(&folder, nullptr);
    return result;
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

String* __fastcall GameConfig_SetCDDrive(GameConfig* self, void* edx, std::int32_t which, const String* path);
using SetCDDriveFn = decltype(&GameConfig_SetCDDrive);

S3RE_HOOK(0x00412830, GameConfig_SetCDDrive, SetCDDriveFn, Original_GameConfig_SetCDDrive, GameConfig_SetCDDrive);

// Purpose: remembers where one of the game's data sets (CD or
// installation folder) was found.
String* __fastcall GameConfig_SetCDDrive(GameConfig* self, void*, std::int32_t which, const String* path) {
    const char* text = path->ptr != nullptr ? path->ptr : g_stringNullBuffer.get();
    GameDebugLog(texts::kSetCDDriveLog, which, text);
    const std::uint32_t slot = static_cast<std::uint32_t>(which) < kLastPathSlot ? static_cast<std::uint32_t>(which)
                                                                                 : kLastPathSlot;
    return msvc6::String_AssignSubstr(&self->paths[slot], nullptr, path, 0, msvc6::detail::Npos());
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
// The three strings' allocator bytes: the first two get the low byte of the
// `which` pointer (the compiler used its stack slot for them), the root an
// uninitialized local (0 in ours; none of them leaves the function).
// ---------------------------------------------------------------------------

namespace {

constexpr std::uintptr_t kFindCDDrive = 0x004137e0;
constexpr std::uintptr_t kSetCDDrive = 0x00412830;
constexpr std::uintptr_t kNotEqualText = 0x00413ad0;  // operator!=(const string&, const char*)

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

bool NotEmptyText(const String* s) {
    return static_cast<std::uint8_t>(
               S3RE_CALL(kNotEqualText, msvc6::String_NotEqualText)(s, texts::kEmpty.c_str())) != 0;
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

// target = string(text) through a temporary (0x407a50, the allocator byte
// at `allocator`), assign (0x401d60) and _Tidy(true).
void AssignFromText(String* target, const char* text, const std::uint8_t* allocator) {
    String temporary;
    msvc6::String_FromText(&temporary, nullptr, text, allocator);
    msvc6::String_AssignSubstr(target, nullptr, &temporary, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&temporary, nullptr, 1);
}

}  // namespace

std::uint32_t __fastcall GameConfig_FindCD(GameConfig* self, void* edx, std::int32_t* which);
using FindCDFn = decltype(&GameConfig_FindCD);

S3RE_HOOK(0x004131d0, GameConfig_FindCD, FindCDFn, Original_GameConfig_FindCD, GameConfig_FindCD);

// Purpose: looks for one of the game's CDs (or the first CD of a group) in
// the drives and remembers where it is (the start-up and the "insert CD"
// prompt use it).
std::uint32_t __fastcall GameConfig_FindCD(GameConfig* self, void*, std::int32_t* which) {
    const auto pointerByte = msvc6::AllocatorByteFrom(which);
    String file;
    framework::MakeEmpty(&file, pointerByte);
    String secondFile;
    framework::MakeEmpty(&secondFile, pointerByte);
    const std::uint8_t rootAllocator = 0;
    String root;
    msvc6::String_Default(&root, nullptr, &rootAllocator);

    const std::int32_t value = *which;
    if (value == kGroupMain || value == kGroupAmazons || value == kGroupGold) {
        bool found = false;
        if (value == kGroupMain) {
            found = FindInGroup(self, which, {{kCD1, true}, {kCD2, true}, {kMissionCD, self->has_mission_cd != 0},
                                              {kAmazonsCD, self->has_amazons != 0}});
        } else if (value == kGroupAmazons) {
            found = FindInGroup(self, which, {{kCD1, true}, {kAmazonsCD, self->has_amazons != 0}});
        } else {
            found = FindInGroup(self, which, {{kGoldCD1, true}, {kGoldCD2, true}});
        }
        // 0x4132b8 / 0x413353 / 0x4133e4: the strings with the out-of-line erase.
        framework::CallEraseAndFree(&root);
        framework::CallEraseAndFree(&secondFile);
        framework::CallEraseAndFree(&file);
        return found ? 1 : 0;
    }

    switch (value) {
    case kCD1: AssignFromText(&file, texts::kMarkerCD1.c_str(), &pointerByte); break;
    case kCD2: AssignFromText(&file, texts::kMarkerCD2.c_str(), &pointerByte); break;
    case kMissionCD: AssignFromText(&file, texts::kMarkerMissionCD.c_str(), &pointerByte); break;
    case kAmazonsCD:
        AssignFromText(&file, texts::kMarkerAmazonsCD.c_str(), &pointerByte);
        AssignFromText(&secondFile, texts::kMarkerPlusCD.c_str(), &pointerByte);
        break;
    case kGoldCD1: AssignFromText(&file, texts::kMarkerGoldCD1.c_str(), &pointerByte); break;
    case kGoldCD2: AssignFromText(&file, texts::kMarkerGoldCD2.c_str(), &pointerByte); break;
    default: break;
    }
    {
        String found;
        S3RE_CALL(kFindCDDrive, GameConfig_FindCDDrive)(&found, &file);
        msvc6::String_AssignSubstr(&root, nullptr, &found, 0, msvc6::detail::Npos());
        framework::CallEraseAndFree(&found);
    }
    const bool rootEmpty = root.CompareText(texts::kEmpty.c_str()) == 0;
    if (rootEmpty && NotEmptyText(&secondFile)) {
        String found;
        S3RE_CALL(kFindCDDrive, GameConfig_FindCDDrive)(&found, &secondFile);
        msvc6::String_AssignSubstr(&root, nullptr, &found, 0, msvc6::detail::Npos());
        msvc6::String_Destroy(&found, nullptr);
    }
    self->SetCDDrive(*which, &root);
    const bool result = NotEmptyText(&root);
    msvc6::String_Destroy(&root, nullptr);
    msvc6::String_Destroy(&secondFile, nullptr);
    msvc6::String_Destroy(&file, nullptr);
    return result ? 1 : 0;
}

}  // namespace s3re::game
