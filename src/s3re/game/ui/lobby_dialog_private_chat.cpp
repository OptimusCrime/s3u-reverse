// The lobby dialog's private chat slots (Dirk\LobbyDialogs.cpp; r18-part2).
// Thiscall, ret 8. Called by 0x444f50 (twice).
//
//   0x0044aba0 LobbyDialog_OpenPrivateChat (player, waiting):
//              - a local array of two strings (eh_vector_constructor_iterator
//                0x61ff7f with string() 0x523540, destroyed at the end by
//                eh_vector_destructor_iterator 0x61f18a with ~string
//                0x401b60; EAX is its): [0] = "" and [1] = "Warte auf
//                Antwort" (0x69a588), each assigned from a temporary built
//                by the inlined assign(const char*) (allocator byte: the
//                low byte of `player`);
//              - the first free private chat slot (+0x5e70, +0x5e74,
//                +0x5e78; -1 = free) gets `player`; its text view (+0x3500,
//                +0x3958, +0x3db0) CTextView::SetText (0x420890) of
//                strings[waiting & 0xff] (the callers pass 0 or 1); its
//                byte (+0x5e7c..+0x5e7e) = (waiting's low byte == 0);
//              - no free slot: the assertion "No free private chat slot"
//                (LobbyDialogs.cpp line 0x908, ThrowAssertmentFailed
//                0x6119b0).

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_errors.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_eh_vector.cpp
void __stdcall EhVector_Construct(char* ptr, std::uint32_t size, std::int32_t count,
                                  void(__fastcall* ctor)(void* self, void* edx),
                                  void(__fastcall* dtor)(void* self, void* edx));
void __stdcall EhVector_Destroy(char* ptr, std::uint32_t size, std::int32_t count,
                                void(__fastcall* dtor)(void* self, void* edx));
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
}  // namespace s3re::msvc6

namespace s3re::game::ui {

namespace {

namespace pc {
constexpr std::int32_t kSlots = 0x5e70;        // three dwords: the chat partners (-1 = free)
constexpr std::int32_t kSlotWaiting = 0x5e7c;  // three bytes: no "waiting" text shown
constexpr std::int32_t kTextViews[] = {0x3500, 0x3958, 0x3db0};  // CTextView per slot
constexpr std::uint32_t kFree = 0xffffffffu;
constexpr std::int32_t kNoFreeSlotLine = 0x908;
constexpr std::uint32_t kStringBytes = 16;
constexpr std::uint32_t kStringCount = 2;

constexpr std::uint32_t kVectorConstruct = 0x0061ff7f;  // eh_vector_constructor_iterator (stdcall)
constexpr std::uint32_t kVectorDestroy = 0x0061f18a;    // eh_vector_destructor_iterator (stdcall)
S3RE_CODE_CONSTANT std::uint32_t kStringEmpty = S3RE_CODE(0x00523540, String_EmptyHighByteAllocator);      // std::string::string_empty
S3RE_CODE_CONSTANT std::uint32_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);    // std::string::~string
S3RE_CODE_CONSTANT std::uint32_t kSetText = S3RE_CODE(0x00420890, CTextView_SetText);          // CTextView::SetText
constexpr std::uint32_t kThrowAssert = 0x006119b0;      // Win32::ThrowAssertmentFailed
constexpr std::uint32_t kOperatorNew = 0x0061efb9;
constexpr std::uint32_t kOperatorDelete = 0x0061e4ef;
}  // namespace pc

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: dialog fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

// The inlined assign(const char* s, n): _Grow(n, true), copy, _Eos.
void AssignInline(msvc6::String* s, const char* text) {
    const auto n = static_cast<std::uint32_t>(std::strlen(text));
    if (msvc6::String_Grow(s, nullptr, n, 1)) {
        std::memcpy(s->ptr, text, n);
        msvc6::String_Eos(s, nullptr, n);
    }
}

// A temporary for `text` (allocator byte `allocator`): _Tidy(false), then
// the inlined assign.
void Temporary(msvc6::String* s, std::uint8_t allocator, const char* text) {
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
    AssignInline(s, text);
}

}  // namespace

