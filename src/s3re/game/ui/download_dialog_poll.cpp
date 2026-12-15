// CDownloadDialog::OnPoll (0x0043d1e0, was Lobby_sub_43d1e0)
// (Dirk\LobbyDialogs.cpp; r18-part1).
//
// (sender) ret 4, thiscall; the dialog's poll while the lobby downloads an
// update by FTP. Fields: +0x04 vbptr (the element), +0xc0 the menu thread,
// +0xc4 the shared menu data (CMenuSharedData), +0xc8 CGraphicsData, +0xcc
// the FTP thread, +0xd0 the progress line (a CStaticText*).
// - Under the shared data's lock (CMenuSharedData::GetLock 0x4672d0,
//   Win32::CLock 0x60da00 / ~CLock 0x60da20, a local): the progress line
//   sprintf(buffer, "%s %i %s %i %s", text 0x90075, the FTP position
//   (Menu_FtpPosition 0x4653a0), text 0x90076, the shared data's +0x2d8,
//   text 0x90077) (texts through CGraphicsData::TextAddress 0x5faaa0, -1;
//   asked in the order 0x90077, 0x90076, position, 0x90075) is set
//   (CStaticText::SetText 0x41c810 with a string by value: emptied, then a
//   copy of the buffer through string(const char*, alloc) 0x407a50 and
//   string(x, 0, -1, alloc) 0x4078a0, assign(x, 0, npos) 0x401d60).
// - When the transfer has ended (Menu_FtpByte8C 0x4653c0, AL): error code
//   0 (GetMemberDword90 0x412360 on the FTP thread; called again for every
//   comparison) -> PostCommand(2, 0) 0x416140 to the element. Otherwise a
//   message by code: 0x80072efd and 0x80072eef text 0x900bb, 0x80072eff
//   text 0x900be, 0x80072ee2 text 0x900bf (each copied through a local
//   emptied by _Tidy(false) and assign(s, n) 0x4021c0); 0x80072eee and
//   0x80072eed text 0x900bd, 0x80072f4f text 0x900be, 0x8007007e text
//   0x900f1 (each through string(const char*, alloc)); a missing text: ""
//   (assign(s, n)). 0x80072ee3: text 0x900bc + the FTP response
//   (Menu_FtpResponseText 0x4653f0 into a local; operator+(const char*,
//   const string&) 0x43d8e0); other codes: the FTP response alone. The
//   message is shown (ShowMessageBox 0x496d50 (&text, 1) on the menu
//   thread), then PostCommand(1, 0).
// - The lock released; the message destroyed (erase(0, npos) 0x407b10,
//   _Tidy(true) 0x402170, whose EAX is the function's).
// The allocator bytes of the locals and the argument are uninitialized
// stack bytes in the original (0 in ours), never read; the argument's
// padding bytes are the original's leftover sprintf arguments (never read).

#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
void __cdecl Crt_sprintf();
// msvc6/string.cpp
String* __fastcall String_AssignChars(String* self, void*, const char* s, std::uint32_t n);
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_ConcatCharsLeft2(String* self, const char* left, const String* right);
String* __fastcall String_Erase(String* self, void*, std::uint32_t pos, std::uint32_t n);
String* __fastcall String_FromSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n,
                                     const std::uint8_t* allocator);
String* __fastcall String_FromText(String* self, void*, const char* s, const std::uint8_t* allocator);
void __fastcall String_Tidy(String* self, void*, std::uint32_t built);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config_fields.cpp
std::uint32_t __fastcall GetMemberDword90(const void* self, void*);
// framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);
// graphics/graphics_helpers.cpp
std::uint32_t __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void*, std::uint32_t id, std::uint32_t variant);
// net/menu_net_thread_lists.cpp
msvc6::String* __fastcall Menu_FtpResponseText(std::uintptr_t self, void*, msvc6::String* result);
// net/menu_shared_data.cpp
void* __fastcall CMenuSharedData_GetLock(MenuSharedData*, void*);
// net/net_small.cpp
std::uint32_t __fastcall Menu_FtpByte8C(std::uintptr_t self, void*);
std::uint32_t __fastcall Menu_FtpPosition(std::uintptr_t self, void*);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, std::uint32_t a, std::uint32_t c);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenElement_PostCommand(ui::CScreenElement* self, void*, std::uint32_t a, std::uint32_t b);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);

