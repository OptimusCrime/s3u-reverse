// Watcom container members instantiated for the lobby client's records
// (the code between Dirk\lobbyclient.cpp and Dirk\Lobby.cpp). Each
// instantiation has its own copy of the template code; the element types
// of the vectors are not all identified (names keep the address).
//
// The status message list (WCValSList<LobbyClient::CStatusMessage>; the
// list as in isv_slist.cpp: +8 the last link, +0xc the count, +0x10 an
// optional link allocator, fastcall with the size in ECX; a link is
// 16 bytes: +0 next, +4 the 12-byte message):
//   base_new_link (0x005e0c80) (const CStatusMessage* value) ret 4: a link
//     from the allocator or operator new; next = 0, the value copied. EAX =
//     the link, or 0.
//   WCNIsvSLink<CStatusMessage>(const CStatusMessage& value) (0x005e1190)
//     ret 4: next = 0, the value copied. EAX = this.
//   append (0x005dfef0) (const CStatusMessage& value) ret 4: base_new_link;
//     with a link WCIsvList::insert (0x60b430) and last = the link, EAX = 1;
//     without, the library's error hook (0x59f200), EAX = 0.
// Sorted vectors (WCValSortedVector<T>; +0x14 the length; the vtable's slot
// 3 (+0xc) is base_find_with_index(value, mode, int* index)):
//   contains (0x005dfba0) (const T& value) ret 4: a non-empty vector and
//     base_find_with_index(value, 0, &index) non-zero -> 1, else 0.
//   index (0x005dfca0) (const T& value) ret 4: a non-empty vector and
//     base_find_with_index(value, 1, &index) non-zero -> index, else -1.
// Vectors (WCVectorBase<T>; +8 the block, +0x14 the length, +0x18 grow):
//   operator= (0x005de930, 0x005e00a0, 0x005e09d0) (const vector& other)
//     ret 4: the bare vector's base copy (0x5e07b0 / 0x5e0cc0 / 0x5e11c0)
//     with other, then grow = other's, length = other's when the copy has a
//     block, else 0. EAX: the block pointer (no caller uses it).
//   resize (0x005e0a10, 0x005e1140) (n) ret 4: the bare vector's resize
//     (0x5deca0 / 0x5e1460); when it succeeds and the length is above n,
//     length = n. EAX: the bare resize's.
//   operator= with the self check (0x005df2b0 WCValOrderedVector<String>,
//     0x005df650; and inlined: CGroup::SetVector100 0x005dbf00 on +0x100,
//     CLobbySession::SetVector60 0x005c5040 on +0x60, which does nothing
//     while IsConnectionLost 0x5cb7d0) (const vector& other) ret 4: unless
//     other is the vector: the bare resize(0) (0x40a580 / 0x5df470 /
//     0x5de720 / 0x5deca0) and, when it succeeds with a non-zero length,
//     length = 0; then as operator= above (base copy 0x40a380 / 0x5e1280 /
//     0x5e07b0 / 0x5e11c0). Void: EAX is not compared (with other == this
//     it is the caller's; 0x5df2b0's resize takes ECX unchanged).
//   base_find (0x005df140: 0x24-byte elements, 0x005df740: 0x20-byte
//     elements; vtable slots of WCValOrderedVector instances) (value,
//     unused, int* index) ret 0xc: from *index up to the length, the first
//     element for which the vtable's slot 2 (equivalent(element, value))
//     is non-zero: *index = its index, EAX = 1; none: EAX = 0.

#include "watcom/isv_slist.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

using game::lobby::StatusMessage;
using game::lobby::StatusMessageLink;

using Watcom1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