// Purpose: Opens a private chat with a player in the first free chat slot of
// the lobby dialog; its text shows "Warte auf Antwort" (waiting for an
// answer) when `waiting` is set, else nothing.
std::uint32_t __fastcall LobbyDialog_OpenPrivateChat(std::uintptr_t self, void*, std::uint32_t player,
                                                     std::uint32_t waiting) {
    using VectorConstructFn = void(__stdcall*)(void*, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t);
    using VectorDestroyFn = std::uint32_t(__stdcall*)(void*, std::uint32_t, std::uint32_t, std::uint32_t);
    msvc6::String texts[pc::kStringCount];
    S3RE_CALL_AS(pc::kVectorConstruct, msvc6::EhVector_Construct, VectorConstructFn)(
        texts, pc::kStringBytes, pc::kStringCount, pc::kStringEmpty, pc::kStringDestroy);
    const auto allocator = static_cast<std::uint8_t>(player);
    {
        // 0x44abd6..0x44ac88: texts[0] = "" (the temporary released inline).
        msvc6::String temporary;
        Temporary(&temporary, allocator, texts::kEmpty);
        msvc6::String_AssignSubstr(&texts[0], nullptr, &temporary, 0, g_stringNpos.get());
        if (temporary.ptr != nullptr) {
            auto* count = reinterpret_cast<std::uint8_t*>(temporary.ptr - 1);
            if (*count == 0 || *count == 0xff) {
                S3RE_CALL_AS(pc::kOperatorDelete, msvc6::Crt_OperatorDelete, void(__cdecl*)(void*))(count);
            } else {
                --*count;
            }
        }
    }
    {
        // 0x44acd0..0x44ad5a: texts[1] = "Warte auf Antwort".
        msvc6::String temporary;
        Temporary(&temporary, allocator, texts::kWaitingForAnswer);
        msvc6::String_AssignSubstr(&texts[1], nullptr, &temporary, 0, g_stringNpos.get());
        msvc6::String_Tidy(&temporary, nullptr, 1);
    }
    // 0x44ada7..0x44ae77: the first free slot.
    bool placed = false;
    for (std::int32_t k = 0; k < 3; ++k) {
        if (Field<std::uint32_t>(self, pc::kSlots + 4 * k) == pc::kFree) {
            Field<std::uint32_t>(self, pc::kSlots + 4 * k) = player;
            reinterpret_cast<ui::CTextView*>(self + pc::kTextViews[k])
                ->SetText(&texts[static_cast<std::uint8_t>(waiting)]);
            Field<std::uint8_t>(self, pc::kSlotWaiting + k) = static_cast<std::uint8_t>(waiting) == 0 ? 1 : 0;
            placed = true;
            break;
        }
    }
    if (!placed) {
        S3RE_CALL(pc::kThrowAssert, Win32_ThrowAssertmentFailed)(texts::kNoFreePrivateChat, texts::kLobbyDialogsFile,
                                                                 pc::kNoFreeSlotLine);
    }
    return S3RE_CALL_AS(pc::kVectorDestroy, msvc6::EhVector_Destroy, VectorDestroyFn)(
        texts, pc::kStringBytes, pc::kStringCount, pc::kStringDestroy);
}

using OpenPrivateChatFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t player,
                                                     std::uint32_t waiting);

S3RE_HOOK(0x0044aba0, LobbyDialog_OpenPrivateChat, OpenPrivateChatFn, Original_LobbyDialog_OpenPrivateChat,
          LobbyDialog_OpenPrivateChat);

#if S3RE_WITH_TESTS
// ---- tests

