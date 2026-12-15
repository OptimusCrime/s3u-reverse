// CConsoleThread::CConsoleThread (0x004043d0; Console.cpp; b3-part4).
// thiscall (instance, cmdLine, showCmd, mostDerived) ret 10h, EAX = this.
// WinMain 0x45a120 constructs the application object on its stack.
//
// - mostDerived: the vbptrs +4 = 0x655428, +0xc = 0x65541c, the virtual
//   bases CThread(+0xd8)(0, 0) 0x60df70 and CMessageQueue(+0x104)(0)
//   0x60d690;
// - DirectX::CGameAppDraw(instance, cmdLine, showCmd, 0) 0x5b58d0;
// - +0x44..+0x60 = 0; the events +0x64 and +0x78 (Win32::CEvent 0x60c510);
//   +0x8c, +0x90, +0x94, +0x9c, +0xa0, +0xa8, +0xac = 0, the bytes
//   +0xb0..+0xb3 = 0, +0xb4 = 1, +0xb8 = 0; the mutex +0xc0
//   (Win32::CMutex 0x60c9e0);
// - the vtables (the primary 0x6553fc, the CThread part's 0x6553d4 /
//   0x6553c8, the CMessageQueue part's 0x6553b8) and the vtordisps (entry
//   - 0xd4 / entry - 0x100), as the other application constructors
//   (win32_app_constructors.cpp); +0xbc = 13;
// - the game folder g_gameFolder (0x7a7c80), through string temporaries
//   (all the game's MSVC 6 string functions, called in the original's
//   order so the heap sees the same blocks): first "fjkdsfjdskfsdkjfsd"
//   (0x695cd0; string(text), a substring copy 0x4078a0, assign 0x401d60),
//   a copy of it taken (and dropped at the end), then the first 150
//   characters of a 200-byte local char buffer that nothing writes: the
//   folder is whatever text the stack held there (WinMain's earlier
//   calls; in practice empty, so the paths are relative to the current
//   directory). Each temporary is erased (0x407b10) and freed (_Tidy(true)
//   0x402170; the copy's release inline).
//
// The buffer: the original's lies at entry ESP - 0xd4 (its frame: SEH
// record 0xc bytes, locals 0x134, three saved registers; the buffer at
// ESP + 0x78 after them), up to the SEH record. Our entry is a naked thunk that copies those 200
// bytes to a static before any of our code touches the stack, so the
// folder gets the same leftover text. Known difference: a leftover text of
// 200 or more characters without a zero (the original's strlen would run
// on into its saved registers; ours stops at 200); only the length of a
// temporary's block would differ, the folder still gets the first 150.
// The EH states only unwind on an exception (out of memory); ours has no
// unwinding.

#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CThread_Construct(void* self, void* /*edx*/, std::uint32_t a,
                                                 std::uint32_t b);  // framework/framework_helpers.cpp
void* __fastcall Win32_CMessageQueue_Construct(void* self, void* /*edx*/,
                                               std::uint32_t window);  // framework/win32_classes.cpp
void* __fastcall DirectX_CGameAppDraw_Construct(void* self, void* /*edx*/, std::uint32_t instance, std::uint32_t b,
                                                std::uint32_t c,
                                                std::uint32_t mostDerived);  // framework/win32_app_constructors.cpp
std::uint32_t __fastcall Win32_CEvent_Construct(void* self, void* /*edx*/);  // framework/framework_small.cpp
void* __fastcall Win32_CMutex_Construct(void* self, void* /*edx*/);          // framework/win32_app_members.cpp

