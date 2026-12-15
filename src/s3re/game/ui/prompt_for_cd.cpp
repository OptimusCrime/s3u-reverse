// Menus::CDrawThread::PromptForCD (0x00497040; Dirk\netdialogs.cpp,
// r20-part4). thiscall (String* result, fileKind, embeddedCheck) ret 0xc;
// EAX = result.
//
//   two unused local strings A, B (_Tidy 0x402170; EH states 1, 2);
//   which = GameConfig::PathIndexForFileKind(fileKind) 0x414050; the
//     insert-CD text by it: 0, 4: 0x900b9; 1, 5: 0x900ba; 2: 0x9011e; 3:
//     0x9015e; -1, -3: 0x900f2; -2: 0x9015a; others: the framework's assert
//     (Win32::ThrowAssertmentFailed 0x6119b0, "Invalid switch", line 6254),
//     text 0;
//   until found or cancelled:
//     three strings C1, C2, C3 (string_empty 0x523540; states 3..5);
//     which -1: FindCDByValue 0x4131b0 (0), (1), with g_config.has_mission_cd (2),
//       then with g_config +0x158 (3); -2: (0), then (3) as before; -3: (4),
//       (5) (which becomes the CD found); others: the CD's marker file
//       (assign_cstr_or_empty 0x413d70: S3CD1.DAT, S3CD2.DAT, S3MCD1.DAT,
//       S3QOTA1.DAT (and S3PLUS1.DAT into C2), S3GOLD1.DAT, S3GOLD2.DAT) into
//       C1, C3 = FindCDDrive 0x4137e0 (C1) (temporary, state 6), when C3 ==
//       "" (0x444710) and C2 != "" (0x413ad0) C3 = FindCDDrive(C2) (state
//       7), GameConfig::SetCDDrive 0x412830 (which, C3), found = C3 != "";
//     C3, C2, C1 destroyed (~string 0x401b60);
//     not found: the text (CGraphicsData::TextAddress 0x5faaa0 on +0xf4,
//       variant -1) as a string D (string_default 0x407880, string_cstr
//       0x407a50, string_substr 0x4078a0, assign 0x401d60; states 8..10),
//       ShowMessageBox 0x496d50 (D, 3) (11), cancelled unless it returns 1,
//       D erased (erase 0x407b10, 12) and _Tidy(true);
//     found: DebugLog "CHECK.1" (which, +0x148); for CD 3 while +0x148 is
//       clear and embeddedCheck is set: DebugLog "CHECK.2" (3, 0),
//       found = ProtectCD_RunEmbeddedCheck 0x5b2f70 (g_amazonsCdMarker's
//       text, 0x95) != 0, DebugLog "CHECK.3" (3, +0x148, found); found: +0x148
//       = 1; not: the message 0x9015f the same way (states 13..17), cancelled
//       unless it returns 1; DebugLog "CHECK.4" (3, +0x148, found);
//   g_config.cd_found[0..4] = which; found: result = string_substr(
//     GameConfig::PathString 0x412b00 (which)) (state 18), the path and B
//     erased and freed (19, 20); not found: result = string_from_cstr
//     0x401a10 ("", -1) and ~B (state 1); then ~A.
// The CD check itself (FindCDByValue, FindCDDrive, ProtectCD) is called
// exactly as the original does; nothing is skipped.
// Allocator bytes: A's is an unwritten frame byte (esp+3), the message
// strings' and the found result's come from unwritten frame bytes too; ours
// 0 (docs/reimplementation_notes.md, "Uninitialized stack data in
// general"). The result's is observable to the caller (it is copied with the
// string), known difference.
// Unwinding (funcinfo 0x67ab48, 21 states): state 0 destroys the result
// when its flag is set; the others the local strings (~string 0x401b60 or
// _Tidy_free 0x401d20) as the map gives them. Ours the same in a __finally.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_AssignTextOrEmpty(String* self, void*, const char* s);
String* __fastcall String_Default(String* self, void*, const std::uint8_t* allocator);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
void __fastcall String_Destroy(String* self, void*);
// msvc6/string_search.cpp
std::uint32_t __fastcall String_EqualsText(const String* self, const char* text);
std::uint32_t __fastcall String_NotEqualText(const String* self, const char* text);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config.cpp
msvc6::String* __fastcall GameConfig_PathString(const GameConfig* self, void*, msvc6::String* out, std::uint32_t index);
std::int32_t __fastcall GameConfig_PathIndexForFileKind(GameConfig*, void*, std::int32_t kind);
// framework/game_config_cd.cpp
msvc6::String* __fastcall GameConfig_FindCDDrive(msvc6::String* result, const msvc6::String* file);
msvc6::String* __fastcall GameConfig_SetCDDrive(GameConfig* self, void*, std::int32_t which, const msvc6::String* path);
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_FindCDByValue(GameConfig* self, void*, std::int32_t which);
// framework/protect_cd.cpp
std::int32_t __stdcall ProtectCD_RunEmbeddedCheck(const char* marker, std::uint32_t key);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// logic/draw_data.cpp
msvc6::String* __fastcall String_EmptyHighByteAllocator(msvc6::String* self, void*);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, std::uint32_t a, std::uint32_t c);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kPathIndex = 0x00414050;        // GameConfig::PathIndexForFileKind
constexpr std::uintptr_t kAssertFailed = 0x006119b0;     // Win32::ThrowAssertmentFailed
constexpr std::uintptr_t kStringEmpty = 0x00523540;      // std::string::string_empty
constexpr std::uintptr_t kFindCD = 0x004131b0;           // GameConfig::FindCDByValue
constexpr std::uintptr_t kAssignText = 0x00413d70;       // std::string::assign_cstr_or_empty
constexpr std::uintptr_t kFindCDDrive = 0x004137e0;      // GameConfig::FindCDDrive (fastcall)
constexpr std::uintptr_t kEqualText = 0x00444710;        // std::string::equal_cstr (fastcall)
constexpr std::uintptr_t kNotEqualText = 0x00413ad0;     // std::string::not_equal_cstr (fastcall)
constexpr std::uintptr_t kSetCDDrive = 0x00412830;       // GameConfig::SetCDDrive
constexpr std::uintptr_t kTextAddress = 0x005faaa0;      // CGraphicsData::TextAddress
constexpr std::uintptr_t kStringDefault = 0x00407880;    // std::string::string_default
constexpr std::uintptr_t kStringFromText = 0x00407a50;   // std::string::string_cstr
constexpr std::uintptr_t kStringSubstr = 0x004078a0;     // std::string::string_substr
constexpr std::uintptr_t kStringErase = 0x00407b10;      // std::string::erase
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;   // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kProtectCD = 0x005b2f70;        // ProtectCD_RunEmbeddedCheck (stdcall)
constexpr std::uintptr_t kPathString = 0x00412b00;       // GameConfig::PathString
constexpr std::uintptr_t kStringFromChars = 0x00401a10;  // std::string::string_from_cstr
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);    // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);   // std::string::_Tidy(true)

