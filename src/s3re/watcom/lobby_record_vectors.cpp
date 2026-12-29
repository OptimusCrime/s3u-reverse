// Watcom vector members instantiated for the lobby screens' records (the
// code between Dirk\LobbyDialogs.cpp and Dirk\LobbyManager.cpp, and the
// lobby manager's own; lobbydialogs-r15). Layout in vector_base.h; each
// instantiation is its own copy of the template code, only the element
// size and the element functions differ. All thiscall unless noted; the
// library's empty error hook 0x59f200 calls are left out.
//
// Two instantiations of Dirk\netdialogs.cpp (wip/netdialogs-r16) use the
// same index fix: WCOrderedVectorBase<..> 0x00499700 (bare resize
// 0x463510) and WCValOrderedVector<GameChunkDescription> 0x00499840 (the
// 0x120-byte chunk descriptions, copied as plain dwords; its resize(1)
// inlined as for the 12-byte record).
//
// Element types (size, copy constructor):
//   LobbyClient::CPlayer       0x54   0x5da0a0
//   LobbyClient::CGroup        0x11c  0x5daa50 (operator= 0x5db590)
//   LobbyClient::CPrivateChat  0x17c  0x5dc660
//   LobbyClient::CChatMessage  0x20   inlined: +4, +8 copied, the string at
//                                     +0xc copy-constructed (allocator byte:
//                                     the low byte of the function's first
//                                     argument), +0x1c copied, vtable 0x657184
//   a 12-byte record           0xc    copied as three dwords (probably
//                                     LobbyClient::CStatusMessage)
//   a 0x18-byte record         0x18   two dwords and a string (0x44c7d0)
//
// Bare resize(n) ret 4 (0x0044d0d0 CPlayer, 0x0044d4e0 CGroup, 0x0044d9e0
//   CPrivateChat, 0x0044e980 CChatMessage): keep = min(filled, n) (signed);
//   n != 0: a block of n * size bytes (null: EAX 0, nothing changed), the
//   first `keep` elements copy-constructed into it (destination
//   null-checked); then each of the `filled` old elements destroyed through
//   its vtable slot 0 with 0, the old block freed; filled = keep, data =
//   the block, capacity = n. EAX = 1.
// resize(n) ret 4 (0x0044e340 String (bare 0x40a580), 0x0044e3a0,
//   0x0044e400, 0x0044e460, 0x0044e4c0): the bare resize; when it succeeds
//   and the length is above n, length = n. EAX: the bare resize's.
// Copy part (const vector& from) ret 4 (0x0044e4e0 CPlayer, 0x0044e5b0
//   CGroup, 0x0044e680 CPrivateChat, 0x0044e750 CChatMessage): +4, filled,
//   capacity from `from`; capacity > 0 (signed): a block of capacity * size
//   bytes, the `filled` elements copy-constructed (destination
//   null-checked); operator new failing: filled = capacity = 0; capacity <=
//   0: data = 0. EAX: filled after the loop, 0 when operator new failed, and
//   for capacity <= 0 from's +4 (0x44e4e0) or the capacity (the others).
// operator= (const vector& from) ret 4 (0x0044cf10 String (copy part
//   0x40a380), 0x0044e360, 0x0044e3c0, 0x0044e420, 0x0044e480): the copy
//   part, grow = from's, length = from's when there is a block, else 0. EAX
//   = the block pointer.
// Index fix (index) ret 4 (0x0044d200 CPlayer, 0x0044d600 CGroup,
//   0x0044db00 CPrivateChat, 0x0044ddb0 CChatMessage, 0x0044df60 the
//   12-byte record with its resize(1) inlined): the index operator[] uses;
//   0..length-1 stays; otherwise a non-empty vector clamps (below 0: 0, else
//   length - 1); an empty one: without capacity resize(1) (failure: 0; on
//   success length = 1 when above), then vtable slot 1 (0), length = 1, 0.
// insertAt(index, const T& value) ret 8 (0x0044e080 the 12-byte record,
//   0x004591f0 CGroup): index clamped to 0..length; a full vector grows by
//   +0x18 (0: EAX 0) as in the bare resize (length clamped to the new
//   capacity); then index == length: the value copied to the end (12-byte:
//   three dwords; CGroup: copy-constructed); else the last element
//   copied one further (copy-constructed), the ones from index to
//   length - 2 moved up from the back (12-byte: dwords; CGroup:
//   operator=), and the value stored at index; length++, filled++. EAX 1.
// base_find (value, unused, int* index) ret 0xc (0x0044e2a0, 12-byte): from
//   *index up to the length, the first element whose vtable slot 2
//   (equivalent(element, value)) is non-zero: *index = its index, EAX 1;
//   none: EAX 0.
// removeAt (index) ret 4 (0x004588d0 CGroup): empty: EAX 0. index clamped
//   to 0..length-1; elements index+1.. moved down (operator=); the last
//   element destroyed through vtable slot 0 (0); length--, filled--. EAX 1.
// find(value, CGroup& result) ret 8 (0x00458810, sorted CGroup vector): a
//   non-empty vector and vtable slot 3 (value, 1, &index): result =
//   element[index], EAX 1; else result = a default CGroup (constructed
//   0x5da750, assigned, destroyed 0x5dac50), EAX 0.
// insert(const CGroup& value) ret 4 (0x00458a20, sorted): index = 0, a
//   non-empty vector asks vtable slot 3 (value, 3, &index); then insertAt
//   (index, value) 0x4591f0. EAX: insertAt's.
// last() (T* result) ret 4 (0x0044c620, the 0x18-byte record): the index
//   fix with length - 1 (its resize(1) inlined: elements copied by
//   0x44c7d0, old ones destroyed by 0x44e320 with 0); result = that element
//   (+0, +4 copied, the string at +8 constructed empty with the result
//   pointer's low byte as allocator byte, then assign(x, 0, -1) 0x401d60).
//   EAX = result.
// 0x0044c7d0 (const T& other) ret 4: the 0x18-byte record's copy
//   constructor (allocator byte: the low byte of `other`). EAX = this.
// Equivalence functions (stdcall (a, b) ret 8): 0x0044ca80 *a == *b for
//   dwords; 0x0044c4c0 CGroup::operator== (0x5db570), 0x0044cc80
//   CPrivateChat::operator== (0x5dc840), both zero-extended from AL.
// 0x0044cd00 CFunctor1<Sender, Owner>::Invoke (sender) ret 4 (ui/functors.h),
//   one code for all instances: object = +4, method +8, adjust
//   +0xc, vbtable index +0x10: method(object + 4 + vbtable[index] + adjust,
//   arg). EAX: the method's.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/functors.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/screen_element_layout.h"
#include "watcom/vector_base.h"