SLink* __fastcall StatusList_NewLink(s3re::watcom::WCValSList<s3re::game::lobby::StatusMessage>* self, void* edx, const s3re::game::lobby::StatusMessage* value);
s3re::game::lobby::StatusMessageLink* __fastcall StatusLink_Construct(s3re::game::lobby::StatusMessageLink* self, void* edx, const s3re::game::lobby::StatusMessage* value);
std::uint32_t __fastcall StatusList_Append(s3re::watcom::WCValSList<s3re::game::lobby::StatusMessage>* self, void* edx, game::lobby::StatusMessage* value);
std::uint32_t __fastcall SortedVector_Contains_5dfba0(s3re::watcom::VectorBase* self, void* edx, const void* value);
std::uint32_t __fastcall SortedVector_Index_5dfca0(s3re::watcom::VectorBase* self, void* edx, const void* value);
void* __fastcall VectorAssign_5de930(s3re::watcom::VectorBase* self, void* edx, const s3re::watcom::VectorBase* other);
void* __fastcall VectorAssign_5e00a0(s3re::watcom::VectorBase* self, void* edx, const s3re::watcom::VectorBase* other);
void* __fastcall VectorAssign_5e09d0(VectorBase* self, void* edx, const s3re::watcom::VectorBase* other);
std::uint32_t __fastcall VectorResize_5e0a10(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall VectorResize_5e1140(VectorBase* self, void* edx, std::uint32_t n);
void __fastcall VectorAssignFull_5df2b0(s3re::watcom::VectorBase* self, void* edx, const s3re::watcom::VectorBase* other);
void __fastcall VectorAssignFull_5df650(s3re::watcom::VectorBase* self, void* edx, const s3re::watcom::VectorBase* other);
void __fastcall LobbyClient_CGroup_SetVector100(game::lobby::Group* self, void* edx, const s3re::watcom::VectorBase* other);
void __fastcall LobbyClient_CLobbySession_SetVector60(game::lobby::LobbySession* self, void* edx, const s3re::watcom::VectorBase* other);
std::uint32_t __fastcall VectorFind_5df140(VectorBase* self, void* edx, const void* value, std::uint32_t unused,
                                           std::int32_t* index);
std::uint32_t __fastcall VectorFind_5df740(VectorBase* self, void* edx, const void* value, std::uint32_t unused,
                                           std::int32_t* index);

// Our replacements called here (S3RE_CALL, game/call.h): the vectors' own
// resize / copy members, each with its own vector type (the shared helpers
// below are templates over them).
struct PtrVector;
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void* edx, std::uint32_t n);   // string_vector.cpp
void __fastcall StringVector_BaseCopy(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);  // string_vector.cpp
std::uint32_t __fastcall LobbyPairVector_BareResize(VectorBase* self, void* edx,
                                                    std::uint32_t n);  // lobby_pair_vectors.cpp
std::uint32_t __fastcall LobbyPairVector_CopyPart(VectorBase* self, void* edx,
                                                  const s3re::watcom::VectorBase* from);  // lobby_pair_vectors.cpp
std::uint32_t __fastcall LobbyImageVector_BareResize(VectorBase* self, void* edx,
                                                     std::uint32_t n);  // lobby_image_vectors.cpp
std::uint32_t __fastcall LobbyImageVector_CopyPart(VectorBase* self, void* edx,
                                                   const s3re::watcom::VectorBase* from);  // lobby_image_vectors.cpp
std::uint32_t __fastcall SocketAddressVector_BareResize(VectorBase* self, void* edx,
                                                        std::uint32_t n);  // lobby_pair_vectors.cpp
std::uint32_t __fastcall SocketAddressVector_CopyPart(VectorBase* self, void* edx,
                                                      const s3re::watcom::VectorBase* other);  // lobby_vector_members.cpp
}  // namespace s3re::watcom

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall WCIsvList_Insert(s3re::watcom::IsvSList* self, void* edx, s3re::watcom::SLink* node);  // framework/framework_small.cpp
void NoOp();  // ai/ai_constant_slots.cpp (naked)
}  // namespace s3re::game

namespace s3re::watcom {
using WatcomFindFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t value, std::uint32_t unused,
                                                std::uint32_t index);

