// Members of the lobby screens (Dirk\LobbyDialogs.cpp; lobbydialogs-r16).
// All thiscall unless noted.
//
// Lobby helpers:
//   0x0043abc0 Lobby_ClearSerial () (ECX unused): GameConfig::SetSerial
//              (0x411bc0) on g_config with an empty string (a local built
//              from "" through two empty temporaries: no allocations; its
//              allocator byte an uninitialized stack byte, never read), the
//              local destroyed. Called by 0x43b6ec. EAX: what the local's
//              _Tidy left (unused).
//
// CLogonStatusDialog (constructor 0x43a5a0; the lobby log-on progress):
//   0x0043aa30 Close (command) ret 4: +0xcc = -1, CMenuSharedData::
//              DisconnectFromLobby (0x467890) on +0xc0, DebugLog("Survived"),
//              PostCommand(command, 0) (0x416140) to the element (the virtual
//              base: this + 4 + vbtable[1]), then the static text +0x114 shows
//              text 0x9005f (CGraphicsData::TextAddress 0x5faaa0 on +0xc4, -1):
//              CStaticText::SetText (0x41c810) with a string by value, a copy
//              of the text or empty when there is none. The original builds
//              that copy through two temporaries that share one buffer (one
//              allocation, count 0 at the end, as ours); the allocator bytes
//              of its temporaries and of the argument are uninitialized stack
//              (never read; ours 0). EAX unused.
//   0x0043bed0 RunDownloadDialog (): a CDownloadDialog (0x12c bytes, operator
//              new; constructor 0x43cad0(+0xc4, +0xc8, +0xc0, 1)), null:
//              Win32::ThrowOutOfMemory("lpDialog", LobbyDialogs.cpp, 0x237);
//              CDrawThread::RunModalDialog (0x496cd0) on +0xc8; Close(11 when it
//              returned 2, else 1); the dialog deleted through its virtual
//              base's slot 0 (1). The constructor throwing frees the block
//              (the original's unwind, ours a __finally). EAX unused.
//
// CCreatePlayerDialog (constructor 0x43bf90):
//   0x0043c460 GetTexts (name*, password*) ret 8: the two edit controls' texts
//              (+0xc8 and +0x158, CEditControl::GetText 0x418a10 into a local
//              each) copied into the caller's strings: the name with
//              assign(local, 0, npos) (0x401d60), the password with the same
//              assign inlined (npos from 0x655390, the self-assignment branch
//              dead: the source is a local); each local destroyed (_Split
//              0x4020a0, erase, _Tidy(true)). EAX: what the last _Tidy left
//              (the only caller, 0x43a130, ignores it).
//
// CCreateGroupDialog (constructor 0x43d9a0):
//   0x0043e2c0 GetTexts (a*, b*, c*) ret 0xc: the same for three edit controls
//              (+0xc8, +0x158, +0x1e8), each assign(local, 0, npos) through
//              0x401d60. EAX unused (the only caller is 0x442fb0).

#include "game/graphics/gfx_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/menus_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/debug_log.h"
#include "game/ui/controls_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include <windows.h>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/game_config_lobby.cpp
std::uint32_t __fastcall GameConfig_SetSerial(GameConfig* self, void*, const msvc6::String* serial);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(ui::CEditControl* self, void*, msvc6::String* result);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
void* __cdecl Crt_OperatorNew(std::uint32_t size);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

using msvc6::String;

namespace logon_status {
constexpr std::uint32_t kClosedTextId = 0x9005f;  // raw-ok: a text id (CGraphicsData::TextAddress)
constexpr std::uint32_t kDownloadDialogBytes = 0x12c;
constexpr std::int32_t kOutOfMemoryLine = 0x237;
constexpr std::uint32_t kModalResult2 = 2;
constexpr std::uint32_t kCommandAfterResult2 = 11;
constexpr std::uint32_t kCommandOtherwise = 1;
}  // namespace logon_status

namespace callee {
constexpr std::uint32_t kSetSerial = 0x00411bc0;    // GameConfig::SetSerial(const string&)
constexpr std::uint32_t kStaticSetText = 0x0041c810;  // CStaticText::SetText(string by value)
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
constexpr std::uint32_t kThrowOutOfMemory = 0x00610960;   // Win32::ThrowOutOfMemory
}  // namespace callee

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

