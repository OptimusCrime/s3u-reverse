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
// 0x0044cd00 a CFunctor1 call (arg) ret 4: object = +4, method +8, adjust
//   +0xc, vbtable index +0x10: method(object + 4 + vbtable[index] + adjust,
//   arg). EAX: the method's.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/element_virtuals.h"
#include "game/ui/screen_element_layout.h"
#include "watcom/vector_base.h"

#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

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
std::uint32_t __fastcall LobbyClient_CStatusMessage_Equal(s3re::game::lobby::StatusMessage* self, void* edx, std::uint32_t other);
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

using ResizeFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t n);
using CopyPartFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, const VectorBase* from);

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
template <typename T>
T* PointerTo(std::uint32_t address) {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(address));
}
template <typename T>
T* ElementOf(const VectorBase* vector, std::int32_t index) {
    return static_cast<T*>(vector->data) + index;
}

// The inlined string copy constructor: the allocator byte (the 3 bytes
// after it untouched), empty fields, then assign(x, 0, npos).
void CopyConstructString(msvc6::String* to, const msvc6::String* from, std::uint32_t allocator) {
    to->allocator = static_cast<std::uint8_t>(allocator);
    to->ptr = nullptr;
    to->len = 0;
    to->res = 0;
    msvc6::String_AssignSubstr(to, nullptr, from, 0, msvc6::detail::Npos());
}

// The elements' copy constructors, their assignments and their destructors
// as the vectors use them. `allocator` is the leftover value an inlined
// string copy takes its allocator byte from.
void CopyConstruct(Player* to, const Player* from, std::uint32_t /*allocator*/) { to->Copy(from); }
void CopyConstruct(Group* to, const Group* from, std::uint32_t /*allocator*/) { to->Copy(from); }
void CopyConstruct(PrivateChat* to, const PrivateChat* from, std::uint32_t /*allocator*/) { to->Copy(from); }
void CopyConstruct(ChatMessage* to, const ChatMessage* from, std::uint32_t allocator) {
    to->unk04 = from->unk04;
    to->unk08 = from->unk08;
    CopyConstructString(&to->text, &from->text, allocator);
    to->unk1c = from->unk1c;
    to->vtable = game::vtables::kCChatMessage;
}
void CopyConstruct(StatusMessage* to, const StatusMessage* from, std::uint32_t /*allocator*/) { *to = *from; }
void CopyConstruct(GameChunk* to, const GameChunk* from, std::uint32_t /*allocator*/) { *to = *from; }
void CopyConstruct(ImageDescription* to, const ImageDescription* from, std::uint32_t /*allocator*/) {
    S3RE_CALL(kImageDescriptionCopy, LobbyImageDescription_Copy)(to, nullptr, from);
}

void AssignElement(Group* to, const Group* from) { to->Assign(from); }
void AssignElement(StatusMessage* to, const StatusMessage* from) { *to = *from; }

struct ElementVirtuals {
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;
};
template <typename T>
void DestroyElement(T* element) {  // Player, Group, PrivateChat, ChatMessage
    reinterpret_cast<ElementVirtuals*>(element)->DeletingDestructor(0);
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
std::uint32_t BareResize(VectorBase* self, std::uint32_t n, std::uint32_t allocator) {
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
        CopyConstruct(ElementOf<T>(self, i), ElementOf<T>(from, i), Word(from));
    }
    return static_cast<std::uint32_t>(self->filled);
}

void* Assign(CopyPartFn copyPart, VectorBase* self, const VectorBase* from) {
    copyPart(self, nullptr, from);
    self->grow = from->grow;
    self->length = self->data != nullptr ? from->length : 0;
    return self->data;
}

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
    return BareResize<ChatMessage>(self, n, n);
}

// --- resizes ----------------------------------------------------------------

// Purpose: Resizes a vector of strings (the lobby screens' text lists).
std::uint32_t __fastcall LobbyStringVector_Resize_44e340(VectorBase* self, void*, std::uint32_t n) {
    return Resize(S3RE_CALL_AS(kStringBareResize, StringVector_Resize, ResizeFn), self, n);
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
    return Assign(S3RE_CALL_AS(kStringCopyPart, StringVector_BaseCopy, CopyPartFn), self, from);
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
                                             std::uint32_t indexOut) {
    auto* const index = PointerTo<std::int32_t>(indexOut);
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
    __try {
        AssignElement(out, none.get());
    } __finally {
        none->Destroy();
    }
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
    CopyConstructString(&to->name, &from->name, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(other)));
    return self;
}