namespace {

using msvc6::String;

constexpr std::uintptr_t kGetLock = 0x004672d0;         // CMenuSharedData::GetLock (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060da00;   // Win32::CLock::CLock (ours)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;     // Win32::CLock::~CLock (ours)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;     // CGraphicsData::TextAddress (ours)
constexpr std::uintptr_t kFtpPosition = 0x004653a0;     // Menu_FtpPosition (ours)
constexpr std::uintptr_t kFtpEnded = 0x004653c0;        // Menu_FtpByte8C (ours, AL)
constexpr std::uintptr_t kFtpError = 0x00412360;        // GetMemberDword90 (ours)
constexpr std::uintptr_t kFtpResponse = 0x004653f0;     // Menu_FtpResponseText(result) (ours)
constexpr std::uintptr_t kSprintf = 0x0061f27e;         // sprintf (ours)
constexpr std::uintptr_t kStaticSetText = 0x0041c810;   // CStaticText::SetText(string by value) (ours)
constexpr std::uintptr_t kShowMessageBox = 0x00496d50;  // Menus::CDrawThread::ShowMessageBox (ours)
constexpr std::uintptr_t kPostCommand = 0x00416140;     // CScreenElement::PostCommand (ours)
constexpr std::uintptr_t kConcatLeft = 0x0043d8e0;      // operator+(const char*, const string&) (ours)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;    // assign(x, pos, n) (ours)
constexpr std::uintptr_t kAssignChars = 0x004021c0;     // assign(s, n) (ours)
constexpr std::uintptr_t kConstructText = 0x00407a50;   // string(const char*, alloc) (ours)
constexpr std::uintptr_t kConstructSubstr = 0x004078a0; // string(x, pos, n, alloc) (ours)
constexpr std::uintptr_t kErase = 0x00407b10;           // erase(pos, n) (ours)
constexpr std::uintptr_t kTidy = 0x00402170;            // _Tidy(built) (ours)
constexpr std::int32_t kAllVariants = -1;
constexpr std::uint32_t kAll = 0xffffffffu;
constexpr std::uint32_t kShowFlag = 1;
constexpr std::uint32_t kDoneCommand = 2;    // PostCommand(2, 0): downloaded
constexpr std::uint32_t kFailedCommand = 1;  // PostCommand(1, 0): after the error message
constexpr std::size_t kLineBytes = 0x400;
constexpr std::uint8_t kAllocator = 0;  // uninitialized stack bytes in the original
const std::uint8_t kAllocatorByte = kAllocator;

// Text ids (CGraphicsData::TextAddress).
constexpr std::uint32_t kTextProgress = 0x90075;  // raw-ok: text ids
constexpr std::uint32_t kTextOf = 0x90076;        // raw-ok
constexpr std::uint32_t kTextUnit = 0x90077;      // raw-ok
constexpr std::uint32_t kTextCannotConnect = 0x900bb;  // raw-ok
constexpr std::uint32_t kTextResponse = 0x900bc;       // raw-ok
constexpr std::uint32_t kTextTimeout = 0x900bd;        // raw-ok
constexpr std::uint32_t kTextConnectionLost = 0x900be; // raw-ok
constexpr std::uint32_t kTextNameNotResolved = 0x900bf;  // raw-ok
constexpr std::uint32_t kTextModuleNotFound = 0x900f1;   // raw-ok

// WinINet / Win32 error codes (HRESULTs as the FTP thread stores them).
constexpr std::uint32_t kErrorCannotConnect = 0x80072efd;     // ERROR_INTERNET_CANNOT_CONNECT
constexpr std::uint32_t kErrorConnectionReset = 0x80072eff;   // ERROR_INTERNET_CONNECTION_RESET
constexpr std::uint32_t kErrorTimeout2 = 0x80072ee2;          // ERROR_INTERNET_TIMEOUT
constexpr std::uint32_t kErrorLoginFailure = 0x80072eef;      // ERROR_INTERNET_LOGIN_FAILURE
constexpr std::uint32_t kErrorIncorrectPassword = 0x80072eee; // ERROR_INTERNET_INCORRECT_PASSWORD
constexpr std::uint32_t kErrorIncorrectUser = 0x80072eed;     // ERROR_INTERNET_INCORRECT_USER_NAME
constexpr std::uint32_t kErrorExtended = 0x80072ee3;          // ERROR_INTERNET_EXTENDED_ERROR
constexpr std::uint32_t kErrorFtpDropped = 0x80072f4f;        // ERROR_FTP_DROPPED
constexpr std::uint32_t kErrorModNotFound = 0x8007007e;       // ERROR_MOD_NOT_FOUND

#pragma pack(push, 1)
struct DownloadDialog {
    std::uint8_t unk000[4];
    std::uintptr_t vbptr;        // 0x04
    std::uint8_t unk008[0xb8];
    std::uintptr_t drawThread;   // 0xc0
    std::uintptr_t sharedData;   // 0xc4 CMenuSharedData
    std::uintptr_t graphics;     // 0xc8 CGraphicsData
    std::uintptr_t ftp;          // 0xcc the FTP thread
    std::uintptr_t progressText; // 0xd0 CStaticText*
};
struct SharedDataFields {
    std::uint8_t unk000[0x2d8];
    std::int32_t value2d8;  // 0x2d8 printed after text 0x90076 (probably the download's size)
};
#pragma pack(pop)
static_assert(offsetof(DownloadDialog, drawThread) == 0xc0);
static_assert(offsetof(DownloadDialog, progressText) == 0xd0);
static_assert(offsetof(SharedDataFields, value2d8) == 0x2d8);

template <typename R, typename F, typename... Args>
R CallThis(F address, const void* self, Args... args) {
    using Fn = R(__fastcall*)(const void*, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}
const void* Ptr(std::uintptr_t p) { return reinterpret_cast<const void*>(p); }

void Tidy(String* s, std::uint32_t built) { CallThis<void>(S3RE_CALL(kTidy, msvc6::String_Tidy), s, built); }
void Empty(String* s) {
    s->allocator = kAllocator;
    Tidy(s, 0);
}
const char* Text(const DownloadDialog* dialog, std::uint32_t id) {
    return CallThis<const char*>(S3RE_CALL(kTextAddress, CGraphicsData_TextAddress), Ptr(dialog->graphics), id,
                                 kAllVariants);
}
std::uint32_t Error(const DownloadDialog* dialog) {
    return CallThis<std::uint32_t>(S3RE_CALL(kFtpError, GetMemberDword90), Ptr(dialog->ftp));
}

void SetProgressLine(DownloadDialog* dialog) {
    const char* unit = Text(dialog, kTextUnit);
    const std::int32_t total = reinterpret_cast<const SharedDataFields*>(dialog->sharedData)->value2d8;
    const char* of = Text(dialog, kTextOf);
    const std::uint32_t position = CallThis<std::uint32_t>(S3RE_CALL(kFtpPosition, Menu_FtpPosition), Ptr(dialog->ftp));
    const char* progress = Text(dialog, kTextProgress);
    char line[kLineBytes];
    using SprintfFn = int(__cdecl*)(char*, const char*, ...);
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(line, texts::kDownloadProgressFormat.c_str(), progress,
                                                          position, of, total, unit);
    String argument;
    Empty(&argument);
    String first;
    CallThis<String*>(S3RE_CALL(kConstructText, msvc6::String_FromText), &first, static_cast<const char*>(line),
                      &kAllocatorByte);
    String second;
    CallThis<String*>(S3RE_CALL(kConstructSubstr, msvc6::String_FromSubstr), &second,
                      static_cast<const String*>(&first), 0u, kAll, &kAllocatorByte);
    CallThis<String*>(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), &argument,
                      static_cast<const String*>(&second), 0u, msvc6::detail::Npos());
    Tidy(&second, 1);
    Tidy(&first, 1);
    S3RE_CALL(kStaticSetText, CStaticText_SetText)(reinterpret_cast<ui::CStaticText*>(dialog->progressText), nullptr, argument);
}

// The text `id` into `message` through a local made with assign(s, n).
void AssignThroughChars(String* message, const char* text) {
    String local;
    Empty(&local);
    CallThis<String*>(S3RE_CALL(kAssignChars, msvc6::String_AssignChars), &local, text, msvc6::detail::Length(text));
    CallThis<String*>(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), message, static_cast<const String*>(&local),
                      0u, msvc6::detail::Npos());
    Tidy(&local, 1);
}

