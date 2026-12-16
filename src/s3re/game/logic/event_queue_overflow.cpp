// CEventQueueOverflow: the exception MessageQueue::Push (message_queue.cpp)
// throws when the ring buffer between the logic and the network thread is
// full (RTTI name; source Dirk/DrawInitSurfaces.cpp by the code range). A
// Win32::CRunTimeError with no members of its own (0x18 bytes: vtable
// 0x656b24, virtual-base pointer 0x656b2c, the message at +8). Slot 0 is the
// scalar deleting destructor 0x430440 (already ours), slot 1 Describe.
//
// CEventQueueOverflow::CEventQueueOverflow (0x00430410): (msg, mostDerived)
//   ret 8: if mostDerived, +4 = the vbtable 0x656b2c; CRunTimeError(msg, 0)
//   (0x614c60); +0 = the vtable 0x656b24. EAX = this. (The shape of
//   CTimeout's constructor, win32_throwers.cpp.)
// ~CEventQueueOverflow (0x00430460): the message destroyed (split when
//   shared, erase(0, npos), free; inlined), then ~CObject (0x610330). EAX is
//   ~CObject's (not used by the callers). (The shape of the message
//   destructors in win32_throwers.cpp.)
// CEventQueueOverflow::Describe (0x00430560, slot 1; was ::Message):
//   (string* result) ret 4: result = string("CEventQueueOverflow Die Queue
//   ist voll at: ") + message: the text through two temporaries (_Tidy +
//   assign(text, n), assign(that, 0, -1), assign(that, 0, npos)), operator+
//   (0x4077f0) into a temporary, result _Tidy(false) + assign(it, 0, -1),
//   the temporary and the text destroyed (inlined erase + free). EAX =
//   result.
//
// Allocator bytes: every string Describe builds (the result included) gets
// the low byte of the result pointer: the compiler reads the allocator
// argument from the stack slot of `result`.

#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_CObject_Destroy(void* self, void*);  // framework/win32_classes.cpp

// win32_exceptions.cpp
void* __fastcall Win32_CRunTimeError_Construct(s3re::game::framework::CException* self, void* edx, const msvc6::String* msg,
                                               std::uint32_t mostDerived);

namespace {

using framework::CException;
using msvc6::String;

constexpr std::uintptr_t kObjectDestroy = 0x00610330;  // Win32::CObject::~CObject
constexpr std::uint32_t kWholeString = 0xFFFFFFFFu;    // the literal -1 of assign(that, 0, -1)

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);

CException* AsException(void* self) {
    return static_cast<CException*>(self);
}

}  // namespace

using OverflowConstructFn = void*(__fastcall*)(s3re::game::framework::CException* self, void* edx, const String* msg, std::uint32_t mostDerived);
using OverflowDestroyFn = std::uint32_t(__fastcall*)(s3re::game::framework::CException* self, void* edx);
using OverflowDescribeFn = String*(__fastcall*)(s3re::game::framework::CException* self, void* edx, String* result);

void* __fastcall CEventQueueOverflow_Construct(s3re::game::framework::CException* self, void* edx, const String* msg, std::uint32_t mostDerived);
std::uint32_t __fastcall CEventQueueOverflow_Destroy(s3re::game::framework::CException* self, void* edx);
String* __fastcall CEventQueueOverflow_Describe(s3re::game::framework::CException* self, void* edx, String* result);

S3RE_HOOK(0x00430410, CEventQueueOverflow_Construct, OverflowConstructFn, Original_CEventQueueOverflow_Construct,
          CEventQueueOverflow_Construct);
S3RE_HOOK(0x00430460, CEventQueueOverflow_Destroy, OverflowDestroyFn, Original_CEventQueueOverflow_Destroy,
          CEventQueueOverflow_Destroy);
S3RE_HOOK(0x00430560, CEventQueueOverflow_Describe, OverflowDescribeFn, Original_CEventQueueOverflow_Describe,
          CEventQueueOverflow_Describe);

// Purpose: Constructor of the exception thrown when the message queue
// between the logic and the network thread overflows.
void* __fastcall CEventQueueOverflow_Construct(s3re::game::framework::CException* self, void* /*edx*/, const String* msg,
                                               std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        self->vbase = vbtables::kCEventQueueOverflow;
    }
    Win32_CRunTimeError_Construct(self, nullptr, msg, 0);
    self->vtable = vtables::kCEventQueueOverflow;
    return self;
}

