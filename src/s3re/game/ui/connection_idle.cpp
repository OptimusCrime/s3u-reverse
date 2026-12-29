// Menus::priv::CConnectionDialog::OnIdle (0x0047e270; Dirk\netdialogs.cpp,
// r20-part4). thiscall (unused) ret 4; EAX left over (ours 0; the caller,
// the dialog's idle dispatch, ignores it).
//
// The shared data (CMenuSharedData) is +0xc0, the draw thread +0xc4, the
// graphics data +0xc8; the lists: connections +0x144, games +0x148,
// players +0x14c; the status text +0x16c; the dialog's copy of the running
// sessions +0x200 (a Watcom vector of 0x60-byte CRunningSession records,
// buffer +8, count +0x14).
//
//   strings `message` and `line` (allocator: an unwritten frame byte);
//   the error flag (+0x70) and code (+0x6c) read under the lock;
//   when flagged: unless the code is 0x88770118 (DPERR_USERCANCEL) or
//     0x88770136, the message "DirectPlay error: " + ErrorCodeToString
//     0x5c0430 (concat 0x408e50) in a message box; then under the lock
//     the flag cleared, the net state +0xc = the requested one +8, the
//     shared event pulsed (PulseEvent; ThrowWin32Error 0x610de0 with an
//     empty string on failure);
//   under the lock (state 9):
//     an empty connection list in net state >= 1 (+8, signed) gets the
//       connection shortcuts' (+0x18, 64-byte records, count +0x2c) short
//       names; a TCP/IP service provider (+0x7c, GetServiceProvider
//       0x5bac80 == DPSPGUID_TCPIP) shows the address controls (group
//       slot 0 on the element of +0x154 and on +0x168), selects nothing,
//       then the first TCP/IP shortcut; otherwise the shortcut equal to
//       +0x7c (the vector's find, vtable slot 3) or nothing;
//     the session copy = shared +0x34 (Resize(0) 0x463bc0, Assign
//       0x463b80) unless it's the same object;
//     the game list cleared and refilled: each session's name
//       (CRunningSession::GetName 0x5bb210), for the same build
//       (+0x40/+0x44 == g_buildInfo) " " + text 0x9016b appended when its
//       +0x4c bit 0 is set, otherwise " (" + version / 100 + "." +
//       version % 100 + ")" (+0x48; _itoa 0x621380 radix 10); AddItem;
//     the game list's selection: the session equal to shared +0xcc (find)
//       or none;
//     the player list cleared and refilled with the players' names
//       (shared +0x50, a pointer vector, count +0x64; CPlayer::GetName
//       0x5c0f20);
//     the status text = text shared +0x78 (CStaticText::SetText 0x41c810,
//       a string by value built in the argument area);
//   `line` erased and released inline (fields cleared), `message` erased
//   and freed.
// The local strings' allocator bytes come from unwritten frame bytes
// (esp+0x12, +0x13, +0x1b, +0x33); ours 0. The strings only go to the
// callees by contents.
// Unwinding: funcinfo of 0x63cf03 (37 states, table below).

#include "game/ui/controls_layout.h"
#include "game/net/session_lists.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_shared_layout.h"
#include "system/program.h"
#include "system/threads.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_convert.cpp
char* __cdecl Crt_itoa(std::uint32_t value, char* buffer, std::uint32_t radix);
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatChars2(String* self, const String* left, const char* right);
String* __fastcall String_ConcatCharsLeft(String* self, const char* left, const String* right);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/directx_drawer.cpp
void* __fastcall ReturnThis(void* self, void*);
// framework/directx_input.cpp
msvc6::String* __fastcall DirectX_CDirectPlayException_ErrorCodeToString(msvc6::String* result, std::int32_t code);
// framework/directx_play.cpp
// framework/win32_locks.cpp
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// ui/ui_dialog_setters.cpp
// ui/ui_group_members.cpp
// ui/ui_list_items.cpp
void __fastcall CListBox_AddItem(ui::CListBox* self, void*, const s3re::msvc6::String* item, std::uint32_t scrollTo);
// ui/ui_list_selection.cpp
// ui/ui_static_text.cpp
void __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kConcatCstr2 = 0x00437480;     // its byte-identical twin
constexpr std::uintptr_t kItoa = 0x00621380;            // _itoa
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);     // Win32::CLock::~CLock
constexpr std::uintptr_t kErrorCodeToString = 0x005c0430;  // CDirectPlayException::ErrorCodeToString (fastcall)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;    // Win32::ThrowWin32Error
constexpr std::uintptr_t kReturnThis = 0x005b6c20;      // ReturnThis (the session's description)
constexpr std::uintptr_t kStaticSetText = 0x0041c810;   // CStaticText::SetText (string by value)