// The text `id` into `message` through a constructed local.
void AssignThroughConstruct(String* message, const char* text) {
    String local;
    CallThis<String*>(S3RE_CALL(kConstructText, msvc6::String_FromText), &local, text, &kAllocatorByte);
    CallThis<String*>(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), message, static_cast<const String*>(&local),
                      0u, msvc6::detail::Npos());
    Tidy(&local, 1);
}

void AssignEmpty(String* message) {
    const char* empty = texts::kEmpty.c_str();
    CallThis<String*>(S3RE_CALL(kAssignChars, msvc6::String_AssignChars), message, empty, msvc6::detail::Length(empty));
}

void EraseAndTidy(String* s) {
    CallThis<String*>(S3RE_CALL(kErase, msvc6::String_Erase), s, 0u, msvc6::detail::Npos());
    Tidy(s, 1);
}

// The error message for the FTP thread's error code into `message`.
void BuildErrorMessage(DownloadDialog* dialog, String* message) {
    struct ByChars {
        std::uint32_t code;
        std::uint32_t text;
    };
    static constexpr ByChars kByChars[] = {{kErrorCannotConnect, kTextCannotConnect},
                                           {kErrorConnectionReset, kTextConnectionLost},
                                           {kErrorTimeout2, kTextNameNotResolved},
                                           {kErrorLoginFailure, kTextCannotConnect}};
    for (const ByChars& entry : kByChars) {
        if (Error(dialog) == entry.code) {
            const char* text = Text(dialog, entry.text);
            if (text == nullptr) {
                AssignEmpty(message);
            } else {
                AssignThroughChars(message, text);
            }
            return;
        }
    }
    std::uint32_t constructed = 0;
    if (Error(dialog) == kErrorIncorrectPassword || Error(dialog) == kErrorIncorrectUser) {
        constructed = kTextTimeout;
    } else if (Error(dialog) == kErrorExtended) {
        String response;
        String* text = CallThis<String*>(S3RE_CALL(kFtpResponse, Menu_FtpResponseText), Ptr(dialog->ftp), &response);
        const char* prefix = Text(dialog, kTextResponse);
        String joined;
        S3RE_CALL(kConcatLeft, msvc6::String_ConcatCharsLeft2)(&joined, prefix, text);
        CallThis<String*>(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), message,
                          static_cast<const String*>(&joined), 0u, msvc6::detail::Npos());
        EraseAndTidy(&joined);
        EraseAndTidy(&response);
        return;
    } else if (Error(dialog) == kErrorFtpDropped) {
        constructed = kTextConnectionLost;
    } else if (Error(dialog) == kErrorModNotFound) {
        constructed = kTextModuleNotFound;
    } else {
        String response;
        String* text = CallThis<String*>(S3RE_CALL(kFtpResponse, Menu_FtpResponseText), Ptr(dialog->ftp), &response);
        CallThis<String*>(S3RE_CALL(kAssignSubstr, msvc6::String_AssignSubstr), message,
                          static_cast<const String*>(text), 0u, msvc6::detail::Npos());
        EraseAndTidy(&response);
        return;
    }
    const char* text = Text(dialog, constructed);
    if (text == nullptr) {
        AssignEmpty(message);
    } else {
        AssignThroughConstruct(message, text);
    }
}

