// Menus::priv::CLogonStatusDialog::OnPoll (0x0043adb0; Dirk\LobbyDialogs.cpp,
// r20-part1), with the code after its two catch blocks that Ghidra took for
// functions (0x43b488, 0x43b6ec; re/false_starts.tsv). thiscall (unused)
// ret 4. The log-on dialog's periodic step, a small state machine in +0xcc
// (1 logging on, 2 asking for the servers, 3 connecting, 4 connected, -1
// closed by Close 0x43aa30).
//
//   locals: a WCValSortedVector<String> (0x414510(10, 5), vtable 0x656d04),
//     a WCValOrderedVector<String> (the same, vtable 0x655440), a
//     WCValOrderedVector<unsigned int> (0x44ce10(10, 5), vtable 0x656d44),
//     then a Win32::CLock 0x60da00 on CMenuSharedData::GetLock 0x4672d0
//     (+0xc0); at the end (and when an exception leaves) destroyed in
//     reverse order (0x60da20, 0x44caa0, 0x409d50, 0x44c980; EAX: the last);
//   timeout (states 1..3): timeGetTime - (+0xd0) > App::WaitTime(8)
//     0x40d0e0: message text 0x90062, in state 3 CLobbyClient::Logout
//     0x5dd380 (shared +0x160), Close(1);
//   state 1 (try block, catch (CLobbyClientError*)): CLobbyClient::GetPatchInfos
//     0x5dcc70 (g_versionNumber, the dword at 0x7a7ff8, GameConfig::Dword28
//     0x4120a0, &the three vectors, &result); true: result 0 -> state 2,
//     status text 0x90061; else message 0x90064 with buttons (kind 3), yes
//     (1): the vectors copied into shared +0x284, +0x2a0 (0x44e340(0),
//     0x44cf10), +0x2bc (0x437fe0(0), 0x463ab0), result into shared +0x2d8,
//     RunDownloadDialog 0x43bed0; no: Close(1). The catch: error code (+0x18,
//     0x613900) 10 / 6 / 7: the error deleted (slot 0 (1)), message 0x90065
//     / 0x90066 / 0x900b2, Close(1); other codes rethrown;
//   state 2 (try block, catch (CLobbyClientError*)): GetLobbyServerNames
//     0x5dccb0(15000) assigned to +0xd4 (resize(0), assign) and the
//     temporary destroyed (vtable 0x656d2c, 0x44cf50); servers listed: state
//     3, SetTexts 0x5dce50 (GameConfig::SerialNumber 0x411a90, +0xf4 name,
//     +0x104 password), status text 0x90063. The catch: code 0x1e: deleted,
//     message 0x90062, Close(1); other codes swallowed (not deleted);
//   state 3: 0x5dd090 (the first server +0xd4[IndexCheck(0)], the bytes
//     +0xf0, +0xf1): 0 -> state 4, PostCommand(2, 0) to the element, status
//     text 0x90068; 3 -> nothing; 4 / 5 -> message 0x9009f (+0xf0 set) or
//     0x90069; 8 -> 0x90017 and Lobby_ClearSerial 0x43abc0; 7 / 9 / 10 / 11
//     / 12 -> 0x9009d / 0x9009e / 0x900ee / 0x900f3 / 0x90139; other ->
//     DebugLog("LogonResult %u") and string(text 0x9006a, npos) 0x401a10;
//     each message followed by Close(1).
//
// A message: a string (empty, then the text through two temporaries:
// string(text) 0x407a50, string(that, 0, npos) 0x4078a0, assign 0x401d60),
// CDrawThread::ShowMessageBox 0x496d50 (+0xc8, &string, kind), erase
// 0x407b10, _Tidy(true). A status text: the same string built as the
// by-value argument of CStaticText::SetText 0x41c810 (+0x114).
//
// Differences from the original (docs/todo/known-differences.md): the
// strings' allocator bytes and Login's result are uninitialized stack in
// the original (ours 0; never read); the unwinding of the message strings
// when a callee inside a try block throws is not mirrored (the locals of
// the whole function and the serial number string around SetTexts are).

#include "game/net/menu_shared_layout.h"
#include "game/framework/framework_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/menus_layout.h"
#include "watcom/ptr_vector.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_scene_stubs.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h).
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/wait_times.cpp
std::uint32_t __fastcall App_WaitTime(std::uint32_t kind);
// net/lobby_client.cpp
std::uint32_t __fastcall LobbyClient_CLobbyClient_GetPatchInfos(lobby::LobbyClient* self, void*, std::uint32_t a0, std::uint32_t a1,
                                                                std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                                                std::uint32_t a5, std::uint32_t a6);
// net/lobby_server_names.cpp
watcom::VectorBase* __fastcall LobbyClient_GetLobbyServerNames(void* selfPtr, void*, watcom::VectorBase* result,
                                                               std::uint32_t);
// ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(watcom::VectorBase* self, void*, std::int32_t index);
// ui/ui_static_text.cpp
std::uint32_t __fastcall CStaticText_SetText(ui::CStaticText* self, void*, msvc6::String text);
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

using msvc6::String;
using watcom::VectorBase;

