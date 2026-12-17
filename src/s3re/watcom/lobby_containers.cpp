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
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

using game::lobby::StatusMessage;
using game::lobby::StatusMessageNode;

using Watcom1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

std::uint32_t __fastcall StatusList_NewLink(void* self, void* edx, std::uint32_t value);
s3re::game::lobby::StatusMessageNode* __fastcall StatusLink_Construct(s3re::game::lobby::StatusMessageNode* self, void* edx, std::uint32_t value);
std::uint32_t __fastcall StatusList_Append(void* self, void* edx, std::uint32_t value);
std::uint32_t __fastcall SortedVector_Contains_5dfba0(s3re::watcom::VectorBase* self, void* edx, std::uint32_t value);
std::uint32_t __fastcall SortedVector_Index_5dfca0(s3re::watcom::VectorBase* self, void* edx, std::uint32_t value);
std::uint32_t __fastcall VectorAssign_5de930(void* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall VectorAssign_5e00a0(void* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall VectorAssign_5e09d0(void* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall VectorResize_5e0a10(void* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall VectorResize_5e1140(void* self, void* edx, std::uint32_t n);
void __fastcall VectorAssignFull_5df2b0(s3re::watcom::VectorBase* self, void* edx, std::uint32_t other);
void __fastcall VectorAssignFull_5df650(s3re::watcom::VectorBase* self, void* edx, std::uint32_t other);
void __fastcall LobbyClient_CGroup_SetVector100(game::lobby::Group* self, void* edx, std::uint32_t other);
void __fastcall LobbyClient_CLobbySession_SetVector60(game::lobby::LobbySession* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall VectorFind_5df140(void* self, void* edx, std::uint32_t value, std::uint32_t unused,
                                           std::uint32_t index);
std::uint32_t __fastcall VectorFind_5df740(void* self, void* edx, std::uint32_t value, std::uint32_t unused,
                                           std::uint32_t index);

using WatcomVoid1Fn = void(__fastcall*)(s3re::watcom::VectorBase* self, void* edx, std::uint32_t a);

// Our replacements called here (S3RE_CALL, game/call.h). The vectors' own
// resize / copy members take their vector types; the shared helpers below
// call them all with Watcom1Fn (S3RE_CALL_AS).
struct PtrVector;
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void* edx, std::uint32_t n);   // string_vector.cpp
void __fastcall StringVector_BaseCopy(VectorBase* self, void* edx, const VectorBase* from);  // string_vector.cpp
std::uint32_t __fastcall LobbyPairVector_BareResize(VectorBase* self, void* edx,
                                                    std::uint32_t n);  // lobby_pair_vectors.cpp
std::uint32_t __fastcall LobbyPairVector_CopyPart(VectorBase* self, void* edx,
                                                  std::uint32_t from);  // lobby_pair_vectors.cpp
std::uint32_t __fastcall LobbyImageVector_BareResize(VectorBase* self, void* edx,
                                                     std::uint32_t n);  // lobby_image_vectors.cpp
std::uint32_t __fastcall LobbyImageVector_CopyPart(VectorBase* self, void* edx,
                                                   std::uint32_t from);  // lobby_image_vectors.cpp
std::uint32_t __fastcall SocketAddressVector_BareResize(VectorBase* self, void* edx,
                                                        std::uint32_t n);  // lobby_pair_vectors.cpp
std::uint32_t __fastcall SocketAddressVector_CopyPart(VectorBase* self, void* edx,
                                                      std::uint32_t other);  // lobby_vector_members.cpp
}  // namespace s3re::watcom

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall WCIsvList_Insert(s3re::watcom::IsvSList* self, void* edx, std::uint32_t node);  // framework/framework_small.cpp
void NoOp();  // ai/ai_constant_slots.cpp (naked)
}  // namespace s3re::game

namespace s3re::watcom {
using WatcomFindFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t value, std::uint32_t unused,
                                                std::uint32_t index);

namespace {

constexpr std::uintptr_t kStatusListNewLink = 0x005e0c80;
constexpr std::uintptr_t kIsvListInsert = 0x0060b430;  // WCIsvList::insert(link)
constexpr std::uintptr_t kErrorHook = 0x0059f200;      // the library's error hook (empty)
constexpr std::uint32_t kStatusLinkBytes = 16;
constexpr std::uint32_t kListLast = 0x08;
constexpr std::uint32_t kListAllocator = 0x10;
constexpr std::uint32_t kSlotFindWithIndex = 3;
constexpr std::uint32_t kFindFirst = 0;  // base_find_with_index's modes (as the callers pass them)
constexpr std::uint32_t kFindIndex = 1;

using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t value, std::uint32_t mode,
                                          std::int32_t* index);

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* Pointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }
std::uint32_t& At(void* self, std::uint32_t offset) {
    return *reinterpret_cast<std::uint32_t*>(static_cast<std::uint8_t*>(self) + offset);
}

std::uint32_t FindWithIndex(void* self, std::uint32_t value, std::uint32_t mode, std::int32_t* index) {
    const auto* const vtable = *static_cast<const std::uintptr_t* const*>(self);
    return reinterpret_cast<FindFn>(vtable[kSlotFindWithIndex])(self, nullptr, value, mode, index);
}

std::uint32_t Assign(Watcom1Fn baseCopy, void* self, std::uint32_t other) {
    baseCopy(self, nullptr, other);
    VectorBase* const vector = static_cast<VectorBase*>(self);
    const VectorBase* const source = static_cast<const VectorBase*>(Pointer(other));
    vector->grow = source->grow;
    vector->length = vector->data != 0 ? source->length : 0;
    return vector->data;
}

std::uint32_t Resize(Watcom1Fn baseResize, void* self, std::uint32_t n) {
    const std::uint32_t result = baseResize(self, nullptr, n);
    VectorBase* const vector = static_cast<VectorBase*>(self);
    if (result != 0 && vector->length > n) {
        vector->length = n;
    }
    return result;
}

// operator= with the self check (see the header).
void AssignFull(Watcom1Fn baseResize, Watcom1Fn baseCopy, VectorBase* vector, std::uint32_t other) {
    if (Word(vector) == other) {
        return;
    }
    if (baseResize(vector, nullptr, 0) != 0 && vector->length != 0) {
        vector->length = 0;
    }
    Assign(baseCopy, vector, other);
}

constexpr std::uint32_t kSlotEquivalent = 2;
constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;  // CLobbySession::IsConnectionLost
constexpr std::uint32_t kGroupVector100 = 0x100;
constexpr std::uint32_t kSessionVector60 = 0x60;

std::uint32_t Find(void* self, std::uint32_t value, std::uint32_t indexOut, std::uint32_t elementSize) {
    VectorBase* const vector = static_cast<VectorBase*>(self);
    auto* const index = static_cast<std::int32_t*>(Pointer(indexOut));
    const auto* const vtable = *static_cast<const std::uintptr_t* const*>(self);
    using EquivalentFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t element, std::uint32_t value);
    for (std::int32_t i = *index; i < static_cast<std::int32_t>(vector->length); ++i) {
        const std::uint32_t element = vector->data + static_cast<std::uint32_t>(i) * elementSize;
        if (reinterpret_cast<EquivalentFn>(vtable[kSlotEquivalent])(self, nullptr, element, value) != 0) {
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
void __fastcall VectorAssignFull_5df2b0(VectorBase* self, void* /*edx*/, std::uint32_t other) {
    AssignFull(S3RE_CALL_AS(0x0040a580, StringVector_Resize, Watcom1Fn),
               S3RE_CALL_AS(0x0040a380, StringVector_BaseCopy, Watcom1Fn), self, other);
}

S3RE_HOOK(0x005df650, VectorAssignFull_5df650, decltype(&VectorAssignFull_5df650), Original_VectorAssignFull_5df650,
          VectorAssignFull_5df650);

// Purpose: assignment of a vector of the lobby code (element type not
// identified).
void __fastcall VectorAssignFull_5df650(VectorBase* self, void* /*edx*/, std::uint32_t other) {
    AssignFull(S3RE_CALL_AS(0x005df470, LobbyPairVector_BareResize, Watcom1Fn),
               S3RE_CALL_AS(0x005e1280, LobbyPairVector_CopyPart, Watcom1Fn), self, other);
}

S3RE_HOOK(0x005dbf00, LobbyClient_CGroup_SetVector100, decltype(&LobbyClient_CGroup_SetVector100), Original_LobbyClient_CGroup_SetVector100,
          LobbyClient_CGroup_SetVector100);

// Purpose: replaces the group's vector at +0x100.
void __fastcall LobbyClient_CGroup_SetVector100(game::lobby::Group* self, void* /*edx*/, std::uint32_t other) {
    auto* const vector = reinterpret_cast<VectorBase*>(reinterpret_cast<std::uint8_t*>(self) + kGroupVector100);
    AssignFull(S3RE_CALL_AS(0x005de720, LobbyImageVector_BareResize, Watcom1Fn),
               S3RE_CALL_AS(0x005e07b0, LobbyImageVector_CopyPart, Watcom1Fn), vector, other);
}

S3RE_HOOK(0x005c5040, LobbyClient_CLobbySession_SetVector60, decltype(&LobbyClient_CLobbySession_SetVector60),
          Original_LobbyClient_CLobbySession_SetVector60, LobbyClient_CLobbySession_SetVector60);

// Purpose: replaces the session's vector at +0x60 (0x24-byte elements),
// unless the connection is lost.
void __fastcall LobbyClient_CLobbySession_SetVector60(game::lobby::LobbySession* self, void* /*edx*/, std::uint32_t other) {
    if (static_cast<std::uint8_t>(
            self->IsConnectionLost()) != 0) {
        return;
    }
    auto* const vector = reinterpret_cast<VectorBase*>(reinterpret_cast<std::uint8_t*>(self) + kSessionVector60);
    AssignFull(S3RE_CALL_AS(0x005deca0, SocketAddressVector_BareResize, Watcom1Fn),
               S3RE_CALL_AS(0x005e11c0, SocketAddressVector_CopyPart, Watcom1Fn), vector, other);
}

S3RE_HOOK(0x005df140, VectorFind_5df140, decltype(&VectorFind_5df140), Original_VectorFind_5df140, VectorFind_5df140);

// Purpose: finds a value in a vector of 0x24-byte elements, from *index on.
std::uint32_t __fastcall VectorFind_5df140(void* self, void* /*edx*/, std::uint32_t value, std::uint32_t /*unused*/,
                                           std::uint32_t index) {
    return Find(self, value, index, 0x24);
}

S3RE_HOOK(0x005df740, VectorFind_5df740, decltype(&VectorFind_5df740), Original_VectorFind_5df740, VectorFind_5df740);

// Purpose: finds a value in a vector of 0x20-byte elements, from *index on.
std::uint32_t __fastcall VectorFind_5df740(void* self, void* /*edx*/, std::uint32_t value, std::uint32_t /*unused*/,
                                           std::uint32_t index) {
    return Find(self, value, index, 0x20);
}

S3RE_HOOK(0x005e0c80, StatusList_NewLink, decltype(&StatusList_NewLink), Original_StatusList_NewLink, StatusList_NewLink);

// Purpose: makes a link of the lobby's status message queue.
std::uint32_t __fastcall StatusList_NewLink(void* self, void* /*edx*/, std::uint32_t value) {
    const std::uint32_t allocator = At(self, kListAllocator);
    void* block;
    if (allocator != 0) {
        using AllocFn = void*(__fastcall*)(std::uint32_t size);
        block = reinterpret_cast<AllocFn>(static_cast<std::uintptr_t>(allocator))(kStatusLinkBytes);
    } else {
        block = msvc6::GameOperatorNew(kStatusLinkBytes);
    }
    auto* const link = static_cast<StatusMessageNode*>(block);
    if (link != nullptr) {
        link->next = 0;
        link->value = *static_cast<const StatusMessage*>(Pointer(value));
    }
    return Word(link);
}

S3RE_HOOK(0x005e1190, StatusLink_Construct, decltype(&StatusLink_Construct), Original_StatusLink_Construct, StatusLink_Construct);

// Purpose: constructor of a status message queue link.
s3re::game::lobby::StatusMessageNode* __fastcall StatusLink_Construct(StatusMessageNode* link, void* /*edx*/, std::uint32_t value) {
    link->next = 0;
    link->value = *static_cast<const StatusMessage*>(Pointer(value));
    return link;
}

S3RE_HOOK(0x005dfef0, StatusList_Append, decltype(&StatusList_Append), Original_StatusList_Append, StatusList_Append);

// Purpose: queues a status message at the end of the list.
std::uint32_t __fastcall StatusList_Append(void* self, void* /*edx*/, std::uint32_t value) {
    const std::uint32_t link = S3RE_CALL(kStatusListNewLink, StatusList_NewLink)(self, nullptr, value);
    if (link == 0) {
        watcom::ErrorHook(self);
        return 0;
    }
    static_cast<IsvSList*>(self)->Insert(link);
    At(self, kListLast) = link;
    return 1;
}

S3RE_HOOK(0x005dfba0, SortedVector_Contains_5dfba0, decltype(&SortedVector_Contains_5dfba0), Original_SortedVector_Contains_5dfba0,
          SortedVector_Contains_5dfba0);

// Purpose: whether a sorted vector holds a value.
std::uint32_t __fastcall SortedVector_Contains_5dfba0(VectorBase* self, void* /*edx*/, std::uint32_t value) {
    std::int32_t index = 0;
    if (self->length == 0) {
        return 0;
    }
    return FindWithIndex(self, value, kFindFirst, &index) != 0 ? 1 : 0;
}

S3RE_HOOK(0x005dfca0, SortedVector_Index_5dfca0, decltype(&SortedVector_Index_5dfca0), Original_SortedVector_Index_5dfca0,
          SortedVector_Index_5dfca0);

// Purpose: where a value sits in a sorted vector (-1: not there).
std::uint32_t __fastcall SortedVector_Index_5dfca0(VectorBase* self, void* /*edx*/, std::uint32_t value) {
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
std::uint32_t __fastcall VectorAssign_5de930(void* self, void* /*edx*/, std::uint32_t other) {
    return Assign(S3RE_CALL_AS(0x005e07b0, LobbyImageVector_CopyPart, Watcom1Fn), self, other);
}

S3RE_HOOK(0x005e00a0, VectorAssign_5e00a0, decltype(&VectorAssign_5e00a0), Original_VectorAssign_5e00a0, VectorAssign_5e00a0);

// Purpose: assignment of a lobby vector (the lobby server list of
// CLobbyClient::GetLobbyServerNames).
std::uint32_t __fastcall VectorAssign_5e00a0(void* self, void* /*edx*/, std::uint32_t other) {
    return Assign(S3RE_CALL_AS(0x005e0cc0, LobbyPairVector_CopyPart, Watcom1Fn), self, other);
}

S3RE_HOOK(0x005e09d0, VectorAssign_5e09d0, decltype(&VectorAssign_5e09d0), Original_VectorAssign_5e09d0, VectorAssign_5e09d0);

// Purpose: assignment of a lobby vector (0x24-byte elements; CLobbySession
// 0x5c5c10).
std::uint32_t __fastcall VectorAssign_5e09d0(void* self, void* /*edx*/, std::uint32_t other) {
    return Assign(S3RE_CALL_AS(0x005e11c0, SocketAddressVector_CopyPart, Watcom1Fn), self, other);
}

S3RE_HOOK(0x005e0a10, VectorResize_5e0a10, decltype(&VectorResize_5e0a10), Original_VectorResize_5e0a10, VectorResize_5e0a10);

// Purpose: resize of a lobby vector (0x24-byte elements), keeping the
// length within the new size.
std::uint32_t __fastcall VectorResize_5e0a10(void* self, void* /*edx*/, std::uint32_t n) {
    return Resize(S3RE_CALL_AS(0x005deca0, SocketAddressVector_BareResize, Watcom1Fn), self, n);
}

S3RE_HOOK(0x005e1140, VectorResize_5e1140, decltype(&VectorResize_5e1140), Original_VectorResize_5e1140, VectorResize_5e1140);

// Purpose: resize of a lobby vector (the lobby server list), keeping the
// length within the new size.
std::uint32_t __fastcall VectorResize_5e1140(void* self, void* /*edx*/, std::uint32_t n) {
    return Resize(S3RE_CALL_AS(0x005e1460, LobbyPairVector_BareResize, Watcom1Fn), self, n);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyContainers: every function on a container (world + 0; CGroup's
// vector at +0x100, the session's at +0x60) with random bytes and an
// argument in the world (+0x100 a value or the other vector, +0x180 for
// CGroup's; now and then the vector itself) or a random size. Callees are
// recording stubs; the vtable's slots 2 and 3 and the list's allocator are
// recording functions of ours (the allocator hands out a block inside the
// world or null; slot 3 writes a random index and returns a random result;
// slot 2 matches now and then). The finds get an element block inside the
// world, a small length and a small start index. Compared: EAX (pointers
// into the world relative; not for the void operator=s), the calls, the
// world bytes; a link from operator new by its bytes.

namespace {

constexpr std::uint32_t kWorldBytes = 0x400;
constexpr std::uint32_t kArgAt = 0x100;
constexpr std::uint32_t kGroupArgAt = 0x180;
constexpr std::uint32_t kIndexAt = 0x1f0;
constexpr std::uint32_t kBlockAt = 0x200;
constexpr std::uint32_t kVtableAt = 0x380;

std::uint32_t g_results[3];
std::uint8_t* g_world = nullptr;
std::vector<std::uint32_t>* g_log = nullptr;

void* __fastcall FakeAllocate(std::uint32_t size) {
    g_log->push_back(0xa110c);
    g_log->push_back(size);
    return g_results[0] % 3 == 0 ? nullptr : g_world + kBlockAt;
}

std::uint32_t __fastcall FakeFind(void* self, void*, std::uint32_t value, std::uint32_t mode, std::int32_t* index) {
    g_log->push_back(0xf1d);
    g_log->push_back(Word(self) - Word(g_world));
    g_log->push_back(value - Word(g_world));
    g_log->push_back(mode);
    g_log->push_back(static_cast<std::uint32_t>(*index));
    *index = static_cast<std::int32_t>(g_results[1]);
    return g_results[2] % 3 == 0 ? 0 : g_results[2];
}

std::uint32_t __fastcall FakeEquivalent(void* self, void*, std::uint32_t element, std::uint32_t value) {
    g_log->push_back(0xe9);
    g_log->push_back(Word(self) - Word(g_world));
    g_log->push_back(element - Word(g_world));
    g_log->push_back(value - Word(g_world));
    g_results[2] = g_results[2] * 1103515245u + 12345u;
    return (g_results[2] >> 16) % 4 == 0 ? g_results[2] | 1 : 0;
}

struct Run {
    std::uint32_t eax = 0;
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> log;
    std::vector<std::uint8_t> world;
    std::uint8_t link[kStatusLinkBytes] = {};
};

// The ops in the order of the table in the tests below.
enum : int {
    kNewLink, kLinkConstruct, kAppend, kContains, kIndex, kAssign1, kAssign2, kAssign3, kResize1, kResize2,
    kAssignFull1, kAssignFull2, kGroupSet, kSessionSet, kFind1, kFind2, kOpCount
};

struct Op {
    const char* name;
    void* original;
    void* ours;
};

struct Inputs {
    std::uint32_t size;
    bool allocator;
    bool self;
    std::uint32_t length;
    std::int32_t startIndex;
    std::uint32_t results[3];
};

std::uint32_t StubResult(game::CGameData*, std::uint32_t, const std::uint32_t*) {
    return g_results[0] % 3 == 0 ? 0u : g_results[0];
}

bool IsPointerArgCallee(std::uintptr_t callee) {
    return callee == kIsvListInsert || callee == kStatusListNewLink || callee == 0x005e07b0 ||
           callee == 0x005e0cc0 || callee == 0x005e11c0 || callee == 0x0040a380 || callee == 0x005e1280;
}

Run RunOne(void* fn, int op, const std::vector<std::uint8_t>& start, const Inputs& in) {
    Run run;
    run.world = start;
    std::uint8_t* const base = run.world.data();
    std::memcpy(g_results, in.results, sizeof(g_results));
    g_world = base;
    g_log = &run.log;
    const std::uint32_t vtable = Word(base + kVtableAt);
    std::memcpy(base, &vtable, 4);
    const std::uint32_t equivalent = Word(reinterpret_cast<void*>(&FakeEquivalent));
    std::memcpy(base + kVtableAt + 4 * kSlotEquivalent, &equivalent, 4);
    const std::uint32_t find = Word(reinterpret_cast<void*>(&FakeFind));
    std::memcpy(base + kVtableAt + 4 * kSlotFindWithIndex, &find, 4);
    const std::uint32_t alloc = in.allocator ? Word(reinterpret_cast<void*>(&FakeAllocate)) : 0;
    if (op <= kAppend) {
        std::memcpy(base + kListAllocator, &alloc, 4);
    }
    const bool finds = op == kFind1 || op == kFind2;
    if (finds) {
        const std::uint32_t data = Word(base + kBlockAt);
        std::memcpy(base + 8, &data, 4);
        std::memcpy(base + 0x14, &in.length, 4);
        std::memcpy(base + kIndexAt, &in.startIndex, 4);
    }
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<game::CGameData*>(base));
        stubs.Install<1, kIsvListInsert>(StubResult);
        stubs.Install<0, kErrorHook>(StubResult);
        if (op == kAppend) {
            stubs.Install<1, kStatusListNewLink>([](game::CGameData*, std::uint32_t, const std::uint32_t*) {
                return g_results[0] % 3 == 0 ? 0u : Word(g_world + kBlockAt);
            });
        }
        stubs.Install<1, 0x005e07b0>(StubResult);
        stubs.Install<1, 0x005e0cc0>(StubResult);
        stubs.Install<1, 0x005e11c0>(StubResult);
        stubs.Install<1, 0x005deca0>(StubResult);
        stubs.Install<1, 0x005e1460>(StubResult);
        stubs.Install<1, 0x0040a580>(StubResult);
        stubs.Install<1, 0x0040a380>(StubResult);
        stubs.Install<1, 0x005df470>(StubResult);
        stubs.Install<1, 0x005e1280>(StubResult);
        stubs.Install<1, 0x005de720>(StubResult);
        stubs.Install<0, kIsConnectionLost>([](game::CGameData*, std::uint32_t, const std::uint32_t*) {
            return g_results[1] % 3 == 0 ? g_results[1] | 1 : g_results[1] & 0xFFFFFF00u;
        });
        void* const self = op == kLinkConstruct ? base + kBlockAt : base;
        if (finds) {
            run.eax = reinterpret_cast<WatcomFindFn>(fn)(self, nullptr, Word(base + kArgAt), in.size,
                                                         Word(base + kIndexAt));
        } else if (op == kResize1 || op == kResize2) {
            run.eax = reinterpret_cast<Watcom1Fn>(fn)(self, nullptr, in.size);
        } else {
            std::uint32_t arg = Word(base + (op == kGroupSet ? kGroupArgAt : kArgAt));
            if (in.self && op >= kAssignFull1 && op <= kSessionSet) {
                const std::uint32_t at[] = {0, 0, kGroupVector100, kSessionVector60};
                arg = Word(base + at[op - kAssignFull1]);
            }
            run.eax = reinterpret_cast<Watcom1Fn>(fn)(self, nullptr, arg);
        }
        run.calls = stubs.Take();
    }
    g_log = nullptr;
    std::memset(base, 0, 4);  // the vtable pointer (absolute)
    std::memset(base + kVtableAt, 0, 0x10);
    if (op <= kAppend) {
        std::memset(base + kListAllocator, 0, 4);
    }
    if (finds) {
        std::memset(base + 8, 0, 4);
    }
    for (auto& call : run.calls) {
        if (IsPointerArgCallee(call.callee)) {
            call.args[0] -= Word(base);
        }
    }
    if (op >= kAssignFull1 && op <= kSessionSet) {
        run.eax = 0;  // void
    } else if (run.eax - Word(base) < kWorldBytes) {
        run.eax = 0x10000000 + (run.eax - Word(base));
    } else if (op == kNewLink && run.eax != 0) {
        std::memcpy(run.link, Pointer(run.eax), kStatusLinkBytes);  // a link from operator new
        msvc6::GameOperatorDelete(Pointer(run.eax));
        run.eax = 0x20000000;
    }
    // The last link written by append: relative.
    if (op == kAppend) {
        std::uint32_t last;
        std::memcpy(&last, base + kListLast, 4);
        if (last - Word(base) < kWorldBytes) {
            last -= Word(base);
            std::memcpy(base + kListLast, &last, 4);
        }
    }
    return run;
}

void Compare(test::Context& ctx, const Op* ops, int cases) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        const int op = static_cast<int>(rng.Below(kOpCount));
        if (rng.Chance(1, 4)) {
            std::memset(start.data() + 0x14, 0, 4);  // an empty vector
        }
        if (rng.Chance(1, 4)) {
            std::memset(start.data() + 8, 0, 4);  // no block
        }
        Inputs in{};
        in.size = rng.Chance(1, 2) ? rng.Below(20) : rng.Next32();
        in.allocator = rng.Chance(1, 2);
        in.self = rng.Chance(1, 6);
        in.length = rng.Below(10);
        in.startIndex = static_cast<std::int32_t>(rng.Below(12)) - 2;
        for (auto& r : in.results) {
            r = rng.Next32();
        }
        const Run a = RunOne(ops[op].original, op, start, in);
        const Run b = RunOne(ops[op].ours, op, start, in);
        bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT(a.log == b.log);
        same &= S3RE_EXPECT(a.world == b.world);
        same &= S3RE_EXPECT_MEM_EQ(a.link, b.link, sizeof(a.link));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  %s case %d", ops[op].name, n);
            return;
        }
    }
}

#define S3RE_OP(fn) {#fn, reinterpret_cast<void*>(Original_##fn), reinterpret_cast<void*>(&fn)}

// Wrong: the resize clamps with a signed compare.
std::uint32_t __fastcall WrongResize(VectorBase* vector, void* /*edx*/, std::uint32_t n) {
    const std::uint32_t result = S3RE_CALL(0x005e1460, LobbyPairVector_BareResize)(vector, nullptr, n);
    if (result != 0 && static_cast<std::int32_t>(vector->length) > static_cast<std::int32_t>(n)) {
        vector->length = n;
    }
    return result;
}

// Wrong: the find starts at 0 instead of *index.
std::uint32_t __fastcall WrongFind(void* self, void* /*edx*/, std::uint32_t value, std::uint32_t /*unused*/,
                                   std::uint32_t index) {
    *static_cast<std::int32_t*>(Pointer(index)) = 0;
    return Find(self, value, index, 0x24);
}

}  // namespace

S3RE_TEST(LobbyContainers_MatchOriginal) {
    const Op ops[kOpCount] = {
        S3RE_OP(StatusList_NewLink),        S3RE_OP(StatusLink_Construct),
        S3RE_OP(StatusList_Append),         S3RE_OP(SortedVector_Contains_5dfba0),
        S3RE_OP(SortedVector_Index_5dfca0), S3RE_OP(VectorAssign_5de930),
        S3RE_OP(VectorAssign_5e00a0),       S3RE_OP(VectorAssign_5e09d0),
        S3RE_OP(VectorResize_5e0a10),       S3RE_OP(VectorResize_5e1140),
        S3RE_OP(VectorAssignFull_5df2b0),   S3RE_OP(VectorAssignFull_5df650),
        S3RE_OP(LobbyClient_CGroup_SetVector100), S3RE_OP(LobbyClient_CLobbySession_SetVector60),
        S3RE_OP(VectorFind_5df140),         S3RE_OP(VectorFind_5df740)};
    Compare(ctx, ops, 8000);
}

S3RE_TEST(LobbyContainers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Op ops[kOpCount] = {};
    for (auto& op : ops) {
        op = {"WrongResize", reinterpret_cast<void*>(Original_VectorResize_5e1140),
              reinterpret_cast<void*>(&WrongResize)};
    }
    ops[kFind1] = ops[kFind2] = {"WrongFind", reinterpret_cast<void*>(Original_VectorFind_5df140),
                                 reinterpret_cast<void*>(&WrongFind)};
    Compare(probe, ops, 500);
    S3RE_EXPECT(probe.failures() > 0);
}

#undef S3RE_OP
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
