// Readers of lists in the lobby server's messages (Dirk\Lobby.cpp): each
// builds a local Watcom vector from the message's fields (the protocol's
// readers ReadDword 0x602e20 (this, &cursor) and ReadString 0x602af0
// (this, result, &cursor), cursor starting at 4), then constructs the
// hidden result vector as a copy of it and destroys the local one. thiscall
// (result) ret 4; EAX = result. lobby-r16.
//
// GetImageList (0x005ec000, was Lobby_sub_5ec000; the reply to
//   CLMGetImageList, CLobbySession::vf39 0x5d4e50): a local
//   WCValOrderedVector<CImageDescription> (0x5ddf10 (10, 5), vtable
//   0x65d240) and a local CImageDescription (Lobby::Init_5ebfb0); n =
//   ReadDword; n > 0 (signed) times: the image's dwords +0 and +4 =
//   ReadDword, ReadDword; a string read (ReadString into a temporary),
//   assigned to the image's text (assign(x, 0, npos)), the temporary
//   destroyed (erase(0, npos) 0x407b10, then _Tidy(true) inlined); the image
//   appended (insertAt(length, &image) 0x5f4390). Then the result: 0x5ddf10
//   (0, 0), vtable 0x65d240, base copy 0x5e07b0 from the local vector, grow
//   = its grow, length = its length when the result has a block, else 0;
//   the image's text destroyed (erase 0x407b10, _Tidy(true) inlined); the
//   local vector destroyed (vtable 0x65d268, ~WCBareVectorBase 0x5de5e0).
// GetTextList (0x005ea0f0, was Lobby_sub_5ea0f0; CLobbySession::vf34
//   0x5d8270): a local WCValOrderedVector<String> (0x414510 (10, 5),
//   vtable 0x655440); the message's first text read by
//   CLMMessage21::GetText 0x5e9fc0 into a temporary only to skip it (cursor
//   = 4 + its length + 1), the temporary destroyed (erase 0x407b10, _Tidy
//   (true) inlined); n = ReadDword; n > 0 times: ReadString into a
//   temporary, appended (insertAt(length, &text) 0x4148a0), the temporary
//   destroyed (erase(0, npos) and _Tidy(true) inlined). Then the result:
//   0x414510 (0, 0), vtable 0x655440, base copy 0x40a380, grow, length as
//   above; the local vector destroyed (vtable 0x655a24, ~WCBareVectorBase
//   <String> 0x414770).
// The base copies give each copied string the low byte of `from` (the local
// vector's address) as allocator byte; the original's local vector lies at
// 0x28 below its return address slot in both readers, so ours sets that
// byte afterwards (FixAllocators).
// When a reader throws (a malformed message), the original's unwinding
// destroys the temporary, the image and the local vector, and a result
// whose construction had begun; ours does the same in __finally blocks.

#include "game/call.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <intrin.h>
#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_CLMGeneric_ReadDword(void* self, void*,
                                                    std::int32_t* offset);  // game/net/protocol_messages.cpp
::s3re::msvc6::String* __fastcall Lobby_CLMGeneric_ReadString(
    void* self, void*, ::s3re::msvc6::String* result, std::int32_t* offset);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_Init_5ebfb0(void* self, void*);  // game/framework/framework_helpers.cpp
::s3re::msvc6::String* __fastcall Lobby_CLMMessage21_GetText(void* self, void*,
                                                             ::s3re::msvc6::String* result);  // lobby_message_fields.cpp
}  // namespace s3re::game
namespace s3re::watcom {
::s3re::watcom::VectorBase* __fastcall VectorConstructor_5ddf10(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall LobbyImageVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                                   std::uint32_t value);  // watcom/lobby_image_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_5de5e0(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_414510(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall StringVector_InsertAt(::s3re::watcom::PtrVector* self, void*, std::int32_t index,
                                               const ::s3re::msvc6::String* value);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_414770(::s3re::watcom::VectorBase* self,
                                                       void*);  // watcom/string_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kReadDword = 0x00602e20;          // Lobby::CLMGeneric::ReadDword(&cursor)