namespace poll {
// The dialog's fields.
constexpr std::int32_t kVbPtr = 0x4;
constexpr std::int32_t kShared = 0xc0;      // CMenuSharedData*
constexpr std::int32_t kGraphics = 0xc4;    // CGraphicsData*
constexpr std::int32_t kState = 0xcc;
constexpr std::int32_t kStartTime = 0xd0;   // timeGetTime at the start
constexpr std::int32_t kServers = 0xd4;     // WCValOrderedVector<String> (16-byte elements)
constexpr std::int32_t kNewPlayer = 0xf0;   // byte
constexpr std::int32_t kName = 0xf4;        // String
constexpr std::int32_t kPassword = 0x104;   // String
// CMenuSharedData's.
constexpr std::int32_t kSharedClient = 0x160;     // LobbyClient::CLobbyClient*
constexpr std::int32_t kSharedServers = 0x284;    // WCValVector<String>
constexpr std::int32_t kSharedFiles = 0x2a0;      // WCValVector<String>
constexpr std::int32_t kSharedIds = 0x2bc;        // vector<unsigned int>
constexpr std::int32_t kSharedDownload = 0x2d8;   // Login's result

enum State : std::int32_t { kLoggingOn = 1, kListingServers = 2, kConnecting = 3, kConnected = 4 };

constexpr std::uint32_t kWaitKind = 8;           // App::WaitTime(8): the log-on timeout
constexpr std::uint32_t kServerListWait = 15000;  // GetLobbyServerNames' argument
constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;
constexpr std::uint32_t kBoxOk = 1;              // ShowMessageBox kinds
constexpr std::uint32_t kBoxYesNo = 3;
constexpr std::uint32_t kAnswerYes = 1;
constexpr std::uint32_t kCloseCommand = 1;
constexpr std::uint32_t kConnectedCommand = 2;
constexpr std::uint32_t kServerSize = 16;
constexpr std::uint32_t kAllChars = 0xffffffffu;

// Text ids (CGraphicsData::TextAddress).
constexpr std::uint32_t kTextTimeout = 0x90062;  // raw-ok: a text id
constexpr std::uint32_t kTextLoggedOn = 0x90061;  // raw-ok: a text id
constexpr std::uint32_t kTextDownload = 0x90064;  // raw-ok: a text id
constexpr std::uint32_t kTextError10 = 0x90065;  // raw-ok: a text id
constexpr std::uint32_t kTextError6 = 0x90066;  // raw-ok: a text id
constexpr std::uint32_t kTextError7 = 0x900b2;  // raw-ok: a text id
constexpr std::uint32_t kTextServersListed = 0x90063;  // raw-ok: a text id
constexpr std::uint32_t kTextConnected = 0x90068;  // raw-ok: a text id
constexpr std::uint32_t kTextRefusedNew = 0x9009f;  // raw-ok: a text id
constexpr std::uint32_t kTextRefused = 0x90069;  // raw-ok: a text id
constexpr std::uint32_t kTextResult8 = 0x90017;  // raw-ok: a text id
constexpr std::uint32_t kTextResult7 = 0x9009d;  // raw-ok: a text id
constexpr std::uint32_t kTextResult9 = 0x9009e;  // raw-ok: a text id
constexpr std::uint32_t kTextResult10 = 0x900ee;  // raw-ok: a text id
constexpr std::uint32_t kTextResult11 = 0x900f3;  // raw-ok: a text id
constexpr std::uint32_t kTextResult12 = 0x90139;  // raw-ok: a text id
constexpr std::uint32_t kTextOtherResult = 0x9006a;  // raw-ok: a text id

// CLobbyClientError codes the catch blocks handle.
constexpr std::uint32_t kErrorCode10 = 10;
constexpr std::uint32_t kErrorCode6 = 6;
constexpr std::uint32_t kErrorCode7 = 7;
constexpr std::uint32_t kErrorCodeServerList = 0x1e;
}  // namespace poll

