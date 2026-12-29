// Menus::priv::CGameSetupDialog::Validate (0x0048abd0; Dirk\netdialogs.cpp,
// b3-part7). thiscall, no arguments; AL = the settings may be used. Only
// caller OnOk 0x488300 (tests AL).
//
//   ReadControls 0x488ac0 first; ok = 1. Each failed check shows a game
//   text in a message box (inline_message_kit.h ShowTextMessage:
//   TextAddress (id, -1) on +0xc8, ShowMessageBox (&message, 1) on +0xc0,
//   the text's temporary and its copy constructed (0x407a50, 0x4078a0),
//   erase and _Tidy(true)) and clears ok:
//   - byte +0x31e1 set and +0x31e0 clear: 0x9016f (the map needs
//     Settlers III);
//   - dwords +0x31b8 and +0x32c8 both 0: 0x90095 (no team setups);
//   - the game name (string +0x3240) equal to "" (compare 0x40a0e0) or to
//     the text 0x90035 (compare 0x40a0e0; without that text compare(0,
//     size, "", 0) 0x40a140): 0x9002b;
//   - sumA = the sum of the int vector +0x31e8 (data +0x31f0, length
//     +0x31fc; each index through IndexCheck 0x428ee0, the length re-read)
//     greater than +0x31c0 (signed): 0x9002a and return 0 at once.
//   Then nothing more unless ok. sumB = the same sum over +0x3204 (length
//   +0x3218); byte +0x31b7 set and sumB != sumA - 1: ThrowAssertmentFailed
//   ("Falsche Computerzahl", netdialogs.cpp, 3764) 0x6119b0.
//   Ladder rules (byte +0x31c4 set and +0x31b7 clear) unless the map folder
//   (string +0x3220) equals the saved-game folder "Save\Multi" (0x7a9658,
//   compare 0x40a140 against its buffer, the null buffer 0x6553a0 without
//   one):
//   - folder + "\" + file (string +0x3230; 0x401c70, 0x4077f0) != "\Random"
//     (the two temporaries erased and _Tidy(true)): built again (the
//     temporaries' places swapped) and CheckMapChecksum 0x45dff0 (that
//     path, CMapFile::GetChecksum 0x4a6a30 on +0x31b0, kind 1) fails:
//     0x90134;
//   - else the first of: length A != 2: 0x90135; A[0] != A[1]: 0x90136;
//     B[0] + B[1] != 0: 0x90137; byte +0x31c5 set and A[0] < 2: 0x90153;
//     byte +0x31e2 set: 0x90167. (These five messages start with the
//     string(allocator) constructor 0x407880 instead of the inline
//     _Tidy(false): the same effect.) Element pointers are taken before
//     the second IndexCheck and read after it, as in the original.
//   Economic War (byte +0x31e2 set, +0x31b7 clear): if ok and length A ==
//   2, A[0] == A[1], B[0] + B[1] == 0 and byte +0x31c4 clear: nothing;
//   otherwise ok = 0 and the text 0x9016a in a message box (string(text,
//   -1) 0x401a10, ~string 0x401b60).
// EAX above AL is not reproduced (it is whatever the last callee left in
// the original; the only caller tests AL). The strings' allocator bytes
// are uninitialized frame bytes in the original (one copy's is the ok
// byte); they stay in the frame, ours 0.

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "watcom/ptr_vector.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/map_checksum_check.cpp
std::uint32_t __fastcall CheckMapChecksum(void*, void*, const msvc6::String* mapName, std::uint32_t checksum,
                                          std::uint32_t kind);
}  // namespace s3re::game::ui

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
String* __fastcall String_FromChars(String* self, void*, const char* s, std::uint32_t n);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_file.cpp
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// graphics/graphics_helpers.cpp
const char* __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/game_setup_read_controls.cpp