#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h); the lobby records'
// members in net/lobby_player_records.cpp, lobby_group.cpp,
// lobby_private_chat.cpp and lobby_client_records.cpp.
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_Copy(game::lobby::Player* self, void* edx, const s3re::game::lobby::Player* other);
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_Construct(s3re::game::lobby::Group* self, void* edx);
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_Copy(game::lobby::Group* self, void* edx, const s3re::game::lobby::Group* other);
void __fastcall LobbyClient_CGroup_Destroy(s3re::game::lobby::Group* self, void* edx);
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_Assign(game::lobby::Group* self, void* edx, const s3re::game::lobby::Group* other);
std::uint32_t __fastcall LobbyClient_CGroup_Less(game::lobby::Group* self, void* edx, lobby::Group* other);
s3re::game::lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_Copy(game::lobby::PrivateChat* self, void* edx, const s3re::game::lobby::PrivateChat* other);
std::uint32_t __fastcall LobbyClient_CStatusMessage_Equal(s3re::game::lobby::StatusMessage* self, void* edx, const s3re::game::lobby::StatusMessage* other);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h; msvc6/deleting_destructors.cpp).
s3re::game::lobby::ImageDescription* __fastcall ScalarDeletingDestructor_44e320(s3re::game::lobby::ImageDescription* self, void* edx, std::uint32_t flags);
}  // namespace s3re::msvc6

namespace s3re::watcom {

// Our replacements called here (S3RE_CALL, game/call.h). They take their
// own types; the helpers below call them with dword types (S3RE_CALL_AS).
struct PtrVector;
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void* edx, std::uint32_t n);   // string_vector.cpp
void __fastcall StringVector_BaseCopy(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);  // string_vector.cpp
std::uint32_t __fastcall RunningSessionVector_BareResize(VectorBase* self, void* edx,
                                                         std::uint32_t n);  // running_session_vector.cpp
s3re::game::lobby::ImageDescription* __fastcall LobbyImageDescription_Copy(s3re::game::lobby::ImageDescription* self, void* edx, const s3re::game::lobby::ImageDescription* other);  // below
std::uint32_t __fastcall LobbyPlayerVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyGroupVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyPrivateChatVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyChatMessageVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyPlayerVector_CopyPart(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);
std::uint32_t __fastcall LobbyGroupVector_CopyPart(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);
std::uint32_t __fastcall LobbyPrivateChatVector_CopyPart(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);
std::uint32_t __fastcall LobbyChatMessageVector_CopyPart(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);
std::uint32_t __fastcall LobbyGroupVector_InsertAt(VectorBase* self, void* edx, std::uint32_t indexArg,
                                                   const s3re::game::lobby::Group* value);

