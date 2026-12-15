// WCValOrderedVector<LobbyClient::CChatMessage>::insertAt (0x00458ad0, the
// Watcom template in Dirk\LobbyManager.cpp's unit; was
// LobbyClient::CChatMessage::CChatMessage_458ad0; r18-part3).
// thiscall (index, const CChatMessage* value) ret 8; 3 callers.
//
//   Elements of 0x20 bytes: vtable 0x657184, dwords +4 and +8, a string at
//   +0xc, a dword +0x1c. The index clamped to 0..length (each clamp calls
//   the empty hook 0x59f200). A full vector (length == capacity): the hook;
//   no step (+0x18) or a failing bare_resize 0x44e980(capacity + step) ->
//   EAX 0; else length clamped to the new capacity. At the end: the new
//   element copy-constructed from value (when its address is not null; the
//   string's allocator byte = the low byte of the clamped index, whose stack
//   slot it shares; _Tidy(false) 0x402170 + assign(x, 0, -1) 0x401d60).
//   Otherwise the last element copy-constructed into the slot after it
//   (allocator byte = the low byte of that slot's address, kept in the same
//   stack slot), elements length-2..index assigned one up (dwords, string
//   assign(x, 0, npos)), and value assigned to `index` (the string's inlined
//   operator=: the same as assign(x, 0, npos)). length and filled grow by
//   one. EAX = 1.

#include "game/call.h"
#include "game/vtables.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void NoOp();  // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyChatMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/lobby_record_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uintptr_t kEmptyHook = 0x0059f200;    // NoOp (the vector's error hook)
constexpr std::uintptr_t kBareResize = 0x0044e980;   // WCValVector<CChatMessage>::bare_resize

#pragma pack(push, 1)
struct ChatMessage {  // LobbyClient::CChatMessage
    std::uint32_t vtable;
    std::uint32_t unk04;
    std::uint32_t unk08;
    msvc6::String text;  // +0x0c
    std::uint32_t unk1c;
};
struct ChatVector {  // WCValOrderedVector<CChatMessage>
    watcom::VectorBase base;  // the step at +0x18
};
#pragma pack(pop)
static_assert(sizeof(ChatMessage) == 0x20);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);

ChatMessage* Entries(const watcom::VectorBase& v) {
    return reinterpret_cast<ChatMessage*>(static_cast<std::uintptr_t>(v.data));
}

void EmptyHook(watcom::VectorBase& v) {
    S3RE_CALL_AS(kEmptyHook, NoOp, Member0)(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&v)),
                                            nullptr);
}

// The copy constructor as the vector code inlines it.
void CopyConstruct(ChatMessage* to, std::uint8_t allocator, const ChatMessage* from) {
    to->unk04 = from->unk04;
    to->unk08 = from->unk08;
    to->text.allocator = allocator;
    msvc6::String_Tidy(&to->text, nullptr, 0);
    msvc6::String_AssignSubstr(&to->text, nullptr, &from->text, 0, 0xFFFFFFFFu);  // (a literal npos here)
    to->vtable = vtables::kCChatMessage;
    to->unk1c = from->unk1c;
}

void Assign(ChatMessage* to, const ChatMessage* from) {
    to->unk04 = from->unk04;
    to->unk08 = from->unk08;
    msvc6::String_AssignSubstr(&to->text, nullptr, &from->text, 0, msvc6::detail::Npos());
    to->unk1c = from->unk1c;
}

}  // namespace

using ChatInsertAtFn = std::uint32_t(__fastcall*)(watcom::VectorBase* self, void* edx, std::int32_t index,
                                                  const ChatMessage* value);

std::uint32_t __fastcall ChatMessageVector_InsertAt(watcom::VectorBase* self, void* edx, std::int32_t index,
                                                    const ChatMessage* value);

S3RE_HOOK(0x00458ad0, ChatMessageVector_InsertAt, ChatInsertAtFn, Original_ChatMessageVector_InsertAt,
          ChatMessageVector_InsertAt);

// Purpose: Inserts a copy of a lobby chat message into a vector of them
// (the lobby's chat lines), growing it when full.
std::uint32_t __fastcall ChatMessageVector_InsertAt(watcom::VectorBase* self, void*, std::int32_t index,
                                                    const ChatMessage* value) {
    if (index > static_cast<std::int32_t>(self->length)) {
        EmptyHook(*self);
        index = static_cast<std::int32_t>(self->length);
    } else if (index < 0) {
        EmptyHook(*self);
        index = 0;
    }
    if (self->length == self->capacity) {
        EmptyHook(*self);
        if (self->grow == 0) {
            return 0;
        }
        const std::uint32_t capacity = self->capacity + self->grow;
        if (S3RE_CALL(kBareResize, watcom::LobbyChatMessageVector_BareResize)(
                reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(
                    static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self)))),
                nullptr, capacity) == 0) {
            return 0;
        }
        if (self->length > capacity) {
            self->length = capacity;
        }
    }
    const auto length = static_cast<std::int32_t>(self->length);
    if (index == length) {
        ChatMessage* const slot = Entries(*self) + index;
        if (slot != nullptr) {
            CopyConstruct(slot, static_cast<std::uint8_t>(index), value);  // (index's stack slot)
        }
    } else {
        ChatMessage* const last = Entries(*self) + length;
        if (last != nullptr) {
            // (the allocator byte: the low byte of the slot's own address)
            CopyConstruct(last, static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(last)), last - 1);
        }
        for (std::int32_t k = length - 2; k >= index; --k) {
            Assign(&Entries(*self)[k + 1], &Entries(*self)[k]);
        }
        Assign(&Entries(*self)[index], value);
    }
    ++self->length;
    ++self->filled;
    return 1;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kBlock = 0x2000;   // the vector's block (room for 10 elements)