int FreeAndPass(std::uint32_t block) {
    S3RE_CALL_AS(callee::kOperatorDelete, msvc6::Crt_OperatorDelete, void(__cdecl*)(std::uint32_t))(block);
    return EXCEPTION_CONTINUE_SEARCH;
}

CDownloadDialog* ConstructDownloadDialog(std::uint32_t block, CLogonStatusDialog* self) {
    CDownloadDialog* dialog = nullptr;
    __try {
        dialog = reinterpret_cast<CDownloadDialog*>(reinterpret_cast<CDownloadDialog*>(block)->Construct(
            reinterpret_cast<std::uintptr_t>(self->graphics), Address(self->draw_thread), Address(self->shared), 1u));
    } __finally {
        if (AbnormalTermination()) {
            FreeAndPass(block);
        }
    }
    return dialog;
}

// result = the edit control's text (a local copy, assigned, destroyed).
void CopyEditText(ui::CEditControl& edit, String* result) {
    String text;
    msvc6::String_AssignSubstr(result, nullptr, edit.GetText(&text), 0, g_stringNpos.get());
    msvc6::String_Destroy(&text, nullptr);
}

}  // namespace

// Purpose: Ends the lobby log-on status dialog: disconnects from the lobby,
// passes the result on as a command and shows the closing text.
std::uint32_t __fastcall CLogonStatusDialog_Close(CLogonStatusDialog* self, void*, std::uint32_t command) {
    self->state = -1;
    self->shared->DisconnectFromLobby();
    GameDebugLog(texts::kSurvived);
    self->Element()->PostCommand(command, 0u);
    const auto text =
        reinterpret_cast<const char*>(self->graphics
                                          ->TextAddress(logon_status::kClosedTextId, 0xffffffffu));
    String argument;
    argument.allocator = 0;  // uninitialized stack in the original; never read
    msvc6::detail::Clear(&argument);
    if (text != nullptr) {
        msvc6::String_AssignChars(&argument, nullptr, text, msvc6::detail::Length(text));
    }
    S3RE_CALL(callee::kStaticSetText, CStaticText_SetText)(&self->status_text, nullptr,
                                                           argument);
    return 0;  // EAX unused
}

// Purpose: Shows the download dialog (probably an update offered by the
// lobby) modally, then ends the status dialog with its outcome.
std::uint32_t __fastcall CLogonStatusDialog_RunDownloadDialog(CLogonStatusDialog* self, void*) {
    const std::uint32_t block = reinterpret_cast<std::uint32_t>(
        S3RE_CALL(callee::kOperatorNew, msvc6::Crt_OperatorNew)(logon_status::kDownloadDialogBytes));
    CDownloadDialog* const dialog = block != 0 ? ConstructDownloadDialog(block, self) : nullptr;
    if (dialog == nullptr) {
        S3RE_CALL(callee::kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpDialog, texts::kLobbyDialogsFile,
                                                                     logon_status::kOutOfMemoryLine);
    }
    const std::uint32_t result =
        self->draw_thread->RunModalDialog(Address(dialog));
    self->Close(result == logon_status::kModalResult2 ? logon_status::kCommandAfterResult2
                                                      : logon_status::kCommandOtherwise);
    if (dialog != nullptr) {
        dialog->Element()->Virtual().DeletingDestructor(1);
    }
    return 0;  // EAX unused
}

// Purpose: Reads the player name and password typed into the dialog that
// creates a lobby player account.
std::uint32_t __fastcall CCreatePlayerDialog_GetTexts(CCreatePlayerDialog* self, void*, String* name, String* password) {
    CopyEditText(self->name_edit, name);
    // (The original inlines this assign; the same steps.)
    CopyEditText(self->password_edit, password);
    return 0;  // EAX unused by the caller
}

// Purpose: Forgets the serial number stored in the game's configuration
// (probably after the lobby server rejected it).
std::uint32_t __fastcall Lobby_ClearSerial(std::uintptr_t, void*) {
    String serial;
    serial.allocator = 0;  // uninitialized in the original; never read
    msvc6::detail::Clear(&serial);
    using SetSerialFn = void(__fastcall*)(void*, void*, const String*);
    S3RE_CALL(callee::kSetSerial, GameConfig_SetSerial)(reinterpret_cast<game::GameConfig*>(&g_config), nullptr,
                                                        &serial);
    msvc6::String_Destroy(&serial, nullptr);
    return 0;  // EAX unused
}