namespace callee {
S3RE_CODE_CONSTANT std::uint32_t kStringVectorConstruct = S3RE_CODE(0x00414510, VectorConstructor_414510);  // WCVectorBase<String>(capacity, grow)
S3RE_CODE_CONSTANT std::uint32_t kUIntVectorConstruct = S3RE_CODE(0x0044ce10, VectorConstructor_44ce10);    // WCVectorBase<unsigned int>(capacity, grow)
S3RE_CODE_CONSTANT std::uint32_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);                // CMenuSharedData::GetLock
S3RE_CODE_CONSTANT std::uint32_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);          // Win32::CLock::CLock(section)
S3RE_CODE_CONSTANT std::uint32_t kLockDestruct = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);           // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uint32_t kUIntVectorDestruct = S3RE_CODE(0x0044caa0, VectorDestructor_44caa0);     // ~WCValOrderedVector<unsigned int>
S3RE_CODE_CONSTANT std::uint32_t kFilesDestruct = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);          // ~WCValOrderedVector<String>
S3RE_CODE_CONSTANT std::uint32_t kServersDestruct = S3RE_CODE(0x0044c980, StringVectorDestructor_44c980);        // ~WCValSortedVector<String>
constexpr std::uint32_t kWaitTime = 0x0040d0e0;               // App::WaitTime (fastcall)
S3RE_CODE_CONSTANT std::uint32_t kTextAddress = S3RE_CODE(0x005faaa0, CGraphicsData_TextAddress);            // CGraphicsData::TextAddress(id, n)
S3RE_CODE_CONSTANT std::uint32_t kShowMessageBox = S3RE_CODE(0x00496d50, MenuDrawThread_ShowMessageBox);         // CDrawThread::ShowMessageBox(&text, kind)
S3RE_CODE_CONSTANT std::uint32_t kLogout = S3RE_CODE(0x005dd380, LobbyClient_CLobbyClient_Logout);                 // CLobbyClient::Logout
S3RE_CODE_CONSTANT std::uint32_t kClose = S3RE_CODE(0x0043aa30, CLogonStatusDialog_Close);                  // CLogonStatusDialog::Close(command)
S3RE_CODE_CONSTANT std::uint32_t kDword28 = S3RE_CODE(0x004120a0, GameConfig_Dword28);                // GameConfig::Dword28
constexpr std::uint32_t kLogin = 0x005dcc70;                  // CLobbyClient::GetPatchInfos
constexpr std::uint32_t kStaticSetText = 0x0041c810;          // CStaticText::SetText(string by value)
S3RE_CODE_CONSTANT std::uint32_t kStringsResize = S3RE_CODE(0x0044e340, LobbyStringVector_Resize_44e340);          // WCValVector<String>::resize
S3RE_CODE_CONSTANT std::uint32_t kStringsAssign = S3RE_CODE(0x0044cf10, LobbyStringVector_Assign_44cf10);          // WCValVector<String>::operator=
S3RE_CODE_CONSTANT std::uint32_t kIdsResize = S3RE_CODE(0x00437fe0, PtrVector_ResizeClampLength);              // PtrVector::resize
S3RE_CODE_CONSTANT std::uint32_t kIdsAssign = S3RE_CODE(0x00463ab0, DwordVector_Assign);              // DwordVector_Assign
S3RE_CODE_CONSTANT std::uint32_t kRunDownloadDialog = S3RE_CODE(0x0043bed0, CLogonStatusDialog_RunDownloadDialog);      // CLogonStatusDialog::RunDownloadDialog
constexpr std::uint32_t kGetServerNames = 0x005dccb0;         // CLobbyClient::GetLobbyServerNames(result, wait)
S3RE_CODE_CONSTANT std::uint32_t kBareStringsDestruct = S3RE_CODE(0x0044cf50, StringVectorDestructor_44cf50);    // ~WCBareVectorBase<String>
S3RE_CODE_CONSTANT std::uint32_t kSerialNumber = S3RE_CODE(0x00411a90, GameConfig_SerialNumber);           // GameConfig::SerialNumber(result)
S3RE_CODE_CONSTANT std::uint32_t kSetTexts = S3RE_CODE(0x005dce50, LobbyClient_CLobbyClient_SetTexts);               // CLobbyClient::SetTexts(a, b, c)
constexpr std::uint32_t kIndexCheck = 0x00428c80;             // WCValOrderedVector<String>::IndexCheck
S3RE_CODE_CONSTANT std::uint32_t kConnect = S3RE_CODE(0x005dd090, LobbyClient_CLobbyClient_LogonToServer);                // Lobby_sub_5dd090(server, newPlayer, remember)
S3RE_CODE_CONSTANT std::uint32_t kPostCommand = S3RE_CODE(0x00416140, CScreenElement_PostCommand);            // CScreenElement::PostCommand
S3RE_CODE_CONSTANT std::uint32_t kClearSerial = S3RE_CODE(0x0043abc0, Lobby_ClearSerial);            // Lobby_ClearSerial
S3RE_CODE_CONSTANT std::uint32_t kErrorCode = S3RE_CODE(0x00613900, GetMemberDword18);              // GetMemberDword18 (the error's code)
S3RE_CODE_CONSTANT std::uint32_t kStringFromChars = S3RE_CODE(0x00401a10, String_FromChars);        // std::string(const char*, n)
}  // namespace callee

constexpr char kCLobbyClientErrorPointerName[] = ".PAVCLobbyClientError@LobbyClient@@";

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: dialog fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

std::uintptr_t Client(CLogonStatusDialog* self) {
    return Field<std::uintptr_t>(static_cast<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(self->shared)), poll::kSharedClient);
}

// The function's locals that live through it.
struct Locals {
    VectorBase servers;
    VectorBase files;
    VectorBase ids;
    std::uint32_t lock;  // Win32::CLock
};

const char* Text(std::uintptr_t self, std::uint32_t id) {
    return reinterpret_cast<const char*>(
        static_cast<std::uintptr_t>(reinterpret_cast<gfx::CGraphicsData*>(Field<std::uintptr_t>(self, poll::kGraphics))
                                        ->TextAddress(id, poll::kAllChars)));
}

// `out` (constructed empty) = the text, through two temporaries.
void AssignTextViaTemporaries(String* out, const char* text) {
    const std::uint8_t allocator = 0;  // uninitialized stack bytes in the original
    out->allocator = allocator;
    msvc6::String_Tidy(out, nullptr, 0);
    if (text == nullptr) {
        return;
    }
    String first;
    msvc6::String_FromText(&first, nullptr, text, &allocator);
    String second;
    msvc6::String_FromSubstr(&second, nullptr, &first, 0, poll::kAllChars, &allocator);
    msvc6::String_AssignSubstr(out, nullptr, &second, 0, g_stringNpos.get());
    msvc6::String_Tidy(&second, nullptr, 1);
    msvc6::String_Tidy(&first, nullptr, 1);
}

