// Lobby::CLMIdList::GetIds (0x005e9b70, Dirk\Lobby.cpp; was Lobby_sub_5e9b70;
// r18-part7; our name): (hidden result WCValSortedVector<unsigned int>*)
// ret 4, on a lobby server message holding a counted list of dwords.
//
// A local WCValSortedVector<unsigned int> (0x44ce10(10, 5), vtable
// 0x6571b8). Checks (Lobby.cpp; ThrowDataError 0x5ffcc0 with the two strings
// of a failed check, each built as string(string(text)) through two
// temporaries; the original's unwinding destroys the expression, the file
// (~string 0x401b60) and the local vector (0x457a10)):
//   GetSize () >= 12 (line 1337, text 0x7a280c);
//   n = the dword at CheckedAt(GetData(), 8);
//   GetSize () == n * 4 + 12 (line 1340, text 0x7a27a0).
// For n > 0 (signed) dwords from offset 12: the sorted insert 0x5f3fc0
// (&value). The result: copy constructed from the local (0x5f3cc0); the
// local destroyed (vtable 0x6571b8, 0x5de2d0). EAX = result.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "watcom/vector_base.h"
#include "watcom/vector_lifetime.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void __fastcall Lobby_ThrowDataError(const ::s3re::msvc6::String* text, const ::s3re::msvc6::String* file,
                                     std::int32_t line);               // game/framework/win32_exceptions.cpp
}  // namespace s3re::game
namespace s3re::watcom {
::s3re::watcom::VectorBase* __fastcall VectorConstructor_44ce10(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/vectors_values.cpp
std::uint32_t __fastcall DwordSortedVectorInsert(::s3re::watcom::VectorBase* self, void*,
                                                 const std::uint32_t* value);  // watcom/vector_insert.cpp
::s3re::watcom::VectorBase* __fastcall VectorCopy_5f3cc0(
    ::s3re::watcom::VectorBase* self, void*, const ::s3re::watcom::VectorBase* from);  // watcom/vectors_values.cpp
std::uint32_t __fastcall VectorDestructor_5de2d0(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/vectors_values.cpp
std::uint32_t __fastcall VectorDestructor_457a10(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/vectors_values.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using msvc6::String;
using watcom::VectorBase;

constexpr std::uintptr_t kSortedInsert = 0x005f3fc0;     // WCValSortedVector<unsigned int>::insert(&v)
constexpr std::uintptr_t kVectorCopy = 0x005f3cc0;       // its copy constructor
constexpr std::uintptr_t kListUnwind = 0x00457a10;       // the local's destructor (unwinding)
constexpr std::uintptr_t kThrowDataError = 0x005ffcc0;   // Lobby::ThrowDataError(text, file; line)

constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::uint32_t kCountOffset = 8;
constexpr std::uint32_t kFirstId = 12;
constexpr std::int32_t kLineHasCount = 1337;
constexpr std::int32_t kLineSizeMatches = 1340;

std::uint32_t DwordAt(framework::CLMGeneric* message, std::uint32_t offset) {
    std::uint32_t value;
    std::memcpy(&value, message->GetData()->CheckedAt(offset), sizeof(value));
    return value;
}

// target = string(string(text)) (the allocator bytes are uninitialized
// stack bytes in the original; 0 here).
void BuildCheckString(String* target, const char* text) {
    const std::uint8_t allocator = 0;
    target->allocator = allocator;
    msvc6::String_Tidy(target, nullptr, 0);
    String fromText{};
    String copy{};
    const String* made = fromText.FromText(text, &allocator);
    made = copy.FromSubstr(made, 0, 0xFFFFFFFFu, &allocator);
    msvc6::String_AssignSubstr(target, nullptr, made, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

void FailCheck(const GameText& expressionText, std::int32_t line) {
    String file{};
    String expression{};
    BuildCheckString(&file, texts::kLobbyFile.c_str());
    BuildCheckString(&expression, expressionText.c_str());
    S3RE_TRY {
        S3RE_CALL(kThrowDataError, Lobby_ThrowDataError)(&expression, &file, line);
    } S3RE_FINALLY {
        msvc6::String_Destroy(&expression, nullptr);
        msvc6::String_Destroy(&file, nullptr);
    } S3RE_END;
}

}  // namespace

// Purpose: Reads the ids listed in a lobby server message into a sorted
// vector (which list this message carries is not known yet).
VectorBase* __fastcall Lobby_CLMIdList_GetIds(framework::CLMGeneric* self, void* /*edx*/, VectorBase* result) {
    VectorBase list;
    bool done = false;
    watcom::ConstructVectorOf<watcom::WCValSortedVector<unsigned>>(&list, kListCapacity, kListGrow);
    S3RE_TRY {
        if (self->GetSize() < kFirstId) {
            FailCheck(texts::kIdListHasCount, kLineHasCount);
        }
        const std::uint32_t count = DwordAt(self, kCountOffset);
        if (self->GetSize() != count * 4 + kFirstId) {
            FailCheck(texts::kIdListSizeMatches, kLineSizeMatches);
        }
        std::uint32_t offset = kFirstId;
        for (auto left = static_cast<std::int32_t>(count); left > 0; --left) {
            std::uint32_t value = DwordAt(self, offset);
            S3RE_CALL(kSortedInsert, watcom::DwordSortedVectorInsert)(
                &list, nullptr,
                &value);
            offset += 4;
        }
        S3RE_CALL(kVectorCopy, watcom::VectorCopy_5f3cc0)(result, nullptr,
                                                          &list);
        done = true;
    } S3RE_FINALLY {
        if (done) {
            watcom::DestroyVectorOf<watcom::WCValSortedVector<unsigned>>(&list);
        } else {
            S3RE_CALL(kListUnwind, watcom::VectorDestructor_457a10)(&list,
                                                                    nullptr);
        }
    } S3RE_END;
    return result;
}

using GetIdsFn = decltype(&Lobby_CLMIdList_GetIds);
S3RE_HOOK(0x005e9b70, Lobby_CLMIdList_GetIds, GetIdsFn, Original_Lobby_CLMIdList_GetIds, Lobby_CLMIdList_GetIds);

}  // namespace s3re::game