namespace {

constexpr std::uintptr_t kStatusListNewLink = 0x005e0c80;
constexpr std::uintptr_t kIsvListInsert = 0x0060b430;  // WCIsvList::insert(link)
constexpr std::uintptr_t kErrorHook = 0x0059f200;      // the library's error hook (empty)
constexpr std::uint32_t kStatusLinkBytes = sizeof(StatusMessageLink);
constexpr std::uint32_t kListLast = 0x08;
constexpr std::uint32_t kListAllocator = 0x10;
constexpr std::uint32_t kSlotFindWithIndex = 3;
constexpr std::uint32_t kFindFirst = 0;  // base_find_with_index's modes (as the callers pass them)
constexpr std::uint32_t kFindIndex = 1;

std::uint32_t FindWithIndex(VectorBase* self, const void* value, std::uint32_t mode, std::int32_t* index) {
    return self->Find(value, mode, index);
}

template <typename CopyPartFn>
void* Assign(CopyPartFn baseCopy, VectorBase* vector, const VectorBase* source) {
    baseCopy(vector, nullptr, source);
    vector->grow = source->grow;
    vector->length = vector->data != nullptr ? source->length : 0;
    return vector->data;
}

template <typename ResizeFn>
std::uint32_t Resize(ResizeFn baseResize, VectorBase* self, std::uint32_t n) {
    const std::uint32_t result = baseResize(self, nullptr, n);
    VectorBase* const vector = self;
    if (result != 0 && vector->length > n) {
        vector->length = n;
    }
    return result;
}

// operator= with the self check (see the header).
template <typename ResizeFn, typename CopyPartFn>
void AssignFull(ResizeFn baseResize, CopyPartFn baseCopy, VectorBase* vector, const VectorBase* other) {
    if (vector == other) {
        return;
    }
    if (baseResize(vector, nullptr, 0) != 0 && vector->length != 0) {
        vector->length = 0;
    }
    Assign(baseCopy, vector, other);
}

constexpr std::uint32_t kSlotEquivalent = 2;
constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;  // CLobbySession::IsConnectionLost

std::uint32_t Find(VectorBase* vector, const void* value, std::int32_t* index, std::uint32_t elementSize) {
    for (std::int32_t i = *index; i < static_cast<std::int32_t>(vector->length); ++i) {
        const void* const element = vector->BytesAt(static_cast<std::uint32_t>(i), elementSize);
        if (vector->EqualElements(element, value) != 0) {
            *index = i;
            return 1;
        }
    }
    return 0;
}

}  // namespace

S3RE_HOOK(0x005df2b0, VectorAssignFull_5df2b0, decltype(&VectorAssignFull_5df2b0), Original_VectorAssignFull_5df2b0,
          VectorAssignFull_5df2b0);

// Purpose: assignment of a string vector of the lobby code.
void __fastcall VectorAssignFull_5df2b0(VectorBase* self, void* /*edx*/, const s3re::watcom::VectorBase* other) {
    AssignFull(S3RE_CALL(0x0040a580, StringVector_Resize),
               S3RE_CALL(0x0040a380, StringVector_BaseCopy), self, other);
}

S3RE_HOOK(0x005df650, VectorAssignFull_5df650, decltype(&VectorAssignFull_5df650), Original_VectorAssignFull_5df650,
          VectorAssignFull_5df650);

// Purpose: assignment of a vector of the lobby code (element type not
// identified).
void __fastcall VectorAssignFull_5df650(VectorBase* self, void* /*edx*/, const s3re::watcom::VectorBase* other) {
    AssignFull(S3RE_CALL(0x005df470, LobbyPairVector_BareResize),
               S3RE_CALL(0x005e1280, LobbyPairVector_CopyPart), self, other);
}

S3RE_HOOK(0x005dbf00, LobbyClient_CGroup_SetVector100, decltype(&LobbyClient_CGroup_SetVector100), Original_LobbyClient_CGroup_SetVector100,
          LobbyClient_CGroup_SetVector100);

// Purpose: replaces the group's vector at +0x100.
void __fastcall LobbyClient_CGroup_SetVector100(game::lobby::Group* self, void* /*edx*/, const s3re::watcom::VectorBase* other) {
    VectorBase* const vector = self->images->Plain();
    AssignFull(S3RE_CALL(0x005de720, LobbyImageVector_BareResize),
               S3RE_CALL(0x005e07b0, LobbyImageVector_CopyPart), vector, other);
}

