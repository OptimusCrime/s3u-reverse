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

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_shared_layout.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_convert.cpp
char* __cdecl Crt_itoa(std::uint32_t value, char* buffer, std::uint32_t radix);
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
// msvc6/string.cpp
String* __fastcall String_AppendSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatChars2(String* self, const String* left, const char* right);
String* __fastcall String_ConcatCharsLeft(String* self, const char* left, const String* right);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall NetDialogsVector_FixIndex(VectorBase* self, void*, std::uint32_t index);
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Index(PtrVector* self, void*, std::int32_t index);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/directx_drawer.cpp
void* __fastcall ReturnThis(void* self, void*);
// framework/directx_input.cpp
msvc6::String* __fastcall DirectX_CDirectPlayException_ErrorCodeToString(msvc6::String* result, std::int32_t code);
// framework/directx_netsession.cpp
game::framework::Guid* __fastcall DirectX_CConnectionShortcut_GetServiceProvider(framework::CConnectionShortcut* self, void*);
msvc6::String* __fastcall DirectX_CConnectionShortcut_GetShortName(framework::CConnectionShortcut* self, void*);
msvc6::String* __fastcall DirectX_CRunningSession_GetName(void* self, void*, msvc6::String* out);
// framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CPlayer_GetName(framework::CPlayer* self, void*);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// net/menu_shared_data.cpp
std::uint32_t __fastcall WCValOrderedVector_CConnectionShortcut_IndexCheck(watcom::VectorBase* self, void*,
                                                                           std::int32_t index);
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// net/net_small.cpp
std::uint32_t __fastcall RunningSessionVector_Assign(std::uintptr_t self, void*, std::uint32_t other);
std::uint32_t __fastcall RunningSessionVector_Resize(std::uintptr_t self, void*, std::uint32_t n);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, std::uint32_t a, std::uint32_t c);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CListBox_GetItems(std::uintptr_t self, void*);
// ui/ui_group_members.cpp
std::uint32_t __fastcall CListBox_Clear(std::uintptr_t self, void*);
// ui/ui_list_items.cpp
std::uint32_t __fastcall CListBox_AddItem(std::uintptr_t self, void*, std::uintptr_t item, std::uint32_t scrollTo);
// ui/ui_list_selection.cpp
std::uint32_t __fastcall CListBox_SetSelection(std::uintptr_t self, void*, std::uint32_t index,
                                               std::uint32_t ensureVisible);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kTextAddress = 0x005faaa0;     // CGraphicsData::TextAddress
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;  // Menus::CDrawThread::ShowMessageBox
constexpr std::uintptr_t kStringErase = 0x00407b10;     // std::string::erase
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);   // std::string::~string
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);  // std::string::_Tidy(true)
constexpr std::uintptr_t kStringFromText = 0x00407a50;  // string(const char*, const allocator&)
constexpr std::uintptr_t kStringFromCstr = 0x00401a10;  // string(const char*, n)
constexpr std::uintptr_t kConcatCstrLeft = 0x00408e50;  // operator+(const char*, const string&) (fastcall)
constexpr std::uintptr_t kConcatCstr = 0x00401c70;      // operator+(const string&, const char*) (fastcall)
constexpr std::uintptr_t kConcatCstr2 = 0x00437480;     // its byte-identical twin
constexpr std::uintptr_t kAppendSubstr = 0x0042f920;    // std::string::append(x, pos, n)
constexpr std::uintptr_t kItoa = 0x00621380;            // _itoa
constexpr std::uintptr_t kGetLock = 0x004672d0;         // CMenuSharedData::GetLock
constexpr std::uintptr_t kLockConstruct = 0x0060da00;   // Win32::CLock::CLock
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);     // Win32::CLock::~CLock
constexpr std::uintptr_t kErrorCodeToString = 0x005c0430;  // CDirectPlayException::ErrorCodeToString (fastcall)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;    // Win32::ThrowWin32Error
constexpr std::uintptr_t kGetItems = 0x0041f240;        // CListBox::GetItems
constexpr std::uintptr_t kAddItem = 0x0041f250;         // CListBox::AddItem
constexpr std::uintptr_t kSetSelection = 0x0041f3b0;    // CListBox::SetSelection
constexpr std::uintptr_t kClearList = 0x0041f1e0;       // CListBox::Clear
constexpr std::uintptr_t kShortcutIndex = 0x004684c0;   // WCValOrderedVector<CConnectionShortcut>::IndexCheck
constexpr std::uintptr_t kShortName = 0x005bac70;       // CConnectionShortcut::GetShortName
constexpr std::uintptr_t kServiceProvider = 0x005bac80;  // CConnectionShortcut::GetServiceProvider
constexpr std::uintptr_t kSessionsResize = 0x00463bc0;  // RunningSessionVector_Resize
constexpr std::uintptr_t kSessionsAssign = 0x00463b80;  // RunningSessionVector_Assign
constexpr std::uintptr_t kSessionIndex = 0x00499700;    // WCOrderedVectorBase::base_index_check
constexpr std::uintptr_t kSessionName = 0x005bb210;     // CRunningSession::GetName
constexpr std::uintptr_t kReturnThis = 0x005b6c20;      // ReturnThis (the session's description)
constexpr std::uintptr_t kPlayerIndex = 0x00428ee0;     // watcom::PtrVector::IndexCheck
constexpr std::uintptr_t kPlayerName = 0x005c0f20;      // DirectX::CPlayer::GetName
constexpr std::uintptr_t kStaticSetText = 0x0041c810;   // CStaticText::SetText (string by value)

