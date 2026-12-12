// Menus::priv::CLMGameDescription, the lobby message that describes a game
// on offer (Dirk\LobbyManager.cpp; lobbydialogs-r15). A Lobby::CLMGeneric
// (Dirk\protocol.cpp) with its own vtable 0x65718c:
//   CLMGameDescription(name, a, b, c) (0x004504e0): thiscall ret 0x10:
//     CLMGeneric(id 0) (0x601e80), the vtable, then AppendDword a, b,
//     c & 0xff (a byte argument), AppendString name; an exception while
//     appending destroys the CLMGeneric on the way out (as in
//     lobby_messages.cpp). EAX = this.
//   CLMGameDescription(data, size) (0x00450560): thiscall ret 8:
//     CLMGeneric(data, size, 0) (0x601ef0), the vtable. EAX = this.
//   GetName(result) (0x00450590, lobbydialogs-r16): thiscall ret 4, hidden
//     result string: a local string read by CLMGeneric::ReadString
//     (0x602af0) at cursor 12 (behind the three dwords), *result a copy
//     (its allocator byte the low byte of its address, as the original's
//     inlined constructor leaves it), the local destroyed (erase, free).
//     The same code as the protocol text getters (lobby_message_fields.cpp,
//     e.g. CLMChatMessage2::GetText 0x5e2b50). EAX = result.
// (Argument names a, b, c: what the lobby manager passes is not yet known.)

#include "game/call.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_CLMGeneric_WriteDword(void* self, void*,
                                                     std::uint32_t value);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_WriteString(
    void* self, void*, const ::s3re::msvc6::String* s);  // game/net/protocol_messages.cpp
::s3re::msvc6::String* __fastcall Lobby_CLMGeneric_ReadString(
    void* self, void*, ::s3re::msvc6::String* result, std::int32_t* offset);  // game/net/protocol_messages.cpp
}  // namespace s3re::game

namespace s3re::game {

std::uint32_t __fastcall Lobby_CLMGeneric_Construct(void* self, void* edx, std::uint32_t id);
std::uint32_t __fastcall Lobby_CLMGeneric_ConstructFromData(void* self, void* edx, const void* data,
                                                            std::uint32_t size, std::int32_t maxSize);
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void* edx);

namespace {

using msvc6::String;

constexpr std::uintptr_t kAppendDword = 0x006038e0;
constexpr std::uintptr_t kAppendString = 0x00602830;
constexpr std::uint32_t kGameDescriptionId = 0;
constexpr std::uintptr_t kReadString = 0x00602af0;  // CLMGeneric::ReadString(result, cursor*)
constexpr std::int32_t kNameCursor = 12;            // behind the three dwords
constexpr std::uint32_t kStringAll = 0xFFFFFFFF;    // the -1 the copy passes as length

void AppendDword(void* self, std::uint32_t value) {
    S3RE_CALL(kAppendDword, Lobby_CLMGeneric_WriteDword)(self, nullptr, value);
}

void AppendString(void* self, const String* text) {
    S3RE_CALL(kAppendString, Lobby_CLMGeneric_WriteString)(self, nullptr, text);
}

int DestroyAndPass(void* self) {
    Lobby_CLMGeneric_Destroy(self, nullptr);
    return EXCEPTION_CONTINUE_SEARCH;
}

void AppendFields(void* self, const String* name, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    __try {
        AppendDword(self, a);
        AppendDword(self, b);
        AppendDword(self, c & 0xff);
        AppendString(self, name);
    } __finally {
        if (AbnormalTermination()) {
            DestroyAndPass(self);
        }
    }
}

}  // namespace

// Purpose: Builds the lobby message describing a game on offer (its name
// and three values), probably sent when a game is announced in the lobby.
void* __fastcall CLMGameDescription_Construct(void* self, void*, const String* name, std::uint32_t a,
                                              std::uint32_t b, std::uint32_t c) {
    Lobby_CLMGeneric_Construct(self, nullptr, kGameDescriptionId);
    *static_cast<std::uint32_t*>(self) = vtables::kCLMGameDescription;
    AppendFields(self, name, a, b, c);
    return self;
}

