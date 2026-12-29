// CLobbyDialog::ShowServerInfo (0x00448d20, Dirk\LobbyDialogs.cpp;
// r20-part2; was Lobby_sub_448d20). thiscall with 0x58 bytes of arguments,
// two of them objects passed by value (the callee destroys them), ret 0x58.
// Called once, from the lobby dialog's update (0x4470c7), with the server
// info the lobby manager collected. EAX is what the final ~string left
// (not used).
//   arguments: received (byte), showMotd (byte), const string* title,
//   WCValOrderedVector<string> lines (by value), int stats[6], and the
//   banner's CImageDescription {id, second, string name} (by value);
//   the six numbers of the list view (+0x9d0) cells (line, column) (2,2)
//   (4,2) (5,2) (2,1) (4,1) (5,1): sprintf "%i" of stats[k], or "-" (one sprintf for
//   all six) when stats[0] is 0 (SetCellText 0x4245c0; each text built inline from the char buffer,
//   destroyed by erase + _Tidy(true));
//   the text view (+0x578):
//   - !received: Clear 0x420730, AppendLine("Loading message...", 1);
//   - received && showMotd: Clear; when *title == "" (0x444710) and no
//     lines: lines.insertAt(0, "No message of the day present"), else
//     lines.insertAt(0, *title) and insertAt(1, ""); every line appended
//     (AppendLine(lines[IndexCheck(i)], 1)); ScrollTo(0) 0x420d60;
//   - a banner (id != 0) that differs from the shown one (+0x5e54;
//     CImageDescription::operator== 0x5ebfd0): DebugLog "LOBBY: Banner %i
//     %i %s <-> %i %i %s"; unless a download runs (+0x5e6c): a new
//     CFTPThread (0xd8 bytes, 0x464df0 (&banner.name, 0, 1, 1); null:
//     Win32::ThrowOutOfMemory "lpFtpThread", line 2139) stored in +0x5e6c
//     and started (Win32::CMessagedThread::Start 0x60f390 with g_app's
//     virtual base, or null), the banner kept (+0x5e54 = banner, 0x4499e0);
//   the by-value lines (0x409d50) and banner name (0x401b60) destroyed.
// Known differences (uninitialized stack data): the strings' allocator
// bytes (ours 0). Not mirrored: the unwinding (funcinfo of 0x636894).

#include "game/ui/controls_layout.h"
#include "game/framework/app_thread.h"
#include "game/call.h"
#include "game/net/ftp_thread_layout.h"
#include "msvc6/string.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/lobby_server_info.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"

#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <utility>
#include <cstring>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// debug_log.cpp
void __cdecl Hooked_DebugLog(const char*, ...);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
lobby::ImageDescription* __fastcall AssignTwoDwordsAndString_4499e0(lobby::ImageDescription* self, void* edx, lobby::ImageDescription* x);  // framework/string_members.cpp
// framework/win32_thread_members.cpp
std::uint32_t __fastcall Win32_CMessagedThread_Start(s3re::game::framework::CMessagedThread* self, void* edx, void* parent);
std::uint32_t __fastcall Lobby_CImageDescription_Equal(const lobby::ImageDescription* self, void*, const lobby::ImageDescription* other);  // net/lobby_socket_address.cpp
// ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(watcom::VectorBase* self, void*, std::int32_t index);
}  // namespace s3re::game

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVector_InsertAt(PtrVector* self, void*, std::int32_t index, const msvc6::String* value);
std::uint32_t __fastcall StringVectorDestructor_409d50(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_format.cpp
std::int32_t __cdecl Crt_sprintf(char* buffer, const char* format, ...);
// msvc6/crt_heap.cpp
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/string_search.cpp
std::uint8_t __fastcall String_EqualsText(const String* self, const char* text);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace si {
constexpr std::uint32_t kThreadBytes = sizeof(menus::CFTPThread);  // 0xd8
constexpr std::int32_t kOutOfMemoryLine = 2139;
constexpr std::uint32_t kSprintf = 0x0061f27e;
constexpr std::uint32_t kEqualsText = 0x00444710;  // fastcall (string*, const char*)
S3RE_CODE_CONSTANT std::uintptr_t kInsertAt = S3RE_CODE(0x004148a0, StringVector_InsertAt);    // WCValOrderedVector<string>::insertAt
S3RE_CODE_CONSTANT std::uintptr_t kIndexCheck = S3RE_CODE(0x00428c80, WCValOrderedVector_String_IndexCheck);
S3RE_CODE_CONSTANT std::uintptr_t kVectorDestroy = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);
S3RE_CODE_CONSTANT std::uintptr_t kImageEquals = S3RE_CODE(0x005ebfd0, Lobby_CImageDescription_Equal);
constexpr std::uint32_t kDebugLog = 0x00428720;
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
S3RE_CODE_CONSTANT std::uintptr_t kFtpThread = S3RE_CODE(0x00464df0, CFTPThread_ConstructFile);  // CFTPThread::CFTPThread
constexpr std::uint32_t kThrowOutOfMemory = 0x00610960;
S3RE_CODE_CONSTANT std::uintptr_t kStartThread = S3RE_CODE(0x0060f390, Win32_CMessagedThread_Start);  // Win32::CMessagedThread::Start
S3RE_CODE_CONSTANT std::uintptr_t kAssignBanner = S3RE_CODE(0x004499e0, AssignTwoDwordsAndString_4499e0);
struct Cell {  // SetCellText(line, column, text)
    Dword line;
    Dword column;
};
constexpr Cell kCells[6] = {{2, 2}, {4, 2}, {5, 2}, {2, 1}, {4, 1}, {5, 1}};
}  // namespace si