S3RE_HOOK(0x005c5040, LobbyClient_CLobbySession_SetVector60, decltype(&LobbyClient_CLobbySession_SetVector60),
          Original_LobbyClient_CLobbySession_SetVector60, LobbyClient_CLobbySession_SetVector60);

// Purpose: replaces the session's vector at +0x60 (0x24-byte elements),
// unless the connection is lost.
void __fastcall LobbyClient_CLobbySession_SetVector60(game::lobby::LobbySession* self, void* /*edx*/, const s3re::watcom::VectorBase* other) {
    if (static_cast<std::uint8_t>(
            self->IsConnectionLost()) != 0) {
        return;
    }
    auto* const vector = self->indexServerAddresses->Plain();
    AssignFull(S3RE_CALL(0x005deca0, SocketAddressVector_BareResize),
               S3RE_CALL(0x005e11c0, SocketAddressVector_CopyPart), vector, other);
}

S3RE_HOOK(0x005df140, VectorFind_5df140, decltype(&VectorFind_5df140), Original_VectorFind_5df140, VectorFind_5df140);

// Purpose: finds a value in a vector of 0x24-byte elements, from *index on.
std::uint32_t __fastcall VectorFind_5df140(VectorBase* self, void* /*edx*/, const void* value, std::uint32_t /*unused*/,
                                           std::int32_t* index) {
    return Find(self, value, index, sizeof(game::lobby::SocketAddress));
}

S3RE_HOOK(0x005df740, VectorFind_5df740, decltype(&VectorFind_5df740), Original_VectorFind_5df740, VectorFind_5df740);

// Purpose: finds a value in a vector of 0x20-byte elements, from *index on.
std::uint32_t __fastcall VectorFind_5df740(VectorBase* self, void* /*edx*/, const void* value, std::uint32_t /*unused*/,
                                           std::int32_t* index) {
    return Find(self, value, index, sizeof(game::lobby::ServerData));
}

S3RE_HOOK(0x005e0c80, StatusList_NewLink, decltype(&StatusList_NewLink), Original_StatusList_NewLink, StatusList_NewLink);

// Purpose: makes a link of the lobby's status message queue.
SLink* __fastcall StatusList_NewLink(s3re::watcom::WCValSList<s3re::game::lobby::StatusMessage>* self, void* /*edx*/, const s3re::game::lobby::StatusMessage* value) {
    void* block;
    if (self->allocator != nullptr) {
        block = self->allocator(kStatusLinkBytes);
    } else {
        block = msvc6::GameOperatorNew(kStatusLinkBytes);
    }
    if (block != nullptr) {
        ::new (block) StatusMessageLink{nullptr, *value};
    }
    return static_cast<SLink*>(block);
}

S3RE_HOOK(0x005e1190, StatusLink_Construct, decltype(&StatusLink_Construct), Original_StatusLink_Construct, StatusLink_Construct);

// Purpose: constructor of a status message queue link.
s3re::game::lobby::StatusMessageLink* __fastcall StatusLink_Construct(s3re::game::lobby::StatusMessageLink* link, void* /*edx*/, const s3re::game::lobby::StatusMessage* value) {
    link->next = nullptr;
    link->value = *value;
    return link;
}

S3RE_HOOK(0x005dfef0, StatusList_Append, decltype(&StatusList_Append), Original_StatusList_Append, StatusList_Append);

// Purpose: queues a status message at the end of the list.
std::uint32_t __fastcall StatusList_Append(s3re::watcom::WCValSList<s3re::game::lobby::StatusMessage>* self, void* /*edx*/, game::lobby::StatusMessage* value) {
    SLink* const link = S3RE_CALL(kStatusListNewLink, StatusList_NewLink)(self, nullptr, value);
    if (link == nullptr) {
        watcom::ErrorHook(self);
        return 0;
    }
    self->Insert(link);
    self->last = link;
    return 1;
}