constexpr std::size_t kGraphicsData = 0xf4;     // CDrawThread: CGraphicsData*
constexpr std::size_t kEmbeddedChecked = 0x148;  // CDrawThread: the embedded check passed (byte)

constexpr std::uint32_t kAssertLine = 6254;
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kMessageButtons = 3;
constexpr std::uint32_t kMessageOk = 1;
constexpr std::int32_t kAmazonsCD = 3;
constexpr std::uint32_t kProtectCookie = 0x95;
constexpr std::uint32_t kEmbeddedCheckFailedText = 0x9015f;  // raw-ok: a text id

// The CD indices of GameConfig::PathIndexForFileKind (negative: any of a
// set).
constexpr std::int32_t kAnyMainCD = -1;     // CD 1, 2 or the mission CD
constexpr std::int32_t kAnyCDOrAmazons = -2;
constexpr std::int32_t kAnyGoldCD = -3;     // Gold Edition CD 1 or 2

// The original's local strings (frame offsets after the prologue).
struct Frame {
    String a;        // +0x8c, unused
    String b;        // +0x7c, unused
    String marker;   // +0x28 (C1)
    String marker2;  // +0x4c (C2)
    String drive;    // +0x3c (C3)
    String found;    // +0xdc (T)
    String found2;   // +0xbc (T2)
    String message;  // +0x6c (D)
    String text;     // +0xac (E)
    String copy;     // +0x9c (F)
    String message2;  // +0x5c (D'), also the path (P)
    String text2;    // +0xec (E')
    String copy2;    // +0xcc (F')
};