namespace {

using namespace ui::dialog;
namespace msg = ui::message;
using msvc6::String;
using watcom::VectorBase;

S3RE_CODE_CONSTANT std::uintptr_t kCheckMapChecksum = S3RE_CODE(0x0045dff0, CheckMapChecksum); // CheckMapChecksum (ours)
constexpr std::uintptr_t kThrowAssert = 0x006119b0;      // Win32::ThrowAssertmentFailed (fastcall)

constexpr std::uint32_t kTextMapNeedsS3 = 0x9016f;     // raw-ok: text ids
constexpr std::uint32_t kTextNoTeamSetups = 0x90095;   // raw-ok
constexpr std::uint32_t kTextDefaultName = 0x90035;    // raw-ok
constexpr std::uint32_t kTextNoGameName = 0x9002b;     // raw-ok
constexpr std::uint32_t kTextTooManyPlayers = 0x9002a; // raw-ok
constexpr std::uint32_t kTextLadderMap = 0x90134;      // raw-ok
constexpr std::uint32_t kTextLadderTeams = 0x90135;    // raw-ok
constexpr std::uint32_t kTextLadderEven = 0x90136;     // raw-ok
constexpr std::uint32_t kTextLadderNoAi = 0x90137;     // raw-ok
constexpr std::uint32_t kTextLadderTwo = 0x90153;      // raw-ok
constexpr std::uint32_t kTextLadderNoEcoWar = 0x90167; // raw-ok
constexpr std::uint32_t kTextEconomicWar = 0x9016a;    // raw-ok

constexpr std::int32_t kComputerCountLine = 3764;
constexpr std::uint32_t kLadderTeamCount = 2;
constexpr std::int32_t kLadderMinimumPerTeam = 2;
constexpr std::uint32_t kKnownMapKind = 1;   // CheckMapChecksum's kind: the known maps
constexpr std::uint32_t kAllText = 0xffffffffu;

// &data[IndexCheck(i)] (the data pointer read after the check).
std::int32_t* Element(watcom::PtrVector& v, std::int32_t i) {
    const std::uint32_t index = v.Index(i);
    return static_cast<std::int32_t*>(v.data) + index;
}

std::int32_t Sum(watcom::PtrVector& v) {
    std::int32_t sum = 0;
    for (std::uint32_t i = 0; i < v.length; ++i) {
        sum += *Element(v, static_cast<std::int32_t>(i));
    }
    return sum;
}

void Show(CGameSetupDialog* self, std::uint32_t textId) {
    msg::MessageForm form;
    form.held = msg::HeldBy::kConstruct;
    form.copy = msg::CopyBy::kConstruct;
    msg::ShowTextMessage(self->graphics, self->draw_thread, textId, msg::kAnyRace, 0, form);
}

std::int32_t CompareChars(const String& s, const char* text, std::uint32_t count) {
    return static_cast<std::int32_t>(s.CompareChars(0u, s.len, text, count));
}

bool HasNoGameName(CGameSetupDialog* self) {
    const String& name = self->game_name;
    if (name.CompareText(texts::kEmpty.c_str()) == 0) {
        return true;
    }
    const char* defaultName =
        self->graphics->TextAddress(kTextDefaultName, msg::kAnyRace);
    if (defaultName != nullptr) {
        return name.CompareText(defaultName) == 0;
    }
    return CompareChars(name, texts::kEmpty.c_str(), 0) == 0;
}

void EraseAndTidy(String* s) {
    msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(s, nullptr, 1);
}

// path = folder + "\" + file into `path` (its first part in `head`).
String* BuildPath(CGameSetupDialog* self, String* head, String* path) {
    String* left =
        msvc6::Join(head, &self->map_folder, texts::kBackslash.c_str());
    return msvc6::Join(path, left, &self->map_name);
}

// The chosen map is not the random map and not a known ladder map.
bool LadderMapRejected(CGameSetupDialog* self) {
    String first{};  // zeroed: freed safely if a concatenation throws before it is built
    String second{};
    bool notRandom = false;
    S3RE_TRY {
        String* path = BuildPath(self, &second, &first);
        S3RE_TRY {
            notRandom =
                path->CompareText(texts::kRandomMapPath.c_str()) != 0;
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                msg::TidyFree(&first);
            }
        } S3RE_END;
        EraseAndTidy(&first);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msg::TidyFree(&second);
        }
    } S3RE_END;
    EraseAndTidy(&second);
    if (!notRandom) {
        return false;
    }
    bool rejected = false;
    S3RE_TRY {
        String* path = BuildPath(self, &first, &second);
        S3RE_TRY {
            const std::uint32_t checksum =
                self->map_file->GetChecksum();
            std::uint32_t unusedThis = 0;
            rejected = (S3RE_CALL(kCheckMapChecksum, game::ui::CheckMapChecksum)(&unusedThis, nullptr, path, checksum, kKnownMapKind) &
                        0xff) == 0;
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                msg::TidyFree(&second);
            }
        } S3RE_END;
        EraseAndTidy(&second);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msg::TidyFree(&first);
        }
    } S3RE_END;
    EraseAndTidy(&first);
    return rejected;
}

