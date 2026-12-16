// LobbyClient::CChatMessage's constructor and destructor (Dirk\
// lobbyclient.cpp; layout lobby::ChatMessage in lobby_client_layout.h).
// thiscall; names are ours.
//
// CChatMessage(unk04, unk08, const string& text, unk1c) (0x005dc210, was
//   CChatMessage_5dc210) ret 0x10: unk08, unk04; the text made empty
//   (allocator byte: the low byte of unk04, from its stack slot) and
//   assigned (inlined assign(text, 0, npos), as msvc6::String_AssignSubstr);
//   the vtable 0x657184; unk1c. No exception frame. EAX = this.
// ~CChatMessage (0x005dc350): the vtable; the text erased (inlined _Split
//   and erase(0, npos)) and released (inlined _Tidy(true)). EAX: that
//   _Tidy's (msvc6::detail::TidyFreeReturningEax). Unwinding (0x64b988,
//   state 0): _Tidy(true) 0x401d20 on the text.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using lobby::ChatMessage;
using msvc6::String;

using ChatConstructFn = std::uint32_t(__fastcall*)(s3re::game::lobby::ChatMessage* self, void* edx, std::uint32_t unk04, std::uint32_t unk08,
                                                   const String* text, std::uint32_t unk1c);
using ChatDestroyFn = std::uint32_t(__fastcall*)(s3re::game::lobby::ChatMessage* self, void* edx);

std::uint32_t __fastcall LobbyClient_CChatMessage_ConstructFull(s3re::game::lobby::ChatMessage* self, void* edx, std::uint32_t unk04,
                                                            std::uint32_t unk08, const String* text,
                                                            std::uint32_t unk1c);
void __fastcall LobbyClient_CChatMessage_Destroy(s3re::game::lobby::ChatMessage* self, void* edx);