namespace {

using msvc6::String;

constexpr std::uintptr_t kThreadConstruct = 0x0060df70;       // Win32::CThread::CThread(a, b)
constexpr std::uintptr_t kQueueConstruct = 0x0060d690;        // Win32::CMessageQueue::CMessageQueue(window)
constexpr std::uintptr_t kGameAppDrawConstruct = 0x005b58d0;  // DirectX::CGameAppDraw::CGameAppDraw
constexpr std::uintptr_t kEventConstruct = 0x0060c510;        // Win32::CEvent::CEvent
constexpr std::uintptr_t kMutexConstruct = 0x0060c9e0;        // Win32::CMutex::CMutex
constexpr std::uintptr_t kStringTidy = 0x00402170;            // std::string::_Tidy(built)
constexpr std::uintptr_t kStringAssignText = 0x004021c0;      // std::string::assign(text, n)
constexpr std::uintptr_t kStringSubstr = 0x004078a0;          // std::string::string(x, pos, n, allocator)
constexpr std::uintptr_t kStringAssign = 0x00401d60;          // std::string::assign(x, pos, n)
constexpr std::uintptr_t kStringErase = 0x00407b10;           // std::string::erase(pos, n)

constexpr std::uint32_t kThreadPart = 0xd8;
constexpr std::uint32_t kQueuePart = 0x104;
constexpr std::int32_t kThreadDistance = 0xd4;
constexpr std::int32_t kQueueDistance = 0x100;
constexpr std::uint32_t kWholeString = 0xffffffffu;  // the literal -1 some calls push instead of npos
constexpr std::uint32_t kFolderChars = 150;
constexpr std::uint32_t kStateB4 = 1;
constexpr std::uint32_t kValueBc = 13;

constexpr std::size_t kLeftoverBytes = 200;           // the original's local char buffer
constexpr std::size_t kLeftoverBelowEntry = 0xd4;     // its distance below the entry ESP (in the thunk as a literal)

#pragma pack(push, 1)
struct ConsoleThreadFields {
    std::uint8_t unk00[0x44];
    std::uint32_t zero44[8];    // +0x44..+0x60
    std::uint8_t event64[0x14];  // +0x64 Win32::CEvent
    std::uint8_t event78[0x14];  // +0x78 Win32::CEvent
    std::uint32_t unk8c;         // +0x8c
    std::uint32_t unk90;         // +0x90
    std::uint32_t unk94;         // +0x94
    std::uint32_t unk98;
    std::uint32_t unk9c;         // +0x9c
    std::uint32_t unka0;         // +0xa0
    std::uint32_t unka4;
    std::uint32_t unka8;         // +0xa8
    std::uint32_t unkac;         // +0xac
    std::uint8_t flagsb0[4];     // +0xb0..+0xb3
    std::uint32_t unkb4;         // +0xb4 (1)
    std::uint32_t unkb8;         // +0xb8
    std::uint32_t unkbc;         // +0xbc (13)
    std::uint8_t mutexc0[0x18];  // +0xc0 Win32::CMutex
};
#pragma pack(pop)
static_assert(offsetof(ConsoleThreadFields, event64) == 0x64);
static_assert(offsetof(ConsoleThreadFields, event78) == 0x78);
static_assert(offsetof(ConsoleThreadFields, unk8c) == 0x8c);
static_assert(offsetof(ConsoleThreadFields, unkac) == 0xac);
static_assert(offsetof(ConsoleThreadFields, unkb4) == 0xb4);
static_assert(offsetof(ConsoleThreadFields, unkbc) == 0xbc);
static_assert(offsetof(ConsoleThreadFields, mutexc0) == 0xc0);

std::uint32_t Arg(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

template <typename Target, typename... A>
std::uint32_t Call(Target fn, const void* self, A... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, A...);
    return reinterpret_cast<Fn>(fn)(self, nullptr, args...);
}

void Store(std::uint8_t* at, std::uint32_t value) { std::memcpy(at, &value, sizeof(value)); }
std::int32_t Entry(const std::uint8_t* vbptr, int index) {
    std::uint32_t table;
    std::memcpy(&table, vbptr, sizeof(table));
    return reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(table))[index];
}

void NewString(String* s) {
    std::memset(s, 0, sizeof(String));
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 0u);
}

void DestroyString(String* s) {
    Call(S3RE_CALL(kStringErase, msvc6::String_Erase), s, 0u, msvc6::detail::Npos());
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), s, 1u);
}

// `target` = string(text) through a substring copy, as the original does
// for both folder values.
void AssignThroughCopies(String* target, const char* text) {
    String built;
    String copy;
    std::uint8_t allocator = 0;
    NewString(&built);
    Call(S3RE_CALL(kStringAssignText, msvc6::String_AssignChars), &built, Arg(text),
         static_cast<std::uint32_t>(std::strlen(text)));
    std::memset(&copy, 0, sizeof(copy));
    const std::uint32_t made =
        Call(S3RE_CALL(kStringSubstr, msvc6::String_FromSubstr), &copy, Arg(&built), 0u, kWholeString, Arg(&allocator));
    Call(S3RE_CALL(kStringAssign, msvc6::String_AssignSubstr), target, made, 0u, msvc6::detail::Npos());
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &copy, 1u);
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &built, 1u);
}

}  // namespace

// The leftover stack text, copied by the entry thunk (one more byte: always
// a zero).
char g_consoleLeftover[kLeftoverBytes + 1];
static_assert(kLeftoverBytes == 200 && kLeftoverBelowEntry == 0xd4, "the thunk's literals");

void* __fastcall CConsoleThread_ConstructBody(void* self, void* edx, std::uint32_t instance, std::uint32_t cmdLine,
                                              std::uint32_t showCmd, std::uint32_t mostDerived);
void* __fastcall CConsoleThread_Construct(void* self, void* edx, std::uint32_t instance, std::uint32_t cmdLine,
                                          std::uint32_t showCmd, std::uint32_t mostDerived);
using ConsoleThreadConstructFn = decltype(&CConsoleThread_Construct);

