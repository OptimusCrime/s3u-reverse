// Watcom vector members of the lobby client (between Dirk\lobbyclient.cpp
// and Dirk\Lobby.cpp) with inlined element copies, the pattern of
// lobby_image_vectors.cpp. Layout in vector_base.h. thiscall; names are
// ours; the library's empty error hook 0x59f200 is left out.
//
// The string-pair vectors (0x20-byte elements, two std::strings at +0 and
// +0x10: WCValOrderedVector<CLMLobbyServerList::CServerData> (0x5df470,
// 0x5e1280) and a second instantiation with the same element (0x5e1460,
// 0x5e0cc0, its insertAt 0x5e0ea0 in server_data_vector.cpp);
// byte-identical code):
// bare_resize(n) (0x005df470 and 0x005e1460) ret 4: keep = min(filled, n)
//   (signed); n != 0: a block of n * 0x20 bytes (operator new 0x61efb9;
//   null: EAX 0, nothing changed), the first `keep` elements copied into it
//   (destination null-checked; both strings get the low byte of n (its stack
//   slot) as allocator byte; the first by _Tidy(false) 0x402170 and
//   assign(x, 0, -1) 0x401d60, the second emptied inline and assign(x, 0,
//   -1)); then each of the `filled` old elements destroyed: the second
//   string by erase(0, npos) 0x407b10 and an inlined _Tidy(true), the first
//   by erase(0, npos) and _Tidy(true) 0x402170; the old block freed;
//   filled = keep, data = the block (0 for n == 0), capacity = n. EAX = 1.
//   Unwinding (0x64c069 / 0x64c3e9): copying the first string DebugLog
//   (a bare `ret`), the second ~string 0x401b60 on the first; destroying
//   the second _Tidy_free 0x401d20 on it and ~string on the first, the
//   first _Tidy_free on it.
// base copy (const vector& from) (0x005e1280 and 0x005e0cc0) ret 4: +4,
//   filled and capacity from `from`; capacity <= 0 (signed): data = 0, EAX
//   = the capacity. Otherwise a block of capacity * 0x20 bytes (null:
//   filled = capacity = 0, EAX 0), the `filled` elements copied (data,
//   filled and `from` re-read; destination null-checked; both strings get
//   the low byte of `from` as allocator byte, are emptied inline and
//   assigned (x, 0, -1) (the first by 0x401d60, the second by the inlined
//   copy, i.e. assign(x, 0, npos))). EAX: the number of copied elements
//   (0 when filled <= 0). Unwinding (0x64c2e4 / 0x64c3a4): the first
//   string DebugLog, the second ~string on the first.
//
// The CSocketAddress vector (0x24-byte elements, net/lobby_socket_address.cpp):
// bare_resize(n) (0x005deca0) ret 4: as above with the copy constructor
//   CSocketAddress(const&) 0x5ecd50 (destination null-checked) and, for each
//   old element, its host name string (+0x14) destroyed inline (erase(0,
//   npos) with _Split, _Tidy(true)). Unwinding (0x64bf81): the copy
//   DebugLog, the string _Tidy_free.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/virtuals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

using msvc6::String;
using game::lobby::ServerData;
using game::lobby::SocketAddress;

using PairVectorFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t a);

std::uint32_t __fastcall LobbyPairVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyPairVector_CopyPart(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);
using PairCopyFn = decltype(&LobbyPairVector_CopyPart);
std::uint32_t __fastcall SocketAddressVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);

namespace {

constexpr std::uint32_t kPairBytes = sizeof(ServerData);        // two strings
constexpr std::uint32_t kAddressBytes = sizeof(SocketAddress);  // Lobby::CSocketAddress
constexpr std::uint32_t kLiteralNpos = 0xFFFFFFFFu;  // the copies pass a literal -1
constexpr std::uintptr_t kDebugLog = 0x00428720;     // DebugLog (a bare `ret` in this build)

// The element at index of a vector's block.
template <typename T>
T* ElementAt(const VectorBase* vector, std::uint32_t index) {
    return static_cast<T*>(vector->data) + index;
}

// (The original passes the vector and the element; DebugLog ignores them.)
void CallDebugLog(const void* vector, const void* element) {
    S3RE_CALL(kDebugLog, game::Hooked_DebugLog)(static_cast<const char*>(vector), element);
}

void CallTidyFree(String* text) {
    text->TidyFree();
}

// The fields of an unbuilt string emptied inline, with an allocator byte.
void MakeEmpty(String* text, std::uint8_t allocator) {
    text->allocator = allocator;
    text->ptr = nullptr;
    text->len = 0;
    text->res = 0;
}

// The second string of a pair made in an unbuilt slot; ~string on the first
// when that throws.
void CopySecond(ServerData* to, const ServerData* from, std::uint8_t allocator, std::uint32_t npos) {
    S3RE_TRY {
        MakeEmpty(&to->address, allocator);
        msvc6::String_AssignSubstr(&to->address, nullptr, &from->address, 0, npos);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::String_Destroy(&to->name, nullptr);
        }
    } S3RE_END;
}

