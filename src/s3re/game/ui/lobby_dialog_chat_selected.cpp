// CLobbyDialog::OnChatPlayerSelected (0x004447a0, Dirk\LobbyDialogs.cpp;
// a start Ghidra missed, wip/b1-part3: re/extra_functions.tsv). thiscall
// (a, index) ret 8: a functor of the chat player list (a player picked).
//
// index -1: nothing (EAX = -1). Otherwise:
// - the player at the index of the player vector +0x5dfc (its index check
//   WCValOrderedVector<CPlayer>::base_index_check 0x44d200; entries of
//   0x54 bytes): name = its GetName 0x5da3b0;
// - the chat edit control (+0x2a5c) gets "/whisper " + name + ":"
//   (string_concat_cstr_left 0x408e50 with the text 0x69a250, then
//   string_concat_cstr 0x401c70 with 0x69748c; CEditControl::SetText
//   0x418b40);
// - the three strings destroyed inline in reverse order (erase(0, npos)
//   inlined: _Split, memmove, _Grow, _Eos; then _Tidy(true));
// - the player list (+0x2b70) loses its selection (CListView::SelectLine
//   0x425090 (-1, 1)); the edit control's virtual base (vbptr +0x2a60)
//   gets virtual slot 0xc (0) (probably the focus); EAX = its.
// Unwinding (funcinfo 0x6710a8): while a string is live it is destroyed
// with ~string 0x401b60; while one of them is being destroyed inline it is
// freed with _Tidy_free 0x401d20; then the older ones by ~string.

#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/tables.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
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

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_ConcatChars(String* self, const String* left, const char* right);
String* __fastcall String_ConcatCharsLeft(String* self, const char* left, const String* right);
void __fastcall String_Destroy(String* self, void*);
void __fastcall String_TidyFree(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// net/lobby_player_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void*, std::uint32_t result);
// ui/ui_dropdown_text.cpp
std::uint32_t __fastcall CEditControl_SetText(std::uintptr_t self, void*, std::uint32_t text);
// ui/ui_list_selection.cpp
std::uint32_t __fastcall CListView_SelectLine(std::uintptr_t self, void*, std::uint32_t line, std::uint32_t scroll);

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kIndexCheck = 0x0044d200;     // WCValOrderedVector<CPlayer>::base_index_check
S3RE_CODE_CONSTANT std::uintptr_t kGetName = S3RE_CODE(0x005da3b0, LobbyClient_CPlayer_GetName);        // LobbyClient::CPlayer::GetName
constexpr std::uintptr_t kConcatLeft = 0x00408e50;     // string_concat_cstr_left (fastcall: self, text; string)
constexpr std::uintptr_t kConcatRight = 0x00401c70;    // string_concat_cstr (fastcall: self, string; text)
S3RE_CODE_CONSTANT std::uintptr_t kSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);        // CEditControl::SetText
constexpr std::uintptr_t kSelectLine = 0x00425090;     // CListView::SelectLine
constexpr std::uintptr_t kStringDestroy = 0x00401b60;  // ~string
constexpr std::uintptr_t kStringTidyFree = 0x00401d20; // string::_Tidy_free

constexpr std::size_t kPlayers = 0x5dfc;       // WCValOrderedVector<CPlayer> (data +8)
constexpr std::size_t kChatEdit = 0x2a5c;      // CEditControl
constexpr std::size_t kChatEditVbPtr = 0x2a60;  // its vbptr
constexpr std::size_t kPlayerList = 0x2b70;     // CListView
constexpr std::uint32_t kPlayerBytes = 0x54;    // sizeof(LobbyClient::CPlayer)
constexpr int kFocusSlot = 0xc;  // a byte offset into the vtable
constexpr std::uint32_t kNoLine = 0xffffffffu;
constexpr std::uint32_t kNone = 0xffffffffu;


