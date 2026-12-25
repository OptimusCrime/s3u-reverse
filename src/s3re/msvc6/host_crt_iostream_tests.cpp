// Differential tests of the old iostream library's host versions
// (host_crt_iostream.cpp, host_crt_streambuf.cpp) in the injected build,
// where the original library is intact at its addresses.
//
// Each scenario is a sequence of calls through the original addresses on
// objects in an arena (constructors, output, files, destructors), run twice:
// once on the original code, once with every function of the family patched
// over by a jump to its host version (the way the host's jumps do; through
// a counting thunk, so the test also sees which host versions ran). The
// game's operator new / delete are replaced by a bump allocator inside the
// arena for both runs, so heap objects land at the same offsets. After each
// step the results, the arena (pointers into it compared by offset), the
// allocation log, the files written and the static ios lock count must be
// the same; filebuf's descriptors are compared by validity only (the
// original's come from the original C runtime, the host's from today's).
// Files are written to a directory under %TEMP%.
//
// The constructors with the hidden flag 0 and the destructors of a stream that
// is a part of a larger object: host_crt_iostream_parts_tests.cpp.

#include "msvc6/host_crt_iostream.h"
#include "msvc6/host_crt_iostream_test_support.h"

#include "game/globals.h"
#include "game/vtables.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace s3re::msvc6::old_ios {

// Defined in host_crt_iostream.cpp / host_crt_streambuf.cpp (too short to
// patch over: compared by a direct call).
void __fastcall Host_IostreamInit_Dtor(void*, void*);
std::int32_t __fastcall Host_Strstreambuf_Sync(Strstreambuf*, void*);

namespace {

// The Ios of the stream at `stream`, of any class: its first vbptr is at +0
// and entry 1 of that table is the Ios.
Ios* IosOf(void* stream) {
    return static_cast<Ostream*>(stream);
}

constexpr std::size_t kArenaSize = 0x4000;
constexpr std::size_t kStream = 0x000;   // a stream (up to 0x64 bytes)
constexpr std::size_t kStream2 = 0x080;  // a second stream
constexpr std::size_t kBuffer = 0x100;   // a stream buffer
constexpr std::size_t kText = 0x180;     // 0x100 bytes of text
constexpr std::size_t kText2 = 0x280;    // 0x80 bytes
constexpr std::size_t kOut = 0x300;      // 0x100 bytes read into
constexpr std::size_t kHeap = 0x400;     // the bump allocator's memory
constexpr std::size_t kHeapAlign = 16;
constexpr std::uint32_t kLogNew = 0x4e000000;
constexpr std::uint32_t kLogDelete = 0xde000000;
constexpr std::uint32_t kLogAlloc = 0xa1000000;
constexpr std::uint32_t kLogFree = 0xf1000000;
constexpr std::uint32_t kLogOutside = 0xffff;  // not an arena offset
constexpr std::size_t kFilebufFd = offsetof(Filebuf, fd);
constexpr std::size_t kMaxThunks = 128;
constexpr std::size_t kThunkSize = 12;  // inc dword [counter]; jmp dword [target]
constexpr std::size_t kJumpSize = 5;
constexpr int kMaxReports = 8;
constexpr int kFamilySize = 99;  // the platform functions of 0x61c4f0..0x61e4ee

// ---------------------------------------------------------------------------
// The environment of one run
// ---------------------------------------------------------------------------

struct Env {
    std::uint8_t* base = nullptr;
    std::size_t heapUsed = 0;
    int failNews = 0;  // the next n operator new calls return null
    std::vector<std::uint32_t> log;
    std::string files[2];
    std::set<std::size_t> fdOffsets;
    std::vector<std::uint8_t> saved;  // StandardStreams: the statics before the run