// Shows `message` in a message box of `kind`, then destroys it. Returns
// the answer.
std::uint32_t ShowAndDestroy(CLogonStatusDialog* self, String* message, std::uint32_t kind) {
    const std::uint32_t answer = self->draw_thread
                                     ->ShowMessageBox(Address(message), kind);
    msvc6::String_Erase(message, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(message, nullptr, 1);
    return answer;
}

// A message box with text `id`. Returns the answer.
std::uint32_t ShowMessage(CLogonStatusDialog* self, std::uint32_t id, std::uint32_t kind) {
    const char* text = Text(reinterpret_cast<std::uintptr_t>(self), id);
    String message;
    AssignTextViaTemporaries(&message, text);
    return ShowAndDestroy(self, &message, kind);
}

// The status text shows text `id` (a string by value).
void SetStatusText(CLogonStatusDialog* self, std::uint32_t id) {
    const char* text = Text(reinterpret_cast<std::uintptr_t>(self), id);
    String argument;
    AssignTextViaTemporaries(&argument, text);
    S3RE_CALL(callee::kStaticSetText, CStaticText_SetText)(&self->status_text, nullptr,
                                                           argument);
}

void Close(std::uintptr_t self) { reinterpret_cast<CLogonStatusDialog*>(self)->Close(poll::kCloseCommand); }

// --- the catch blocks ---

struct Caught {
    void* error = nullptr;  // the CLobbyClientError
    std::uint32_t code = 0;
};

std::uint32_t ErrorCode(void* error) {
    return CallThis(callee::kErrorCode, reinterpret_cast<std::uintptr_t>(error));
}

// catch (CLobbyClientError*). The error's code is read in the catch block
// (after the unwinding); for state 1 (`onlyLogonCodes`) codes other than
// 10, 6 and 7 are rethrown there (`throw;`): the filter saves the
// exception for that (msvc6::SaveForRethrow; b2-part4, the code was read
// and the rethrow decided in the filter before).
int CatchLobbyError(const EXCEPTION_POINTERS* info, Caught* caught, msvc6::SavedException* saved) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(info->ExceptionRecord, type_descriptor::kCLobbyClientErrorPointer,
                                                             kCLobbyClientErrorPointerName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    caught->error = match.object;
    if (saved != nullptr && !msvc6::SaveForRethrow(info, saved)) {
        return EXCEPTION_CONTINUE_SEARCH;  // never: a pointer is thrown
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

bool IsLogonCode(std::uint32_t code) {
    return code == poll::kErrorCode10 || code == poll::kErrorCode6 || code == poll::kErrorCode7;
}

// --- the states ---

// 0x43ae41..0x43af55: the log-on timed out.
void CheckTimeout(CLogonStatusDialog* self) {
    const std::int32_t state = static_cast<std::int32_t>(self->state);
    if (state != poll::kListingServers && state != poll::kConnecting && state != poll::kLoggingOn) {
        return;
    }
    const std::uint32_t elapsed = g_importTimeGetTime.get()() - self->state_time;
    if (elapsed <= S3RE_CALL(callee::kWaitTime, App_WaitTime)(poll::kWaitKind)) {
        return;
    }
    ShowMessage(self, poll::kTextTimeout, poll::kBoxOk);
    if (static_cast<std::int32_t>(self->state) == poll::kConnecting) {
        reinterpret_cast<lobby::LobbyClient*>(Client(self))->Logout();
    }
    Close(reinterpret_cast<std::uintptr_t>(self));
}

// 0x43b128..0x43b1bf: the download the lobby offered was accepted.
void AcceptDownload(CLogonStatusDialog* self, Locals* locals, std::uint32_t download) {
    const std::uintptr_t shared = static_cast<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(self->shared));
    for (const auto [offset, local] : {std::pair{poll::kSharedServers, &locals->servers},
                                       std::pair{poll::kSharedFiles, &locals->files}}) {
        const std::uintptr_t target = shared + offset;
        if (target != reinterpret_cast<std::uintptr_t>(local)) {
            CallThis(callee::kStringsResize, target, 0u);
            CallThis(callee::kStringsAssign, target, Address(local));
        }
    }
    const std::uintptr_t ids = shared + poll::kSharedIds;
    if (ids != reinterpret_cast<std::uintptr_t>(&locals->ids)) {
        reinterpret_cast<watcom::PtrVector*>(ids)->ResizeClampLength(0u);
        CallThis(callee::kIdsAssign, ids, Address(&locals->ids));
    }
    Field<std::uint32_t>(shared, poll::kSharedDownload) = download;
    reinterpret_cast<CLogonStatusDialog*>(reinterpret_cast<std::uintptr_t>(self))->RunDownloadDialog();
}

// 0x43af6c..0x43b1cd: the try block of state 1.
void LogOn(CLogonStatusDialog* self, Locals* locals) {
    std::uint32_t download = 0;  // uninitialized in the original (Login sets it)
    const std::uint32_t dword28 = g_config.get().Dword28();
    using LoginFn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, std::int32_t, std::uint32_t, std::uint32_t,
                                               VectorBase*, VectorBase*, VectorBase*, std::uint32_t*);
    const std::uint32_t ok = S3RE_CALL_AS(callee::kLogin, LobbyClient_CLobbyClient_GetPatchInfos, LoginFn)(
        Client(self), nullptr, g_versionNumber.get(), g_gfxGroupSet.get(), dword28, &locals->servers, &locals->files,
        &locals->ids, &download);
    if ((ok & 0xff) == 0) {
        return;
    }
    if (download == 0) {
        self->state = poll::kListingServers;
        SetStatusText(self, poll::kTextLoggedOn);
        return;
    }
    if (ShowMessage(self, poll::kTextDownload, poll::kBoxYesNo) == poll::kAnswerYes) {
        AcceptDownload(self, locals, download);
    } else {
        Close(reinterpret_cast<std::uintptr_t>(self));
    }
}

// 0x43b1d2..0x43b484: state 1's catch block.
void LogOnFailed(CLogonStatusDialog* self, const Caught& caught) {
    msvc6::DeleteCaughtException(caught.error);
    const std::uint32_t id = caught.code == poll::kErrorCode10  ? poll::kTextError10
                             : caught.code == poll::kErrorCode6 ? poll::kTextError6
                                                                : poll::kTextError7;
    ShowMessage(self, id, poll::kBoxOk);
    Close(reinterpret_cast<std::uintptr_t>(self));
}

void TryLogOn(CLogonStatusDialog* self, Locals* locals) {
    Caught caught;
    msvc6::SavedException saved;
    saved.saved = false;
    __try {
        LogOn(self, locals);
    } __except (CatchLobbyError(GetExceptionInformation(), &caught, &saved)) {
        caught.code = ErrorCode(caught.error);
        if (!IsLogonCode(caught.code)) {
            msvc6::Rethrow(&saved);  // the original's `throw;`
        }
        LogOnFailed(self, caught);
    }
}

// SetTexts(serial number, name, password); the serial string is destroyed
// when it throws (the original's unwind state 0x24).
void SetTextsWithSerial(CLogonStatusDialog* self, String* serial, const String* serialNumber) {
    bool done = false;
    __try {
        CallThis(callee::kSetTexts, Client(self), Address(serialNumber), static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) + poll::kName),
                 static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) + poll::kPassword));
        done = true;
    } __finally {
        if (!done) {
            msvc6::String_Destroy(serial, nullptr);
        }
    }
}

