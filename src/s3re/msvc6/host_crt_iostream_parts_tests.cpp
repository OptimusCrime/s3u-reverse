// The old iostream classes (host_crt_iostream.cpp) as whole objects and as
// parts of larger ones, compared with S3.EXE's own functions: the
// constructors with the hidden "most derived" flag set and 0, the destructors
// of the own part, the deleting destructors, C++'s own destruction of a whole
// object, and a constructor that is left by an exception (its bases must be
// destroyed, the ios only when the constructor built it). These are what
// msvc6/virtual_base.h promises for a class with a virtual base; the streams'
// output and input is host_crt_iostream_tests.cpp's.
//
// Each case runs both sides on the same memory (an arena of random bytes with
// the stream, its buffer objects, a derived class's vbtables), so pointers
// compare as they are. The _mtlock family and the game's operator new / delete
// are recording stubs, the stream buffers' own functions are
// S3.EXE's on both sides. Compared: EAX, every byte, the calls, the number of
// ios objects.

#include "test/difftest.h"

#if S3RE_WITH_TESTS

#include "game/globals.h"
#include "msvc6/game_heap.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/host_crt_iostream_test_support.h"
#include "test/callee_stub.h"

#include <cstring>
#include <vector>

namespace s3re::msvc6::old_ios {

// host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_Ctor(Ostream* self, void* edx, Streambuf* buffer, std::int32_t mostDerived);
void __fastcall Host_Ostream_Dtor(IosPlaceOf<Ostream>* self, void* edx);
Ostream* __fastcall Host_Ostream_DeletingDtor(IosPlaceOf<Ostream>* self, void* edx, std::uint32_t flags);
OstreamWithassign* __fastcall Host_OstreamWithassign_Ctor(OstreamWithassign* self, void* edx, Streambuf* buffer,
                                                          std::int32_t mostDerived);
void __fastcall Host_OstreamWithassign_Dtor(IosPlaceOf<OstreamWithassign>* self, void* edx);
OstreamWithassign* __fastcall Host_OstreamWithassign_DeletingDtor(IosPlaceOf<OstreamWithassign>* self, void* edx,
                                                                  std::uint32_t flags);
Ofstream* __fastcall Host_Ofstream_Ctor(Ofstream* self, void* edx, std::int32_t mostDerived);
void __fastcall Host_Ofstream_Dtor(IosPlaceOf<Ofstream>* self, void* edx);
Ofstream* __fastcall Host_Ofstream_DeletingDtor(IosPlaceOf<Ofstream>* self, void* edx, std::uint32_t flags);
Ostrstream* __fastcall Host_Ostrstream_Ctor(Ostrstream* self, void* edx, char* text, std::int32_t size,
                                            std::int32_t mode, std::int32_t mostDerived);
void __fastcall Host_Ostrstream_Dtor(IosPlaceOf<Ostrstream>* self, void* edx);
Ostrstream* __fastcall Host_Ostrstream_DeletingDtor(IosPlaceOf<Ostrstream>* self, void* edx, std::uint32_t flags);
Istream* __fastcall Host_Istream_Ctor(Istream* self, void* edx, Streambuf* buffer, std::int32_t mostDerived);
void __fastcall Host_Istream_Dtor(IosPlaceOf<Istream>* self, void* edx);
Istream* __fastcall Host_Istream_DeletingDtor(IosPlaceOf<Istream>* self, void* edx, std::uint32_t flags);
Iostream* __fastcall Host_Iostream_Ctor(Iostream* self, void* edx, Streambuf* buffer, std::int32_t mostDerived);
void __fastcall Host_Iostream_Dtor(IosPlaceOf<Iostream>* self, void* edx);
Iostream* __fastcall Host_Iostream_DeletingDtor(IosPlaceOf<Iostream>* self, void* edx, std::uint32_t flags);
Fstream* __fastcall Host_Fstream_Ctor(Fstream* self, void* edx, std::int32_t mostDerived);
void __fastcall Host_Fstream_Dtor(IosPlaceOf<Fstream>* self, void* edx);
Fstream* __fastcall Host_Fstream_DeletingDtor(IosPlaceOf<Fstream>* self, void* edx, std::uint32_t flags);

// The mistake docs/virtual_bases_plan.md warns of: the vbtable stored in the
// constructor's body, where it also replaces a derived class's.
#pragma pack(push, 1)
struct WrongOstream : virtual Ios {
    explicit WrongOstream(Streambuf* buffer);
    std::int32_t floatUsed;
};
#pragma pack(pop)
WrongOstream::WrongOstream(Streambuf* buffer) : Ios(FromMostDerived{}) {
    S3RE_PART_FUNCTION(WrongOstream_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(static_cast<Ios*>(this), kOldOstream);
    CallThis<void>(addr::kIosInit, static_cast<Ios*>(this), buffer);
    floatUsed = 0;
    S3RE_ORIGINAL_VBTABLE(this, 0, kOldOstream);  // last, so that nothing follows it to a random ios
}
extern "C" WrongOstream* __fastcall WrongOstream_ConstructPart(WrongOstream* self, S3RE_PART_EDX(void* edx) Streambuf* buffer,
                                                               std::int32_t mostDerived) noexcept(false);

namespace {

constexpr std::size_t kArenaBytes = 0x300;
constexpr std::size_t kObjectAt = 0x20;
constexpr std::size_t kTableAt = 0x120;   // the derived object's vbtables (flag 0)
constexpr std::size_t kBufferAt = 0x140;  // the stream buffer passed in
constexpr std::size_t kOwnedAt = 0x1c0;   // the buffer a random ios owns
constexpr std::size_t kNewAt = 0x240;     // operator new's only block
constexpr std::size_t kTextAt = 0x2c0;
constexpr std::int32_t kTextBytes = 0x20;
// Both runs use the same memory, so pointers into it compare equal.
alignas(16) std::uint8_t g_arena[kArenaBytes];

enum Call : std::uint32_t { kLockInit = 1, kLockTerm, kLock, kUnlock, kNew, kDelete };

struct Run {
    std::vector<std::uint32_t> calls;
    bool newFails = false;
    bool newThrows = false;
};
Run* g_run = nullptr;

struct NewThrows {};

template <std::uint32_t Which>
void __cdecl LockStub(void* lock) {
    g_run->calls.insert(g_run->calls.end(), {Which, reinterpret_cast<std::uint32_t>(lock)});
}
void* __cdecl NewStub(std::uint32_t size) {
    g_run->calls.insert(g_run->calls.end(), {kNew, size});
    if (g_run->newThrows) {
        throw NewThrows{};
    }
    return g_run->newFails ? nullptr : g_arena + kNewAt;
}
std::uint32_t __cdecl DeleteStub(void* block) {
    g_run->calls.insert(g_run->calls.end(), {kDelete, reinterpret_cast<std::uint32_t>(block)});
    return 0;
}

// The constructors' arguments before the flag.
enum class Arguments { Buffer, None, Text };

struct Functions {
    std::uintptr_t construct, destroy, deleting;
};
struct StreamClass {
    const char* name;
    std::size_t iosOffset;
    std::size_t vbptrs[2];  // the class's vbptrs (the second may repeat the first)
    Arguments arguments;
    Functions original, ours;
    void (*destroyWhole)(void* stream);  // C++'s explicit destructor call
};

template <typename Stream>
void DestroyWhole(void* stream) {
    static_cast<Stream*>(stream)->Stream::~Stream();
}

template <typename Function>
std::uintptr_t Ours(Function* function) {
    return reinterpret_cast<std::uintptr_t>(function);
}

std::vector<StreamClass> StreamClasses() {
    return {
        {"ostream", kOstreamIos, {0, 0}, Arguments::Buffer,
         {addr::kOstreamCtor, addr::kOstreamDtor, addr::kOstreamDeletingDtor},
         {Ours(&Host_Ostream_Ctor), Ours(&Host_Ostream_Dtor), Ours(&Host_Ostream_DeletingDtor)},
         &DestroyWhole<Ostream>},
        {"ostream_withassign", kOstreamIos, {0, 0}, Arguments::Buffer,
         {addr::kOstreamWithassignCtor, addr::kOstreamWithassignDtor, addr::kOstreamWithassignDeletingDtor},
         {Ours(&Host_OstreamWithassign_Ctor), Ours(&Host_OstreamWithassign_Dtor),
          Ours(&Host_OstreamWithassign_DeletingDtor)},
         &DestroyWhole<OstreamWithassign>},
        {"ofstream", kOstreamIos, {0, 0}, Arguments::None,
         {addr::kOfstreamCtor, addr::kOfstreamDtor, addr::kOfstreamDeletingDtor},
         {Ours(&Host_Ofstream_Ctor), Ours(&Host_Ofstream_Dtor), Ours(&Host_Ofstream_DeletingDtor)},
         &DestroyWhole<Ofstream>},
        {"ostrstream", kOstreamIos, {0, 0}, Arguments::Text,
         {addr::kOstrstreamCtor, addr::kOstrstreamDtor, addr::kOstrstreamDeletingDtor},
         {Ours(&Host_Ostrstream_Ctor), Ours(&Host_Ostrstream_Dtor), Ours(&Host_Ostrstream_DeletingDtor)},
         &DestroyWhole<Ostrstream>},
        {"istream", kIstreamIos, {0, 0}, Arguments::Buffer,
         {addr::kIstreamCtor, addr::kIstreamDtor, addr::kIstreamDeletingDtor},
         {Ours(&Host_Istream_Ctor), Ours(&Host_Istream_Dtor), Ours(&Host_Istream_DeletingDtor)},
         &DestroyWhole<Istream>},
        {"iostream", kIostreamIos, {0, kIostreamOstreamPart}, Arguments::Buffer,
         {addr::kIostreamCtor, addr::kIostreamDtor, addr::kIostreamDeletingDtor},
         {Ours(&Host_Iostream_Ctor), Ours(&Host_Iostream_Dtor), Ours(&Host_Iostream_DeletingDtor)},
         &DestroyWhole<Iostream>},
        {"fstream", kIostreamIos, {0, kIostreamOstreamPart}, Arguments::None,
         {addr::kFstreamCtor, addr::kFstreamDtor, addr::kFstreamDeletingDtor},
         {Ours(&Host_Fstream_Ctor), Ours(&Host_Fstream_Dtor), Ours(&Host_Fstream_DeletingDtor)},
         &DestroyWhole<Fstream>},
    };
}

enum Step : std::uint32_t {
    kConstructWhole,
    kConstructPart,
    kDestroyPart,
    kConstructAndDelete,       // the deleting destructor, random flags
    kConstructAndDestroy,      // ours: C++'s destruction of a whole object
    kSteps
};
constexpr const char* kStepNames[kSteps] = {"construct whole", "construct part", "destroy part", "construct, delete",
                                            "construct, destroy"};

void Put(std::uint8_t* memory, std::size_t at, std::uint32_t value) { std::memcpy(memory + at, &value, 4); }
std::uint32_t InArena(std::size_t at) { return reinterpret_cast<std::uint32_t>(g_arena + at); }

struct Case {
    Step step;
    std::uint8_t input[kArenaBytes];
    Streambuf* buffer;
    std::int32_t textSize, mode;
    std::int32_t mostDerived;
    std::uint32_t deleteFlags;
    std::int32_t users;  // ios objects alive before
    bool newFails, newThrows;
};

struct Outcome {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<std::uint32_t> calls;
    std::uint8_t arena[kArenaBytes];
    std::int32_t users = 0;
};

// A strstreambuf over the text, as its constructor leaves it.
void PutBuffer(std::uint8_t* memory, std::size_t at) {
    CallThis<void*>(addr::kStrstreambufCtor, g_arena + at, reinterpret_cast<char*>(g_arena + kTextAt), kTextBytes,
                    static_cast<char*>(nullptr));
    std::memcpy(memory + at, g_arena + at, sizeof(Strstreambuf));
}

Case MakeCase(test::Rng& rng, const StreamClass& k) {
    Case c{};
    c.step = static_cast<Step>(rng.Below(kSteps));
    rng.Fill(c.input, kArenaBytes);
    PutBuffer(c.input, kBufferAt);
    PutBuffer(c.input, kOwnedAt);
    for (std::int32_t i = 0; i < kTextBytes; ++i) {
        c.input[kTextAt + i] = rng.Chance(1, 8) ? 0 : static_cast<std::uint8_t>('a' + rng.Below(26));
    }
    c.input[kTextAt + kTextBytes - 1] = 0;
    std::size_t iosAt = kObjectAt + k.iosOffset;
    if (c.step == kConstructPart || c.step == kDestroyPart) {
        iosAt += 4 * rng.Below(0x20);  // the derived class's own fields before the ios
        for (std::size_t v = 0; v < 2; ++v) {
            const std::size_t table = kTableAt + v * 0x10;
            Put(c.input, kObjectAt + k.vbptrs[v], InArena(table));
            Put(c.input, table, 0);
            Put(c.input, table + 4, static_cast<std::uint32_t>(iosAt - kObjectAt - k.vbptrs[v]));
        }
    }
    // The ios of the larger object: built, maybe with a buffer of its own.
    Put(c.input, iosAt + offsetof(Ios, bp), rng.Chance(1, 4) ? 0 : InArena(kOwnedAt));
    Put(c.input, iosAt + offsetof(Ios, deleteBuffer), rng.Below(2));
    c.buffer = rng.Chance(1, 4) ? nullptr : reinterpret_cast<Streambuf*>(g_arena + kBufferAt);
    c.textSize = rng.Range(1, kTextBytes);
    c.mode = rng.Range(0, 15);
    c.mostDerived = c.step == kConstructPart ? 0 : static_cast<std::int32_t>(rng.Next32() | 1);
    c.deleteFlags = rng.Below(2);
    c.users = rng.Range(0, 2);
    c.newFails = rng.Chance(1, 4);
    c.newThrows = rng.Chance(1, 4);
    if (k.arguments == Arguments::Text && c.newFails) {
        // ostrstream(ate / app) without a buffer: the original itself crashes
        // (seekp reads the null buffer's lock flag, 0x61d5bc).
        c.mode &= ~(kModeAte | kModeApp);
    }
    return c;
}

void* Construct(const StreamClass& k, std::uintptr_t constructor, void* object, const Case& c) {
    switch (k.arguments) {
    case Arguments::Buffer:
        return CallThis<void*>(constructor, object, c.buffer, c.mostDerived);
    case Arguments::None:
        return CallThis<void*>(constructor, object, c.mostDerived);
    default:
        return CallThis<void*>(constructor, object, reinterpret_cast<char*>(g_arena + kTextAt), c.textSize, c.mode,
                               c.mostDerived);
    }
}

void RunCase(const StreamClass& k, bool ours, const Case& c, Outcome* out) {
    const Functions& f = ours ? k.ours : k.original;
    Run run;
    run.newFails = c.newFails;
    run.newThrows = c.newThrows;
    g_run = &run;
    std::memcpy(g_arena, c.input, kArenaBytes);
    game::g_iosStaticLockUsers.get() = c.users;
    std::uint8_t* const object = g_arena + kObjectAt;
    // A destructor's `this`: where the class alone has its ios, wherever the
    // derived object has it.
    std::uint8_t* const place = object + k.iosOffset;
    try {
        if (c.step == kDestroyPart) {
            CallThis<void>(f.destroy, place);
        } else {
            out->eax = reinterpret_cast<std::uint32_t>(Construct(k, f.construct, object, c));
            if (c.step == kConstructAndDelete) {
                out->eax = reinterpret_cast<std::uint32_t>(CallThis<void*>(f.deleting, place, c.deleteFlags));
            } else if (c.step == kConstructAndDestroy) {
                if (ours) {
                    k.destroyWhole(object);
                } else {
                    CallThis<void*>(f.deleting, place, 0u);
                }
            }
        }
    } catch (const NewThrows&) {
        out->threw = true;
    }
    g_run = nullptr;
    out->calls = run.calls;
    out->users = game::g_iosStaticLockUsers.get();
    std::memcpy(out->arena, g_arena, kArenaBytes);
}

// How often each kind of case came up, so that the test can't pass by
// comparing nothing.
struct Seen {
    int steps[kSteps] = {};
    int threwWhole = 0, threwPart = 0;
};

bool CompareStreams(test::Context& ctx, const std::vector<StreamClass>& classes, int cases, Seen* seen) {
    test::Rng& rng = ctx.rng();
    const std::int32_t savedUsers = game::g_iosStaticLockUsers.get();
    const test::ScopedJump init(addr::kMtLockInit, reinterpret_cast<const void*>(&LockStub<kLockInit>));
    const test::ScopedJump term(addr::kMtLockTerm, reinterpret_cast<const void*>(&LockStub<kLockTerm>));
    const test::ScopedJump lock(addr::kMtLock, reinterpret_cast<const void*>(&LockStub<kLock>));
    const test::ScopedJump unlock(addr::kMtUnlock, reinterpret_cast<const void*>(&LockStub<kUnlock>));
    const test::ScopedJump newJump(kOperatorNew, reinterpret_cast<const void*>(&NewStub));
    const test::ScopedJump deleteJump(kOperatorDelete, reinterpret_cast<const void*>(&DeleteStub));
    bool same = true;
    for (int i = 0; same && i < cases; ++i) {
        const StreamClass& k = classes[rng.Below(static_cast<std::uint32_t>(classes.size()))];
        Run building;  // PutBuffer's lock calls
        g_run = &building;
        const Case c = MakeCase(rng, k);
        Outcome a, b;
        RunCase(k, false, c, &a);
        RunCase(k, true, c, &b);
        same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT_EQ(a.threw, b.threw);
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT_EQ(a.users, b.users);
        same &= S3RE_EXPECT_MEM_EQ(a.arena, b.arena, kArenaBytes);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, %s, %s%s", i, k.name, kStepNames[c.step], a.threw ? ", threw" : "");
        }
        ++seen->steps[c.step];
        seen->threwWhole += a.threw && c.mostDerived != 0;
        seen->threwPart += a.threw && c.mostDerived == 0;
    }
    game::g_iosStaticLockUsers.get() = savedUsers;
    return same;
}

}  // namespace

S3RE_TEST(HostIosParts_MatchOriginal) {
    Seen seen;
    CompareStreams(ctx, StreamClasses(), 40000, &seen);
    for (const int count : seen.steps) {
        S3RE_EXPECT(count > 1000);
    }
    S3RE_EXPECT(seen.threwWhole > 100);
    S3RE_EXPECT(seen.threwPart > 100);
}

S3RE_TEST(HostIosParts_ComparisonDetectsWrongImplementation) {
    std::vector<StreamClass> wrong = {StreamClasses()[0]};
    wrong[0].ours.construct = Ours(&WrongOstream_ConstructPart);
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Seen seen;
    S3RE_EXPECT(!CompareStreams(probe, wrong, 2000, &seen));
}

}  // namespace s3re::msvc6::old_ios

#endif  // S3RE_WITH_TESTS