constexpr std::size_t kGroup = 0x38;
constexpr std::size_t kSharedData = 0xc0;
constexpr std::size_t kDrawThread = 0xc4;
constexpr std::size_t kGraphicsData = 0xc8;
constexpr std::size_t kConnectionList = 0x144;
constexpr std::size_t kGameList = 0x148;
constexpr std::size_t kPlayerList = 0x14c;
constexpr std::size_t kAddressControl = 0x154;  // a control pointer (vbptr at its +4)
constexpr std::size_t kAddressExtra = 0x168;
constexpr std::size_t kStatusText = 0x16c;
constexpr std::size_t kSessions = 0x200;

constexpr std::size_t kSharedEvent = 0x00;  // an object whose +8 is an event handle
constexpr std::size_t kEventHandle = 0x08;
constexpr std::size_t kSharedRequestedState = 0x08;
constexpr std::size_t kSharedNetState = 0x0c;
constexpr std::size_t kSharedShortcuts = 0x18;  // vector, buffer +8, count +0x14 (shared +0x2c)
constexpr std::size_t kSharedSessions = 0x34;
constexpr std::size_t kSharedPlayers = 0x50;    // pointer vector, buffer +8, count +0x14 (shared +0x64)
constexpr std::size_t kSharedErrorCode = 0x6c;
constexpr std::size_t kSharedErrorFlag = 0x70;
constexpr std::size_t kSharedStatusText = 0x78;
constexpr std::size_t kSharedProvider = 0x7c;   // the chosen connection shortcut
constexpr std::size_t kSharedGame = 0xcc;       // the chosen session
constexpr std::size_t kVectorBuffer = 0x08;
constexpr std::size_t kVectorCount = 0x14;
constexpr std::size_t kItemCount = 0x14;
constexpr std::size_t kShortcutBytes = 64;
constexpr std::size_t kSessionBytes = 0x60;
constexpr std::size_t kSessionBuild = 0x40;     // two dwords compared with g_buildInfo
constexpr std::size_t kSessionVersion = 0x48;
constexpr std::size_t kSessionFlags = 0x4c;

constexpr std::uint32_t kUserCancelled = 0x88770118u;  // DPERR_USERCANCEL
constexpr std::uint32_t kIgnoredError = 0x88770136u;
constexpr std::uint32_t kTextOtherBuild = 0x9016b;  // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kButtonsOk = 1;
constexpr std::uint32_t kNone = 0xffffffffu;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kPulseEventLine = 289;
constexpr int kFindSlot = 3;   // the Watcom vectors' find(value, 1, &index)
constexpr int kShowSlot = 0;   // the group's ShowChild-like slot 0
constexpr std::uint32_t kScrollTo = 0;
constexpr std::uint32_t kSelect = 1;

struct Frame {
    std::uint32_t flag;               // +0x14 (also the loop counter there)
    alignas(4) std::uint8_t lockA[8];  // +0x1c
    String cat;                       // +0x20 (also C and the text's first copy)
    String line;                      // +0x34
    String err;                       // +0x44 (also the build note)
    alignas(4) std::uint8_t lockB[8];  // +0x54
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
    std::uintptr_t destroy;
};
S3RE_CODE_CONSTANT std::uintptr_t D = kStringDestroy;
S3RE_CODE_CONSTANT std::uintptr_t T = kStringTidyFree;
S3RE_CODE_CONSTANT std::uintptr_t L = kLockDestroy;
S3RE_CODE_CONSTANT FrameUnwind kUnwind[] = {
    {-1, kMessage, D}, {0, kLine, D}, {1, kErr, D}, {2, kCat, D}, {2, kCat, T},          // 0..4
    {1, kErr, T}, {1, kLockA, L}, {6, kCat, D}, {6, kCat, T}, {1, kLockB, L},           // 5..9
    {9, kT78, D}, {9, kT78, T}, {9, kCat, T}, {12, kT68, T}, {13, kTF8, T},             // 10..14
    {9, kCat, D}, {15, kTA8, D}, {16, kT88, D}, {17, kTB8, D}, {18, kTC8, D},           // 15..19
    {18, kTC8, T}, {17, kTB8, T}, {16, kT88, T}, {15, kTA8, T}, {9, kCat, T},           // 20..24
    {9, kErr, T}, {25, kTE8, T}, {26, kTD8, T}, {9, kErr, D}, {28, kT98, D},            // 25..29
    {28, kT98, T}, {9, kErr, T}, {9, kArg, T}, {32, kCat, T}, {33, kT68, T},            // 30..34
    {0, kLine, T}, {-1, kMessage, T},                                                    // 35, 36
};

