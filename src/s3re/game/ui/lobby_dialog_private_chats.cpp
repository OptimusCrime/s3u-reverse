// CLobbyDialog::UpdatePrivateChatSlots (0x0044a590, Dirk\LobbyDialogs.cpp;
// r20-part2; was Lobby_sub_44a590). thiscall () -> void (EAX not set on
// purpose). The lobby dialog shows up to three private chats; slot k has
// the partner's id (+0x5e70 + 4k, -1 = empty), a text view (+0x3500,
// +0x3958, +0x3db0: CTextView), an edit control (+0x4204, +0x4294, +0x4324)
// and a flag byte (+0x5e7c + k). The private chats are the dialog's
// WCValOrderedVector<CPrivateChat> at +0x5e18 (elements 0x17c bytes).
// For each slot, in order:
//   key = CPrivateChat(id) (0x5dc5f0); index = the vector's find(key, 1,
//   &index) (slot 3) when it has elements, else -1; ~key (0x5dc6f0);
//   - slots 0 and 1, not found: the next slot moves up: id[k] = id[k+1];
//     view[k].SetText(view[k+1].GetText()) (0x420890 / 0x420760), edit[k].
//     SetText(edit[k+1].GetText()) (0x418b40 / 0x418a10), each temporary
//     destroyed inline (erase 0x407b10, _Tidy(true)); id[k+1] = -1;
//   - found (any slot): when the element (data + FixIndex 0x44db00 (index)
//     * 0x17c) has its byte +0x174 set (IsFlag174 0x5dc750) and flag[k]
//     is set: flag[k] = 0, view[k].SetText(an empty string).
// The empty strings are built inline from "" through temporaries without
// allocations (slots 0 and 1: string(const char*) 0x407a50 and a copy
// 0x4078a0; slot 2: _Tidy + assign("", 0) 0x4021c0 and the copy); their
// allocator bytes are uninitialized frame bytes in the original, ours 0.
// Not mirrored: the unwinding (funcinfo of 0x636b3e, 26 states) of the
// temporaries and the key; only operator new failing inside the text
// copies could throw (as in the other lobby dialog members).

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_kit.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstring>

namespace s3re::game::ui {

namespace {

using namespace lobby;

namespace chats {
constexpr std::uint32_t kVector = 0x5e18;  // WCValOrderedVector<CPrivateChat>
constexpr std::uint32_t kSlotIds = 0x5e70;
constexpr std::uint32_t kSlotFlags = 0x5e7c;
constexpr std::uint32_t kTextViews[] = {0x3500, 0x3958, 0x3db0};
constexpr std::uint32_t kEdits[] = {0x4204, 0x4294, 0x4324};
constexpr int kSlots = 3;
constexpr Dword kNoChat = 0xffffffffu;
constexpr std::uint32_t kVectorData = 0x8;
constexpr std::uint32_t kVectorLength = 0x14;
constexpr int kSlotFind = 3;     // find(value, mode, &index)
constexpr Dword kFindMode = 1;
constexpr std::uint32_t kChatBytes = 0x17c;
}  // namespace chats

namespace fn2 {
S3RE_CODE_CONSTANT std::uint32_t kChatConstruct = S3RE_CODE(0x005dc5f0, LobbyClient_CPrivateChat_ConstructWithId);  // CPrivateChat(id)
S3RE_CODE_CONSTANT std::uint32_t kChatDestroy = S3RE_CODE(0x005dc6f0, LobbyClient_CPrivateChat_Destroy);
S3RE_CODE_CONSTANT std::uint32_t kChatIsFlag174 = S3RE_CODE(0x005dc750, LobbyClient_CPrivateChat_IsFlag174);
S3RE_CODE_CONSTANT std::uint32_t kFixIndex = S3RE_CODE(0x0044db00, LobbyPrivateChatVector_FixIndex);       // the vector's base_index_check
S3RE_CODE_CONSTANT std::uint32_t kViewGetText = S3RE_CODE(0x00420760, CTextView_GetText);    // CTextView::GetText
S3RE_CODE_CONSTANT std::uint32_t kViewSetText = S3RE_CODE(0x00420890, CTextView_SetText);    // CTextView::SetText
S3RE_CODE_CONSTANT std::uint32_t kEditGetText = S3RE_CODE(0x00418a10, CEditControl_GetText);    // CEditControl::GetText
S3RE_CODE_CONSTANT std::uint32_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);    // CEditControl::SetText
}  // namespace fn2

Dword& SlotId(std::uintptr_t self, int k) { return Field<Dword>(self, chats::kSlotIds + 4 * k); }

// The chat's index in the vector, or -1.
std::int32_t FindChat(CLobbyDialog* self, Dword id) {
    alignas(4) std::uint8_t key[chats::kChatBytes];
    CallThis(fn2::kChatConstruct, Addr(key), id);
    std::int32_t index = 0;
    std::int32_t found = -1;
    const std::uintptr_t vector = reinterpret_cast<std::uintptr_t>(self) + chats::kVector;
    if (Field<Dword>(vector, chats::kVectorLength) != 0) {
        using FindFn = Dword(__fastcall*)(std::uintptr_t, void*, Dword, Dword, Dword);
        const auto find = reinterpret_cast<FindFn>(Field<const Dword*>(vector, 0)[chats::kSlotFind]);
        if (find(vector, nullptr, Addr(key), chats::kFindMode, Addr(&index)) != 0) {
            found = index;
        }
    }
    CallThis(fn2::kChatDestroy, Addr(key));
    return found;
}

// target.SetText(source.GetText()), the temporary destroyed inline.
void CopyText(CLobbyDialog* self, std::uint32_t getText, std::uint32_t source, std::uint32_t setText,
              std::uint32_t target) {
    String text;
    const Dword got = CallThis(getText, reinterpret_cast<std::uintptr_t>(self) + source, Addr(&text));
    CallThis(setText, reinterpret_cast<std::uintptr_t>(self) + target, got);
    EraseAndTidy(&text);
}

void ClearIfFlagged(CLobbyDialog* self, int k, std::int32_t index) {
    const std::uintptr_t vector = reinterpret_cast<std::uintptr_t>(self) + chats::kVector;
    const Dword fixed = CallThis(fn2::kFixIndex, vector, static_cast<Dword>(index));
    const std::uintptr_t chat = Field<Dword>(vector, chats::kVectorData) + fixed * chats::kChatBytes;
    if ((CallThis(fn2::kChatIsFlag174, chat) & 0xff) == 0) {
        return;
    }
    std::uint8_t& flag = Field<std::uint8_t>(reinterpret_cast<std::uintptr_t>(self), chats::kSlotFlags + k);
    if (flag == 0) {
        return;
    }
    flag = 0;
    String empty;
    BuildEmpty(&empty, EmptyStart::kTidy);
    reinterpret_cast<ui::CTextView*>(reinterpret_cast<std::uintptr_t>(self) + chats::kTextViews[k])->SetText(&empty);
    EraseAndTidy(&empty);
}

}  // namespace

