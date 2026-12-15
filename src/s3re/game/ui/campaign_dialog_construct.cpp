// Menus::priv::CCampaignDialog::CCampaignDialog (0x00478b90;
// Dirk\netdialogs.cpp, r20-part4). thiscall (graphicsData, drawThread,
// mission, mostDerived) ret 0x10. EAX = this.
//
//   most derived: vbptrs +4 = 0x657d10, +0x3c = 0x657d08, the virtual base
//     CScreenElement() 0x415610 at +0xaec (EH state 0 with the base flag);
//   CDialog({0, 0, 800, 600}, background, 0), the background
//     GuiImagePointer (0x20008) on graphicsData; +0xc0 = drawThread, +0xc4
//     = graphicsData, +0xc8 = mission (state 1);
//   CTextView +0xd0 (ScaleBy4(21, 15, 175, 72), 1, 1) 0x420510 (2),
//     CTextView +0x528 (ScaleBy4(83, 83, 175, 135), 0, 1) (3), CStaticFrame
//     +0x97c (ScaleBy4(20, 87, 80, 127), -1, -1) 0x41d960 (4), CTextButtons
//     +0x9a4 (ScaleBy4(170, 139, 195, 145), 0x900d1, 0, 0x20001, 1; 5) and
//     +0xa38 (ScaleBy4(140, 139, 165, 145), 0x900d2, ...; 6);
//   the functor +0xad0 CDefaultFunctor<CCampaignDialog> (OnStartMission
//     0x479a30); the vtables (+0 0x657cfc, +0x38 0x657cf0, element
//     0x657c6c), vtordisp displacement - 0xae8;
//   each text view gets the mission's text (g_missionBriefingTexts /
//     g_missionSecondTexts; missions 24..47 with the variant
//     GameConfig::Dword28 0x4120a0, the others -1) through
//     CGraphicsData::TextAddress 0x5faaa0 into a local string (allocator
//     byte: the mission's low byte) built as string(string(chars)) inlined
//     (two different inlinings, see below), SetText 0x420890, the string
//     destroyed, then ScrollTo(0) 0x420d60 and its element's slot 6 (1);
//   the frame SetFrame 0x41d9c0: missions 24..47 (0x3c0001, n - 24),
//     48..71 (0x300003, n - 48), others (0x2002d, n);
//   +0xa7c = 1 (button +0xa38's result), +0x9dc = +0xad0 (button +0x9a4's
//     functor); AddChild 0x416f10: the elements of the two text views, the
//     frame itself, the elements of +0xa38 and +0x9a4; SetDefaultButton
//     (+0x9a4), SetCancelButton(+0xa38);
//   missions 0..23 and 48..71: PromptForCD 0x497040 (on +0xc0;
//     GameConfig::CampaignMissionCD 0x413bf0); unless its path is "" (compare
//     0x40a140 (0, len, "", 0)): PlayBriefingAudio 0x4977c0 with
//     GameConfig::PathString 0x412b00 (PathIndexForFileKind 0x414050 of the
//     CD) + g_missionBriefingAudio[n] (ConcatChars2 0x437480);
//   GameConfig::SetCampaignId 0x413f20 (id, 1) for every mission of the
//     mission's group up to it: missions below 48 in groups of 8 ((n / 8) * 8
//     + i for i = 0..n % 8), the others in groups of 12 (12 * ((n - 48) / 12
//     + 4) + i for i = 0..n % 12), C division and remainder.
// Allocator bytes: the strings of the texts take the mission's low byte (its
// argument slot); the inner copies made by string(const string&, 0, -1,
// allocator) 0x4078a0 take the low byte of graphicsData's argument slot,
// which the code reuses: after the upper view's variant branch it holds
// that text's address, then the length left by the inlined erase when it
// ran. Ours replicates that (the copies are freed at once; the byte is
// never read).
// The original compares with the constant "" 0x7a7868 with a branch for a
// null pointer that is never taken; ours leaves it out.
// Unwinding (funcinfo 0x677338, 39 states): the members (states 0..6), the
// local strings (text, its two temporaries, the path) by ~string 0x401b60
// or _Tidy_free 0x401d20 as the map gives them. Ours the same in a
// __finally.

#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_ConcatChars2(String* self, const String* left, const char* right);
std::int32_t __fastcall String_CompareChars(const String* self, void*, std::uint32_t pos, std::uint32_t n0,
                                            const char* s, std::uint32_t count);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(void* self, void*, std::uint32_t out, std::uint32_t id);
