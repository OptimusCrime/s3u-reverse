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
//   0x65d240) and a local CImageDescription (Lobby::CImageDescription::CImageDescription); n =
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
// whose construction had begun; ours does the same (UndoOnUnwind, the local
// vector as a C++ object).

#include "game/call.h"
#include "msvc6/allocator_byte.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/compiler.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
::s3re::game::lobby::ImageDescription* __fastcall Lobby_CImageDescription_Construct(::s3re::game::lobby::ImageDescription* self, void*);  // game/framework/framework_helpers.cpp
::s3re::msvc6::String* __fastcall Lobby_CLMMessage21_GetText(s3re::game::framework::CLMGeneric* self, void*,
                                                             ::s3re::msvc6::String* result);  // lobby_message_fields.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyImageVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                                   const ::s3re::game::lobby::ImageDescription* value);  // watcom/lobby_image_vectors.cpp
std::uint32_t __fastcall LobbyImageVector_CopyPart(VectorBase* self, void* edx,
                                                   const VectorBase* from);  // watcom/lobby_image_vectors.cpp
void __fastcall StringVector_BaseCopy(VectorBase* self, void* edx, const VectorBase* from);  // watcom/string_vector.cpp
std::uint32_t __fastcall StringVector_InsertAt(::s3re::watcom::PtrVector* self, void*, std::int32_t index,
                                               const ::s3re::msvc6::String* value);  // watcom/string_vector.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kGetText = 0x005e9fc0;            // Lobby::CLMMessage21::GetText(result)
constexpr std::uintptr_t kImageVectorCopy = 0x005e07b0;       // its base copy
constexpr std::uintptr_t kImageVectorInsertAt = 0x005f4390;   // its insertAt
constexpr std::uintptr_t kImageInit = 0x005ebfb0;             // Lobby::CImageDescription::CImageDescription (CImageDescription())
constexpr std::uintptr_t kStringVectorCopy = 0x0040a380;       // its base copy
constexpr std::uintptr_t kStringVectorInsertAt = 0x004148a0;   // WCValOrderedVector<String>::insertAt

constexpr std::int32_t kFirstField = 4;  // the cursor's start (after the message header's id)

using lobby::ImageDescription;
using lobby::ImageVector;
using TextVector = watcom::WCValOrderedVector<String>;