// Purpose: Returns a copy of the last image description of a vector (the
// banner the lobby dialog shows).
std::uint32_t __fastcall LobbyImageDescriptionVector_Last(VectorBase* self, void*, std::uint32_t result) {
    const std::uint32_t index = FixIndexInline<ImageDescription>(self, self->length - 1);
    const auto* const element = ElementOf<const ImageDescription>(self, static_cast<std::int32_t>(index));
    auto* const out = PointerTo<ImageDescription>(result);
    out->id = element->id;
    out->second = element->second;
    out->name.allocator = static_cast<std::uint8_t>(result);
    out->name.ptr = nullptr;
    out->name.len = 0;
    out->name.res = 0;
    out->name.AssignSubstr(&element->name, 0, kWholeString);
    return result;
}

// --- equivalence functions and the functor ----------------------------------

// Purpose: Compares two dwords (a sorted vector's equivalence function).
std::uint32_t __stdcall LobbyDwordEquivalent(std::uint32_t a, std::uint32_t b) {
    return *PointerTo<const std::uint32_t>(a) == *PointerTo<const std::uint32_t>(b) ? 1 : 0;
}
// Purpose: Orders two lobby groups or players by their id (the sorted
// vectors' less-than function).
std::uint32_t __stdcall LobbyGroupLess(std::uint32_t a, std::uint32_t b) {
    return PointerTo<Group>(a)->Less(PointerTo<Group>(b)) & 0xff;
}
// Purpose: Compares two status messages (a vector's equivalence function).
std::uint32_t __stdcall LobbyStatusMessageEquivalent(std::uint32_t a, std::uint32_t b) {
    return S3RE_CALL(kStatusMessageEquals, game::LobbyClient_CStatusMessage_Equal)(PointerTo<StatusMessage>(a), nullptr, b) & 0xff;
}