constexpr std::uint32_t kUserCancelled = 0x88770118u;  // DPERR_USERCANCEL
constexpr std::uint32_t kSessionLost = 0x88770136u;    // DPERR_SESSIONLOST
constexpr std::uint32_t kTextOtherBuild = 0x9016b;  // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kButtonsOk = 1;
constexpr std::uint32_t kNone = 0xffffffffu;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kPulseEventLine = 289;
constexpr std::uint32_t kScrollTo = 0;
constexpr std::uint32_t kSelect = 1;

struct Frame {
    std::uint32_t flag;               // +0x14 (also the loop counter there)
    framework::CLock lockA{};  // +0x1c
    String cat;                       // +0x20 (also C and the text's first copy)
    String line;                      // +0x34
    String err;                       // +0x44 (also the build note)
    framework::CLock lockB{};  // +0x54
    String message;                   // +0x58
    String t68, t78, t88, t98, tA8, tB8, tC8, tD8, tE8, tF8;
    String* argument;                 // the string built in SetText's argument area
    String argumentStorage;
};

enum Slot : std::uint8_t {
    kMessage, kLine, kErr, kCat, kLockA, kLockB, kT68, kT78, kT88, kT98, kTA8, kTB8, kTC8, kTD8, kTE8, kTF8, kArg
};
struct FrameUnwind {
    int toState;
    Slot slot;
    StringUndo undo;  // (a lock is just unlocked)
};
constexpr StringUndo D = StringUndo::kDestroy;
constexpr StringUndo T = StringUndo::kTidyFree;
constexpr FrameUnwind kUnwind[] = {
    {-1, kMessage, D}, {0, kLine, D}, {1, kErr, D}, {2, kCat, D}, {2, kCat, T},          // 0..4
    {1, kErr, T}, {1, kLockA}, {6, kCat, D}, {6, kCat, T}, {1, kLockB},           // 5..9
    {9, kT78, D}, {9, kT78, T}, {9, kCat, T}, {12, kT68, T}, {13, kTF8, T},             // 10..14
    {9, kCat, D}, {15, kTA8, D}, {16, kT88, D}, {17, kTB8, D}, {18, kTC8, D},           // 15..19
    {18, kTC8, T}, {17, kTB8, T}, {16, kT88, T}, {15, kTA8, T}, {9, kCat, T},           // 20..24
    {9, kErr, T}, {25, kTE8, T}, {26, kTD8, T}, {9, kErr, D}, {28, kT98, D},            // 25..29
    {28, kT98, T}, {9, kErr, T}, {9, kArg, T}, {32, kCat, T}, {33, kT68, T},            // 30..34
    {0, kLine, T}, {-1, kMessage, T},                                                    // 35, 36
};

String* StringIn(Frame& f, Slot slot) {
    switch (slot) {
        case kMessage: return &f.message;
        case kLine: return &f.line;
        case kErr: return &f.err;
        case kCat: return &f.cat;
        case kT68: return &f.t68;
        case kT78: return &f.t78;
        case kT88: return &f.t88;
        case kT98: return &f.t98;
        case kTA8: return &f.tA8;
        case kTB8: return &f.tB8;
        case kTC8: return &f.tC8;
        case kTD8: return &f.tD8;
        case kTE8: return &f.tE8;
        case kTF8: return &f.tF8;
        default: return f.argument;
    }
}

void UnwindFrame(Frame& f, int state) {
    while (state >= 0) {
        const FrameUnwind& e = kUnwind[state];
        // State 7: the error message only when its flag is set (always, there).
        if (state != 7 || (f.flag & 1) != 0) {
            switch (e.slot) {
                case kLockA: f.lockA.Unlock(); break;
                case kLockB: f.lockB.Unlock(); break;
                default: Undo(*StringIn(f, e.slot), e.undo); break;
            }
        }
        state = e.toState;
    }
}

