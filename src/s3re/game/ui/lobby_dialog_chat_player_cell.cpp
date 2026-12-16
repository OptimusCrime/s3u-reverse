// CLobbyDialog::OnChatPlayerCell (0x004440d0, Dirk\LobbyDialogs.cpp; a
// start Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall
// (a, index) ret 8: the functor +0x2c24 of the chat player list (+0x2b70).
//
// index -1: nothing (EAX = -1). Otherwise, with the chat edit control
// +0x2a5c (CEditControl::GetText 0x418a10 into a string, SetText 0x418b40):
// 1. name = GetName 0x5da3b0 of the player at the index (player vector
//    +0x5dfc, base_index_check 0x44d200, entries of 0x54 bytes); the edit
//    gets text + " " + name (string_concat_cstr 0x401c70,
//    string_concat_string 0x4077f0);
// 2. when the upper-cased (Lobby_ToUpperCopy 0x444580) first 9 characters
//    of the text (string(text, 0, 9) 0x4078a0) compare equal
//    (compare_cstr 0x40a0e0) to "/WHISPER ", the edit gets text + ": ";
// 3. the same for the first 3 characters and "/W " (equal_cstr 0x444710);
// 4. the same for the first 5 (string(text, 0, 5) 0x408cc0) and "/MSG ";
// 5. the player list loses its selection (CListView::SelectLine 0x425090
//    (-1, 1)); the edit's virtual base (vbptr +0x2a60) gets virtual slot
//    0xc (0) (probably the focus); EAX = its.
// The strings of parts 1 and 2 are destroyed inline (erase(0, npos)
// 0x407b10, _Tidy(true) 0x402170), those of parts 3 and 4 by ~string
// 0x401b60; part 2's comparison result is kept in the argument slot of
// `a`, whose low byte is also the allocator byte of the 9-character copy
// (the 3-character copy's is an uninitialized frame byte; ours 0).
// Unwinding (funcinfo 0x670f70, 28 states): every live string by ~string,
// one being destroyed inline by _Tidy_free 0x401d20, newest first.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/tables.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/lobby_dialog_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyPlayerVector_FixIndex(VectorBase* self, void*, std::uint32_t index);
}  // namespace s3re::watcom

namespace s3re::game::ui {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/lobby_manager_members.cpp
msvc6::String* __fastcall Lobby_ToUpperCopy(const msvc6::String* self, void*, msvc6::String* result);
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatString(String* self, const String* left, const String* right);
std::int32_t __fastcall String_CompareText(const String* self, void*, const char* s);
// msvc6/string_search.cpp
std::uint32_t __fastcall String_EqualsText(const String* self, const char* text);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// net/lobby_player_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void*, std::uint32_t result);
// ui/ui_dropdown_text.cpp
std::uint32_t __fastcall CEditControl_SetText(ui::CEditControl* self, void*, std::uint32_t text);
// ui/ui_list_selection.cpp
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(ui::CEditControl* self, void*, msvc6::String* result);

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kPlayerIndex = 0x0044d200;     // WCValOrderedVector<CPlayer>::base_index_check
S3RE_CODE_CONSTANT std::uintptr_t kGetName = S3RE_CODE(0x005da3b0, LobbyClient_CPlayer_GetName);         // CPlayer::GetName
S3RE_CODE_CONSTANT std::uintptr_t kGetText = S3RE_CODE(0x00418a10, CEditControl_GetText);         // CEditControl::GetText
S3RE_CODE_CONSTANT std::uintptr_t kSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);         // CEditControl::SetText
constexpr std::uintptr_t kConcatChars = 0x00401c70;     // string_concat_cstr (fastcall: self, string; text)
constexpr std::uintptr_t kConcatString = 0x004077f0;    // string_concat_string (fastcall: self, string; string)
constexpr std::uintptr_t kToUpperCopy = 0x00444580;     // Lobby_ToUpperCopy (this: source; result)
constexpr std::uintptr_t kCompareChars = 0x0040a0e0;    // string::compare_cstr
constexpr std::uintptr_t kEqualChars = 0x00444710;      // string::equal_cstr (fastcall: string, text)
constexpr std::uintptr_t kSelectLine = 0x00425090;      // CListView::SelectLine

constexpr std::size_t kPlayers = 0x5dfc;        // WCValOrderedVector<CPlayer> (data +8)
constexpr std::size_t kChatEdit = 0x2a5c;       // CEditControl
constexpr std::size_t kChatEditVbPtr = 0x2a60;  // its vbptr
constexpr std::size_t kPlayerList = 0x2b70;     // CListView
constexpr std::uint32_t kPlayerBytes = 0x54;    // sizeof(LobbyClient::CPlayer)
constexpr int kFocusSlot = 0xc;                 // a byte offset into the vtable
constexpr std::uint32_t kNoLine = 0xffffffffu;
constexpr std::uint32_t kNone = 0xffffffffu;