// The ladder rules (see the header); false after a message.
bool CheckLadder(CGameSetupDialog* self) {
    const String& saved = g_mapDirSavedMulti.get();
    const char* savedText = saved.ptr != nullptr ? saved.ptr : g_stringNullBuffer.get();
    if (CompareChars(self->map_folder, savedText, saved.len) == 0) {
        return true;
    }
    std::uint32_t text = 0;
    watcom::PtrVector& humans = *self->humans_per_team.Plain();
    watcom::PtrVector& computers = *self->computers_per_team.Plain();
    if (LadderMapRejected(self)) {
        text = kTextLadderMap;
    } else if (humans.length != kLadderTeamCount) {
        text = kTextLadderTeams;
    } else {
        std::int32_t* first = Element(humans, 0);
        const std::int32_t second = *Element(humans, 1);
        if (*first != second) {
            text = kTextLadderEven;
        } else {
            std::int32_t* firstAi = Element(computers, 0);
            const std::int32_t secondAi = *Element(computers, 1);
            if (*firstAi + secondAi != 0) {
                text = kTextLadderNoAi;
            } else if (self->by_clan != 0 && *Element(humans, 0) < kLadderMinimumPerTeam) {
                text = kTextLadderTwo;
            } else if (self->goods_objective != 0) {
                text = kTextLadderNoEcoWar;
            } else {
                return true;
            }
        }
    }
    Show(self, text);
    return false;
}

// The Economic War rule's conditions for an ok game (see the header).
bool EconomicWarAllowed(CGameSetupDialog* self) {
    watcom::PtrVector& humans = *self->humans_per_team.Plain();
    watcom::PtrVector& computers = *self->computers_per_team.Plain();
    if (humans.length != kLadderTeamCount) {
        return false;
    }
    std::int32_t* first = Element(humans, 0);
    const std::int32_t second = *Element(humans, 1);
    if (*first != second) {
        return false;
    }
    std::int32_t* firstAi = Element(computers, 0);
    const std::int32_t secondAi = *Element(computers, 1);
    if (*firstAi + secondAi != 0) {
        return false;
    }
    return self->ladder == 0;
}

void ShowEconomicWar(CGameSetupDialog* self) {
    const char* const text = self->graphics->TextAddress(kTextEconomicWar, msg::kAnyRace);
    String message;
    message.FromChars(text, kAllText);
    S3RE_TRY {
        self->draw_thread->ShowMessageBox(&message, msg::kMessageBoxOk);
    } S3RE_FINALLY {
        message.Destroy();
    } S3RE_END;
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_Validate(CGameSetupDialog* self, void* edx);
using ValidateFn = decltype(&CGameSetupDialog_Validate);

S3RE_HOOK(0x0048abd0, CGameSetupDialog_Validate, ValidateFn, Original_CGameSetupDialog_Validate,
          CGameSetupDialog_Validate);

// Purpose: Checks the multiplayer game settings before the host opens the
// game (map available, a team setup, a game name, the player limit, the
// ladder and Economic War rules) and explains each problem in a message
// box; the OK button only goes on when it returns true.
std::uint32_t __fastcall CGameSetupDialog_Validate(CGameSetupDialog* self, void*) {
    bool ok = true;
    self->ReadControls();
    if (self->map_needs_s3 != 0 && self->random_amazons == 0) {
        Show(self, kTextMapNeedsS3);
        ok = false;
    }
    if (self->team_setup == 0 && self->team_setups.count == 0) {
        Show(self, kTextNoTeamSetups);
        ok = false;
    }
    if (HasNoGameName(self)) {
        Show(self, kTextNoGameName);
        ok = false;
    }
    const std::int32_t humans = Sum(*self->humans_per_team.Plain());
    if (humans > static_cast<std::int32_t>(self->max_players)) {
        Show(self, kTextTooManyPlayers);
        return 0;
    }
    if (!ok) {
        return 0;
    }
    const std::int32_t computers = Sum(*self->computers_per_team.Plain());
    if (self->single_player != 0 && computers != humans - 1) {
        S3RE_CALL(kThrowAssert, Win32_ThrowAssertmentFailed)(texts::kWrongComputerCount.c_str(),
                                                             texts::kNetdialogsFile.c_str(), kComputerCountLine);
    }
    if (self->ladder != 0 && self->single_player == 0) {
        if (!CheckLadder(self)) {
            ok = false;
        }
    }
    if (self->goods_objective != 0 && self->single_player == 0) {
        if (!ok || !EconomicWarAllowed(self)) {
            ok = false;
            ShowEconomicWar(self);
        }
    }
    return ok ? 1u : 0u;
}

}  // namespace s3re::game