    template <typename T = std::uint8_t>
    T* Mem(std::size_t offset) {
        return reinterpret_cast<T*>(base + offset);
    }
    char* Text(std::size_t offset) { return Mem<char>(offset); }
    bool Inside(const void* p) const {
        const auto value = reinterpret_cast<std::uintptr_t>(p);
        const auto start = reinterpret_cast<std::uintptr_t>(base);
        return value >= start && value - start < kArenaSize;
    }
    std::uint32_t Offset(const void* p) const {
        return Inside(p) ? static_cast<std::uint32_t>(static_cast<const std::uint8_t*>(p) - base)
                         : kLogOutside;
    }
    // Lists the descriptor of the filebuf of the stream at `stream`.
    void NoteFilebuf(std::size_t stream) {
        const Streambuf* buffer = IosOf(Mem(stream))->bp;
        if (buffer != nullptr && Inside(buffer)) {
            fdOffsets.insert(Offset(buffer) + kFilebufFd);
        }
    }
};

Env* g_env = nullptr;

void CopyText(char* destination, const char* text) {
    std::memcpy(destination, text, std::strlen(text) + 1);
}

void* __cdecl BumpNew(std::uint32_t size) {
    Env& env = *g_env;
    env.log.push_back(kLogNew | size);
    if (env.failNews > 0) {
        --env.failNews;
        return nullptr;
    }
    const std::size_t rounded = (size + kHeapAlign - 1) & ~(kHeapAlign - 1);
    if (kHeap + env.heapUsed + rounded > kArenaSize) {
        env.log.push_back(kLogNew | kLogOutside);
        return nullptr;
    }
    void* block = env.base + kHeap + env.heapUsed;
    env.heapUsed += rounded;
    return block;
}

std::uint32_t __cdecl BumpDelete(void* block) {
    g_env->log.push_back(kLogDelete | g_env->Offset(block));
    return 0;
}

// strstreambuf's x_alloc / x_free.
void* __cdecl TestAlloc(std::int32_t size) {
    g_env->log.push_back(kLogAlloc | static_cast<std::uint32_t>(size));
    return GameOperatorNew(static_cast<std::uint32_t>(size));
}
void __cdecl TestFree(void* block) {
    g_env->log.push_back(kLogFree | g_env->Offset(block));
    GameOperatorDelete(block);
}

// ---------------------------------------------------------------------------
// The family patched over by its host versions
// ---------------------------------------------------------------------------

std::uint32_t g_thunkCounts[kMaxThunks];
const void* g_thunkTargets[kMaxThunks];

std::map<std::uintptr_t, std::uint32_t>& Coverage() {
    static std::map<std::uintptr_t, std::uint32_t> counts;
    return counts;
}

// Entries too close to the next start for a 5-byte jump (the host keeps an
// `int 3` there and dispatches; here they are compared by a direct call).
bool TooShort(const std::vector<HostEntry>& sorted, std::size_t index) {
    return index + 1 < sorted.size() && sorted[index + 1].address - sorted[index].address < kJumpSize;
}

std::vector<HostEntry> SortedEntries() {
    std::vector<HostEntry> sorted = HostEntries();
    std::sort(sorted.begin(), sorted.end(),
              [](const HostEntry& a, const HostEntry& b) { return a.address < b.address; });
    return sorted;
}

class HostFamily {
public:
    explicit HostFamily(const std::map<std::uintptr_t, const void*>& overrides) {
        entries_ = SortedEntries();
        code_ = static_cast<std::uint8_t*>(
            VirtualAlloc(nullptr, kMaxThunks * kThunkSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        for (std::size_t i = 0; i < entries_.size() && i < kMaxThunks; ++i) {
            if (TooShort(entries_, i)) {
                continue;
            }
            const auto override = overrides.find(entries_[i].address);
            g_thunkTargets[i] = override != overrides.end() ? override->second : entries_[i].function;
            g_thunkCounts[i] = 0;
            std::uint8_t* thunk = code_ + i * kThunkSize;
            const auto counter = reinterpret_cast<std::uint32_t>(&g_thunkCounts[i]);
            const auto target = reinterpret_cast<std::uint32_t>(&g_thunkTargets[i]);
            thunk[0] = 0xff;  // inc dword ptr [counter]
            thunk[1] = 0x05;
            std::memcpy(thunk + 2, &counter, 4);
            thunk[6] = 0xff;  // jmp dword ptr [target]
            thunk[7] = 0x25;
            std::memcpy(thunk + 8, &target, 4);
            test::PatchJump(entries_[i].address, thunk);
            patched_.push_back(i);
        }
        FlushInstructionCache(GetCurrentProcess(), code_, kMaxThunks * kThunkSize);
    }
    ~HostFamily() {
        for (auto it = patched_.rbegin(); it != patched_.rend(); ++it) {
            test::UnpatchJump(entries_[*it].address);
            Coverage()[entries_[*it].address] += g_thunkCounts[*it];
        }
        VirtualFree(code_, 0, MEM_RELEASE);
    }
    HostFamily(const HostFamily&) = delete;
    HostFamily& operator=(const HostFamily&) = delete;

private:
    std::vector<HostEntry> entries_;
    std::vector<std::size_t> patched_;
    std::uint8_t* code_ = nullptr;
};

// ---------------------------------------------------------------------------
// Scenarios
// ---------------------------------------------------------------------------

struct Step {
    const char* name;
    std::function<std::uint32_t(Env&)> run;
    bool compareResult;
};

struct Scenario {
    const char* name;
    std::vector<Step> steps;
    std::function<void(Env&)> before;  // inside the patches, before the steps
    std::function<void(Env&)> after;   // inside the patches, after them
    // Extra memory outside the arena to compare (pointers compared by offset).
    std::function<std::vector<std::uint8_t>(Env&)> observe;
};

using Run = std::function<std::uint32_t(Env&)>;
Step S(const char* name, Run run) {
    return {name, std::move(run), true};
}
Step V(const char* name, std::function<void(Env&)> run) {
    return {name, [run = std::move(run)](Env& env) { run(env); return 0u; }, false};
}

std::uint32_t U(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t U(std::int32_t value) {
    return static_cast<std::uint32_t>(value);
}

Ios* IosAt(Env& env, std::size_t stream) {
    return IosOf(env.Mem(stream));
}
Streambuf* BufferOf(Env& env, std::size_t stream) {
    return IosAt(env, stream)->bp;
}

std::vector<std::uint8_t> ReadFileBytes(const std::string& path) {
    HANDLE file = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        const DWORD error = GetLastError();
        return {'?', static_cast<std::uint8_t>(error)};
    }
    std::vector<std::uint8_t> bytes;
    std::uint8_t chunk[256];
    DWORD read = 0;
    while (ReadFile(file, chunk, sizeof(chunk), &read, nullptr) && read != 0) {
        bytes.insert(bytes.end(), chunk, chunk + read);
    }
    CloseHandle(file);
    return bytes;
}

void WriteFileBytes(const std::string& path, const char* text) {
    HANDLE file = CreateFileA(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        WriteFile(file, text, static_cast<DWORD>(std::strlen(text)), &written, nullptr);
        CloseHandle(file);
    }
}

// One per process: several test runs at once would write each other's files.
std::string TestDirectory() {
    char temp[MAX_PATH];
    GetTempPathA(MAX_PATH, temp);
    std::string directory = std::string(temp) + "s3re_host_ios_" + std::to_string(GetCurrentProcessId()) + "\\";
    CreateDirectoryA(directory.c_str(), nullptr);
    return directory;
}

struct Observation {
    std::uint32_t result = 0;
    std::vector<std::uint8_t> arena;
    std::vector<std::uint32_t> log;
    std::vector<std::uint8_t> files[2];
    std::vector<std::uint8_t> extra;
    std::int32_t lockUsers = 0;
};

struct RunResult {
    std::uintptr_t base = 0;
    std::vector<Observation> steps;
    std::set<std::size_t> fdOffsets;
};

RunResult RunScenario(const Scenario& scenario, bool host, const std::map<std::uintptr_t, const void*>& overrides) {
    auto arena = std::make_unique<std::uint8_t[]>(kArenaSize + kHeapAlign);
    auto* base = reinterpret_cast<std::uint8_t*>(
        (reinterpret_cast<std::uintptr_t>(arena.get()) + kHeapAlign - 1) & ~(kHeapAlign - 1));
    for (std::size_t i = 0; i < kArenaSize; ++i) {
        base[i] = static_cast<std::uint8_t>(0xa5 ^ (i * 7));
    }
    Env env;
    env.base = base;
    const std::string directory = TestDirectory();
    for (int i = 0; i < 2; ++i) {
        env.files[i] = directory + (host ? "b_" : "a_") + scenario.name + std::to_string(i) + ".txt";
        DeleteFileA(env.files[i].c_str());
    }
    g_env = &env;
    RunResult result;
    result.base = reinterpret_cast<std::uintptr_t>(base);
    {
        test::ScopedJump newJump(kOperatorNew, reinterpret_cast<const void*>(&BumpNew));
        test::ScopedJump deleteJump(kOperatorDelete, reinterpret_cast<const void*>(&BumpDelete));
        std::optional<HostFamily> family;
        if (host) {
            family.emplace(overrides);
        }
        if (scenario.before) {
            scenario.before(env);
        }
        for (const Step& step : scenario.steps) {
            Observation observation;
            observation.result = step.run(env);
            observation.arena.assign(base, base + kArenaSize);
            observation.log = env.log;
            for (int i = 0; i < 2; ++i) {
                observation.files[i] = ReadFileBytes(env.files[i]);
            }
            if (scenario.observe) {
                observation.extra = scenario.observe(env);
            }
            observation.lockUsers = game::g_iosStaticLockUsers.get();
            result.steps.push_back(std::move(observation));
        }
        if (scenario.after) {
            scenario.after(env);
        }
    }
    g_env = nullptr;
    result.fdOffsets = env.fdOffsets;
    for (int i = 0; i < 2; ++i) {
        DeleteFileA(env.files[i].c_str());
    }
    RemoveDirectoryA(directory.c_str());
    return result;
}

bool SameWord(std::uint32_t a, std::uint32_t b, std::uintptr_t baseA, std::uintptr_t baseB) {
    if (a == b) {
        return true;
    }
    return a - baseA <= kArenaSize && b - baseB <= kArenaSize && a - baseA == b - baseB;
}

std::uint32_t WordAt(const std::vector<std::uint8_t>& bytes, std::size_t offset) {
    std::uint32_t word = 0;
    std::memcpy(&word, bytes.data() + offset, sizeof(word));
    return word;
}

// Whether the original has a free CRITICAL_SECTION here (Windows writes -1, -1, 0, 0, 0 and a
// spin count) where the host has the pointer to its own lock (StreamLock).
bool AreFreeLocks(const std::vector<std::uint8_t>& original, const std::vector<std::uint8_t>& host, std::size_t offset) {
    constexpr std::uint32_t kFree = 0xffffffff;
    if (offset + kCriticalSectionSize > original.size() || WordAt(original, offset) != kFree ||
        WordAt(original, offset + 4) != kFree || WordAt(host, offset) == 0) {
        return false;
    }
    for (std::size_t word = 8; word < 20; word += 4) {
        if (WordAt(original, offset + word) != 0 || WordAt(host, offset + word) != 0) {
            return false;
        }
    }
    return true;
}

// Compares the two runs; returns the number of differing steps reported.
int Compare(test::Context& ctx, const Scenario& scenario, const RunResult& a, const RunResult& b) {
    std::set<std::size_t> fds = a.fdOffsets;
    fds.insert(b.fdOffsets.begin(), b.fdOffsets.end());
    int reports = 0;
    for (std::size_t s = 0; s < scenario.steps.size() && reports < kMaxReports; ++s) {
        const Observation& x = a.steps[s];
        const Observation& y = b.steps[s];
        const char* name = scenario.steps[s].name;
        bool same = true;
        if (scenario.steps[s].compareResult && !SameWord(x.result, y.result, a.base, b.base)) {
            ctx.Fail(__FILE__, __LINE__, "%s/%s: result 0x%08x vs host 0x%08x", scenario.name, name,
                     x.result, y.result);
            same = false;
        }
        for (std::size_t offset = 0; offset < kArenaSize && same; offset += 4) {
            const std::uint32_t wa = WordAt(x.arena, offset);
            const std::uint32_t wb = WordAt(y.arena, offset);
            if (fds.count(offset) != 0) {
                if ((wa == 0xffffffffu) != (wb == 0xffffffffu)) {
                    ctx.Fail(__FILE__, __LINE__, "%s/%s: descriptor at +0x%x: %d vs host %d", scenario.name, name,
                             static_cast<unsigned>(offset), static_cast<int>(wa), static_cast<int>(wb));
                    same = false;
                }
                continue;
            }
            if (wa != wb && AreFreeLocks(x.arena, y.arena, offset)) {
                offset += kCriticalSectionSize - 4;
                continue;
            }
            if (!SameWord(wa, wb, a.base, b.base)) {
                ctx.Fail(__FILE__, __LINE__, "%s/%s: arena +0x%x: 0x%08x vs host 0x%08x", scenario.name, name,
                         static_cast<unsigned>(offset), wa, wb);
                same = false;
            }
        }
        if (same && x.log != y.log) {
            ctx.Fail(__FILE__, __LINE__, "%s/%s: allocation logs differ (%u vs host %u entries)", scenario.name,
                     name, static_cast<unsigned>(x.log.size()), static_cast<unsigned>(y.log.size()));
            same = false;
        }
        for (int i = 0; i < 2 && same; ++i) {
            if (x.files[i] != y.files[i]) {
                ctx.Fail(__FILE__, __LINE__, "%s/%s: file %d differs (%u vs host %u bytes)", scenario.name, name, i,
                         static_cast<unsigned>(x.files[i].size()), static_cast<unsigned>(y.files[i].size()));
                same = false;
            }
        }
        if (same && x.extra.size() == y.extra.size()) {
            for (std::size_t offset = 0; offset + 4 <= x.extra.size() && same; offset += 4) {
                const std::uint32_t wa = WordAt(x.extra, offset);
                const std::uint32_t wb = WordAt(y.extra, offset);
                if (wa != wb && AreFreeLocks(x.extra, y.extra, offset)) {
                    offset += kCriticalSectionSize - 4;
                    continue;
                }
                if (!SameWord(wa, wb, a.base, b.base)) {
                    ctx.Fail(__FILE__, __LINE__, "%s/%s: statics +0x%x: 0x%08x vs host 0x%08x", scenario.name, name,
                             static_cast<unsigned>(offset), wa, wb);
                    same = false;
                }
            }
        } else if (same) {
            ctx.Fail(__FILE__, __LINE__, "%s/%s: extra sizes differ", scenario.name, name);
            same = false;
        }
        if (same && x.lockUsers != y.lockUsers) {
            ctx.Fail(__FILE__, __LINE__, "%s/%s: ios::fLockcInit %d vs host %d", scenario.name, name, x.lockUsers,
                     y.lockUsers);
            same = false;
        }
        if (!same) {
            ++reports;
            break;  // later steps follow from this one
        }
    }
    return reports;
}

int RunAndCompare(test::Context& ctx, const Scenario& scenario,
                  const std::map<std::uintptr_t, const void*>& overrides = {}) {
    const RunResult original = RunScenario(scenario, false, overrides);
    const RunResult host = RunScenario(scenario, true, overrides);
    if (original.steps.size() != host.steps.size()) {
        ctx.Fail(__FILE__, __LINE__, "%s: step counts differ", scenario.name);
        return 1;
    }
    return Compare(ctx, scenario, original, host);
}

// --- calls through the original addresses ---------------------------------

std::uint32_t PutText(Env& env, std::size_t stream, const char* text) {
    return U(CallThis<void*>(addr::kOstreamPutText, env.Mem(stream), text));
}
std::uint32_t PutChar(Env& env, std::size_t stream, char c) {
    return U(CallThis<void*>(addr::kOstreamPutChar, env.Mem(stream), static_cast<std::int32_t>(c)));
}
std::uint32_t PutInt(Env& env, std::size_t stream, std::int32_t value) {
    return U(CallThis<void*>(addr::kOstreamPutInt, env.Mem(stream), value));
}
std::uint32_t PutUnsigned(Env& env, std::size_t stream, std::uint32_t value) {
    return U(CallThis<void*>(addr::kOstreamPutUnsigned, env.Mem(stream), value));
}
std::uint32_t PutUnsignedLong(Env& env, std::size_t stream, std::uint32_t value) {
    return U(CallThis<void*>(addr::kOstreamPutUnsignedLong, env.Mem(stream), value));
}
std::uint32_t PutPointer(Env& env, std::size_t stream, std::uint32_t value) {
    return U(CallThis<void*>(addr::kOstreamPutPointer, env.Mem(stream), value));
}
std::uint32_t Clear(Env& env, std::size_t stream, std::int32_t state) {
    CallThis<void>(addr::kIosClear, IosAt(env, stream), state);
    return 0;
}
void SetFlags(Env& env, std::size_t stream, std::uint32_t flags, std::int32_t width = 0, char fill = ' ') {
    Ios* ios = IosAt(env, stream);
    ios->flags = flags;
    ios->width = width;
    ios->fill = fill;
}
std::uint32_t ConstructOstrstream(Env& env, std::size_t stream, std::size_t text, std::int32_t size,
                                  std::int32_t mode) {
    return U(CallThis<void*>(addr::kOstrstreamCtor, env.Mem(stream), env.Text(text), size, mode, 1));
}
// The destruction of a stream object the way the game's code does it: the
// class's destructor, then ~ios (both with this = the ios).
void Destroy(Env& env, std::size_t stream, std::uintptr_t destructor) {
    Ios* ios = IosAt(env, stream);
    CallThis<void>(destructor, ios);
    CallThis<void>(addr::kIosDtor, ios);
}
// A heap object's deleting destructor through the ios vtable's slot 0.
std::uint32_t DeleteThroughVtable(void* stream) {
    return U(Virtual<void*>(IosOf(stream), Slot::DeletingDestructor, 1u));
}

const char kLongText[] =
    "0123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789";

// ---------------------------------------------------------------------------

Scenario OstrstreamScenario() {
    Scenario s{"Ostrstream"};
    s.steps = {
        V("clear text", [](Env& e) { std::memset(e.Text(kText), 0, 0x100); CopyText(e.Text(kText2), "abc"); }),
        S("ctor", [](Env& e) { return ConstructOstrstream(e, kStream, kText, 64, 0); }),
        S("text", [](Env& e) { return PutText(e, kStream, "Hello"); }),
        S("char", [](Env& e) { return PutChar(e, kStream, 'x'); }),
        S("int -5", [](Env& e) { return PutInt(e, kStream, -5); }),
        S("int 0", [](Env& e) { return PutInt(e, kStream, 0); }),
        S("int big", [](Env& e) { return PutInt(e, kStream, 1234567); }),
        S("setf", [](Env& e) {
            return CallThis<std::uint32_t>(addr::kIosSetfOr, IosAt(e, kStream), kHex | kShowbase | kUppercase);
        }),
        S("hex int", [](Env& e) { return PutInt(e, kStream, 255); }),
        S("hex -1", [](Env& e) { return PutInt(e, kStream, -1); }),
        S("hex unsigned", [](Env& e) { return PutUnsigned(e, kStream, 0xabcd); }),
        S("hex ulong", [](Env& e) { return PutUnsignedLong(e, kStream, 0xffffffffu); }),
        S("pointer X", [](Env& e) { return PutPointer(e, kStream, 0x12345678); }),
        S("pointer null", [](Env& e) { return PutPointer(e, kStream, 0); }),
        V("lower hex", [](Env& e) { SetFlags(e, kStream, kHex | kShowbase); }),
        S("hex int", [](Env& e) { return PutInt(e, kStream, 171); }),
        S("hex ulong", [](Env& e) { return PutUnsignedLong(e, kStream, 171); }),
        S("hex unsigned 0", [](Env& e) { return PutUnsigned(e, kStream, 0); }),
        S("pointer x", [](Env& e) { return PutPointer(e, kStream, 0xabc); }),
        V("oct", [](Env& e) { SetFlags(e, kStream, kOct | kShowbase); }),
        S("oct int", [](Env& e) { return PutInt(e, kStream, 8); }),
        S("oct unsigned", [](Env& e) { return PutUnsigned(e, kStream, 8); }),
        S("oct ulong", [](Env& e) { return PutUnsignedLong(e, kStream, 8); }),
        V("oct plain", [](Env& e) { SetFlags(e, kStream, kOct); }),
        S("oct int", [](Env& e) { return PutInt(e, kStream, 9); }),
        V("showpos", [](Env& e) { SetFlags(e, kStream, kShowpos); }),
        S("pos int", [](Env& e) { return PutInt(e, kStream, 7); }),
        S("neg int", [](Env& e) { return PutInt(e, kStream, -7); }),
        S("zero int", [](Env& e) { return PutInt(e, kStream, 0); }),
        S("pos unsigned", [](Env& e) { return PutUnsigned(e, kStream, 7); }),
        S("pos ulong", [](Env& e) { return PutUnsignedLong(e, kStream, 0x80000000u); }),
        V("width right", [](Env& e) { SetFlags(e, kStream, 0, 8, '.'); }),
        S("padded", [](Env& e) { return PutText(e, kStream, "ab"); }),
        V("width left", [](Env& e) { SetFlags(e, kStream, kLeft, 8, '-'); }),
        S("padded", [](Env& e) { return PutText(e, kStream, "ab"); }),
        V("width internal", [](Env& e) { SetFlags(e, kStream, kInternal | kHex | kShowbase, 10, '0'); }),
        S("padded", [](Env& e) { return PutInt(e, kStream, 255); }),
        V("width left internal", [](Env& e) { SetFlags(e, kStream, kLeft | kInternal | kShowpos, 6, '_'); }),
        S("padded", [](Env& e) { return PutInt(e, kStream, 3); }),
        V("width char", [](Env& e) { SetFlags(e, kStream, 0, 3, '*'); }),
        S("padded char", [](Env& e) { return PutChar(e, kStream, 'c'); }),
        V("width negative", [](Env& e) { SetFlags(e, kStream, 0, -3, '#'); }),
        S("negative width", [](Env& e) { return PutText(e, kStream, "neg"); }),
        V("width short", [](Env& e) { SetFlags(e, kStream, 0, 2, '#'); }),
        S("short width", [](Env& e) { return PutText(e, kStream, "long"); }),
        S("write", [](Env& e) { return U(CallThis<void*>(addr::kOstreamWrite, e.Mem(kStream), "12345", 5)); }),
        S("flush", [](Env& e) { return U(CallThis<void*>(addr::kOstreamFlush, e.Mem(kStream))); }),
        S("seekp off", [](Env& e) { return U(CallThis<void*>(addr::kOstreamSeekpOff, e.Mem(kStream), 2, kSeekBeg)); }),
        S("text", [](Env& e) { return PutText(e, kStream, "S"); }),
        S("seekp pos", [](Env& e) { return U(CallThis<void*>(addr::kOstreamSeekpPos, e.Mem(kStream), 1)); }),
        S("seekp end", [](Env& e) { return U(CallThis<void*>(addr::kOstreamSeekpOff, e.Mem(kStream), 0, kSeekEnd)); }),
        S("seekp cur", [](Env& e) { return U(CallThis<void*>(addr::kOstreamSeekpOff, e.Mem(kStream), -60, kSeekCur)); }),
        S("seekp bad", [](Env& e) { return U(CallThis<void*>(addr::kOstreamSeekpOff, e.Mem(kStream), 1000, kSeekBeg)); }),
        S("after fail", [](Env& e) { return PutText(e, kStream, "nope"); }),
        S("char after fail", [](Env& e) { return PutChar(e, kStream, 'n'); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        S("overflow", [](Env& e) { return PutText(e, kStream, kLongText); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        S("char overflow", [](Env& e) { return PutChar(e, kStream, 'o'); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        S("seekp start", [](Env& e) { return U(CallThis<void*>(addr::kOstreamSeekpOff, e.Mem(kStream), 0, kSeekBeg)); }),
        S("unitbuf", [](Env& e) { return CallThis<std::uint32_t>(addr::kIosSetfOr, IosAt(e, kStream), kUnitbuf); }),
        S("unit text", [](Env& e) { return PutText(e, kStream, "u"); }),
        S("str", [](Env& e) { return U(CallThis<char*>(addr::kStrstreambufStr, BufferOf(e, kStream))); }),
        S("ctor app", [](Env& e) { return ConstructOstrstream(e, kStream2, kText2, 32, kModeApp); }),
        V("tie", [](Env& e) { IosAt(e, kStream2)->tie = e.Mem<Ostream>(kStream); }),
        S("tied text", [](Env& e) { return PutText(e, kStream2, "d"); }),
        S("ctor ate", [](Env& e) {
            Destroy(e, kStream2, addr::kOstrstreamDtor);
            return ConstructOstrstream(e, kStream2, kText2, 32, kModeAte);
        }),
        S("ate text", [](Env& e) { return PutText(e, kStream2, "e"); }),
        V("dtor 2", [](Env& e) { Destroy(e, kStream2, addr::kOstrstreamDtor); }),
        V("dtor 1", [](Env& e) { Destroy(e, kStream, addr::kOstrstreamDtor); }),
        S("heap ostrstream", [](Env& e) {
            void* stream = GameOperatorNew(static_cast<std::uint32_t>(kOstreamSize));
            CallThis<void*>(addr::kOstrstreamCtor, stream, e.Text(kText), 16, 0, 1);
            PutText(e, static_cast<std::size_t>(e.Offset(stream)), "heap");
            return DeleteThroughVtable(stream);
        }),
        S("null buffer", [](Env& e) {
            e.failNews = 1;  // the strstreambuf's operator new fails: the stream has no buffer (badbit)
            ConstructOstrstream(e, kStream, kText, 16, 0);
            return PutText(e, kStream, "none");
        }),
        V("dtor null", [](Env& e) { Destroy(e, kStream, addr::kOstrstreamDtor); }),
    };
    return s;
}

Scenario StrstreambufScenario() {
    Scenario s{"Strstreambuf"};
    auto buffer = [](Env& e) { return e.Mem<Strstreambuf>(kBuffer); };
    s.steps = {
        S("ctor", [](Env& e) {
            std::memset(e.Text(kText), 0, 0x100);
            CopyText(e.Text(kText2), "hello world");
            return U(CallThis<void*>(addr::kStrstreambufCtor, e.Mem(kBuffer), e.Text(kText), 16, e.Text(kText)));
        }),
        V("dynamic", [buffer](Env& e) { buffer(e)->dynamic = 1; buffer(e)->bufferMin = 0; buffer(e)->alloc = nullptr; buffer(e)->free = nullptr; }),
        S("xsputn grows", [](Env& e) {
            return CallThis<std::uint32_t>(addr::kStreambufXsputn, e.Mem(kBuffer), "0123456789abcdefXYZ", 19);
        }),
        S("sgetc", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSgetc, e.Mem(kBuffer)); }),
        S("snextc", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSnextc, e.Mem(kBuffer)); }),
        S("snextc", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSnextc, e.Mem(kBuffer)); }),
        S("xsgetn", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufXsgetn, e.Mem(kBuffer), e.Text(kOut), 5); }),
        S("sputbackc", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSputbackc, e.Mem(kBuffer), std::int32_t{'q'}); }),
        S("sputbackc high", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSputbackc, e.Mem(kBuffer), 0xe9); }),
        S("in_avail", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufInAvail, e.Mem(kBuffer)); }),
        S("underflow", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufUnderflow, e.Mem(kBuffer)); }),
        S("overflow Z", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufOverflow, e.Mem(kBuffer), std::int32_t{'Z'}); }),
        S("overflow eof", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufOverflow, e.Mem(kBuffer), kEof); }),
        S("seek in beg", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 0, kSeekBeg, kModeIn); }),
        S("seek in cur", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 3, kSeekCur, kModeIn); }),
        S("seek in end", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), -2, kSeekEnd, kModeIn); }),
        S("seek in bad dir", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 0, 7, kModeIn); }),
        S("seek in past", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 100, kSeekBeg, kModeIn); }),
        S("seek in before", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), -100, kSeekCur, kModeIn); }),
        S("seek out beg", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 5, kSeekBeg, kModeOut); }),
        S("seek both cur", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 2, kSeekCur, kModeIn | kModeOut); }),
        S("seek out end", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 0, kSeekEnd, kModeOut); }),
        S("seek out bad dir", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 0, 9, kModeOut); }),
        S("seek out grows", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 200, kSeekBeg, kModeOut); }),
        S("seek out before", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), -500, kSeekCur, kModeOut); }),
        S("seek neither", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 0, kSeekBeg, 0); }),
        S("seekpos", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSeekpos, e.Mem(kBuffer), 2, kModeIn); }),
        S("setbuf", [](Env& e) { return U(CallThis<void*>(addr::kStrstreambufSetbuf, e.Mem(kBuffer), nullptr, 40)); }),
        S("setbuf 0", [](Env& e) { return U(CallThis<void*>(addr::kStrstreambufSetbuf, e.Mem(kBuffer), nullptr, 0)); }),
        S("doallocate", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufDoallocate, e.Mem(kBuffer)); }),
        V("custom alloc", [buffer](Env& e) { buffer(e)->alloc = &TestAlloc; buffer(e)->free = &TestFree; buffer(e)->bufferMin = -4; }),
        S("doallocate custom", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufDoallocate, e.Mem(kBuffer)); }),
        S("doallocate fails", [](Env& e) {
            e.failNews = 1;
            return CallThis<std::uint32_t>(addr::kStrstreambufDoallocate, e.Mem(kBuffer));
        }),
        S("pbackfail put back", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufPbackfail, e.Mem(kBuffer), std::int32_t{'w'}); }),
        V("gptr at eback", [buffer](Env& e) { buffer(e)->gptr = buffer(e)->eback; }),
        S("pbackfail at start", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufPbackfail, e.Mem(kBuffer), std::int32_t{'w'}); }),
        S("sputbackc at start", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSputbackc, e.Mem(kBuffer), std::int32_t{'v'}); }),
        S("sync", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSync, e.Mem(kBuffer)); }),
        S("allocate", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufAllocate, e.Mem(kBuffer)); }),
        S("str", [](Env& e) { return U(CallThis<char*>(addr::kStrstreambufStr, e.Mem(kBuffer))); }),
        V("dynamic again", [buffer](Env& e) { buffer(e)->dynamic = 1; }),
        S("deleting dtor 0", [](Env& e) { return U(Virtual<void*>(e.Mem(kBuffer), Slot::DeletingDestructor, 0u)); }),
        S("ctor size 0", [](Env& e) {
            return U(CallThis<void*>(addr::kStrstreambufCtor, e.Mem(kBuffer), e.Text(kText2), 0, nullptr));
        }),
        S("sgetc", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSgetc, e.Mem(kBuffer)); }),
        S("xsgetn all", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufXsgetn, e.Mem(kBuffer), e.Text(kOut), 20); }),
        S("underflow end", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufUnderflow, e.Mem(kBuffer)); }),
        S("snextc end", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSnextc, e.Mem(kBuffer)); }),
        S("seek in", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 4, kSeekBeg, kModeIn); }),
        S("overflow static", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufOverflow, e.Mem(kBuffer), std::int32_t{'a'}); }),
        S("seek out static", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 1, kSeekBeg, kModeOut); }),
        V("dtor", [](Env& e) { CallThis<void>(addr::kStrstreambufDtor, e.Mem(kBuffer)); }),
        S("ctor unbounded", [](Env& e) {
            return U(CallThis<void*>(addr::kStrstreambufCtor, e.Mem(kBuffer), e.Text(kText), -1, e.Text(kText)));
        }),
        S("xsputn", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufXsputn, e.Mem(kBuffer), "unbounded", 9); }),
        S("seek out far", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 50, kSeekBeg, kModeOut); }),
        V("dtor", [](Env& e) { CallThis<void>(addr::kStrstreambufDtor, e.Mem(kBuffer)); }),
        S("ctor dynamic empty", [](Env& e) {
            CallThis<void*>(addr::kStrstreambufCtor, e.Mem(kBuffer), e.Text(kText), 4, nullptr);
            Strstreambuf* b = e.Mem<Strstreambuf>(kBuffer);
            b->dynamic = 1;
            b->bufferMin = 8;
            b->alloc = nullptr;
            b->free = nullptr;
            return CallThis<std::uint32_t>(addr::kStrstreambufOverflow, e.Mem(kBuffer), std::int32_t{'p'});
        }),
        S("seek out grows", [](Env& e) { return CallThis<std::uint32_t>(addr::kStrstreambufSeekoff, e.Mem(kBuffer), 30, kSeekCur, kModeOut); }),
        V("dtor frees", [](Env& e) { CallThis<void>(addr::kStrstreambufDtor, e.Mem(kBuffer)); }),
        S("heap", [](Env& e) {
            void* b = GameOperatorNew(sizeof(Strstreambuf));
            CallThis<void*>(addr::kStrstreambufCtor, b, e.Text(kText), 8, e.Text(kText));
            return U(Virtual<void*>(b, Slot::DeletingDestructor, 1u));
        }),
    };
    return s;
}

