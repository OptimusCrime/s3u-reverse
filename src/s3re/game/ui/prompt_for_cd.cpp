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
//   g_config.cd_copies[0..4] = which; found: result = string_substr(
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
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
void __fastcall String_Destroy(String* self, void*);
// msvc6/string_search.cpp
std::uint8_t __fastcall String_EqualsText(const String* self, const char* text);
std::uint32_t __fastcall String_NotEqualText(const String* self, const char* text);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config.cpp
// framework/game_config_cd.cpp
msvc6::String* __fastcall GameConfig_FindCDDrive(msvc6::String* result, const msvc6::String* file);
// framework/game_config_fields.cpp
// framework/protect_cd.cpp
std::int32_t __stdcall ProtectCD_RunEmbeddedCheck(const char* marker, std::uint32_t key);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
// graphics/graphics_helpers.cpp
// logic/draw_data.cpp
msvc6::String* __fastcall String_EmptyHighByteAllocator(msvc6::String* self, void*);
// ui/menu_thread_members.cpp

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kAssertFailed = 0x006119b0;     // Win32::ThrowAssertmentFailed
constexpr std::uintptr_t kStringEmpty = 0x00523540;      // std::string::string_empty
constexpr std::uintptr_t kFindCDDrive = 0x004137e0;      // GameConfig::FindCDDrive (fastcall)
constexpr std::uintptr_t kEqualText = 0x00444710;        // std::string::equal_cstr (fastcall)
constexpr std::uintptr_t kNotEqualText = 0x00413ad0;     // std::string::not_equal_cstr (fastcall)
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;   // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kProtectCD = 0x005b2f70;        // ProtectCD_RunEmbeddedCheck (stdcall)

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
    StringUndo undo;
};

constexpr StringUndo kDestroy = StringUndo::kDestroy;
constexpr StringUndo kTidyFree = StringUndo::kTidyFree;

constexpr FrameUnwind kUnwindMap[] = {
    {-1, nullptr, kDestroy},                // 0: the result, when constructed
    {0, &Frame::a, kDestroy},               // 1
    {1, &Frame::b, kDestroy},               // 2
    {2, &Frame::marker, kDestroy},          // 3
    {3, &Frame::marker2, kDestroy},         // 4
    {4, &Frame::drive, kDestroy},           // 5
    {5, &Frame::found, kDestroy},           // 6
    {5, &Frame::found2, kDestroy},          // 7
    {2, &Frame::message, kTidyFree},        // 8
    {8, &Frame::text, kTidyFree},           // 9
    {9, &Frame::copy, kTidyFree},           // 10
    {2, &Frame::message, kDestroy},         // 11
    {2, &Frame::message, kTidyFree},        // 12
    {2, &Frame::message2, kTidyFree},       // 13
    {13, &Frame::text2, kTidyFree},         // 14
    {14, &Frame::copy2, kTidyFree},         // 15
    {2, &Frame::message2, kDestroy},        // 16
    {2, &Frame::message2, kTidyFree},       // 17
    {2, &Frame::message2, kDestroy},        // 18 (the path)
    {2, &Frame::message2, kTidyFree},       // 19
    {1, &Frame::b, kTidyFree},              // 20
};

void UnwindFrame(Frame& frame, String* result, bool resultBuilt, int state) {
    while (state >= 0) {
        const FrameUnwind& entry = kUnwindMap[state];
        if (entry.slot == nullptr) {
            if (resultBuilt) {
                Undo(*result, entry.undo);
            }
        } else {
            Undo(frame.*entry.slot, entry.undo);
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
               g_config.get().FindCDByValue(index)) != 0;
}

template <typename F>
bool EqualsEmpty(F fn, const String* s) {
    return static_cast<std::uint8_t>(fn(s, texts::kEmpty.c_str())) != 0;
}

const String* FindCDDrive(String* result, const String* file) {
    return S3RE_CALL(kFindCDDrive, GameConfig_FindCDDrive)(result, file);
}

// One message box with a text id: the text as a string (built from the
// text through two temporaries), the box, the string destroyed. States
// first .. first + 4. True when it returned anything but OK (cancelled).
bool AskWithText(menus::CDrawThread* self, std::uint32_t textId, String& message, String& text, String& copy,
                 volatile int& state, int first) {
    const char* const chars =
        self->graphics->TextAddress(textId, kAnyVariant);
    const std::uint8_t frameByte = 0;
    message.Default(&frameByte);
    state = first;
    if (chars != nullptr) {
        const auto* built = text.FromText(chars, &frameByte);
        state = first + 1;
        const auto* copied = copy.FromSubstr(built, 0, kAll, &frameByte);
        state = first + 2;
        msvc6::String_AssignSubstr(&message, nullptr, copied, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&copy, nullptr, 1);
        msvc6::String_Tidy(&text, nullptr, 1);
    }
    state = first + 3;
    const bool cancelled = self->ShowMessageBox(&message,
                                    kMessageButtons) != kMessageOk;
    state = first + 4;
    message.Erase(0, msvc6::detail::Npos());
    state = 2;
    msvc6::String_Tidy(&message, nullptr, 1);
    return cancelled;
}

// Looks for the CD `which` stands for; true when found (`which` then the
// CD found where it stood for a set).
bool LookForCD(Frame& frame, std::int32_t& which, volatile int& state) {
    // 0x497176: the three strings.
    S3RE_CALL(kStringEmpty, String_EmptyHighByteAllocator)(&frame.marker, nullptr);
    state = 3;
    S3RE_CALL(kStringEmpty, String_EmptyHighByteAllocator)(&frame.marker2, nullptr);
    state = 4;
    S3RE_CALL(kStringEmpty, String_EmptyHighByteAllocator)(&frame.drive, nullptr);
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
            frame.marker.AssignTextOrEmpty(marker->c_str());
        }
        if (which == 3) {
            frame.marker2.AssignTextOrEmpty(texts::kMarkerPlusCD.c_str());
        }
        const String* drive = FindCDDrive(&frame.found, &frame.marker);
        state = 6;
        msvc6::String_AssignSubstr(&frame.drive, nullptr, drive, 0, msvc6::detail::Npos());
        state = 5;
        frame.found.Destroy();
        if (EqualsEmpty(S3RE_CALL(kEqualText, msvc6::String_EqualsText), &frame.drive) &&
            EqualsEmpty(S3RE_CALL(kNotEqualText, msvc6::String_NotEqualText), &frame.marker2)) {
            const String* drive2 = FindCDDrive(&frame.found2, &frame.marker2);
            state = 7;
            msvc6::String_AssignSubstr(&frame.drive, nullptr, drive2, 0, msvc6::detail::Npos());
            state = 5;
            frame.found2.Destroy();
        }
        g_config.get().SetCDDrive(which, &frame.drive);
        found = EqualsEmpty(S3RE_CALL(kNotEqualText, msvc6::String_NotEqualText), &frame.drive);
    }
    // 0x497226: the Amazons CD.
    if (tryAmazons && g_config->has_amazons != 0 && (found = FindCD(kAmazonsCD))) {
        which = kAmazonsCD;
    }
    // 0x4973b6
    state = 4;
    frame.drive.Destroy();
    state = 3;
    frame.marker2.Destroy();
    state = 2;
    frame.marker.Destroy();
    return found;
}

}  // namespace