void* SlotAddress(Frame& f, Slot slot) {
    switch (slot) {
        case kMessage: return &f.message;
        case kLine: return &f.line;
        case kErr: return &f.err;
        case kCat: return &f.cat;
        case kLockA: return f.lockA;
        case kLockB: return f.lockB;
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
            CallThis(e.destroy, SlotAddress(f, e.slot));
        }
        state = e.toState;
    }
}

std::uint32_t Shared(std::uintptr_t self) { return Field(self, kSharedData); }

void Lock(std::uintptr_t self, void* lock) {
    CallThis(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), lock,
             CallThis(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Shared(self)));
}

void Empty(String* s) {
    s->allocator = 0;
    msvc6::String_Tidy(s, nullptr, 0);
}

void EraseAndFree(String* s) {
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), s, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}


// 0x47e2fc: the connection error, then the flag cleared and the event pulsed.
void ReportError(std::uintptr_t self, Frame& f, volatile int& state, std::uint32_t code) {
    if (code != kUserCancelled && code != kIgnoredError) {
        const String* text =
            S3RE_CALL(kErrorCodeToString, DirectX_CDirectPlayException_ErrorCodeToString)(&f.err, code);
        state = 2;
        const String* joined = S3RE_CALL(kConcatCstrLeft, msvc6::String_ConcatCharsLeft)(
            &f.cat, texts::kDirectPlayErrorPrefix.c_str(), text);
        state = 3;
        msvc6::String_AssignSubstr(&f.message, nullptr, joined, 0, msvc6::detail::Npos());
        state = 4;
        EraseAndFree(&f.cat);
        state = 5;
        CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.err, 0, msvc6::detail::Npos());
        state = 1;
        msvc6::String_Tidy(&f.err, nullptr, 1);
        CallThis(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox), Field(self, kDrawThread), &f.message,
                 kButtonsOk);
    }
    // 0x47e3b1
    Lock(self, f.lockA);
    state = 6;
    Byte(Shared(self), kSharedErrorFlag) = 0;
    Field(Shared(self), kSharedNetState) = Field(Shared(self), kSharedRequestedState);
    const std::uint32_t object = Field(Shared(self), kSharedEvent);
    if (g_importPulseEvent.get()(reinterpret_cast<void*>(static_cast<std::uintptr_t>(Field(object, kEventHandle)))) ==
        0) {
        CallThis(S3RE_CALL(kStringFromCstr, msvc6::String_FromChars), &f.cat, texts::kEmpty.c_str(), kAll);
        f.flag = 1;
        state = 7;
        const std::uint32_t lastError = g_importGetLastError.get()();
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
            texts::kVerifyPulseEvent.c_str(), texts::kSynchronizeIpp.c_str(), kPulseEventLine, lastError, &f.cat);
    }
    state = 6;
    if ((f.flag & 1) != 0) {
        state = 8;
        EraseAndFree(&f.cat);
    }
    state = 1;
    CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), f.lockA);
}

bool IsTcpIp(std::uint32_t guid) {
    return std::memcmp(reinterpret_cast<const void*>(static_cast<std::uintptr_t>(guid)), &g_dpspGuidTcpip.get()[0],
                       16) == 0;
}

std::uint32_t ShortcutAt(std::uint32_t shared, std::uint32_t i) {
    const std::uint32_t vector = shared + kSharedShortcuts;
    const std::uint32_t at =
        CallThis(S3RE_CALL(kShortcutIndex, WCValOrderedVector_CConnectionShortcut_IndexCheck), vector, i);
    return Field(vector, kVectorBuffer) + at * kShortcutBytes;
}

// The vector's find(value, 1, &index): the index, or -1.
std::uint32_t Find(std::uint32_t vector, std::uint32_t value, std::uint32_t count, Frame& f) {
    f.flag = 0;
    if (count != 0 && CallVirtual(vector, kFindSlot, value, 1u, &f.flag) != 0) {
        return f.flag;
    }
    return kNone;
}