Scenario StreambufScenario() {
    Scenario s{"Streambuf"};
    auto buffer = [](Env& e) { return e.Mem<Streambuf>(kBuffer); };
    s.steps = {
        S("ctor", [](Env& e) {
            std::memset(e.Text(kText), 0, 0x100);
            CopyText(e.Text(kText2), "abcdefghijklmnop");
            return U(CallThis<void*>(addr::kStreambufCtor, e.Mem(kBuffer)));
        }),
        S("setbuf", [](Env& e) { return U(CallThis<void*>(addr::kStreambufSetbuf, e.Mem(kBuffer), e.Text(kText), 32)); }),
        S("setbuf again", [](Env& e) { return U(CallThis<void*>(addr::kStreambufSetbuf, e.Mem(kBuffer), e.Text(kText), 32)); }),
        V("areas", [buffer](Env& e) {
            Streambuf* b = buffer(e);
            b->pbase = b->pptr = e.Text(kText);
            b->epptr = e.Text(kText) + 32;
            b->eback = e.Text(kText2);
            b->gptr = e.Text(kText2) + 3;
            b->egptr = e.Text(kText2) + 16;
        }),
        S("xsputn", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufXsputn, e.Mem(kBuffer), "hello", 5); }),
        S("xsputn none", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufXsputn, e.Mem(kBuffer), "x", 0); }),
        S("sputc", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSputc, e.Mem(kBuffer), 0x1c8); }),
        S("sync pending", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSync, e.Mem(kBuffer)); }),
        S("in_avail", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufInAvail, e.Mem(kBuffer)); }),
        S("sputbackc", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSputbackc, e.Mem(kBuffer), std::int32_t{'Q'}); }),
        S("sputbackc", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSputbackc, e.Mem(kBuffer), std::int32_t{'R'}); }),
        S("pbackfail", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufPbackfail, e.Mem(kBuffer), std::int32_t{'S'}); }),
        S("sputbackc at start", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSputbackc, e.Mem(kBuffer), std::int32_t{'T'}); }),
        S("pbackfail at start", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufPbackfail, e.Mem(kBuffer), std::int32_t{'U'}); }),
        S("seekpos", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSeekpos, e.Mem(kBuffer), 5, kModeIn); }),
        S("seekoff", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSeekoff, e.Mem(kBuffer), 5, kSeekBeg, kModeIn); }),
        S("allocate has", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufAllocate, e.Mem(kBuffer)); }),
        V("no buffer", [buffer](Env& e) {
            Streambuf* b = buffer(e);
            b->base = b->ebuf = nullptr;
            b->pbase = b->pptr = b->epptr = nullptr;
            b->eback = b->gptr = b->egptr = nullptr;
        }),
        S("sync empty", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSync, e.Mem(kBuffer)); }),
        S("allocate", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufAllocate, e.Mem(kBuffer)); }),
        V("no buffer", [buffer](Env& e) { buffer(e)->base = nullptr; }),
        S("allocate fails", [](Env& e) {
            e.failNews = 1;
            return CallThis<std::uint32_t>(addr::kStreambufAllocate, e.Mem(kBuffer));
        }),
        V("unbuffered", [buffer](Env& e) { buffer(e)->unbuffered = 1; }),
        S("allocate unbuffered", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufAllocate, e.Mem(kBuffer)); }),
        S("setbuf null", [](Env& e) { return U(CallThis<void*>(addr::kStreambufSetbuf, e.Mem(kBuffer), nullptr, 32)); }),
        S("doallocate", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufDoallocate, e.Mem(kBuffer)); }),
        S("doallocate again", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufDoallocate, e.Mem(kBuffer)); }),
        S("doallocate fails", [](Env& e) {
            e.failNews = 1;
            return CallThis<std::uint32_t>(addr::kStreambufDoallocate, e.Mem(kBuffer));
        }),
        V("setb", [](Env& e) { CallThis<void>(addr::kStreambufSetb, e.Mem(kBuffer), e.Text(kText), e.Text(kText) + 8, 0); }),
        S("doallocate over static", [](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufDoallocate, e.Mem(kBuffer)); }),
        V("dtor", [](Env& e) { CallThis<void>(addr::kStreambufDtor, e.Mem(kBuffer)); }),
        S("heap", [](Env&) {
            void* b = GameOperatorNew(sizeof(Streambuf));
            CallThis<void*>(addr::kStreambufCtor, b);
            CallThis<std::uint32_t>(addr::kStreambufAllocate, b);
            return U(Virtual<void*>(b, Slot::DeletingDestructor, 1u));
        }),
        S("heap keep", [](Env& e) {
            void* b = GameOperatorNew(sizeof(Streambuf));
            CallThis<void*>(addr::kStreambufCtor, b);
            CallThis<void*>(addr::kStreambufSetbuf, b, e.Text(kText), 4);
            return U(Virtual<void*>(b, Slot::DeletingDestructor, 0u));
        }),
    };
    return s;
}