// erase(0, npos) out of line, then _Tidy(true) inlined.
void DestroyWithCall(String* s) {
    s->Erase(0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// erase(0, npos) and _Tidy(true), both inlined.
void DestroyInline(String* s) {
    msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// The result: constructed empty, a copy of `list`'s elements (`copy`: the
// vectors' base copy), its grow and (with a block) its length.
template <typename Vector, typename Copy>
void CopyResult(Vector* result, const Vector& list, Copy copy) {
    ::new (result) Vector(0, 0);
    copy(result->Plain(), nullptr, list.Plain());
    result->grow = list.grow;
    result->length = result->data != nullptr ? list.length : 0;
}

constexpr std::uintptr_t kListBelowReturnSlot = 0x28;  // the original's local vector: return slot - 0x28

// The copied strings' allocator byte as the original's base copy leaves it.
String& TextOf(String& element) { return element; }
String& TextOf(ImageDescription& element) { return element.name; }
template <typename Vector>
void FixAllocators(Vector* result, const char* returnSlot) {
    const auto allocator = msvc6::AllocatorByteFrom(returnSlot - kListBelowReturnSlot);
    for (std::int32_t i = 0; result->data != nullptr && i < result->filled; ++i) {
        TextOf((*result)[i]).allocator = allocator;
    }
}

}  // namespace

using ReaderFn = VectorBase*(__fastcall*)(void* self, void* edx, VectorBase* result);
VectorBase* __fastcall Lobby_CLMImageList_GetImageList(s3re::game::framework::CLMGeneric* self, void* edx, VectorBase* result);
VectorBase* __fastcall Lobby_CLMTextList_GetTextList(s3re::game::framework::CLMGeneric* self, void* edx, VectorBase* result);
S3RE_HOOK(0x005ec000, Lobby_CLMImageList_GetImageList, decltype(&Lobby_CLMImageList_GetImageList), Original_Lobby_CLMImageList_GetImageList,
          Lobby_CLMImageList_GetImageList);
S3RE_HOOK(0x005ea0f0, Lobby_CLMTextList_GetTextList, decltype(&Lobby_CLMTextList_GetTextList), Original_Lobby_CLMTextList_GetTextList,
          Lobby_CLMTextList_GetTextList);

// Purpose: Reads the lobby server's image list (per image two values and
// a name, probably the images the lobby can show) out of its reply message.
VectorBase* __fastcall Lobby_CLMImageList_GetImageList(s3re::game::framework::CLMGeneric* self, void* /*edx*/, VectorBase* result) {
    ImageVector* const images = watcom::VectorOf<ImageVector>(result);
    const char* const returnSlot = static_cast<const char*>(S3RE_RETURN_ADDRESS_SLOT());
    ImageVector list;
    ImageDescription image;
    String temp;
    bool tempLive = false;
    bool resultBegun = false;
    std::int32_t cursor = kFirstField;
    S3RE_CALL(kImageInit, Lobby_CImageDescription_Construct)(&image, nullptr);
    framework::UndoOnUnwind(
        [&] {
            const auto count = static_cast<std::int32_t>(self->ReadDword(&cursor));
            for (std::int32_t i = count; i > 0; --i) {
                image.id = self->ReadDword(&cursor);
                image.second = self->ReadDword(&cursor);
                tempLive = true;
                const String* read = self->ReadString(&temp, &cursor);
                msvc6::String_AssignSubstr(&image.name, nullptr, read, 0, msvc6::detail::Npos());
                tempLive = false;
                DestroyWithCall(&temp);
                S3RE_CALL(kImageVectorInsertAt, watcom::LobbyImageVector_InsertAt)(
                    list.Plain(), nullptr, static_cast<std::int32_t>(list.length), &image);
            }
            resultBegun = true;
            CopyResult(images, list, S3RE_CALL(kImageVectorCopy, watcom::LobbyImageVector_CopyPart));
            FixAllocators(images, returnSlot);
        },
        [&] {
            if (tempLive) {
                msvc6::String_Destroy(&temp, nullptr);
            }
            if (resultBegun) {
                watcom::DestroyInPlace(images);
            }
            DestroyWithCall(&image.name);
        });
    DestroyWithCall(&image.name);
    return result;
}

// Purpose: Reads a list of texts out of a lobby server message (after its
// first text, which is skipped).
VectorBase* __fastcall Lobby_CLMTextList_GetTextList(s3re::game::framework::CLMGeneric* self, void* /*edx*/, VectorBase* result) {
    TextVector* const texts = watcom::VectorOf<TextVector>(result);
    const char* const returnSlot = static_cast<const char*>(S3RE_RETURN_ADDRESS_SLOT());
    TextVector list;
    String temp;
    bool tempLive = false;
    bool resultBegun = false;
    framework::UndoOnUnwind(
        [&] {
            std::int32_t cursor = kFirstField;
            tempLive = true;
            const String* first = S3RE_CALL(kGetText, Lobby_CLMMessage21_GetText)(self, nullptr, &temp);
            cursor += first->len + 1;
            tempLive = false;
            DestroyWithCall(&temp);
            const auto count = static_cast<std::int32_t>(self->ReadDword(&cursor));
            for (std::int32_t i = count; i > 0; --i) {
                tempLive = true;
                const String* read = self->ReadString(&temp, &cursor);
                S3RE_CALL(kStringVectorInsertAt, watcom::StringVector_InsertAt)(
                    list.Plain(), nullptr, static_cast<std::int32_t>(list.length), read);
                tempLive = false;
                DestroyInline(&temp);
            }
            resultBegun = true;
            CopyResult(texts, list, S3RE_CALL(kStringVectorCopy, watcom::StringVector_BaseCopy));
            FixAllocators(texts, returnSlot);
        },
        [&] {
            if (tempLive) {
                msvc6::String_Destroy(&temp, nullptr);
            }
            if (resultBegun) {
                watcom::DestroyInPlace(texts);
            }
        });
    return result;
}

}  // namespace s3re::game
