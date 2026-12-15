// Menus::priv::CLoadGameDialog::OnEntryChosen (0x0047a860;
// Dirk\netdialogs.cpp, r20-part4). thiscall (sender, index) ret 8: the
// CSelectFunctor<CLoadGameDialog> target of the list (constructor
// 0x47a320). The sender is not read. EAX is what the last inlined _Tidy
// left (the functor's callers don't use it); ours returns 0.
//
//   a local string `chosen` (its allocator byte the low byte of `index`, the
//     argument slot the compiler shares) built empty;
//   nothing more while GameSettings::FirstSetupHasParty 0x431900 says so
//     (a game is being set up);
//   campaign tab (+0x11c set), index != -1: the campaign number
//     ints[IndexCheck(index)] (WCValOrderedVector<int> +0x100, IndexCheck
//     0x428ee0 called again for each test) picks the CD: below 24 CD 3,
//     below 48 CD 4, below 72 CD 5, otherwise nothing.
//     CDrawThread::PromptForCD 0x497040 (on +0xc0; (&temp, cd, 1)) gives a
//     path, assigned to `chosen` (0x401d60), the temporary destroyed (the
//     inlined ~string: erase(0, npos) 0x407b10, _Tidy(true) 0x402170). When
//     the path is not "" (compare 0x40a0e0): PostCommand 0x416140 on the
//     element (3, campaign number; IndexCheck once more);
//   savegame tab, index != -1: PromptForCD(&temp, 7, 1); unless its path is
//     "", LoadSaveGame 0x432b00 on g_gameSettings with g_gameFolder +
//     "Save\" + names[IndexCheck(index)] (WCValOrderedVector<String> +0xc8,
//     IndexCheck 0x428c80; string helpers 0x401c70 / 0x4077f0), 0: the
//     element's PostCommand(10, 0); 1 / 2: the message box (CDrawThread::
//     ShowMessageBox 0x496d50 (&text, 1)) with the text 0x90157 / 0x90158
//     (CGraphicsData::TextAddress 0x5faaa0 (id, -1) on +0xc4; the text in a
//     local whose allocator byte is the low byte of `index`, built as
//     string(string(chars)) inlined: 0x407a50 with the allocator at
//     &index, 0x4078a0 (0, -1) with an allocator byte of the original's
//     frame that is never written (ours 0: the temporary is freed at once
//     and its allocator byte never read; docs/reimplementation_notes.md,
//     "Uninitialized stack data in general"), assign 0x401d60); a null text
//     leaves it empty;
//   `chosen` destroyed (erase, _Tidy(true)).
// The original compares with the empty text 0x7a7868 through
// compare(const char*), with a branch for a null text (compare(0, len,
// text, strlen)) that the constant address never takes; ours leaves it out.
// Unwinding (funcinfo 0x6776a0): the live strings by ~string 0x401b60 or
// _Tidy_free 0x401d20 as the map gives them; ours the same in a __finally.

#include "game/call.h"
#include "game/ui/game_settings_layout.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Index(PtrVector* self, void*, std::int32_t index);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

// Our replacements called here (S3RE_CALL, game/call.h).
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_FirstSetupHasParty(GameSettings* self, void*);
// ui/game_settings_load.cpp
std::uint32_t __fastcall GameSettings_LoadSaveGame(GameSettings* self, void*, const msvc6::String* path,
                                                   std::uint32_t multiplayer);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t c);
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t b);
// ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(watcom::VectorBase* self, void*, std::int32_t index);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kFirstSetupHasParty = 0x00431900;  // GameSettings::FirstSetupHasParty
constexpr std::uintptr_t kIntIndexCheck = 0x00428ee0;       // the int vector's IndexCheck
constexpr std::uintptr_t kStringIndexCheck = 0x00428c80;    // WCValOrderedVector<String>::IndexCheck
constexpr std::uintptr_t kPromptForCD = 0x00497040;         // Menus::CDrawThread::PromptForCD
constexpr std::uintptr_t kPostCommand = 0x00416140;         // CScreenElement::PostCommand
constexpr std::uintptr_t kLoadSaveGame = 0x00432b00;        // GameSettings::LoadSaveGame
constexpr std::uintptr_t kTextAddress = 0x005faaa0;         // CGraphicsData::TextAddress
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;      // Menus::CDrawThread::ShowMessageBox
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);       // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);      // std::string::_Tidy(true)
constexpr std::uintptr_t kCompareText = 0x0040a0e0;         // std::string::compare(const char*)
constexpr std::uintptr_t kConcatString = 0x004077f0;        // string(left + right) (__fastcall helper)

constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kGraphicsData = 0xc4;
constexpr std::size_t kNames = 0xc8;    // WCValOrderedVector<String>
constexpr std::size_t kIndices = 0x100;  // WCValOrderedVector<int>: the campaign numbers
constexpr std::size_t kCampaignTab = 0x11c;
constexpr std::size_t kVectorData = 8;

constexpr std::int32_t kNoEntry = -1;
constexpr std::int32_t kCampaignsPerCD = 24;
constexpr std::uint32_t kFirstCampaignCD = 3;
constexpr std::uint32_t kSaveGameCD = 7;
constexpr std::uint32_t kStartCampaign = 3;  // the element command: start the campaign (number)
constexpr std::uint32_t kGameLoaded = 10;    // the element command: the savegame is loaded
constexpr std::uint32_t kCannotOpenText = 0x90157;  // raw-ok: a text id ("The saved game could not be opened...")
constexpr std::uint32_t kWrongVersionText = 0x90158;  // raw-ok: a text id (the second error)
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kAll = 0xffffffffu;  // the literal -1 of the inlined copy

// The original's frame: its four strings (ebp-0x4c, -0x3c, -0x2c, -0x1c).
struct Frame {
    String chosen;  // ebp-0x4c
    String temp;    // ebp-0x3c: PromptForCD's result, the save path, the message
    String a;       // ebp-0x2c
    String b;       // ebp-0x1c
};

enum Slot : std::uint8_t { kChosen, kTemp, kA, kB, kNone };
enum Kind : std::uint8_t { kDestroy, kTidy };

struct FrameUnwind {
    int toState;
    Slot slot;
    Kind kind;
};

// funcinfo 0x6776a0 (states 0..23).
constexpr FrameUnwind kUnwindMap[] = {
    {-1, kChosen, kDestroy},  // 0
    {0, kTemp, kDestroy},     // 1  PromptForCD(3) returned
    {0, kTemp, kTidy},        // 2  its temporary being destroyed
    {0, kTemp, kDestroy},     // 3  CD 4
    {0, kTemp, kTidy},        // 4
    {0, kTemp, kDestroy},     // 5  CD 5
    {0, kTemp, kTidy},        // 6
    {0, kTemp, kDestroy},     // 7  CD 7 (savegames)
    {0, kTemp, kTidy},        // 8
    {0, kA, kDestroy},        // 9  folder + "Save\"
    {9, kTemp, kDestroy},     // 10 the full path
    {9, kTemp, kTidy},        // 11
    {0, kA, kTidy},           // 12
    {0, kTemp, kTidy},        // 13 the message (error 1)
    {13, kB, kTidy},          // 14
    {14, kA, kTidy},          // 15
    {0, kTemp, kDestroy},     // 16
    {0, kTemp, kTidy},        // 17
    {0, kTemp, kTidy},        // 18 the message (error 2)
    {18, kA, kTidy},          // 19
    {19, kB, kTidy},          // 20
    {0, kTemp, kDestroy},     // 21
    {0, kTemp, kTidy},        // 22
    {-1, kChosen, kTidy},     // 23
};