constexpr std::size_t kValue = 0x2200;   // the value
constexpr std::size_t kChars = 0x2400;   // character buffers (0x40 each, the count byte first)

// bare_resize: fails one time in four, else keeps the block (room enough).
std::uint32_t __fastcall ResizeStub(std::uint32_t self, void*, std::uint32_t size) {
    const std::uint32_t args[2] = {size, 0};
    const std::uint32_t h = kit::Record(static_cast<std::uint32_t>(kBareResize), self, args, 1, false);
    if (h % 4 == 0) {
        return 0;
    }
    reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(self))->capacity = size;
    return 1;
}

void PutString(test::Rng& r, std::uint8_t* b, std::size_t at, std::size_t chars) {
    kit::Put(b, at, r.Next32());  // allocator byte and padding
    if (r.Chance(1, 6)) {
        kit::Put(b, at + 4, 0);
        kit::Put(b, at + 8, 0);
        kit::Put(b, at + 12, 0);
        return;
    }
    const std::uint32_t len = 1 + r.Below(20);
    b[chars] = static_cast<std::uint8_t>(1 + r.Below(5));  // shared count: never freed here
    for (std::uint32_t c = 0; c < len; ++c) {
        b[chars + 1 + c] = static_cast<std::uint8_t>('a' + r.Below(26));
    }
    b[chars + 1 + len] = 0;
    kit::Link(b, at + 4, chars + 1);
    kit::Put(b, at + 8, len);
    kit::Put(b, at + 12, len + r.Below(4));
}

void Setup(test::Rng& r, std::uint8_t* b) {
    const std::uint32_t capacity = 1 + r.Below(6);
    const std::uint32_t length = r.Below(capacity + 1);
    kit::Link(b, kThis + 8, kBlock);
    kit::Put(b, kThis + 0xc, capacity);
    kit::Put(b, kThis + 0x10, length);
    kit::Put(b, kThis + 0x14, length);
    kit::Put(b, kThis + 0x18, r.Chance(1, 4) ? 0 : 1 + r.Below(3));
    for (std::uint32_t k = 0; k < 10; ++k) {
        PutString(r, b, kBlock + 0x20 * k + 0xc, kChars + 0x40 * k);
    }
    PutString(r, b, kValue + 0xc, kChars + 0x40 * 10);
}

int CompareAll(test::Context& ctx, ChatInsertAtFn ours, int cases) {
    const int before = ctx.failures();
    test::ScopedJump resize(kBareResize, reinterpret_cast<const void*>(&ResizeStub));
    const auto call = [](ChatInsertAtFn fn, std::uintptr_t base, test::Rng& r) {
        const std::int32_t index = r.Chance(1, 6) ? r.Range(-3, -1) : r.Range(0, 8);
        return fn(reinterpret_cast<watcom::VectorBase*>(base + kThis), nullptr, index,
                  reinterpret_cast<const ChatMessage*>(base + kValue));
    };
    kit::Compare(
        ctx, "ChatMessageVector_InsertAt", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) { return call(Original_ChatMessageVector_InsertAt, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); });
    return ctx.failures() - before;
}

// Wrong: the moved elements' last dword is not moved.
std::uint32_t __fastcall WrongMove(watcom::VectorBase* self, void* edx, std::int32_t index, const ChatMessage* value) {
    const std::uint32_t length = self->length;
    std::uint32_t saved = 0;
    const bool middle = index >= 0 && static_cast<std::uint32_t>(index) + 1 < length;
    if (middle) {
        saved = Entries(*self)[index + 1].unk1c;
    }
    const std::uint32_t result = ChatMessageVector_InsertAt(self, edx, index, value);
    if (middle && result != 0) {
        Entries(*self)[index + 1].unk1c = saved;
    }
    return result;
}

}  // namespace

S3RE_TEST(LobbyChatVectorInsert_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &ChatMessageVector_InsertAt, 3000), 0);
}

S3RE_TEST(LobbyChatVectorInsert_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongMove, 3000) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