std::uint32_t __stdcall Lobby_ScaleBy4_44c450(std::uint32_t* out, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                              std::uint32_t d);
// framework/game_config.cpp
msvc6::String* __fastcall GameConfig_PathString(const GameConfig* self, void*, msvc6::String* out, std::uint32_t index);
std::int32_t __fastcall GameConfig_PathIndexForFileKind(const void*, void*, std::int32_t kind);
std::uint32_t __fastcall GameConfig_CampaignMissionCD(const void*, void*, std::int32_t mission);
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_Dword28(const GameConfig* self, void*);
// framework/game_config_members.cpp
void __fastcall GameConfig_SetCampaignId(GameConfig* self, void*, std::int32_t id, std::uint32_t add);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(void* self, void*, std::uint32_t id, std::uint32_t variant);
// ui/briefing_audio.cpp
void __stdcall Menus_PlayBriefingAudio(const msvc6::String* file);
// ui/controls.cpp
std::uintptr_t __fastcall CTextButton_ConstructTextId(std::uintptr_t self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t toggle, std::uint32_t file,
                                                      std::uint32_t mostDerived);
// ui/prompt_for_cd.cpp
msvc6::String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void*, msvc6::String* result,
                                                  std::uint32_t fileKind, std::uint32_t embeddedCheck);
// ui/screen_element.cpp
void* __fastcall CScreenElement_Construct(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CDialog_SetCancelButton(std::uintptr_t self, void*, std::uint32_t button);
std::uint32_t __fastcall CDialog_SetDefaultButton(std::uintptr_t self, void*, std::uint32_t button);
std::uint32_t __fastcall CStaticFrame_SetFrame(std::uintptr_t self, void*, std::uint32_t file, std::uint32_t frame);
std::uint32_t __fastcall CTextView_ScrollTo(std::uintptr_t self, void*, std::uint32_t line);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenGroup_AddChild(std::uintptr_t self, void*, std::uint32_t child);
// ui/ui_text_control_constructors.cpp
std::uintptr_t __fastcall CTextView_Construct(std::uintptr_t self, void*, const RECT* rect, std::uint32_t flags,
                                              std::uint32_t mostDerived);
// ui/ui_text_view_text.cpp
std::uint32_t __fastcall CTextView_SetText(std::uintptr_t self, void*, const msvc6::String* text);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kElementConstruct = 0x00415610;   // CScreenElement::CScreenElement()
S3RE_CODE_CONSTANT std::uintptr_t kElementDestroy = S3RE_CODE(0x004156b0, CScreenElement_Destroy);     // CScreenElement::~CScreenElement
constexpr std::uintptr_t kDialogConstruct = 0x00427850;    // CDialog::CDialog
S3RE_CODE_CONSTANT std::uintptr_t kDialogDestroy = S3RE_CODE(0x0042a0a0, CDialog_Destroy);      // CDialog::~CDialog
constexpr std::uintptr_t kGuiImage = 0x005fac70;           // CGraphicsData::GuiImagePointer
constexpr std::uintptr_t kScaleBy4 = 0x0044c450;           // Lobby_ScaleBy4
constexpr std::uintptr_t kTextViewConstruct = 0x00420510;  // CTextView::CTextView
S3RE_CODE_CONSTANT std::uintptr_t kTextViewDestroy = S3RE_CODE(0x004416e0, CompleteDestructor_4416e0);    // ~CTextView
S3RE_CODE_CONSTANT std::uintptr_t kFrameConstruct = S3RE_CODE(0x0041d960, CStaticFrame_Construct);     // CStaticFrame::CStaticFrame
S3RE_CODE_CONSTANT std::uintptr_t kFrameDestroy = S3RE_CODE(0x0041d9b0, JmpThunk_41d9b0);       // ~CStaticFrame (a jump to ~CScreenElement)
constexpr std::uintptr_t kButtonConstruct = 0x0041b640;    // CTextButton::CTextButton (text id)
S3RE_CODE_CONSTANT std::uintptr_t kButtonDestroy = S3RE_CODE(0x00439520, CompleteDestructor_439520);      // ~CTextButton
constexpr std::uintptr_t kConfigDword28 = 0x004120a0;      // GameConfig::Dword28
constexpr std::uintptr_t kTextAddress = 0x005faaa0;        // CGraphicsData::TextAddress
constexpr std::uintptr_t kSetText = 0x00420890;            // CTextView::SetText
constexpr std::uintptr_t kScrollTo = 0x00420d60;           // CTextView::ScrollTo
constexpr std::uintptr_t kSetFrame = 0x0041d9c0;           // CStaticFrame::SetFrame
constexpr std::uintptr_t kGroupAddChild = 0x00416f10;      // CScreenGroup::AddChild
constexpr std::uintptr_t kSetDefaultButton = 0x00427920;   // CDialog::SetDefaultButton
constexpr std::uintptr_t kSetCancelButton = 0x00427930;    // CDialog::SetCancelButton
constexpr std::uintptr_t kMissionCD = 0x00413bf0;          // GameConfig::CampaignMissionCD
constexpr std::uintptr_t kPromptForCD = 0x00497040;        // Menus::CDrawThread::PromptForCD
constexpr std::uintptr_t kCompareChars = 0x0040a140;       // std::string::compare(pos, n, s, count)
constexpr std::uintptr_t kPathIndex = 0x00414050;          // GameConfig::PathIndexForFileKind
constexpr std::uintptr_t kPathString = 0x00412b00;         // GameConfig::PathString
constexpr std::uintptr_t kConcatChars2 = 0x00437480;       // string(left + chars) (__fastcall helper)
constexpr std::uintptr_t kPlayBriefingAudio = 0x004977c0;  // Menus::PlayBriefingAudio (stdcall)
constexpr std::uintptr_t kSetCampaignId = 0x00413f20;      // GameConfig::SetCampaignId
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);      // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);     // std::string::_Tidy(true)
S3RE_CODE_CONSTANT std::uint32_t kOnStartMission = S3RE_CODE(0x00479a30, CampaignDialog_OnStartMission);      // CCampaignDialog::OnStartMission (functor target)

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kGroupPart = 0x38;
constexpr std::size_t kGroupVbPtr = 0x3c;
constexpr std::size_t kDrawThread = 0xc0;
constexpr std::size_t kGraphicsData = 0xc4;
constexpr std::size_t kDialogEnd = 0xc4;  // ~CDialog's `this`
constexpr std::size_t kMission = 0xc8;
constexpr std::size_t kBriefingView = 0xd0;   // CTextView
constexpr std::size_t kSecondView = 0x528;    // CTextView
constexpr std::size_t kFrame = 0x97c;         // CStaticFrame
constexpr std::size_t kStartButton = 0x9a4;   // CTextButton
constexpr std::size_t kStartFunctorField = 0x9dc;  // its +0x38
constexpr std::size_t kBackButton = 0xa38;    // CTextButton
constexpr std::size_t kBackResult = 0xa7c;    // its +0x44
constexpr std::size_t kFunctor = 0xad0;
constexpr std::size_t kElement = 0xaec;
constexpr std::int32_t kVtorDispBase = 0xae8;