namespace {

constexpr std::size_t kArena = 0x3000;  // the fake heap in the kit's buffer

std::size_t g_arenaUsed = 0;

// The dialog lies outside the kit's buffer (fields up to +0x5e7e).
alignas(16) std::uint8_t g_dialog[pc::kSlotWaiting + 0x10];

std::uint32_t __cdecl FakeNew(std::uint32_t size) {
    const std::uint32_t at = static_cast<std::uint32_t>(kit::Current().base + kArena + g_arenaUsed);
    kit::Record(pc::kOperatorNew, 0, &size, 1, false);
    g_arenaUsed += (size + 15) & ~15u;
    return at;
}

void __cdecl FakeDelete(std::uint32_t block) {
    kit::Record(pc::kOperatorDelete, 0, &block, 1, false);
}

// SetText: the view (an offset in the dialog) and the string's fields and
// characters (not the padding after its allocator byte).
std::uint32_t __fastcall FakeSetText(std::uintptr_t self, void*, std::uint32_t text) {
    const auto* s = reinterpret_cast<const msvc6::String*>(text);
    std::uint32_t chars = 0;
    for (std::uint32_t k = 0; s->ptr != nullptr && k < s->len; ++k) {
        chars = chars * 31 + static_cast<std::uint8_t>(s->ptr[k]);
    }
    const std::uint32_t args[5] = {s->allocator, reinterpret_cast<std::uint32_t>(s->ptr), s->len, s->res, chars};
    const auto view = static_cast<std::uint32_t>(self - reinterpret_cast<std::uintptr_t>(g_dialog));
    return kit::Record(pc::kSetText, view, args, 5, false);
}

void NoSetup(test::Rng&, std::uint8_t*) {}

std::uintptr_t PrepareDialog(test::Rng& r) {
    std::memset(g_dialog, 0x5a, sizeof(g_dialog));
    const auto self = reinterpret_cast<std::uintptr_t>(g_dialog);
    for (std::int32_t k = 0; k < 3; ++k) {
        Field<std::uint32_t>(self, pc::kSlots + 4 * k) = r.Below(2) == 0 ? pc::kFree : r.Next32();
        Field<std::uint8_t>(self, pc::kSlotWaiting + k) = static_cast<std::uint8_t>(r.Next32());
    }
    return self;
}

int CompareOpenPrivateChat(test::Context& ctx, OpenPrivateChatFn ours, int cases) {
    kit::Stubs stubs;
    stubs.Fast<pc::kThrowAssert, 1>();
    test::PatchJump(pc::kSetText, reinterpret_cast<const void*>(&FakeSetText));
    test::PatchJump(pc::kOperatorNew, reinterpret_cast<const void*>(&FakeNew));
    test::PatchJump(pc::kOperatorDelete, reinterpret_cast<const void*>(&FakeDelete));
    auto make = [](OpenPrivateChatFn fn) {
        return [fn](std::uintptr_t, test::Rng& r) {
            g_arenaUsed = 0;
            const std::uintptr_t self = PrepareDialog(r);
            const std::uint32_t player = r.Next32();
            const std::uint32_t waiting = (r.Next32() & 0xffffff00u) | r.Below(2);
            fn(self, nullptr, player, waiting);
            // The dialog's bytes, folded into EAX (compared by the kit).
            std::uint32_t hash = 0;
            for (const std::uint8_t byte : g_dialog) {
                hash = hash * 31 + byte;
            }
            return hash;
        };
    };
    const bool ok = kit::Compare(ctx, "OpenPrivateChat", cases, NoSetup, make(Original_LobbyDialog_OpenPrivateChat),
                                 make(ours));
    test::UnpatchJump(pc::kOperatorDelete);
    test::UnpatchJump(pc::kOperatorNew);
    test::UnpatchJump(pc::kSetText);
    return ok ? 0 : 1;
}

// Wrong: the "waiting" byte inverted.
std::uint32_t __fastcall WrongOpenPrivateChat(std::uintptr_t self, void* edx, std::uint32_t player,
                                              std::uint32_t waiting) {
    const std::uint32_t eax = LobbyDialog_OpenPrivateChat(self, edx, player, waiting);
    Field<std::uint8_t>(self, pc::kSlotWaiting) ^= 1;
    return eax;
}

}  // namespace

S3RE_TEST(LobbyOpenPrivateChat_MatchOriginal) {
    CompareOpenPrivateChat(ctx, &LobbyDialog_OpenPrivateChat, 3000);
}

S3RE_TEST(LobbyOpenPrivateChat_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareOpenPrivateChat(probe, &WrongOpenPrivateChat, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