struct FrameUnwind {
    int toState;
    String Frame::*slot;  // null: the result (state 0)
    std::uintptr_t destroy;
};

const FrameUnwind kUnwindMap[] = {
    {-1, nullptr, kStringDestroy},                // 0: the result, when constructed
    {0, &Frame::a, kStringDestroy},               // 1
    {1, &Frame::b, kStringDestroy},               // 2
    {2, &Frame::marker, kStringDestroy},          // 3
    {3, &Frame::marker2, kStringDestroy},         // 4
    {4, &Frame::drive, kStringDestroy},           // 5
    {5, &Frame::found, kStringDestroy},           // 6
    {5, &Frame::found2, kStringDestroy},          // 7
    {2, &Frame::message, kStringTidyFree},        // 8
    {8, &Frame::text, kStringTidyFree},           // 9
    {9, &Frame::copy, kStringTidyFree},           // 10
    {2, &Frame::message, kStringDestroy},         // 11
    {2, &Frame::message, kStringTidyFree},        // 12
    {2, &Frame::message2, kStringTidyFree},       // 13
    {13, &Frame::text2, kStringTidyFree},         // 14
    {14, &Frame::copy2, kStringTidyFree},         // 15
    {2, &Frame::message2, kStringDestroy},        // 16
    {2, &Frame::message2, kStringTidyFree},       // 17
    {2, &Frame::message2, kStringDestroy},        // 18 (the path)
    {2, &Frame::message2, kStringTidyFree},       // 19
    {1, &Frame::b, kStringTidyFree},              // 20
};

void UnwindFrame(Frame& frame, String* result, bool resultBuilt, int state) {
    while (state >= 0) {
        const FrameUnwind& entry = kUnwindMap[state];
        if (entry.slot == nullptr) {
            if (resultBuilt) {
                CallThis(entry.destroy, result);
            }
        } else {
            CallThis(entry.destroy, &(frame.*entry.slot));
        }
        state = entry.toState;
    }
}

std::uint32_t InsertCDText(std::int32_t which) {
    switch (which) {
        case 0:
        case 4:
            return 0x900b9;
        case 1:
        case 5:
            return 0x900ba;
        case 2:
            return 0x9011e;
        case 3:
            return 0x9015e;
        case kAnyMainCD:
        case kAnyGoldCD:
            return 0x900f2;
        case kAnyCDOrAmazons:
            return 0x9015a;
        default: {
            S3RE_CALL(kAssertFailed, Win32_ThrowAssertmentFailed)(texts::kNetdialogsInvalidSwitch.c_str(),
                                                                  texts::kNetdialogsFile.c_str(), kAssertLine);
            return 0;
        }
    }
}

bool FindCD(std::int32_t index) {
    return static_cast<std::uint8_t>(
               CallThis(S3RE_CALL(kFindCD, GameConfig_FindCDByValue), g_config.address(), index)) != 0;
}

template <typename F>
bool EqualsEmpty(F fn, const String* s) {
    using CompareFn = std::uint32_t(__fastcall*)(const String*, const char*);
    return static_cast<std::uint8_t>(reinterpret_cast<CompareFn>(fn)(s, texts::kEmpty.c_str())) != 0;
}

const String* FindCDDrive(String* result, const String* file) {
    return S3RE_CALL(kFindCDDrive, GameConfig_FindCDDrive)(result, file);
}