void UnwindFrame(Frame& frame, int state) {
    String* const slots[] = {&frame.chosen, &frame.temp, &frame.a, &frame.b};
    while (state >= 0 && state < static_cast<int>(sizeof(kUnwindMap) / sizeof(kUnwindMap[0]))) {
        const FrameUnwind& entry = kUnwindMap[state];
        CallThis(entry.kind == kDestroy ? kStringDestroy : kStringTidyFree, slots[entry.slot]);
        state = entry.toState;
    }
}

bool IsEmptyText(const String* s) {
    return S3RE_CALL(kCompareText, msvc6::String_CompareText)(s, nullptr, texts::kEmpty.c_str()) == 0;
}

std::int32_t CampaignNumber(std::uintptr_t self, std::int32_t index) {
    const std::uint32_t at = CallThis(S3RE_CALL(kIntIndexCheck, watcom::PtrVector_Index), self + kIndices, index);
    return reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(Field(self, kIndices + kVectorData)))[at];
}

std::uintptr_t ElementOfDialog(std::uintptr_t self) { return ElementAt(self + 4); }

}  // namespace

std::uint32_t __fastcall CLoadGameDialog_OnEntryChosen(std::uintptr_t self, void* edx, std::uint32_t sender,
                                                       std::int32_t index);
using OnEntryChosenFn = decltype(&CLoadGameDialog_OnEntryChosen);

S3RE_HOOK(0x0047a860, CLoadGameDialog_OnEntryChosen, OnEntryChosenFn, Original_CLoadGameDialog_OnEntryChosen,
          CLoadGameDialog_OnEntryChosen);