void Lock(CConnectionDialog* self, framework::CLock* lock) { lock->Lock(self->shared->GetLock()); }

void Empty(String* s) {
    s->allocator = 0;
    msvc6::String_Tidy(s, nullptr, 0);
}

void EraseAndFree(String* s) {
    s->Erase(0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// 0x47e2fc: the connection error, then the flag cleared and the event pulsed.
void ReportError(CConnectionDialog* self, Frame& f, volatile int& state, std::uint32_t code) {
    if (code != kUserCancelled && code != kSessionLost) {
        const String* text =
            S3RE_CALL(kErrorCodeToString, DirectX_CDirectPlayException_ErrorCodeToString)(&f.err, code);
        state = 2;
        const String* joined = msvc6::Join(&f.cat, texts::kDirectPlayErrorPrefix.c_str(), text);
        state = 3;
        msvc6::String_AssignSubstr(&f.message, nullptr, joined, 0, msvc6::detail::Npos());
        state = 4;
        EraseAndFree(&f.cat);
        state = 5;
        f.err.Erase(0, msvc6::detail::Npos());
        state = 1;
        msvc6::String_Tidy(&f.err, nullptr, 1);
        self->draw_thread->ShowMessageBox(&f.message, kButtonsOk);
    }
    // 0x47e3b1
    Lock(self, &f.lockA);
    state = 6;
    self->shared->error_flag = 0;
    self->shared->requested_state = self->shared->net_state;
    void* const handle = self->shared->net_to_event->handle;
    if (PulseSignal(handle) == 0) {
        f.cat.FromChars(texts::kEmpty.c_str(), kAll);
        f.flag = 1;
        state = 7;
        const std::uint32_t lastError = LastSystemError();
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
            texts::kVerifyPulseEvent.c_str(), texts::kSynchronizeIpp.c_str(), kPulseEventLine, lastError, &f.cat);
    }
    state = 6;
    if ((f.flag & 1) != 0) {
        state = 8;
        EraseAndFree(&f.cat);
    }
    state = 1;
    f.lockA.Unlock();
}

bool IsTcpIp(framework::CConnectionShortcut& shortcut) {
    return std::memcmp(shortcut.GetServiceProvider(), &g_dpspGuidTcpip.get()[0], sizeof(framework::Guid)) == 0;
}

// The vector's find(value, 1, &index): the index, or -1.
std::uint32_t Find(watcom::VectorBase& list, const void* value, Frame& f) {
    f.flag = 0;
    if (list.length != 0 && list.Virtual().Find(value, 1, &f.flag) != 0) {
        return f.flag;
    }
    return kNone;
}

// 0x47e4b3: an empty connection list filled.
void FillConnections(CConnectionDialog* self, Frame& f) {
    for (std::uint32_t i = 0; i < self->shared->shortcuts->length; ++i) {
        const String* const name = ShortcutAt(*self->shared->shortcuts, i).GetShortName();
        self->provider_list->AddItem(name, kScrollTo);
    }
    if (IsTcpIp(*self->shared->shortcut)) {
        // 0x47e524: the address controls, then the first TCP/IP shortcut.
        ui::CEditControl* const edit = self->address_edit;
        self->AddChild(edit == nullptr ? nullptr : edit->Element());
        self->AddChild(self->address_label);
        self->provider_list->SetSelection(kNone, kSelect);
        for (std::uint32_t j = 0; j < self->shared->shortcuts->length; ++j) {
            if (IsTcpIp(ShortcutAt(*self->shared->shortcuts, j))) {
                self->provider_list->SetSelection(j, kSelect);
                return;
            }
        }
        return;
    }
    // 0x47e5b1
    MenuSharedData* const shared = self->shared;
    self->provider_list->SetSelection(Find(*shared->shortcuts->Plain(), shared->shortcut.get(), f), kSelect);
}

// A listed session's DirectPlay description (through a folded getter of the
// object itself).
const framework::SessionDescription& Description(framework::CRunningSession& session) {
    return static_cast<framework::CRunningSession*>(S3RE_CALL(kReturnThis, ReturnThis)(&session, nullptr))->desc;
}
const framework::SessionDescription& Description(CConnectionDialog* self, std::uint32_t k) {
    return Description(SessionAt(*self->sessions.Plain(), k));
}

// 0x47e70f: " " + the "other build" note appended.
void AppendBuildNote(CConnectionDialog* self, Frame& f, volatile int& state) {
    Empty(&f.err);
    state = 25;
    const std::uint8_t allocator = 0;
    f.tE8.FromText(texts::kSpace.c_str(), &allocator);
    state = 26;
    msvc6::String_FromSubstr(&f.tD8, nullptr, &f.tE8, 0, kAll, &allocator);
    state = 27;
    msvc6::String_AssignSubstr(&f.err, nullptr, &f.tD8, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&f.tD8, nullptr, 1);
    msvc6::String_Tidy(&f.tE8, nullptr, 1);
    state = 28;
    const auto* text = self->graphics->TextAddress(kTextOtherBuild, kAnyVariant);
    const String* joined = S3RE_CALL(kConcatCstr2, msvc6::String_ConcatChars2)(&f.t98, &f.err, text);
    state = 29;
    f.line.AppendSubstr(joined, 0, msvc6::detail::Npos());
    state = 30;
    EraseAndFree(&f.t98);
    state = 31;
    f.err.Erase(0, msvc6::detail::Npos());
    state = 9;
    msvc6::String_Tidy(&f.err, nullptr, 1);
}

// 0x47e83c: " (" + major + "." + minor + ")" appended.
void AppendVersion(CConnectionDialog* self, Frame& f, volatile int& state, std::uint32_t k) {
    framework::CRunningSession& minorSession = SessionAt(*self->sessions.Plain(), k);
    framework::CRunningSession& majorSession = SessionAt(*self->sessions.Plain(), k);
    Empty(&f.cat);
    state = 12;
    const std::uint8_t allocator = 0;
    f.t68.FromText(texts::kOpenParenthesis.c_str(), &allocator);
    state = 13;
    msvc6::String_FromSubstr(&f.tF8, nullptr, &f.t68, 0, kAll, &allocator);
    state = 14;
    msvc6::String_AssignSubstr(&f.cat, nullptr, &f.tF8, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&f.tF8, nullptr, 1);
    msvc6::String_Tidy(&f.t68, nullptr, 1);
    state = 15;
    char major[36];
    char minor[36];
    const std::uint32_t majorValue = Description(majorSession).version / 100;
    const auto* majorText =
        S3RE_CALL(kItoa, msvc6::Crt_itoa)(majorValue, major, 10u);
    const String* a = msvc6::Join(&f.tA8, &f.cat, majorText);
    const String* b = msvc6::Join(&f.t88, a, texts::kFullStop.c_str());
    state = 16;
    state = 17;
    const std::uint32_t minorValue = Description(minorSession).version % 100;
    const auto* minorText =
        S3RE_CALL(kItoa, msvc6::Crt_itoa)(minorValue, minor, 10u);
    const String* c = msvc6::Join(&f.tB8, b, minorText);
    const String* d = msvc6::Join(&f.tC8, c, texts::kCloseParenthesis.c_str());
    state = 18;
    state = 19;
    f.line.AppendSubstr(d, 0, msvc6::detail::Npos());
    state = 20;
    EraseAndFree(&f.tC8);
    state = 21;
    EraseAndFree(&f.tB8);
    state = 22;
    EraseAndFree(&f.t88);
    state = 23;
    EraseAndFree(&f.tA8);
    state = 24;
    f.cat.Erase(0, msvc6::detail::Npos());
    state = 9;
    msvc6::String_Tidy(&f.cat, nullptr, 1);
}

// 0x47e5f4: the session copy and the game list.
void FillGames(CConnectionDialog* self, Frame& f, volatile int& state) {
    AssignSessions(self->sessions.Plain(), self->shared->sessions->Plain());
    self->game_list->Clear();
    for (std::uint32_t k = 0; k < self->sessions.length; ++k) {
        f.flag = k;
        const String* const name = SessionAt(*self->sessions.Plain(), k).GetName(&f.t78);
        state = 10;
        msvc6::String_AssignSubstr(&f.line, nullptr, name, 0, msvc6::detail::Npos());
        state = 11;
        f.t78.Erase(0, msvc6::detail::Npos());
        state = 9;
        msvc6::String_Tidy(&f.t78, nullptr, 1);
        const std::uint32_t* build = g_buildInfo.get();
        if (Description(self, k).build[0] == build[0] && Description(self, k).build[1] == build[1]) {
            if ((Description(self, k).options & 1) != 0) {
                AppendBuildNote(self, f, state);
            }
        } else {
            AppendVersion(self, f, state, k);
        }
        self->game_list->AddItem(&f.line, kScrollTo);
    }
    // 0x47eab7
    self->game_list->SetSelection(Find(*self->sessions.Plain(), &self->shared->session, f), kSelect);
}

// 0x47eafb: the players and the status text.
void FillPlayers(CConnectionDialog* self, Frame& f, volatile int& state) {
    self->player_list->Clear();
    for (std::uint32_t p = 0; p < self->shared->players->length; ++p) {
        self->player_list->AddItem(
            PlayerAt(*self->shared->players, p)->GetName(), kScrollTo);
    }
    const char* const text = self->graphics->TextAddress(self->shared->status_text, kAnyVariant);
    f.argument = &f.argumentStorage;
    Empty(f.argument);
    state = 32;
    if (text != nullptr) {
        Empty(&f.cat);
        msvc6::String_AssignChars(&f.cat, nullptr, text, msvc6::detail::Length(text));
        state = 33;
        const std::uint8_t allocator = 0;
        msvc6::String_FromSubstr(&f.t68, nullptr, &f.cat, 0, kAll, &allocator);
        state = 34;
        msvc6::String_AssignSubstr(f.argument, nullptr, &f.t68, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&f.t68, nullptr, 1);
        msvc6::String_Tidy(&f.cat, nullptr, 1);
    }
    // The callee owns the argument: state 9 before the call.
    state = 9;
    S3RE_CALL(kStaticSetText, CStaticText_SetText)(self->status_text, nullptr,
                                                   *f.argument);
}

void ReleaseInline(const String& s) {
    if (s.ptr == nullptr) {
        return;
    }
    std::uint8_t& count = s.ReferenceCount();
    if (count != 0 && count != 0xff) {
        --count;
    } else {
        msvc6::GameOperatorDelete(s.Block());
    }
}

}  // namespace