// The inlined destructor: erase(0, npos), _Tidy(true); _Tidy_free when it
// throws (states 3, 4, 5).
void DestroyInline(String* s) {
    __try {
        msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
        msvc6::String_Tidy(s, nullptr, 1);
    } __finally {
        if (AbnormalTermination()) {
            CallThis(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree), s);
        }
    }
}

void Destroy(String* s) { CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), s); }

// "/whisper " + name + ":" into the chat edit control (0x4447f4..0x44494e).
void PutWhisper(std::uintptr_t self, String* name) {
    String left;
    S3RE_CALL(kConcatLeft, msvc6::String_ConcatCharsLeft)(&left, texts::kChatWhisper.c_str(), name);
    __try {
        String line;
        S3RE_CALL(kConcatRight, msvc6::String_ConcatChars)(&line, &left, texts::kColon.c_str());
        __try {
            CallThis(S3RE_CALL(kSetText, CEditControl_SetText), self + kChatEdit, &line);
        } __finally {
            if (AbnormalTermination()) {
                Destroy(&line);
            }
        }
        DestroyInline(&line);
    } __finally {
        if (AbnormalTermination()) {
            Destroy(&left);
        }
    }
    DestroyInline(&left);
}

}  // namespace

std::uint32_t __fastcall CLobbyDialog_OnChatPlayerSelected(std::uintptr_t self, void* edx, std::uint32_t a,
                                                           std::uint32_t index);
using OnChatPlayerSelectedFn = decltype(&CLobbyDialog_OnChatPlayerSelected);

S3RE_HOOK(0x004447a0, CLobbyDialog_OnChatPlayerSelected, OnChatPlayerSelectedFn,
          Original_CLobbyDialog_OnChatPlayerSelected, CLobbyDialog_OnChatPlayerSelected);

// Purpose: A player picked in the lobby's chat player list: the chat line
// starts a whisper to that player ("/whisper name:") and gets the focus.
std::uint32_t __fastcall CLobbyDialog_OnChatPlayerSelected(std::uintptr_t self, void*, std::uint32_t,
                                                           std::uint32_t index) {
    if (index == kNone) {
        return index;
    }
    const std::uint32_t at =
        CallThis(S3RE_CALL(kIndexCheck, watcom::LobbyPlayerVector_FixIndex), self + kPlayers, index);
    const std::uint32_t player = Field(self, kPlayers + 8) + at * kPlayerBytes;
    String name;
    CallThis(S3RE_CALL(kGetName, LobbyClient_CPlayer_GetName), player, &name);
    __try {
        PutWhisper(self, &name);
    } __finally {
        if (AbnormalTermination()) {
            Destroy(&name);
        }
    }
    DestroyInline(&name);
    CallThis(S3RE_CALL(kSelectLine, CListView_SelectLine), self + kPlayerList, kNoLine, 1u);
    return CallVirtual(ElementAt(self + kChatEditVbPtr), kFocusSlot / 4, 0u);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in a buffer
// of its own (compared too), its player vector's block in the scene (1..5
// entries; the real index check runs, an empty vector or one past them now
// and then), the edit control's vbptr to a fake virtual base. Recording
// stubs: GetName (builds a random name on the fake heap), SetText (the
// string by contents), SelectLine; any of them may throw a game exception.
// Compared: EAX, the dialog, the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kDialogBytes = 0x5e20;
constexpr std::size_t kEntries = 0x200;
constexpr std::size_t kVbTable = 0x100;
constexpr std::size_t kBase = 0x40;  // the edit control's virtual base: scene 0x40

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];