S3RE_HOOK(0x004043d0, CConsoleThread_Construct, ConsoleThreadConstructFn,
          Original_CConsoleThread_Construct, CConsoleThread_Construct);

// Purpose: the entry: saves the stack leftover the original reads as its
// folder text (see the header), then runs the constructor.
__declspec(naked) void* __fastcall CConsoleThread_Construct(void*, void*, std::uint32_t, std::uint32_t,
                                                            std::uint32_t, std::uint32_t) {
    __asm {
        push esi
        push edi
        push ecx
        lea esi, [esp - 0xc8]  // the entry ESP (esp + 12 after 3 pushes) - 0xd4
        mov edi, offset g_consoleLeftover
        mov ecx, 50            // 200 bytes
        cld
        rep movsd
        pop ecx
        pop edi
        pop esi
        jmp CConsoleThread_ConstructBody
    }
}

// Purpose: constructor of the application object (CConsoleThread): the
// framework bases, its events, mutex and state, and the game folder.
void* __fastcall CConsoleThread_ConstructBody(void* self, void*, std::uint32_t instance, std::uint32_t cmdLine,
                                              std::uint32_t showCmd, std::uint32_t mostDerived) {
    auto* object = static_cast<std::uint8_t*>(self);
    auto* fields = static_cast<ConsoleThreadFields*>(self);
    if (mostDerived != 0) {
        Store(object + 4, vbtables::kCConsoleThread);
        Store(object + 0xc, vbtables::kCConsoleThread_messaged);
        Call(S3RE_CALL(kThreadConstruct, Win32_CThread_Construct), object + kThreadPart, 0u, 0u);
        Call(S3RE_CALL(kQueueConstruct, Win32_CMessageQueue_Construct), object + kQueuePart, 0u);
    }
    Call(S3RE_CALL(kGameAppDrawConstruct, DirectX_CGameAppDraw_Construct), self, instance, cmdLine, showCmd, 0u);
    for (std::uint32_t& word : fields->zero44) {
        word = 0;
    }
    Call(S3RE_CALL(kEventConstruct, Win32_CEvent_Construct), fields->event64);
    Call(S3RE_CALL(kEventConstruct, Win32_CEvent_Construct), fields->event78);
    fields->unk8c = 0;
    fields->unk90 = 0;
    fields->unk94 = 0;
    fields->unk9c = 0;
    fields->unka0 = 0;
    fields->unka8 = 0;
    fields->unkac = 0;
    std::memset(fields->flagsb0, 0, sizeof(fields->flagsb0));
    fields->unkb4 = kStateB4;
    fields->unkb8 = 0;
    Call(S3RE_CALL(kMutexConstruct, Win32_CMutex_Construct), fields->mutexc0);

    // The vtables and vtordisps (0x40450e).
    std::uint8_t* const vbptr = object + 4;
    Store(object, vtables::kCConsoleThread);
    Store(vbptr + Entry(vbptr, 1), vtables::kCConsoleThread_thread);
    Store(vbptr + Entry(vbptr, 1) + 4, vtables::kCConsoleThread_handle);
    Store(vbptr + Entry(vbptr, 2), vtables::kCConsoleThread_queue);
    Store(object + Entry(vbptr, 1), static_cast<std::uint32_t>(Entry(vbptr, 1) - kThreadDistance));
    Store(object + Entry(vbptr, 2), static_cast<std::uint32_t>(Entry(vbptr, 2) - kQueueDistance));
    fields->unkbc = kValueBc;

    // The game folder (0x404569).
    String* const folder = &g_gameFolder;
    String first;
    NewString(&first);
    AssignThroughCopies(&first, texts::kConsoleFolderPlaceholder.c_str());
    Call(S3RE_CALL(kStringAssign, msvc6::String_AssignSubstr), folder, Arg(&first), 0u, msvc6::detail::Npos());
    String folderCopy;
    NewString(&folderCopy);
    Call(S3RE_CALL(kStringAssign, msvc6::String_AssignSubstr), &folderCopy, Arg(folder), 0u, kWholeString);
    String leftover;
    NewString(&leftover);
    AssignThroughCopies(&leftover, g_consoleLeftover);
    String limited;
    NewString(&limited);
    Call(S3RE_CALL(kStringAssign, msvc6::String_AssignSubstr), &limited, Arg(&leftover), 0u, kFolderChars);
    Call(S3RE_CALL(kStringAssign, msvc6::String_AssignSubstr), folder, Arg(&limited), 0u, msvc6::detail::Npos());
    DestroyString(&limited);
    DestroyString(&leftover);
    Call(S3RE_CALL(kStringErase, msvc6::String_Erase), &folderCopy, 0u, msvc6::detail::Npos());
    msvc6::detail::Release(folderCopy.ptr);  // the inline _Tidy(true) (0x4047dd)
    msvc6::detail::Clear(&folderCopy);
    DestroyString(&first);
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (b3-part4; run and passed 2026-12-09, t6). A static arena holds the object
// (the real vbtables give the part offsets); the CThread, CMessageQueue,
// CGameAppDraw, CEvent and CMutex constructors are recording stubs
// (test/callee_stub.h); the string functions run for real on the game
// heap. g_gameFolder is saved, set empty per run and restored. Each run is
// called from the same helper after the stack below it was filled with a
// per-case leftover text (sometimes empty, sometimes over 150 characters).
// Compared: EAX, the calls, the arena and the folder's text.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kArenaBytes = 0x200;
alignas(16) std::uint8_t g_arena[kArenaBytes];

struct Outcome {
    std::uint32_t eax = 0;
    std::vector<test::StubCall> calls;
    std::uint8_t arena[kArenaBytes];
    std::string folder;
};

std::uint8_t g_fill[0x400];

// Fills the stack below the caller's frame with g_fill (the region the next
// call's frame will use).
__declspec(noinline) void FillStackBelow() {
    volatile std::uint8_t area[0x400];
    for (std::size_t i = 0; i < sizeof(area); ++i) {
        area[i] = g_fill[i];
    }
}

__declspec(noinline) std::uint32_t RunPrimed(ConsoleThreadConstructFn fn, std::uint32_t mostDerived) {
    FillStackBelow();
    return static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(fn(g_arena + 0x40, nullptr, 0x11110000u, 0x22220000u, 5, mostDerived)));
}