constexpr std::uint32_t kBackgroundImage = 0x20008;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kStartText = 0x900d1;  // raw-ok: a text id
constexpr std::uint32_t kBackText = 0x900d2;   // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kAll = 0xffffffffu;    // the literal -1 of the inlined copies
constexpr std::uint32_t kSlotShow = 6;
constexpr std::int32_t kGroupSize = 24;        // missions per campaign group (0..23, 24..47, 48..71)
constexpr std::uint32_t kFramePictureA = 0x3c0001;      // raw-ok: a picture id
constexpr std::uint32_t kFramePictureB = 0x300003;      // raw-ok: a picture id
constexpr std::uint32_t kFramePictureOther = 0x2002d;
constexpr LONG kScreenWidth = 800;
constexpr LONG kScreenHeight = 600;

// The original's three local strings (ebp-0x4c, -0x3c, -0x2c).
struct Frame {
    String text;   // the text shown, later the audio path
    String copy;   // string(string(chars))'s outer copy
    String chars;  // string(chars); PromptForCD's result; the audio path
};

enum Slot : std::uint8_t { kText, kCopy, kChars, kObject };
struct FrameUnwind {
    int toState;
    Slot slot;
    std::uintptr_t destroy;
    std::size_t offset;
};

S3RE_CODE_CONSTANT FrameUnwind kUnwindMap[] = {
    {-1, kObject, kElementDestroy, kElement},       // 0 (with the base flag)
    {0, kObject, kDialogDestroy, kDialogEnd},       // 1
    {1, kObject, kTextViewDestroy, kBriefingView},  // 2
    {2, kObject, kTextViewDestroy, kSecondView},    // 3
    {3, kObject, kFrameDestroy, kFrame},            // 4
    {4, kObject, kButtonDestroy, kStartButton},     // 5
    {5, kObject, kButtonDestroy, kBackButton},      // 6
    {6, kText, kStringTidyFree, 0},    // 7
    {7, kChars, kStringTidyFree, 0},   // 8
    {8, kCopy, kStringTidyFree, 0},    // 9
    {6, kText, kStringDestroy, 0},     // 10
    {6, kText, kStringTidyFree, 0},    // 11
    {6, kText, kStringTidyFree, 0},    // 12
    {12, kChars, kStringTidyFree, 0},  // 13
    {13, kCopy, kStringTidyFree, 0},   // 14
    {6, kText, kStringDestroy, 0},     // 15
    {6, kText, kStringTidyFree, 0},    // 16
    {6, kText, kStringTidyFree, 0},    // 17
    {17, kChars, kStringTidyFree, 0},  // 18
    {18, kCopy, kStringTidyFree, 0},   // 19
    {6, kText, kStringDestroy, 0},     // 20
    {6, kText, kStringTidyFree, 0},    // 21
    {6, kText, kStringTidyFree, 0},    // 22
    {22, kChars, kStringTidyFree, 0},  // 23
    {23, kCopy, kStringTidyFree, 0},   // 24
    {6, kText, kStringDestroy, 0},     // 25
    {6, kText, kStringTidyFree, 0},    // 26
    {6, kChars, kStringDestroy, 0},    // 27
    {6, kChars, kStringTidyFree, 0},   // 28
    {6, kChars, kStringDestroy, 0},    // 29
    {29, kText, kStringDestroy, 0},    // 30
    {29, kText, kStringTidyFree, 0},   // 31
    {6, kChars, kStringTidyFree, 0},   // 32
    {6, kChars, kStringDestroy, 0},    // 33
    {6, kChars, kStringTidyFree, 0},   // 34
    {6, kText, kStringDestroy, 0},     // 35
    {35, kChars, kStringDestroy, 0},   // 36
    {35, kChars, kStringTidyFree, 0},  // 37
    {6, kText, kStringTidyFree, 0},    // 38
};