// One message box with a text id: the text as a string (built from the
// text through two temporaries), the box, the string destroyed. States
// first .. first + 4. True when it returned anything but OK (cancelled).
bool AskWithText(std::uintptr_t self, std::uint32_t textId, String& message, String& text, String& copy,
                 volatile int& state, int first) {
    const std::uint32_t chars =
        CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Field(self, kGraphicsData), textId, kAnyVariant);
    const std::uint8_t frameByte = 0;
    CallThis(S3RE_CALL(kStringDefault, msvc6::String_Default), &message, &frameByte);
    state = first;
    if (chars != 0) {
        const auto* built = reinterpret_cast<const String*>(
            CallThis(S3RE_CALL(kStringFromText, msvc6::String_FromText), &text, chars, &frameByte));
        state = first + 1;
        const auto* copied = reinterpret_cast<const String*>(
            CallThis(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), &copy, built, 0, kAll, &frameByte));
        state = first + 2;
        msvc6::String_AssignSubstr(&message, nullptr, copied, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&copy, nullptr, 1);
        msvc6::String_Tidy(&text, nullptr, 1);
    }
    state = first + 3;
    const bool cancelled = CallThis(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox), self, &message,
                                    kMessageButtons) != kMessageOk;
    state = first + 4;
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &message, 0, msvc6::detail::Npos());
    state = 2;
    msvc6::String_Tidy(&message, nullptr, 1);
    return cancelled;
}

// Looks for the CD `which` stands for; true when found (`which` then the
// CD found where it stood for a set).
bool LookForCD(Frame& frame, std::int32_t& which, volatile int& state) {
    // 0x497176: the three strings.
    CallThis(S3RE_CALL(kStringEmpty, String_EmptyHighByteAllocator), &frame.marker);
    state = 3;
    CallThis(S3RE_CALL(kStringEmpty, String_EmptyHighByteAllocator), &frame.marker2);
    state = 4;
    CallThis(S3RE_CALL(kStringEmpty, String_EmptyHighByteAllocator), &frame.drive);
    state = 5;
    bool found = false;
    bool tryAmazons = false;
    if (which == kAnyMainCD) {
        if ((found = FindCD(0))) {
            which = 0;
        } else if ((found = FindCD(1))) {
            which = 1;
        } else if (g_config->has_mission_cd != 0 && (found = FindCD(2))) {
            which = 2;
        } else {
            tryAmazons = true;
        }
    } else if (which == kAnyCDOrAmazons) {
        if ((found = FindCD(0))) {
            which = 0;
        } else {
            tryAmazons = true;
        }
    } else if (which == kAnyGoldCD) {
        if ((found = FindCD(4))) {
            which = 4;
        } else if ((found = FindCD(5))) {
            which = 5;
        }
    } else {
        // 0x497294: the CD's marker file on any drive.
        const GameText* marker = nullptr;
        switch (which) {
            case 0: marker = &texts::kMarkerCD1; break;
            case 1: marker = &texts::kMarkerCD2; break;
            case 2: marker = &texts::kMarkerMissionCD; break;
            case 3: marker = &texts::kMarkerAmazonsCD; break;
            case 4: marker = &texts::kMarkerGoldCD1; break;
            case 5: marker = &texts::kMarkerGoldCD2; break;
            default: break;
        }
        if (marker != nullptr) {
            CallThis(S3RE_CALL(kAssignText, msvc6::String_AssignTextOrEmpty), &frame.marker, marker->c_str());
        }
        if (which == 3) {
            CallThis(S3RE_CALL(kAssignText, msvc6::String_AssignTextOrEmpty), &frame.marker2,
                     texts::kMarkerPlusCD.c_str());
        }
        const String* drive = FindCDDrive(&frame.found, &frame.marker);
        state = 6;
        msvc6::String_AssignSubstr(&frame.drive, nullptr, drive, 0, msvc6::detail::Npos());
        state = 5;
        CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &frame.found);
        if (EqualsEmpty(S3RE_CALL(kEqualText, msvc6::String_EqualsText), &frame.drive) &&
            EqualsEmpty(S3RE_CALL(kNotEqualText, msvc6::String_NotEqualText), &frame.marker2)) {
            const String* drive2 = FindCDDrive(&frame.found2, &frame.marker2);
            state = 7;
            msvc6::String_AssignSubstr(&frame.drive, nullptr, drive2, 0, msvc6::detail::Npos());
            state = 5;
            CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &frame.found2);
        }
        CallThis(S3RE_CALL(kSetCDDrive, GameConfig_SetCDDrive), g_config.address(), which, &frame.drive);
        found = EqualsEmpty(S3RE_CALL(kNotEqualText, msvc6::String_NotEqualText), &frame.drive);
    }
    // 0x497226: the Amazons CD.
    if (tryAmazons && g_config->has_amazons != 0 && (found = FindCD(kAmazonsCD))) {
        which = kAmazonsCD;
    }
    // 0x4973b6
    state = 4;
    CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &frame.drive);
    state = 3;
    CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &frame.marker2);
    state = 2;
    CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &frame.marker);
    return found;
}

}  // namespace