// Purpose: Rebuilds a received game description message from its bytes.
void* __fastcall CLMGameDescription_ConstructFromData(void* self, void*, const void* data, std::uint32_t size) {
    Lobby_CLMGeneric_ConstructFromData(self, nullptr, data, size, 0);
    *static_cast<std::uint32_t*>(self) = vtables::kCLMGameDescription;
    return self;
}

// Purpose: Reads the name of the game a received game description message
// describes.
String* __fastcall CLMGameDescription_GetName(void* self, void*, String* result) {
    String text;
    std::int32_t cursor = kNameCursor;
    S3RE_CALL(kReadString, Lobby_CLMGeneric_ReadString)(self, nullptr, &text, &cursor);
    result->allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(result));
    msvc6::String_Tidy(result, nullptr, 0);
    msvc6::String_AssignSubstr(result, nullptr, &text, 0, kStringAll);
    msvc6::String_Destroy(&text, nullptr);
    return result;
}

using ConstructFn = void*(__fastcall*)(void*, void*, const String*, std::uint32_t, std::uint32_t, std::uint32_t);
using FromDataFn = void*(__fastcall*)(void*, void*, const void*, std::uint32_t);
using GetNameFn = String*(__fastcall*)(void*, void*, String*);

S3RE_HOOK(0x004504e0, CLMGameDescription_Construct, ConstructFn, Original_CLMGameDescription_Construct,
          CLMGameDescription_Construct);
S3RE_HOOK(0x00450560, CLMGameDescription_ConstructFromData, FromDataFn, Original_CLMGameDescription_ConstructFromData,
          CLMGameDescription_ConstructFromData);
S3RE_HOOK(0x00450590, CLMGameDescription_GetName, GetNameFn, Original_CLMGameDescription_GetName,
          CLMGameDescription_GetName);

// ---------------------------------------------------------------------------
// Tests: both constructors run by the original and ours on objects with the
// same random bytes and arguments (names random texts, some without a
// buffer; data a message built by the first constructor with its size, or
// null; size 0 would need a maximum, and 0 here always fails the check). Compared: EAX, the vtable, the block's
// vtable, sizes and bytes; the blocks are freed with ~CLMGeneric.
// ---------------------------------------------------------------------------

