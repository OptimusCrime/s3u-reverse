// Two Watcom vector members of WCValOrderedVector<Lobby::CImageDescription>
// (the vector at LobbyClient::CGroup +0x100; between Dirk\lobbyclient.cpp
// and Dirk\Lobby.cpp). Layout in vector_base.h. The element (0x18 bytes):
// two dwords, then a std::string at +8, all handled inline (no element
// functions). thiscall; names are ours; the library's empty error hook
// 0x59f200 is left out.
//
// bare_resize(n) (0x005de720, was Lobby_sub_5de720) ret 4: keep = min(
//   filled, n) (signed); n != 0: a block of n * 0x18 bytes (operator new
//   0x61efb9; null: EAX 0, nothing changed), the first `keep` elements
//   copied into it (destination null-checked: the two dwords, the string
//   made empty (allocator byte: the low byte of n, from its stack slot) and
//   assigned (0x401d60 (x, 0, npos))); then each of the `filled` old
//   elements' strings destroyed inline (_Split, erase(0, npos), _Tidy(true));
//   the old block freed; filled = keep, data = the block, capacity = n. EAX
//   = 1. Unwinding (0x64bee1): state 0 (an element's copy) DebugLog 0x428720
//   (a bare `ret`, the folded element destructor), state 1 (an old string)
//   _Tidy(true) 0x401d20 on it.
// base copy (const vector& from) (0x005e07b0, was Lobby_sub_5e07b0) ret 4:
//   +4, filled and capacity from `from`; capacity > 0 (signed): a block of
//   capacity * 0x18 bytes (null: filled = capacity = 0, EAX 0), the `filled`
//   elements copied (data and filled re-read, destination null-checked; the
//   string copy-constructed inline with the allocator byte from the low
//   byte of `from`); capacity <= 0: data = 0, EAX = the capacity. EAX:
//   filled after the loop. Unwinding (0x64c2ac): state 0 DebugLog.
// insertAt(index, const CImageDescription* value) (0x005f4390, was
//   Lobby_sub_5f4390; lobby-r16) ret 8: the index clamped to 0..length
//   (signed); a full vector (length == capacity) grows by its step (+0x18;
//   0: EAX 0) through bare_resize above (0: EAX 0), then length is clamped
//   to the new capacity. At the end: the new element (unless its address is
//   null) gets the two dwords and its string made empty (allocator byte:
//   the low byte of the clamped index, which shares its stack slot) and
//   assigned (x, 0, -1). Otherwise the last element is copied into the slot
//   after it the same way (allocator byte: the low byte of that slot's
//   address, kept in the same stack slot; skipped for a null address),
//   elements length-2..index are assigned one up (dwords, assign(x, 0,
//   npos)), and value is assigned to `index` (the dwords; the string by an
//   inlined operator=, i.e. assign(x, 0, npos)). length and filled grow by
//   one. EAX = 1. The unwinding (0x64f2bb) only calls DebugLog (a bare
//   `ret`), so ours has none.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

using msvc6::String;
using game::lobby::ImageDescription;

using ImageVectorFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t a);

std::uint32_t __fastcall LobbyImageVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyImageVector_CopyPart(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);

namespace {

constexpr std::uint32_t kImageBytes = sizeof(ImageDescription);  // Lobby::CImageDescription
constexpr std::uintptr_t kDebugLog = 0x00428720;  // DebugLog (a bare `ret` in this build)

// The element at index of the vector's block.
ImageDescription* ImageAt(const VectorBase* vector, std::uint32_t index) {
    return static_cast<ImageDescription*>(vector->data) + index;
}

// (The original passes the vector and the element; DebugLog ignores them.)
void CallDebugLog(const void* vector, const ImageDescription* element) {
    S3RE_CALL(kDebugLog, game::Hooked_DebugLog)(static_cast<const char*>(vector), element);
}

// An element copied into raw memory: the two dwords, the string made empty
// and assigned (DebugLog if that throws).
void CopyImage(ImageDescription* to, const ImageDescription* from, std::uint8_t allocator, const void* logArg) {
    to->id = from->id;
    to->second = from->second;
    String* const text = &to->name;
    text->allocator = allocator;
    text->ptr = nullptr;
    text->len = 0;
    text->res = 0;
    S3RE_TRY {
        msvc6::String_AssignSubstr(text, nullptr, &from->name, 0, msvc6::detail::Npos());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            CallDebugLog(logArg, to);
        }
    } S3RE_END;
}

// An old element's string destroyed inline (_Tidy(true) 0x401d20 if the
// erase throws).
void DestroyImageText(String* text) {
    S3RE_TRY {
        msvc6::detail::Erase(text, 0, msvc6::detail::Npos());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            text->TidyFree();
        }
    } S3RE_END;
    msvc6::detail::TidyFreeReturningEax(text);
}

}  // namespace

S3RE_HOOK(0x005de720, LobbyImageVector_BareResize, decltype(&LobbyImageVector_BareResize), Original_LobbyImageVector_BareResize,
          LobbyImageVector_BareResize);
