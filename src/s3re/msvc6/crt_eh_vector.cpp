// The MSVC 6.0 compiler's array construction and destruction helpers
// (stdcall; the element constructors and destructors are thiscall), which
// the game's `new T[n]` / `delete[]` and static arrays call (libs-r11):
//
//   0x0061ff7f `eh vector constructor iterator`(ptr, size, count, ctor,
//              dtor) ret 0x14: ctor on each element in turn (signed count);
//              if one throws, its __finally (0x61ffe9, a start in the
//              function lists that is part of this one) destroys the ones
//              already built through __ArrayUnwind.
//   0x0061f18a `eh vector destructor iterator`(ptr, size, count, dtor) ret
//              0x10: dtor on each element from the last to the first; if one
//              throws, the __finally (0x61f1f2) destroys the elements before
//              it through __ArrayUnwind.
//   0x0061f20a __ArrayUnwind(ptr, size, count, dtor) ret 0x10: dtor on the
//              `count` elements before ptr, last first, inside an __except
//              whose filter (0x61f268) calls terminate() 0x6244ac for a C++
//              exception (a destructor throwing during unwinding) and lets
//              any other exception pass.
//   0x0061ffe9 and 0x0061f1f2 (final round s3; were CRT_sub_61ffe9 /
//              CRT_sub_61f1f2): the two iterators' __finally blocks, which
//              the compiler made separate pieces of code: the iterator calls
//              one at its end, and the SEH runtime (_local_unwind2) calls it
//              while an exception unwinds, both with EBP = the iterator's
//              frame. `cmp [ebp-1Ch/-20h], 0; jne done; push the four
//              arguments; call __ArrayUnwind; done: ret`. Ours read the same
//              frame (EhVector_ConstructFinally / EhVector_DestroyFinally:
//              a naked entry that passes the frame to C++). Only the
//              original iterators reach them (ours have their own
//              __finally), so their evidence is EhVectorIterators_MatchOriginal
//              (the original iterators, which now run our blocks, against
//              ours) and EhVectorFinally_MatchOriginal (each block on random
//              frames); no emulator spec: the emulator can't set EBP for a
//              call.