// Purpose: Reads the three texts typed into the dialog that creates a lobby
// group: its name, description and password.
std::uint32_t __fastcall CCreateGroupDialog_GetTexts(CCreateGroupDialog* self, void*, String* name, String* description, String* password) {
    CopyEditText(self->name_edit, name);
    CopyEditText(self->description_edit, description);
    CopyEditText(self->password_edit, password);
    return 0;  // EAX unused
}

using GetTextsFn = std::uint32_t(__fastcall*)(CCreatePlayerDialog* self, void* edx, String* name, String* password);
using GetGroupTextsFn = std::uint32_t(__fastcall*)(CCreateGroupDialog* self, void* edx, String* a, String* b, String* c);
using ClearSerialFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using CloseFn = std::uint32_t(__fastcall*)(CLogonStatusDialog* self, void* edx, std::uint32_t command);

S3RE_HOOK(0x0043c460, CCreatePlayerDialog_GetTexts, decltype(&CCreatePlayerDialog_GetTexts), Original_CCreatePlayerDialog_GetTexts,
          CCreatePlayerDialog_GetTexts);
S3RE_HOOK(0x0043e2c0, CCreateGroupDialog_GetTexts, decltype(&CCreateGroupDialog_GetTexts), Original_CCreateGroupDialog_GetTexts,
          CCreateGroupDialog_GetTexts);
S3RE_HOOK(0x0043aa30, CLogonStatusDialog_Close, decltype(&CLogonStatusDialog_Close), Original_CLogonStatusDialog_Close, CLogonStatusDialog_Close);
S3RE_HOOK(0x0043bed0, CLogonStatusDialog_RunDownloadDialog, decltype(&CLogonStatusDialog_RunDownloadDialog), Original_CLogonStatusDialog_RunDownloadDialog,
          CLogonStatusDialog_RunDownloadDialog);
S3RE_HOOK(0x0043abc0, Lobby_ClearSerial, ClearSerialFn, Original_Lobby_ClearSerial, Lobby_ClearSerial);

#if S3RE_WITH_TESTS
// ---- tests (game/ui/member_test_kit.h)
//
// GetTexts: CEditControl::GetText is a recording stub that hands out one of
// three texts of the buffer (or an empty one), without taking a reference,
// like a copy whose reference the local's destruction gives back. The
// texts' and the outputs' buffers lie in the buffer with count bytes 1..
// 0x80 (shared: no allocation, so the buffer compares; the copy paths are
// the emulator spec's). Compared: the calls, the whole buffer.

namespace {

namespace callee {
constexpr std::uint32_t kEditGetText = 0x00418a10;  // CEditControl::GetText(result)
S3RE_CODE_CONSTANT std::uint32_t kDisconnect = S3RE_CODE(0x00467890, CMenuSharedData_DisconnectFromLobby);   // CMenuSharedData::DisconnectFromLobby
S3RE_CODE_CONSTANT std::uint32_t kPostCommand = S3RE_CODE(0x00416140, CScreenElement_PostCommand);  // CScreenElement::PostCommand
S3RE_CODE_CONSTANT std::uint32_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);  // CGraphicsData::TextAddress(id, -1)
S3RE_CODE_CONSTANT std::uint32_t kDownloadConstruct = S3RE_CODE(0x0043cad0, CDownloadDialog_Construct);  // CDownloadDialog::CDownloadDialog
S3RE_CODE_CONSTANT std::uint32_t kRunModal = S3RE_CODE(0x00496cd0, MenuDrawThread_RunModalDialog);           // CDrawThread::RunModalDialog
S3RE_CODE_CONSTANT std::uint32_t kClose = S3RE_CODE(0x0043aa30, CLogonStatusDialog_Close);              // CLogonStatusDialog::Close
}  // namespace callee

namespace logon_status {
constexpr std::int32_t kVbPtr = 0x4;
constexpr std::int32_t kDrawThread = 0xc8;  // CDrawThread*
}  // namespace logon_status

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: lobby dialog fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

namespace kit = game::ui::kit;
using kit::kThis;

constexpr std::size_t kSources = 0x0400;  // three texts, 16 bytes apart
constexpr std::size_t kChars = 0x0500;    // their characters, 0x40 apart (count byte before)
constexpr std::size_t kName = 0x0700;
constexpr std::size_t kPassword = 0x0710;
constexpr std::size_t kThird = 0x0720;