S3RE_HOOK(0x005e07b0, LobbyImageVector_CopyPart, decltype(&LobbyImageVector_CopyPart), Original_LobbyImageVector_CopyPart,
          LobbyImageVector_CopyPart);

// Purpose: reallocates the image description list of a lobby group to n
// entries, keeping the first ones.
std::uint32_t __fastcall LobbyImageVector_BareResize(VectorBase* self, void* /*edx*/, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    ImageDescription* block = nullptr;
    if (n != 0) {
        block = static_cast<ImageDescription*>(msvc6::GameOperatorNew(n * kImageBytes));
        if (block == nullptr) {
            return 0;  // (after the library's empty error hook 0x59f200)
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            ImageDescription* const to = block + i;
            if (to != nullptr) {
                CopyImage(to, ImageAt(self, static_cast<std::uint32_t>(i)), static_cast<std::uint8_t>(n), self);
            }
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        DestroyImageText(&ImageAt(self, static_cast<std::uint32_t>(i))->name);
    }
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return 1;
}

// Purpose: copies another image description list into an unbuilt one (the
// copy part of its copy constructor and operator=).
std::uint32_t __fastcall LobbyImageVector_CopyPart(VectorBase* self, void* /*edx*/, const s3re::watcom::VectorBase* from) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = nullptr;
        return self->capacity;
    }
    self->data = msvc6::GameOperatorNew(self->capacity * kImageBytes);
    if (self->data == nullptr) {
        self->filled = 0;
        self->capacity = 0;  // (then the library's empty error hook 0x59f200)
        return 0;
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        ImageDescription* const to = ImageAt(self, static_cast<std::uint32_t>(i));
        if (to != nullptr) {
            // (The allocator byte: the low byte of `from`'s address, in the same stack slot.)
            CopyImage(to, ImageAt(from, static_cast<std::uint32_t>(i)),
                      msvc6::AllocatorByteFrom(from), from);
        }
    }
    return static_cast<std::uint32_t>(self->filled);
}

std::uint32_t __fastcall LobbyImageVector_InsertAt(VectorBase* self, void* edx, std::int32_t index,
                                                   const ImageDescription* value);
using ImageInsertFn = decltype(&LobbyImageVector_InsertAt);
S3RE_HOOK(0x005f4390, LobbyImageVector_InsertAt, ImageInsertFn, Original_LobbyImageVector_InsertAt,
          LobbyImageVector_InsertAt);

namespace {

constexpr std::uintptr_t kImageBareResize = 0x005de720;  // LobbyImageVector_BareResize (ours)
constexpr std::uint32_t kLiteralNpos = 0xFFFFFFFFu;      // the constructor-like copies pass a literal -1

// An element made in an unbuilt slot: the dwords, an empty string with the
// given allocator byte, assign(x, 0, -1).
void ConstructImage(ImageDescription* to, const ImageDescription* from, std::uint8_t allocator) {
    to->id = from->id;
    to->second = from->second;
    String* const text = &to->name;
    text->allocator = allocator;
    msvc6::String_Tidy(text, nullptr, 0);
    msvc6::String_AssignSubstr(text, nullptr, &from->name, 0, kLiteralNpos);
}

// operator= on a built element.
void AssignImage(ImageDescription* to, const ImageDescription* from) {
    to->id = from->id;
    to->second = from->second;
    msvc6::String_AssignSubstr(&to->name, nullptr, &from->name, 0, msvc6::detail::Npos());
}

}  // namespace

// Purpose: inserts a copy of an image description into a lobby group's list
// at a position (the server's image list, 0x5ec000), growing it when full.
std::uint32_t __fastcall LobbyImageVector_InsertAt(VectorBase* self, void* /*edx*/, std::int32_t index,
                                                   const ImageDescription* value) {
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
        if (S3RE_CALL(kImageBareResize, LobbyImageVector_BareResize)(self, nullptr, capacity) == 0) {
            return 0;
        }
        if (self->length > capacity) {
            self->length = capacity;
        }
    }
    const auto at = static_cast<std::uint32_t>(index);
    if (at == self->length) {
        ImageDescription* const slot = ImageAt(self, at);
        if (slot != nullptr) {
            ConstructImage(slot, value, static_cast<std::uint8_t>(index));  // (the index's stack slot)
        }
    } else {
        ImageDescription* const last = ImageAt(self, self->length);
        if (last != nullptr) {
            // (The allocator byte: the low byte of the slot's own address, in the same stack slot.)
            ConstructImage(last, last - 1, msvc6::AllocatorByteFrom(last));
        }
        for (std::int32_t k = static_cast<std::int32_t>(self->length) - 2; k >= index; --k) {
            ImageDescription* const from = ImageAt(self, static_cast<std::uint32_t>(k));
            AssignImage(from + 1, from);
        }
        AssignImage(ImageAt(self, at), value);
    }
    ++self->length;
    ++self->filled;
    return 1;
}

}  // namespace s3re::watcom
