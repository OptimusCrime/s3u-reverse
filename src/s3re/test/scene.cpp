// The deterministic scene of test/scene.h.

#include "test/scene.h"

#include "msvc6/game_heap.h"

#include <cstdio>

namespace s3re::test::scene {

std::uint32_t g_comPopBytes = 0;

std::uint32_t __cdecl ComDispatch(int slot, std::uint32_t* args) {
    State& s = Current();
    const std::uint32_t count = s.comArgs[slot];
    g_comPopBytes = 4 * (count + 1);
    std::vector<std::uint32_t> words = {0xc0400000u | static_cast<std::uint32_t>(slot * 4), Norm(args[0])};
    for (std::uint32_t i = 0; i < count; ++i) {
        words.push_back(Norm(args[1 + i]));
    }
    s.log.insert(s.log.end(), words.begin(), words.end());
    std::int32_t hr = s.comResult ? s.comResult(slot * 4, args + 1) : SometimesFails(s.rng);
    if (s.comEffect) {
        s.comEffect(slot * 4, args + 1);
    }
    return static_cast<std::uint32_t>(hr);
}

std::uint32_t g_thisPopBytes = 0;

std::uint32_t __cdecl ThisDispatch(int slot, std::uint32_t* args, std::uint32_t self) {
    State& s = Current();
    const std::uint32_t count = s.thisArgs[slot];
    g_thisPopBytes = 4 * count;
    std::vector<std::uint32_t> words = {0x7e400000u | static_cast<std::uint32_t>(slot * 4), Norm(self)};
    for (std::uint32_t i = 0; i < count; ++i) {
        words.push_back(Norm(args[i]));
    }
    s.log.insert(s.log.end(), words.begin(), words.end());
    return s.thisResult ? s.thisResult(slot * 4, self, args) : 0;
}

namespace {

// [esp] = the slot, [esp+4] = the return address, then the arguments; ECX
// = this.
__declspec(naked) void ThisCommon() {
    __asm {
        push ecx                  // this
        lea eax, [esp + 12]       // the arguments
        push eax
        push dword ptr [esp + 8]  // the slot
        call ThisDispatch
        add esp, 12
        pop ecx                   // the slot
        pop edx                   // the return address
        add esp, g_thisPopBytes
        jmp edx
    }
}

// The stubs: push the slot, then the common part.
__declspec(naked) void ComCommon() {
    __asm {
        lea eax, [esp + 8]   // this, then the arguments
        push eax
        push dword ptr [esp + 4]  // the slot
        call ComDispatch
        add esp, 8
        pop ecx              // the slot
        pop edx              // the return address
        add esp, g_comPopBytes
        jmp edx
    }
}

// Stub Kind##N##M is slot N * 8 + M.
#define S3RE_SCENE_STUB(kind, n, m)              \
    __declspec(naked) void kind##Stub##n##m() {  \
        __asm push (n * 8 + m)                   \
        __asm jmp kind##Common                   \
    }
#define S3RE_SCENE_STUB8(kind, n)                                                                \
    S3RE_SCENE_STUB(kind, n, 0) S3RE_SCENE_STUB(kind, n, 1) S3RE_SCENE_STUB(kind, n, 2)          \
    S3RE_SCENE_STUB(kind, n, 3) S3RE_SCENE_STUB(kind, n, 4) S3RE_SCENE_STUB(kind, n, 5)          \
    S3RE_SCENE_STUB(kind, n, 6) S3RE_SCENE_STUB(kind, n, 7)
#define S3RE_SCENE_STUBS(kind)                                                                   \
    S3RE_SCENE_STUB8(kind, 0) S3RE_SCENE_STUB8(kind, 1) S3RE_SCENE_STUB8(kind, 2)                \
    S3RE_SCENE_STUB8(kind, 3) S3RE_SCENE_STUB8(kind, 4) S3RE_SCENE_STUB8(kind, 5)                \
    S3RE_SCENE_STUB8(kind, 6) S3RE_SCENE_STUB8(kind, 7)
S3RE_SCENE_STUBS(Com)
S3RE_SCENE_STUBS(This)
#undef S3RE_SCENE_STUBS
#undef S3RE_SCENE_STUB8
#undef S3RE_SCENE_STUB

#define S3RE_SCENE_ENTRY(kind, n, m) reinterpret_cast<void*>(&kind##Stub##n##m)
#define S3RE_SCENE_ENTRY8(kind, n)                                                               \
    S3RE_SCENE_ENTRY(kind, n, 0), S3RE_SCENE_ENTRY(kind, n, 1), S3RE_SCENE_ENTRY(kind, n, 2),    \
        S3RE_SCENE_ENTRY(kind, n, 3), S3RE_SCENE_ENTRY(kind, n, 4), S3RE_SCENE_ENTRY(kind, n, 5), \
        S3RE_SCENE_ENTRY(kind, n, 6), S3RE_SCENE_ENTRY(kind, n, 7)
#define S3RE_SCENE_ENTRIES(kind)                                                                 \
    S3RE_SCENE_ENTRY8(kind, 0), S3RE_SCENE_ENTRY8(kind, 1), S3RE_SCENE_ENTRY8(kind, 2),          \
        S3RE_SCENE_ENTRY8(kind, 3), S3RE_SCENE_ENTRY8(kind, 4), S3RE_SCENE_ENTRY8(kind, 5),      \
        S3RE_SCENE_ENTRY8(kind, 6), S3RE_SCENE_ENTRY8(kind, 7)

}  // namespace