namespace {

constexpr std::uintptr_t kPlayerCopy = 0x005da0a0;       // LobbyClient::CPlayer(const CPlayer&)
constexpr std::uintptr_t kGroupConstruct = 0x005da750;   // LobbyClient::CGroup()
constexpr std::uintptr_t kGroupCopy = 0x005daa50;        // LobbyClient::CGroup(const CGroup&)
constexpr std::uintptr_t kGroupDestroy = 0x005dac50;     // LobbyClient::~CGroup
constexpr std::uintptr_t kGroupAssign = 0x005db590;      // LobbyClient::CGroup::operator=
constexpr std::uintptr_t kGroupEquals = 0x005db570;      // LobbyClient::CGroup::operator==
constexpr std::uintptr_t kPrivateChatCopy = 0x005dc660;  // LobbyClient::CPrivateChat(const CPrivateChat&)
constexpr std::uintptr_t kStatusMessageEquals = 0x005dc840;  // LobbyClient::CStatusMessage::operator==
constexpr std::uintptr_t kStringBareResize = 0x0040a580;  // WCBareVectorBase<String>::resize
constexpr std::uintptr_t kNetDialogsVectorResize = 0x00463510;  // the bare resize of 0x499700
constexpr std::uintptr_t kStringCopyPart = 0x0040a380;    // the String vector's copy part
constexpr std::uintptr_t kImageDescriptionDestroy = 0x0044e320;  // the 0x18-byte record's deleting destructor
constexpr std::uintptr_t kImageDescriptionCopy = 0x0044c7d0;      // the 0x18-byte record's copy constructor (ours)
constexpr std::uintptr_t kPlayerVectorResize = 0x0044d0d0;
constexpr std::uintptr_t kGroupVectorResize = 0x0044d4e0;
constexpr std::uintptr_t kPrivateChatVectorResize = 0x0044d9e0;
constexpr std::uintptr_t kChatVectorResize = 0x0044e980;
constexpr std::uintptr_t kGroupInsertAt = 0x004591f0;

constexpr std::uint32_t kWholeString = 0xffffffffu;  // assign's n = -1 as 0x44c620 pushes it

constexpr std::uint32_t kFindIndex = 1;   // base_find_with_index's modes as the callers pass them
constexpr std::uint32_t kFindInsert = 3;

using game::lobby::ChatMessage;
using game::lobby::Group;
using game::lobby::ImageDescription;
using game::lobby::Player;
using game::lobby::PrivateChat;
using game::lobby::StatusMessage;

// A map or savegame's description (game::fileformats::SaveHeaderChunk), copied
// as plain dwords.
struct GameChunk {
    std::uint32_t dwords[0x120 / 4];
};

template <typename T>
T* ElementOf(const VectorBase* vector, std::int32_t index) {
    return static_cast<T*>(vector->data) + index;
}

// The inlined string copy constructor: the allocator byte (the 3 bytes
// after it untouched), empty fields, then assign(x, 0, npos).
void CopyConstructString(msvc6::String* to, const msvc6::String* from, std::uint8_t allocator) {
    to->allocator = allocator;
    to->ptr = nullptr;
    to->len = 0;
    to->res = 0;
    msvc6::String_AssignSubstr(to, nullptr, from, 0, msvc6::detail::Npos());
}

// The elements' copy constructors, their assignments and their destructors
// as the vectors use them. `allocator` is the leftover value an inlined
// string copy takes its allocator byte from.
void CopyConstruct(Player* to, const Player* from, std::uint8_t /*allocator*/) { to->Copy(from); }
void CopyConstruct(Group* to, const Group* from, std::uint8_t /*allocator*/) { to->Copy(from); }
void CopyConstruct(PrivateChat* to, const PrivateChat* from, std::uint8_t /*allocator*/) { to->Copy(from); }
void CopyConstruct(ChatMessage* to, const ChatMessage* from, std::uint8_t allocator) {
    msvc6::ConstructKeepingVtableWordOnThrow(
        to, [&] { ::new (to) ChatMessage(*from, allocator); });
}
void CopyConstruct(StatusMessage* to, const StatusMessage* from, std::uint8_t /*allocator*/) { *to = *from; }
void CopyConstruct(GameChunk* to, const GameChunk* from, std::uint8_t /*allocator*/) { *to = *from; }
void CopyConstruct(ImageDescription* to, const ImageDescription* from, std::uint8_t /*allocator*/) {
    S3RE_CALL(kImageDescriptionCopy, LobbyImageDescription_Copy)(to, nullptr, from);
}

void AssignElement(Group* to, const Group* from) { to->Assign(from); }
void AssignElement(StatusMessage* to, const StatusMessage* from) { *to = *from; }

template <typename T>
void DestroyElement(T* element) {  // Player, Group, PrivateChat, ChatMessage: slot 0, flags 0
    element->~T();
}
void DestroyElement(StatusMessage*) {}
void DestroyElement(GameChunk*) {}
void DestroyElement(ImageDescription* element) {
    S3RE_CALL(kImageDescriptionDestroy, msvc6::ScalarDeletingDestructor_44e320)(element, nullptr, 0);
}

// A new block of n elements with the first min(filled, n) copied into it;
// the old elements destroyed and the old block freed. 0 when operator new
// fails (nothing changed).
template <typename T>
std::uint32_t BareResize(VectorBase* self, std::uint32_t n, std::uint8_t allocator) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    T* block = nullptr;
    if (n != 0) {
        block = static_cast<T*>(msvc6::GameOperatorNew(n * sizeof(T)));
        if (block == nullptr) {
            return 0;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            CopyConstruct(block + i, ElementOf<T>(self, i), allocator);
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        DestroyElement(ElementOf<T>(self, i));
    }
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return 1;
}

void ClampLength(VectorBase* self, std::uint32_t capacity) {
    if (self->length > capacity) {
        self->length = capacity;
    }
}

template <typename ResizeFn>
std::uint32_t Resize(ResizeFn bareResize, VectorBase* self, std::uint32_t n) {
    const std::uint32_t result = bareResize(self, nullptr, n);
    if (result != 0) {
        ClampLength(self, n);
    }
    return result;
}

enum class EmptyCopyResult { FromUnk04, Capacity };

template <typename T>
std::uint32_t CopyPart(VectorBase* self, const VectorBase* from, EmptyCopyResult empty) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = 0;
        return empty == EmptyCopyResult::FromUnk04 ? from->unk04 : self->capacity;
    }
    self->data = msvc6::GameOperatorNew(self->capacity * sizeof(T));
    if (self->data == 0) {
        self->filled = 0;
        self->capacity = 0;
        return 0;
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        CopyConstruct(ElementOf<T>(self, i), ElementOf<T>(from, i), msvc6::AllocatorByteFrom(from));
    }
    return static_cast<std::uint32_t>(self->filled);
}