// Purpose: Calls a member function bound to an object (a one-argument
// callback of the lobby screens).
std::uint32_t __fastcall LobbyCFunctor1_Invoke(const game::ui::CFunctor* self, void*, std::uint32_t argument) {
    // The object's vbtable pointer; the offsets in the table count from it
    // (base_index is a byte offset here).
    const std::int32_t* const* const vbptr = &self->owner->vbptr;
    const auto* const vbtable = reinterpret_cast<const std::uint8_t*>(*vbptr);
    const std::int32_t baseOffset = *reinterpret_cast<const std::int32_t*>(vbtable + self->base_index);
    using Handler = std::uint32_t(__fastcall*)(std::uintptr_t object, void* edx, std::uint32_t argument);
    return reinterpret_cast<Handler>(self->handler)(
        reinterpret_cast<std::uintptr_t>(vbptr) + baseOffset + self->this_delta, nullptr, argument);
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


#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): everything lives in the kit's buffer.
// The vector at kThis, a second one ("from") at kFrom; their blocks at
// kSelfBlock / kFromBlock with up to 5 elements whose vtables (and the
// vectors') are a table of recording stubs (slots 0 and 1: 1 argument, 2: 2,
// 3: 3; the slots and the group's construct / assign / destroy record no
// pointees: they get stack addresses). Element strings (chat messages, the
// 0x18-byte records) are valid: empty, or a buffer in the kit's buffer with a
// random reference count. Element functions and the bare resizes are
// recording stubs; operator new is a bump allocator in the buffer (failing
// in about one call in five), operator delete a recorder. Compared: EAX, the
// calls, the whole buffer.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kPlayerSize = 0x54;
constexpr std::uint32_t kGroupSize = 0x11c;
constexpr std::uint32_t kPrivateChatSize = 0x17c;
constexpr std::uint32_t kChatSize = 0x20;
constexpr std::uint32_t kRecord12Size = 0xc;
constexpr std::uint32_t kRecord18Size = 0x18;
constexpr std::uint32_t kGameChunkSize = sizeof(GameChunk);
constexpr std::uint32_t kSlotDestroy = 0;
constexpr std::uint32_t kSlotLengthChanged = 1;
constexpr std::uint32_t kSlotEquivalent = 2;
constexpr std::uint32_t kSlotFindWithIndex = 3;

namespace kit = game::ui::kit;
using kit::kThis;

constexpr std::size_t kFrom = 0x1900;
constexpr std::size_t kResult = 0x1a00;
constexpr std::size_t kIndexCell = 0x1a40;
constexpr std::size_t kFunctorObject = 0x1a80;
constexpr std::size_t kSelfBlock = 0x100;
constexpr std::size_t kFromBlock = 0x900;
constexpr std::size_t kStrings = 0x1100;  // 24 string buffers of 0x40 bytes
constexpr std::uint32_t kHeap = 0x2000;   // the bump allocator's area
constexpr std::uint32_t kHeapEnd = 0x3a00;
constexpr std::size_t kVtable = 0x3b00;  // the elements' and vectors' table
constexpr std::uint32_t kSlotId = 0xc0000000u;  // callee id of slot s: kSlotId + 4 * s

std::uint32_t g_next = kHeap;
std::uint32_t g_stringSlot = 0;

std::uint32_t Hash(const kit::Call& call) {
    std::uint32_t hash = 0x9e3779b9u ^ call.callee;
    hash = hash * 31 + call.self;
    for (std::uint32_t i = 0; i < call.count && i < 8; ++i) {
        hash = hash * 31 + call.args[i];
    }
    return hash ^ (hash >> 15);
}

bool IsResize(std::uint32_t callee) {
    return callee == kPlayerVectorResize || callee == kGroupVectorResize || callee == kPrivateChatVectorResize ||
           callee == kChatVectorResize || callee == kStringBareResize || callee == kNetDialogsVectorResize;
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    const std::uint32_t hash = Hash(call);
    if (call.callee == msvc6::kOperatorNew) {
        const std::uint32_t size = raw[0];
        // Only the first allocation of a run (the vector's block) fails;
        // the strings' allocations always work.
        if ((g_next == kHeap && hash % 5 == 0) || size > kHeapEnd - g_next) {
            return 0;
        }
        const std::uint32_t at = g_next;
        g_next += (size + 15) & ~15u;
        return static_cast<std::uint32_t>(kit::Current().base + at);
    }
    if (IsResize(call.callee)) {
        return (hash >> 8) % 3 != 0 ? 1 : 0;
    }
    if (call.callee == kSlotId + 4 * kSlotFindWithIndex) {
        *reinterpret_cast<std::int32_t*>(static_cast<std::uintptr_t>(raw[2])) = static_cast<std::int32_t>(hash % 3);
        return (hash >> 4) & 1;
    }
    if (call.callee == kSlotId + 4 * kSlotEquivalent) {
        return (hash >> 4) % 4 == 0 ? 1 : 0;
    }
    return hash;
}

template <std::uint32_t Id, std::size_t... I>
std::uint32_t __fastcall QuietStub(std::uint32_t self, void*, kit::Dword<I>... args) {
    const std::uint32_t values[sizeof...(I) + 1] = {args..., 0};
    return kit::Record(Id, self, values, sizeof...(I), false);
}
template <std::uint32_t Id, std::size_t... I>
const void* QuietStubFor(std::index_sequence<I...>) {
    return reinterpret_cast<const void*>(&QuietStub<Id, I...>);
}

// The group's constructor / assignment / destructor without pointees
// (restored by the destructor).
class QuietGroupStubs {
public:
    QuietGroupStubs() {
        test::PatchJump(kGroupConstruct, QuietStubFor<kGroupConstruct>(std::make_index_sequence<0>{}));
        test::PatchJump(kGroupAssign, QuietStubFor<kGroupAssign>(std::make_index_sequence<1>{}));
        test::PatchJump(kGroupDestroy, QuietStubFor<kGroupDestroy>(std::make_index_sequence<0>{}));
    }
    ~QuietGroupStubs() {
        test::UnpatchJump(kGroupDestroy);
        test::UnpatchJump(kGroupAssign);
        test::UnpatchJump(kGroupConstruct);
    }
    QuietGroupStubs(const QuietGroupStubs&) = delete;
    QuietGroupStubs& operator=(const QuietGroupStubs&) = delete;
};

void WriteVtable(std::uint8_t* b) {
    kit::Put(b, kVtable + 0, Word(QuietStubFor<kSlotId + 0>(std::make_index_sequence<1>{})));
    kit::Put(b, kVtable + 4, Word(QuietStubFor<kSlotId + 4>(std::make_index_sequence<1>{})));
    kit::Put(b, kVtable + 8, Word(QuietStubFor<kSlotId + 8>(std::make_index_sequence<2>{})));
    kit::Put(b, kVtable + 12, Word(QuietStubFor<kSlotId + 12>(std::make_index_sequence<3>{})));
}

// A valid string at `offset`: empty, or a buffer with a random count.
void MakeString(test::Rng& r, std::uint8_t* b, std::size_t offset) {
    if (r.Chance(1, 4) || g_stringSlot >= 24) {
        kit::Put(b, offset + 4, 0);
        kit::Put(b, offset + 8, 0);
        kit::Put(b, offset + 12, r.Below(3));
        return;
    }
    const std::size_t text = kStrings + 0x40 * g_stringSlot++ + 1;
    const std::uint32_t length = r.Below(0x30);
    const std::uint8_t counts[] = {0, 1, 2, 0xfd, 0xfe, 0xff};
    b[text - 1] = counts[r.Below(6)];
    for (std::uint32_t k = 0; k < length; ++k) {
        b[text + k] = static_cast<std::uint8_t>('a' + r.Below(26));
    }
    b[text + length] = 0;
    kit::Link(b, offset + 4, text);
    kit::Put(b, offset + 8, length);
    kit::Put(b, offset + 12, length + r.Below(4));
}

enum class Elements { Plain, Virtual, Chat, Record18 };

bool g_wild = true;  // random lengths and capacities (else consistent vectors)

void FillElements(test::Rng& r, std::uint8_t* b, std::size_t block, std::uint32_t size, Elements elements);

// A vector at `at` with its block at `block` (5 elements of `size`).
void MakeVector(test::Rng& r, std::uint8_t* b, std::size_t at, std::size_t block, std::uint32_t size,
                Elements elements) {
    kit::Link(b, at, kVtable);
    const bool noBlock = r.Chance(1, 8);
    if (!g_wild) {
        // Consistent: no block -> all 0; length <= capacity <= 5.
        const std::uint32_t capacity = noBlock ? 0 : r.Range(0, 5);
        kit::Put(b, at + 8, 0);
        if (!noBlock) {
            kit::Link(b, at + 8, block);
        }
        kit::Put(b, at + 0xc, capacity);
        kit::Put(b, at + 0x10, static_cast<std::uint32_t>(r.Range(noBlock ? -1 : -1, static_cast<std::int32_t>(capacity))));
        kit::Put(b, at + 0x14, r.Below(capacity + 1));
        kit::Put(b, at + 0x18, r.Below(3));
        FillElements(r, b, block, size, elements);
        return;
    }
    if (noBlock) {
        kit::Put(b, at + 8, 0);
    } else {
        kit::Link(b, at + 8, block);
    }
    const std::uint32_t capacity = r.Chance(1, 4)   ? 0
                                   : r.Chance(1, 8) ? static_cast<std::uint32_t>(r.Range(-2, -1))
                                                    : static_cast<std::uint32_t>(r.Range(1, 5));
    kit::Put(b, at + 0xc, capacity);
    kit::Put(b, at + 0x10,
             noBlock ? static_cast<std::uint32_t>(r.Range(-1, 0)) : static_cast<std::uint32_t>(r.Range(-1, 5)));
    kit::Put(b, at + 0x14, r.Chance(1, 10) ? r.Next32() : r.Below(6));
    kit::Put(b, at + 0x18, r.Below(3));
    FillElements(r, b, block, size, elements);
}

void FillElements(test::Rng& r, std::uint8_t* b, std::size_t block, std::uint32_t size, Elements elements) {
    for (std::uint32_t k = 0; k < 5; ++k) {
        const std::size_t element = block + k * size;
        switch (elements) {
        case Elements::Plain: break;
        case Elements::Virtual: kit::Link(b, element, kVtable); break;
        case Elements::Chat:
            kit::Link(b, element, kVtable);
            MakeString(r, b, element + 0xc);
            break;
        case Elements::Record18: MakeString(r, b, element + 8); break;
        }
    }
}

template <std::uint32_t Size, Elements Kind, bool Wild = true>
void Setup(test::Rng& r, std::uint8_t* b) {
    g_wild = Wild;
    g_next = kHeap;
    if (Kind == Elements::Record18) {
        // last() on an empty vector reads the new block's (unconstructed)
        // element: zeros make its string a valid empty one.
        std::memset(b + kHeap, 0, kHeapEnd - kHeap);
    }
    g_stringSlot = 0;
    WriteVtable(b);
    MakeVector(r, b, kThis, kSelfBlock, Size, Kind);
    MakeVector(r, b, kFrom, kFromBlock, Size, Kind);
    kit::Put(b, kIndexCell, r.Below(4));
    kit::Link(b, kFunctorObject + 4, kit::kVbTables);
    for (int k = 0; k < 2; ++k) {
        kit::Put(b, kit::kVbTables + 4 * k, static_cast<std::uint32_t>(r.Range(-0x40, 0x40)));
    }
}

std::uint32_t SmallArg(test::Rng& r) {
    return r.Chance(1, 8) ? r.Next32() : static_cast<std::uint32_t>(r.Range(-2, 6));
}

using Setter = void (*)(test::Rng&, std::uint8_t*);

enum class Argument { Count, Index, From };

bool Compare1(test::Context& ctx, const char* name, int cases, Setter setup, VectorFn1 original, VectorFn1 ours,
              Argument kind) {
    auto argument = [=](std::uintptr_t base, test::Rng& r) -> std::uint32_t {
        switch (kind) {
        case Argument::From: return static_cast<std::uint32_t>(base + kFrom);
        case Argument::Count: return r.Below(5);
        default: return SmallArg(r);
        }
    };
    return kit::Compare(
        ctx, name, cases, setup,
        [&](std::uintptr_t base, test::Rng& r) {
            return original(reinterpret_cast<VectorBase*>(base + kThis), nullptr, argument(base, r));
        },
        [&](std::uintptr_t base, test::Rng& r) {
            return ours(reinterpret_cast<VectorBase*>(base + kThis), nullptr, argument(base, r));
        },
        0xffffffffu, &Effect);
}

struct Ours {
    VectorFn1 playerResize = &LobbyPlayerVector_BareResize;
    VectorFn1 groupFixIndex = &LobbyGroupVector_FixIndex;
    VectorFn2 recordInsert = test::AnyFunction(&LobbyStatusMessageVector_InsertAt);
    VectorFn1 chunkFixIndex = &GameChunkVector_FixIndex;
};

bool CompareAll(test::Context& ctx, const Ours& ours, int cases) {
    bool ok = true;
    {
        kit::Stubs stubs;
        stubs.This<kPlayerCopy, 1>()
            .This<kGroupCopy, 1>()
            .This<kPrivateChatCopy, 1>()
            .Cdecl<msvc6::kOperatorNew, 1>()
            .Cdecl<msvc6::kOperatorDelete, 1>();
        ok &= Compare1(ctx, "PlayerBareResize", cases, Setup<kPlayerSize, Elements::Virtual, false>,
                       Original_LobbyPlayerVector_BareResize, ours.playerResize, Argument::Count);
        ok &= Compare1(ctx, "GroupBareResize", cases, Setup<kGroupSize, Elements::Virtual, false>,
                       Original_LobbyGroupVector_BareResize, &LobbyGroupVector_BareResize, Argument::Count);
        ok &= Compare1(ctx, "PrivateChatBareResize", cases, Setup<kPrivateChatSize, Elements::Virtual, false>,
                       Original_LobbyPrivateChatVector_BareResize, &LobbyPrivateChatVector_BareResize, Argument::Count);
        ok &= Compare1(ctx, "ChatBareResize", cases, Setup<kChatSize, Elements::Chat, false>,
                       Original_LobbyChatMessageVector_BareResize, &LobbyChatMessageVector_BareResize, Argument::Count);
        ok &= Compare1(ctx, "PlayerCopyPart", cases, Setup<kPlayerSize, Elements::Virtual, false>,
                       test::AnyFunction(Original_LobbyPlayerVector_CopyPart), test::AnyFunction(&LobbyPlayerVector_CopyPart), Argument::From);
        ok &= Compare1(ctx, "GroupCopyPart", cases, Setup<kGroupSize, Elements::Virtual, false>, test::AnyFunction(Original_LobbyGroupVector_CopyPart),
                       test::AnyFunction(&LobbyGroupVector_CopyPart), Argument::From);
        ok &= Compare1(ctx, "PrivateChatCopyPart", cases, Setup<kPrivateChatSize, Elements::Virtual, false>,
                       test::AnyFunction(Original_LobbyPrivateChatVector_CopyPart), test::AnyFunction(&LobbyPrivateChatVector_CopyPart), Argument::From);
        ok &= Compare1(ctx, "ChatCopyPart", cases, Setup<kChatSize, Elements::Chat, false>,
                       test::AnyFunction(Original_LobbyChatMessageVector_CopyPart), test::AnyFunction(&LobbyChatMessageVector_CopyPart), Argument::From);
        ok &= Compare1(ctx, "Record12FixIndex", cases, Setup<kRecord12Size, Elements::Plain>,
                       Original_LobbyStatusMessageVector_FixIndex, &LobbyStatusMessageVector_FixIndex, Argument::Index);
        ok &= Compare1(ctx, "GameChunkFixIndex", cases, Setup<kGameChunkSize, Elements::Plain>,
                       Original_GameChunkVector_FixIndex, ours.chunkFixIndex, Argument::Index);
        ok &= kit::Compare(
            ctx, "Record12InsertAt", cases, Setup<kRecord12Size, Elements::Plain, false>,
            [&](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t index = SmallArg(r);
                return Original_LobbyStatusMessageVector_InsertAt(reinterpret_cast<VectorBase*>(base + kThis), nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(reinterpret_cast<const s3re::game::lobby::Group*>(index))),
                                                        reinterpret_cast<const s3re::game::lobby::StatusMessage*>(base + (r.Chance(1, 2) ? kSelfBlock : kFromBlock) + 4 * r.Below(8)));
            },
            [&](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t index = SmallArg(r);
                return ours.recordInsert(reinterpret_cast<VectorBase*>(base + kThis), nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(reinterpret_cast<const s3re::game::lobby::Group*>(index))),
                                         static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(reinterpret_cast<s3re::game::lobby::Group*>(base + (r.Chance(1, 2) ? kSelfBlock : kFromBlock) + 4 * r.Below(8)))));
            },
            0xffffffffu, &Effect);
        ok &= kit::Compare(
            ctx, "Record12Find", cases, Setup<kRecord12Size, Elements::Plain, false>,
            [&](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t value = static_cast<std::uint32_t>(base + kFromBlock + 4 * r.Below(8));
                return Original_LobbyStatusMessageVector_Find(reinterpret_cast<VectorBase*>(base + kThis), nullptr, reinterpret_cast<const s3re::game::lobby::StatusMessage*>(value),
                                                    r.Next32(), static_cast<std::uint32_t>(base + kIndexCell));
            },
            [&](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t value = static_cast<std::uint32_t>(base + kFromBlock + 4 * r.Below(8));
                return LobbyStatusMessageVector_Find(reinterpret_cast<VectorBase*>(base + kThis), nullptr, reinterpret_cast<const s3re::game::lobby::StatusMessage*>(value), r.Next32(),
                                           static_cast<std::uint32_t>(base + kIndexCell));
            },
            0xffffffffu, &Effect);
    }
    {
        kit::Stubs stubs;
        stubs.This<kPlayerVectorResize, 1>()
            .This<kGroupVectorResize, 1>()
            .This<kPrivateChatVectorResize, 1>()
            .This<kChatVectorResize, 1>()
            .This<kStringBareResize, 1>()
            .This<kNetDialogsVectorResize, 1>()
            .This<kStringCopyPart, 1>()
            .This<0x0044e4e0, 1>()
            .This<0x0044e5b0, 1>()
            .This<0x0044e680, 1>()
            .This<0x0044e750, 1>();
        const Setter plain = Setup<kPlayerSize, Elements::Plain>;
        ok &= Compare1(ctx, "StringResize", cases, plain, Original_LobbyStringVector_Resize_44e340,
                       &LobbyStringVector_Resize_44e340, Argument::Index);
        ok &= Compare1(ctx, "PlayerResize", cases, plain, Original_LobbyPlayerVector_Resize, &LobbyPlayerVector_Resize,
                       Argument::Index);
        ok &= Compare1(ctx, "GroupResize", cases, plain, Original_LobbyGroupVector_Resize, &LobbyGroupVector_Resize,
                       Argument::Index);
        ok &= Compare1(ctx, "PrivateChatResize", cases, plain, Original_LobbyPrivateChatVector_Resize,
                       &LobbyPrivateChatVector_Resize, Argument::Index);
        ok &= Compare1(ctx, "ChatResize", cases, plain, Original_LobbyChatMessageVector_Resize, &LobbyChatMessageVector_Resize,
                       Argument::Index);
        ok &= Compare1(ctx, "StringAssign", cases, plain, test::AnyFunction(Original_LobbyStringVector_Assign_44cf10),
                       test::AnyFunction(&LobbyStringVector_Assign_44cf10), Argument::From);
        ok &= Compare1(ctx, "PlayerAssign", cases, plain, test::AnyFunction(Original_LobbyPlayerVector_Assign), test::AnyFunction(&LobbyPlayerVector_Assign),
                       Argument::From);
        ok &= Compare1(ctx, "GroupAssign", cases, plain, test::AnyFunction(Original_LobbyGroupVector_Assign), test::AnyFunction(&LobbyGroupVector_Assign),
                       Argument::From);
        ok &= Compare1(ctx, "PrivateChatAssign", cases, plain, test::AnyFunction(Original_LobbyPrivateChatVector_Assign),
                       test::AnyFunction(&LobbyPrivateChatVector_Assign), Argument::From);
        ok &= Compare1(ctx, "ChatAssign", cases, plain, test::AnyFunction(Original_LobbyChatMessageVector_Assign), test::AnyFunction(&LobbyChatMessageVector_Assign),
                       Argument::From);
        ok &= Compare1(ctx, "PlayerFixIndex", cases, plain, Original_LobbyPlayerVector_FixIndex, &LobbyPlayerVector_FixIndex,
                       Argument::Index);
        ok &= Compare1(ctx, "GroupFixIndex", cases, plain, Original_LobbyGroupVector_FixIndex, ours.groupFixIndex,
                       Argument::Index);
        ok &= Compare1(ctx, "PrivateChatFixIndex", cases, plain, Original_LobbyPrivateChatVector_FixIndex,
                       &LobbyPrivateChatVector_FixIndex, Argument::Index);
        ok &= Compare1(ctx, "ChatFixIndex", cases, plain, Original_LobbyChatMessageVector_FixIndex,
                       &LobbyChatMessageVector_FixIndex, Argument::Index);
        ok &= Compare1(ctx, "NetDialogsFixIndex", cases, plain, Original_NetDialogsVector_FixIndex,
                       &NetDialogsVector_FixIndex, Argument::Index);
    }
    {
        QuietGroupStubs quiet;
        kit::Stubs stubs;
        stubs.This<kGroupCopy, 1>()
            .Cdecl<msvc6::kOperatorNew, 1>()
            .Cdecl<msvc6::kOperatorDelete, 1>()
            .This<kGroupInsertAt, 2>();
        const Setter groups = Setup<kGroupSize, Elements::Virtual, false>;
        ok &= kit::Compare(
            ctx, "GroupInsertAt", cases, groups,
            [&](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t index = SmallArg(r);
                return Original_LobbyGroupVector_InsertAt(reinterpret_cast<VectorBase*>(base + kThis), nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(reinterpret_cast<const s3re::game::lobby::Group*>(index))),
                                                     reinterpret_cast<s3re::game::lobby::Group*>(base + kResult));
            },
            [&](std::uintptr_t base, test::Rng& r) {
                const std::uint32_t index = SmallArg(r);
                return LobbyGroupVector_InsertAt(reinterpret_cast<VectorBase*>(base + kThis), nullptr, index,
                                            reinterpret_cast<const s3re::game::lobby::Group*>(base + kResult));
            },
            0xffffffffu, &Effect);
        ok &= Compare1(ctx, "GroupRemoveAt", cases, groups, Original_LobbyGroupVector_RemoveAt, &LobbyGroupVector_RemoveAt,
                       Argument::Index);
        ok &= kit::Compare(
            ctx, "GroupFind", cases, groups,
            [&](std::uintptr_t base, test::Rng&) {
                return Original_LobbyGroupVector_Find(reinterpret_cast<VectorBase*>(base + kThis), nullptr,
                                                 reinterpret_cast<const s3re::game::lobby::Group*>(base + kFrom),
                                                 reinterpret_cast<s3re::game::lobby::Group*>(base + kResult));
            },
            [&](std::uintptr_t base, test::Rng&) {
                return LobbyGroupVector_Find(reinterpret_cast<VectorBase*>(base + kThis), nullptr,
                                        reinterpret_cast<const s3re::game::lobby::Group*>(base + kFrom),
                                        reinterpret_cast<s3re::game::lobby::Group*>(base + kResult));
            },
            0xffffffffu, &Effect);
        ok &= Compare1(ctx, "GroupInsert", cases, groups, test::AnyFunction(Original_LobbyGroupVector_Insert), test::AnyFunction(&LobbyGroupVector_Insert),
                       Argument::From);
    }
    {
        kit::Stubs stubs;
        stubs.Cdecl<msvc6::kOperatorNew, 1>().Cdecl<msvc6::kOperatorDelete, 1>().This<kImageDescriptionDestroy, 1>();
        const Setter records = Setup<kRecord18Size, Elements::Record18, false>;
        ok &= kit::Compare(
            ctx, "Record18Last", cases, records,
            [&](std::uintptr_t base, test::Rng&) {
                return Original_LobbyImageDescriptionVector_Last(reinterpret_cast<VectorBase*>(base + kThis), nullptr,
                                                    static_cast<std::uint32_t>(base + kResult + 1));
            },
            [&](std::uintptr_t base, test::Rng&) {
                return LobbyImageDescriptionVector_Last(reinterpret_cast<VectorBase*>(base + kThis), nullptr,
                                           static_cast<std::uint32_t>(base + kResult + 1));
            },
            0xffffffffu, &Effect);
        ok &= kit::Compare(
            ctx, "Record18Copy", cases, records,
            [&](std::uintptr_t base, test::Rng& r) {
                return Word(Original_LobbyImageDescription_Copy(reinterpret_cast<ImageDescription*>(base + kResult), nullptr,
                                              reinterpret_cast<const s3re::game::lobby::ImageDescription*>(base + kSelfBlock + kRecord18Size * r.Below(5))));
            },
            [&](std::uintptr_t base, test::Rng& r) {
                return Word(LobbyImageDescription_Copy(reinterpret_cast<ImageDescription*>(base + kResult), nullptr,
                                     reinterpret_cast<const s3re::game::lobby::ImageDescription*>(base + kSelfBlock + kRecord18Size * r.Below(5))));
            },
            0xffffffffu, &Effect);
    }
    {
        kit::Stubs stubs;
        stubs.This<kGroupEquals, 1>().This<kStatusMessageEquals, 1>();
        const Setter plain = Setup<kPlayerSize, Elements::Plain>;
        const struct {
            const char* name;
            EquivalentFn original;
            EquivalentFn ours;
        } equivalents[] = {
            {"LobbyDwordEquivalent", Original_LobbyDwordEquivalent, &LobbyDwordEquivalent},
            {"LobbyGroupLess", Original_LobbyGroupLess, &LobbyGroupLess},
            {"LobbyStatusMessageEquivalent", Original_LobbyStatusMessageEquivalent, &LobbyStatusMessageEquivalent},
        };
        for (const auto& e : equivalents) {
            auto pick = [](std::uintptr_t base, test::Rng& r) {
                return static_cast<std::uint32_t>(base + kSelfBlock + 4 * r.Below(3));
            };
            ok &= kit::Compare(
                ctx, e.name, cases, plain,
                [&](std::uintptr_t base, test::Rng& r) {
                    const std::uint32_t a = pick(base, r);
                    return e.original(a, pick(base, r));
                },
                [&](std::uintptr_t base, test::Rng& r) {
                    const std::uint32_t a = pick(base, r);
                    return e.ours(a, pick(base, r));
                },
                0xffffffffu, &Effect);
        }
        // The functor at kThis: its object at kFunctorObject (the vbptr leads
        // to kVbTables), the method the table's slot 0 stub.
        auto functor = [](test::Rng& r, std::uint8_t* b) {
            Setup<kPlayerSize, Elements::Plain>(r, b);
            kit::Link(b, kThis + 4, kFunctorObject);
            std::uint32_t method = 0;
            std::memcpy(&method, b + kVtable, 4);
            kit::Put(b, kThis + 8, method);
            kit::Put(b, kThis + 0xc, static_cast<std::uint32_t>(r.Range(-0x40, 0x40)));
            kit::Put(b, kThis + 0x10, 4 * r.Below(2));
        };
        ok &= kit::Compare(
            ctx, "FunctorInvoke", cases, functor,
            [&](std::uintptr_t base, test::Rng& r) {
                return Original_LobbyCFunctor1_Invoke(reinterpret_cast<const game::ui::CFunctor*>(base + kThis), nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(reinterpret_cast<const s3re::game::lobby::ImageDescription*>(r.Next32()))));
            },
            [&](std::uintptr_t base, test::Rng& r) {
                return LobbyCFunctor1_Invoke(reinterpret_cast<const game::ui::CFunctor*>(base + kThis), nullptr, r.Next32());
            },
            0xffffffffu, &Effect);
    }
    return ok;
}