void* const* ComVtable() {
    static void* const table[kComSlots] = {S3RE_SCENE_ENTRIES(Com)};
    return table;
}

void* const* ThisVtable() {
    static void* const table[kComSlots] = {S3RE_SCENE_ENTRIES(This)};
    return table;
}
#undef S3RE_SCENE_ENTRIES
#undef S3RE_SCENE_ENTRY8
#undef S3RE_SCENE_ENTRY

int CatchFilter(const EXCEPTION_POINTERS* info, Caught* out) {
    const EXCEPTION_RECORD* record = info->ExceptionRecord;
    out->threw = true;
    out->code = record->ExceptionCode;
    out->at = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(record->ExceptionAddress));
    if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record->NumberParameters >= 2) {
        out->accessed = static_cast<std::uint32_t>(record->ExceptionInformation[1]);
    }
    if (record->ExceptionCode == 0xE06D7363 && record->NumberParameters >= 3) {
        out->info = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
        const auto* thrown = reinterpret_cast<const std::uint32_t*>(record->ExceptionInformation[1]);
        if (thrown != nullptr) {
            std::uint32_t first = *thrown;
            // A thrown pointer: its target's vtable.
            const std::uintptr_t p = first;
            const State& s = Current();
            const auto heap = reinterpret_cast<std::uintptr_t>(s.heap);
            if (p >= heap && p + 4 <= heap + kHeapBytes) {
                std::memcpy(&first, reinterpret_cast<const void*>(p), 4);
            }
            out->object = Norm(first);
        }
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

namespace {

std::uint32_t Guarded(const std::function<std::uint32_t()>& call, Caught* caught) {
    std::uint32_t eax = 0;
    __try {
        eax = call();
    } __except (CatchFilter(GetExceptionInformation(), caught)) {
    }
    return eax;
}

}  // namespace

Result Run(const std::uint8_t* initial, const RunOptions& options, const std::function<std::uint32_t()>& call,
           CalleeStubs* stubs) {
    State& s = Current();
    std::memcpy(s.scene, initial, kSceneBytes);
    std::memset(s.heap, 0xA5, kHeapBytes);
    s.heapUsed = 0;
    s.allocations = 0;
    s.failAllocation = options.failAllocation;
    s.failSize = options.failSize;
    s.log.clear();
    s.rng = Rng(options.seed);
    if (stubs != nullptr) {
        stubs->SetWorld(reinterpret_cast<game::CGameData*>(s.scene));
    }
    Result result;
    {
        game::DebugLogRecorder recorder;
        PatchJump(msvc6::kOperatorNew, reinterpret_cast<const void*>(&FakeNew));
        PatchJump(msvc6::kOperatorDelete, reinterpret_cast<const void*>(&FakeDelete));
        result.eax = Guarded(call, &result.caught);
        UnpatchJump(msvc6::kOperatorDelete);
        UnpatchJump(msvc6::kOperatorNew);
        result.debugLog = recorder.Take();
    }
    for (game::DebugLogCall& logged : result.debugLog) {
        for (std::uint32_t& arg : logged.args) {
            arg = Norm(arg);
        }
    }
    result.log = s.log;
    if (stubs != nullptr) {
        result.stubs = stubs->Take();
        for (StubCall& stubCall : result.stubs) {
            // ECX was recorded relative to the scene: normalized like the
            // arguments (a stack object's address becomes the stack marker).
            stubCall.self = Norm(stubCall.self + Address(s.scene));
            for (std::uint32_t& arg : stubCall.args) {
                arg = Norm(arg);
            }
        }
    }
    result.scene.assign(s.scene, s.scene + kSceneBytes);
    result.heap.assign(s.heap, s.heap + kHeapBytes);
    return result;
}

bool Same(Context& ctx, const Result& a, const Result& b, std::uint32_t eaxMask, const char* name, int index) {
    // A full EAX is normalized (it may be an address); a partial one (AL
    // of a bool) is compared as it is.
    const auto eax = [eaxMask](std::uint32_t value) {
        return eaxMask == 0xFFFFFFFFu ? Norm(value) : value & eaxMask;
    };
    bool same = S3RE_EXPECT_EQ(eax(a.eax), eax(b.eax));
    same &= S3RE_EXPECT(a.caught == b.caught);
    same &= S3RE_EXPECT(a.log == b.log);
    same &= S3RE_EXPECT(a.stubs == b.stubs);
    same &= S3RE_EXPECT(a.debugLog == b.debugLog);
    same &= S3RE_EXPECT_MEM_EQ(a.scene.data(), b.scene.data(), kSceneBytes);
    same &= S3RE_EXPECT_MEM_EQ(a.heap.data(), b.heap.data(), kHeapBytes);
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  %s case %d (eax %08x / %08x, threw %d / %d: %08x %08x %08x / %08x %08x %08x)",
                 name, index, a.eax, b.eax, a.caught.threw, b.caught.threw, a.caught.code, a.caught.info,
                 a.caught.object, b.caught.code, b.caught.info, b.caught.object);
        for (const Caught* caught : {&a.caught, &b.caught}) {
            if (caught->threw && caught->code == EXCEPTION_ACCESS_VIOLATION) {
                HMODULE module = nullptr;
                GetModuleHandleExA(
                    GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                    reinterpret_cast<const char*>(static_cast<std::uintptr_t>(caught->at)), &module);
                ctx.Fail(__FILE__, __LINE__, "    access violation at %08x (module %08x + %x), address %08x", caught->at,
                         Address(module), caught->at - Address(module), caught->accessed);
            }
        }
        // The logs from a little before their first difference.
        std::size_t first = 0;
        while (first < a.log.size() && first < b.log.size() && a.log[first] == b.log[first]) {
            ++first;
        }
        const std::size_t begin = first > 24 ? first - 24 : 0;
        ctx.Fail(__FILE__, __LINE__, "    logs: %zu / %zu words, first difference at %zu, shown from %zu", a.log.size(),
                 b.log.size(), first, begin);
        for (const auto* log : {&a.log, &b.log}) {
            std::string line;
            for (std::size_t i = begin; i < log->size() && i < begin + 40; ++i) {
                char text[16];
                std::snprintf(text, sizeof(text), " %x", (*log)[i]);
                line += text;
            }
            ctx.Fail(__FILE__, __LINE__, "    log:%s", line.c_str());
        }
        // The first differing stub call (count and both sides).
        const std::size_t n = a.stubs.size() < b.stubs.size() ? a.stubs.size() : b.stubs.size();
        for (std::size_t i = 0; i <= n; ++i) {
            if (i < n ? a.stubs[i] == b.stubs[i] : a.stubs.size() == b.stubs.size()) {
                continue;
            }
            ctx.Fail(__FILE__, __LINE__, "    stubs: %zu / %zu calls, first difference at %zu", a.stubs.size(),
                     b.stubs.size(), i);
            for (const auto* calls : {&a.stubs, &b.stubs}) {
                for (std::size_t k = i < 3 ? 0 : i - 3; k <= i && k < calls->size(); ++k) {
                    const StubCall& call = (*calls)[k];
                    ctx.Fail(__FILE__, __LINE__, "      %08x ecx %08x args %08x %08x %08x %08x %08x %08x",
                             static_cast<unsigned>(call.callee), call.self, call.args[0], call.args[1],
                             call.args[2], call.args[3], call.args[4], call.args[5]);
                }
            }
            break;
        }
    }
    return same;
}