template <typename CopyPartFn>
void* Assign(CopyPartFn copyPart, VectorBase* self, const VectorBase* from) {
    copyPart(self, nullptr, from);
    self->grow = from->grow;
    self->length = self->data != nullptr ? from->length : 0;
    return self->data;
}

template <typename ResizeFn>
std::uint32_t FixIndexWith(ResizeFn bareResize, VectorBase* self, std::uint32_t index) {
    return CheckedIndex(self, static_cast<std::int32_t>(index), [&] { return bareResize(self, nullptr, 1); });
}

// The index fix with the bare resize inlined.
template <typename T>
std::uint32_t FixIndexInline(VectorBase* self, std::uint32_t index) {
    return CheckedIndex(self, static_cast<std::int32_t>(index), [&] { return BareResize<T>(self, 1, 0); });
}

// Inserts a copy of `value` at an index (clamped); a full vector grows by
// its growth step first. 0 when it can't grow.
template <typename T>
std::uint32_t InsertAt(VectorBase* self, std::int32_t index, const T* value) {
    if (index > static_cast<std::int32_t>(self->length)) {
        index = static_cast<std::int32_t>(self->length);
    } else if (index < 0) {
        index = 0;
    }
    if (self->length == self->capacity) {
        if (self->grow == 0) {
            return 0;
        }
        const std::uint32_t capacity = self->capacity + self->grow;
        if (BareResize<T>(self, capacity, 0) == 0) {
            return 0;
        }
        ClampLength(self, capacity);
    }
    const auto length = static_cast<std::int32_t>(self->length);
    T* const end = ElementOf<T>(self, length);
    if (index == length) {
        if (end != nullptr) {
            CopyConstruct(end, value, 0);
        }
    } else {
        if (end != nullptr) {
            CopyConstruct(end, end - 1, 0);
        }
        for (std::int32_t k = static_cast<std::int32_t>(self->length) - 2; k >= index; --k) {
            T* const from = ElementOf<T>(self, k);
            AssignElement(from + 1, from);
        }
        AssignElement(ElementOf<T>(self, index), value);
    }
    self->length += 1;
    self->filled += 1;
    return 1;
}

}  // namespace

using VectorFn1 = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t a);
using VectorFn2 = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t a, std::uint32_t b);
using VectorFn3 = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, const s3re::game::lobby::StatusMessage* a, std::uint32_t b,
                                             std::uint32_t c);
using EquivalentFn = std::uint32_t(__stdcall*)(std::uint32_t a, std::uint32_t b);

// --- bare resizes -----------------------------------------------------------

// Purpose: Resizes the block of a vector of lobby players (WCBareVectorBase<
// LobbyClient::CPlayer>::resize).
std::uint32_t __fastcall LobbyPlayerVector_BareResize(VectorBase* self, void*, std::uint32_t n) {
    return BareResize<Player>(self, n, 0);
}
// Purpose: Resizes the block of a vector of lobby groups (chat rooms).
std::uint32_t __fastcall LobbyGroupVector_BareResize(VectorBase* self, void*, std::uint32_t n) {
    return BareResize<Group>(self, n, 0);
}
// Purpose: Resizes the block of a vector of private chats.
std::uint32_t __fastcall LobbyPrivateChatVector_BareResize(VectorBase* self, void*, std::uint32_t n) {
    return BareResize<PrivateChat>(self, n, 0);
}
// Purpose: Resizes the block of a vector of chat messages.
std::uint32_t __fastcall LobbyChatMessageVector_BareResize(VectorBase* self, void*, std::uint32_t n) {
    return BareResize<ChatMessage>(self, n, static_cast<std::uint8_t>(n));  // (n's stack slot)
}

// --- resizes ----------------------------------------------------------------