namespace {

struct MessageObject {
    std::uint32_t vtable;
    std::uint32_t blockVtable;
    std::uint8_t* data;
    std::uint32_t reserved;
    std::uint32_t used;
};
static_assert(sizeof(MessageObject) == 0x14);

String MakeText(test::Rng& rng, char* storage) {
    String text{};
    if (rng.Chance(1, 6)) {
        return text;
    }
    const std::uint32_t length = rng.Below(40);
    for (std::uint32_t k = 0; k < length; ++k) {
        storage[k] = static_cast<char>(1 + rng.Below(255));
    }
    storage[length] = 0;
    text.ptr = storage;
    text.len = length;
    text.res = length;
    return text;
}

bool SameMessage(test::Context& ctx, const MessageObject& a, const MessageObject& b, const void* ra,
                 const void* rb) {
    bool same = S3RE_EXPECT(ra == &a && rb == &b);
    same &= S3RE_EXPECT_EQ(a.vtable, b.vtable);
    same &= S3RE_EXPECT_EQ(a.blockVtable, b.blockVtable);
    same &= S3RE_EXPECT_EQ(a.reserved, b.reserved);
    same &= S3RE_EXPECT_EQ(a.used, b.used);
    if (same && a.used != 0) {
        same &= S3RE_EXPECT_MEM_EQ(a.data, b.data, a.used);
    }
    return same;
}

// GetName on the built message x, by the original and by `ours`: the same
// text, both results returned, the allocator bytes the results' own.
bool SameName(test::Context& ctx, MessageObject& message, GetNameFn ours, test::Rng& rng) {
    String a{}, b{};
    rng.Fill(&a, sizeof(a));
    b = a;
    String* ra = Original_CLMGameDescription_GetName(&message, nullptr, &a);
    String* rb = ours(&message, nullptr, &b);
    bool same = S3RE_EXPECT(ra == &a && rb == &b);
    same &= S3RE_EXPECT_EQ(static_cast<std::uint8_t>(a.allocator - LOBYTE(reinterpret_cast<std::uintptr_t>(&a))),
                           static_cast<std::uint8_t>(b.allocator - LOBYTE(reinterpret_cast<std::uintptr_t>(&b))));
    same &= S3RE_EXPECT_EQ(a.len, b.len);
    same &= S3RE_EXPECT_EQ(a.res, b.res);
    same &= S3RE_EXPECT_EQ(a.ptr == nullptr, b.ptr == nullptr);
    if (same && a.ptr != nullptr) {
        same &= S3RE_EXPECT_MEM_EQ(a.ptr - 1, b.ptr - 1, a.len + 2);
    }
    msvc6::String_Destroy(&a, nullptr);
    msvc6::String_Destroy(&b, nullptr);
    return same;
}

int CompareDescriptions(test::Context& ctx, ConstructFn ours, FromDataFn oursFromData, int cases,
                        GetNameFn oursGetName = &CLMGameDescription_GetName) {
    int failures = 0;
    char storage[48];
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        const String name = MakeText(rng, storage);
        const std::uint32_t a = rng.Next32(), b = rng.Next32(), c = rng.Next32();
        MessageObject x{}, y{};
        rng.Fill(&x, sizeof(x));
        y = x;
        void* rx = Original_CLMGameDescription_Construct(&x, nullptr, &name, a, b, c);
        void* ry = ours(&y, nullptr, &name, a, b, c);
        bool same = SameMessage(ctx, x, y, rx, ry);
        if (same) {
            MessageObject p{}, q{};
            rng.Fill(&p, sizeof(p));
            q = p;
            const void* data = rng.Chance(1, 5) ? nullptr : x.data;
            void* rp = Original_CLMGameDescription_ConstructFromData(&p, nullptr, data, x.used);
            void* rq = oursFromData(&q, nullptr, data, x.used);
            same &= SameMessage(ctx, p, q, rp, rq);
            same &= SameName(ctx, x, oursGetName, rng);
            Lobby_CLMGeneric_Destroy(&p, nullptr);
            Lobby_CLMGeneric_Destroy(&q, nullptr);
        }
        Lobby_CLMGeneric_Destroy(&x, nullptr);
        Lobby_CLMGeneric_Destroy(&y, nullptr);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            ++failures;
        }
    }
    return failures;
}

// Wrong: the third value appended whole.
void* __fastcall WrongConstruct(void* self, void*, const String* name, std::uint32_t a, std::uint32_t b,
                                std::uint32_t c) {
    Lobby_CLMGeneric_Construct(self, nullptr, kGameDescriptionId);
    *static_cast<std::uint32_t*>(self) = vtables::kCLMGameDescription;
    AppendDword(self, a);
    AppendDword(self, b);
    AppendDword(self, c);
    AppendString(self, name);
    return self;
}

// Wrong: the name read at cursor 8.
String* __fastcall WrongGetName(void* self, void*, String* result) {
    String text;
    std::int32_t cursor = 8;
    reinterpret_cast<String*(__fastcall*)(void*, void*, String*, std::int32_t*)>(kReadString)(self, nullptr, &text,
                                                                                            &cursor);
    result->allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(result));
    msvc6::String_Tidy(result, nullptr, 0);
    msvc6::String_AssignSubstr(result, nullptr, &text, 0, kStringAll);
    msvc6::String_Destroy(&text, nullptr);
    return result;
}

}  // namespace

S3RE_TEST(LobbyGameDescription_MatchOriginal) {
    CompareDescriptions(ctx, &CLMGameDescription_Construct, &CLMGameDescription_ConstructFromData, 3000);
}

S3RE_TEST(LobbyGameDescription_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareDescriptions(probe, &WrongConstruct, &CLMGameDescription_ConstructFromData, 500) > 0);
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    S3RE_EXPECT(CompareDescriptions(probe2, &CLMGameDescription_Construct, &CLMGameDescription_ConstructFromData, 500,
                                    &WrongGetName) > 0);
}

}  // namespace s3re::game