std::uint32_t __fastcall FakeEditGetText(std::uint32_t self, void*, std::uint32_t result) {
    const std::uint32_t hash = kit::Record(callee::kEditGetText, self, &result, 1, false);
    const std::uintptr_t base = kit::Current().base;
    String* out = reinterpret_cast<String*>(result);
    const std::uint32_t pick = (hash * 2654435761u) >> 30;  // (the hash's low bits barely depend on `self`)
    if (pick == 3) {
        out->ptr = nullptr;
        out->len = 0;
        out->res = 0;
    } else {
        std::memcpy(reinterpret_cast<std::uint8_t*>(out) + 4,
                    reinterpret_cast<const std::uint8_t*>(base + kSources + 16 * pick) + 4, 12);
    }
    return result;
}

// SetSerial: records the config's address and the string's fields (the
// allocator byte is the original's uninitialized stack).
std::uint32_t __fastcall FakeSetSerial(std::uint32_t self, void*, std::uint32_t text) {
    std::uint32_t fields[4] = {};
    std::memcpy(fields, reinterpret_cast<const std::uint8_t*>(text) + 4, 12);
    fields[3] = self;
    return kit::Record(callee::kSetSerial, 0, fields, 4, false);
}

void PutText(test::Rng& rng, std::uint8_t* b, std::size_t at, std::size_t chars) {
    static constexpr std::uint8_t kCounts[] = {1, 2, 9, 0x80};
    if (rng.Below(5) == 0) {
        kit::Put(b, at + 4, 0);
        kit::Put(b, at + 8, 0);
        kit::Put(b, at + 12, 0);
        return;
    }
    const std::uint32_t length = 1 + rng.Below(20);
    kit::Link(b, at + 4, chars);
    kit::Put(b, at + 8, length);
    kit::Put(b, at + 12, length + rng.Below(8));
    b[chars - 1] = kCounts[rng.Below(4)];
    for (std::uint32_t k = 0; k < length; ++k) {
        b[chars + k] = static_cast<std::uint8_t>('a' + rng.Below(26));
    }
    b[chars + length] = 0;
}

void GetTextsSetup(test::Rng& rng, std::uint8_t* b) {
    for (std::size_t k = 0; k < 3; ++k) {
        PutText(rng, b, kSources + 16 * k, kChars + 0x40 * k);
    }
    PutText(rng, b, kName, kChars + 0xc0);
    PutText(rng, b, kPassword, kChars + 0x100);
    PutText(rng, b, kThird, kChars + 0x140);
}

// Wrong: the password read from the name's edit control.
std::uint32_t __fastcall WrongGetTexts(CCreatePlayerDialog* self, void*, String* name, String* password) {
    String text;
    msvc6::String_AssignSubstr(name, nullptr, self->name_edit.GetText(&text), 0, g_stringNpos.get());
    msvc6::String_Destroy(&text, nullptr);
    msvc6::String_AssignSubstr(password, nullptr, self->name_edit.GetText(&text), 0, g_stringNpos.get());
    msvc6::String_Destroy(&text, nullptr);
    return 0;
}

// Wrong: the serial set to the text at 0x7a7868 with its length.
std::uint32_t __fastcall WrongClearSerial(std::uintptr_t, void*) {
    String serial{};
    serial.len = 1;
    using SetSerialFn = void(__fastcall*)(void*, void*, const String*);
    reinterpret_cast<SetSerialFn>(callee::kSetSerial)(&g_config, nullptr, &serial);
    return 0;
}

// Wrong: the second and third texts swapped.
std::uint32_t __fastcall WrongGroupTexts(CCreateGroupDialog* self, void* edx, String* a, String* b, String* c) {
    return CCreateGroupDialog_GetTexts(reinterpret_cast<CCreateGroupDialog*>(self), edx, a, c, b);
}

// ---- CLogonStatusDialog: `this` at kThis with its vbptr (+4) leading to
// a fake element; TextAddress returns a text of the buffer or null; the
// download dialog's block lies at kDialog (its vbptr at +4, the virtual
// base's slot 0 the deleting destructor), operator new returns it or null,
// the constructor returns its `this` or (rarely) null, RunModalDialog 0..3.

constexpr std::size_t kStatusChars = 0x0800;  // the closing text
constexpr std::size_t kDialog = 0x0900;
constexpr std::int32_t kDialogDisplacement = 0x80;