// Purpose: Resizes a vector of strings (the lobby screens' text lists).
std::uint32_t __fastcall LobbyStringVector_Resize_44e340(VectorBase* self, void*, std::uint32_t n) {
    return Resize(S3RE_CALL(kStringBareResize, StringVector_Resize), self, n);
}
// Purpose: Resizes a vector of lobby players.
std::uint32_t __fastcall LobbyPlayerVector_Resize(VectorBase* self, void*, std::uint32_t n) {
    return Resize(S3RE_CALL(kPlayerVectorResize, LobbyPlayerVector_BareResize), self, n);
}
// Purpose: Resizes a vector of lobby groups.
std::uint32_t __fastcall LobbyGroupVector_Resize(VectorBase* self, void*, std::uint32_t n) {
    return Resize(S3RE_CALL(kGroupVectorResize, LobbyGroupVector_BareResize), self, n);
}
// Purpose: Resizes a vector of private chats.
std::uint32_t __fastcall LobbyPrivateChatVector_Resize(VectorBase* self, void*, std::uint32_t n) {
    return Resize(S3RE_CALL(kPrivateChatVectorResize, LobbyPrivateChatVector_BareResize), self, n);
}
// Purpose: Resizes a vector of chat messages.
std::uint32_t __fastcall LobbyChatMessageVector_Resize(VectorBase* self, void*, std::uint32_t n) {
    return Resize(S3RE_CALL(kChatVectorResize, LobbyChatMessageVector_BareResize), self, n);
}

// --- copy parts and assignments --------------------------------------------

// Purpose: Copies a vector of lobby players (the copy constructor's part).
std::uint32_t __fastcall LobbyPlayerVector_CopyPart(VectorBase* self, void*, const s3re::watcom::VectorBase* from) {
    return CopyPart<Player>(self, from, EmptyCopyResult::FromUnk04);
}
// Purpose: Copies a vector of lobby groups.
std::uint32_t __fastcall LobbyGroupVector_CopyPart(VectorBase* self, void*, const s3re::watcom::VectorBase* from) {
    return CopyPart<Group>(self, from, EmptyCopyResult::Capacity);
}
// Purpose: Copies a vector of private chats.
std::uint32_t __fastcall LobbyPrivateChatVector_CopyPart(VectorBase* self, void*, const s3re::watcom::VectorBase* from) {
    return CopyPart<PrivateChat>(self, from, EmptyCopyResult::Capacity);
}
// Purpose: Copies a vector of chat messages.
std::uint32_t __fastcall LobbyChatMessageVector_CopyPart(VectorBase* self, void*, const s3re::watcom::VectorBase* from) {
    return CopyPart<ChatMessage>(self, from, EmptyCopyResult::Capacity);
}

// Purpose: Assignment of a vector of strings (the logon dialog's server lists).
void* __fastcall LobbyStringVector_Assign_44cf10(VectorBase* self, void*, const s3re::watcom::VectorBase* from) {
    return Assign(S3RE_CALL(kStringCopyPart, StringVector_BaseCopy), self, from);
}
// Purpose: Assignment of a vector of lobby players.
void* __fastcall LobbyPlayerVector_Assign(VectorBase* self, void*, const s3re::watcom::VectorBase* from) {
    return Assign(S3RE_CALL(0x0044e4e0, LobbyPlayerVector_CopyPart), self, from);
}
// Purpose: Assignment of a vector of lobby groups.
void* __fastcall LobbyGroupVector_Assign(VectorBase* self, void*, const s3re::watcom::VectorBase* from) {
    return Assign(S3RE_CALL(0x0044e5b0, LobbyGroupVector_CopyPart), self, from);
}
// Purpose: Assignment of a vector of private chats.
void* __fastcall LobbyPrivateChatVector_Assign(VectorBase* self, void*, const s3re::watcom::VectorBase* from) {
    return Assign(S3RE_CALL(0x0044e680, LobbyPrivateChatVector_CopyPart), self, from);
}
// Purpose: Assignment of a vector of chat messages.
void* __fastcall LobbyChatMessageVector_Assign(VectorBase* self, void*, const s3re::watcom::VectorBase* from) {
    return Assign(S3RE_CALL(0x0044e750, LobbyChatMessageVector_CopyPart), self, from);
}

// --- index fixes ------------------------------------------------------------

// Purpose: Makes an index into a vector of lobby players valid (operator[]'s
// range check).
std::uint32_t __fastcall LobbyPlayerVector_FixIndex(VectorBase* self, void*, std::uint32_t index) {
    return FixIndexWith(S3RE_CALL(kPlayerVectorResize, LobbyPlayerVector_BareResize), self, index);
}
// Purpose: The same for a vector of lobby groups.
std::uint32_t __fastcall LobbyGroupVector_FixIndex(VectorBase* self, void*, std::uint32_t index) {
    return FixIndexWith(S3RE_CALL(kGroupVectorResize, LobbyGroupVector_BareResize), self, index);
}
// Purpose: The same for a vector of private chats.
std::uint32_t __fastcall LobbyPrivateChatVector_FixIndex(VectorBase* self, void*, std::uint32_t index) {
    return FixIndexWith(S3RE_CALL(kPrivateChatVectorResize, LobbyPrivateChatVector_BareResize), self, index);
}
// Purpose: The same for a vector of chat messages.
std::uint32_t __fastcall LobbyChatMessageVector_FixIndex(VectorBase* self, void*, std::uint32_t index) {
    return FixIndexWith(S3RE_CALL(kChatVectorResize, LobbyChatMessageVector_BareResize), self, index);
}
// Purpose: The same for a vector of 12-byte records (probably the lobby's
// status messages).
std::uint32_t __fastcall LobbyStatusMessageVector_FixIndex(VectorBase* self, void*, std::uint32_t index) {
    return FixIndexInline<StatusMessage>(self, index);
}