std::uintptr_t Element(const DownloadDialog* dialog) {
    const std::int32_t displacement = reinterpret_cast<const std::int32_t*>(dialog->vbptr)[1];
    return reinterpret_cast<std::uintptr_t>(&dialog->vbptr) + displacement;
}

}  // namespace

// Purpose: Updates the lobby's update-download dialog: shows the progress
// and, when the download has ended, closes the dialog (on an error after
// showing a message for it).
std::uint32_t __fastcall CDownloadDialog_OnPoll(std::uintptr_t self, void*, std::uint32_t) {
    auto* dialog = reinterpret_cast<DownloadDialog*>(self);
    String message;
    Empty(&message);
    std::uint32_t lock = 0;
    CallThis<void*>(S3RE_CALL(kLockConstruct, Win32_CLock_Construct), &lock,
                    CallThis<void*>(S3RE_CALL(kGetLock, CMenuSharedData_GetLock), Ptr(dialog->sharedData)));
    SetProgressLine(dialog);
    if (static_cast<std::uint8_t>(CallThis<std::uint32_t>(S3RE_CALL(kFtpEnded, Menu_FtpByte8C), Ptr(dialog->ftp))) !=
        0) {
        if (Error(dialog) == 0) {
            CallThis<std::uint32_t>(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), Ptr(Element(dialog)),
                                    kDoneCommand, 0u);
        } else {
            BuildErrorMessage(dialog, &message);
            CallThis<std::uint32_t>(S3RE_CALL(kShowMessageBox, MenuDrawThread_ShowMessageBox), Ptr(dialog->drawThread),
                                    static_cast<const String*>(&message), kShowFlag);
            CallThis<std::uint32_t>(S3RE_CALL(kPostCommand, CScreenElement_PostCommand), Ptr(Element(dialog)),
                                    kFailedCommand, 0u);
        }
    }
    CallThis<std::uint32_t>(S3RE_CALL(kLockDestroy, Win32_CLock_Destroy), &lock);
    CallThis<String*>(S3RE_CALL(kErase, msvc6::String_Erase), &message, 0u, msvc6::detail::Npos());
    return CallThis<std::uint32_t>(S3RE_CALL(kTidy, msvc6::String_Tidy), &message, 1u);
}

using PollFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t sender);
S3RE_HOOK(0x0043d1e0, CDownloadDialog_OnPoll, PollFn, Original_CDownloadDialog_OnPoll, CDownloadDialog_OnPoll);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in the scene; the lock, GetLock,
// TextAddress (null or a text of the scene), the FTP getters (ended
// random, the error code one of the listed codes, 0 or random, the same
// for the whole run), FtpResponseText (a text of the scene, possibly
// empty), SetText, ShowMessageBox and PostCommand recording stubs; sprintf
// and the string code run for real. Compared: EAX, the scene, the heap and
// the call log.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x800;
constexpr std::size_t kVbTable = 0x100;
constexpr std::size_t kShared = 0x1000;  // +0x2d8 used
constexpr std::size_t kText = 0x600;
constexpr std::size_t kResponseChars = 0x500;

std::uint32_t g_error;
std::uint32_t g_ended;

void LogString(const String* s) {
    scene::Log({s->len, s->ptr == nullptr ? 0u : 1u});
    for (std::uint32_t i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
}

std::uint32_t __fastcall GetLockStub(const void* shared, void*) {
    scene::Log({static_cast<std::uint32_t>(kGetLock), scene::Norm(scene::Address(shared))});
    return 0x10c40000u;
}
void* __fastcall LockStub(std::uint32_t* lock, void*, std::uint32_t section) {
    scene::Log({static_cast<std::uint32_t>(kLockConstruct), section});
    *lock = section;
    return lock;
}
std::uint32_t __fastcall UnlockStub(std::uint32_t* lock, void*) {
    scene::Log({static_cast<std::uint32_t>(kLockDestroy), *lock});
    return 0x0u;
}
const char* __fastcall TextStub(const void* graphics, void*, std::uint32_t id, std::int32_t variant) {
    scene::Log({static_cast<std::uint32_t>(kTextAddress), scene::Norm(scene::Address(graphics)), id,
                static_cast<std::uint32_t>(variant)});
    if (scene::Current().rng.Chance(1, 6)) {
        return nullptr;
    }
    return reinterpret_cast<const char*>(scene::SceneAt(kText + 0x40 * (id & 3)));
}
std::uint32_t __fastcall PositionStub(const void* ftp, void*) {
    scene::Log({static_cast<std::uint32_t>(kFtpPosition), scene::Norm(scene::Address(ftp))});
    return scene::Current().rng.Next32() % 100000;
}
std::uint32_t __fastcall EndedStub(const void* ftp, void*) {
    scene::Log({static_cast<std::uint32_t>(kFtpEnded), scene::Norm(scene::Address(ftp))});
    return g_ended;
}
std::uint32_t __fastcall ErrorStub(const void* ftp, void*) {
    scene::Log({static_cast<std::uint32_t>(kFtpError), scene::Norm(scene::Address(ftp))});
    return g_error;
}
String* __fastcall ResponseStub(const void* ftp, void*, String* result) {
    scene::Log({static_cast<std::uint32_t>(kFtpResponse), scene::Norm(scene::Address(ftp))});
    test::Rng& rng = scene::Current().rng;
    if (rng.Chance(1, 4)) {
        result->ptr = nullptr;
        result->len = 0;
        result->res = 0;
        return result;
    }
    std::uint8_t* chars = scene::ScenePtr(kResponseChars);
    chars[-1] = static_cast<std::uint8_t>(rng.Below(3));
    const std::uint32_t length = 1 + rng.Below(20);
    for (std::uint32_t i = 0; i < length; ++i) {
        chars[i] = static_cast<std::uint8_t>('a' + rng.Below(26));
    }
    chars[length] = 0;
    result->ptr = reinterpret_cast<char*>(chars);
    result->len = length;
    result->res = length;
    return result;
}
std::uint32_t __fastcall SetTextStub(const void* text, void*, String argument) {
    scene::Log({static_cast<std::uint32_t>(kStaticSetText), scene::Norm(scene::Address(text))});
    LogString(&argument);
    msvc6::String_Destroy(&argument, nullptr);
    return 0x5e7u;
}
std::uint32_t __fastcall ShowStub(const void* thread, void*, const String* text, std::uint32_t flag) {
    scene::Log({static_cast<std::uint32_t>(kShowMessageBox), scene::Norm(scene::Address(thread)),
                scene::Norm(scene::Address(text)), flag});
    LogString(text);
    return 0x5b0c0000u;
}
std::uint32_t __fastcall PostStub(const void* element, void*, std::uint32_t command, std::uint32_t value) {
    scene::Log({static_cast<std::uint32_t>(kPostCommand), scene::Norm(scene::Address(element)), command, value});
    return 0x9057c000u ^ command;
}

void Compare(test::Context& ctx, PollFn ours, int cases) {
    test::ScopedJump j1(kGetLock, reinterpret_cast<const void*>(&GetLockStub));
    test::ScopedJump j2(kLockConstruct, reinterpret_cast<const void*>(&LockStub));
    test::ScopedJump j3(kLockDestroy, reinterpret_cast<const void*>(&UnlockStub));
    test::ScopedJump j4(kTextAddress, reinterpret_cast<const void*>(&TextStub));
    test::ScopedJump j5(kFtpPosition, reinterpret_cast<const void*>(&PositionStub));
    test::ScopedJump j6(kFtpEnded, reinterpret_cast<const void*>(&EndedStub));
    test::ScopedJump j7(kFtpError, reinterpret_cast<const void*>(&ErrorStub));
    test::ScopedJump j8(kFtpResponse, reinterpret_cast<const void*>(&ResponseStub));
    test::ScopedJump j9(kStaticSetText, reinterpret_cast<const void*>(&SetTextStub));
    test::ScopedJump j10(kShowMessageBox, reinterpret_cast<const void*>(&ShowStub));
    test::ScopedJump j11(kPostCommand, reinterpret_cast<const void*>(&PostStub));
    static constexpr std::uint32_t kCodes[] = {0,
                                               kErrorCannotConnect,
                                               kErrorConnectionReset,
                                               kErrorTimeout2,
                                               kErrorLoginFailure,
                                               kErrorIncorrectPassword,
                                               kErrorIncorrectUser,
                                               kErrorExtended,
                                               kErrorFtpDropped,
                                               kErrorModNotFound,
                                               0x80070005u};
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + 0x04, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, 0x40 + 4 * fill.Below(16));
        scene::Put32(kThis + 0xc4, scene::SceneAt(kShared));
        for (std::size_t k = 0; k < 4; ++k) {
            const std::uint32_t length = fill.Below(12);
            for (std::uint32_t c = 0; c < length; ++c) {
                s[kText + 0x40 * k + c] = static_cast<std::uint8_t>('A' + fill.Below(26));
            }
            s[kText + 0x40 * k + length] = 0;
        }
        g_error = kCodes[fill.Below(11)];
        g_ended = fill.Chance(1, 4) ? (fill.Next32() & 0xffffff00u) : fill.Next32() | 1;
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(
            initial, options, [&] { return scene::Norm(Original_CDownloadDialog_OnPoll(self, nullptr, 0)); });
        const scene::Result b = scene::Run(initial, options, [&] { return scene::Norm(ours(self, nullptr, 0)); });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CDownloadDialog_OnPoll", i)) {
            return;
        }
    }
}

// Wrong: 0x80072eff shows text 0x900bb.
std::uint32_t __fastcall WrongPoll(std::uintptr_t self, void* edx, std::uint32_t sender) {
    if (g_error == kErrorConnectionReset) {
        g_error = kErrorCannotConnect;
        const std::uint32_t eax = CDownloadDialog_OnPoll(self, edx, sender);
        g_error = kErrorConnectionReset;
        return eax;
    }
    return CDownloadDialog_OnPoll(self, edx, sender);
}

}  // namespace

S3RE_TEST(DownloadDialogPoll_MatchOriginal) {
    Compare(ctx, &CDownloadDialog_OnPoll, 3000);
}

S3RE_TEST(DownloadDialogPoll_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongPoll, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