// A pair copied into an unbuilt slot by the bare resize: the first string by
// _Tidy(false) and assign (DebugLog if that throws), the second inline.
void ResizeCopyPair(ServerData* to, const ServerData* from, std::uint8_t allocator, const void* logArg) {
    S3RE_TRY {
        to->name.allocator = allocator;
        msvc6::String_Tidy(&to->name, nullptr, 0);
        msvc6::String_AssignSubstr(&to->name, nullptr, &from->name, 0, kLiteralNpos);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            CallDebugLog(logArg, to);
        }
    } S3RE_END;
    CopySecond(to, from, allocator, kLiteralNpos);
}

// A pair copied into an unbuilt slot by the base copy: both strings emptied
// inline and assigned.
void BaseCopyPair(ServerData* to, const ServerData* from, std::uint8_t allocator, const void* logArg) {
    S3RE_TRY {
        MakeEmpty(&to->name, allocator);
        msvc6::String_AssignSubstr(&to->name, nullptr, &from->name, 0, kLiteralNpos);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            CallDebugLog(logArg, to);
        }
    } S3RE_END;
    CopySecond(to, from, allocator, msvc6::detail::Npos());
}

// The second string of an old pair destroyed: erase(0, npos) (_Tidy_free on
// it, then ~string on the first, if that throws) and an inlined _Tidy(true).
void DestroySecond(ServerData* element) {
    String* const second = &element->address;
    S3RE_TRY {
        S3RE_TRY {
            msvc6::String_Erase(second, nullptr, 0, msvc6::detail::Npos());
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                CallTidyFree(second);
            }
        } S3RE_END;
        msvc6::detail::TidyFreeReturningEax(second);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::String_Destroy(&element->name, nullptr);
        }
    } S3RE_END;
}

// An old pair destroyed.
void DestroyPair(ServerData* element) {
    DestroySecond(element);
    String* const first = &element->name;
    S3RE_TRY {
        msvc6::String_Erase(first, nullptr, 0, msvc6::detail::Npos());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            CallTidyFree(first);
        }
    } S3RE_END;
    msvc6::String_Tidy(first, nullptr, 1);
}

// A CSocketAddress copied into an unbuilt slot (DebugLog if that throws).
void CopyAddress(SocketAddress* to, const SocketAddress* from, const void* logArg) {
    S3RE_TRY {
        to->Copy(from);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            CallDebugLog(logArg, to);
        }
    } S3RE_END;
}

// An old CSocketAddress's host name destroyed inline (_Tidy_free if the
// erase throws).
void DestroyHostName(String* text) {
    S3RE_TRY {
        msvc6::detail::Erase(text, 0, msvc6::detail::Npos());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            CallTidyFree(text);
        }
    } S3RE_END;
    msvc6::detail::TidyFreeReturningEax(text);
}

}  // namespace

// The CServerData vector (insertAt 0x5f40f0, assign 0x5f40b0) and the
// second pair vector (insertAt 0x5e0ea0) share the code.
S3RE_HOOK(0x005df470, ServerDataVector_BareResize, decltype(&LobbyPairVector_BareResize), Original_ServerDataVector_BareResize,
          LobbyPairVector_BareResize);
S3RE_HOOK(0x005e1280, ServerDataVector_CopyPart, decltype(&LobbyPairVector_CopyPart), Original_ServerDataVector_CopyPart,
          LobbyPairVector_CopyPart);
S3RE_HOOK(0x005e1460, LobbyPairVector_BareResize, decltype(&LobbyPairVector_BareResize), Original_LobbyPairVector_BareResize,
          LobbyPairVector_BareResize);
S3RE_HOOK(0x005e0cc0, LobbyPairVector_CopyPart, decltype(&LobbyPairVector_CopyPart), Original_LobbyPairVector_CopyPart,
          LobbyPairVector_CopyPart);
S3RE_HOOK(0x005deca0, SocketAddressVector_BareResize, decltype(&SocketAddressVector_BareResize), Original_SocketAddressVector_BareResize,
          SocketAddressVector_BareResize);