std::uint32_t StatusEffect(const kit::Call& call, const std::uint32_t*) {
    std::uint32_t hash = 0x9e3779b9u ^ call.callee;
    hash = hash * 31 + call.self;
    for (std::uint32_t i = 0; i < call.count; ++i) {
        hash = hash * 31 + call.args[i];
    }
    hash ^= hash >> 13;
    const auto base = static_cast<std::uint32_t>(kit::Current().base);
    switch (call.callee) {
    case callee::kTextAddress:
        return hash % 4 == 0 ? 0 : base + kStatusChars;
    case callee::kOperatorNew:
        return hash % 5 == 0 ? 0 : base + kDialog;
    case callee::kDownloadConstruct:
        return hash % 7 == 0 ? 0 : base + (call.self - 0xbe000000u);
    case callee::kRunModal:
        return hash % 4;
    default:
        return hash;
    }
}

// SetText takes a string by value: recorded by its length and characters
// (its buffer and allocator byte differ between the runs), then destroyed
// as the callee does.
std::uint32_t __fastcall FakeStaticSetText(std::uint32_t self, void*, String text) {
    std::uint32_t fields[6] = {text.len, text.res, text.ptr != nullptr ? 1u : 0u, 0, 0, 0};
    if (text.ptr != nullptr) {
        std::memcpy(&fields[3], text.ptr, text.len < 12 ? text.len : 12);
    }
    const std::uint32_t eax = kit::Record(callee::kStaticSetText, self, fields, 6, false);
    msvc6::String_Destroy(&text, nullptr);
    return eax;
}

void StatusSetup(test::Rng& rng, std::uint8_t* b) {
    kit::VbPtr(b, kThis + logon_status::kVbPtr, 0x100, 0);
    kit::VbPtr(b, kDialog + logon_status::kVbPtr, kDialogDisplacement, 1);
    const std::uint32_t length = rng.Below(4) == 0 ? 0 : 1 + rng.Below(30);
    for (std::uint32_t k = 0; k < length; ++k) {
        b[kStatusChars + k] = static_cast<std::uint8_t>('A' + rng.Below(26));
    }
    b[kStatusChars + length] = 0;
}

// Wrong: the command posted with 1 as its second value.
std::uint32_t __fastcall WrongClose(CLogonStatusDialog* self, void* edx, std::uint32_t command) {
    CallThis(callee::kPostCommand, reinterpret_cast<std::uintptr_t>(self->Element()), command, 1u);
    return CLogonStatusDialog_Close(self, edx, command);
}

// Wrong: the dialog not deleted.
std::uint32_t __fastcall WrongRunDownload(std::uintptr_t self, void*) {
    const std::uint32_t block =
        reinterpret_cast<std::uint32_t(__cdecl*)(std::uint32_t)>(callee::kOperatorNew)(logon_status::kDownloadDialogBytes);
    const std::uint32_t dialog =
        block != 0 ? Address(ConstructDownloadDialog(block, reinterpret_cast<CLogonStatusDialog*>(self))) : 0;
    const std::uint32_t result = CallThis(callee::kRunModal, Field<std::uintptr_t>(self, logon_status::kDrawThread), dialog);
    CallThis(callee::kClose, self, result == logon_status::kModalResult2 ? logon_status::kCommandAfterResult2 : logon_status::kCommandOtherwise);
    return 0;
}

struct Members {
    CloseFn close = &CLogonStatusDialog_Close;
    ClearSerialFn runDownload = reinterpret_cast<ClearSerialFn>(&CLogonStatusDialog_RunDownloadDialog);
    GetTextsFn getTexts = &CCreatePlayerDialog_GetTexts;
    ClearSerialFn clearSerial = &Lobby_ClearSerial;
    GetGroupTextsFn groupTexts = &CCreateGroupDialog_GetTexts;
};