String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void* edx, String* result, std::uint32_t fileKind,
                                           std::uint32_t embeddedCheck);
using PromptForCDFn = decltype(&CDrawThread_PromptForCD);

S3RE_HOOK(0x00497040, CDrawThread_PromptForCD, PromptForCDFn, Original_CDrawThread_PromptForCD,
          CDrawThread_PromptForCD);

// Purpose: Makes sure the CD a file kind needs is in a drive: looks for
// it, asks the player to insert it until it is found or the player cancels,
// runs the embedded copy protection check for the Amazons CD, and returns
// the CD's path (empty when cancelled).
String* __fastcall CDrawThread_PromptForCD(std::uintptr_t self, void*, String* result, std::uint32_t fileKind,
                                           std::uint32_t embeddedCheck) {
    Frame frame;
    std::memset(static_cast<void*>(&frame), 0, sizeof(frame));
    volatile int state = -1;
    volatile bool resultBuilt = false;
    __try {
        frame.a.allocator = 0;
        msvc6::String_Tidy(&frame.a, nullptr, 0);
        bool cancelled = false;
        frame.b.allocator = 0;
        state = 1;
        bool found = false;
        msvc6::String_Tidy(&frame.b, nullptr, 0);
        state = 2;
        std::int32_t which = static_cast<std::int32_t>(
            CallThis(S3RE_CALL(kPathIndex, GameConfig_PathIndexForFileKind), g_config.address(), fileKind));
        const std::uint32_t insertText = InsertCDText(which);

        // 0x49716a: until found or cancelled.
        while (!cancelled) {
            found = LookForCD(frame, which, state);
            if (!found) {
                if (AskWithText(self, insertText, frame.message, frame.text, frame.copy, state, 8)) {
                    cancelled = true;
                }
                continue;
            }
            // 0x4974e7
            GameDebugLog(texts::kCdCheck1, which, static_cast<std::uint32_t>(Byte(self, kEmbeddedChecked)));
            if (which == kAmazonsCD && Byte(self, kEmbeddedChecked) == 0 &&
                static_cast<std::uint8_t>(embeddedCheck) != 0) {
                GameDebugLog(texts::kCdCheck2, which, 0);
                const String& marker = g_amazonsCdMarker.get();
                const char* markerText = marker.ptr != nullptr ? marker.ptr : &g_stringNullBuffer.get()[0];
                found = CallStd(S3RE_CALL(kProtectCD, ProtectCD_RunEmbeddedCheck), markerText, kProtectCookie) != 0;
                const std::uint32_t foundFlag = found ? 1u : 0u;
                GameDebugLog(texts::kCdCheck3, kAmazonsCD, static_cast<std::uint32_t>(Byte(self, kEmbeddedChecked)),
                             foundFlag);
                if (found) {
                    Byte(self, kEmbeddedChecked) = 1;
                } else if (AskWithText(self, kEmbeddedCheckFailedText, frame.message2, frame.text2, frame.copy2,
                                       state, 13)) {
                    cancelled = true;
                }
                GameDebugLog(texts::kCdCheck4, kAmazonsCD, static_cast<std::uint32_t>(Byte(self, kEmbeddedChecked)),
                             foundFlag);
            }
            if (found) {
                break;
            }
        }

        // 0x49769b
        for (std::uint32_t& index : g_config->cd_found) {
            index = static_cast<std::uint32_t>(which);
        }
        if (found) {
            const auto* path = reinterpret_cast<const String*>(
                CallThis(S3RE_CALL(kPathString, GameConfig_PathString), g_config.address(), &frame.message2, which));
            state = 18;
            const std::uint8_t frameByte = 0;
            CallThis(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), result, path, 0, kAll, &frameByte);
            resultBuilt = true;
            state = 19;
            CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &frame.message2, 0, msvc6::detail::Npos());
            msvc6::String_Tidy(&frame.message2, nullptr, 1);
            state = 20;
            CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &frame.b, 0, msvc6::detail::Npos());
            msvc6::String_Tidy(&frame.b, nullptr, 1);
        } else {
            CallThis(S3RE_CALL(kStringFromChars, msvc6::String_FromChars), result, texts::kEmpty.c_str(), kAll);
            resultBuilt = true;
            state = 1;
            CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &frame.b);
        }
        state = 0;
        CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &frame.a);
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(frame, result, resultBuilt, state);
        }
    }
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the draw thread and the
// result in the scene; the CD search (FindCDByValue, FindCDDrive), the copy
// protection check, the message boxes, TextAddress, PathString, SetCDDrive,
// the assert and DebugLog are recording stubs with random results (never
// the real CD check); g_config's flags random, its CD indices copied into
// the scene after each run and restored. One case in four makes the n-th
// stub throw.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kResult = 0x400;
constexpr std::size_t kConfigCopy = 0x440;
constexpr std::size_t kTextAt = 0x3c00;
constexpr std::uintptr_t kDebugLog = 0x00428720;