constexpr std::uint32_t kWhisperLength = 9;
constexpr std::uint32_t kWLength = 3;
constexpr std::uint32_t kMsgLength = 5;

void Destroy(String* s) { s->Destroy(); }

// The inlined destructor: erase(0, npos), _Tidy(true); _Tidy_free when the
// erase throws (the _Tidy runs in the outer state).
void DestroyInline(String* s) {
    __try {
        msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
    } __finally {
        if (AbnormalTermination()) {
            s->TidyFree();
        }
    }
    msvc6::String_Tidy(s, nullptr, 1);
}

// `body` while s is live (unwinding: ~string), then s destroyed inline.
template <typename F>
void LiveThenInline(String* s, F&& body) {
    __try {
        body();
    } __finally {
        if (AbnormalTermination()) {
            Destroy(s);
        }
    }
    DestroyInline(s);
}

// `body` while s is live, then ~string.
template <typename F>
void LiveThenDestroy(String* s, F&& body) {
    __try {
        body();
    } __finally {
        Destroy(s);
    }
}

std::uintptr_t Edit(std::uintptr_t self) { return self + kChatEdit; }

void GetText(std::uintptr_t self, String* out) { reinterpret_cast<ui::CEditControl*>(Edit(self))->GetText(out); }

// The edit gets its text + ": " (parts 2..4).
void AppendColon(CLobbyDialog* self, bool inlineDestroy) {
    String text;
    GetText(reinterpret_cast<std::uintptr_t>(self), &text);
    auto body = [&] {
        String line;
        S3RE_CALL(kConcatChars, msvc6::String_ConcatChars)(&line, &text,
                                                           reinterpret_cast<const char*>(texts::kColonSpace.address()));
        auto set = [&] { CallThis(S3RE_CALL(kSetText, CEditControl_SetText), Edit(reinterpret_cast<std::uintptr_t>(self)), &line); };
        if (inlineDestroy) {
            LiveThenInline(&line, set);
        } else {
            LiveThenDestroy(&line, set);
        }
    };
    if (inlineDestroy) {
        LiveThenInline(&text, body);
    } else {
        LiveThenDestroy(&text, body);
    }
}

// Part 1: text + " " + name.
void AppendName(CLobbyDialog* self, std::uint32_t index) {
    const std::uint32_t at =
        CallThis(S3RE_CALL(kPlayerIndex, watcom::LobbyPlayerVector_FixIndex), reinterpret_cast<std::uintptr_t>(self) + kPlayers, index);
    String name;
    CallThis(S3RE_CALL(kGetName, LobbyClient_CPlayer_GetName), Field(reinterpret_cast<std::uintptr_t>(self), kPlayers + 8) + at * kPlayerBytes, &name);
    LiveThenInline(&name, [&] {
        String text;
        GetText(reinterpret_cast<std::uintptr_t>(self), &text);
        LiveThenInline(&text, [&] {
            String spaced;
            S3RE_CALL(kConcatChars, msvc6::String_ConcatChars)(&spaced, &text,
                                                               reinterpret_cast<const char*>(texts::kSpace.address()));
            LiveThenInline(&spaced, [&] {
                String line;
                S3RE_CALL(kConcatString, msvc6::String_ConcatString)(&line, &spaced, &name);
                LiveThenInline(&line, [&] { CallThis(S3RE_CALL(kSetText, CEditControl_SetText), Edit(reinterpret_cast<std::uintptr_t>(self)), &line); });
            });
        });
    });
}

// Part 2: the first 9 characters upper-cased compare equal to "/WHISPER ".
bool StartsWithWhisper(CLobbyDialog* self, const std::uint8_t* allocator) {
    bool equal = false;
    String text;
    GetText(reinterpret_cast<std::uintptr_t>(self), &text);
    LiveThenInline(&text, [&] {
        String head;
        msvc6::String_FromSubstr(&head, nullptr, &text, 0, kWhisperLength, allocator);
        LiveThenInline(&head, [&] {
            String upper;
            CallThis(S3RE_CALL(kToUpperCopy, game::ui::Lobby_ToUpperCopy), &head, &upper);
            LiveThenInline(&upper, [&] {
                equal = CallThis(S3RE_CALL(kCompareChars, msvc6::String_CompareText), &upper,
                                 texts::kWhisperCommandSpace.address()) == 0;
            });
        });
    });
    return equal;
}

