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

#include <excpt.h>  // AbnormalTermination, used by ui/inline_message_kit.h

#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using namespace ui::dialog;
namespace msg = ui::message;
using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kReadControls = 0x00488ac0;     // CGameSetupDialog::ReadControls (ours)
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;       // watcom::PtrVector::IndexCheck (ours)
constexpr std::uintptr_t kCompareText = 0x0040a0e0;      // std::string::compare(const char*) (ours)
constexpr std::uintptr_t kCompareChars = 0x0040a140;     // std::string::compare(pos, n, s, count) (ours)
constexpr std::uintptr_t kConcatCstr = 0x00401c70;       // operator+(const string&, const char*) (fastcall)
constexpr std::uintptr_t kConcatString = 0x004077f0;     // operator+(const string&, const string&) (fastcall)
constexpr std::uintptr_t kGetChecksum = 0x004a6a30;      // Dirk::CMapFile::GetChecksum (ours)
constexpr std::uintptr_t kCheckMapChecksum = 0x0045dff0; // CheckMapChecksum (ours)
constexpr std::uintptr_t kThrowAssert = 0x006119b0;      // Win32::ThrowAssertmentFailed (fastcall)
constexpr std::uintptr_t kStringFromText = 0x00401a10;   // std::string::string(const char*, n) (ours)

constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kGraphics = 0xc8;
constexpr std::size_t kMapFile = 0x31b0;         // Dirk::CMapFile* of the chosen map
constexpr std::size_t kComputerCheck = 0x31b7;   // byte: the computer count is checked (no ladder, no Economic War)
constexpr std::size_t kTeamSetupsA = 0x31b8;     // dword: 0 together with +0x32c8: no team setups
constexpr std::size_t kMaxPlayers = 0x31c0;      // the map's player limit
constexpr std::size_t kLadder = 0x31c4;          // byte: a ladder game
constexpr std::size_t kLadderTwoMinimum = 0x31c5;// byte: the ladder rule "at least two per team"
constexpr std::size_t kNeedsS3 = 0x31e0;         // byte: Settlers III installed (probably)
constexpr std::size_t kMapNeedsS3 = 0x31e1;      // byte: the map needs Settlers III
constexpr std::size_t kEconomicWar = 0x31e2;     // byte: Economic War
constexpr std::size_t kHumansPerTeam = 0x31e8;   // int vector A (per team)
constexpr std::size_t kComputersPerTeam = 0x3204;// int vector B (per team)
constexpr std::size_t kMapFolder = 0x3220;       // string
constexpr std::size_t kMapName = 0x3230;         // string
constexpr std::size_t kGameName = 0x3240;        // string
constexpr std::size_t kTeamSetupsB = 0x32c8;     // dword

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

String* At(std::uintptr_t self, std::size_t offset) { return reinterpret_cast<String*>(self + offset); }
VectorBase* Vector(std::uintptr_t self, std::size_t offset) { return reinterpret_cast<VectorBase*>(self + offset); }

// &data[IndexCheck(i)] (the data pointer read after the check).
std::int32_t* Element(VectorBase* v, std::uint32_t i) {
    const std::uint32_t index = CallThis(kIndexCheck, v, i);
    return reinterpret_cast<std::int32_t*>(static_cast<std::uintptr_t>(v->data)) + index;
}

std::int32_t Sum(VectorBase* v) {
    std::int32_t sum = 0;
    for (std::uint32_t i = 0; i < v->length; ++i) {
        sum += *Element(v, i);
    }
    return sum;
}

void Show(std::uintptr_t self, std::uint32_t textId) {
    msg::MessageForm form;
    form.held = msg::HeldBy::kConstruct;
    form.copy = msg::CopyBy::kConstruct;
    msg::ShowTextMessage(Field(self, kGraphics), Field(self, kDrawThread), textId, msg::kAnyRace, 0, form);
}

std::int32_t CompareChars(String* s, const char* text, std::uint32_t count) {
    return static_cast<std::int32_t>(CallThis(kCompareChars, s, 0u, s->len, text, count));
}

bool HasNoGameName(std::uintptr_t self) {
    String* name = At(self, kGameName);
    if (CallThis(kCompareText, name, texts::kEmpty.c_str()) == 0) {
        return true;
    }
    const char* defaultName = reinterpret_cast<const char*>(
        CallThis(msg::kTextAddress, Field(self, kGraphics), kTextDefaultName, msg::kAnyRace));
    if (defaultName != nullptr) {
        return CallThis(kCompareText, name, defaultName) == 0;
    }
    return CompareChars(name, texts::kEmpty.c_str(), 0) == 0;
}

using ConcatCstrFn = String*(__fastcall*)(String* result, const String* left, const char* right);
using ConcatStringFn = String*(__fastcall*)(String* result, const String* left, const String* right);

void EraseAndTidy(String* s) {
    msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(s, nullptr, 1);
}

// path = folder + "\" + file into `path` (its first part in `head`).
String* BuildPath(std::uintptr_t self, String* head, String* path) {
    String* left = reinterpret_cast<ConcatCstrFn>(kConcatCstr)(head, At(self, kMapFolder), texts::kBackslash.c_str());
    return reinterpret_cast<ConcatStringFn>(kConcatString)(path, left, At(self, kMapName));
}