// Purpose: Clamps an index into a vector of the map chunk descriptions (the
// load and map selection dialogs' lists), making room for one when empty.
std::uint32_t __fastcall GameChunkVector_FixIndex(VectorBase* self, void*, std::uint32_t index) {
    return FixIndexInline<GameChunk>(self, index);
}

// Purpose: Clamps an index into an ordered vector of the netdialogs code,
// making room for one element when it is empty.
std::uint32_t __fastcall NetDialogsVector_FixIndex(VectorBase* self, void*, std::uint32_t index) {
    return FixIndexWith(S3RE_CALL(kNetDialogsVectorResize, RunningSessionVector_BareResize), self, index);
}

// --- insert, find, remove ---------------------------------------------------

// Purpose: Inserts a 12-byte record into a vector at an index (the lobby
// dialog's list of entries).
std::uint32_t __fastcall LobbyStatusMessageVector_InsertAt(VectorBase* self, void*, std::uint32_t indexArg, const s3re::game::lobby::StatusMessage* value) {
    return InsertAt(self, static_cast<std::int32_t>(indexArg), value);
}

// Purpose: Inserts a lobby group into a vector at an index.
std::uint32_t __fastcall LobbyGroupVector_InsertAt(VectorBase* self, void*, std::uint32_t indexArg, const s3re::game::lobby::Group* value) {
    return InsertAt(self, static_cast<std::int32_t>(indexArg), value);
}

// Purpose: Searches a vector of 12-byte records for an equivalent one from a
// start index (a vtable slot of the vector).
std::uint32_t __fastcall LobbyStatusMessageVector_Find(VectorBase* self, void*, const s3re::game::lobby::StatusMessage* value, std::uint32_t /*unused*/,
                                             std::int32_t* index) {
    for (std::int32_t i = *index; i < static_cast<std::int32_t>(self->length); ++i) {
        if (self->Virtual().Equals(ElementOf<StatusMessage>(self, i), value) != 0) {
            *index = i;
            return 1;
        }
    }
    return 0;
}

// Purpose: Removes the lobby group at an index from a vector.
std::uint32_t __fastcall LobbyGroupVector_RemoveAt(VectorBase* self, void*, std::uint32_t indexArg) {
    if (self->length == 0) {
        return 0;
    }
    std::int32_t index = static_cast<std::int32_t>(indexArg);
    const std::int32_t last = static_cast<std::int32_t>(self->length - 1);
    if (index < 0) {
        index = 0;
    } else if (index > last) {
        index = last;
    }
    for (std::int32_t k = index; k < static_cast<std::int32_t>(self->length - 1); ++k) {
        Group* const to = ElementOf<Group>(self, k);
        AssignElement(to, to + 1);
    }
    DestroyElement(ElementOf<Group>(self, static_cast<std::int32_t>(self->length - 1)));
    self->length -= 1;
    self->filled -= 1;
    return 1;
}

// Purpose: Looks a lobby group up in a sorted vector and copies it out (a
// default group when it isn't there).
std::uint32_t __fastcall LobbyGroupVector_Find(VectorBase* self, void*, const s3re::game::lobby::Group* value, s3re::game::lobby::Group* result) {
    auto* const out = result;
    std::int32_t index = 0;
    if (self->length != 0 && self->Virtual().Find(value, kFindIndex, &index) != 0) {
        AssignElement(out, ElementOf<Group>(self, index));
        return 1;
    }
    msvc6::ObjectBytes<Group> none;
    none->Construct();
    S3RE_TRY {
        AssignElement(out, none.get());
    } S3RE_FINALLY {
        none->Destroy();
    } S3RE_END;
    return 0;
}

// Purpose: Inserts a lobby group into a sorted vector at its place.
std::uint32_t __fastcall LobbyGroupVector_Insert(VectorBase* self, void*, const s3re::game::lobby::Group* value) {
    std::int32_t index = 0;
    if (self->length != 0) {
        self->Virtual().Find(value, kFindInsert, &index);
    }
    return S3RE_CALL(kGroupInsertAt, LobbyGroupVector_InsertAt)(self, nullptr, static_cast<std::uint32_t>(index), value);
}

// --- the image descriptions ---------------------------------------------------

// Purpose: Copy constructor of an image description (the lobby's banner:
// its id, its version and its file's name).
s3re::game::lobby::ImageDescription* __fastcall LobbyImageDescription_Copy(s3re::game::lobby::ImageDescription* self, void*, const s3re::game::lobby::ImageDescription* other) {
    ImageDescription* const to = self;
    const auto* const from = other;
    to->id = from->id;
    to->second = from->second;
    CopyConstructString(&to->name, &from->name, msvc6::AllocatorByteFrom(other));
    return self;
}

// Purpose: Returns a copy of the last image description of a vector (the
// banner the lobby dialog shows).
ImageDescription* __fastcall LobbyImageDescriptionVector_Last(VectorBase* self, void*, ImageDescription* result) {
    const std::uint32_t index = FixIndexInline<ImageDescription>(self, self->length - 1);
    const auto* const element = ElementOf<const ImageDescription>(self, static_cast<std::int32_t>(index));
    result->id = element->id;
    result->second = element->second;
    result->name.allocator = msvc6::AllocatorByteFrom(result);
    result->name.ptr = nullptr;
    result->name.len = 0;
    result->name.res = 0;
    result->name.AssignSubstr(&element->name, 0, kWholeString);
    return result;
}