Scenario OfstreamScenario() {
    Scenario s{"Ofstream"};
    auto open = [](Env& e, std::size_t stream, int file, std::int32_t mode, std::int32_t prot) {
        CallThis<void>(addr::kOfstreamOpen, e.Mem(stream), e.files[file].c_str(), mode, prot);
        return U(IosAt(e, stream)->state);
    };
    auto close = [](Env& e, std::size_t stream) {
        CallThis<void>(addr::kFstreamClose, e.Mem(stream));
        return U(IosAt(e, stream)->state);
    };
    auto filebuf = [](Env& e, std::size_t stream) { return static_cast<void*>(BufferOf(e, stream)); };
    const std::int32_t openprot = game::g_filebufOpenprot.get();
    const std::int32_t shNone = game::g_filebufShNone.get();
    s.steps = {
        S("ctor", [](Env& e) {
            std::memset(e.Text(kText), 0, 0x100);
            const std::uint32_t result = U(CallThis<void*>(addr::kOfstreamCtor, e.Mem(kStream), 1));
            e.NoteFilebuf(kStream);
            return result;
        }),
        S("open", [=](Env& e) { return open(e, kStream, 0, 0, openprot); }),
        S("text", [](Env& e) { return PutText(e, kStream, "line one\n"); }),
        S("int", [](Env& e) { return PutInt(e, kStream, 42); }),
        S("char", [](Env& e) { return PutChar(e, kStream, '\n'); }),
        S("write", [](Env& e) { return U(CallThis<void*>(addr::kOstreamWrite, e.Mem(kStream), "abc\n", 4)); }),
        S("unsigned", [](Env& e) { return PutUnsigned(e, kStream, 7); }),
        S("flush", [](Env& e) { return U(CallThis<void*>(addr::kOstreamFlush, e.Mem(kStream))); }),
        S("seekp beg", [](Env& e) { return U(CallThis<void*>(addr::kOstreamSeekpOff, e.Mem(kStream), 0, kSeekBeg)); }),
        S("text", [](Env& e) { return PutText(e, kStream, "X"); }),
        S("seekp pos", [](Env& e) { return U(CallThis<void*>(addr::kOstreamSeekpPos, e.Mem(kStream), 4)); }),
        S("text", [](Env& e) { return PutText(e, kStream, "Y"); }),
        S("seekp bad dir", [](Env& e) { return U(CallThis<void*>(addr::kOstreamSeekpOff, e.Mem(kStream), 0, 5)); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        S("open twice", [=](Env& e) { return open(e, kStream, 0, 0, openprot); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        S("close", [=](Env& e) { return close(e, kStream); }),
        S("close twice", [=](Env& e) { return close(e, kStream); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        S("open app", [=](Env& e) { return open(e, kStream, 0, kModeApp, openprot); }),
        S("text", [](Env& e) { return PutText(e, kStream, "tail\n"); }),
        S("close", [=](Env& e) { return close(e, kStream); }),
        S("open binary sh_none", [=](Env& e) { return open(e, kStream, 1, kModeBinary, shNone); }),
        S("text", [](Env& e) { return PutText(e, kStream, "bin\n"); }),
        S("flush", [](Env& e) { return U(CallThis<void*>(addr::kOstreamFlush, e.Mem(kStream))); }),
        S("ctor 2", [](Env& e) {
            const std::uint32_t result = U(CallThis<void*>(addr::kOfstreamCtor, e.Mem(kStream2), 1));
            e.NoteFilebuf(kStream2);
            return result;
        }),
        S("open shared", [=](Env& e) { return open(e, kStream2, 1, 0, openprot); }),
        S("clear", [](Env& e) { return Clear(e, kStream2, 0); }),
        S("close 1", [=](Env& e) { return close(e, kStream); }),
        S("open nocreate", [=](Env& e) { return open(e, kStream2, 1, kModeNocreate, openprot); }),
        S("text", [](Env& e) { return PutText(e, kStream2, "again"); }),
        S("seekp end", [](Env& e) { return U(CallThis<void*>(addr::kOstreamSeekpOff, e.Mem(kStream2), 0, kSeekEnd)); }),
        V("dtor 2 open", [](Env& e) { Destroy(e, kStream2, addr::kOfstreamDtor); }),
        S("open noreplace", [=](Env& e) { return open(e, kStream, 1, kModeNoreplace, openprot); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        S("setbuf small", [=](Env& e) { return U(CallThis<void*>(addr::kFilebufSetbuf, filebuf(e, kStream), e.Text(kText), 8)); }),
        S("open ate in", [=](Env& e) { return open(e, kStream, 0, kModeAte | kModeIn, openprot); }),
        S("text overflows", [](Env& e) { return PutText(e, kStream, "0123456789ABCDEFGHIJ"); }),
        S("setbuf refused", [=](Env& e) { return U(CallThis<void*>(addr::kFilebufSetbuf, filebuf(e, kStream), e.Text(kText), 8)); }),
        S("close", [=](Env& e) { return close(e, kStream); }),
        S("setbuf unbuffered", [=](Env& e) { return U(CallThis<void*>(addr::kFilebufSetbuf, filebuf(e, kStream), nullptr, 0)); }),
        S("open app", [=](Env& e) { return open(e, kStream, 0, kModeApp, openprot); }),
        S("text unbuffered", [](Env& e) { return PutText(e, kStream, "unbuf"); }),
        S("char unbuffered", [](Env& e) { return PutChar(e, kStream, 'z'); }),
        S("overflow eof", [=](Env& e) { return CallThis<std::uint32_t>(addr::kFilebufOverflow, filebuf(e, kStream), kEof); }),
        S("close", [=](Env& e) { return close(e, kStream); }),
        S("open no mode", [=](Env& e) {
            return U(CallThis<void*>(addr::kFilebufOpen, filebuf(e, kStream), e.files[0].c_str(), 0, openprot));
        }),
        S("open missing", [=](Env& e) {
            const std::string missing = e.files[0] + ".missing";
            return U(CallThis<void*>(addr::kFilebufOpen, filebuf(e, kStream), missing.c_str(), kModeIn | kModeNocreate,
                                     openprot));
        }),
        S("open in out", [=](Env& e) {
            return U(CallThis<void*>(addr::kFilebufOpen, filebuf(e, kStream), e.files[0].c_str(), kModeIn | kModeOut,
                                     openprot));
        }),
        S("open trunc", [=](Env& e) {
            CallThis<void*>(addr::kFilebufClose, filebuf(e, kStream));
            return U(CallThis<void*>(addr::kFilebufOpen, filebuf(e, kStream), e.files[1].c_str(), kModeTrunc,
                                     openprot));
        }),
        S("filebuf sync", [=](Env& e) { return CallThis<std::uint32_t>(addr::kFilebufSync, filebuf(e, kStream)); }),
        V("dtor 1 open", [](Env& e) { Destroy(e, kStream, addr::kOfstreamDtor); }),
        S("heap ofstream", [](Env&) {
            void* stream = GameOperatorNew(static_cast<std::uint32_t>(kOstreamSize));
            CallThis<void*>(addr::kOfstreamCtor, stream, 1);
            return DeleteThroughVtable(stream);
        }),
        S("no filebuf", [](Env& e) {
            e.failNews = 1;
            return U(CallThis<void*>(addr::kOfstreamCtor, e.Mem(kStream), 1));
        }),
        V("dtor", [](Env& e) { Destroy(e, kStream, addr::kOfstreamDtor); }),
    };
    return s;
}

Scenario FstreamScenario() {
    Scenario s{"Fstream"};
    auto open = [](Env& e, std::size_t stream, int file, std::int32_t mode) {
        CallThis<void>(addr::kFstreamOpen, e.Mem(stream), e.files[file].c_str(), mode,
                       game::g_filebufOpenprot.get());
        return U(IosAt(e, stream)->state);
    };
    auto read = [](Env& e, std::size_t out, std::int32_t count) {
        const std::uint32_t result = U(CallThis<void*>(addr::kIstreamRead, e.Mem(kStream), e.Text(out), count));
        // The returned stream relative to the stream (0 when it returns
        // *this), so the value doesn't depend on where the arena lies: an
        // xor of the pointer itself with gcount can carry into the offset
        // bits and made the comparison fail now and then.
        return (result - U(e.Mem(kStream))) ^ U(e.Mem<Istream>(kStream)->gcount);
    };
    auto ipfx = [](Env& e, std::int32_t need) {
        const std::uint32_t result = CallThis<std::uint32_t>(addr::kIstreamIpfx, e.Mem(kStream), need);
        if (result != 0) {
            CallThis<void>(addr::kIstreamIsfx, e.Mem(kStream));
        }
        return result;
    };
    auto filebuf = [](Env& e) { return static_cast<void*>(BufferOf(e, kStream)); };
    s.before = [](Env& e) {
        WriteFileBytes(e.files[0], "   hello world\r\nsecond line\r\nthird\r\n");
        WriteFileBytes(e.files[1], "  \r\n \t ");
    };
    s.steps = {
        S("ctor", [](Env& e) {
            std::memset(e.Text(kOut), 0, 0x100);
            std::memset(e.Text(kText), 0, 0x100);
            const std::uint32_t result = U(CallThis<void*>(addr::kFstreamCtor, e.Mem(kStream), 1));
            e.NoteFilebuf(kStream);
            return result;
        }),
        S("open", [=](Env& e) { return open(e, kStream, 0, kModeIn); }),
        S("ipfx 0", [=](Env& e) { return ipfx(e, 0); }),
        S("read 5", [=](Env& e) { return read(e, kOut, 5); }),
        S("tellg", [](Env& e) { return CallThis<std::uint32_t>(addr::kIstreamTellg, e.Mem(kStream)); }),
        S("read 100", [=](Env& e) { return read(e, kOut + 8, 100); }),
        S("read failed", [=](Env& e) { return read(e, kOut + 8, 1); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        S("seekg beg", [](Env& e) { return U(CallThis<void*>(addr::kIstreamSeekgOff, e.Mem(kStream), 0, kSeekBeg)); }),
        S("read 3", [=](Env& e) { return read(e, kOut, 3); }),
        S("seekg pos", [](Env& e) { return U(CallThis<void*>(addr::kIstreamSeekgPos, e.Mem(kStream), 4)); }),
        S("read 6", [=](Env& e) { return read(e, kOut + 16, 6); }),
        S("tellg", [](Env& e) { return CallThis<std::uint32_t>(addr::kIstreamTellg, e.Mem(kStream)); }),
        S("tie", [](Env& e) {
            const std::uint32_t result = ConstructOstrstream(e, kStream2, kText, 64, 0);
            PutText(e, kStream2, "tied");
            IosAt(e, kStream)->tie = e.Mem<Ostream>(kStream2);
            return result;
        }),
        S("ipfx 1", [=](Env& e) { return ipfx(e, 1); }),
        S("ipfx 1000", [=](Env& e) { return ipfx(e, 1000); }),
        S("ipfx 0 tied", [=](Env& e) { return ipfx(e, 0); }),
        V("eof state", [](Env& e) { IosAt(e, kStream)->state = kEofBit; }),
        S("ipfx in error", [=](Env& e) { return ipfx(e, 0); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        S("sgetc", [=](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSgetc, filebuf(e)); }),
        S("pbackfail inside", [=](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufPbackfail, filebuf(e), std::int32_t{'P'}); }),
        V("gptr at eback", [](Env& e) { BufferOf(e, kStream)->gptr = BufferOf(e, kStream)->eback; }),
        S("pbackfail at start", [=](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufPbackfail, filebuf(e), std::int32_t{'P'}); }),
        S("snextc", [=](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSnextc, filebuf(e)); }),
        S("snextc", [=](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSnextc, filebuf(e)); }),
        S("underflow", [=](Env& e) { return CallThis<std::uint32_t>(addr::kFilebufUnderflow, filebuf(e)); }),
        S("seekoff filebuf", [=](Env& e) { return CallThis<std::uint32_t>(addr::kFilebufSeekoff, filebuf(e), 2, kSeekCur, kModeIn); }),
        S("seekg bad dir", [](Env& e) { return U(CallThis<void*>(addr::kIstreamSeekgOff, e.Mem(kStream), 0, 9)); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        S("seekg end", [](Env& e) { return U(CallThis<void*>(addr::kIstreamSeekgOff, e.Mem(kStream), 0, kSeekEnd)); }),
        S("tellg end", [](Env& e) { return CallThis<std::uint32_t>(addr::kIstreamTellg, e.Mem(kStream)); }),
        S("underflow at end", [=](Env& e) { return CallThis<std::uint32_t>(addr::kFilebufUnderflow, filebuf(e)); }),
        S("open twice", [=](Env& e) { return open(e, kStream, 0, kModeIn | kModeOut); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        S("close", [](Env& e) { CallThis<void>(addr::kFstreamClose, e.Mem(kStream)); return U(IosAt(e, kStream)->state); }),
        S("close twice", [](Env& e) { CallThis<void>(addr::kFstreamClose, e.Mem(kStream)); return U(IosAt(e, kStream)->state); }),
        S("tellg closed", [](Env& e) { return CallThis<std::uint32_t>(addr::kIstreamTellg, e.Mem(kStream)); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        V("untie", [](Env& e) { IosAt(e, kStream)->tie = nullptr; }),
        S("open spaces", [=](Env& e) { return open(e, kStream, 1, kModeIn); }),
        S("ipfx at end", [=](Env& e) { return ipfx(e, 0); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        S("close", [](Env& e) { CallThis<void>(addr::kFstreamClose, e.Mem(kStream)); return U(IosAt(e, kStream)->state); }),
        S("setbuf unbuffered", [=](Env& e) { return U(CallThis<void*>(addr::kFilebufSetbuf, filebuf(e), nullptr, 0)); }),
        S("open unbuffered", [=](Env& e) { return open(e, kStream, 0, kModeIn | kModeBinary); }),
        S("read 6", [=](Env& e) { return read(e, kOut + 32, 6); }),
        S("sgetc", [=](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSgetc, filebuf(e)); }),
        S("snextc", [=](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSnextc, filebuf(e)); }),
        S("snextc", [=](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufSnextc, filebuf(e)); }),
        S("seekg beg", [](Env& e) { return U(CallThis<void*>(addr::kIstreamSeekgOff, e.Mem(kStream), 0, kSeekBeg)); }),
        S("read 3", [=](Env& e) { return read(e, kOut + 48, 3); }),
        S("pbackfail unbuffered", [=](Env& e) { return CallThis<std::uint32_t>(addr::kStreambufPbackfail, filebuf(e), std::int32_t{'Q'}); }),
        S("tellg", [](Env& e) { return CallThis<std::uint32_t>(addr::kIstreamTellg, e.Mem(kStream)); }),
        S("read all", [=](Env& e) { return read(e, kOut + 64, 200); }),
        S("clear", [](Env& e) { return Clear(e, kStream, 0); }),
        S("close", [](Env& e) { CallThis<void>(addr::kFstreamClose, e.Mem(kStream)); return U(IosAt(e, kStream)->state); }),
        S("open in out", [=](Env& e) { return open(e, kStream, 0, kModeIn | kModeOut); }),
        S("write via ostream part", [](Env& e) { return PutText(e, kStream + kIostreamOstreamPart, "W"); }),
        V("dtor open", [](Env& e) { Destroy(e, kStream, addr::kFstreamDtor); }),
        V("dtor tie", [](Env& e) { Destroy(e, kStream2, addr::kOstrstreamDtor); }),
        S("heap fstream", [](Env&) {
            void* stream = GameOperatorNew(static_cast<std::uint32_t>(kIostreamSize));
            CallThis<void*>(addr::kFstreamCtor, stream, 1);
            return DeleteThroughVtable(stream);
        }),
        S("buffer", [](Env& e) {
            CopyText(e.Text(kText2), "  get me");
            return U(CallThis<void*>(addr::kStrstreambufCtor, e.Mem(kBuffer), e.Text(kText2), 0, nullptr));
        }),
        S("heap istream", [](Env& e) {
            void* stream = GameOperatorNew(static_cast<std::uint32_t>(kIstreamSize));
            CallThis<void*>(addr::kIstreamCtor, stream, e.Mem(kBuffer), 1);
            CallThis<void*>(addr::kIstreamRead, stream, e.Text(kOut), 4);
            if (CallThis<std::uint32_t>(addr::kIstreamIpfx, stream, 0) != 0) {
                CallThis<void>(addr::kIstreamIsfx, stream);
            }
            return DeleteThroughVtable(stream);
        }),
        S("heap iostream", [](Env& e) {
            void* stream = GameOperatorNew(static_cast<std::uint32_t>(kIostreamSize));
            CallThis<void*>(addr::kIostreamCtor, stream, e.Mem(kBuffer), 1);
            CallThis<void*>(addr::kIstreamRead, stream, e.Text(kOut), 2);
            PutText(e, e.Offset(stream) + kIostreamOstreamPart, "io");
            return DeleteThroughVtable(stream);
        }),
        S("heap ostream", [](Env& e) {
            void* stream = GameOperatorNew(static_cast<std::uint32_t>(kOstreamSize));
            CallThis<void*>(addr::kOstreamCtor, stream, e.Mem(kBuffer), 1);
            PutText(e, e.Offset(stream), "o");
            return DeleteThroughVtable(stream);
        }),
        S("heap ostream_withassign", [](Env& e) {
            void* stream = GameOperatorNew(static_cast<std::uint32_t>(kOstreamSize));
            CallThis<void*>(addr::kOstreamWithassignCtor, stream, e.Mem(kBuffer), 1);
            PutChar(e, e.Offset(stream), 'w');
            return DeleteThroughVtable(stream);
        }),
        S("heap ios owning", [](Env& e) {
            void* ios = GameOperatorNew(sizeof(Ios));
            CallThis<void*>(addr::kIosCtor, ios);
            void* first = GameOperatorNew(sizeof(Strstreambuf));
            CallThis<void*>(addr::kStrstreambufCtor, first, e.Text(kText2), 4, nullptr);
            CallThis<void>(addr::kIosInit, ios, first);
            static_cast<Ios*>(ios)->deleteBuffer = 1;
            void* second = GameOperatorNew(sizeof(Strstreambuf));
            CallThis<void*>(addr::kStrstreambufCtor, second, e.Text(kText2), 4, nullptr);
            CallThis<void>(addr::kIosInit, ios, second);  // deletes the first
            return U(Virtual<void*>(ios, Slot::DeletingDestructor, 1u));  // deletes the second
        }),
        S("heap ios null init", [](Env&) {
            void* ios = GameOperatorNew(sizeof(Ios));
            CallThis<void*>(addr::kIosCtor, ios);
            void* buffer = GameOperatorNew(sizeof(Filebuf));
            CallThis<void*>(addr::kFilebufCtor, buffer);
            CallThis<void>(addr::kIosInit, ios, buffer);
            static_cast<Ios*>(ios)->deleteBuffer = 1;
            CallThis<void>(addr::kIosInit, ios, nullptr);
            return U(Virtual<void*>(ios, Slot::DeletingDestructor, 0u)) ^ U(static_cast<Ios*>(ios)->state);
        }),
        S("iostream_init", [](Env& e) {
            CallThis<void*>(addr::kIosCtor, e.Mem(kStream));
            std::uint32_t result = U(CallThis<void*>(addr::kIostreamInitCtor, e.Mem(kOut), e.Mem(kStream), -1));
            result ^= U(CallThis<void*>(addr::kIostreamInitCtor, e.Mem(kOut), e.Mem(kStream), 0));
            result ^= U(CallThis<void*>(addr::kIostreamInitCtor, e.Mem(kOut), e.Mem(kStream), 1));
            CallThis<void>(addr::kIosDtor, e.Mem(kStream));
            return result;
        }),
        V("buffer dtor", [](Env& e) { CallThis<void>(addr::kStrstreambufDtor, e.Mem(kBuffer)); }),
        S("filebuf fd", [](Env& e) {
            CallThis<void*>(addr::kFilebufCtorFd, e.Mem(kBuffer), 5);
            CallThis<void>(addr::kFilebufDtor, e.Mem(kBuffer));
            return U(e.Mem<Filebuf>(kBuffer)->fd);
        }),
        S("filebuf closed ops", [](Env& e) {
            CallThis<void*>(addr::kFilebufCtor, e.Mem(kBuffer));
            std::uint32_t result = CallThis<std::uint32_t>(addr::kFilebufSync, e.Mem(kBuffer));
            result = result * 3 + CallThis<std::uint32_t>(addr::kFilebufUnderflow, e.Mem(kBuffer));
            result = result * 3 + CallThis<std::uint32_t>(addr::kFilebufOverflow, e.Mem(kBuffer), std::int32_t{'x'});
            result = result * 3 + U(CallThis<void*>(addr::kFilebufClose, e.Mem(kBuffer)));
            result = result * 3 + CallThis<std::uint32_t>(addr::kFilebufSeekoff, e.Mem(kBuffer), 0, kSeekBeg, kModeIn);
            return result;
        }),
        S("filebuf deleting dtor 0", [](Env& e) { return U(Virtual<void*>(e.Mem(kBuffer), Slot::DeletingDestructor, 0u)); }),
    };
    return s;
}

// cout and cerr: the start-up functions on the real statics (saved and
// restored around each run).
Scenario StandardStreamsScenario() {
    Scenario s{"StandardStreams"};
    auto regionStart = [] { return reinterpret_cast<std::uint8_t*>(&game::g_coutIostreamInit.get()); };
    auto regionEnd = [] { return reinterpret_cast<std::uint8_t*>(&game::g_cerr.get()) + kOstreamSize; };
    s.before = [=](Env& e) { e.saved.assign(regionStart(), regionEnd()); };
    s.after = [=](Env& e) {
        for (void* stream : {static_cast<void*>(&game::g_cout.get()), static_cast<void*>(&game::g_cerr.get())}) {
            Ios* ios = IosOf(stream);
            if (ios->bp != nullptr && e.Inside(ios->bp)) {
                DeleteCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(ios->bp->lock));
            }
            DeleteCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(ios->lock));
        }
        std::memcpy(regionStart(), e.saved.data(), e.saved.size());
    };
    s.observe = [=](Env&) { return std::vector<std::uint8_t>(regionStart(), regionEnd()); };
    s.steps = {
        S("init cout", [](Env&) { CallCdecl<void>(addr::kInitCout); return 0u; }),
        S("cout init", [](Env&) { CallCdecl<void>(addr::kInitCoutIostreamInit); return 0u; }),
        S("init cerr", [](Env&) { CallCdecl<void>(addr::kInitCerr); return 0u; }),
        S("cerr init", [](Env&) { CallCdecl<void>(addr::kInitCerrIostreamInit); return 0u; }),
    };
    return s;
}

std::vector<Scenario> AllScenarios() {
    return {OstrstreamScenario(), StrstreambufScenario(), StreambufScenario(), OfstreamScenario(),
            FstreamScenario(),    StandardStreamsScenario()};
}

// Deliberately wrong: ios::clear ORs the state in.
void __fastcall WrongClear(Ios* self, void*, std::int32_t state) {
    self->state |= state;
}

// Deliberately wrong: writepad drops the leader and the padding.
Ostream* __fastcall WrongWritepad(Ostream* self, void*, const char*, const char* text) {
    const auto length = static_cast<std::int32_t>(std::strlen(text));
    Virtual<std::int32_t>(IosOf(self)->bp, Slot::Xsputn, text, length);
    return self;
}

}  // namespace

S3RE_TEST(HostIos_MatchOriginal) {
    Coverage().clear();
    for (const Scenario& scenario : AllScenarios()) {
        RunAndCompare(ctx, scenario);
    }
    // Every host version that can be patched over must have run.
    const std::vector<HostEntry> sorted = SortedEntries();
    int missing = 0;
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        if (!TooShort(sorted, i) && Coverage()[sorted[i].address] == 0) {
            ctx.Fail(__FILE__, __LINE__, "host version %s (0x%08x) never ran", sorted[i].name,
                     static_cast<unsigned>(sorted[i].address));
            ++missing;
        }
    }
    S3RE_EXPECT_EQ(missing, 0);
    S3RE_EXPECT_EQ(sorted.size(), static_cast<std::size_t>(kFamilySize));
}

S3RE_TEST(HostIos_TinyFunctions) {
    // strstreambuf::sync 0x61d9b2 (xor eax,eax; ret) and ~Iostream_init
    // 0x61cb23 (ret): too short to patch; compared directly.
    alignas(16) std::uint8_t a[sizeof(Strstreambuf)];
    alignas(16) std::uint8_t b[sizeof(Strstreambuf)];
    ctx.rng().Fill(a, sizeof(a));
    std::memcpy(b, a, sizeof(a));
    const auto original = CallThis<std::int32_t>(addr::kStrstreambufSync, a);
    const auto ours = Host_Strstreambuf_Sync(reinterpret_cast<Strstreambuf*>(b), nullptr);
    S3RE_EXPECT_EQ(original, ours);
    S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
    CallThis<void>(addr::kIostreamInitDtor, a);
    Host_IostreamInit_Dtor(b, nullptr);
    S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
}

// The scenarios do real work (guards against both runs failing alike):
// the ofstream wrote its file, the fstream read its text (original runs).
S3RE_TEST(HostIos_ScenariosDoWork) {
    const RunResult written = RunScenario(OfstreamScenario(), false, {});
    const std::vector<std::uint8_t>& file = written.steps.back().files[0];
    const std::string text(file.begin(), file.end());
    // seekp wrote X and Y over "line one"; text mode wrote CR LF; app,
    // the small buffer and the unbuffered writes appended.
    S3RE_EXPECT(text == "XineYone\r\n42\r\nabc\r\n7tail\r\n0123456789ABCDEFGHIJunbufz");
    const RunResult read = RunScenario(FstreamScenario(), false, {});
    const std::vector<std::uint8_t>& arena = read.steps.back().arena;
    // Text mode read " world\r\n" as " world\n"; the binary, unbuffered
    // reads kept the CR.
    S3RE_EXPECT(std::memcmp(arena.data() + kOut + 8, " world\n", 7) == 0);
    S3RE_EXPECT(std::memcmp(arena.data() + kOut + 32, "   hel", 6) == 0);
    S3RE_EXPECT(std::memcmp(arena.data() + kOut + 64, "  hello world\r\n", 15) == 0);
}

S3RE_TEST(HostIos_CatchesWrongVersion) {
    {
        test::Context quiet(ctx.name(), 1, /*quiet=*/true);
        RunAndCompare(quiet, OstrstreamScenario(), {{addr::kIosClear, reinterpret_cast<const void*>(&WrongClear)}});
        S3RE_EXPECT(quiet.failures() > 0);
    }
    {
        test::Context quiet(ctx.name(), 1, /*quiet=*/true);
        RunAndCompare(quiet, OstrstreamScenario(),
                      {{addr::kOstreamWritepad, reinterpret_cast<const void*>(&WrongWritepad)}});
        S3RE_EXPECT(quiet.failures() > 0);
    }
}

}  // namespace s3re::msvc6::old_ios