int Compare(test::Context& ctx, OnChatPlayerSelectedFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kGetName, 1>().This<kSetText, 1>().This<kSelectLine, 2>();
    dt::Ctl().stringArgs[kSetText] = 1;
    dt::Ctl().outputArgs[kGetName] = 1;
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t* args, int, std::uint32_t* eax) {
        if (id != kGetName) {
            return false;
        }
        static char text[24];
        const std::uint32_t length = scene::Current().rng.Below(20);
        for (std::uint32_t k = 0; k < length; ++k) {
            text[k] = static_cast<char>('a' + scene::Current().rng.Below(26));
        }
        text[length] = 0;
        auto* s = reinterpret_cast<String*>(static_cast<std::uintptr_t>(args[0]));
        const std::uint8_t allocator = 0;
        msvc6::String_FromText(s, nullptr, text, &allocator);
        *eax = args[0];
        return true;
    };
    scene::ThisSlot(4, 1);
    scene::ThisSlot(kFocusSlot, 1);
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        const auto put = [](std::size_t offset, std::uint32_t value) {
            std::memcpy(g_dialogInitial + offset, &value, 4);
        };
        const std::uint32_t count = fill.Chance(1, 10) ? 0 : 1 + fill.Below(5);
        put(kPlayers, scene::ThisVtableAddress());
        put(kPlayers + 8, scene::SceneAt(kEntries));
        put(kPlayers + 0xc, count + fill.Below(2));
        put(kPlayers + 0x10, count);
        put(kPlayers + 0x14, count);
        put(kChatEditVbPtr, scene::SceneAt(kVbTable));
        std::uint32_t word = 0xfffffffcu;
        std::memcpy(initial + kVbTable, &word, 4);
        word = static_cast<std::uint32_t>(scene::SceneAt(kBase) - (reinterpret_cast<std::uintptr_t>(g_dialog) + kChatEditVbPtr));
        std::memcpy(initial + kVbTable + 4, &word, 4);
        word = scene::ThisVtableAddress();
        std::memcpy(initial + kBase, &word, 4);
        const std::uint32_t index = fill.Chance(1, 6) ? kNone : fill.Chance(1, 6) ? fill.Next32() : fill.Below(count + 2);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const int throwAt = fill.Chance(1, 5) ? static_cast<int>(fill.Below(4)) : -1;
        const auto run = [&](OnChatPlayerSelectedFn f, std::vector<std::uint8_t>* dialog) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            scene::Result r = dt::RunCase(initial, options, throwAt,
                                          [&] { return f(reinterpret_cast<std::uintptr_t>(g_dialog), nullptr, 9, index); });
            dialog->assign(g_dialog, g_dialog + kDialogBytes);
            return r;
        };
        std::vector<std::uint8_t> da;
        std::vector<std::uint8_t> db;
        const scene::Result a = run(Original_CLobbyDialog_OnChatPlayerSelected, &da);
        const scene::Result b = run(ours, &db);
        bool same = scene::Same(ctx, a, b, 0xffffffffu, "OnChatPlayerSelected", i);
        same &= S3RE_EXPECT_MEM_EQ(da.data(), db.data(), kDialogBytes);
        if (!same) {
            dt::ReportLogDifference(ctx, a, b);
            ++failures;
        }
    }
    dt::Ctl().effect = nullptr;
    dt::Ctl().stringArgs.clear();
    dt::Ctl().outputArgs.clear();
    return failures;
}

// Wrong: the list keeps its selection (SelectLine gets 0 for the line).
std::uint32_t __fastcall WrongOnChatPlayerSelected(std::uintptr_t self, void*, std::uint32_t, std::uint32_t index) {
    if (index == kNone) {
        return index;
    }
    const std::uint32_t at = CallThis(kIndexCheck, self + kPlayers, index);
    String name;
    CallThis(kGetName, Field(self, kPlayers + 8) + at * kPlayerBytes, &name);
    PutWhisper(self, &name);
    DestroyInline(&name);
    CallThis(kSelectLine, self + kPlayerList, 0u, 1u);
    return CallVirtual(ElementAt(self + kChatEditVbPtr), kFocusSlot / 4, 0u);
}

}  // namespace

S3RE_TEST(LobbyChatPlayerSelected_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_OnChatPlayerSelected, 3000), 0);
}

S3RE_TEST(LobbyChatPlayerSelected_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongOnChatPlayerSelected, 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