// 0x43b49c..0x43b5f2: the try block of state 2.
void ListServers(CLogonStatusDialog* self) {
    VectorBase names;
    VectorBase* result = S3RE_CALL(callee::kGetServerNames, LobbyClient_GetLobbyServerNames)(
        reinterpret_cast<void*>(Client(self)), nullptr, reinterpret_cast<watcom::VectorBase*>(&names),
        poll::kServerListWait);
    const std::uintptr_t servers = reinterpret_cast<std::uintptr_t>(self) + poll::kServers;
    if (servers != reinterpret_cast<std::uintptr_t>(result)) {
        CallThis(callee::kStringsResize, servers, 0u);
        CallThis(callee::kStringsAssign, servers, Address(result));
    }
    names.vtable = vtables::kWCSortedVectorBase_String;
    CallThis(callee::kBareStringsDestruct, reinterpret_cast<std::uintptr_t>(&names));
    if (Field<VectorBase>(reinterpret_cast<std::uintptr_t>(self), poll::kServers).length == 0) {
        return;
    }
    self->state = poll::kConnecting;
    String serial;
    const auto* serialNumber = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_config.get().SerialNumber(&serial)))));
    SetTextsWithSerial(self, &serial, serialNumber);
    msvc6::String_Erase(&serial, nullptr, 0, g_stringNpos.get());
    msvc6::String_Tidy(&serial, nullptr, 1);
    SetStatusText(self, poll::kTextServersListed);
}

void TryListServers(CLogonStatusDialog* self) {
    Caught caught;
    __try {
        ListServers(self);
    } __except (CatchLobbyError(GetExceptionInformation(), &caught, nullptr)) {
        // 0x43b600..0x43b6e8: only code 0x1e is handled (the others are
        // swallowed and not deleted).
        caught.code = ErrorCode(caught.error);
        if (caught.code == poll::kErrorCodeServerList) {
            msvc6::DeleteCaughtException(caught.error);
            ShowMessage(self, poll::kTextTimeout, poll::kBoxOk);
            Close(reinterpret_cast<std::uintptr_t>(self));
        }
    }
}

// 0x43b700..0x43be7d: state 3, connecting to the first server.
void Connect(CLogonStatusDialog* self) {
    auto* servers = &Field<VectorBase>(reinterpret_cast<std::uintptr_t>(self), poll::kServers);
    const std::uint32_t index = S3RE_CALL(callee::kIndexCheck, WCValOrderedVector_String_IndexCheck)(
        reinterpret_cast<watcom::VectorBase*>(servers), nullptr, 0);
    const std::uint32_t server = servers->data + index * poll::kServerSize;
    const std::uint8_t newPlayer = self->new_player;
    const std::uint32_t result = CallThis(callee::kConnect, Client(self), server, newPlayer,
                                          self->remember);
    std::uint32_t id = 0;
    switch (result) {
    case 0: {
        self->state = poll::kConnected;
        const std::uintptr_t vbptr = reinterpret_cast<std::uintptr_t>(self) + poll::kVbPtr;
        auto* element = reinterpret_cast<ui::CScreenElement*>(vbptr + Field<std::int32_t>(Field<std::uintptr_t>(vbptr, 0), 4));
        element->PostCommand(poll::kConnectedCommand, 0u);
        SetStatusText(self, poll::kTextConnected);
        return;
    }
    case 3:
        return;
    case 4:
    case 5:
        id = newPlayer != 0 ? poll::kTextRefusedNew : poll::kTextRefused;
        break;
    case 8:
        ShowMessage(self, poll::kTextResult8, poll::kBoxOk);
        CallThis(callee::kClearSerial, reinterpret_cast<std::uintptr_t>(self));
        Close(reinterpret_cast<std::uintptr_t>(self));
        return;
    case 7: id = poll::kTextResult7; break;
    case 9: id = poll::kTextResult9; break;
    case 10: id = poll::kTextResult10; break;
    case 11: id = poll::kTextResult11; break;
    case 12: id = poll::kTextResult12; break;
    default: {
        GameDebugLog(texts::kLogonResult, result);
        String message;
        message.FromChars(Text(reinterpret_cast<std::uintptr_t>(self), poll::kTextOtherResult), poll::kAllChars);
        ShowAndDestroy(self, &message, poll::kBoxOk);
        Close(reinterpret_cast<std::uintptr_t>(self));
        return;
    }
    }
    ShowMessage(self, id, poll::kBoxOk);
    Close(reinterpret_cast<std::uintptr_t>(self));
}

void PollStates(CLogonStatusDialog* self, Locals* locals) {
    CheckTimeout(self);
    if (static_cast<std::int32_t>(self->state) == poll::kLoggingOn) {
        TryLogOn(self, locals);
    }
    if (static_cast<std::int32_t>(self->state) == poll::kListingServers) {
        TryListServers(self);
    }
    if (static_cast<std::int32_t>(self->state) == poll::kConnecting) {
        Connect(self);
    }
}