// --- equivalence functions and the functor ----------------------------------

// Purpose: Compares two dwords (a sorted vector's equivalence function).
std::uint32_t __stdcall LobbyDwordEquivalent(const std::uint32_t* a, const std::uint32_t* b) {
    return *a == *b ? 1 : 0;
}
// Purpose: Orders two lobby groups or players by their id (the sorted
// vectors' less-than function).
std::uint32_t __stdcall LobbyGroupLess(s3re::game::lobby::Group* a, s3re::game::lobby::Group* b) {
    return a->Less(b) & 0xff;
}
// Purpose: Compares two status messages (a vector's equivalence function).
std::uint32_t __stdcall LobbyStatusMessageEquivalent(s3re::game::lobby::StatusMessage* a, const s3re::game::lobby::StatusMessage* b) {
    return S3RE_CALL(kStatusMessageEquals, game::LobbyClient_CStatusMessage_Equal)(a, nullptr, b) & 0xff;
}

// The instances share this code; one stands for all.
using LobbyFunctor = game::ui::CFunctor1<game::ui::CScreenElement*, game::CLobbyDialog>;

// Purpose: Calls a member function bound to an object (a one-argument
// callback of the lobby screens).
std::uint32_t __fastcall LobbyCFunctor1_Invoke(
    game::ui::CFunctor1<game::ui::CScreenElement*, game::CLobbyDialog>* self, void*, game::ui::CScreenElement* sender) {
    return self->CFunctor1::Invoke(sender);
}

S3RE_HOOK(0x0044d0d0, LobbyPlayerVector_BareResize, decltype(&LobbyPlayerVector_BareResize), Original_LobbyPlayerVector_BareResize, LobbyPlayerVector_BareResize);
S3RE_HOOK(0x0044d4e0, LobbyGroupVector_BareResize, decltype(&LobbyGroupVector_BareResize), Original_LobbyGroupVector_BareResize, LobbyGroupVector_BareResize);
S3RE_HOOK(0x0044d9e0, LobbyPrivateChatVector_BareResize, decltype(&LobbyPrivateChatVector_BareResize), Original_LobbyPrivateChatVector_BareResize,
          LobbyPrivateChatVector_BareResize);
S3RE_HOOK(0x0044e980, LobbyChatMessageVector_BareResize, decltype(&LobbyChatMessageVector_BareResize), Original_LobbyChatMessageVector_BareResize,
          LobbyChatMessageVector_BareResize);
S3RE_HOOK(0x0044e340, LobbyStringVector_Resize_44e340, decltype(&LobbyStringVector_Resize_44e340), Original_LobbyStringVector_Resize_44e340,
          LobbyStringVector_Resize_44e340);
S3RE_HOOK(0x0044e3a0, LobbyPlayerVector_Resize, decltype(&LobbyPlayerVector_Resize), Original_LobbyPlayerVector_Resize, LobbyPlayerVector_Resize);
S3RE_HOOK(0x0044e400, LobbyGroupVector_Resize, decltype(&LobbyGroupVector_Resize), Original_LobbyGroupVector_Resize, LobbyGroupVector_Resize);
S3RE_HOOK(0x0044e460, LobbyPrivateChatVector_Resize, decltype(&LobbyPrivateChatVector_Resize), Original_LobbyPrivateChatVector_Resize, LobbyPrivateChatVector_Resize);
S3RE_HOOK(0x0044e4c0, LobbyChatMessageVector_Resize, decltype(&LobbyChatMessageVector_Resize), Original_LobbyChatMessageVector_Resize, LobbyChatMessageVector_Resize);
S3RE_HOOK(0x0044e4e0, LobbyPlayerVector_CopyPart, decltype(&LobbyPlayerVector_CopyPart), Original_LobbyPlayerVector_CopyPart, LobbyPlayerVector_CopyPart);
S3RE_HOOK(0x0044e5b0, LobbyGroupVector_CopyPart, decltype(&LobbyGroupVector_CopyPart), Original_LobbyGroupVector_CopyPart, LobbyGroupVector_CopyPart);
S3RE_HOOK(0x0044e680, LobbyPrivateChatVector_CopyPart, decltype(&LobbyPrivateChatVector_CopyPart), Original_LobbyPrivateChatVector_CopyPart,
          LobbyPrivateChatVector_CopyPart);
S3RE_HOOK(0x0044e750, LobbyChatMessageVector_CopyPart, decltype(&LobbyChatMessageVector_CopyPart), Original_LobbyChatMessageVector_CopyPart,
          LobbyChatMessageVector_CopyPart);
S3RE_HOOK(0x0044cf10, LobbyStringVector_Assign_44cf10, decltype(&LobbyStringVector_Assign_44cf10), Original_LobbyStringVector_Assign_44cf10,
          LobbyStringVector_Assign_44cf10);