#include "common/word_size.h"
#include "msvc6/catch_match.h"
#include "game/call.h"
#include "hooks.h"
#include "msvc6/crt_eh_vector.h"
#include "msvc6/not_in_64bit.h"
#include "msvc6/try_finally.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#if S3RE_WITH_TESTS
#include <windows.h>
#endif

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {

namespace {

using ElementFn = EhElementFn;

}  // namespace

// Our replacements called here (S3RE_CALL, game/call.h).
void __stdcall EhVector_ArrayUnwind(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor);  // below
void __cdecl HostCrt_Terminate();  // msvc6/host_crt_misc.cpp (terminate; the host's)

namespace {

constexpr std::uintptr_t kArrayUnwind = 0x0061f20a;
const auto CrtTerminate = S3RE_CALL(0x006244ac, HostCrt_Terminate);  // terminate
constexpr std::uint32_t kCppException = 0xE06D7363;

int UnwindFilter([[maybe_unused]] Thrown thrown) {
#if !S3RE_64BIT()  // (there only C++ exceptions come here)
    if (thrown->ExceptionCode == kCppException)
#endif
    {
        CrtTerminate();
    }
    return kNotCaught;
}

void Unwind(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor) {
    S3RE_CALL(kArrayUnwind, EhVector_ArrayUnwind)(ptr, size, count, dtor);
}

}  // namespace

using DestroyIteratorFn = void(__stdcall*)(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor);

void __stdcall EhVector_ArrayUnwind(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor);

using ConstructIteratorFn = decltype(&EhVector_Construct);
S3RE_HOOK(0x0061ff7f, EhVector_Construct, ConstructIteratorFn, Original_EhVector_Construct, EhVector_Construct);
S3RE_HOOK(0x0061f18a, EhVector_Destroy, decltype(&EhVector_Destroy), Original_EhVector_Destroy, EhVector_Destroy);
S3RE_HOOK(0x0061f20a, EhVector_ArrayUnwind, decltype(&EhVector_ArrayUnwind), Original_EhVector_ArrayUnwind, EhVector_ArrayUnwind);

// Purpose: Constructs the elements of an array (new T[n], static arrays);
// destroys the built ones again if a constructor throws.
void __stdcall EhVector_Construct(char* ptr, std::uint32_t size, std::int32_t count, ElementFn ctor, ElementFn dtor) {
    volatile bool done = false;
    volatile std::int32_t built = 0;
    char* volatile element = ptr;
    S3RE_TRY {
        for (; built < count; built = built + 1) {
            ctor(element, nullptr);
            element = element + size;
        }
        done = true;
    } S3RE_FINALLY {
        if (!done) {
            Unwind(element, size, built, dtor);
        }
    } S3RE_END;
}

// Purpose: Destroys the elements of an array, the last first (delete[]);
// a throwing destructor still lets the earlier elements be destroyed.
void __stdcall EhVector_Destroy(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor) {
    volatile bool done = false;
    char* volatile element = ptr + size * static_cast<std::uint32_t>(count);
    volatile std::int32_t left = count;
    S3RE_TRY {
        while ((left = left - 1) >= 0) {
            element = element - size;
            dtor(element, nullptr);
        }
        done = true;
    } S3RE_FINALLY {
        if (!done) {
            Unwind(element, size, left, dtor);
        }
    } S3RE_END;
}

// Purpose: Destroys the `count` array elements before ptr while an
// exception unwinds (a second C++ exception there ends the program).
void __stdcall EhVector_ArrayUnwind(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor) {
    S3RE_TRY_CATCH {
        while (--count >= 0) {
            ptr -= size;
            dtor(ptr, nullptr);
        }
    } S3RE_CATCH(UnwindFilter(S3RE_THROWN)) {
    } S3RE_CATCH_END
}

#if !S3RE_64BIT()
namespace {

// The constructor iterator's frame as its __finally reads it, from EBP - 0x20.
struct ConstructIteratorFrame {
    std::int32_t done;                // ebp-20h: set once every element is built
    std::int32_t built;               // ebp-1Ch: the elements built so far
    std::uint8_t unk08[0x20];         // ebp-18h..ebp+7h: the rest of the frame, saved EBP, return address
    char* element;                    // ebp+08h: ptr, advanced to the element being built
    std::uint32_t size;               // ebp+0Ch
    std::uint8_t unk30[8];            // ebp+10h count, ebp+14h ctor
    ElementFn dtor;                   // ebp+18h
};
// The destructor iterator's frame, from EBP - 0x1c.
struct DestroyIteratorFrame {
    std::int32_t done;                // ebp-1Ch
    std::uint8_t unk04[0x20];         // ebp-18h..ebp+7h
    char* element;                    // ebp+08h: ptr, moved back to the element being destroyed
    std::uint32_t size;               // ebp+0Ch
    std::int32_t left;                // ebp+10h: the elements before it
    ElementFn dtor;                   // ebp+14h
};
static_assert(offsetof(ConstructIteratorFrame, element) == 0x28);
static_assert(sizeof(void*) != 4 || offsetof(ConstructIteratorFrame, dtor) == 0x38);
static_assert(offsetof(DestroyIteratorFrame, element) == 0x24);
static_assert(sizeof(void*) != 4 || offsetof(DestroyIteratorFrame, dtor) == 0x30);

void __stdcall FinishConstruct(const ConstructIteratorFrame* frame) {
    if (frame->done == 0) {
        Unwind(frame->element, frame->size, frame->built, frame->dtor);
    }
}

void __stdcall FinishDestroy(const DestroyIteratorFrame* frame) {
    if (frame->done == 0) {
        Unwind(frame->element, frame->size, frame->left, frame->dtor);
    }
}

}  // namespace
#endif

// Purpose: The end of building an array: if a constructor threw, destroys
// the elements already built (EBP = the iterator's frame).
#if S3RE_64BIT()
void EhVector_ConstructFinally() {
    NotIn64Bit("EhVector_ConstructFinally");
}
#else
__declspec(naked) void EhVector_ConstructFinally() {
    __asm {
        lea eax, [ebp - 0x20]
        push eax
        call FinishConstruct
        ret
    }
}
#endif

// Purpose: The end of destroying an array: if a destructor threw, destroys
// the elements before it (EBP = the iterator's frame).
#if S3RE_64BIT()
void EhVector_DestroyFinally() {
    NotIn64Bit("EhVector_DestroyFinally");
}
#else
__declspec(naked) void EhVector_DestroyFinally() {
    __asm {
        lea eax, [ebp - 0x1c]
        push eax
        call FinishDestroy
        ret
    }
}
#endif

using FinallyFn = void (*)();
S3RE_HOOK_NAKED(0x0061ffe9, EhVector_ConstructFinally, FinallyFn, Original_EhVector_ConstructFinally,
                EhVector_ConstructFinally);
S3RE_HOOK_NAKED(0x0061f1f2, EhVector_DestroyFinally, FinallyFn, Original_EhVector_DestroyFinally,
                EhVector_DestroyFinally);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: arrays of 0..8 elements of 1..12 bytes with recording element
// functions, which sometimes raise a (non-C++) structured exception at a
// chosen element; compared: the recorded calls (element index and kind) and
// whether the exception came through.

namespace {

struct Recorder {
    std::vector<int> calls;
    const char* base = nullptr;
    std::uint32_t size = 1;
    int throwAt = -1;  // call number that raises
};

Recorder* g_recorder = nullptr;
constexpr DWORD kTestException = 0x6e15e15e;  // bit 28 clear (RaiseException clears it)

void Record(void* self, int kind) {
    Recorder& r = *g_recorder;
    r.calls.push_back(kind * 1000 + static_cast<int>((static_cast<char*>(self) - r.base) / static_cast<int>(r.size)));
    if (static_cast<int>(r.calls.size()) - 1 == r.throwAt) {
        RaiseException(kTestException, 0, 0, nullptr);
    }
}

void __fastcall TestCtor(void* self, void* /*edx*/) { Record(self, 1); }
void __fastcall TestDtor(void* self, void* /*edx*/) { Record(self, 2); }

struct IteratorOps {
    ConstructIteratorFn construct;
    DestroyIteratorFn destroy, unwind;
};

bool RunGuarded(const IteratorOps& ops, int op, char* ptr, std::uint32_t size, std::int32_t count) {
    __try {
        if (op == 0) {
            ops.construct(ptr, size, count, &TestCtor, &TestDtor);
        } else if (op == 1) {
            ops.destroy(ptr, size, count, &TestDtor);
        } else {
            ops.unwind(ptr + size * static_cast<std::uint32_t>(count), size, count, &TestDtor);
        }
        return false;
    } __except (GetExceptionCode() == kTestException ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return true;
    }
}

void CompareIterators(test::Context& ctx, const IteratorOps& candidate, int cases) {
    const IteratorOps original{Original_EhVector_Construct, Original_EhVector_Destroy, Original_EhVector_ArrayUnwind};
    char array[8 * 12];
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const int op = static_cast<int>(rng.Below(3));
        const std::uint32_t size = 1 + rng.Below(12);
        const std::int32_t count = rng.Chance(1, 10) ? -static_cast<std::int32_t>(rng.Below(3)) : rng.Range(0, 8);
        const int throwAt = rng.Chance(1, 2) ? static_cast<int>(rng.Below(10)) : -1;
        Recorder records[2];
        bool raised[2];
        for (int k = 0; k < 2; ++k) {
            records[k].base = array;
            records[k].size = size;
            records[k].throwAt = throwAt;
            g_recorder = &records[k];
            raised[k] = RunGuarded(k == 0 ? original : candidate, op, array, size, count);
        }
        g_recorder = nullptr;
        if (!S3RE_EXPECT(records[0].calls == records[1].calls) || !S3RE_EXPECT_EQ(raised[0], raised[1])) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d size %u count %d throw at %d", i, op, size, count, throwAt);
            return;
        }
    }
}