// 0x47e4b3: an empty connection list filled.
void FillConnections(std::uintptr_t self, Frame& f) {
    for (std::uint32_t i = 0; i < Field(Shared(self), kSharedShortcuts + kVectorCount); ++i) {
        const std::uint32_t name =
            CallThis(S3RE_CALL(kShortName, DirectX_CConnectionShortcut_GetShortName), ShortcutAt(Shared(self), i));
        CallThis(S3RE_CALL(kAddItem, CListBox_AddItem), Field(self, kConnectionList), name, kScrollTo);
    }
    const std::uint32_t provider = CallThis(S3RE_CALL(kServiceProvider, DirectX_CConnectionShortcut_GetServiceProvider),
                                            Shared(self) + kSharedProvider);
    if (IsTcpIp(provider)) {
        // 0x47e524: the address controls, then the first TCP/IP shortcut.
        std::uint32_t element = Field(self, kAddressControl);
        if (element != 0) {
            element += 4 + static_cast<std::uint32_t>(Displacement(element + 4));
        }
        CallVirtual(self + kGroup, kShowSlot, element);
        CallVirtual(self + kGroup, kShowSlot, Field(self, kAddressExtra));
        CallThis(S3RE_CALL(kSetSelection, CListBox_SetSelection), Field(self, kConnectionList), kNone, kSelect);
        for (std::uint32_t j = 0; j < Field(Shared(self), kSharedShortcuts + kVectorCount); ++j) {
            if (IsTcpIp(CallThis(S3RE_CALL(kServiceProvider, DirectX_CConnectionShortcut_GetServiceProvider),
                                 ShortcutAt(Shared(self), j)))) {
                CallThis(S3RE_CALL(kSetSelection, CListBox_SetSelection), Field(self, kConnectionList), j, kSelect);
                return;
            }
        }
        return;
    }
    // 0x47e5b1
    const std::uint32_t shared = Shared(self);
    const std::uint32_t index =
        Find(shared + kSharedShortcuts, shared + kSharedProvider, Field(shared, kSharedShortcuts + kVectorCount), f);
    CallThis(S3RE_CALL(kSetSelection, CListBox_SetSelection), Field(self, kConnectionList), index, kSelect);
}

std::uint32_t SessionAt(std::uintptr_t self, std::uint32_t k) {
    const std::uintptr_t sessions = self + kSessions;
    const std::uint32_t at = CallThis(S3RE_CALL(kSessionIndex, watcom::NetDialogsVector_FixIndex), sessions, k);
    return Field(sessions, kVectorBuffer) + at * kSessionBytes;
}

std::uint32_t Description(std::uintptr_t self, std::uint32_t k) {
    return CallThis(S3RE_CALL(kReturnThis, ReturnThis), SessionAt(self, k));
}

// 0x47e70f: " " + the "other build" note appended.
void AppendBuildNote(std::uintptr_t self, Frame& f, volatile int& state) {
    Empty(&f.err);
    state = 25;
    const std::uint8_t allocator = 0;
    CallThis(S3RE_CALL(kStringFromText, msvc6::String_FromText), &f.tE8, texts::kSpace.c_str(), &allocator);
    state = 26;
    msvc6::String_FromSubstr(&f.tD8, nullptr, &f.tE8, 0, kAll, &allocator);
    state = 27;
    msvc6::String_AssignSubstr(&f.err, nullptr, &f.tD8, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&f.tD8, nullptr, 1);
    msvc6::String_Tidy(&f.tE8, nullptr, 1);
    state = 28;
    const auto* text = reinterpret_cast<const char*>(CallThis(
        S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Field(self, kGraphicsData), kTextOtherBuild, kAnyVariant));
    const String* joined = S3RE_CALL(kConcatCstr2, msvc6::String_ConcatChars2)(&f.t98, &f.err, text);
    state = 29;
    CallThis(S3RE_CALL(kAppendSubstr, msvc6::String_AppendSubstr), &f.line, joined, 0, msvc6::detail::Npos());
    state = 30;
    EraseAndFree(&f.t98);
    state = 31;
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.err, 0, msvc6::detail::Npos());
    state = 9;
    msvc6::String_Tidy(&f.err, nullptr, 1);
}