S3RE_HOOK(0x005dfba0, SortedVector_Contains_5dfba0, decltype(&SortedVector_Contains_5dfba0), Original_SortedVector_Contains_5dfba0,
          SortedVector_Contains_5dfba0);

// Purpose: whether a sorted vector holds a value.
std::uint32_t __fastcall SortedVector_Contains_5dfba0(VectorBase* self, void* /*edx*/, const void* value) {
    std::int32_t index = 0;
    if (self->length == 0) {
        return 0;
    }
    return FindWithIndex(self, value, kFindFirst, &index) != 0 ? 1 : 0;
}

S3RE_HOOK(0x005dfca0, SortedVector_Index_5dfca0, decltype(&SortedVector_Index_5dfca0), Original_SortedVector_Index_5dfca0,
          SortedVector_Index_5dfca0);

// Purpose: where a value sits in a sorted vector (-1: not there).
std::uint32_t __fastcall SortedVector_Index_5dfca0(VectorBase* self, void* /*edx*/, const void* value) {
    std::int32_t index = 0;
    if (self->length == 0) {
        return 0xFFFFFFFFu;
    }
    if (FindWithIndex(self, value, kFindIndex, &index) == 0) {
        return 0xFFFFFFFFu;
    }
    return static_cast<std::uint32_t>(index);
}

S3RE_HOOK(0x005de930, VectorAssign_5de930, decltype(&VectorAssign_5de930), Original_VectorAssign_5de930, VectorAssign_5de930);

// Purpose: assignment of a lobby vector (CGroup's at +0x100).
void* __fastcall VectorAssign_5de930(s3re::watcom::VectorBase* self, void* /*edx*/, const s3re::watcom::VectorBase* other) {
    return Assign(S3RE_CALL(0x005e07b0, LobbyImageVector_CopyPart), self, other);
}

S3RE_HOOK(0x005e00a0, VectorAssign_5e00a0, decltype(&VectorAssign_5e00a0), Original_VectorAssign_5e00a0, VectorAssign_5e00a0);

// Purpose: assignment of a lobby vector (the lobby server list of
// CLobbyClient::GetLobbyServerNames).
void* __fastcall VectorAssign_5e00a0(s3re::watcom::VectorBase* self, void* /*edx*/, const s3re::watcom::VectorBase* other) {
    return Assign(S3RE_CALL(0x005e0cc0, LobbyPairVector_CopyPart), self, other);
}

S3RE_HOOK(0x005e09d0, VectorAssign_5e09d0, decltype(&VectorAssign_5e09d0), Original_VectorAssign_5e09d0, VectorAssign_5e09d0);

// Purpose: assignment of a lobby vector (0x24-byte elements; CLobbySession
// 0x5c5c10).
void* __fastcall VectorAssign_5e09d0(VectorBase* self, void* /*edx*/, const s3re::watcom::VectorBase* other) {
    return Assign(S3RE_CALL(0x005e11c0, SocketAddressVector_CopyPart), self, other);
}

S3RE_HOOK(0x005e0a10, VectorResize_5e0a10, decltype(&VectorResize_5e0a10), Original_VectorResize_5e0a10, VectorResize_5e0a10);

// Purpose: resize of a lobby vector (0x24-byte elements), keeping the
// length within the new size.
std::uint32_t __fastcall VectorResize_5e0a10(VectorBase* self, void* /*edx*/, std::uint32_t n) {
    return Resize(S3RE_CALL(0x005deca0, SocketAddressVector_BareResize), self, n);
}

S3RE_HOOK(0x005e1140, VectorResize_5e1140, decltype(&VectorResize_5e1140), Original_VectorResize_5e1140, VectorResize_5e1140);

// Purpose: resize of a lobby vector (the lobby server list), keeping the
// length within the new size.
std::uint32_t __fastcall VectorResize_5e1140(VectorBase* self, void* /*edx*/, std::uint32_t n) {
    return Resize(S3RE_CALL(0x005e1460, LobbyPairVector_BareResize), self, n);
}

}  // namespace s3re::watcom