void __stdcall WrongDestroy(char* ptr, std::uint32_t size, std::int32_t count, ElementFn dtor) {
    for (std::int32_t k = 0; k < count; ++k) {
        dtor(ptr + size * static_cast<std::uint32_t>(k), nullptr);  // wrong: first to last
    }
}

// The __finally blocks on random frames: EBP points into a random buffer,
// __ArrayUnwind 0x61f20a is replaced by a recorder.
struct UnwindCall {
    std::uint32_t args[4];
    bool operator==(const UnwindCall& other) const { return std::memcmp(args, other.args, sizeof(args)) == 0; }
};
std::vector<UnwindCall>* g_unwindCalls = nullptr;

void __stdcall RecordArrayUnwind(std::uint32_t ptr, std::uint32_t size, std::uint32_t count, std::uint32_t dtor) {
    g_unwindCalls->push_back({{ptr, size, count, dtor}});
}

// Calls `block` with EBP = `frame`.
__declspec(naked) void __fastcall CallWithFrame(const void* /*block*/, void* /*frame*/) {
    __asm {
        push ebp
        push ebx
        push esi
        push edi
        mov ebp, edx
        call ecx
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}

void CompareFinallyBlocks(test::Context& ctx, FinallyFn originalConstruct, FinallyFn constructFinally,
                          FinallyFn originalDestroy, FinallyFn destroyFinally, int cases) {
    std::vector<UnwindCall> calls[2];
    test::PatchJump(kArrayUnwind, reinterpret_cast<const void*>(&RecordArrayUnwind));
    std::uint32_t frame[32];
    for (int i = 0; i < cases; ++i) {
        ctx.rng().Fill(frame, sizeof(frame));
        if (ctx.rng().Chance(1, 2)) {
            frame[8] = 0;  // ebp-20h with EBP at frame[16]
        }
        if (ctx.rng().Chance(1, 2)) {
            frame[9] = 0;  // ebp-1Ch
        }
        const bool construct = ctx.rng().Chance(1, 2);
        const FinallyFn blocks[2] = {construct ? originalConstruct : originalDestroy,
                                     construct ? constructFinally : destroyFinally};
        for (int k = 0; k < 2; ++k) {
            calls[k].clear();
            g_unwindCalls = &calls[k];
            CallWithFrame(reinterpret_cast<const void*>(blocks[k]), &frame[16]);
        }
        if (!S3RE_EXPECT(calls[0] == calls[1])) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (%s): %u vs %u calls", i, construct ? "construct" : "destroy",
                     static_cast<unsigned>(calls[0].size()), static_cast<unsigned>(calls[1].size()));
            break;
        }
    }
    g_unwindCalls = nullptr;
    test::UnpatchJump(kArrayUnwind);
}

}  // namespace

S3RE_TEST(EhVectorFinally_MatchOriginal) {
    CompareFinallyBlocks(ctx, Original_EhVector_ConstructFinally, &EhVector_ConstructFinally,
                         Original_EhVector_DestroyFinally, &EhVector_DestroyFinally, 2000);
}

S3RE_TEST(EhVectorFinally_ComparisonDetectsWrongImplementation) {
    // Each block in the other's place (other done flag and fields).
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareFinallyBlocks(probe, Original_EhVector_ConstructFinally, &EhVector_DestroyFinally,
                         Original_EhVector_DestroyFinally, &EhVector_ConstructFinally, 200);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(EhVectorIterators_MatchOriginal) {
    CompareIterators(ctx, {&EhVector_Construct, &EhVector_Destroy, &EhVector_ArrayUnwind}, 4000);
}

S3RE_TEST(EhVectorIterators_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareIterators(probe, {&EhVector_Construct, &WrongDestroy, &EhVector_ArrayUnwind}, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
