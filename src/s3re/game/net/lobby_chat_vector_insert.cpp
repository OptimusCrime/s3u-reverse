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
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"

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

using lobby::ChatMessage;  // LobbyClient::CChatMessage

namespace {

constexpr std::uintptr_t kBareResize = 0x0044e980;   // WCValVector<CChatMessage>::bare_resize

struct ChatVector {  // WCValOrderedVector<CChatMessage>
    watcom::VectorBase base;  // the step at +0x18
};
static_assert(sizeof(void*) != 4 || sizeof(ChatMessage) == 0x20);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);

ChatMessage* Entries(const watcom::VectorBase& v) {
    return static_cast<ChatMessage*>(v.data);
}

void EmptyHook(watcom::VectorBase& v) {
    watcom::ErrorHook(&v);
}

// The copy constructor as the vector code inlines it.
void CopyConstruct(ChatMessage* to, std::uint8_t allocator, const ChatMessage* from) {
    msvc6::ConstructKeepingVtableWordOnThrow(to, [&] { ::new (to) ChatMessage(*from, allocator); });
}

void Assign(ChatMessage* to, const ChatMessage* from) {
    to->unk04 = from->unk04;
    to->unk08 = from->unk08;
    msvc6::String_AssignSubstr(&to->text, nullptr, &from->text, 0, msvc6::detail::Npos());
    to->unk1c = from->unk1c;
}

}  // namespace

std::uint32_t __fastcall ChatMessageVector_InsertAt(watcom::VectorBase* self, void* edx, std::int32_t index,
                                                    const ChatMessage* value);

using ChatInsertAtFn = decltype(&ChatMessageVector_InsertAt);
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
                self,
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
            CopyConstruct(last, msvc6::AllocatorByteFrom(last), last - 1);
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

}  // namespace s3re::game
