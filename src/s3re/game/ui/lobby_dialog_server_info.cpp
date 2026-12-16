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
#include "msvc6/string.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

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
void* __fastcall AssignTwoDwordsAndString_4499e0(void* self, void* edx, const void* x);  // framework/string_members.cpp
// framework/win32_thread_members.cpp
std::uint32_t __fastcall Win32_CMessagedThread_Start(void* self, void* edx, void* parent);
// net/ftp_thread_construct.cpp
std::uint32_t __fastcall CFTPThread_ConstructFile(std::uint32_t self, void* edx, const msvc6::String* url,
                                                  std::uint32_t value, std::uint32_t owner, std::uint32_t mostDerived);
std::uint32_t __fastcall Lobby_CImageDescription_Equal(const void* self, void*, const void* other);  // net/lobby_socket_address.cpp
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
void __cdecl Crt_sprintf();
// msvc6/crt_heap.cpp
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/string_search.cpp
std::uint32_t __fastcall String_EqualsText(const String* self, const char* text);
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace si {
constexpr std::uint32_t kThreadBytes = 0xd8;
constexpr std::int32_t kOutOfMemoryLine = 2139;
constexpr std::uint32_t kSprintf = 0x0061f27e;
constexpr std::uint32_t kEqualsText = 0x00444710;  // fastcall (string*, const char*)
S3RE_CODE_CONSTANT std::uint32_t kInsertAt = S3RE_CODE(0x004148a0, StringVector_InsertAt);    // WCValOrderedVector<string>::insertAt
S3RE_CODE_CONSTANT std::uint32_t kIndexCheck = S3RE_CODE(0x00428c80, WCValOrderedVector_String_IndexCheck);
S3RE_CODE_CONSTANT std::uint32_t kVectorDestroy = S3RE_CODE(0x00409d50, StringVectorDestructor_409d50);
S3RE_CODE_CONSTANT std::uint32_t kImageEquals = S3RE_CODE(0x005ebfd0, Lobby_CImageDescription_Equal);
constexpr std::uint32_t kDebugLog = 0x00428720;
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
S3RE_CODE_CONSTANT std::uint32_t kFtpThread = S3RE_CODE(0x00464df0, CFTPThread_ConstructFile);  // CFTPThread::CFTPThread
constexpr std::uint32_t kThrowOutOfMemory = 0x00610960;
S3RE_CODE_CONSTANT std::uint32_t kStartThread = S3RE_CODE(0x0060f390, Win32_CMessagedThread_Start);  // Win32::CMessagedThread::Start
S3RE_CODE_CONSTANT std::uint32_t kAssignBanner = S3RE_CODE(0x004499e0, AssignTwoDwordsAndString_4499e0);
struct Cell {  // SetCellText(line, column, text)
    Dword line;
    Dword column;
};
constexpr Cell kCells[6] = {{2, 2}, {4, 2}, {5, 2}, {2, 1}, {4, 1}, {5, 1}};
}  // namespace si

#pragma pack(push, 1)
struct ServerInfoArgs {
    Dword received;  // a bool (low byte)
    Dword showMotd;  // a bool (low byte)
    const String* title;
    watcom::VectorBase lines;  // WCValOrderedVector<string>
    std::int32_t stats[6];
    game::lobby::ImageDescription banner;
};
#pragma pack(pop)
static_assert(sizeof(ServerInfoArgs) == 0x58);
static_assert(offsetof(ServerInfoArgs, banner) == 0x34 + 0xc);