// 0x47e83c: " (" + major + "." + minor + ")" appended.
void AppendVersion(std::uintptr_t self, Frame& f, volatile int& state, std::uint32_t k) {
    const std::uint32_t minorSession = SessionAt(self, k);
    const std::uint32_t majorSession = SessionAt(self, k);
    Empty(&f.cat);
    state = 12;
    const std::uint8_t allocator = 0;
    CallThis(S3RE_CALL(kStringFromText, msvc6::String_FromText), &f.t68, texts::kOpenParenthesis.c_str(), &allocator);
    state = 13;
    msvc6::String_FromSubstr(&f.tF8, nullptr, &f.t68, 0, kAll, &allocator);
    state = 14;
    msvc6::String_AssignSubstr(&f.cat, nullptr, &f.tF8, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&f.tF8, nullptr, 1);
    msvc6::String_Tidy(&f.t68, nullptr, 1);
    state = 15;
    char major[36];
    char minor[36];
    const std::uint32_t majorValue =
        Field(CallThis(S3RE_CALL(kReturnThis, ReturnThis), majorSession), kSessionVersion) / 100;
    const auto* majorText =
        reinterpret_cast<const char*>(CallCdecl(S3RE_CALL(kItoa, msvc6::Crt_itoa), majorValue, major, 10u));
    const String* a = S3RE_CALL(kConcatCstr, msvc6::String_ConcatChars)(&f.tA8, &f.cat, majorText);
    const String* b = S3RE_CALL(kConcatCstr, msvc6::String_ConcatChars)(&f.t88, a, texts::kFullStop.c_str());
    state = 16;
    state = 17;
    const std::uint32_t minorValue =
        Field(CallThis(S3RE_CALL(kReturnThis, ReturnThis), minorSession), kSessionVersion) % 100;
    const auto* minorText =
        reinterpret_cast<const char*>(CallCdecl(S3RE_CALL(kItoa, msvc6::Crt_itoa), minorValue, minor, 10u));
    const String* c = S3RE_CALL(kConcatCstr, msvc6::String_ConcatChars)(&f.tB8, b, minorText);
    const String* d = S3RE_CALL(kConcatCstr, msvc6::String_ConcatChars)(&f.tC8, c, texts::kCloseParenthesis.c_str());
    state = 18;
    state = 19;
    CallThis(S3RE_CALL(kAppendSubstr, msvc6::String_AppendSubstr), &f.line, d, 0, msvc6::detail::Npos());
    state = 20;
    EraseAndFree(&f.tC8);
    state = 21;
    EraseAndFree(&f.tB8);
    state = 22;
    EraseAndFree(&f.t88);
    state = 23;
    EraseAndFree(&f.tA8);
    state = 24;
    CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.cat, 0, msvc6::detail::Npos());
    state = 9;
    msvc6::String_Tidy(&f.cat, nullptr, 1);
}

// 0x47e5f4: the session copy and the game list.
void FillGames(std::uintptr_t self, Frame& f, volatile int& state) {
    const std::uintptr_t sessions = self + kSessions;
    const std::uint32_t source = Shared(self) + kSharedSessions;
    if (sessions != source) {
        CallThis(S3RE_CALL(kSessionsResize, RunningSessionVector_Resize), sessions, 0u);
        CallThis(S3RE_CALL(kSessionsAssign, RunningSessionVector_Assign), sessions, source);
    }
    CallThis(S3RE_CALL(kClearList, CListBox_Clear), Field(self, kGameList));
    for (std::uint32_t k = 0; k < Field(sessions, kVectorCount); ++k) {
        f.flag = k;
        const auto* name = reinterpret_cast<const String*>(
            CallThis(S3RE_CALL(kSessionName, DirectX_CRunningSession_GetName), SessionAt(self, k), &f.t78));
        state = 10;
        msvc6::String_AssignSubstr(&f.line, nullptr, name, 0, msvc6::detail::Npos());
        state = 11;
        CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.t78, 0, msvc6::detail::Npos());
        state = 9;
        msvc6::String_Tidy(&f.t78, nullptr, 1);
        const std::uint32_t* build = g_buildInfo.get();
        if (Field(Description(self, k), kSessionBuild) == build[0] &&
            Field(Description(self, k), kSessionBuild + 4) == build[1]) {
            if ((Byte(Description(self, k), kSessionFlags) & 1) != 0) {
                AppendBuildNote(self, f, state);
            }
        } else {
            AppendVersion(self, f, state, k);
        }
        CallThis(S3RE_CALL(kAddItem, CListBox_AddItem), Field(self, kGameList), &f.line, kScrollTo);
    }
    // 0x47eab7
    const std::uint32_t index =
        Find(static_cast<std::uint32_t>(sessions), Shared(self) + kSharedGame, Field(sessions, kVectorCount), f);
    CallThis(S3RE_CALL(kSetSelection, CListBox_SetSelection), Field(self, kGameList), index, kSelect);
}