std::uint32_t __fastcall CConnectionDialog_OnIdle(CConnectionDialog* self, void* edx, std::uintptr_t unused);
using OnIdleFn = decltype(&CConnectionDialog_OnIdle);

S3RE_HOOK(0x0047e270, CConnectionDialog_OnIdle, OnIdleFn, Original_CConnectionDialog_OnIdle, CConnectionDialog_OnIdle);

// Purpose: Keeps the network connection dialog up to date while it is
// open: reports a DirectPlay error, fills the list of connection types
// once, and refreshes the lists of running games and players and the
// status line from what the network thread found.
std::uint32_t __fastcall CConnectionDialog_OnIdle(CConnectionDialog* self, void*, std::uintptr_t) {
    Frame f;
    std::memset(static_cast<void*>(&f), 0, sizeof(f));
    volatile int state = -1;
    S3RE_TRY {
        Empty(&f.message);
        state = 0;
        Empty(&f.line);
        state = 1;
        Lock(self, &f.lockA);
        const bool failed = self->shared->error_flag != 0;
        const auto code = static_cast<std::uint32_t>(self->shared->last_error);
        f.lockA.Unlock();
        if (failed) {
            ReportError(self, f, state, code);
        }
        // 0x47e482
        Lock(self, &f.lockB);
        state = 9;
        const watcom::VectorBase* const items = self->provider_list->GetItems();
        if (items->length == 0 && self->shared->net_state >= static_cast<std::int32_t>(MenuNetState::kIdle)) {
            FillConnections(self, f);
        }
        FillGames(self, f, state);
        FillPlayers(self, f, state);
        state = 1;
        f.lockB.Unlock();
        state = 35;
        f.line.Erase(0, msvc6::detail::Npos());
        ReleaseInline(f.line);
        f.line.ptr = nullptr;
        f.line.len = 0;
        f.line.res = 0;
        state = 36;
        EraseAndFree(&f.message);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            UnwindFrame(f, state);
        }
    } S3RE_END;
    return 0;
}

}  // namespace s3re::game
