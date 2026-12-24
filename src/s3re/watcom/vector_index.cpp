// Watcom vector operator[] (non-const) of WCValOrderedVector<
// LobbyClient::CChatMessage> (0x20-byte elements; round 13; Volker\
// LogicInit.cpp, used by CLogicThread::PollLobbyChat). Layout in
// vector_base.h. The same template code as PtrVector_Index 0x428ee0, but it
// returns the element's address and grows through its own resize.
//
// 0x005415b0 (index) thiscall ret 4: an index in 0..length-1 gives
//   &data[index]. Otherwise: a non-empty vector clamps the index (below 0:
//   0, else length - 1) after the library's empty error hook 0x59f200; an
//   empty one calls the hook twice, then, without capacity, resize(1)
//   0x44e980 (on failure: returns &data[0] at once; on success the length
//   is clamped to 1, dead here since it is 0), then vtable slot 1 (0) (the
//   "length changed" call), length = 1, and returns &data[0]. The data
//   pointer is read after these calls. We leave the empty hook calls out
//   (as the vector destructors do, vector_base.h).

#include "watcom/vector_base.h"

#include "game/net/lobby_client_layout.h"

#include "game/call.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

// Our replacement called here (S3RE_CALL, game/call.h; watcom/lobby_record_vectors.cpp).
std::uint32_t __fastcall LobbyChatMessageVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);

namespace {

constexpr std::uintptr_t kChatResize = 0x0044e980;  // WCValOrderedVector<CChatMessage>::resize (ours)
constexpr std::uint32_t kChatMessageBytes = 0x20;
static_assert(sizeof(void*) != 4 || sizeof(game::lobby::ChatMessage) == kChatMessageBytes);

game::lobby::ChatMessage* ElementAddress(const VectorBase* self, std::uint32_t index) {
    return static_cast<game::lobby::ChatMessage*>(self->data) + index;
}

std::uint32_t Resize(VectorBase* self, std::uint32_t n) {
    return S3RE_CALL(kChatResize, LobbyChatMessageVector_BareResize)(self, nullptr, n);
}

void LengthChanged(VectorBase* self) {
    self->LengthChanged();
}

}  // namespace

s3re::game::lobby::ChatMessage* __fastcall ChatMessageVector_Index(VectorBase* self, void* edx, std::int32_t index);
using ChatIndexFn = decltype(&ChatMessageVector_Index);

S3RE_HOOK(0x005415b0, ChatMessageVector_Index, ChatIndexFn, Original_ChatMessageVector_Index,
          ChatMessageVector_Index);

// Purpose: Access to an entry of the lobby chat's message list: an index
// outside the list is replaced by the nearest valid one, and an empty list
// first gets one entry.
s3re::game::lobby::ChatMessage* __fastcall ChatMessageVector_Index(VectorBase* self, void* /*edx*/, std::int32_t index) {
    const std::uint32_t length = self->length;
    const std::int32_t last = static_cast<std::int32_t>(length - 1);
    if (index >= 0 && index <= last) {
        return ElementAddress(self, static_cast<std::uint32_t>(index));
    }
    if (length != 0) {
        return ElementAddress(self, index < 0 ? 0 : static_cast<std::uint32_t>(last));
    }
    if (self->capacity == 0) {
        if (Resize(self, 1) == 0) {
            return ElementAddress(self, 0);
        }
        if (self->length > 1) {
            self->length = 1;
        }
    }
    LengthChanged(self);
    self->length = 1;
    return ElementAddress(self, 0);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a vector with random fields and a fake vtable (slot 1 recorded);
// resize is a recording stub that fails or succeeds (then changes data and
// capacity). Compared: EAX, the fields, the calls.
// ---------------------------------------------------------------------------

namespace {

std::vector<std::uint32_t>* g_chatLog = nullptr;
std::uintptr_t g_chatBase = 0;

std::uint32_t __fastcall RecordChatLengthChanged(VectorBase* self, void*, std::uint32_t argument) {
    g_chatLog->insert(g_chatLog->end(),
                      {0x5107u, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self) - g_chatBase),
                       argument});
    return 0x5eed;
}

const void* const kChatVtable[2] = {nullptr, reinterpret_cast<const void*>(&RecordChatLengthChanged)};

struct ChatOutcome {
    const game::lobby::ChatMessage* eax = nullptr;
    VectorBase vector{};
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
};

ChatOutcome RunChat(ChatIndexFn fn, const VectorBase& start, std::int32_t index, bool resizeWorks,
                    std::uint32_t newData) {
    ChatOutcome out;
    out.vector = start;
    g_chatLog = &out.log;
    g_chatBase = reinterpret_cast<std::uintptr_t>(&out.vector);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(nullptr);
        stubs.Install<1, kChatResize>([&](game::CGameData*, std::uint32_t self, const std::uint32_t* args) {
            if (!resizeWorks) {
                return 0u;
            }
            auto* v = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(self));
            v->data = reinterpret_cast<void*>(newData);
            v->capacity = args[0];
            return 1u;
        });
        out.eax = fn(&out.vector, nullptr, index);
        out.calls = stubs.Take();
        for (test::StubCall& call : out.calls) {
            call.self -= static_cast<std::uint32_t>(g_chatBase);
        }
    }
    g_chatLog = nullptr;
    return out;
}

int CompareChat(test::Context& ctx, ChatIndexFn fn, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        VectorBase start{};
        rng.Fill(&start, sizeof(start));
        start.vtable = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(kChatVtable));
        start.capacity = rng.Chance(1, 2) ? 0 : rng.Below(8);
        start.length = rng.Chance(1, 3) ? 0 : rng.Chance(3, 4) ? rng.Below(8) : rng.Next32();
        const std::int32_t index = rng.Chance(4, 5) ? rng.Range(-3, 8) : static_cast<std::int32_t>(rng.Next32());
        const bool resizeWorks = rng.Chance(2, 3);
        const std::uint32_t newData = rng.Next32();
        const ChatOutcome expected = RunChat(Original_ChatMessageVector_Index, start, index, resizeWorks, newData);
        const ChatOutcome actual = RunChat(fn, start, index, resizeWorks, newData);
        bool same = S3RE_EXPECT(expected.eax == actual.eax);
        same = S3RE_EXPECT(std::memcmp(&expected.vector, &actual.vector, sizeof(VectorBase)) == 0) && same;
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        same = S3RE_EXPECT(expected.calls == actual.calls) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (index %d, length %u)", i, index, start.length);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: a too-large index is clamped to the length instead of length - 1.
s3re::game::lobby::ChatMessage* __fastcall WrongChatIndex(VectorBase* self, void* edx, std::int32_t index) {
    if (self->length != 0 && index > static_cast<std::int32_t>(self->length - 1)) {
        return ElementAddress(self, self->length);
    }
    return ChatMessageVector_Index(self, edx, index);
}

}  // namespace

S3RE_TEST(WatcomChatVectorIndex_MatchOriginal) {
    CompareChat(ctx, &ChatMessageVector_Index, 4000);
}

S3RE_TEST(WatcomChatVectorIndex_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareChat(probe, &WrongChatIndex, 400) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