void SetCells(CLobbyDialog* self, const ServerInfoArgs& a) {
    using SprintfFn = int(__cdecl*)(char*, const char*, ...);
    const bool known = a.stats[0] != 0;
    char buffer[256];
    if (!known) {
        S3RE_CALL_AS(si::kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer,
                                                                  texts::kDash.c_str());  // once, for every cell
    }
    for (int k = 0; k < 6; ++k) {
        if (known) {
            S3RE_CALL_AS(si::kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, texts::kIntFormat.c_str(), a.stats[k]);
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
    S3RE_CALL(si::kInsertAt, watcom::StringVector_InsertAt)(reinterpret_cast<watcom::PtrVector*>(lines), nullptr,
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
        self->message_view.AppendLine(reinterpret_cast<const String*>(static_cast<std::uintptr_t>(lines.data)) + index,
                                      1);
    }
    self->message_view.ScrollTo(0);
}

const char* TextOrEmpty(const char* text) { return text != nullptr ? text : reinterpret_cast<const char*>(g_stringNullBuffer.get()); }

void StartBannerDownload(CLobbyDialog* self, ServerInfoArgs& a) {
    game::lobby::ImageDescription& shown = self->banner_image;
    using LogFn = void(__cdecl*)(const char*, ...);
    S3RE_CALL_AS(si::kDebugLog, Hooked_DebugLog, LogFn)(
        texts::kLobbyBannerLog.c_str(), a.banner.id, a.banner.second, TextOrEmpty(a.banner.name.ptr),
        shown.id, shown.second, TextOrEmpty(shown.name.ptr));
    if (self->download != nullptr) {
        return;
    }
    void* memory = S3RE_CALL(si::kOperatorNew, msvc6::Crt_OperatorNew)(si::kThreadBytes);
    const Dword thread =
        memory != nullptr ? S3RE_CALL(si::kFtpThread, CFTPThread_ConstructFile)(
                                static_cast<std::uint32_t>(Addr(memory)), nullptr, &a.banner.name, 0, 1, 1) : 0;
    self->download = reinterpret_cast<menus::CFTPThread*>(static_cast<std::uintptr_t>(thread));
    if (thread == 0) {
        S3RE_CALL(si::kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
            texts::kLpFtpThread.c_str(), texts::kLobbyDialogsFile.c_str(), si::kOutOfMemoryLine);
    }
    S3RE_CALL(si::kStartThread, Win32_CMessagedThread_Start)(self->download, nullptr, framework::AppThread());
    S3RE_CALL(si::kAssignBanner, AssignTwoDwordsAndString_4499e0)(&shown, nullptr, &a.banner);
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_ShowServerInfo(CLobbyDialog* self, void* edx, ServerInfoArgs args);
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in a separate buffer (the shown banner
// id 0..2, second 0..1, name null; the download 0 or set). The arguments
// built in the scene: the title and banner name real strings (0..3
// characters), the lines a fake vector (data: 0..3 real strings plus room
// for the two inserted ones). Faked: sprintf (logged, then vsprintf); SetCellText,
// Clear, AppendLine, ScrollTo (texts by contents), insertAt (by contents;
// count + 1), IndexCheck (the index), the vector's destructor, DebugLog
// (its arguments), CFTPThread (the name by contents), Start. Compared:
// scene, heap, calls.
// ---------------------------------------------------------------------------

namespace {

namespace si {
constexpr std::uint32_t kBanner = 0x5e54;   // CImageDescription {id, second, string name}
constexpr std::uint32_t kBannerName = 0x5e5c;
constexpr std::uint32_t kDownload = 0x5e6c;  // CFTPThread* (the banner download)
S3RE_CODE_CONSTANT std::uint32_t kSetCellText = S3RE_CODE(0x004245c0, CListView_SetCellText);
S3RE_CODE_CONSTANT std::uint32_t kClear = S3RE_CODE(0x00420730, CTextView_Clear);
S3RE_CODE_CONSTANT std::uint32_t kAppendLine = S3RE_CODE(0x00420a40, CTextView_AppendLine);
S3RE_CODE_CONSTANT std::uint32_t kScrollTo = S3RE_CODE(0x00420d60, CTextView_ScrollTo);
}  // namespace si

constexpr std::uint32_t kVectorCount = 0x14;  // the length of a WCValOrderedVector

namespace scene = test::scene;

constexpr std::size_t kDialogBytes = 0x5e80;

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];

Dword Rel(std::uintptr_t p) { return static_cast<Dword>(p - Addr(g_dialog)); }

void LogText(Dword address) {
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(address));
    scene::Log({s->len, s->ptr == nullptr ? 0u : 1u});
    for (Dword i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
}
void LogChars(const char* text) {
    for (; *text != 0; ++text) {
        scene::Log({static_cast<std::uint8_t>(*text)});
    }
    scene::Log({0xabcdu});
}

int __cdecl FakeSprintf(char* buffer, const char* format, ...) {
    scene::Log({0x61f27eu, static_cast<Dword>(Addr(format))});
    va_list list;
    va_start(list, format);
    const int n = std::vsprintf(buffer, format, list);
    va_end(list);
    return n;
}
Dword __fastcall FakeSetCell(std::uintptr_t self, void*, Dword line, Dword column, Dword text) {
    scene::Log({0x4245c0u, Rel(self), line, column});
    LogText(text);
    return 0;
}
Dword __fastcall FakeClear(std::uintptr_t self, void*) {
    scene::Log({0x420730u, Rel(self)});
    return 0;
}
Dword __fastcall FakeAppend(std::uintptr_t self, void*, Dword text, Dword scroll) {
    scene::Log({0x420a40u, Rel(self), scroll});
    LogText(text);
    return 0;
}
Dword __fastcall FakeScroll(std::uintptr_t self, void*, Dword line) {
    scene::Log({0x420d60u, Rel(self), line});
    return 0;
}
Dword __fastcall FakeInsertAt(std::uintptr_t self, void*, Dword index, Dword text) {
    scene::Log({0x4148a0u, index});
    LogText(text);
    Field<Dword>(self, kVectorCount) += 1;
    return 1;
}
Dword __fastcall FakeIndexCheck(std::uintptr_t, void*, Dword index) {
    scene::Log({0x428c80u, index});
    return index;
}
Dword __fastcall FakeVectorDestroy(std::uintptr_t, void*) {
    scene::Log({0x409d50u});
    return 0;
}
void __cdecl FakeDebugLog(const char* format, Dword a, Dword b, const char* c, Dword d, Dword e, const char* f) {
    scene::Log({0x428720u, static_cast<Dword>(Addr(format)), a, b, d, e});
    LogChars(c);
    LogChars(f);
}
Dword __fastcall FakeFtpThread(std::uintptr_t self, void*, Dword name, Dword x, Dword y, Dword z) {
    scene::Log({0x464df0u, scene::Norm(static_cast<Dword>(self)), x, y, z});
    LogText(name);
    return scene::Current().rng.Chance(1, 8) ? 0 : static_cast<Dword>(self);
}
Dword __fastcall FakeStart(std::uintptr_t self, void*, Dword app) {
    scene::Log({0x60f390u, scene::Norm(static_cast<Dword>(self)), app});
    return 0;
}
Dword __fastcall FakeOutOfMemory(const char* text, const char*, std::int32_t line) {
    scene::Log({0x610960u, static_cast<Dword>(Addr(text)), static_cast<Dword>(line)});
    return 0;
}

int Compare(test::Context& ctx, ShowServerInfoFn ours, int cases) {
    test::ScopedJump j1(si::kSetCellText, reinterpret_cast<const void*>(&FakeSetCell));
    test::ScopedJump j2(si::kClear, reinterpret_cast<const void*>(&FakeClear));
    test::ScopedJump j3(si::kAppendLine, reinterpret_cast<const void*>(&FakeAppend));
    test::ScopedJump j4(si::kScrollTo, reinterpret_cast<const void*>(&FakeScroll));
    test::ScopedJump j5(si::kInsertAt, reinterpret_cast<const void*>(&FakeInsertAt));
    test::ScopedJump j6(si::kIndexCheck, reinterpret_cast<const void*>(&FakeIndexCheck));
    test::ScopedJump j7(si::kVectorDestroy, reinterpret_cast<const void*>(&FakeVectorDestroy));
    test::ScopedJump j8(si::kDebugLog, reinterpret_cast<const void*>(&FakeDebugLog));
    test::ScopedJump j9(si::kFtpThread, reinterpret_cast<const void*>(&FakeFtpThread));
    test::ScopedJump j10(si::kStartThread, reinterpret_cast<const void*>(&FakeStart));
    test::ScopedJump j12(si::kSprintf, reinterpret_cast<const void*>(&FakeSprintf));
    test::ScopedJump j11(si::kThrowOutOfMemory, reinterpret_cast<const void*>(&FakeOutOfMemory));
    static std::uint8_t initial[scene::kSceneBytes];
    static const char kChars[] = "abc";
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const auto put = [](std::size_t offset, Dword value) { std::memcpy(g_dialogInitial + offset, &value, 4); };
        put(si::kBanner, fill.Below(3));
        put(si::kBanner + 4, fill.Below(2));
        put(si::kBannerName + 4, 0);
        put(si::kBannerName + 8, 0);
        put(si::kBannerName + 12, 0);
        put(si::kDownload, fill.Chance(1, 3) ? 0x5000 : 0);
        ServerInfoArgs pattern{};
        fill.Fill(reinterpret_cast<std::uint8_t*>(&pattern), sizeof(pattern));
        pattern.received = fill.Chance(1, 4) ? 0x100 : 1 + fill.Below(255);
        pattern.showMotd = fill.Chance(1, 4) ? 0x200 : 1;
        for (int k = 0; k < 6; ++k) {
            pattern.stats[k] = static_cast<std::int32_t>(fill.Below(5)) - 1;
        }
        if (fill.Chance(1, 2)) {
            pattern.stats[0] = 0;
        }
        pattern.banner.id = fill.Chance(1, 4) ? 0 : fill.Below(3);
        pattern.banner.second = fill.Below(2);
        const Dword titleLength = fill.Below(3);
        const Dword nameLength = fill.Below(4);
        const Dword lineCount = fill.Chance(1, 3) ? 0 : fill.Below(4);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto run = [&](ShowServerInfoFn f) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            return scene::Run(initial, options, [&] {
                ServerInfoArgs args = pattern;
                String title;
                msvc6::String_FromChars(&title, nullptr, kChars, titleLength);
                args.title = &title;
                msvc6::String_FromChars(&args.banner.name, nullptr, kChars, nameLength);
                String lines[5];
                for (Dword k = 0; k < 5; ++k) {
                    msvc6::String_FromChars(&lines[k], nullptr, kChars + (k % 3), 1);
                }
                args.lines.data = Addr(lines);
                args.lines.length = lineCount;
                f(reinterpret_cast<CLobbyDialog*>(Addr(g_dialog)), nullptr, args);
                for (String& line : lines) {
                    msvc6::String_Tidy(&line, nullptr, 1);
                }
                msvc6::String_Tidy(&title, nullptr, 1);
                return 0u;
            });
        };
        static std::uint8_t dialogAfter[kDialogBytes];
        const scene::Result a = run(Original_CLobbyDialog_ShowServerInfo);
        std::memcpy(dialogAfter, g_dialog, sizeof(dialogAfter));
        const scene::Result b = run(ours);
        if (!scene::Same(ctx, a, b, 0, "ShowServerInfo", i)) {
            ++failures;
        } else if (std::memcmp(dialogAfter, g_dialog, sizeof(dialogAfter)) != 0) {
            ctx.Fail(__FILE__, __LINE__, "ShowServerInfo case %d: the dialog differs", i);
            ++failures;
        }
    }
    return failures;
}

}  // namespace

// Wrong: two cells swapped.
std::uint32_t __fastcall WrongShowServerInfo(std::uintptr_t self, void* edx, ServerInfoArgs args) {
    std::swap(args.stats[1], args.stats[4]);
    return CLobbyDialog_ShowServerInfo(reinterpret_cast<CLobbyDialog*>(self), edx, args);
}

S3RE_TEST(LobbyShowServerInfo_MatchOriginal) { S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_ShowServerInfo, 2000), 0); }

S3RE_TEST(LobbyShowServerInfo_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<ShowServerInfoFn>(&WrongShowServerInfo), 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