String* __fastcall MenuDrawThread_PromptForCD(menus::CDrawThread* self, void* edx, String* result, std::uint32_t fileKind,
                                           std::uint32_t embeddedCheck);
using PromptForCDFn = decltype(&MenuDrawThread_PromptForCD);

S3RE_HOOK(0x00497040, MenuDrawThread_PromptForCD, PromptForCDFn, Original_MenuDrawThread_PromptForCD,
          MenuDrawThread_PromptForCD);

// Purpose: Makes sure the CD a file kind needs is in a drive: looks for
// it, asks the player to insert it until it is found or the player cancels,
// runs the embedded copy protection check for the Amazons CD, and returns
// the CD's path (empty when cancelled).
String* __fastcall MenuDrawThread_PromptForCD(menus::CDrawThread* self, void*, String* result, std::uint32_t fileKind,
                                           std::uint32_t embeddedCheck) {
    Frame frame;
    std::memset(static_cast<void*>(&frame), 0, sizeof(frame));
    volatile int state = -1;
    volatile bool resultBuilt = false;
    S3RE_TRY {
        frame.a.allocator = 0;
        msvc6::String_Tidy(&frame.a, nullptr, 0);
        bool cancelled = false;
        frame.b.allocator = 0;
        state = 1;
        bool found = false;
        msvc6::String_Tidy(&frame.b, nullptr, 0);
        state = 2;
        std::int32_t which = static_cast<std::int32_t>(static_cast<std::uint32_t>(
            g_config.get().PathIndexForFileKind(fileKind)));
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
            GameDebugLog(texts::kCdCheck1, which, static_cast<std::uint32_t>(self->unk148));
            if (which == kAmazonsCD && self->unk148 == 0 &&
                static_cast<std::uint8_t>(embeddedCheck) != 0) {
                GameDebugLog(texts::kCdCheck2, which, 0);
                const String& marker = g_amazonsCdMarker.get();
                const char* markerText = marker.ptr != nullptr ? marker.ptr : &g_stringNullBuffer.get()[0];
                found = static_cast<std::uint32_t>(S3RE_CALL(kProtectCD, ProtectCD_RunEmbeddedCheck)(markerText, kProtectCookie)) != 0;
                const std::uint32_t foundFlag = found ? 1u : 0u;
                GameDebugLog(texts::kCdCheck3, kAmazonsCD, static_cast<std::uint32_t>(self->unk148),
                             foundFlag);
                if (found) {
                    self->unk148 = 1;
                } else if (AskWithText(self, kEmbeddedCheckFailedText, frame.message2, frame.text2, frame.copy2,
                                       state, 13)) {
                    cancelled = true;
                }
                GameDebugLog(texts::kCdCheck4, kAmazonsCD, static_cast<std::uint32_t>(self->unk148),
                             foundFlag);
            }
            if (found) {
                break;
            }
        }

        // 0x49769b
        for (std::uint32_t& index : g_config->cd_copies) {
            index = static_cast<std::uint32_t>(which);
        }
        if (found) {
            const auto* path = g_config.get().PathString(&frame.message2, which);
            state = 18;
            const std::uint8_t frameByte = 0;
            result->FromSubstr(path, 0, kAll, &frameByte);
            resultBuilt = true;
            state = 19;
            frame.message2.Erase(0, msvc6::detail::Npos());
            msvc6::String_Tidy(&frame.message2, nullptr, 1);
            state = 20;
            frame.b.Erase(0, msvc6::detail::Npos());
            msvc6::String_Tidy(&frame.b, nullptr, 1);
        } else {
            result->FromChars(texts::kEmpty.c_str(), kAll);
            resultBuilt = true;
            state = 1;
            frame.b.Destroy();
        }
        state = 0;
        frame.a.Destroy();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            UnwindFrame(frame, result, resultBuilt, state);
        }
    } S3RE_END;
    return result;
}

}  // namespace s3re::game
