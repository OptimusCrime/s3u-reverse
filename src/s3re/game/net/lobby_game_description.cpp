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
// (Argument names a, b, c: what the lobby manager passes is not yet known.)

#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>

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

void AppendDword(void* self, std::uint32_t value) {
    reinterpret_cast<void(__fastcall*)(void*, void*, std::uint32_t)>(kAppendDword)(self, nullptr, value);
}

void AppendString(void* self, const String* text) {
    reinterpret_cast<void(__fastcall*)(void*, void*, const String*)>(kAppendString)(self, nullptr, text);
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
    } __except (DestroyAndPass(self)) {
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

using ConstructFn = void*(__fastcall*)(void*, void*, const String*, std::uint32_t, std::uint32_t, std::uint32_t);
using FromDataFn = void*(__fastcall*)(void*, void*, const void*, std::uint32_t);

S3RE_HOOK(0x004504e0, CLMGameDescription_Construct, ConstructFn, Original_CLMGameDescription_Construct,
          CLMGameDescription_Construct);
S3RE_HOOK(0x00450560, CLMGameDescription_ConstructFromData, FromDataFn, Original_CLMGameDescription_ConstructFromData,
          CLMGameDescription_ConstructFromData);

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

int CompareDescriptions(test::Context& ctx, ConstructFn ours, FromDataFn oursFromData, int cases) {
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

}  // namespace

S3RE_TEST(LobbyGameDescription_MatchOriginal) {
    CompareDescriptions(ctx, &CLMGameDescription_Construct, &CLMGameDescription_ConstructFromData, 3000);
}

S3RE_TEST(LobbyGameDescription_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareDescriptions(probe, &WrongConstruct, &CLMGameDescription_ConstructFromData, 500) > 0);
}

}  // namespace s3re::game