// Purpose: Destructor of the queue-overflow exception (frees its message).
std::uint32_t __fastcall CEventQueueOverflow_Destroy(s3re::game::framework::CException* self, void* /*edx*/) {
    framework::EraseAndFree(&self->message);
    return S3RE_CALL_AS(kObjectDestroy, Win32_CObject_Destroy, ThisFn)(self, nullptr);
}

// Purpose: The text of the queue-overflow exception ("CEventQueueOverflow
// Die Queue ist voll at: <message>", "the queue is full"), for the error
// report.
String* __fastcall CEventQueueOverflow_Describe(s3re::game::framework::CException* self, void* /*edx*/, String* result) {
    // deliberate: the low byte of `result` (see the header)
    const auto allocator = static_cast<std::uint8_t>(reinterpret_cast<std::uintptr_t>(result));
    String head;
    framework::MakeEmpty(&head, allocator);
    framework::AssignThroughAssigns(&head, texts::kEventQueueOverflowAt.c_str(), allocator);
    String whole;
    msvc6::String_ConcatString(&whole, &head, &self->message);
    framework::MakeEmpty(result, allocator);
    msvc6::String_AssignSubstr(result, nullptr, &whole, 0, kWholeString);
    framework::EraseAndFree(&whole);
    framework::EraseAndFree(&head);
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: an object with guard bytes (random bytes), a message string without
// a buffer or with one (count byte 0, shared, frozen; lengths 0..40), the
// constructor with mostDerived 0, 1 or random, Describe into a result at a
// random offset of a buffer (its allocator byte follows the pointer), the
// destructor. Compared: EAX (relative), the object bytes with the strings by
// contents and sharing, the result string, and the count bytes of the
// argument buffers that survive.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kGuard = 8;
constexpr std::size_t kObjectBytes = 0x18;

struct Functions {
    OverflowConstructFn construct;
    OverflowDestroyFn destroy;
    OverflowDescribeFn describe;
};

struct MessageSpec {
    bool none = false;
    std::uint8_t count = 0;
    std::uint8_t allocator = 0;
    std::uint32_t length = 0;
    char text[48] = {};
};

MessageSpec RandomMessage(test::Rng& rng) {
    MessageSpec spec;
    spec.none = rng.Chance(1, 8);
    static constexpr std::uint8_t kCounts[] = {0, 0, 1, 2, 0xfd, 0xfe, 0xff};
    spec.count = kCounts[rng.Below(sizeof(kCounts))];
    spec.allocator = static_cast<std::uint8_t>(rng.Next32());
    spec.length = rng.Chance(1, 6) ? 0 : rng.Below(41);
    for (std::uint32_t k = 0; k < spec.length; ++k) {
        spec.text[k] = static_cast<char>(1 + rng.Below(255));
    }
    return spec;
}

String Build(const MessageSpec& spec) {
    String s{};
    s.allocator = spec.allocator;
    if (spec.none) {
        return s;
    }
    auto* block = static_cast<char*>(msvc6::GameOperatorNew(spec.length + 2));
    block[0] = static_cast<char>(spec.count);
    std::memcpy(block + 1, spec.text, spec.length);
    block[1 + spec.length] = 0;
    s.ptr = block + 1;
    s.len = spec.length;
    s.res = spec.length;
    return s;
}

// A string's observable state: null or not, shared with `source` or not,
// lengths, allocator, count byte and text.
struct StringView {
    bool null = true, shared = false;
    std::uint32_t len = 0, res = 0;
    std::uint8_t allocator = 0, count = 0;
    std::vector<char> text;
    bool operator==(const StringView&) const = default;
};

StringView View(const String& s, const char* source) {
    StringView v;
    v.null = s.ptr == nullptr;
    v.shared = source != nullptr && s.ptr == source;
    v.len = s.len;
    v.res = s.res;
    v.allocator = s.allocator;
    if (s.ptr != nullptr) {
        v.count = static_cast<std::uint8_t>(s.ptr[-1]);
        v.text.assign(s.ptr, s.ptr + s.len + 1);
    }
    return v;
}

// The count byte of an argument buffer that survives the call.
std::uint32_t SurvivingCount(const char* buffer, std::uint8_t count) {
    if (buffer == nullptr || count == 0 || count >= 0xfe) {  // noqa-style: string count byte markers
        return 0xffff;
    }
    return static_cast<std::uint8_t>(buffer[-1]);
}

struct Run {
    std::uint32_t eax = 0;
    std::uint8_t bytes[kObjectBytes + 2 * kGuard] = {};
    StringView message, result;
    std::uint32_t argumentCount = 0;
};

Run RunOnce(const Functions& f, int op, const std::uint8_t* initial, const MessageSpec& spec,
            std::uint32_t mostDerived, std::uint32_t resultOffset) {
    Run run;
    std::memcpy(run.bytes, initial, sizeof(run.bytes));
    std::uint8_t* const object = run.bytes + kGuard;
    String argument = Build(spec);
    String& member = AsException(object)->message;
    const char* source = argument.ptr;
    alignas(4) std::uint8_t resultArea[sizeof(String) + 8];
    std::memset(resultArea, 0xcc, sizeof(resultArea));
    auto* result = reinterpret_cast<String*>(resultArea + resultOffset);
    if (op == 0) {
        run.eax = reinterpret_cast<std::uint32_t>(f.construct(reinterpret_cast<s3re::game::framework::CException*>(object), nullptr, &argument, mostDerived)) -
                  reinterpret_cast<std::uint32_t>(object);
        run.argumentCount = SurvivingCount(argument.ptr, spec.count);
    } else {
        std::memcpy(&member, &argument, sizeof(String));
        if (op == 1) {
            f.destroy(reinterpret_cast<s3re::game::framework::CException*>(object), nullptr);  // EAX: ~CObject's, not used
            run.argumentCount = SurvivingCount(source, spec.count);
        } else {
            run.eax = reinterpret_cast<std::uint32_t>(f.describe(reinterpret_cast<s3re::game::framework::CException*>(object), nullptr, result)) -
                      reinterpret_cast<std::uint32_t>(result);
            run.result = View(*result, source);
            run.argumentCount = SurvivingCount(source, spec.count);
        }
    }
    if (op != 1) {
        run.message = View(member, source);
        std::memset(&member.ptr, 0, sizeof(member.ptr));  // compared by contents above
    }
    return run;
}

bool CompareOnce(test::Context& ctx, const Functions& ours, int index) {
    test::Rng& rng = ctx.rng();
    const int op = static_cast<int>(rng.Below(3));
    std::uint8_t initial[kObjectBytes + 2 * kGuard];
    rng.Fill(initial, sizeof(initial));
    const MessageSpec spec = RandomMessage(rng);
    const std::uint32_t mostDerived = rng.Chance(1, 3) ? 0 : (rng.Chance(1, 2) ? 1 : rng.Next32());
    const std::uint32_t resultOffset = rng.Below(9);
    const Functions originals{Original_CEventQueueOverflow_Construct, Original_CEventQueueOverflow_Destroy,
                              Original_CEventQueueOverflow_Describe};
    const Run a = RunOnce(originals, op, initial, spec, mostDerived, resultOffset);
    const Run b = RunOnce(ours, op, initial, spec, mostDerived, resultOffset);
    bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
    same &= S3RE_EXPECT_MEM_EQ(a.bytes, b.bytes, sizeof(a.bytes));
    same &= S3RE_EXPECT(a.message == b.message);
    same &= S3RE_EXPECT(a.result == b.result);
    same &= S3RE_EXPECT_EQ(a.argumentCount, b.argumentCount);
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  case %d, op %d, length %u, count %u, none %d, mostDerived %08x", index, op,
                 spec.length, spec.count, spec.none, mostDerived);
    }
    return same;
}

