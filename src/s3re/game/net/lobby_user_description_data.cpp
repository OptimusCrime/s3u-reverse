// The user description data getters of two lobby messages (Dirk\Lobby.cpp;
// r18-part7; our names): () ret 0, EAX = a pointer into the message's data
// or null.
//   0x005eae00 CLMUpdateGroup::GetUserDescriptionData (was Lobby_sub_5eae00;
//     texts 0x5ea450 / 0x5ea580 / 0x5ea720, the size GetCount 0x5eac10,
//     fixed bytes 0x47, line 1603);
//   0x005ebbb0 CLMMessage33::GetUserDescriptionData (was Lobby_sub_5ebbb0;
//     0x5eb1c0 / 0x5eb2f0 / 0x5eb490, 0x5eb9c0, 0x4f, line 1709).
// pos = fixed + the lengths of the three texts (each read into a temporary:
// the first two destroyed with erase(0, npos) 0x407b10 and _Tidy(true)
// (third, then second), the first with erase and the inlined release). The
// check "GetSize () >= pos + GetUserDescriptionDatasize ()" (signed;
// GetSize 0x6021b0): its two strings are built through temporaries (the
// file "E:\Siedler3\Dirk\Lobby.cpp", then the expression; _Tidy, assign
// 0x4021c0, a substring copy 0x4078a0, assign 0x401d60, both temporaries
// _Tidy(true)) and Lobby::ThrowDataError 0x5ffcc0 throws; the original's
// unwinding destroys them (~string 0x401b60, the expression first). Then:
// with a non-zero size, CheckedAt(GetData(), pos) (0x602580, 0x600f10),
// else null.
// The check strings' allocator bytes are uninitialized stack bytes in the
// original (0 in ours); they are stack objects, and ThrowDataError builds
// its own copies (reimplementation_notes.md, uninitialized stack data).

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
void __fastcall Lobby_ThrowDataError(const ::s3re::msvc6::String* text, const ::s3re::msvc6::String* file,
                                     std::int32_t line);               // game/framework/win32_exceptions.cpp
// game/net/lobby_message_fields.cpp
::s3re::msvc6::String* __fastcall Lobby_CLMUpdateGroup_GetText1(framework::CLMGeneric* self, void*, ::s3re::msvc6::String* result);
::s3re::msvc6::String* __fastcall Lobby_CLMUpdateGroup_GetText2(framework::CLMGeneric* self, void*, ::s3re::msvc6::String* result);
::s3re::msvc6::String* __fastcall Lobby_CLMUpdateGroup_GetText3(framework::CLMGeneric* self, void*, ::s3re::msvc6::String* result);
std::uint32_t __fastcall Lobby_CLMUpdateGroup_GetCount(framework::CLMGeneric* self, void*);
::s3re::msvc6::String* __fastcall Lobby_CLMMessage33_GetText1(framework::CLMGeneric* self, void*, ::s3re::msvc6::String* result);
::s3re::msvc6::String* __fastcall Lobby_CLMMessage33_GetText2(framework::CLMGeneric* self, void*, ::s3re::msvc6::String* result);
::s3re::msvc6::String* __fastcall Lobby_CLMMessage33_GetText3(framework::CLMGeneric* self, void*, ::s3re::msvc6::String* result);
std::uint32_t __fastcall Lobby_CLMMessage33_GetCount(framework::CLMGeneric* self, void*);
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;

using TextFn = decltype(&Lobby_CLMUpdateGroup_GetText1);
using CountFn = decltype(&Lobby_CLMUpdateGroup_GetCount);

// The message's own getters (the original calls them out of line).
struct Layout {
    TextFn text1;
    TextFn text2;
    TextFn text3;
    CountFn size;
    std::uint32_t fixedBytes;
    std::int32_t line;
};

Layout UpdateGroupLayout() {
    return {S3RE_CALL(0x005ea450, Lobby_CLMUpdateGroup_GetText1), S3RE_CALL(0x005ea580, Lobby_CLMUpdateGroup_GetText2), S3RE_CALL(0x005ea720, Lobby_CLMUpdateGroup_GetText3), S3RE_CALL(0x005eac10, Lobby_CLMUpdateGroup_GetCount), 0x47, 1603};
}
Layout Message33Layout() {
    return {S3RE_CALL(0x005eb1c0, Lobby_CLMMessage33_GetText1), S3RE_CALL(0x005eb2f0, Lobby_CLMMessage33_GetText2), S3RE_CALL(0x005eb490, Lobby_CLMMessage33_GetText3), S3RE_CALL(0x005eb9c0, Lobby_CLMMessage33_GetCount), 0x4f, 1709};
}