void MakeString(std::uint32_t at) {
    auto* s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(at));
    std::memset(s, 0, sizeof(String));
    test::Rng& rng = scene::Current().rng;
    if (!rng.Chance(1, 3)) {
        char text[24];
        const std::uint32_t length = 1 + rng.Below(20);
        for (std::uint32_t i = 0; i < length; ++i) {
            text[i] = static_cast<char>('A' + rng.Below(26));
        }
        msvc6::String_AssignChars(s, nullptr, text, length);
    }
}

String* __fastcall FindCDDriveStub(String* result, const String* file) {
    const std::uint32_t values[1] = {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(file))};
    dt::LogCall(static_cast<std::uint32_t>(kFindCDDrive), 0, values, 1);
    MakeString(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(result)));
    return result;
}

void __fastcall AssertStub(const char* expression, const char* file, std::uint32_t line) {
    const std::uint32_t values[3] = {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(expression)),
                                     static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(file)), line};
    dt::LogCall(static_cast<std::uint32_t>(kAssertFailed), 0, values, 3);
}

// DebugLog (cdecl, variadic): the format and the arguments its formats here
// have (2 or 3).
std::uint32_t __cdecl DebugLogStub(const char* format, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const std::uint32_t address = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(format));
    const bool three = address == texts::kCdCheck3.address() || address == texts::kCdCheck4.address();
    const std::uint32_t values[4] = {address, a, b, three ? c : 0};
    return dt::LogCall(static_cast<std::uint32_t>(kDebugLog), 0, values, three ? 4 : 3);
}

struct ConfigFlags {
    std::uint8_t has_mission_cd;
    std::uint8_t amazons;
    std::uint32_t indices[5];
};

ConfigFlags SaveConfig() {
    ConfigFlags saved{g_config->has_mission_cd, g_config->has_amazons, {}};
    std::memcpy(saved.indices, g_config->cd_found, sizeof(saved.indices));
    return saved;
}

void RestoreConfig(const ConfigFlags& saved) {
    g_config->has_mission_cd = saved.has_mission_cd;
    g_config->has_amazons = saved.amazons;
    std::memcpy(g_config->cd_found, saved.indices, sizeof(saved.indices));
}

