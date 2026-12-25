#pragma once

#include "common/word_size.h"

#if !S3RE_64BIT()

// A deterministic scene for in-process differential tests of members that
// allocate, call COM interfaces and throw (session-r15).
//
// A test runs the original (through its trampoline) and ours on two copies
// of the same starting bytes and compares everything they leave behind. Three
// things normally differ between two correct runs and are made identical
// here:
// - The game heap: operator new 0x61efb9 / delete 0x61e4ef are replaced for
//   the run by a bump allocator over a static arena (reset per run) that
//   records each call (size; the block freed, as an offset). Both runs get
//   the same blocks, so strings and vectors built by the code compare byte
//   for byte. A run can make the n-th allocation fail (null).
// - COM interfaces: FakeCom objects whose 64 vtable slots record the call
//   (slot, arguments) and return a result chosen by the run's Rng; the
//   argument count per slot is configured by the test, an effect callback
//   may write out parameters.
// - Addresses: arguments are recorded normalized (Norm): scene and heap
//   addresses as offsets, stack addresses as one marker.
// A game C++ exception is caught with SEH (Run); the throw info and the
// thrown object's first dword are compared. The scene, the heap arena, the
// call logs (heap, COM, CalleeStubs, DebugLog) and EAX are compared by
// Compare.
//
// Only one Run at a time (globals); tests run before the game starts.

#include "game/debug_log.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace s3re::test::scene {

constexpr std::size_t kSceneBytes = 0x4000;
constexpr std::size_t kHeapBytes = 0x20000;
constexpr int kComSlots = 64;

struct State {
    alignas(16) std::uint8_t scene[kSceneBytes];
    alignas(16) std::uint8_t heap[kHeapBytes];
    std::size_t heapUsed = 0;
    int allocations = 0;
    int failAllocation = -1;  // the index of the allocation that returns null (-1: none)
    std::uint32_t failSize = 0;  // allocations of this size return null (0: none)
    std::vector<std::uint32_t> log;
    Rng rng{1};
    std::uint32_t comArgs[kComSlots] = {};
    std::function<std::int32_t(int slot, std::uint32_t* args)> comResult;
    std::function<void(int slot, std::uint32_t* args)> comEffect;
    // Objects with the fake thiscall vtable (ThisVtable).
    std::uint32_t thisArgs[kComSlots] = {};
    std::function<std::uint32_t(int slot, std::uint32_t self, std::uint32_t* args)> thisResult;
};

inline State& Current() {
    static State* state = new State();
    return *state;
}

// Before every test: no callbacks and no argument counts left from the
// test before (a callback may refer to that test's dead stack).
inline void Reset() {
    State& s = Current();
    s.comResult = nullptr;
    s.comEffect = nullptr;
    s.thisResult = nullptr;
    for (int i = 0; i < kComSlots; ++i) {
        s.comArgs[i] = 0;
        s.thisArgs[i] = 0;
    }
}

inline std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
inline std::uint32_t SceneAt(std::size_t offset) { return Address(Current().scene + offset); }
inline std::uint8_t* ScenePtr(std::size_t offset) { return Current().scene + offset; }
inline void Put32(std::size_t offset, std::uint32_t value) { std::memcpy(Current().scene + offset, &value, 4); }
inline std::uint32_t Get32(std::size_t offset) {
    std::uint32_t value;
    std::memcpy(&value, Current().scene + offset, 4);
    return value;
}

inline bool OnStack(std::uintptr_t p) {
    const auto* const tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    return p >= reinterpret_cast<std::uintptr_t>(tib->StackLimit) &&
           p < reinterpret_cast<std::uintptr_t>(tib->StackBase);
}

// A value as recorded: scene and heap addresses relative, stack addresses as
// a marker, others unchanged.
inline std::uint32_t Norm(std::uint32_t value) {
    State& s = Current();
    const std::uintptr_t p = value;
    const auto scene = reinterpret_cast<std::uintptr_t>(s.scene);
    const auto heap = reinterpret_cast<std::uintptr_t>(s.heap);
    if (p >= scene && p < scene + kSceneBytes) {
        return 0x5c000000u | static_cast<std::uint32_t>(p - scene);
    }
    if (p >= heap && p < heap + kHeapBytes) {
        return 0x4e000000u | static_cast<std::uint32_t>(p - heap);
    }
    return OnStack(p) ? 0x57ac0000u : value;
}

inline void Log(std::initializer_list<std::uint32_t> words) {
    Current().log.insert(Current().log.end(), words);
}

// --- the fake heap ------------------------------------------------------------