// Purpose: reallocates a lobby vector of string pairs (the server list's
// records, probably) to n entries, keeping the first ones.
std::uint32_t __fastcall LobbyPairVector_BareResize(VectorBase* self, void* /*edx*/, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    ServerData* block = nullptr;
    if (n != 0) {
        block = static_cast<ServerData*>(msvc6::GameOperatorNew(n * kPairBytes));
        if (block == nullptr) {
            return 0;  // (after the library's empty error hook 0x59f200)
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            if (block + i != nullptr) {
                ResizeCopyPair(block + i, ElementAt<ServerData>(self, static_cast<std::uint32_t>(i)),
                               static_cast<std::uint8_t>(n), self);
            }
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        DestroyPair(ElementAt<ServerData>(self, static_cast<std::uint32_t>(i)));
    }
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return 1;
}

// Purpose: copies another string-pair vector into an unbuilt one (the copy
// part of its copy constructor and operator=).
std::uint32_t __fastcall LobbyPairVector_CopyPart(VectorBase* self, void* /*edx*/, const s3re::watcom::VectorBase* from) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = nullptr;
        return self->capacity;
    }
    self->data = msvc6::GameOperatorNew(self->capacity * kPairBytes);
    if (self->data == nullptr) {
        self->filled = 0;
        self->capacity = 0;  // (then the library's empty error hook 0x59f200)
        return 0;
    }
    std::int32_t i = 0;
    for (; i < self->filled; ++i) {
        ServerData* const to = ElementAt<ServerData>(self, static_cast<std::uint32_t>(i));
        if (to != nullptr) {
            // (The allocator byte: the low byte of `from`'s address, in the same stack slot.)
            BaseCopyPair(to, ElementAt<const ServerData>(from, static_cast<std::uint32_t>(i)),
                         msvc6::AllocatorByteFrom(from), from);
        }
    }
    return static_cast<std::uint32_t>(i);
}

// Purpose: reallocates a lobby vector of socket addresses to n entries,
// keeping the first ones.
std::uint32_t __fastcall SocketAddressVector_BareResize(VectorBase* self, void* /*edx*/, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    SocketAddress* block = nullptr;
    if (n != 0) {
        block = static_cast<SocketAddress*>(msvc6::GameOperatorNew(n * kAddressBytes));
        if (block == nullptr) {
            return 0;  // (after the library's empty error hook 0x59f200)
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            if (block + i != nullptr) {
                CopyAddress(block + i, ElementAt<SocketAddress>(self, static_cast<std::uint32_t>(i)), self);
            }
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        DestroyHostName(&ElementAt<SocketAddress>(self, static_cast<std::uint32_t>(i))->host);
    }
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return 1;
}

// ---------------------------------------------------------------------------
// removeAt(index) (0x005e0ab0, was Lobby_sub_5e0ab0) ret 4, on a vector of
// 0x20-byte records (+0 vtable, +4 / +8 dwords, +0xc a std::string, +0x1c a
// dword; the vector of CLobbySession's handler 0x5cbd00, which removes its
// first element). Each element after `index` is assigned one down
// (operator= inlined: the dwords, the string by the inlined assign(x, 0,
// npos), +0x1c), while index < length - 1 (signed, length re-read); then
// the last element's virtual destructor (slot 0, flag 0); length and filled
// drop by one. EAX = the new filled. No unwinding.
// ---------------------------------------------------------------------------

std::uint32_t __fastcall LobbyRecordVector_RemoveAt(VectorBase* self, void* edx, std::int32_t index);
using RecordRemoveFn = decltype(&LobbyRecordVector_RemoveAt);
S3RE_HOOK(0x005e0ab0, LobbyRecordVector_RemoveAt, RecordRemoveFn, Original_LobbyRecordVector_RemoveAt,
          LobbyRecordVector_RemoveAt);

namespace {

constexpr std::uint32_t kRecordBytes = 0x20;

struct LobbyRecord {
    std::uintptr_t vtable;
    std::uint32_t a;
    std::uint32_t b;
    String text;
    std::uint32_t c;
};
static_assert(sizeof(void*) != 4 || sizeof(LobbyRecord) == kRecordBytes, "must match the game's layout");

LobbyRecord* Record(const VectorBase* v, std::int32_t i) {
    return static_cast<LobbyRecord*>(v->data) + i;
}

}  // namespace

// Purpose: removes one record from a lobby session vector, moving the later
// ones down and destroying the last slot.
std::uint32_t __fastcall LobbyRecordVector_RemoveAt(VectorBase* self, void* /*edx*/, std::int32_t index) {
    for (std::int32_t i = index; i < static_cast<std::int32_t>(self->length) - 1; ++i) {
        LobbyRecord* const to = Record(self, i);
        const LobbyRecord* const from = Record(self, i + 1);
        to->a = from->a;
        to->b = from->b;
        msvc6::String_AssignSubstr(&to->text, nullptr, &from->text, 0, msvc6::detail::Npos());
        to->c = from->c;
    }
    LobbyRecord* const last = Record(self, static_cast<std::int32_t>(self->length) - 1);
    game::framework::DestructorOf(last).DeletingDestructor(0);
    --self->length;
    --self->filled;
    return static_cast<std::uint32_t>(self->filled);
}

}  // namespace s3re::watcom