void UnwindFrame(std::uintptr_t self, Frame& frame, int state, bool builtBase) {
    String* const slots[] = {&frame.text, &frame.copy, &frame.chars};
    while (state >= 0) {
        const FrameUnwind& entry = kUnwindMap[state];
        if (entry.slot == kObject) {
            if (state != 0 || builtBase) {
                CallThis(entry.destroy, self + entry.offset);
            }
        } else {
            CallThis(entry.destroy, slots[entry.slot]);
        }
        state = entry.toState;
    }
}

void TidyInline(String* s) {
    if (s->ptr != nullptr) {
        msvc6::detail::Release(s->ptr);
    }
    msvc6::detail::Clear(s);
}

bool IsMiddleGroup(std::int32_t mission) { return mission >= kGroupSize && mission < 2 * kGroupSize; }

struct Builder {
    std::uintptr_t self;
    Frame& frame;
    volatile int& state;
    std::uint8_t missionByte;
    std::uint32_t& graphicsSlot;  // graphicsData's argument slot, reused by the original
};

// One text view's text: the text into frame.text, SetText, the string
// destroyed. `firstState` is the state after the string's construction.
// Variant "assign": string(chars) by _Tidy + assign (0x478e01, the upper
// view's 24..47 branch); "copy": by string(const string&, 0, -1, allocator)
// 0x4078a0 with the allocator in graphicsData's slot (all other branches).
// `inlineErase`: the destructor's erase inlined (the upper view's 24..47
// branch), else erase 0x407b10 and an inlined _Tidy(true).
void FillView(Builder& b, std::size_t view, std::uint32_t text, int firstState, bool assignVariant) {
    Frame& frame = b.frame;
    frame.text.allocator = b.missionByte;
    msvc6::String_Tidy(&frame.text, nullptr, 0);
    b.state = firstState;
    if (text != 0) {
        const char* chars = reinterpret_cast<const char*>(text);
        frame.chars.allocator = b.missionByte;
        msvc6::String_Tidy(&frame.chars, nullptr, 0);
        msvc6::String_AssignChars(&frame.chars, nullptr, chars, msvc6::detail::Length(chars));
        if (assignVariant) {
            frame.copy.allocator = b.missionByte;
            b.state = firstState + 1;
            msvc6::String_Tidy(&frame.copy, nullptr, 0);
            msvc6::String_AssignSubstr(&frame.copy, nullptr, &frame.chars, 0, kAll);
        } else {
            b.state = firstState + 1;
            const std::uint8_t slotByte = static_cast<std::uint8_t>(b.graphicsSlot);
            msvc6::String_FromSubstr(&frame.copy, nullptr, &frame.chars, 0, kAll, &slotByte);
        }
        b.state = firstState + 2;
        msvc6::String_AssignSubstr(&frame.text, nullptr, &frame.copy, 0, msvc6::detail::Npos());
        b.state = firstState + 1;
        msvc6::String_Tidy(&frame.copy, nullptr, 1);
        b.state = firstState;
        msvc6::String_Tidy(&frame.chars, nullptr, 1);
    }
    b.state = firstState + 3;
    CallThis(S3RE_CALL(kSetText, CTextView_SetText), b.self + view, &frame.text);
    b.state = firstState + 4;
    if (assignVariant) {
        // 0x478ea4: erase(0, npos) inlined (_Split 0x4020a0, memmove, _Grow,
        // _Eos); the length left is stored in graphicsData's slot.
        const std::uint32_t length = frame.text.len;
        if (length != 0) {
            b.graphicsSlot = 0;  // length - min(length, npos)
        }
        msvc6::detail::Erase(&frame.text, 0, msvc6::detail::Npos());
        b.state = 6;
        msvc6::String_Tidy(&frame.text, nullptr, 1);
    } else {
        msvc6::String_Erase(&frame.text, nullptr, 0, msvc6::detail::Npos());
        b.state = 6;
        TidyInline(&frame.text);
    }
}