Outcome RunOnce(ConsoleThreadConstructFn fn, const std::uint8_t* arena, std::uint32_t mostDerived) {
    Outcome out;
    std::memcpy(g_arena, arena, kArenaBytes);
    String* const folder = &g_gameFolder;
    std::memset(folder, 0, sizeof(String));
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(g_arena));
        stubs.Install<2, kThreadConstruct>();
        stubs.Install<1, kQueueConstruct>();
        stubs.Install<4, kGameAppDrawConstruct>();
        stubs.Install<0, kEventConstruct>();
        stubs.Install<0, kMutexConstruct>();
        out.eax = RunPrimed(fn, mostDerived) - static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_arena));
        out.calls = stubs.Take();
    }
    std::memcpy(out.arena, g_arena, kArenaBytes);
    out.folder.assign(folder->ptr != nullptr ? folder->ptr : "", folder->len);
    return out;
}

void Compare(test::Context& ctx, ConsoleThreadConstructFn ours, int cases) {
    String* const folder = &g_gameFolder;
    String saved;
    std::memcpy(&saved, folder, sizeof(String));
    for (int i = 0; i < cases; ++i) {
        std::uint8_t arena[kArenaBytes];
        for (auto& b : arena) {
            b = static_cast<std::uint8_t>(ctx.rng().Next32());
        }
        // The vbptr the base constructor would leave (the stub doesn't).
        Store(arena + 0x40 + 4, vbtables::kCConsoleThread);
        Store(arena + 0x40 + 0xc, vbtables::kCConsoleThread_messaged);
        for (auto& b : g_fill) {
            const std::uint32_t r = ctx.rng().Below(40);
            b = static_cast<std::uint8_t>(r == 0 ? 0 : 'a' + r % 26);
        }
        if (ctx.rng().Chance(1, 3)) {
            std::memset(g_fill, 0, sizeof(g_fill));
        }
        const std::uint32_t mostDerived = ctx.rng().Chance(1, 4) ? 0 : 1;
        const Outcome a = RunOnce(Original_CConsoleThread_Construct, arena, mostDerived);
        const Outcome b = RunOnce(ours, arena, mostDerived);
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT(a.calls == b.calls) ||
            !S3RE_EXPECT_MEM_EQ(a.arena, b.arena, kArenaBytes) || !S3RE_EXPECT(a.folder == b.folder)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            break;
        }
    }
    std::memcpy(folder, &saved, sizeof(String));
}

// Wrong: the folder keeps the whole leftover text (no 150 limit).
void* __fastcall WrongConstruct(void* self, void* edx, std::uint32_t instance, std::uint32_t cmdLine,
                                std::uint32_t showCmd, std::uint32_t mostDerived) {
    void* const result = CConsoleThread_Construct(self, edx, instance, cmdLine, showCmd, mostDerived);
    Call(kStringAssign, &g_gameFolder, Arg(&g_gameFolder), 0u, msvc6::detail::Npos());
    static_cast<ConsoleThreadFields*>(self)->unkbc += 1;
    return result;
}

}  // namespace

S3RE_TEST(ConsoleThreadConstruct_MatchOriginal) {
    Compare(ctx, &CConsoleThread_Construct, 500);
}

S3RE_TEST(ConsoleThreadConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 50);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