void Compare(test::Context& ctx, const Functions& ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        if (!CompareOnce(ctx, ours, i)) {
            return;
        }
    }
}

// Wrong: the result's allocator byte is 0.
String* __fastcall WrongOverflowDescribe(s3re::game::framework::CException* self, void* edx, String* result) {
    CEventQueueOverflow_Describe(self, edx, result);
    result->allocator = 0;
    return result;
}

// Wrong: mostDerived is ignored.
void* __fastcall WrongConstruct(s3re::game::framework::CException* self, void* edx, const String* msg, std::uint32_t /*mostDerived*/) {
    return CEventQueueOverflow_Construct(self, edx, msg, 1);
}

}  // namespace

S3RE_TEST(EventQueueOverflow_MatchOriginal) {
    Compare(ctx, {&CEventQueueOverflow_Construct, &CEventQueueOverflow_Destroy, &CEventQueueOverflow_Describe},
            6000);
}

S3RE_TEST(EventQueueOverflow_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Compare(probe, {&CEventQueueOverflow_Construct, &CEventQueueOverflow_Destroy, &WrongOverflowDescribe}, 600);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 2, /*quiet=*/true);
        Compare(probe, {&WrongConstruct, &CEventQueueOverflow_Destroy, &CEventQueueOverflow_Describe}, 600);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