// 0x43be82..0x43beb6 (and the unwinding): the locals destroyed.
std::uint32_t DestroyLocals(Locals* locals) {
    reinterpret_cast<framework::CLock*>(&locals->lock)->Unlock();
    CallThis(callee::kUIntVectorDestruct, reinterpret_cast<std::uintptr_t>(&locals->ids));
    CallThis(callee::kFilesDestruct, reinterpret_cast<std::uintptr_t>(&locals->files));
    return CallThis(callee::kServersDestruct, reinterpret_cast<std::uintptr_t>(&locals->servers));
}

}  // namespace

// Purpose: Advances the lobby log-on dialog: logs on (offering a download
// when the lobby has one), fetches the server list, connects to the first
// server, and shows a message and closes the dialog on errors or when it
// takes too long.
std::uint32_t __fastcall CLogonStatusDialog_OnPoll(CLogonStatusDialog* self, void*, std::uint32_t /*unused*/) {
    Locals locals;
    CallThis(callee::kStringVectorConstruct, reinterpret_cast<std::uintptr_t>(&locals.servers), poll::kVectorCapacity,
             poll::kVectorGrow);
    locals.servers.vtable = vtables::kWCValSortedVector_String;
    CallThis(callee::kStringVectorConstruct, reinterpret_cast<std::uintptr_t>(&locals.files), poll::kVectorCapacity,
             poll::kVectorGrow);
    locals.files.vtable = vtables::kWCValOrderedVector_String;
    CallThis(callee::kUIntVectorConstruct, reinterpret_cast<std::uintptr_t>(&locals.ids), poll::kVectorCapacity,
             poll::kVectorGrow);
    locals.ids.vtable = vtables::kUIntVector;
    const std::uint32_t section = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self->shared->GetLock()));
    CallThis(callee::kLockConstruct, reinterpret_cast<std::uintptr_t>(&locals.lock), section);
    bool done = false;
    std::uint32_t eax = 0;
    __try {
        PollStates(self, &locals);
        done = true;
        eax = DestroyLocals(&locals);
    } __finally {
        if (!done) {  // an exception leaves: the original's unwinding
            DestroyLocals(&locals);
        }
    }
    return eax;
}

using OnPollFn = std::uint32_t(__fastcall*)(CLogonStatusDialog* self, void* edx, std::uint32_t unused);

S3RE_HOOK(0x0043adb0, CLogonStatusDialog_OnPoll, decltype(&CLogonStatusDialog_OnPoll), Original_CLogonStatusDialog_OnPoll,
          CLogonStatusDialog_OnPoll);

#if S3RE_WITH_TESTS
// ---- tests: the scene kit (test/scene.h); every callee but the string
// members and the error's code getter is a logging stub.