void Compare(test::Context& ctx, PromptForCDFn ours, int cases) {
    const ConfigFlags saved = SaveConfig();
    {
        dt::Stubs stubs;
        stubs.This<kPathIndex, 1>()
            .This<kFindCD, 1>()
            .This<kSetCDDrive, 2>()
            .This<kTextAddress, 2>()
            .This<kShowMessageBox, 2>()
            .Std<kProtectCD, 2>()
            .This<kPathString, 2>()
            .Custom(kFindCDDrive, reinterpret_cast<const void*>(&FindCDDriveStub))
            .Custom(kAssertFailed, reinterpret_cast<const void*>(&AssertStub))
            .Custom(kDebugLog, reinterpret_cast<const void*>(&DebugLogStub));
        dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kSetCDDrive), 2u},
                                {static_cast<std::uint32_t>(kShowMessageBox), 1u},
                                {static_cast<std::uint32_t>(kFindCDDrive), 1u}};
        dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kPathString), 1u}};
        dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
            test::Rng& rng = scene::Current().rng;
            const std::uint32_t junk = rng.Next32() & 0xffffff00u;
            if (id == kPathIndex) {
                *eax = static_cast<std::uint32_t>(static_cast<std::int32_t>(rng.Below(11)) - 4);
            } else if (id == kFindCD) {
                *eax = junk | (rng.Chance(1, 4) ? 1u : 0u);
            } else if (id == kTextAddress) {
                *eax = rng.Chance(1, 5) ? 0 : scene::SceneAt(kTextAt);
            } else if (id == kShowMessageBox) {
                *eax = rng.Chance(2, 3) ? kMessageOk : rng.Below(4);
            } else if (id == kProtectCD) {
                *eax = rng.Chance(1, 2) ? 0 : rng.Next32() | 1u;
            } else if (id == kPathString) {
                MakeString(args[0]);
                *eax = args[0];
            }
            return true;
        };

        static std::uint8_t initial[scene::kSceneBytes];
        for (int i = 0; i < cases; ++i) {
            test::Rng fill(ctx.rng().Next64());
            std::uint8_t* s = scene::Current().scene;
            fill.Fill(s, scene::kSceneBytes);
            s[kThis + kEmbeddedChecked] = fill.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(fill.Next32());
            scene::PutText(fill, kTextAt);
            std::memcpy(initial, s, sizeof(initial));
            const std::uint32_t self = scene::SceneAt(kThis);
            auto* result = reinterpret_cast<String*>(static_cast<std::uintptr_t>(scene::SceneAt(kResult)));
            const std::uint32_t kind = fill.Next32();
            const std::uint32_t check = (fill.Next32() & 0xffffff00u) | (fill.Chance(1, 2) ? 0u : 1u);
            const std::uint8_t flag150 = fill.Chance(1, 2) ? 0 : 1;
            const std::uint8_t flag158 = fill.Chance(1, 2) ? 0 : 1;
            const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(30)) : -1;
            scene::RunOptions options;
            options.seed = fill.Next64();
            const auto run = [&](PromptForCDFn fn) {
                return dt::RunCase(initial, options, throwAt, [&] {
                    g_config->has_mission_cd = flag150;
                    g_config->has_amazons = flag158;
                    std::memset(g_config->cd_found, 0xcc, sizeof(g_config->cd_found));
                    const auto eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                        fn(self, nullptr, result, kind, check)));
                    std::memcpy(scene::ScenePtr(kConfigCopy), g_config->cd_found, sizeof(g_config->cd_found));
                    result->allocator = 0;  // an unwritten frame byte of the original's (see above)
                    return eax;
                });
            };
            const scene::Result a = run(Original_CDrawThread_PromptForCD);
            const scene::Result b = run(ours);
            if (!scene::Same(ctx, a, b, 0xffffffffu, "PromptForCD", i)) {
                dt::ReportLogDifference(ctx, a, b);
                break;
            }
        }
        dt::Ctl().effect = nullptr;
        dt::Ctl().stringArgs.clear();
        dt::Ctl().outputArgs.clear();
    }
    RestoreConfig(saved);
}

// Wrong: the embedded check's flag not set.
String* __fastcall WrongPromptForCD(std::uintptr_t self, void* edx, String* result, std::uint32_t fileKind,
                                    std::uint32_t embeddedCheck) {
    String* answer = CDrawThread_PromptForCD(self, edx, result, fileKind, embeddedCheck);
    Byte(self, kEmbeddedChecked) = 0;
    return answer;
}

}  // namespace

S3RE_TEST(PromptForCD_MatchOriginal) {
    Compare(ctx, &CDrawThread_PromptForCD, 1500);
}

S3RE_TEST(PromptForCD_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongPromptForCD, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