constexpr std::uintptr_t kReadString = 0x00602af0;         // Lobby::CLMGeneric::ReadString(result, &cursor)
constexpr std::uintptr_t kGetText = 0x005e9fc0;            // Lobby::CLMMessage21::GetText(result)
constexpr std::uintptr_t kStringErase = 0x00407b10;        // std::string::erase(pos, n)
S3RE_CODE_CONSTANT std::uintptr_t kImageVectorConstruct = S3RE_CODE(0x005ddf10, VectorConstructor_5ddf10);  // WCVectorBase<CImageDescription>(capacity, grow)
constexpr std::uintptr_t kImageVectorDestroy = 0x005de5e0;    // ~WCBareVectorBase<CImageDescription>
S3RE_CODE_CONSTANT std::uintptr_t kImageVectorCopy = S3RE_CODE(0x005e07b0, LobbyImageVector_CopyPart);       // its base copy
constexpr std::uintptr_t kImageVectorInsertAt = 0x005f4390;   // its insertAt
constexpr std::uintptr_t kImageInit = 0x005ebfb0;             // Lobby::Init_5ebfb0 (CImageDescription())
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorConstruct = S3RE_CODE(0x00414510, VectorConstructor_414510);  // WCVectorBase<String>(capacity, grow)
constexpr std::uintptr_t kStringVectorDestroy = 0x00414770;    // ~WCBareVectorBase<String>
S3RE_CODE_CONSTANT std::uintptr_t kStringVectorCopy = S3RE_CODE(0x0040a380, StringVector_BaseCopy);       // its base copy
constexpr std::uintptr_t kStringVectorInsertAt = 0x004148a0;   // WCValOrderedVector<String>::insertAt

constexpr std::uint32_t kFirstField = 4;  // the cursor's start (after the message header's id)
constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrow = 5;

#pragma pack(push, 1)
struct ImageDescription {  // Lobby::CImageDescription (0x18 bytes)
    std::uint32_t f00;
    std::uint32_t f04;
    String text;  // +8
};
#pragma pack(pop)
static_assert(sizeof(ImageDescription) == 0x18);

using Fn1 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uint32_t ReadDword(void* message, std::uint32_t* cursor) {
    return S3RE_CALL(kReadDword, Lobby_CLMGeneric_ReadDword)(message, nullptr,
                                                             reinterpret_cast<std::int32_t*>(cursor));
}

String* ReadString(void* message, String* result, std::uint32_t* cursor) {
    return reinterpret_cast<String*>(static_cast<std::uintptr_t>(Word(S3RE_CALL(
        kReadString, Lobby_CLMGeneric_ReadString)(message, nullptr, reinterpret_cast<msvc6::String*>(result),
                                                  reinterpret_cast<std::int32_t*>(cursor)))));
}