// The mission's text id for a view: the 24..47 group with the configured
// variant, the others with any variant.
std::uint32_t MissionText(std::uintptr_t self, std::uint32_t textId, bool middle) {
    const std::uint32_t variant =
        middle ? CallThis(S3RE_CALL(kConfigDword28, GameConfig_Dword28), g_config.address()) : kAnyVariant;
    return CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Field(self, kGraphicsData), textId, variant);
}

bool HasPath(const String* path) {
    const char* empty = texts::kEmpty.c_str();
    return S3RE_CALL(kCompareChars, msvc6::String_CompareChars)(path, nullptr, 0, path->len, empty,
                                                                msvc6::detail::Length(empty)) != 0;
}

std::uint32_t AudioFile(std::int32_t mission) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>((&g_missionBriefingAudio.get()[0])[mission]));
}

}  // namespace

std::uintptr_t __fastcall CCampaignDialog_Construct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                                    std::uint32_t drawThread, std::int32_t mission,
                                                    std::uint32_t mostDerived);
using CampaignConstructFn = decltype(&CCampaignDialog_Construct);

S3RE_HOOK(0x00478b90, CCampaignDialog_Construct, CampaignConstructFn, Original_CCampaignDialog_Construct,
          CCampaignDialog_Construct);

// Purpose: Builds the screen before a campaign mission: its briefing and a
// second text, a picture of the campaign, start and back buttons; asks
// for the mission's CD and plays the spoken briefing, and marks the
// missions of the group up to this one as available (probably).
std::uintptr_t __fastcall CCampaignDialog_Construct(std::uintptr_t self, void*, std::uint32_t graphicsData,
                                                    std::uint32_t drawThread, std::int32_t mission,
                                                    std::uint32_t mostDerived) {
    Frame frame;
    volatile int state = -1;
    volatile bool builtBase = false;
    std::uint32_t graphicsSlot = graphicsData;
    __try {
        if (mostDerived != 0) {
            Field(self, kElementVbPtr) = vbtables::kCCampaignDialog;
            Field(self, kGroupVbPtr) = vbtables::kCCampaignDialog_group;
            CallThis(S3RE_CALL(kElementConstruct, CScreenElement_Construct), self + kElement);
            builtBase = true;
            state = 0;
        }
        std::uint32_t backgroundSlot = 0;
        const std::uint32_t background = *reinterpret_cast<const std::uint32_t*>(CallThis(
            S3RE_CALL(kGuiImage, CGraphicsData_GuiImagePointer), graphicsData, &backgroundSlot, kBackgroundImage));
        const RECT screen{0, 0, kScreenWidth, kScreenHeight};
        S3RE_CALL(kDialogConstruct, CDialog_Construct)(self, nullptr, screen, background, 0);
        Field(self, kDrawThread) = drawThread;
        Field(self, kGraphicsData) = graphicsData;
        state = 1;
        Int(self, kMission) = mission;
        RECT rect{};
        const auto scale = [&](std::int32_t x, std::int32_t y, std::int32_t right, std::int32_t bottom) {
            return CallThis(S3RE_CALL(kScaleBy4, Lobby_ScaleBy4_44c450), self, &rect, x, y, right, bottom);
        };
        CallThis(S3RE_CALL(kTextViewConstruct, CTextView_Construct), self + kBriefingView, scale(21, 15, 175, 72), 1,
                 1);
        state = 2;
        CallThis(S3RE_CALL(kTextViewConstruct, CTextView_Construct), self + kSecondView, scale(83, 83, 175, 135), 0, 1);
        state = 3;
        CallThis(kFrameConstruct, self + kFrame, scale(20, 87, 80, 127), -1, -1);
        state = 4;
        CallThis(S3RE_CALL(kButtonConstruct, CTextButton_ConstructTextId), self + kStartButton,
                 scale(170, 139, 195, 145), kStartText, 0, kButtonStyle, 1);
        state = 5;
        CallThis(S3RE_CALL(kButtonConstruct, CTextButton_ConstructTextId), self + kBackButton,
                 scale(140, 139, 165, 145), kBackText, 0, kButtonStyle, 1);
        state = 6;
        Field(self, kFunctor + 4) = static_cast<std::uint32_t>(self);
        Field(self, kFunctor) = vtables::kCampaignDefaultFunctor;
        Field(self, kFunctor + 8) = kOnStartMission;
        Field(self, kFunctor + 12) = 0;
        Field(self, kFunctor + 16) = 0;
        StoreDialogVtables(self, vtables::kCCampaignDialog, vtables::kCCampaignDialog_group,
                           vtables::kCCampaignDialog_element, kVtorDispBase);

        Builder builder{self, frame, state, static_cast<std::uint8_t>(mission), graphicsSlot};
        // 0x478da1: the upper text view.
        {
            const bool middle = IsMiddleGroup(Int(self, kMission));
            const std::uint32_t text = MissionText(self, (&g_missionBriefingTexts.get()[0])[mission], middle);
            if (middle) {
                graphicsSlot = text;  // the original keeps the text in that slot
            }
            FillView(builder, kBriefingView, text, middle ? 7 : 12, middle);
        }
        CallThis(S3RE_CALL(kScrollTo, CTextView_ScrollTo), self + kBriefingView, 0);
        CallVirtual(ElementAt(self + kBriefingView + 4), kSlotShow, 1);
        // 0x47904a: the lower text view.
        {
            const bool middle = IsMiddleGroup(Int(self, kMission));
            const std::uint32_t text = MissionText(self, (&g_missionSecondTexts.get()[0])[mission], middle);
            FillView(builder, kSecondView, text, middle ? 17 : 22, false);
        }
        CallThis(S3RE_CALL(kScrollTo, CTextView_ScrollTo), self + kSecondView, 0);
        CallVirtual(ElementAt(self + kSecondView + 4), kSlotShow, 1);

        // 0x4792c3: the campaign's picture.
        {
            const std::int32_t current = Int(self, kMission);
            if (current >= kGroupSize && current < 2 * kGroupSize) {
                CallThis(S3RE_CALL(kSetFrame, CStaticFrame_SetFrame), self + kFrame, kFramePictureA,
                         mission - kGroupSize);
            } else if (current >= 2 * kGroupSize && current < 3 * kGroupSize) {
                CallThis(S3RE_CALL(kSetFrame, CStaticFrame_SetFrame), self + kFrame, kFramePictureB,
                         mission - 2 * kGroupSize);
            } else {
                CallThis(S3RE_CALL(kSetFrame, CStaticFrame_SetFrame), self + kFrame, kFramePictureOther, mission);
            }
        }
        Field(self, kBackResult) = 1;
        Field(self, kStartFunctorField) = static_cast<std::uint32_t>(self + kFunctor);
        const std::uintptr_t group = self + kGroupPart;
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kBriefingView));
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kSecondView));
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, self + kFrame);
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kBackButton));
        CallThis(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), group, ElementOf(self, kStartButton));
        CallThis(S3RE_CALL(kSetDefaultButton, CDialog_SetDefaultButton), self, self + kStartButton);
        CallThis(S3RE_CALL(kSetCancelButton, CDialog_SetCancelButton), self, self + kBackButton);

        // 0x4793cb: missions 0..23: the CD, then the spoken briefing.
        {
            const std::int32_t current = Int(self, kMission);
            if (current >= 0 && current < kGroupSize) {
                const std::uint32_t cd =
                    CallThis(S3RE_CALL(kMissionCD, GameConfig_CampaignMissionCD), g_config.address(), current);
                const auto* path = reinterpret_cast<const String*>(CallThis(
                    S3RE_CALL(kPromptForCD, CDrawThread_PromptForCD), Field(self, kDrawThread), &frame.chars, cd, 1));
                state = 27;
                const bool haveCD = HasPath(path);
                state = 28;
                msvc6::String_Erase(&frame.chars, nullptr, 0, msvc6::detail::Npos());
                state = 6;
                msvc6::String_Tidy(&frame.chars, nullptr, 1);
                if (haveCD) {
                    const std::uint32_t kind = CallThis(S3RE_CALL(kMissionCD, GameConfig_CampaignMissionCD),
                                                        g_config.address(), Int(self, kMission));
                    const std::uint32_t index =
                        CallThis(S3RE_CALL(kPathIndex, GameConfig_PathIndexForFileKind), g_config.address(), kind);
                    const auto* folder = reinterpret_cast<const String*>(CallThis(
                        S3RE_CALL(kPathString, GameConfig_PathString), g_config.address(), &frame.chars, index));
                    state = 29;
                    using ConcatFn = String*(__fastcall*)(String*, const String*, std::uint32_t);
                    const String* file = S3RE_CALL(kConcatChars2, msvc6::String_ConcatChars2)(
                        &frame.text, folder, reinterpret_cast<const char*>(AudioFile(Int(self, kMission))));
                    state = 30;
                    CallStd(S3RE_CALL(kPlayBriefingAudio, Menus_PlayBriefingAudio), file);
                    state = 31;
                    msvc6::String_Erase(&frame.text, nullptr, 0, msvc6::detail::Npos());
                    TidyInline(&frame.text);
                    state = 32;
                    msvc6::String_Erase(&frame.chars, nullptr, 0, msvc6::detail::Npos());
                    state = 6;
                    TidyInline(&frame.chars);
                }
            }
        }
        // 0x479569: missions 48..71.
        {
            const std::int32_t current = Int(self, kMission);
            if (current >= 2 * kGroupSize && current < 3 * kGroupSize) {
                const std::uint32_t cd =
                    CallThis(S3RE_CALL(kMissionCD, GameConfig_CampaignMissionCD), g_config.address(), current);
                const auto* path = reinterpret_cast<const String*>(CallThis(
                    S3RE_CALL(kPromptForCD, CDrawThread_PromptForCD), Field(self, kDrawThread), &frame.chars, cd, 1));
                state = 33;
                const bool haveCD = HasPath(path);
                state = 34;
                msvc6::String_Erase(&frame.chars, nullptr, 0, msvc6::detail::Npos());
                state = 6;
                TidyInline(&frame.chars);
                if (haveCD) {
                    const std::uint32_t kind = CallThis(S3RE_CALL(kMissionCD, GameConfig_CampaignMissionCD),
                                                        g_config.address(), Int(self, kMission));
                    const std::uint32_t index =
                        CallThis(S3RE_CALL(kPathIndex, GameConfig_PathIndexForFileKind), g_config.address(), kind);
                    const auto* folder = reinterpret_cast<const String*>(CallThis(
                        S3RE_CALL(kPathString, GameConfig_PathString), g_config.address(), &frame.text, index));
                    state = 35;
                    using ConcatFn = String*(__fastcall*)(String*, const String*, std::uint32_t);
                    const String* file = S3RE_CALL(kConcatChars2, msvc6::String_ConcatChars2)(
                        &frame.chars, folder, reinterpret_cast<const char*>(AudioFile(Int(self, kMission))));
                    state = 36;
                    CallStd(S3RE_CALL(kPlayBriefingAudio, Menus_PlayBriefingAudio), file);
                    state = 37;
                    msvc6::String_Erase(&frame.chars, nullptr, 0, msvc6::detail::Npos());
                    state = 35;
                    msvc6::String_Tidy(&frame.chars, nullptr, 1);
                    state = 38;
                    msvc6::detail::Erase(&frame.text, 0, msvc6::detail::Npos());
                    state = 6;
                    msvc6::String_Tidy(&frame.text, nullptr, 1);
                }
            }
        }
        // 0x479719: the missions of the group up to this one.
        {
            const std::int32_t current = Int(self, kMission);
            if (current < 2 * kGroupSize) {
                for (std::int32_t i = 0; i <= Int(self, kMission) % 8; ++i) {
                    CallThis(S3RE_CALL(kSetCampaignId, GameConfig_SetCampaignId), g_config.address(),
                             Int(self, kMission) / 8 * 8 + i, 1);
                }
            } else {
                for (std::int32_t i = 0; i <= Int(self, kMission) % 12; ++i) {
                    CallThis(S3RE_CALL(kSetCampaignId, GameConfig_SetCampaignId), g_config.address(),
                             12 * ((Int(self, kMission) - 48) / 12 + 4) + i, 1);
                }
            }
        }
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(self, frame, state, builtBase);
        }
    }
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene, every callee a recording stub (the strings passed by contents;
// TextAddress null or a scene text; PromptForCD and PathString build a
// random or empty string in their result); the strings ours on the fake
// heap. One case in four makes the n-th stub throw.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kVbTables = 0x3f00;
constexpr std::size_t kTextAt = 0x3c00;

std::uint32_t __fastcall DialogStub(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     background, mostDerived};
    return dt::LogCall(kDialogConstruct, self, values, 6);
}