void PutString(Rng& rng, std::size_t offset, std::size_t bufferOffset, std::uint32_t length, std::uint8_t count) {
    std::uint8_t* scene = Current().scene;
    scene[offset] = static_cast<std::uint8_t>(rng.Next32());
    if (length == 0xFFFFFFFFu) {  // no buffer
        std::memset(scene + offset + 4, 0, 12);
        return;
    }
    scene[bufferOffset] = count;
    for (std::uint32_t i = 0; i < length; ++i) {
        scene[bufferOffset + 1 + i] = static_cast<std::uint8_t>(1 + rng.Below(255));
    }
    scene[bufferOffset + 1 + length] = 0;
    Put32(offset + 4, SceneAt(bufferOffset + 1));
    Put32(offset + 8, length);
    Put32(offset + 12, length | 31);
}

void PutRandomString(Rng& rng, std::size_t offset, std::size_t bufferOffset) {
    if (rng.Chance(1, 4)) {
        PutString(rng, offset, bufferOffset, 0xFFFFFFFFu, 0);
        return;
    }
    const std::uint32_t length = rng.Below(40);
    const std::uint8_t count = rng.Chance(3, 4) ? 0 : static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0xFF : 1 + rng.Below(4));
    PutString(rng, offset, bufferOffset, length, count);
}

void PutText(Rng& rng, std::size_t offset) {
    std::uint8_t* scene = Current().scene;
    const std::uint32_t length = rng.Below(40);
    for (std::uint32_t i = 0; i < length; ++i) {
        scene[offset + i] = static_cast<std::uint8_t>(1 + rng.Below(255));
    }
    scene[offset + length] = 0;
}

}  // namespace s3re::test::scene