// 0x47eafb: the players and the status text.
void FillPlayers(std::uintptr_t self, Frame& f, volatile int& state) {
    CallThis(S3RE_CALL(kClearList, CListBox_Clear), Field(self, kPlayerList));
    for (std::uint32_t p = 0; p < Field(Shared(self), kSharedPlayers + kVectorCount); ++p) {
        const std::uint32_t vector = Shared(self) + kSharedPlayers;
        const std::uint32_t at = CallThis(S3RE_CALL(kPlayerIndex, watcom::PtrVector_Index), vector, p);
        const std::uint32_t player = Field(Field(vector, kVectorBuffer) + at * 4, 0);
        const std::uint32_t name = CallThis(S3RE_CALL(kPlayerName, DirectX_CPlayer_GetName), player);
        CallThis(S3RE_CALL(kAddItem, CListBox_AddItem), Field(self, kPlayerList), name, kScrollTo);
    }
    const std::uint32_t text = CallThis(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Field(self, kGraphicsData),
                                        Field(Shared(self), kSharedStatusText), kAnyVariant);
    f.argument = &f.argumentStorage;
    Empty(f.argument);
    state = 32;
    if (text != 0) {
        const char* chars = reinterpret_cast<const char*>(text);
        Empty(&f.cat);
        msvc6::String_AssignChars(&f.cat, nullptr, chars, msvc6::detail::Length(chars));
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
    S3RE_CALL(kStaticSetText, CStaticText_SetText)(reinterpret_cast<ui::CStaticText*>(Field(self, kStatusText)), nullptr,
                                                   *f.argument);
}

void ReleaseInline(const String& s) {
    if (s.ptr == nullptr) {
        return;
    }
    std::uint8_t& count = reinterpret_cast<std::uint8_t*>(s.ptr)[-1];
    if (count != 0 && count != 0xff) {
        --count;
    } else {
        CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), reinterpret_cast<std::uint8_t*>(s.ptr) - 1);
    }
}

}  // namespace

std::uint32_t __fastcall CConnectionDialog_OnIdle(std::uintptr_t self, void* edx, std::uint32_t unused);
using OnIdleFn = decltype(&CConnectionDialog_OnIdle);

S3RE_HOOK(0x0047e270, CConnectionDialog_OnIdle, OnIdleFn, Original_CConnectionDialog_OnIdle, CConnectionDialog_OnIdle);

// Purpose: Keeps the network connection dialog up to date while it is
// open: reports a DirectPlay error, fills the list of connection types
// once, and refreshes the lists of running games and players and the
// status line from what the network thread found.
std::uint32_t __fastcall CConnectionDialog_OnIdle(std::uintptr_t self, void*, std::uint32_t) {
    Frame f;
    std::memset(static_cast<void*>(&f), 0, sizeof(f));
    volatile int state = -1;
    __try {
        Empty(&f.message);
        state = 0;
        Empty(&f.line);
        state = 1;
        Lock(self, f.lockA);
        const bool failed = Byte(Shared(self), kSharedErrorFlag) != 0;
        const std::uint32_t code = Field(Shared(self), kSharedErrorCode);
        CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), f.lockA);
        if (failed) {
            ReportError(self, f, state, code);
        }
        // 0x47e482
        Lock(self, f.lockB);
        state = 9;
        const std::uint32_t items = CallThis(S3RE_CALL(kGetItems, CListBox_GetItems), Field(self, kConnectionList));
        if (Field(items, kItemCount) == 0 && Int(Shared(self), kSharedRequestedState) >= 1) {
            FillConnections(self, f);
        }
        FillGames(self, f, state);
        FillPlayers(self, f, state);
        state = 1;
        CallThis(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), f.lockB);
        state = 35;
        CallThis(S3RE_CALL(kStringErase, msvc6::String_Erase), &f.line, 0, msvc6::detail::Npos());
        ReleaseInline(f.line);
        f.line.ptr = nullptr;
        f.line.len = 0;
        f.line.res = 0;
        state = 36;
        EraseAndFree(&f.message);
    } __finally {
        if (AbnormalTermination()) {
            UnwindFrame(f, state);
        }
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog, the shared
// data, the shortcut, session and player vectors in the scene; the list,
// lock, index and getter callees recording stubs (the strings by
// contents; GetShortName / CPlayer::GetName return scene strings,
// GetServiceProvider a TCP/IP or another GUID, ErrorCodeToString and
// CRunningSession::GetName make random strings); the vectors' find and the
// group's slot 0 the scene's fake vtable; PulseEvent and GetLastError
// patched in their import slots; SetText records its argument by
// contents. The string helpers and _itoa run for real. One case in four
// makes the n-th stub throw.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;      // the dialog up to +0x218
constexpr std::size_t kShared = 0x400;    // up to +0x120
constexpr std::size_t kEventObject = 0x560;
constexpr std::size_t kItems = 0x580;
constexpr std::size_t kGuids = 0x5a0;     // TCP/IP, then another
constexpr std::size_t kNames = 0x600;     // 4 strings
constexpr std::size_t kShortcuts = 0x700;  // 4 x 64 bytes
constexpr std::size_t kSessionRecords = 0x800;  // 4 x 0x60
constexpr std::size_t kPlayers = 0x9a0;   // 4 pointers
constexpr std::size_t kNameBuffers = 0xa00;
constexpr std::size_t kTextAt = 0x3c00;

void MakeString(std::uint32_t at) {
    auto* s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(at));
    std::memset(s, 0, sizeof(String));
    test::Rng& rng = scene::Current().rng;
    if (!rng.Chance(1, 4)) {
        char text[16];
        const std::uint32_t length = 1 + rng.Below(12);
        for (std::uint32_t i = 0; i < length; ++i) {
            text[i] = static_cast<char>('a' + rng.Below(26));
        }
        msvc6::String_AssignChars(s, nullptr, text, length);
    }
}