// Parts 3 and 4: the first `length` characters upper-cased equal `prefix`.
bool StartsWith(CLobbyDialog* self, std::uint32_t length, std::uintptr_t prefix) {
    std::uint8_t equal = 0;
    String text;
    GetText(reinterpret_cast<std::uintptr_t>(self), &text);
    LiveThenDestroy(&text, [&] {
        String head;
        if (length == kWLength) {
            const std::uint8_t allocator = 0;  // an uninitialized frame byte in the original
            msvc6::String_FromSubstr(&head, nullptr, &text, 0, length, &allocator);
        } else {
            msvc6::String_FromSubstrDefault(&head, nullptr, &text, 0, length);
        }
        LiveThenDestroy(&head, [&] {
            String upper;
            CallThis(S3RE_CALL(kToUpperCopy, game::ui::Lobby_ToUpperCopy), &head, &upper);
            LiveThenDestroy(&upper, [&] {
                equal = static_cast<std::uint8_t>(
                    S3RE_CALL(kEqualChars, msvc6::String_EqualsText)(&upper, reinterpret_cast<const char*>(prefix)));
            });
        });
    });
    return equal != 0;
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnChatPlayerCell(CLobbyDialog* self, void* edx, std::uint32_t a,
                                                       std::uint32_t index);
using OnChatPlayerCellFn = decltype(&CLobbyDialog_OnChatPlayerCell);

S3RE_HOOK(0x004440d0, CLobbyDialog_OnChatPlayerCell, OnChatPlayerCellFn, Original_CLobbyDialog_OnChatPlayerCell,
          CLobbyDialog_OnChatPlayerCell);

// Purpose: A click on a player in the lobby's chat player list: the name is
// appended to the chat line; after a whisper command ("/whisper ", "/w ",
// "/msg ") a ": " follows it, so the message can be typed right away.
std::uint32_t __fastcall CLobbyDialog_OnChatPlayerCell(CLobbyDialog* self, void*, std::uint32_t a,
                                                       std::uint32_t index) {
    if (index == kNone) {
        return index;
    }
    AppendName(self, index);
    const std::uint32_t argumentSlot = a;  // the copy's allocator byte is the low byte of `a`
    if (StartsWithWhisper(self, reinterpret_cast<const std::uint8_t*>(&argumentSlot))) {
        AppendColon(self, true);
    }
    if (StartsWith(self, kWLength, texts::kWCommand.address())) {
        AppendColon(self, false);
    }
    if (StartsWith(self, kMsgLength, texts::kMsgCommand.address())) {
        AppendColon(self, false);
    }
    self->player_list.SelectLine(kNoLine, 1u);
    return reinterpret_cast<ui::CScreenElement*>(ElementAt(reinterpret_cast<std::uintptr_t>(self) + kChatEditVbPtr))
        ->Virtual()
        .SetFocus(nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in a buffer
// of its own (compared too), the player vector's block in the scene (the
// real index check runs), the edit's vbptr to a fake virtual base. The
// edit's text is kept by the stubs: GetText returns it (a real string on
// the fake heap), SetText records it by contents and replaces it; it
// starts with "/whisper ", "/w ", "/msg " (mixed case) or random text.
// GetName builds a random name; SelectLine records. Any stub may throw a
// game exception. The string code runs (ToUpperCopy, compare, equal too).
// Compared: EAX, the dialog, the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kDialogBytes = 0x5e20;
constexpr std::size_t kEntries = 0x200;
constexpr std::size_t kVbTable = 0x100;
constexpr std::size_t kBase = 0x40;

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];
char g_editText[256];

void RandomText(test::Rng& rng, char* out) {
    static const char* const kStarts[] = {"/whisper ", "/WHISPER ", "/Whisper", "/w ", "/W ", "/w", "/msg ",
                                          "/MsG ", "/ms", "", "hello"};
    std::strcpy(out, kStarts[rng.Below(11)]);
    const std::size_t used = std::strlen(out);
    const std::uint32_t more = rng.Below(12);
    for (std::uint32_t k = 0; k < more; ++k) {
        out[used + k] = static_cast<char>(rng.Chance(1, 5) ? ' ' : 'a' + rng.Below(26));
    }
    out[used + more] = 0;
}

int Compare(test::Context& ctx, OnChatPlayerCellFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kGetName, 1>().This<kGetText, 1>().This<kSetText, 1>().This<kSelectLine, 2>();
    dt::Ctl().stringArgs[kSetText] = 1;
    dt::Ctl().outputArgs[kGetName] = 1;
    dt::Ctl().outputArgs[kGetText] = 1;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        test::Rng& rng = scene::Current().rng;
        auto* s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[0]));
        const std::uint8_t allocator = 0;
        if (id == kGetName) {
            char name[16];
            const std::uint32_t length = rng.Below(10);
            for (std::uint32_t k = 0; k < length; ++k) {
                name[k] = static_cast<char>('a' + rng.Below(26));
            }
            name[length] = 0;
            msvc6::String_FromText(s, nullptr, name, &allocator);
            *eax = args[0];
        } else if (id == kGetText) {
            msvc6::String_FromText(s, nullptr, g_editText, &allocator);
            *eax = args[0];
        } else if (id == kSetText) {
            const std::uint32_t n = s->len < 200 ? s->len : 200;
            std::memcpy(g_editText, s->ptr == nullptr ? "" : s->ptr, n);
            g_editText[n] = 0;
            if (rng.Chance(1, 4)) {
                RandomText(rng, g_editText);
            }
        }
        return true;
    };
    scene::ThisSlot(kFocusSlot, 1);
    scene::ThisSlot(4, 1);
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const auto put = [](std::size_t offset, std::uint32_t value) {
            std::memcpy(g_dialogInitial + offset, &value, 4);
        };
        const std::uint32_t count = 1 + fill.Below(5);
        put(kPlayers, scene::ThisVtableAddress());
        put(kPlayers + 8, scene::SceneAt(kEntries));
        put(kPlayers + 0xc, count);
        put(kPlayers + 0x10, count);
        put(kPlayers + 0x14, count);
        put(kChatEditVbPtr, scene::SceneAt(kVbTable));
        std::uint32_t word = static_cast<std::uint32_t>(scene::SceneAt(kBase) -
                                                        (reinterpret_cast<std::uintptr_t>(g_dialog) + kChatEditVbPtr));
        std::memcpy(initial + kVbTable + 4, &word, 4);
        word = scene::ThisVtableAddress();
        std::memcpy(initial + kBase, &word, 4);
        char text[64];
        RandomText(fill, text);
        const std::uint32_t index = fill.Chance(1, 8) ? kNone : fill.Below(count + 1);
        const std::uint32_t a = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        const int throwAt = fill.Chance(1, 5) ? static_cast<int>(fill.Below(14)) : -1;
        const auto run = [&](OnChatPlayerCellFn f, std::vector<std::uint8_t>* out) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            std::strcpy(g_editText, text);
            scene::Result r = dt::RunCase(initial, options, throwAt,
                                          [&] { return f(reinterpret_cast<CLobbyDialog*>(g_dialog), nullptr, a, index); });
            out->assign(g_dialog, g_dialog + kDialogBytes);
            return r;
        };
        std::vector<std::uint8_t> da;
        std::vector<std::uint8_t> db;
        const scene::Result r1 = run(Original_CLobbyDialog_OnChatPlayerCell, &da);
        const scene::Result r2 = run(ours, &db);
        bool same = scene::Same(ctx, r1, r2, 0xffffffffu, "OnChatPlayerCell", i);
        same &= S3RE_EXPECT_MEM_EQ(da.data(), db.data(), kDialogBytes);
        if (!same) {
            dt::ReportLogDifference(ctx, r1, r2);
            ++failures;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
    return failures;
}

// Wrong: "/w " is not recognized.
std::uint32_t __fastcall WrongOnChatPlayerCell(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t index) {
    if (index == kNone) {
        return index;
    }
    AppendName(reinterpret_cast<CLobbyDialog*>(self), index);
    const std::uint32_t argumentSlot = a;
    if (StartsWithWhisper(reinterpret_cast<CLobbyDialog*>(self), reinterpret_cast<const std::uint8_t*>(&argumentSlot))) {
        AppendColon(reinterpret_cast<CLobbyDialog*>(self), true);
    }
    if (StartsWith(reinterpret_cast<CLobbyDialog*>(self), kMsgLength, texts::kMsgCommand.address())) {
        AppendColon(reinterpret_cast<CLobbyDialog*>(self), false);
    }
    CallThis(kSelectLine, self + kPlayerList, kNoLine, 1u);
    return reinterpret_cast<ui::CScreenElement*>(ElementAt(self + kChatEditVbPtr))->Virtual().SetFocus(nullptr);
}

}  // namespace

S3RE_TEST(LobbyChatPlayerCell_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_OnChatPlayerCell, 3000), 0);
}

S3RE_TEST(LobbyChatPlayerCell_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<OnChatPlayerCellFn>(&WrongOnChatPlayerCell), 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