inline void* __cdecl FakeNew(std::uint32_t size) {
    State& s = Current();
    const int index = s.allocations++;
    Log({0x9e30000u, size});
    if (index == s.failAllocation || (s.failSize != 0 && size == s.failSize) || size > kHeapBytes) {
        return nullptr;
    }
    const std::size_t at = (s.heapUsed + 15) & ~static_cast<std::size_t>(15);
    if (at + size > kHeapBytes) {
        return nullptr;
    }
    s.heapUsed = at + size;
    return s.heap + at;
}

inline std::uint32_t __cdecl FakeDelete(void* block) {
    Log({0xde10000u, Norm(Address(block))});
    return Address(block);
}

// --- fake COM objects -----------------------------------------------------------

// The common part of the slot stubs: [esp] = the slot, [esp+4] = the
// return address, [esp+8] = this, then the arguments.
std::uint32_t __cdecl ComDispatch(int slot, std::uint32_t* args);
extern std::uint32_t g_comPopBytes;

void* const* ComVtable();

// A vtable of thiscall stubs (an object's virtual members): each records
// (slot, this, arguments) and returns State::thisResult's value (0 without
// one); the argument count per slot is State::thisArgs (ThisSlot).
std::uint32_t __cdecl ThisDispatch(int slot, std::uint32_t* args, std::uint32_t self);
extern std::uint32_t g_thisPopBytes;
void* const* ThisVtable();
inline std::uint32_t ThisVtableAddress() { return Address(ThisVtable()); }

// A COM object (its vtable is the fake one).
struct FakeCom {
    void* const* vtable = ComVtable();
    std::uint32_t id = 0;
};

// --- running ----------------------------------------------------------------------

struct Caught {
    bool threw = false;
    std::uint32_t code = 0;    // the SEH exception code
    std::uint32_t info = 0;    // ThrowInfo (C++ exceptions)
    std::uint32_t object = 0;  // the thrown object's first dword (its vtable), or the thrown pointer's target's
    std::uint32_t at = 0;        // where it was raised (for the failure message, not compared)
    std::uint32_t accessed = 0;  // an access violation's address (the same)
    bool operator==(const Caught& o) const {
        return threw == o.threw && code == o.code && info == o.info && object == o.object;
    }
};

struct Result {
    std::uint32_t eax = 0;
    Caught caught;
    std::vector<std::uint32_t> log;  // heap and COM calls in order
    std::vector<StubCall> stubs;
    std::vector<game::DebugLogCall> debugLog;
    std::vector<std::uint8_t> scene;
    std::vector<std::uint8_t> heap;
};

int CatchFilter(const EXCEPTION_POINTERS* info, Caught* out);

// Options of one run.
struct RunOptions {
    std::uint64_t seed = 1;    // the Rng of the fake COM results
    int failAllocation = -1;   // the allocation that returns null
    std::uint32_t failSize = 0;  // allocations of this size return null
};

// Runs `call` on a scene copied from `initial` with the fakes installed.
// `stubs` (optional) are already installed by the caller; their ECX is
// recorded relative to the scene.
Result Run(const std::uint8_t* initial, const RunOptions& options, const test::Action& call,
           CalleeStubs* stubs = nullptr);

// Compares two results (EAX under `eaxMask`); reports with `name` and `index`.
bool Same(Context& ctx, const Result& a, const Result& b, std::uint32_t eaxMask, const char* name, int index);

// Configures the argument count (without `this`) of a COM slot (a byte
// offset into the vtable, as in the disassembly).
inline void ComSlot(std::uint32_t offset, std::uint32_t args) { Current().comArgs[offset / 4] = args; }
inline void ThisSlot(std::uint32_t offset, std::uint32_t args) { Current().thisArgs[offset / 4] = args; }

// A typical COM result: S_OK mostly, sometimes an error.
inline std::int32_t SometimesFails(Rng& rng) {
    return rng.Chance(1, 5) ? static_cast<std::int32_t>(0x88770000u | rng.Below(0x200)) : 0;
}

// A std::string (MSVC 6 layout) at `offset` in the scene: empty (null
// buffer), or a buffer at `bufferOffset` holding `length` random non-zero
// characters with count byte `count`.
void PutString(Rng& rng, std::size_t offset, std::size_t bufferOffset, std::uint32_t length, std::uint8_t count);
// A random string: null (1 in 4) or a random length below 40, count 0
// mostly.
void PutRandomString(Rng& rng, std::size_t offset, std::size_t bufferOffset);
// A zero-terminated text of random non-zero characters (length below 40).
void PutText(Rng& rng, std::size_t offset);

}  // namespace s3re::test::scene

#endif  // !S3RE_64BIT()