void SetCells(CLobbyDialog* self, const ServerInfoArgs& a) {
    const bool known = a.stats[0] != 0;
    char buffer[256];
    if (!known) {
        S3RE_CALL(si::kSprintf, msvc6::Crt_sprintf)(buffer,
                                                                  texts::kDash.c_str());  // once, for every cell
    }
    for (int k = 0; k < 6; ++k) {
        if (known) {
            S3RE_CALL(si::kSprintf, msvc6::Crt_sprintf)(buffer, texts::kIntFormat.c_str(), a.stats[k]);
        }
        // The first four numbers start with _Tidy(false), the rest (and
        // every "-") with string(allocator).
        String text;
        BuildText(&text, buffer, known && k < 4 ? EmptyStart::kTidy : EmptyStart::kDefault, TextTemp::kConstruct);
        self->server_list.SetCellText(si::kCells[k].line, si::kCells[k].column, &text);
        EraseAndTidy(&text);
    }
}

void InsertLine(watcom::VectorBase* lines, std::uint32_t index, const String* line) {
    S3RE_CALL(si::kInsertAt, watcom::StringVector_InsertAt)(lines, nullptr,
                                                              static_cast<std::int32_t>(index), line);
}

void ShowMessageOfTheDay(CLobbyDialog* self, ServerInfoArgs& a) {
    watcom::VectorBase& lines = a.lines;
    self->message_view.Clear();
    const bool emptyTitle =
        (S3RE_CALL(si::kEqualsText, msvc6::String_EqualsText)(a.title, texts::kEmpty.c_str()) & 0xff) != 0;
    if (emptyTitle && lines.length == 0) {
        String none;
        none.FromChars(texts::kNoMessageOfTheDay.c_str(), kAllChars);
        InsertLine(&lines, 0, &none);
        Destroy(&none);
    } else {
        InsertLine(&lines, 0, a.title);
        String gap;
        FromEmptyText(&gap);
        InsertLine(&lines, 1, &gap);
        Destroy(&gap);
    }
    for (std::int32_t i = 0; static_cast<Dword>(i) < lines.length; ++i) {
        const Dword index = S3RE_CALL(si::kIndexCheck, WCValOrderedVector_String_IndexCheck)(&lines, nullptr, i);
        self->message_view.AppendLine(static_cast<const String*>(lines.data) + index, 1);
    }
    self->message_view.ScrollTo(0);
}

const char* TextOrEmpty(const char* text) { return text != nullptr ? text : g_stringNullBuffer.get(); }

void StartBannerDownload(CLobbyDialog* self, ServerInfoArgs& a) {
    game::lobby::ImageDescription& shown = self->banner_image;
    S3RE_CALL(si::kDebugLog, Hooked_DebugLog)(texts::kLobbyBannerLog.c_str(), a.banner.id, a.banner.second, TextOrEmpty(a.banner.name.ptr), shown.id, shown.second, TextOrEmpty(shown.name.ptr));
    if (self->download != nullptr) {
        return;
    }
    void* memory = S3RE_CALL(si::kOperatorNew, msvc6::Crt_OperatorNew)(si::kThreadBytes);
    self->download = memory != nullptr
                         ? static_cast<menus::CFTPThread*>(memory)->ConstructFile(&a.banner.name, 0, 1, 1)
                         : nullptr;
    if (self->download == nullptr) {
        S3RE_CALL(si::kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
            texts::kLpFtpThread.c_str(), texts::kLobbyDialogsFile.c_str(), si::kOutOfMemoryLine);
    }
    self->download->Start(framework::AppThread());
    S3RE_CALL(si::kAssignBanner, AssignTwoDwordsAndString_4499e0)(&shown, nullptr, &a.banner);
}

}  // namespace

using ShowServerInfoFn = decltype(&CLobbyDialog_ShowServerInfo);

S3RE_HOOK(0x00448d20, CLobbyDialog_ShowServerInfo, ShowServerInfoFn, Original_CLobbyDialog_ShowServerInfo,
          CLobbyDialog_ShowServerInfo);

// Purpose: Shows what the lobby server sent about itself: its six numbers
// (probably players and games), the message of the day, and starts the
// download of a new banner picture.
std::uint32_t __fastcall CLobbyDialog_ShowServerInfo(CLobbyDialog* self, void*, ServerInfoArgs args) {
    SetCells(self, args);
    if ((args.received & 0xff) == 0) {
        self->message_view.Clear();
        String loading;
        BuildText(&loading, texts::kLoadingMessage.c_str(), EmptyStart::kDefault, TextTemp::kConstruct);
        self->message_view.AppendLine(&loading, 1);
        Destroy(&loading);
    } else if ((args.showMotd & 0xff) != 0) {
        ShowMessageOfTheDay(self, args);
    }
    if (args.banner.id != 0 &&
        (S3RE_CALL(si::kImageEquals, Lobby_CImageDescription_Equal)(&args.banner, nullptr, &self->banner_image) &
         0xff) == 0) {
        StartBannerDownload(self, args);
    }
    S3RE_CALL(si::kVectorDestroy, watcom::StringVectorDestructor_409d50)(&args.lines, nullptr);
    Destroy(&args.banner.name);
    return 0;
}

}  // namespace s3re::game::ui
