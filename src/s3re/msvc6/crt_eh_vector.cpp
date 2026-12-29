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

// Purpose: The end of building an array: if a constructor threw, destroys
// the elements already built (EBP = the iterator's frame).
void EhVector_ConstructFinally() {
    NotIn64Bit("EhVector_ConstructFinally");
}

// Purpose: The end of destroying an array: if a destructor threw, destroys
// the elements before it (EBP = the iterator's frame).
void EhVector_DestroyFinally() {
    NotIn64Bit("EhVector_DestroyFinally");
}

using FinallyFn = void (*)();
S3RE_HOOK_NAKED(0x0061ffe9, EhVector_ConstructFinally, FinallyFn, Original_EhVector_ConstructFinally,
                EhVector_ConstructFinally);
S3RE_HOOK_NAKED(0x0061f1f2, EhVector_DestroyFinally, FinallyFn, Original_EhVector_DestroyFinally,
                EhVector_DestroyFinally);

}  // namespace s3re::msvc6