// Wrong: the kept count is n when the vector had no filled elements.
std::uint32_t __fastcall WrongPlayerResize(VectorBase* self, void* edx, std::uint32_t n) {
    const std::int32_t filled = self->filled;
    const std::uint32_t result = LobbyPlayerVector_BareResize(self, edx, n);
    if (result != 0 && filled < 0) {
        self->filled = static_cast<std::int32_t>(n);
    }
    return result;
}
// Wrong: an index above the end is clamped to the length.
std::uint32_t __fastcall WrongFixIndex(VectorBase* self, void* edx, std::uint32_t index) {
    const std::uint32_t result = LobbyGroupVector_FixIndex(self, edx, index);
    return self->length != 0 && static_cast<std::int32_t>(index) > static_cast<std::int32_t>(self->length) - 1
               ? self->length
               : result;
}
// Wrong: the value read before the elements are moved.
std::uint32_t __fastcall WrongInsert(VectorBase* self, void* edx, std::uint32_t index, std::uint32_t value) {
    std::uint32_t copy[3];
    std::memcpy(copy, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(value)), sizeof(copy));
    return LobbyStatusMessageVector_InsertAt(self, edx, index, test::AnyPointer(copy));
}
// Wrong: the chunk vector keeps its old length after making room.
std::uint32_t __fastcall WrongChunkFixIndex(VectorBase* self, void* edx, std::uint32_t index) {
    const std::uint32_t length = self->length;
    const std::uint32_t result = GameChunkVector_FixIndex(self, edx, index);
    if (length == 0 && self->capacity == 1 && self->filled == 0) {
        self->length = 0;
    }
    return result;
}

}  // namespace

S3RE_TEST(LobbyRecordVectors_MatchOriginal) {
    CompareAll(ctx, Ours{}, 600);
}

S3RE_TEST(LobbyRecordVectors_ComparisonDetectsWrongImplementation) {
    Ours a;
    a.playerResize = &WrongPlayerResize;
    Ours b;
    b.groupFixIndex = &WrongFixIndex;
    Ours c;
    c.recordInsert = test::AnyFunction(&WrongInsert);
    Ours d;
    d.chunkFixIndex = &WrongChunkFixIndex;
    for (const Ours& wrong : {a, b, c, d}) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        S3RE_EXPECT(!CompareAll(probe, wrong, 600));
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