// erase(0, npos) out of line, then _Tidy(true) inlined.
void DestroyWithCall(String* s) {
    S3RE_CALL(kStringErase, msvc6::String_Erase)(reinterpret_cast<msvc6::String*>(s), nullptr, 0,
                                                 msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// erase(0, npos) and _Tidy(true), both inlined.
void DestroyInline(String* s) {
    msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// The result: constructed empty, the vtable, a copy of `list`'s elements,
// its grow and (with a block) its length.
void CopyResult(VectorBase* result, const VectorBase* list, std::uintptr_t construct, std::uint32_t vtable,
                std::uintptr_t copy) {
    reinterpret_cast<Fn2>(construct)(result, nullptr, 0, 0);
    result->vtable = vtable;
    reinterpret_cast<Fn1>(copy)(result, nullptr, Word(list));
    result->grow = list->grow;
    result->length = result->data != 0 ? list->length : 0;
}

constexpr std::uintptr_t kListBelowReturnSlot = 0x28;  // the original's local vector: return slot - 0x28

// The copied strings' allocator byte as the original's base copy leaves it.
void FixAllocators(VectorBase* result, std::uint32_t size, std::uint32_t textAt, std::uintptr_t returnSlot) {
    const auto allocator = static_cast<std::uint8_t>(returnSlot - kListBelowReturnSlot);
    for (std::int32_t i = 0; result->data != 0 && i < result->filled; ++i) {
        reinterpret_cast<String*>(static_cast<std::uintptr_t>(result->data + static_cast<std::uint32_t>(i) * size +
                                                              textAt))
            ->allocator = allocator;
    }
}

}  // namespace

using ReaderFn = VectorBase*(__fastcall*)(void* self, void* edx, VectorBase* result);
VectorBase* __fastcall Lobby_CLMImageList_GetImageList(void* self, void* edx, VectorBase* result);
VectorBase* __fastcall Lobby_CLMTextList_GetTextList(void* self, void* edx, VectorBase* result);
S3RE_HOOK(0x005ec000, Lobby_CLMImageList_GetImageList, ReaderFn, Original_Lobby_CLMImageList_GetImageList,
          Lobby_CLMImageList_GetImageList);
S3RE_HOOK(0x005ea0f0, Lobby_CLMTextList_GetTextList, ReaderFn, Original_Lobby_CLMTextList_GetTextList,
          Lobby_CLMTextList_GetTextList);

// Purpose: Reads the lobby server's image list (per image two values and
// a name, probably the images the lobby can show) out of its reply message.
VectorBase* __fastcall Lobby_CLMImageList_GetImageList(void* self, void* /*edx*/, VectorBase* result) {
    VectorBase list;
    ImageDescription image;
    String temp;
    bool tempLive = false;
    bool resultBegun = false;
    bool done = false;
    S3RE_CALL(kImageVectorConstruct, watcom::VectorConstructor_5ddf10)(
        reinterpret_cast<watcom::VectorBase*>(&list), nullptr, kListCapacity, kListGrow);
    list.vtable = vtables::kWCValOrderedVector_CImageDescription;
    __try {
        std::uint32_t cursor = kFirstField;
        S3RE_CALL(kImageInit, Lobby_Init_5ebfb0)(&image, nullptr);
        __try {
            const auto count = static_cast<std::int32_t>(ReadDword(self, &cursor));
            for (std::int32_t i = count; i > 0; --i) {
                image.f00 = ReadDword(self, &cursor);
                image.f04 = ReadDword(self, &cursor);
                tempLive = true;
                const String* read = ReadString(self, &temp, &cursor);
                msvc6::String_AssignSubstr(&image.text, nullptr, read, 0, msvc6::detail::Npos());
                tempLive = false;
                DestroyWithCall(&temp);
                S3RE_CALL(kImageVectorInsertAt, watcom::LobbyImageVector_InsertAt)(
                    reinterpret_cast<watcom::VectorBase*>(&list), nullptr, list.length, Word(&image));
            }
            resultBegun = true;
            CopyResult(result, &list, kImageVectorConstruct, vtables::kWCValOrderedVector_CImageDescription,
                       kImageVectorCopy);
            FixAllocators(result, sizeof(ImageDescription), 8,
                          reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress()));
            done = true;
        } __finally {
            if (!done) {
                if (tempLive) {
                    msvc6::String_Destroy(&temp, nullptr);
                }
                if (resultBegun) {
                    S3RE_CALL(kImageVectorDestroy, watcom::ElementVectorDestructor_5de5e0)(
                        reinterpret_cast<watcom::VectorBase*>(result), nullptr);
                }
            }
            DestroyWithCall(&image.text);
        }
    } __finally {
        list.vtable = vtables::kWCVectorBase_CImageDescription;
        S3RE_CALL(kImageVectorDestroy, watcom::ElementVectorDestructor_5de5e0)(
            reinterpret_cast<watcom::VectorBase*>(&list), nullptr);
    }
    return result;
}

// Purpose: Reads a list of texts out of a lobby server message (after its
// first text, which is skipped).
VectorBase* __fastcall Lobby_CLMTextList_GetTextList(void* self, void* /*edx*/, VectorBase* result) {
    VectorBase list;
    String temp;
    bool tempLive = false;
    bool resultBegun = false;
    bool done = false;
    S3RE_CALL(kStringVectorConstruct, watcom::VectorConstructor_414510)(
        reinterpret_cast<watcom::VectorBase*>(&list), nullptr, kListCapacity, kListGrow);
    list.vtable = vtables::kWCValOrderedVector_String;
    __try {
        std::uint32_t cursor = kFirstField;
        tempLive = true;
        const String* first = S3RE_CALL(kGetText, Lobby_CLMMessage21_GetText)(self, nullptr, &temp);
        cursor += first->len + 1;
        tempLive = false;
        DestroyWithCall(&temp);
        const auto count = static_cast<std::int32_t>(ReadDword(self, &cursor));
        for (std::int32_t i = count; i > 0; --i) {
            tempLive = true;
            const String* read = ReadString(self, &temp, &cursor);
            S3RE_CALL(kStringVectorInsertAt, watcom::StringVector_InsertAt)(
                reinterpret_cast<watcom::PtrVector*>(&list), nullptr, list.length,
                reinterpret_cast<const msvc6::String*>(read));
            tempLive = false;
            DestroyInline(&temp);
        }
        resultBegun = true;
        CopyResult(result, &list, kStringVectorConstruct, vtables::kWCValOrderedVector_String, kStringVectorCopy);
        FixAllocators(result, sizeof(String), 0, reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress()));
        done = true;
    } __finally {
        if (!done) {
            if (tempLive) {
                msvc6::String_Destroy(&temp, nullptr);
            }
            if (resultBegun) {
                S3RE_CALL(kStringVectorDestroy, watcom::StringVectorDestructor_414770)(
                    reinterpret_cast<watcom::VectorBase*>(result), nullptr);
            }
        }
        list.vtable = vtables::kWCVectorBase_String;
        S3RE_CALL(kStringVectorDestroy, watcom::StringVectorDestructor_414770)(
            reinterpret_cast<watcom::VectorBase*>(&list), nullptr);
    }
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: messages built from random fields (CLMGeneric's block: a header
// dword, a first dword the readers skip, then for the image list n and n records of two dwords and a
// zero-terminated text; for the text list a first text, n and n texts; n
// -1..4; the texts 0..9 random non-zero bytes). Both readers run on the
// same message; compared: EAX (the result), the result's fields (data as
// null or not) and its length elements (dwords, texts by contents and
// lengths). Malformed messages (whose readers throw) are not generated.
// ---------------------------------------------------------------------------

namespace {

#pragma pack(push, 1)
struct MessageBlock {  // Lobby::CMemoryBlock as CLMGeneric holds it (+4)
    std::uint32_t vtable;
    std::uint8_t* data;
    std::uint32_t reserved;
    std::uint32_t used;
};
struct Message {
    std::uint32_t vtable;
    MessageBlock block;
};
#pragma pack(pop)

void PutDword(std::vector<std::uint8_t>* bytes, std::uint32_t value) {
    for (int k = 0; k < 4; ++k) {
        bytes->push_back(static_cast<std::uint8_t>(value >> (8 * k)));
    }
}

void PutText(test::Rng& rng, std::vector<std::uint8_t>* bytes) {
    const std::uint32_t length = rng.Below(10);
    for (std::uint32_t k = 0; k < length; ++k) {
        bytes->push_back(static_cast<std::uint8_t>(1 + rng.Below(255)));
    }
    bytes->push_back(0);
}

std::vector<std::uint8_t> MakeBytes(test::Rng& rng, bool images) {
    std::vector<std::uint8_t> bytes;
    PutDword(&bytes, rng.Next32());  // the header (filled in below)
    PutDword(&bytes, rng.Next32());  // the first field (the readers start after it)
    if (!images) {
        PutText(rng, &bytes);
    }
    const std::int32_t count = rng.Range(-1, 4);
    PutDword(&bytes, static_cast<std::uint32_t>(count));
    for (std::int32_t i = 0; i < count; ++i) {
        if (images) {
            PutDword(&bytes, rng.Next32());
            PutDword(&bytes, rng.Next32());
        }
        PutText(rng, &bytes);
    }
    // The header: the id byte, 0, the message's size (16 bits).
    bytes[1] = 0;
    bytes[2] = static_cast<std::uint8_t>(bytes.size());
    bytes[3] = static_cast<std::uint8_t>(bytes.size() >> 8);
    return bytes;
}

struct Outcome {
    bool sameEax = false;
    VectorBase fields{};
    std::vector<std::uint32_t> contents;
};

void TextContents(const String& s, std::vector<std::uint32_t>* out) {
    out->insert(out->end(), {s.allocator, s.ptr != nullptr ? 1u : 0u, s.len});
    for (std::uint32_t i = 0; s.ptr != nullptr && i <= s.len && i < 64; ++i) {
        out->push_back(static_cast<std::uint8_t>(s.ptr[i]));
    }
}

Outcome RunOne(ReaderFn fn, const std::vector<std::uint8_t>& bytes, bool images) {
    Outcome out;
    Message message{};
    message.block.data = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(static_cast<std::uint32_t>(bytes.size())));
    std::memcpy(message.block.data, bytes.data(), bytes.size());
    message.block.reserved = message.block.used = static_cast<std::uint32_t>(bytes.size());
    VectorBase result{};
    std::memset(&result, 0xCD, sizeof(result));
    out.sameEax = fn(&message, nullptr, &result) == &result;
    out.fields = result;
    out.fields.data = result.data != 0 ? 1 : 0;
    const std::uint32_t size = images ? 0x18 : 0x10;
    for (std::uint32_t i = 0; result.data != 0 && i < result.length && i < 8; ++i) {
        const std::uint32_t element = result.data + i * size;
        if (images) {
            out.contents.push_back(reinterpret_cast<const ImageDescription*>(element)->f00);
            out.contents.push_back(reinterpret_cast<const ImageDescription*>(element)->f04);
            TextContents(reinterpret_cast<const ImageDescription*>(element)->text, &out.contents);
        } else {
            TextContents(*reinterpret_cast<const String*>(element), &out.contents);
        }
    }
    msvc6::GameOperatorDelete(message.block.data);
    return out;  // (the result's block is leaked: a few bytes per case)
}

int Compare(test::Context& ctx, ReaderFn images, ReaderFn texts, int cases) {
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        const bool imageCase = ctx.rng().Chance(1, 2);
        const std::vector<std::uint8_t> bytes = MakeBytes(ctx.rng(), imageCase);
        const Outcome a = RunOne(imageCase ? Original_Lobby_CLMImageList_GetImageList
                                           : Original_Lobby_CLMTextList_GetTextList,
                                 bytes, imageCase);
        const Outcome b = RunOne(imageCase ? images : texts, bytes, imageCase);
        bool same = S3RE_EXPECT(a.sameEax && b.sameEax);
        same &= S3RE_EXPECT_MEM_EQ(&a.fields, &b.fields, sizeof(VectorBase));
        same &= S3RE_EXPECT(a.contents == b.contents);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (%s)", i, imageCase ? "images" : "texts");
            ++failures;
        }
    }
    return failures;
}

// Wrong: the text list keeps the first (skipped) text.
VectorBase* __fastcall WrongTextList(void* self, void* edx, VectorBase* result) {
    Lobby_CLMTextList_GetTextList(self, edx, result);
    if (result->length != 0) {
        result->length -= 1;
    }
    return result;
}

}  // namespace

S3RE_TEST(LobbyMessageReaders_MatchOriginal) {
    Compare(ctx, &Lobby_CLMImageList_GetImageList, &Lobby_CLMTextList_GetTextList, 3000);
}

S3RE_TEST(LobbyMessageReaders_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &Lobby_CLMImageList_GetImageList, &WrongTextList, 300) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