// Purpose: Reacts to a double click (probably) in the load game list: asks
// for the right CD, then starts the chosen campaign or loads the chosen
// savegame, with a message box when the savegame can't be loaded.
std::uint32_t __fastcall CLoadGameDialog_OnEntryChosen(std::uintptr_t self, void*, std::uint32_t,
                                                       std::int32_t index) {
    Frame frame;
    volatile int state = -1;
    __try {
        frame.chosen.allocator = static_cast<std::uint8_t>(index);
        msvc6::String_Tidy(&frame.chosen, nullptr, 0);
        state = 0;
        const std::uintptr_t drawThread = Field(self, kDrawThread);
        if (static_cast<std::uint8_t>(CallThis(S3RE_CALL(kFirstSetupHasParty, GameSettings_FirstSetupHasParty),
                                               g_gameSettings.address())) == 0) {
            if (Byte(self, kCampaignTab) != 0) {
                if (index != kNoEntry) {
                    // 0x47a8c6: the CD of the campaign (3, 4 or 5).
                    std::uint32_t cd = 0;
                    for (std::uint32_t i = 0; i < 3; ++i) {
                        if (CampaignNumber(self, index) < kCampaignsPerCD * static_cast<std::int32_t>(i + 1)) {
                            cd = kFirstCampaignCD + i;
                            break;
                        }
                    }
                    if (cd != 0) {
                        const int base = 1 + 2 * static_cast<int>(cd - kFirstCampaignCD);
                        const auto* path = reinterpret_cast<const String*>(
                            CallThis(S3RE_CALL(kPromptForCD, CDrawThread_PromptForCD), drawThread, &frame.temp, cd, 1));
                        state = base;
                        msvc6::String_AssignSubstr(&frame.chosen, nullptr, path, 0, msvc6::detail::Npos());
                        state = base + 1;
                        msvc6::String_Erase(&frame.temp, nullptr, 0, msvc6::detail::Npos());
                        state = 0;
                        msvc6::String_Tidy(&frame.temp, nullptr, 1);
                        if (!IsEmptyText(&frame.chosen)) {
                            const std::int32_t number = CampaignNumber(self, index);
                            CallThis(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), ElementOfDialog(self),
                                     kStartCampaign, number);
                        }
                    }
                }
            } else if (index != kNoEntry) {
                // 0x47aa85: a savegame.
                const auto* path = reinterpret_cast<const String*>(CallThis(
                    S3RE_CALL(kPromptForCD, CDrawThread_PromptForCD), drawThread, &frame.temp, kSaveGameCD, 1));
                state = 7;
                const bool haveCD = !IsEmptyText(path);
                state = 8;
                msvc6::String_Erase(&frame.temp, nullptr, 0, msvc6::detail::Npos());
                state = 0;
                msvc6::String_Tidy(&frame.temp, nullptr, 1);
                if (haveCD) {
                    const std::uint32_t at = CallThis(
                        S3RE_CALL(kStringIndexCheck, WCValOrderedVector_String_IndexCheck), self + kNames, index);
                    const auto* name = reinterpret_cast<const String*>(
                        static_cast<std::uintptr_t>(Field(self, kNames + kVectorData)) + at * sizeof(String));
                    msvc6::String_ConcatChars(&frame.a, &g_gameFolder.get(), texts::kSaveFolderPrefix.c_str());
                    state = 9;
                    S3RE_CALL(kConcatString, msvc6::String_ConcatString)(&frame.temp, &frame.a, name);
                    state = 10;
                    const std::uint32_t loaded = CallThis(S3RE_CALL(kLoadSaveGame, GameSettings_LoadSaveGame),
                                                          g_gameSettings.address(), &frame.temp, 0);
                    state = 11;
                    msvc6::String_Erase(&frame.temp, nullptr, 0, msvc6::detail::Npos());
                    msvc6::String_Tidy(&frame.temp, nullptr, 1);
                    state = 12;
                    msvc6::String_Erase(&frame.a, nullptr, 0, msvc6::detail::Npos());
                    state = 0;
                    msvc6::String_Tidy(&frame.a, nullptr, 1);
                    if (loaded == 0) {
                        CallThis(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), ElementOfDialog(self),
                                 kGameLoaded, 0);
                    } else if (loaded == 1 || loaded == 2) {
                        // 0x47abc9 / 0x47ac90: the error message.
                        const bool first = loaded == 1;
                        const int base = first ? 13 : 18;
                        String* const textCopy = first ? &frame.b : &frame.a;   // string(chars)
                        String* const textCopy2 = first ? &frame.a : &frame.b;  // string(string(chars))
                        const std::uint32_t text =
                            CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Field(self, kGraphicsData),
                                     first ? kCannotOpenText : kWrongVersionText, kAnyVariant);
                        frame.temp.allocator = static_cast<std::uint8_t>(index);
                        msvc6::String_Tidy(&frame.temp, nullptr, 0);
                        state = base;
                        if (text != 0) {
                            const std::uint8_t indexByte = static_cast<std::uint8_t>(index);
                            msvc6::String_FromText(textCopy, nullptr, reinterpret_cast<const char*>(text),
                                                   &indexByte);
                            state = base + 1;
                            const std::uint8_t frameByte = 0;  // the original's unwritten frame byte (see above)
                            msvc6::String_FromSubstr(textCopy2, nullptr, textCopy, 0, kAll, &frameByte);
                            state = base + 2;
                            msvc6::String_AssignSubstr(&frame.temp, nullptr, textCopy2, 0, msvc6::detail::Npos());
                            msvc6::String_Tidy(textCopy2, nullptr, 1);
                            msvc6::String_Tidy(textCopy, nullptr, 1);
                        }
                        state = base + 3;
                        CallThis(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox), drawThread, &frame.temp, 1);
                        state = base + 4;
                        msvc6::String_Erase(&frame.temp, nullptr, 0, msvc6::detail::Npos());
                        msvc6::String_Tidy(&frame.temp, nullptr, 1);
                    }
                }
            }
        }
        state = 23;
        msvc6::String_Erase(&frame.chosen, nullptr, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&frame.chosen, nullptr, 1);
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(frame, state);
        }
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in the scene with its two vectors (four
// names as random strings, four campaign numbers around the CD limits);
// the string members run for real (ours) on the fake heap; the other
// callees recording stubs: FirstSetupHasParty (true one time in six), the
// two IndexChecks (index & 3), PromptForCD (builds a random or empty path
// in its result), LoadSaveGame (records the path, returns 0..3),
// TextAddress (null or a text in the scene), ShowMessageBox (records the
// text), PostCommand. One case in four makes the n-th stub throw a game
// exception (real Win32::ThrowOutOfMemory): the unwinding is compared
// through the heap calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;
constexpr std::size_t kThis = 0x100;
constexpr std::size_t kElementAt = 0x1000;
constexpr std::size_t kVbTableAt = 0x1100;
constexpr std::size_t kNamesAt = 0x1200;
constexpr std::size_t kNameBuffers = 0x1300;
constexpr std::size_t kIntsAt = 0x1800;
constexpr std::size_t kTextAt = 0x1900;

int g_stubCalls = 0;
int g_throwAt = -1;

void Step() {
    if (g_stubCalls++ == g_throwAt) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)("x", "y", 1);
    }
}
std::uint32_t N(std::uintptr_t v) { return scene::Norm(static_cast<std::uint32_t>(v)); }