S3RE_HOOK(0x0044e360, LobbyPlayerVector_Assign, decltype(&LobbyPlayerVector_Assign), Original_LobbyPlayerVector_Assign, LobbyPlayerVector_Assign);
S3RE_HOOK(0x0044e3c0, LobbyGroupVector_Assign, decltype(&LobbyGroupVector_Assign), Original_LobbyGroupVector_Assign, LobbyGroupVector_Assign);
S3RE_HOOK(0x0044e420, LobbyPrivateChatVector_Assign, decltype(&LobbyPrivateChatVector_Assign), Original_LobbyPrivateChatVector_Assign, LobbyPrivateChatVector_Assign);
S3RE_HOOK(0x0044e480, LobbyChatMessageVector_Assign, decltype(&LobbyChatMessageVector_Assign), Original_LobbyChatMessageVector_Assign, LobbyChatMessageVector_Assign);
S3RE_HOOK(0x0044d200, LobbyPlayerVector_FixIndex, decltype(&LobbyPlayerVector_FixIndex), Original_LobbyPlayerVector_FixIndex, LobbyPlayerVector_FixIndex);
S3RE_HOOK(0x0044d600, LobbyGroupVector_FixIndex, decltype(&LobbyGroupVector_FixIndex), Original_LobbyGroupVector_FixIndex, LobbyGroupVector_FixIndex);
S3RE_HOOK(0x0044db00, LobbyPrivateChatVector_FixIndex, decltype(&LobbyPrivateChatVector_FixIndex), Original_LobbyPrivateChatVector_FixIndex,
          LobbyPrivateChatVector_FixIndex);
S3RE_HOOK(0x0044ddb0, LobbyChatMessageVector_FixIndex, decltype(&LobbyChatMessageVector_FixIndex), Original_LobbyChatMessageVector_FixIndex,
          LobbyChatMessageVector_FixIndex);
S3RE_HOOK(0x0044df60, LobbyStatusMessageVector_FixIndex, decltype(&LobbyStatusMessageVector_FixIndex), Original_LobbyStatusMessageVector_FixIndex, LobbyStatusMessageVector_FixIndex);
S3RE_HOOK(0x00499840, GameChunkVector_FixIndex, decltype(&GameChunkVector_FixIndex), Original_GameChunkVector_FixIndex, GameChunkVector_FixIndex);
S3RE_HOOK(0x00499700, NetDialogsVector_FixIndex, decltype(&NetDialogsVector_FixIndex), Original_NetDialogsVector_FixIndex, NetDialogsVector_FixIndex);
S3RE_HOOK(0x0044e080, LobbyStatusMessageVector_InsertAt, decltype(&LobbyStatusMessageVector_InsertAt), Original_LobbyStatusMessageVector_InsertAt, LobbyStatusMessageVector_InsertAt);
S3RE_HOOK(0x004591f0, LobbyGroupVector_InsertAt, decltype(&LobbyGroupVector_InsertAt), Original_LobbyGroupVector_InsertAt, LobbyGroupVector_InsertAt);
S3RE_HOOK(0x0044e2a0, LobbyStatusMessageVector_Find, decltype(&LobbyStatusMessageVector_Find), Original_LobbyStatusMessageVector_Find, LobbyStatusMessageVector_Find);
S3RE_HOOK(0x004588d0, LobbyGroupVector_RemoveAt, decltype(&LobbyGroupVector_RemoveAt), Original_LobbyGroupVector_RemoveAt, LobbyGroupVector_RemoveAt);
S3RE_HOOK(0x00458810, LobbyGroupVector_Find, decltype(&LobbyGroupVector_Find), Original_LobbyGroupVector_Find, LobbyGroupVector_Find);
S3RE_HOOK(0x00458a20, LobbyGroupVector_Insert, decltype(&LobbyGroupVector_Insert), Original_LobbyGroupVector_Insert, LobbyGroupVector_Insert);
S3RE_HOOK(0x0044c7d0, LobbyImageDescription_Copy, decltype(&LobbyImageDescription_Copy), Original_LobbyImageDescription_Copy, LobbyImageDescription_Copy);
S3RE_HOOK(0x0044c620, LobbyImageDescriptionVector_Last, decltype(&LobbyImageDescriptionVector_Last), Original_LobbyImageDescriptionVector_Last, LobbyImageDescriptionVector_Last);
S3RE_HOOK(0x0044ca80, LobbyDwordEquivalent, decltype(&LobbyDwordEquivalent), Original_LobbyDwordEquivalent, LobbyDwordEquivalent);
S3RE_HOOK(0x0044c4c0, LobbyGroupLess, decltype(&LobbyGroupLess), Original_LobbyGroupLess, LobbyGroupLess);
S3RE_HOOK(0x0044cc80, LobbyStatusMessageEquivalent, decltype(&LobbyStatusMessageEquivalent), Original_LobbyStatusMessageEquivalent, LobbyStatusMessageEquivalent);
using RecordFn = decltype(&LobbyCFunctor1_Invoke);
S3RE_HOOK(0x0044cd00, LobbyCFunctor1_Invoke, RecordFn, Original_LobbyCFunctor1_Invoke, LobbyCFunctor1_Invoke);

}  // namespace s3re::watcom