namespace {


std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

void DestroyText(String* text) {
    msvc6::detail::Erase(text, 0, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(text);
}

}  // namespace

S3RE_HOOK(0x005dc210, LobbyClient_CChatMessage_ConstructFull, ChatConstructFn,
          Original_LobbyClient_CChatMessage_ConstructFull, LobbyClient_CChatMessage_ConstructFull);
S3RE_HOOK(0x005dc350, LobbyClient_CChatMessage_Destroy, decltype(&LobbyClient_CChatMessage_Destroy), Original_LobbyClient_CChatMessage_Destroy,
          LobbyClient_CChatMessage_Destroy);

// Purpose: builds a lobby chat message record (a line of chat text and
// its sender/channel fields).
std::uint32_t __fastcall LobbyClient_CChatMessage_ConstructFull(s3re::game::lobby::ChatMessage* self, void* /*edx*/, std::uint32_t unk04,
                                                            std::uint32_t unk08, const String* text,
                                                            std::uint32_t unk1c) {
    auto* const message = self;
    message->unk08 = unk08;
    message->unk04 = unk04;
    message->text.allocator = static_cast<std::uint8_t>(unk04);
    message->text.ptr = nullptr;
    message->text.len = 0;
    message->text.res = 0;
    msvc6::String_AssignSubstr(&message->text, nullptr, text, 0, msvc6::detail::Npos());
    message->vtable = vtables::kCChatMessage;
    message->unk1c = unk1c;
    return Word(self);
}

// Purpose: destroys a lobby chat message record.
void __fastcall LobbyClient_CChatMessage_Destroy(s3re::game::lobby::ChatMessage* self, void* /*edx*/) {
    auto* const message = self;
    message->vtable = vtables::kCChatMessage;
    __try {
        DestroyText(&message->text);
    } __finally {
        if (AbnormalTermination()) {
            (reinterpret_cast<msvc6::String*>(&message->text))->TidyFree();
        }
    }
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyChatMessage: the constructor and the destructor on a message at
// +0x20 of a 0x80-byte world (random bytes) whose text and a source string
// (+0x60) are built with random texts and counts (no buffer, unshared,
// shared, frozen); the constructor's source is sometimes the message's own
// text. The string calls are real. Compared: EAX (relative), both strings
// by contents, the other bytes.

namespace {

constexpr std::uint32_t kWorldBytes = 0x80;
constexpr std::uint32_t kMessageAt = 0x20;
constexpr std::uint32_t kSourceAt = 0x60;
constexpr std::uint32_t kTextAt = kMessageAt + 0x0c;

struct StringSpec {
    bool none;
    std::uint32_t length;
    std::uint8_t count;
    char text[8];
};

StringSpec RandomSpec(test::Rng& rng) {
    StringSpec spec{};
    spec.none = rng.Chance(1, 6);
    spec.length = rng.Below(6);
    static constexpr std::uint8_t kCounts[] = {0, 0, 0, 1, 2, 0xfd, 0xfe, 0xff};
    spec.count = kCounts[rng.Below(sizeof(kCounts))];
    for (std::uint32_t k = 0; k < spec.length; ++k) {
        spec.text[k] = "ab%\xe4"[rng.Below(4)];
    }
    return spec;
}

void Build(String* s, const StringSpec& spec) {
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
    if (spec.none) {
        return;
    }
    auto* const block = static_cast<char*>(msvc6::GameOperatorNew(spec.length + 2));
    block[0] = static_cast<char>(spec.count);
    std::memcpy(block + 1, spec.text, spec.length);
    block[1 + spec.length] = 0;
    s->ptr = block + 1;
    s->len = spec.length;
    s->res = spec.length;
}

void Contents(const String& s, std::vector<std::uint32_t>* out) {
    out->insert(out->end(), {s.allocator, s.ptr != nullptr ? 1u : 0u, s.len, s.res});
    if (s.ptr != nullptr) {
        out->push_back(static_cast<std::uint8_t>(s.ptr[-1]));
        for (std::uint32_t i = 0; i <= s.len && i < 64; ++i) {
            out->push_back(static_cast<std::uint8_t>(s.ptr[i]));
        }
    }
}

struct Case {
    StringSpec specs[2];
    std::uint32_t args[3];
    bool construct;
    bool selfSource;
};

struct Run {
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> strings;
    std::vector<std::uint8_t> world;
};

Run RunOne(ChatConstructFn construct, ChatDestroyFn destroy, const Case& c, const std::vector<std::uint8_t>& start) {
    Run run;
    static std::vector<std::uint8_t> scratch;
    scratch = start;
    std::uint8_t* const base = scratch.data();
    auto* const text = reinterpret_cast<String*>(base + kTextAt);
    auto* const source = reinterpret_cast<String*>(base + kSourceAt);
    Build(text, c.specs[0]);
    Build(source, c.specs[1]);
    if (c.construct) {
        if (!c.selfSource) {
            text->ptr = nullptr;  // the constructor overwrites the fields
        }
        run.eax = construct(reinterpret_cast<s3re::game::lobby::ChatMessage*>(base + kMessageAt), nullptr, c.args[0], c.args[1], c.selfSource ? text : source,
                            c.args[2]);
    } else {
        run.eax = destroy(reinterpret_cast<s3re::game::lobby::ChatMessage*>(base + kMessageAt), nullptr);
    }
    Contents(*text, &run.strings);
    Contents(*source, &run.strings);
    text->ptr = nullptr;  // leaked: a few bytes per case
    source->ptr = nullptr;
    run.eax = run.eax - Word(base) < kWorldBytes ? run.eax - Word(base) : (run.eax & 0xff) | (run.eax ? 0x100 : 0);
    run.world = scratch;
    return run;
}

void Compare(test::Context& ctx, ChatConstructFn construct, ChatDestroyFn destroy, int cases) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        Case c{};
        c.specs[0] = RandomSpec(rng);
        c.specs[1] = RandomSpec(rng);
        for (auto& arg : c.args) {
            arg = rng.Next32();
        }
        c.construct = rng.Chance(1, 2);
        c.selfSource = rng.Chance(1, 6);
        const Run a = RunOne(Original_LobbyClient_CChatMessage_ConstructFull, test::AnyFunction(Original_LobbyClient_CChatMessage_Destroy), c,
                             start);
        const Run b = RunOne(construct, destroy, c, start);
        bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT(a.strings == b.strings);
        same &= S3RE_EXPECT(a.world == b.world);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (construct %d, self %d)", n, c.construct ? 1 : 0,
                     c.selfSource ? 1 : 0);
            return;
        }
    }
}

// Wrong: the allocator byte from unk08.
std::uint32_t __fastcall WrongConstruct(s3re::game::lobby::ChatMessage* self, void* edx, std::uint32_t unk04, std::uint32_t unk08,
                                        const String* text, std::uint32_t unk1c) {
    const std::uint32_t eax = LobbyClient_CChatMessage_ConstructFull(self, edx, unk04, unk08, text, unk1c);
    static_cast<ChatMessage*>(self)->text.allocator = static_cast<std::uint8_t>(unk08);
    return eax;
}

}  // namespace

S3RE_TEST(LobbyChatMessage_MatchOriginal) {
    Compare(ctx, &LobbyClient_CChatMessage_ConstructFull, test::AnyFunction(&LobbyClient_CChatMessage_Destroy), 4000);
}

S3RE_TEST(LobbyChatMessage_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, test::AnyFunction(&LobbyClient_CChatMessage_Destroy), 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