std::uint32_t Contents(const String* s) {
    std::uint32_t hash = 0x811c9dc5u ^ s->len;
    for (std::uint32_t i = 0; s->ptr != nullptr && i < s->len; ++i) {
        hash = (hash ^ static_cast<std::uint8_t>(s->ptr[i])) * 16777619u;
    }
    return hash;
}

std::uint32_t __fastcall HasPartyStub(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kFirstSetupHasParty), N(self)});
    Step();
    return scene::Current().rng.Chance(1, 6) ? 0x1234501u : 0x1234500u;
}
template <std::uint32_t Id>
std::uint32_t __fastcall IndexStub(std::uintptr_t self, void*, std::uint32_t index) {
    scene::Log({Id, N(self), index});
    Step();
    return index & 3;
}
std::uint32_t __fastcall PromptStub(std::uintptr_t self, void*, String* result, std::uint32_t cd,
                                    std::uint32_t flag) {
    scene::Log({static_cast<std::uint32_t>(kPromptForCD), N(self), N(reinterpret_cast<std::uintptr_t>(result)), cd,
                flag});
    Step();
    std::memset(result, 0, sizeof(String));
    test::Rng& rng = scene::Current().rng;
    if (!rng.Chance(1, 4)) {
        char text[24];
        const std::uint32_t length = 1 + rng.Below(20);
        for (std::uint32_t i = 0; i < length; ++i) {
            text[i] = static_cast<char>('A' + rng.Below(26));
        }
        msvc6::String_AssignChars(result, nullptr, text, length);
    }
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(result));
}
std::uint32_t __fastcall LoadStub(std::uintptr_t self, void*, const String* path, std::uint32_t flag) {
    scene::Log({static_cast<std::uint32_t>(kLoadSaveGame), N(self), Contents(path), flag});
    Step();
    return scene::Current().rng.Below(4);
}
std::uint32_t __fastcall TextStub(std::uintptr_t self, void*, std::uint32_t id, std::uint32_t variant) {
    scene::Log({static_cast<std::uint32_t>(kTextAddress), N(self), id, variant});
    Step();
    return scene::Current().rng.Chance(1, 4) ? 0 : scene::SceneAt(kTextAt);
}
std::uint32_t __fastcall MessageStub(std::uintptr_t self, void*, const String* text, std::uint32_t flag) {
    scene::Log({static_cast<std::uint32_t>(kShowMessageBox), N(self), Contents(text), text->allocator, flag});
    Step();
    return 0;
}
std::uint32_t __fastcall PostStub(std::uintptr_t self, void*, std::uint32_t command, std::uint32_t param) {
    scene::Log({static_cast<std::uint32_t>(kPostCommand), N(self), command, param});
    Step();
    return 0;
}