std::uint32_t __fastcall ConcatStub(String* self, const String* left, std::uint32_t right) {
    const std::uint32_t values[2] = {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(left)), right};
    dt::LogCall(static_cast<std::uint32_t>(kConcatChars2), static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self)),
                values, 2);
    std::memset(self, 0, sizeof(String));
    msvc6::String_AssignSubstr(self, nullptr, left, 0, msvc6::detail::Npos());
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
}

void MakeString(std::uint32_t at) {
    auto* s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(at));
    std::memset(s, 0, sizeof(String));
    test::Rng& rng = scene::Current().rng;
    if (!rng.Chance(1, 4)) {
        char text[24];
        const std::uint32_t length = 1 + rng.Below(20);
        for (std::uint32_t i = 0; i < length; ++i) {
            text[i] = static_cast<char>('A' + rng.Below(26));
        }
        msvc6::String_AssignChars(s, nullptr, text, length);
    }
}

void Compare(test::Context& ctx, CampaignConstructFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kDialogDestroy, 0>()
        .This<kGuiImage, 2>()
        .This<kScaleBy4, 5>()
        .This<kTextViewConstruct, 3>()
        .This<kTextViewDestroy, 0>()
        .This<kFrameConstruct, 3>()
        .This<kFrameDestroy, 0>()
        .This<kButtonConstruct, 5>()
        .This<kButtonDestroy, 0>()
        .This<kConfigDword28, 0>()
        .This<kTextAddress, 2>()
        .This<kSetText, 1>()
        .This<kScrollTo, 1>()
        .This<kSetFrame, 2>()
        .This<kGroupAddChild, 1>()
        .This<kSetDefaultButton, 1>()
        .This<kSetCancelButton, 1>()
        .This<kMissionCD, 1>()
        .This<kPromptForCD, 3>()
        .This<kPathIndex, 1>()
        .This<kPathString, 2>()
        .Std<kPlayBriefingAudio, 1>()
        .This<kSetCampaignId, 2>()
        .Custom(kDialogConstruct, reinterpret_cast<const void*>(&DialogStub))
        .Custom(kConcatChars2, reinterpret_cast<const void*>(&ConcatStub));
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kSetText), 1u},
                            {static_cast<std::uint32_t>(kPlayBriefingAudio), 1u},
                            {static_cast<std::uint32_t>(kConcatChars2), 1u}};
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kPromptForCD), 1u},
                            {static_cast<std::uint32_t>(kPathString), 1u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kTextAddress) {
            *eax = rng.Chance(1, 5) ? 0 : scene::SceneAt(kTextAt);
        } else if (id == kPromptForCD) {
            MakeString(args[0]);
            *eax = args[0];
        } else if (id == kPathString) {
            MakeString(args[0]);
            *eax = args[0];
        } else if (id == kConfigDword28 || id == kMissionCD || id == kPathIndex) {
            *eax = rng.Below(8);
        }
        return true;
    };
    scene::ThisSlot(0x18, 1);

    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        if (fill.Chance(1, 2)) {
            scene::Put32(kThis + kElementVbPtr, vbtables::kCCampaignDialog);
        } else {
            dt::SceneVbPtr(kThis + kElementVbPtr, kVbTables, static_cast<std::int32_t>(kElement - kElementVbPtr));
        }
        scene::Put32(kThis + kElement, scene::ThisVtableAddress());
        dt::SceneVbPtr(kThis + kBriefingView + 4, kVbTables + 0x10, 0x40);
        dt::SceneVbPtr(kThis + kSecondView + 4, kVbTables + 0x20, 0x44);
        dt::SceneVbPtr(kThis + kStartButton + 4, kVbTables + 0x30, 0x30);
        dt::SceneVbPtr(kThis + kBackButton + 4, kVbTables + 0x40, 0x38);
        scene::PutText(fill, kTextAt);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t graphics = fill.Next32();
        const std::uint32_t draw = fill.Next32();
        const std::int32_t mission =
            fill.Chance(1, 10) ? static_cast<std::int32_t>(fill.Below(8)) - 4 + (fill.Chance(1, 2) ? 0 : 76)
                               : static_cast<std::int32_t>(fill.Below(72));
        const std::uint32_t most = fill.Chance(1, 4) ? 0 : 1 + fill.Below(0x300);
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(60)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = dt::RunCase(initial, options, throwAt, [&] {
            return static_cast<std::uint32_t>(Original_CCampaignDialog_Construct(self, nullptr, graphics, draw, mission, most));
        });
        const scene::Result b = dt::RunCase(initial, options, throwAt, [&] {
            return static_cast<std::uint32_t>(ours(self, nullptr, graphics, draw, mission, most));
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CCampaignDialog", i)) {
            break;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
}

// Wrong: the back button's result 2.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uint32_t graphicsData,
                                         std::uint32_t drawThread, std::int32_t mission, std::uint32_t mostDerived) {
    const std::uintptr_t result = CCampaignDialog_Construct(self, edx, graphicsData, drawThread, mission, mostDerived);
    Field(self, kBackResult) = 2;
    return result;
}

}  // namespace

S3RE_TEST(CampaignDialogConstruct_MatchOriginal) {
    Compare(ctx, &CCampaignDialog_Construct, 600);
}

S3RE_TEST(CampaignDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
