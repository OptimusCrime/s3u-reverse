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
//                                     +0xc copy-constructed, +0x1c copied, vtable 0x657184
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
//   constructor. EAX = this.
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

#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Our replacements called here; the lobby records'
// members in net/lobby_player_records.cpp, lobby_group.cpp,
// lobby_private_chat.cpp and lobby_client_records.cpp.
std::uint32_t LobbyClient_CStatusMessage_Equal(s3re::game::lobby::StatusMessage* self, const s3re::game::lobby::StatusMessage* other);
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacement called here (msvc6/deleting_destructors.cpp).
s3re::game::lobby::ImageDescription* ScalarDeletingDestructor_44e320(s3re::game::lobby::ImageDescription* self, std::uint32_t flags);
}  // namespace s3re::msvc6

namespace s3re::watcom {

// Our replacements called here. They take their
// own types; the helpers below call them with dword types.
struct PtrVector;
std::uint32_t StringVector_Resize(PtrVector* self, std::uint32_t n);   // string_vector.cpp
void StringVector_BaseCopy(VectorBase* self, const s3re::watcom::VectorBase* from);  // string_vector.cpp
std::uint32_t RunningSessionVector_BareResize(VectorBase* self,
                                              std::uint32_t n);  // running_session_vector.cpp
s3re::game::lobby::ImageDescription* LobbyImageDescription_Copy(s3re::game::lobby::ImageDescription* self, const s3re::game::lobby::ImageDescription* other);  // below
std::uint32_t LobbyPlayerVector_BareResize(VectorBase* self, std::uint32_t n);
std::uint32_t LobbyGroupVector_BareResize(VectorBase* self, std::uint32_t n);
std::uint32_t LobbyPrivateChatVector_BareResize(VectorBase* self, std::uint32_t n);
std::uint32_t LobbyChatMessageVector_BareResize(VectorBase* self, std::uint32_t n);

namespace {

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

void CopyConstructString(msvc6::String* to, const msvc6::String* from) {
    to->ptr = nullptr;
    to->len = 0;
    to->res = 0;
    *to = *from;
}

// The elements' copy constructors, their assignments and their destructors
// as the vectors use them.
void CopyConstruct(Player* to, const Player* from) { ::new (to) Player(*from); }
void CopyConstruct(Group* to, const Group* from) { ::new (to) Group(*from); }
void CopyConstruct(PrivateChat* to, const PrivateChat* from) { ::new (to) PrivateChat(*from); }
void CopyConstruct(ChatMessage* to, const ChatMessage* from) {
    ::new (to) ChatMessage(*from);
}
void CopyConstruct(StatusMessage* to, const StatusMessage* from) { *to = *from; }
void CopyConstruct(GameChunk* to, const GameChunk* from) { *to = *from; }

void AssignElement(StatusMessage* to, const StatusMessage* from) { *to = *from; }

template <typename T>
void DestroyElement(T* element) {  // Player, Group, PrivateChat, ChatMessage: slot 0, flags 0
    element->~T();
}
void DestroyElement(StatusMessage*) {}
void DestroyElement(GameChunk*) {}

// A new block of n elements with the first min(filled, n) copied into it;
// the old elements destroyed and the old block freed. 0 when operator new
// fails (nothing changed).
template <typename T>
std::uint32_t BareResize(VectorBase* self, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    T* block = nullptr;
    if (n != 0) {
        block = static_cast<T*>(msvc6::GameOperatorNew(n * sizeof(T)));
        if (block == nullptr) {
            return 0;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            CopyConstruct(block + i, ElementOf<T>(self, i));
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
    const std::uint32_t result = bareResize(self, n);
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
        CopyConstruct(ElementOf<T>(self, i), ElementOf<T>(from, i));
    }
    return static_cast<std::uint32_t>(self->filled);
}

template <typename CopyPartFn>
void* Assign(CopyPartFn copyPart, VectorBase* self, const VectorBase* from) {
    copyPart(self, from);
    self->grow = from->grow;
    self->length = self->data != nullptr ? from->length : 0;
    return self->data;
}

template <typename ResizeFn>
std::uint32_t FixIndexWith(ResizeFn bareResize, VectorBase* self, std::uint32_t index) {
    return CheckedIndex(self, static_cast<std::int32_t>(index), [&] { return bareResize(self, 1); });
}

// The index fix with the bare resize inlined.
template <typename T>
std::uint32_t FixIndexInline(VectorBase* self, std::uint32_t index) {
    return CheckedIndex(self, static_cast<std::int32_t>(index), [&] { return BareResize<T>(self, 1); });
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
        if (BareResize<T>(self, capacity) == 0) {
            return 0;
        }
        ClampLength(self, capacity);
    }
    const auto length = static_cast<std::int32_t>(self->length);
    T* const end = ElementOf<T>(self, length);
    if (index == length) {
        if (end != nullptr) {
            CopyConstruct(end, value);
        }
    } else {
        if (end != nullptr) {
            CopyConstruct(end, end - 1);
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

// --- bare resizes -----------------------------------------------------------

// Purpose: Resizes the block of a vector of lobby players (WCBareVectorBase<
// LobbyClient::CPlayer>::resize).
std::uint32_t LobbyPlayerVector_BareResize(VectorBase* self, std::uint32_t n) {
    return BareResize<Player>(self, n);
}
// Purpose: Resizes the block of a vector of lobby groups (chat rooms).
std::uint32_t LobbyGroupVector_BareResize(VectorBase* self, std::uint32_t n) {
    return BareResize<Group>(self, n);
}
// Purpose: Resizes the block of a vector of private chats.
std::uint32_t LobbyPrivateChatVector_BareResize(VectorBase* self, std::uint32_t n) {
    return BareResize<PrivateChat>(self, n);
}
// Purpose: Resizes the block of a vector of chat messages.
std::uint32_t LobbyChatMessageVector_BareResize(VectorBase* self, std::uint32_t n) {
    return BareResize<ChatMessage>(self, n);
}

// --- resizes ----------------------------------------------------------------

// Purpose: Resizes a vector of strings (the lobby screens' text lists).
std::uint32_t LobbyStringVector_Resize_44e340(VectorBase* self, std::uint32_t n) {
    return Resize(&StringVector_Resize, self, n);
}
// --- copy parts and assignments --------------------------------------------

// --- index fixes ------------------------------------------------------------

// Purpose: The same for a vector of lobby groups.
std::uint32_t LobbyGroupVector_FixIndex(VectorBase* self, std::uint32_t index) {
    return FixIndexWith(&LobbyGroupVector_BareResize, self, index);
}
// Purpose: Clamps an index into a vector of the map chunk descriptions (the
// load and map selection dialogs' lists), making room for one when empty.
std::uint32_t GameChunkVector_FixIndex(VectorBase* self, std::uint32_t index) {
    return FixIndexInline<GameChunk>(self, index);
}

// Purpose: Clamps an index into an ordered vector of the netdialogs code,
// making room for one element when it is empty.
std::uint32_t NetDialogsVector_FixIndex(VectorBase* self, std::uint32_t index) {
    return FixIndexWith(&RunningSessionVector_BareResize, self, index);
}

// --- insert, find, remove ---------------------------------------------------

// Purpose: Inserts a 12-byte record into a vector at an index (the lobby
// dialog's list of entries).
std::uint32_t LobbyStatusMessageVector_InsertAt(VectorBase* self, std::uint32_t indexArg, const s3re::game::lobby::StatusMessage* value) {
    return InsertAt(self, static_cast<std::int32_t>(indexArg), value);
}

// --- the image descriptions ---------------------------------------------------

// Purpose: Copy constructor of an image description (the lobby's banner:
// its id, its version and its file's name).
s3re::game::lobby::ImageDescription* LobbyImageDescription_Copy(s3re::game::lobby::ImageDescription* self, const s3re::game::lobby::ImageDescription* other) {
    ImageDescription* const to = self;
    const auto* const from = other;
    to->id = from->id;
    to->second = from->second;
    CopyConstructString(&to->name, &from->name);
    return self;
}

// --- equivalence functions and the functor ----------------------------------

// Purpose: Orders two lobby groups or players by their id (the sorted
// vectors' less-than function).
std::uint32_t LobbyGroupLess(s3re::game::lobby::Group* a, s3re::game::lobby::Group* b) {
    return a->Less(b) & 0xff;
}
// Purpose: Compares two status messages (a vector's equivalence function).
std::uint32_t LobbyStatusMessageEquivalent(s3re::game::lobby::StatusMessage* a, const s3re::game::lobby::StatusMessage* b) {
    return game::LobbyClient_CStatusMessage_Equal(a, b) & 0xff;
}

// The instances share this code; one stands for all.
using LobbyFunctor = game::ui::CFunctor1<game::ui::CScreenElement*, game::CLobbyDialog>;

S3RE_FUNCTION(0x0044d0d0, LobbyPlayerVector_BareResize);
S3RE_FUNCTION(0x0044d4e0, LobbyGroupVector_BareResize);
S3RE_FUNCTION(0x0044d9e0, LobbyPrivateChatVector_BareResize);
S3RE_FUNCTION(0x0044e980, LobbyChatMessageVector_BareResize);
S3RE_FUNCTION(0x0044e340, LobbyStringVector_Resize_44e340);
S3RE_FUNCTION(0x0044d600, LobbyGroupVector_FixIndex);
S3RE_FUNCTION(0x00499840, GameChunkVector_FixIndex);
S3RE_FUNCTION(0x00499700, NetDialogsVector_FixIndex);
S3RE_FUNCTION(0x0044e080, LobbyStatusMessageVector_InsertAt);
S3RE_FUNCTION(0x0044c7d0, LobbyImageDescription_Copy);
S3RE_FUNCTION(0x0044c4c0, LobbyGroupLess);
S3RE_FUNCTION(0x0044cc80, LobbyStatusMessageEquivalent);
S3RE_METHOD(0x0044cd00, CFunctor1::Invoke);

}  // namespace s3re::watcom