void Prepare(test::Rng& fill) {
    std::uint8_t* s = scene::Current().scene;
    fill.Fill(s, scene::kSceneBytes);
    // The dialog's vbptr: its element at kElementAt.
    scene::Put32(kThis + 4, scene::SceneAt(kVbTableAt));
    scene::Put32(kVbTableAt + 4, static_cast<std::uint32_t>(kElementAt - (kThis + 4)));
    scene::Put32(kThis + kDrawThread, scene::SceneAt(0x2000));
    scene::Put32(kThis + kGraphicsData, scene::SceneAt(0x2100));
    s[kThis + kCampaignTab] = fill.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + fill.Below(255));
    scene::Put32(kThis + kNames + kVectorData, scene::SceneAt(kNamesAt));
    scene::Put32(kThis + kIndices + kVectorData, scene::SceneAt(kIntsAt));
    for (std::size_t i = 0; i < 4; ++i) {
        scene::PutRandomString(fill, kNamesAt + 16 * i, kNameBuffers + 0x80 * i);
        const std::int32_t limits[] = {23, 24, 47, 48, 71, 72, -1, 0};
        const std::int32_t value = fill.Chance(1, 2) ? limits[fill.Below(8)] : static_cast<std::int32_t>(fill.Below(90));
        scene::Put32(kIntsAt + 4 * i, static_cast<std::uint32_t>(value));
    }
    scene::PutText(fill, kTextAt);
}

void Compare(test::Context& ctx, OnEntryChosenFn ours, int cases) {
    test::ScopedJump j1(kFirstSetupHasParty, reinterpret_cast<const void*>(&HasPartyStub));
    test::ScopedJump j2(kIntIndexCheck, reinterpret_cast<const void*>(&IndexStub<kIntIndexCheck>));
    test::ScopedJump j3(kStringIndexCheck, reinterpret_cast<const void*>(&IndexStub<kStringIndexCheck>));
    test::ScopedJump j4(kPromptForCD, reinterpret_cast<const void*>(&PromptStub));
    test::ScopedJump j5(kLoadSaveGame, reinterpret_cast<const void*>(&LoadStub));
    test::ScopedJump j6(kTextAddress, reinterpret_cast<const void*>(&TextStub));
    test::ScopedJump j7(kShowMessageBox, reinterpret_cast<const void*>(&MessageStub));
    test::ScopedJump j8(kPostCommand, reinterpret_cast<const void*>(&PostStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        Prepare(fill);
        std::memcpy(initial, scene::Current().scene, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t sender = fill.Next32();
        const std::int32_t index = fill.Chance(1, 6) ? -1 : static_cast<std::int32_t>(fill.Next32());
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(8)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            g_stubCalls = 0;
            g_throwAt = throwAt;
            Original_CLoadGameDialog_OnEntryChosen(self, nullptr, sender, index);
            return 0u;
        });
        const scene::Result b = scene::Run(initial, options, [&] {
            g_stubCalls = 0;
            g_throwAt = throwAt;
            ours(self, nullptr, sender, index);
            return 0u;
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "OnEntryChosen", i)) {
            return;
        }
    }
}

// Wrong: a byte next to the campaign flag changed on the savegame path.
std::uint32_t __fastcall WrongOnEntryChosen(std::uintptr_t self, void* edx, std::uint32_t sender,
                                            std::int32_t index) {
    if (Byte(self, kCampaignTab) == 0 && index != kNoEntry) {
        Byte(self, kCampaignTab + 1) ^= 1;
    }
    return CLoadGameDialog_OnEntryChosen(self, edx, sender, index);
}

}  // namespace

S3RE_TEST(LoadGameOnEntryChosen_MatchOriginal) {
    Compare(ctx, &CLoadGameDialog_OnEntryChosen, 2000);
}

S3RE_TEST(LoadGameOnEntryChosen_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnEntryChosen, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