namespace {

namespace scene = test::scene;
namespace ds = dialog_stubs;

constexpr std::size_t kThis = 0x400;     // the dialog
constexpr std::size_t kVbTable = 0x100;
constexpr std::size_t kSharedAt = 0x800;  // CMenuSharedData (0x2dc bytes)
constexpr std::size_t kErrorAt = 0x3c00;  // the thrown CLobbyClientError

enum StubId : std::uint32_t {
    kIdVector = 0x5200, kIdGetLock, kIdLock, kIdDestruct, kIdWait, kIdClock, kIdBox, kIdLogout, kIdClose, kIdDword28,
    kIdLogin, kIdResize, kIdAssign, kIdDownload, kIdNames, kIdBareDestruct, kIdSerial, kIdSetTexts, kIdIndex,
    kIdConnect, kIdPostCommand, kIdClearSerial
};

std::uint32_t NormP(const void* p) { return scene::Norm(scene::Address(p)); }
test::Rng& Rng() { return scene::Current().rng; }

// How the stubs behave in the current case.
struct PollCase {
    int throwAt = 0;            // the throwing call (Login, GetLobbyServerNames, SetTexts: 1..3), 0: none
    bool throwOther = false;    // a Win32::CHResult* instead of a CLobbyClientError*
    std::uint32_t errorCode = 0;
};
PollCase g_case;

void MaybeThrow(int call) {
    if (g_case.throwAt != call) {
        return;
    }
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    void* thrown = scene::ScenePtr(kErrorAt);
    scene::Put32(kErrorAt, scene::ThisVtableAddress());
    scene::Put32(kErrorAt + 0x18, g_case.errorCode);
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(
        &thrown, reinterpret_cast<const void*>(g_case.throwOther ? throw_info::kCHResultPointer
                                                                  : throw_info::kCLobbyClientErrorPointer));
}

std::uint32_t __fastcall VectorStub(void* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    scene::Log({kIdVector, NormP(self), capacity, grow});
    return scene::Address(self);
}
std::uint32_t __fastcall GetLockStub(void* self, void*) {
    scene::Log({kIdGetLock, NormP(self)});
    return Rng().Next32();
}
std::uint32_t __fastcall LockStub(void* self, void*, std::uint32_t section) {
    scene::Log({kIdLock, NormP(self), section});
    return scene::Address(self);
}
template <std::uint32_t kWhich>
std::uint32_t __fastcall DestructStub(void* self, void*) {
    // (The lock's dword is not set by the stubbed constructor.)
    scene::Log({kIdDestruct, kWhich, NormP(self), kWhich == 1 ? 0 : *static_cast<std::uint32_t*>(self)});
    return Rng().Next32();
}
std::uint32_t __fastcall WaitStub(std::uint32_t kind) {
    scene::Log({kIdWait, kind});
    return Rng().Below(3000);
}
std::uint32_t __stdcall FakeTimeGetTime() {
    scene::Log({kIdClock});
    return Rng().Next32() % 4000;
}
std::uint32_t __fastcall BoxStub(void* self, void*, const String* text, std::uint32_t kind) {
    scene::Log({kIdBox, NormP(self), NormP(text), kind});
    ds::LogString(text, false);
    return Rng().Chance(1, 2) ? poll::kAnswerYes : Rng().Below(4);
}
std::uint32_t __fastcall LogoutStub(void* self, void*) {
    scene::Log({kIdLogout, NormP(self)});
    return 0;
}
std::uint32_t __fastcall CloseStub(void* self, void*, std::uint32_t command) {
    scene::Log({kIdClose, NormP(self), command});
    return 0;
}
std::uint32_t __fastcall Dword28Stub(void* self, void*) {
    scene::Log({kIdDword28, NormP(self)});
    return Rng().Next32();
}
std::uint32_t __fastcall LoginStub(void* self, void*, std::uint32_t version, std::uint32_t groupSet,
                                   std::uint32_t dword28, VectorBase* servers, VectorBase* files, VectorBase* ids,
                                   std::uint32_t* download) {
    scene::Log({kIdLogin, NormP(self), version, groupSet, dword28, NormP(servers), servers->vtable, NormP(files),
                files->vtable, NormP(ids), ids->vtable, NormP(download)});
    MaybeThrow(1);
    *download = Rng().Chance(1, 2) ? 0 : Rng().Next32();
    return Rng().Chance(1, 5) ? Rng().Next32() & 0xffffff00u : Rng().Next32() | 1;
}
std::uint32_t __fastcall ResizeStub(void* self, void*, std::uint32_t n) {
    scene::Log({kIdResize, NormP(self), n});
    return Rng().Next32();
}
std::uint32_t __fastcall AssignStub(void* self, void*, const void* from) {
    scene::Log({kIdAssign, NormP(self), NormP(from)});
    return scene::Address(self);
}
std::uint32_t __fastcall DownloadStub(void* self, void*) {
    scene::Log({kIdDownload, NormP(self)});
    return 0;
}
std::uint32_t __fastcall NamesStub(void* self, void*, VectorBase* result, std::uint32_t wait) {
    scene::Log({kIdNames, NormP(self), NormP(result), wait});
    MaybeThrow(2);
    // The result, or (as a test of the self-assignment check) the dialog's own list.
    return Rng().Chance(1, 8) ? scene::SceneAt(kThis + poll::kServers) : scene::Address(result);
}
std::uint32_t __fastcall BareDestructStub(void* self, void*) {
    scene::Log({kIdBareDestruct, NormP(self), *static_cast<std::uint32_t*>(self)});
    return 0;
}
// As the real one: the string constructed in `out` (on the scene heap).
std::uint32_t __fastcall SerialStub(void* self, void*, String* out) {
    scene::Log({kIdSerial, NormP(self), NormP(out)});
    out->allocator = static_cast<std::uint8_t>(Rng().Next32());
    msvc6::detail::Clear(out);
    if (Rng().Chance(3, 4)) {
        static const char kSerial[] = "0123456789abcdef";
        msvc6::String_AssignChars(out, nullptr, kSerial, 1 + Rng().Below(15));
    }
    return scene::Address(out);
}
std::uint32_t __fastcall SetTextsStub(void* self, void*, const String* a, const String* b, const String* c) {
    scene::Log({kIdSetTexts, NormP(self), NormP(b), NormP(c)});
    ds::LogString(a);
    MaybeThrow(3);
    return 0;
}
std::uint32_t __fastcall IndexStub(void* self, void*, std::int32_t index) {
    scene::Log({kIdIndex, NormP(self), static_cast<std::uint32_t>(index)});
    return Rng().Below(4);
}
std::uint32_t __fastcall ConnectStub(void* self, void*, std::uint32_t server, std::uint32_t newPlayer,
                                     std::uint32_t remember) {
    scene::Log({kIdConnect, NormP(self), scene::Norm(server), newPlayer & 0xff, remember & 0xff});
    static constexpr std::uint32_t kResults[] = {0, 3, 4, 5, 7, 8, 9, 10, 11, 12, 1, 2, 6, 13, 0x1234};
    return kResults[Rng().Below(15)];
}
std::uint32_t __fastcall PostCommandStub(void* self, void*, std::uint32_t a, std::uint32_t b) {
    scene::Log({kIdPostCommand, NormP(self), a, b});
    return 0;
}
std::uint32_t __fastcall ClearSerialStub(void* self, void*) {
    scene::Log({kIdClearSerial, NormP(self)});
    return 0;
}

void PollCompare(test::Context& ctx, OnPollFn ours, int cases) {
    test::ScopedJump j1(callee::kStringVectorConstruct, reinterpret_cast<const void*>(&VectorStub));
    test::ScopedJump j2(callee::kUIntVectorConstruct, reinterpret_cast<const void*>(&VectorStub));
    test::ScopedJump j3(callee::kGetLock, reinterpret_cast<const void*>(&GetLockStub));
    test::ScopedJump j4(callee::kLockConstruct, reinterpret_cast<const void*>(&LockStub));
    test::ScopedJump j5(callee::kLockDestruct, reinterpret_cast<const void*>(&DestructStub<1>));
    test::ScopedJump j6(callee::kUIntVectorDestruct, reinterpret_cast<const void*>(&DestructStub<2>));
    test::ScopedJump j7(callee::kFilesDestruct, reinterpret_cast<const void*>(&DestructStub<3>));
    test::ScopedJump j8(callee::kServersDestruct, reinterpret_cast<const void*>(&DestructStub<4>));
    test::ScopedJump j9(callee::kWaitTime, reinterpret_cast<const void*>(&WaitStub));
    test::ScopedJump j10(callee::kTextAddress, reinterpret_cast<const void*>(&ds::TextAddressStub));
    test::ScopedJump j11(callee::kShowMessageBox, reinterpret_cast<const void*>(&BoxStub));
    test::ScopedJump j12(callee::kLogout, reinterpret_cast<const void*>(&LogoutStub));
    test::ScopedJump j13(callee::kClose, reinterpret_cast<const void*>(&CloseStub));
    test::ScopedJump j14(callee::kDword28, reinterpret_cast<const void*>(&Dword28Stub));
    test::ScopedJump j15(callee::kLogin, reinterpret_cast<const void*>(&LoginStub));
    test::ScopedJump j16(callee::kStaticSetText, reinterpret_cast<const void*>(&ds::StaticSetTextStub));
    test::ScopedJump j17(callee::kStringsResize, reinterpret_cast<const void*>(&ResizeStub));
    test::ScopedJump j18(callee::kStringsAssign, reinterpret_cast<const void*>(&AssignStub));
    test::ScopedJump j19(callee::kIdsResize, reinterpret_cast<const void*>(&ResizeStub));
    test::ScopedJump j20(callee::kIdsAssign, reinterpret_cast<const void*>(&AssignStub));
    test::ScopedJump j21(callee::kRunDownloadDialog, reinterpret_cast<const void*>(&DownloadStub));
    test::ScopedJump j22(callee::kGetServerNames, reinterpret_cast<const void*>(&NamesStub));
    test::ScopedJump j23(callee::kBareStringsDestruct, reinterpret_cast<const void*>(&BareDestructStub));
    test::ScopedJump j24(callee::kSerialNumber, reinterpret_cast<const void*>(&SerialStub));
    test::ScopedJump j25(callee::kSetTexts, reinterpret_cast<const void*>(&SetTextsStub));
    test::ScopedJump j26(callee::kIndexCheck, reinterpret_cast<const void*>(&IndexStub));
    test::ScopedJump j27(callee::kConnect, reinterpret_cast<const void*>(&ConnectStub));
    test::ScopedJump j28(callee::kPostCommand, reinterpret_cast<const void*>(&PostCommandStub));
    test::ScopedJump j29(callee::kClearSerial, reinterpret_cast<const void*>(&ClearSerialStub));
    const std::uint32_t fake = Address(reinterpret_cast<const void*>(&FakeTimeGetTime));
    test::PatchBytes(g_importTimeGetTime.address(), &fake, 4);
    ds::g_staticTextAllocatorKnown = false;
    scene::ThisSlot(0, 1);  // the caught error's deleting destructor
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + poll::kVbPtr, scene::SceneAt(kVbTable));
        scene::Put32(kVbTable + 4, 0x200 + 4 * fill.Below(16));
        scene::Put32(kThis + poll::kShared, scene::SceneAt(kSharedAt));
        static constexpr std::int32_t kStates[] = {1, 1, 1, 2, 2, 2, 3, 3, 3, 0, 4, -1};
        scene::Put32(kThis + poll::kState, static_cast<std::uint32_t>(kStates[fill.Below(12)]));
        scene::Put32(kThis + poll::kStartTime, fill.Below(2000));
        scene::Put32(kThis + poll::kServers + 0x14, fill.Chance(1, 3) ? 0 : 1 + fill.Below(5));  // its length
        s[kThis + poll::kNewPlayer] = static_cast<std::uint8_t>(fill.Chance(1, 2) ? 0 : fill.Next32());
        scene::PutText(fill, ds::kTextAt);
        std::memcpy(initial, s, sizeof(initial));
        g_case.throwAt = fill.Chance(1, 3) ? 1 + static_cast<int>(fill.Below(3)) : 0;
        g_case.throwOther = fill.Chance(1, 6);
        static constexpr std::uint32_t kCodes[] = {10, 6, 7, 0x1e, 0, 5, 8, 0x1f};
        g_case.errorCode = kCodes[fill.Below(8)];
        const std::uint32_t unused = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        auto run = [&](OnPollFn fn) {
            return scene::Run(initial, options, [&] { return fn(reinterpret_cast<CLogonStatusDialog*>(scene::SceneAt(kThis)), nullptr, unused); });
        };
        const scene::Result a = run(Original_CLogonStatusDialog_OnPoll);
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CLogonStatusDialog_OnPoll", i)) {
            break;
        }
    }
    ds::g_staticTextAllocatorKnown = true;
    test::UnpatchBytes(g_importTimeGetTime.address());
}

// Wrong: a swallowed server-list error is deleted too.
std::uint32_t __fastcall WrongOnPoll(CLogonStatusDialog* self, void* edx, std::uint32_t unused) {
    if (g_case.throwAt == 2 && !g_case.throwOther && g_case.errorCode != poll::kErrorCodeServerList &&
        Field<std::int32_t>(reinterpret_cast<std::uintptr_t>(self), poll::kState) == poll::kListingServers) {
        g_case.errorCode = poll::kErrorCodeServerList;
    }
    return CLogonStatusDialog_OnPoll(self, edx, unused);
}

}  // namespace

S3RE_TEST(LobbyLogonStatusPoll_MatchOriginal) {
    PollCompare(ctx, &CLogonStatusDialog_OnPoll, 3000);
}

S3RE_TEST(LobbyLogonStatusPoll_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    PollCompare(probe, &WrongOnPoll, 600);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