int CompareMembers(test::Context& ctx, const Members& ours, int cases) {
    const GetTextsFn getTexts = ours.getTexts;
    const ClearSerialFn clearSerial = ours.clearSerial;
    test::PatchJump(callee::kEditGetText, reinterpret_cast<const void*>(&FakeEditGetText));
    test::PatchJump(callee::kSetSerial, reinterpret_cast<const void*>(&FakeSetSerial));
    const int before = ctx.failures();
    kit::Compare(
        ctx, "ClearSerial", cases / 10, [](test::Rng&, std::uint8_t*) {},
        [](std::uintptr_t base, test::Rng&) { return Original_Lobby_ClearSerial(base + kThis, nullptr) & 0; },
        [&](std::uintptr_t base, test::Rng&) { return clearSerial(base + kThis, nullptr) & 0; });
    kit::Compare(
        ctx, "GetTexts", cases, GetTextsSetup,
        [](std::uintptr_t base, test::Rng&) {
            return Original_CCreatePlayerDialog_GetTexts(reinterpret_cast<CCreatePlayerDialog*>(base + kThis), nullptr, reinterpret_cast<String*>(base + kName),
                                                         reinterpret_cast<String*>(base + kPassword)) &
                   0;
        },
        [&](std::uintptr_t base, test::Rng&) {
            return getTexts(reinterpret_cast<CCreatePlayerDialog*>(base + kThis), nullptr, reinterpret_cast<String*>(base + kName),
                            reinterpret_cast<String*>(base + kPassword)) &
                   0;
        });
    kit::Compare(
        ctx, "GroupTexts", cases, GetTextsSetup,
        [](std::uintptr_t base, test::Rng&) {
            return Original_CCreateGroupDialog_GetTexts(reinterpret_cast<CCreateGroupDialog*>(base + kThis), nullptr, reinterpret_cast<String*>(base + kName),
                                                        reinterpret_cast<String*>(base + kPassword),
                                                        reinterpret_cast<String*>(base + kThird)) &
                   0;
        },
        [&](std::uintptr_t base, test::Rng&) {
            return ours.groupTexts(reinterpret_cast<CCreateGroupDialog*>(base + kThis), nullptr, reinterpret_cast<String*>(base + kName),
                                   reinterpret_cast<String*>(base + kPassword), reinterpret_cast<String*>(base + kThird)) &
                   0;
        });
    test::UnpatchJump(callee::kSetSerial);
    test::UnpatchJump(callee::kEditGetText);
    {
        kit::Stubs stubs;
        stubs.This<callee::kDisconnect, 0>()
            .Cdecl<0x00428720, 1>()  // DebugLog
            .This<callee::kPostCommand, 2>()
            .This<callee::kTextAddress, 2>();
        test::PatchJump(callee::kStaticSetText, reinterpret_cast<const void*>(&FakeStaticSetText));
        kit::Compare(
            ctx, "Close", cases / 4, StatusSetup,
            [](std::uintptr_t base, test::Rng& r) {
                return Original_CLogonStatusDialog_Close(reinterpret_cast<CLogonStatusDialog*>(base + kThis), nullptr, r.Next32()) & 0;
            },
            [&](std::uintptr_t base, test::Rng& r) { return ours.close(reinterpret_cast<CLogonStatusDialog*>(base + kThis), nullptr, r.Next32()) & 0; },
            0xffffffffu, &StatusEffect);
        test::UnpatchJump(callee::kStaticSetText);
    }
    {
        kit::Stubs stubs;
        stubs.Cdecl<callee::kOperatorNew, 1>()
            .Cdecl<callee::kOperatorDelete, 1>()
            .This<callee::kDownloadConstruct, 4>()
            .Fast<callee::kThrowOutOfMemory, 1>()
            .This<callee::kRunModal, 1>()
            .This<callee::kClose, 1>();
        kit::Compare(
            ctx, "RunDownloadDialog", cases / 4, StatusSetup,
            [](std::uintptr_t base, test::Rng&) {
                return Original_CLogonStatusDialog_RunDownloadDialog(reinterpret_cast<CLogonStatusDialog*>(base + kThis), nullptr) & 0;
            },
            [&](std::uintptr_t base, test::Rng&) { return ours.runDownload(base + kThis, nullptr) & 0; }, 0xffffffffu,
            &StatusEffect);
    }
    return ctx.failures() - before;
}

}  // namespace

S3RE_TEST(LobbyDialogMembers_MatchOriginal) {
    CompareMembers(ctx, Members{}, 2000);
}

S3RE_TEST(LobbyDialogMembers_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 5; ++k) {
        Members wrong;
        switch (k) {
        case 3: wrong.close = &WrongClose; break;
        case 4: wrong.runDownload = &WrongRunDownload; break;
        case 0: wrong.getTexts = &WrongGetTexts; break;
        case 1: wrong.clearSerial = &WrongClearSerial; break;
        default: wrong.groupTexts = &WrongGroupTexts; break;
        }
        test::Context probe(ctx.name(), 1 + k, /*quiet=*/true);
        if (CompareMembers(probe, wrong, 300) == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong implementation %d not detected", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