constexpr std::uintptr_t kGetSize = 0x006021b0;         // CLMGeneric::GetSize
constexpr std::uintptr_t kGetData = 0x00602580;         // CLMGeneric::GetData
constexpr std::uintptr_t kCheckedAt = 0x00600f10;       // CMemoryBlock::CheckedAt(index)
constexpr std::uintptr_t kThrowDataError = 0x005ffcc0;  // Lobby::ThrowDataError(text, file; line)

std::uint32_t TextLength(framework::CLMGeneric* self, TextFn getter, String* temp) {
    return getter(self, nullptr, temp)->len;
}

void EraseAll(String* s) {
    s->Erase(0, msvc6::detail::Npos());
}

// One string of the failed check: target = string(string(text)).
void BuildCheckString(String* target, const char* text) {
    target->allocator = 0;
    msvc6::String_Tidy(target, nullptr, 0);
    String fromText{};
    msvc6::String_Tidy(&fromText, nullptr, 0);
    msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
    const std::uint8_t copyAllocator = 0;
    String copy{};
    const String* made = copy.FromSubstr(&fromText, 0,
                                                                          0xFFFFFFFFu, &copyAllocator);
    msvc6::String_AssignSubstr(target, nullptr, made, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

void FailCheck(std::int32_t line) {
    String file{};
    String expression{};
    BuildCheckString(&file, texts::kLobbyFile.c_str());
    BuildCheckString(&expression, texts::kUserDescriptionFits.c_str());
    S3RE_TRY {
        S3RE_CALL(kThrowDataError, Lobby_ThrowDataError)(&expression, &file, line);
    } S3RE_FINALLY {
        msvc6::String_Destroy(&expression, nullptr);
        msvc6::String_Destroy(&file, nullptr);
    } S3RE_END;
}

const void* GetUserDescriptionData(framework::CLMGeneric* self, const Layout& layout) {
    String first{};
    String second{};
    String third{};
    const std::uint32_t length1 = TextLength(self, layout.text1, &first);
    const std::uint32_t length2 = TextLength(self, layout.text2, &second);
    const std::uint32_t length3 = TextLength(self, layout.text3, &third);
    const std::uint32_t pos = length3 + length2 + length1 + layout.fixedBytes;
    EraseAll(&third);
    msvc6::String_Tidy(&third, nullptr, 1);
    EraseAll(&second);
    msvc6::String_Tidy(&second, nullptr, 1);
    EraseAll(&first);
    if (first.ptr != nullptr) {
        msvc6::detail::Release(first.ptr);
    }
    const std::uint32_t needed = layout.size(self, nullptr) + pos;
    if (static_cast<std::int32_t>((self)->GetSize()) <
        static_cast<std::int32_t>(needed)) {
        FailCheck(layout.line);
    }
    if (layout.size(self, nullptr) == 0) {
        return 0;
    }
    return self->GetData()->CheckedAt(pos);
}

}  // namespace

using GetterFn = const void*(__fastcall*)(framework::CLMGeneric* self, void* edx);

// Purpose: The user description bytes of a lobby group update message
// (after its three texts and fixed fields), or null without any.
const void* __fastcall Lobby_CLMUpdateGroup_GetUserDescriptionData(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return GetUserDescriptionData(self, UpdateGroupLayout());
}

// Purpose: The same for lobby message 33 (another group/user description
// message, probably).
const void* __fastcall Lobby_CLMMessage33_GetUserDescriptionData(s3re::game::framework::CLMGeneric* self, void* /*edx*/) {
    return GetUserDescriptionData(self, Message33Layout());
}

S3RE_HOOK(0x005eae00, Lobby_CLMUpdateGroup_GetUserDescriptionData, decltype(&Lobby_CLMUpdateGroup_GetUserDescriptionData),
          Original_Lobby_CLMUpdateGroup_GetUserDescriptionData, Lobby_CLMUpdateGroup_GetUserDescriptionData);
S3RE_HOOK(0x005ebbb0, Lobby_CLMMessage33_GetUserDescriptionData, decltype(&Lobby_CLMMessage33_GetUserDescriptionData),
          Original_Lobby_CLMMessage33_GetUserDescriptionData, Lobby_CLMMessage33_GetUserDescriptionData);

}  // namespace s3re::game