void __fastcall CLobbyDialog_UpdatePrivateChatSlots(CLobbyDialog* self, void* edx);
using UpdateSlotsFn = decltype(&CLobbyDialog_UpdatePrivateChatSlots);

S3RE_HOOK(0x0044a590, CLobbyDialog_UpdatePrivateChatSlots, UpdateSlotsFn,
          Original_CLobbyDialog_UpdatePrivateChatSlots, CLobbyDialog_UpdatePrivateChatSlots);

// Purpose: Keeps the lobby dialog's three private chat slots in step with
// the open private chats: a slot whose chat is gone takes the next slot's
// chat, and a slot whose chat was flagged (probably closed by the partner)
// has its text cleared once.
void __fastcall CLobbyDialog_UpdatePrivateChatSlots(CLobbyDialog* self, void*) {
    for (int k = 0; k < chats::kSlots; ++k) {
        const std::int32_t index = FindChat(self, SlotId(reinterpret_cast<std::uintptr_t>(self), k));
        if (index == -1) {
            if (k + 1 < chats::kSlots) {
                SlotId(reinterpret_cast<std::uintptr_t>(self), k) = SlotId(reinterpret_cast<std::uintptr_t>(self), k + 1);
                CopyText(self, fn2::kViewGetText, chats::kTextViews[k + 1], fn2::kViewSetText, chats::kTextViews[k]);
                CopyText(self, fn2::kEditGetText, chats::kEdits[k + 1], fn2::kEditSetText, chats::kEdits[k]);
                SlotId(reinterpret_cast<std::uintptr_t>(self), k + 1) = chats::kNoChat;
            }
            continue;
        }
        ClearIfFlagged(self, k, index);
    }
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in a separate buffer (fields up to
// +0x5e7f), the vector's vtable a static fake (slot 3: find, recorded with
// the key's partner id +0x124, found or not by the run's Rng, the index
// 0..length (out of range now and then)), its 0..4 elements in a static
// block (byte +0x174 random). GetText / SetText of both control kinds are
// fakes: GetText returns a short text naming the control, SetText records
// the control and the text by contents. The ids and flags random (ids -1
// sometimes). Compared: the scene (heap), the calls and the dialog buffer.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kDialogBytes = 0x5e80;
constexpr Dword kMaxChats = 4;

alignas(16) std::uint8_t g_dialog[kDialogBytes];
alignas(16) std::uint8_t g_dialogInitial[kDialogBytes];
alignas(16) std::uint8_t g_chats[kMaxChats * chats::kChatBytes];

Dword Offset(std::uintptr_t p) { return static_cast<Dword>(p - Addr(g_dialog)); }

Dword __fastcall FakeFind(std::uintptr_t self, void*, Dword key, Dword mode, Dword index) {
    scene::Log({0xf1d0u, Offset(self), Field<Dword>(key, 0x124), mode});
    test::Rng& rng = scene::Current().rng;
    *reinterpret_cast<std::int32_t*>(index) = static_cast<std::int32_t>(rng.Below(kMaxChats + 2)) - 1;
    return rng.Chance(1, 2) ? 1 + rng.Below(3) : 0;
}
Dword __fastcall FakeGetText(std::uintptr_t self, void*, Dword result) {
    scene::Log({0x6e7u, Offset(self)});
    char text[8] = {'t', static_cast<char>('a' + Offset(self) % 23), 0};
    msvc6::String_FromChars(reinterpret_cast<String*>(result), nullptr, text, 2);
    return result;
}
Dword __fastcall FakeSetText(std::uintptr_t self, void*, Dword text) {
    scene::Log({0x5e7u, Offset(self)});
    const auto* s = reinterpret_cast<const String*>(text);
    scene::Log({s->len, s->ptr == nullptr ? 0u : 1u});
    for (Dword i = 0; s->ptr != nullptr && i < s->len; ++i) {
        scene::Log({static_cast<std::uint8_t>(s->ptr[i])});
    }
    return 0;
}

int Compare(test::Context& ctx, UpdateSlotsFn ours, int cases) {
    test::ScopedJump j1(fn2::kViewGetText, reinterpret_cast<const void*>(&FakeGetText));
    test::ScopedJump j2(fn2::kEditGetText, reinterpret_cast<const void*>(&FakeGetText));
    test::ScopedJump j3(fn2::kViewSetText, reinterpret_cast<const void*>(&FakeSetText));
    test::ScopedJump j4(fn2::kEditSetText, reinterpret_cast<const void*>(&FakeSetText));
    static const void* vtable[8] = {nullptr, nullptr, nullptr, reinterpret_cast<const void*>(&FakeFind)};
    static std::uint8_t initial[scene::kSceneBytes];
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng fill(ctx.rng().Next64());
        fill.Fill(initial, sizeof(initial));
        fill.Fill(g_dialogInitial, sizeof(g_dialogInitial));
        fill.Fill(g_chats, sizeof(g_chats));
        for (Dword c = 0; c < kMaxChats; ++c) {
            g_chats[c * chats::kChatBytes + 0x174] = fill.Chance(1, 2) ? 0 : 1;
        }
        const std::uintptr_t dialog = Addr(g_dialogInitial);
        const std::uintptr_t vector = dialog + chats::kVector;
        const Dword length = fill.Below(kMaxChats + 1);
        Field<Dword>(vector, 0) = Addr(vtable);
        Field<Dword>(vector, chats::kVectorData) = Addr(g_chats);
        Field<Dword>(vector, 0xc) = length;  // capacity
        Field<Dword>(vector, chats::kVectorLength) = length;
        for (int k = 0; k < chats::kSlots; ++k) {
            if (fill.Chance(1, 4)) {
                Field<Dword>(dialog, chats::kSlotIds + 4 * k) = chats::kNoChat;
            }
            Field<std::uint8_t>(dialog, chats::kSlotFlags + k) = fill.Chance(1, 2) ? 0 : 1;
        }
        scene::RunOptions options;
        options.seed = fill.Next64();
        std::vector<std::uint8_t> after[2];
        const auto run = [&](UpdateSlotsFn f, std::vector<std::uint8_t>* out) {
            std::memcpy(g_dialog, g_dialogInitial, sizeof(g_dialog));
            Field<Dword>(Addr(g_dialog) + chats::kVector, 0) = Addr(vtable);
            scene::Result result = scene::Run(initial, options, [&] {
                f(reinterpret_cast<CLobbyDialog*>(Addr(g_dialog)), nullptr);
                return 0u;
            });
            out->assign(g_dialog, g_dialog + sizeof(g_dialog));
            return result;
        };
        const scene::Result a = run(Original_CLobbyDialog_UpdatePrivateChatSlots, &after[0]);
        const scene::Result b = run(ours, &after[1]);
        bool same = scene::Same(ctx, a, b, 0, "UpdatePrivateChatSlots", i);
        same &= S3RE_EXPECT(after[0] == after[1]);
        if (!same) {
            ++failures;
        }
    }
    return failures;
}

}  // namespace

// Wrong: the last slot's flag is never cleared.
void __fastcall WrongUpdatePrivateChatSlots(std::uintptr_t self, void* edx) {
    const std::uint8_t flag = Field<std::uint8_t>(self, chats::kSlotFlags + 2);
    CLobbyDialog_UpdatePrivateChatSlots(reinterpret_cast<CLobbyDialog*>(self), edx);
    Field<std::uint8_t>(self, chats::kSlotFlags + 2) = flag;
}

S3RE_TEST(LobbyPrivateChatSlots_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CLobbyDialog_UpdatePrivateChatSlots, 2000), 0);
}

S3RE_TEST(LobbyPrivateChatSlots_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, reinterpret_cast<UpdateSlotsFn>(&WrongUpdatePrivateChatSlots), 500) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