std::uint32_t Addr(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

int __stdcall PulseEventStub(void* handle) {
    const std::uint32_t values[1] = {Addr(handle)};
    const std::uint32_t eax = dt::LogCall(0x6550d4, 0, values, 1);  // raw-ok: the import slot as the id
    return scene::Current().rng.Chance(1, 3) ? 0 : static_cast<int>(eax | 1);
}

std::uint32_t __stdcall GetLastErrorStub() {
    return dt::LogCall(0x6550e8, 0, nullptr, 0);  // raw-ok: the import slot as the id
}

void __fastcall ThrowStub(const char* expression, const char* file, std::uint32_t line, std::uint32_t code,
                          const String* location) {
    const std::uint32_t values[5] = {Addr(expression), Addr(file), line, code, dt::StringContents(Addr(location))};
    dt::LogCall(static_cast<std::uint32_t>(kThrowWin32Error), 0, values, 5);
}

String* __fastcall ErrorTextStub(String* result, std::uint32_t code) {
    const std::uint32_t values[2] = {Addr(result), code};
    dt::LogCall(static_cast<std::uint32_t>(kErrorCodeToString), 0, values, 2);
    MakeString(Addr(result));
    return result;
}

std::uint32_t __fastcall SetTextStub(std::uint32_t self, void*, String argument) {
    const std::uint32_t values[1] = {dt::StringContents(Addr(&argument))};
    const std::uint32_t eax = dt::LogCall(static_cast<std::uint32_t>(kStaticSetText), self, values, 1);
    msvc6::String_Destroy(&argument, nullptr);
    return eax;
}

void Compare(test::Context& ctx, OnIdleFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kTextAddress, 2>()
        .This<kShowMessageBox, 2>()
        .This<kGetLock, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestroy, 0>()
        .This<kGetItems, 0>()
        .This<kAddItem, 2>()
        .This<kSetSelection, 2>()
        .This<kClearList, 0>()
        .This<kShortcutIndex, 1>()
        .This<kShortName, 0>()
        .This<kServiceProvider, 0>()
        .This<kSessionsResize, 1>()
        .This<kSessionsAssign, 1>()
        .This<kSessionIndex, 1>()
        .This<kSessionName, 1>()
        .This<kPlayerIndex, 1>()
        .This<kPlayerName, 0>()
        .Custom(kThrowWin32Error, reinterpret_cast<const void*>(&ThrowStub))
        .Custom(kErrorCodeToString, reinterpret_cast<const void*>(&ErrorTextStub))
        .Custom(kStaticSetText, reinterpret_cast<const void*>(&SetTextStub));
    dt::Ctl().stringArgs = {{static_cast<std::uint32_t>(kShowMessageBox), 1u}, {static_cast<std::uint32_t>(kAddItem), 1u}};
    dt::Ctl().outputArgs = {{static_cast<std::uint32_t>(kSessionName), 1u},
                            {static_cast<std::uint32_t>(kErrorCodeToString), 1u}};
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        if (id == kTextAddress) {
            *eax = rng.Chance(1, 5) ? 0 : scene::SceneAt(kTextAt);
        } else if (id == kGetItems) {
            *eax = scene::SceneAt(kItems);
        } else if (id == kShortcutIndex || id == kSessionIndex || id == kPlayerIndex) {
            *eax = args[0] & 3;
        } else if (id == kShortName || id == kPlayerName) {
            *eax = scene::SceneAt(kNames + 16 * rng.Below(4));
        } else if (id == kServiceProvider) {
            *eax = scene::SceneAt(kGuids + (rng.Chance(1, 2) ? 0 : 16));
        } else if (id == kSessionName) {
            MakeString(args[0]);
            *eax = args[0];
        }
        return true;
    };
    const std::uint32_t pulse = Addr(reinterpret_cast<const void*>(&PulseEventStub));
    const std::uint32_t lastError = Addr(reinterpret_cast<const void*>(&GetLastErrorStub));
    test::PatchBytes(g_importPulseEvent.address(), &pulse, 4);
    test::PatchBytes(g_importGetLastError.address(), &lastError, 4);
    scene::ThisSlot(kShowSlot * 4, 1);
    scene::ThisSlot(kFindSlot * 4, 3);
    scene::Current().thisResult = [](int slot, std::uint32_t, std::uint32_t* args) -> std::uint32_t {
        test::Rng& rng = scene::Current().rng;
        if (slot == kFindSlot) {
            if (rng.Chance(1, 3)) {
                return 0;
            }
            *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(args[2])) = rng.Below(4);
            return 1 + rng.Below(5);
        }
        return rng.Next32();
    };

    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        const std::uint32_t vtable = scene::ThisVtableAddress();
        scene::Put32(kThis + kGroup, vtable);
        scene::Put32(kThis + kSharedData, scene::SceneAt(kShared));
        scene::Put32(kThis + kAddressControl, fill.Chance(1, 4) ? 0 : scene::SceneAt(0x3b00));
        dt::SceneVbPtr(0x3b04, 0x3e00, 0x20);
        // The dialog's session vector (buffer, count; the find slot).
        scene::Put32(kThis + kSessions, vtable);
        scene::Put32(kThis + kSessions + kVectorBuffer, scene::SceneAt(kSessionRecords));
        scene::Put32(kThis + kSessions + kVectorCount, fill.Below(5));
        const std::uint32_t* build = g_buildInfo.get();
        for (std::size_t r = 0; r < 4; ++r) {
            const std::size_t record = kSessionRecords + r * kSessionBytes;
            if (fill.Chance(1, 2)) {
                scene::Put32(record + kSessionBuild, build[0]);
                scene::Put32(record + kSessionBuild + 4, fill.Chance(4, 5) ? build[1] : fill.Next32());
            }
            scene::Put32(record + kSessionVersion, fill.Below(1000));
        }
        // The shared data.
        s[kShared + kSharedErrorFlag] = fill.Chance(1, 2) ? 1 : 0;
        const std::uint32_t codes[] = {kUserCancelled, kIgnoredError, 0x88770000u + fill.Below(0x200)};
        scene::Put32(kShared + kSharedErrorCode, codes[fill.Below(3)]);
        scene::Put32(kShared + kSharedEvent, scene::SceneAt(kEventObject));
        scene::Put32(kShared + kSharedRequestedState, fill.Below(4) - 1);
        scene::Put32(kShared + kSharedShortcuts, vtable);
        scene::Put32(kShared + kSharedShortcuts + kVectorBuffer, scene::SceneAt(kShortcuts));
        scene::Put32(kShared + kSharedShortcuts + kVectorCount, fill.Below(5));
        scene::Put32(kShared + kSharedPlayers + kVectorBuffer, scene::SceneAt(kPlayers));
        scene::Put32(kShared + kSharedPlayers + kVectorCount, fill.Below(5));
        scene::Put32(kItems + kItemCount, fill.Chance(1, 2) ? 0 : 1);
        std::memcpy(s + kGuids, &g_dpspGuidTcpip.get()[0], 16);
        for (std::size_t n = 0; n < 4; ++n) {
            scene::PutRandomString(fill, kNames + 16 * n, kNameBuffers + 0x40 * n);
        }
        scene::PutText(fill, kTextAt);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t unused = fill.Next32();
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(30)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = dt::RunCase(initial, options, throwAt,
                                            [&] { return Original_CConnectionDialog_OnIdle(self, nullptr, unused); });
        const scene::Result b = dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, unused); });
        if (!scene::Same(ctx, a, b, 0, "OnIdle", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
    scene::Current().thisResult = nullptr;
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
    test::UnpatchBytes(g_importGetLastError.address());
    test::UnpatchBytes(g_importPulseEvent.address());
}

// Wrong: the error flag never cleared.
std::uint32_t __fastcall WrongOnIdle(std::uintptr_t self, void* edx, std::uint32_t unused) {
    const std::uint8_t before = Byte(Shared(self), kSharedErrorFlag);
    const std::uint32_t result = CConnectionDialog_OnIdle(self, edx, unused);
    Byte(Shared(self), kSharedErrorFlag) = before;
    return result;
}

}  // namespace

S3RE_TEST(ConnectionOnIdle_MatchOriginal) {
    Compare(ctx, &CConnectionDialog_OnIdle, 2000);
}

S3RE_TEST(ConnectionOnIdle_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnIdle, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