// The chosen map is not the random map and not a known ladder map.
bool LadderMapRejected(std::uintptr_t self) {
    String first{};  // zeroed: freed safely if a concatenation throws before it is built
    String second{};
    bool notRandom = false;
    __try {
        String* path = BuildPath(self, &second, &first);
        __try {
            notRandom = CallThis(kCompareText, path, texts::kRandomMapPath.c_str()) != 0;
        } __finally {
            if (AbnormalTermination()) {
                msg::TidyFree(&first);
            }
        }
        EraseAndTidy(&first);
    } __finally {
        if (AbnormalTermination()) {
            msg::TidyFree(&second);
        }
    }
    EraseAndTidy(&second);
    if (!notRandom) {
        return false;
    }
    bool rejected = false;
    __try {
        String* path = BuildPath(self, &first, &second);
        __try {
            const std::uint32_t checksum = CallThis(kGetChecksum, Field(self, kMapFile));
            std::uint32_t unusedThis = 0;
            rejected = (CallThis(kCheckMapChecksum, &unusedThis, path, checksum, kKnownMapKind) & 0xff) == 0;
        } __finally {
            if (AbnormalTermination()) {
                msg::TidyFree(&second);
            }
        }
        EraseAndTidy(&second);
    } __finally {
        if (AbnormalTermination()) {
            msg::TidyFree(&first);
        }
    }
    EraseAndTidy(&first);
    return rejected;
}

// The ladder rules (see the header); false after a message.
bool CheckLadder(std::uintptr_t self) {
    const String& saved = g_mapDirSavedMulti.get();
    const char* savedText = saved.ptr != nullptr ? saved.ptr : g_stringNullBuffer.get();
    if (CompareChars(At(self, kMapFolder), savedText, saved.len) == 0) {
        return true;
    }
    std::uint32_t text = 0;
    VectorBase* humans = Vector(self, kHumansPerTeam);
    VectorBase* computers = Vector(self, kComputersPerTeam);
    if (LadderMapRejected(self)) {
        text = kTextLadderMap;
    } else if (humans->length != kLadderTeamCount) {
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
            } else if (Byte(self, kLadderTwoMinimum) != 0 && *Element(humans, 0) < kLadderMinimumPerTeam) {
                text = kTextLadderTwo;
            } else if (Byte(self, kEconomicWar) != 0) {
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
bool EconomicWarAllowed(std::uintptr_t self) {
    VectorBase* humans = Vector(self, kHumansPerTeam);
    VectorBase* computers = Vector(self, kComputersPerTeam);
    if (humans->length != kLadderTeamCount) {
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
    return Byte(self, kLadder) == 0;
}

void ShowEconomicWar(std::uintptr_t self) {
    const std::uint32_t text = CallThis(msg::kTextAddress, Field(self, kGraphics), kTextEconomicWar, msg::kAnyRace);
    String message;
    CallThis(kStringFromText, &message, text, kAllText);
    __try {
        CallThis(msg::kShowMessageBox, Field(self, kDrawThread), &message, msg::kMessageBoxOk);
    } __finally {
        CallThis(msg::kStringDestroy, &message);
    }
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_Validate(std::uintptr_t self, void* edx);
using ValidateFn = decltype(&CGameSetupDialog_Validate);

S3RE_HOOK_UNVERIFIED(0x0048abd0, CGameSetupDialog_Validate, ValidateFn, Original_CGameSetupDialog_Validate,
                     CGameSetupDialog_Validate);

// Purpose: Checks the multiplayer game settings before the host opens the
// game (map available, a team setup, a game name, the player limit, the
// ladder and Economic War rules) and explains each problem in a message
// box; the OK button only goes on when it returns true.
std::uint32_t __fastcall CGameSetupDialog_Validate(std::uintptr_t self, void*) {
    bool ok = true;
    CallThis(kReadControls, self);
    if (Byte(self, kMapNeedsS3) != 0 && Byte(self, kNeedsS3) == 0) {
        Show(self, kTextMapNeedsS3);
        ok = false;
    }
    if (Field(self, kTeamSetupsA) == 0 && Field(self, kTeamSetupsB) == 0) {
        Show(self, kTextNoTeamSetups);
        ok = false;
    }
    if (HasNoGameName(self)) {
        Show(self, kTextNoGameName);
        ok = false;
    }
    const std::int32_t humans = Sum(Vector(self, kHumansPerTeam));
    if (humans > Int(self, kMaxPlayers)) {
        Show(self, kTextTooManyPlayers);
        return 0;
    }
    if (!ok) {
        return 0;
    }
    const std::int32_t computers = Sum(Vector(self, kComputersPerTeam));
    if (Byte(self, kComputerCheck) != 0 && computers != humans - 1) {
        using AssertFn = std::uint32_t(__fastcall*)(const char* expression, const char* file, std::int32_t line);
        reinterpret_cast<AssertFn>(kThrowAssert)(texts::kWrongComputerCount.c_str(), texts::kNetdialogsFile.c_str(),
                                                 kComputerCountLine);
    }
    if (Byte(self, kLadder) != 0 && Byte(self, kComputerCheck) == 0) {
        if (!CheckLadder(self)) {
            ok = false;
        }
    }
    if (Byte(self, kEconomicWar) != 0 && Byte(self, kComputerCheck) == 0) {
        if (!ok || !EconomicWarAllowed(self)) {
            ok = false;
            ShowEconomicWar(self);
        }
    }
    return ok ? 1u : 0u;
}

}  // namespace s3re::game
