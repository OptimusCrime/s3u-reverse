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

#include "game/framework/console_thread_layout.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kStringAssign = 0x00401d60;          // std::string::assign(x, pos, n)

constexpr std::uint32_t kWholeString = 0xffffffffu;  // the literal -1 some calls push instead of npos
constexpr std::uint32_t kFolderChars = 150;
constexpr std::uint32_t kStateB4 = 1;
constexpr std::uint32_t kValueBc = 13;

constexpr std::size_t kLeftoverBytes = 200;           // the original's local char buffer
constexpr std::size_t kLeftoverBelowEntry = 0xd4;     // its distance below the entry ESP (in the thunk as a literal)

msvc6::String* Arg(msvc6::String* p) { return p; }

#if S3RE_WITH_TESTS
template <typename Target, typename... A>
std::uint32_t Call(Target fn, const void* self, A... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, A...);
    return reinterpret_cast<Fn>(fn)(self, nullptr, args...);
}
#endif  // S3RE_WITH_TESTS

void NewString(String* s) {
    std::memset(s, 0, sizeof(String));
    s->Tidy(0u);
}

void DestroyString(String* s) {
    s->Erase(0u, msvc6::detail::Npos());
    s->Tidy(1u);
}

// `target` = string(text) through a substring copy, as the original does
// for both folder values.
void AssignThroughCopies(String* target, const char* text) {
    String built;
    String copy;
    std::uint8_t allocator = 0;
    NewString(&built);
    built.AssignChars(text, static_cast<std::uint32_t>(std::strlen(text)));
    std::memset(&copy, 0, sizeof(copy));
    const msvc6::String* const made =
        copy.FromSubstr(&built, 0u, kWholeString, &allocator);
    target->AssignSubstr(made, 0u, msvc6::detail::Npos());
    copy.Tidy(1u);
    built.Tidy(1u);
}

}  // namespace

// The leftover stack text, copied by the entry thunk (one more byte: always
// a zero).
char g_consoleLeftover[kLeftoverBytes + 1];
static_assert(kLeftoverBytes == 200 && kLeftoverBelowEntry == 0xd4, "the thunk's literals");

void* __fastcall CConsoleThread_ConstructBody(ConsoleThreadFields* self, void* edx, void* instance, const char* cmdLine,
                                              std::uint32_t showCmd, std::uint32_t mostDerived);
void* __fastcall CConsoleThread_Construct(ConsoleThreadFields* self, void* edx, std::uintptr_t instance, std::uintptr_t cmdLine,
                                          std::uint32_t showCmd, std::uint32_t mostDerived);
using ConsoleThreadConstructFn = decltype(&CConsoleThread_Construct);

S3RE_HOOK(0x004043d0, CConsoleThread_Construct, ConsoleThreadConstructFn,
          Original_CConsoleThread_Construct, CConsoleThread_Construct);

// Purpose: the entry: saves the stack leftover the original reads as its
// folder text (see the header), then runs the constructor.
// In 64 bits there is no such leftover: the text stays empty, what it is in
// practice.
#ifdef _WIN64
void* __fastcall CConsoleThread_Construct(ConsoleThreadFields* self, void*, std::uintptr_t instance, std::uintptr_t cmdLine,
                                          std::uint32_t showCmd, std::uint32_t mostDerived) {
    return CConsoleThread_ConstructBody(self, nullptr, reinterpret_cast<void*>(instance),
                                        reinterpret_cast<const char*>(cmdLine), showCmd, mostDerived);
}
#else
__declspec(naked) void* __fastcall CConsoleThread_Construct(ConsoleThreadFields*, void*, std::uintptr_t, std::uintptr_t,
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
#endif  // _WIN64

// The game folder's text (0x404569): set, then cut to what the leftover
// stack text gives.
static void SetGameFolder() {
    String* const folder = &g_gameFolder;
    String first;
    NewString(&first);
    AssignThroughCopies(&first, texts::kConsoleFolderPlaceholder.c_str());
    folder->AssignSubstr(&first, 0u, msvc6::detail::Npos());
    String folderCopy;
    NewString(&folderCopy);
    folderCopy.AssignSubstr(folder, 0u, kWholeString);
    String leftover;
    NewString(&leftover);
    AssignThroughCopies(&leftover, g_consoleLeftover);
    String limited;
    NewString(&limited);
    limited.AssignSubstr(&leftover, 0u, kFolderChars);
    folder->AssignSubstr(&limited, 0u, msvc6::detail::Npos());
    DestroyString(&limited);
    DestroyString(&leftover);
    folderCopy.Erase(0u, msvc6::detail::Npos());
    msvc6::detail::Release(folderCopy.ptr);  // the inline _Tidy(true) (0x4047dd)
    msvc6::detail::Clear(&folderCopy);
    DestroyString(&first);
}

ConsoleThreadFields::ConsoleThreadFields(void* programInstance, const char* programCommandLine, std::uint32_t show)
    : CThread(0, 0,
              (S3RE_ORIGINAL_VBTABLE(this, 4, kCConsoleThread),
               S3RE_ORIGINAL_VBTABLE(static_cast<CMessagedThread*>(this), 0, kCConsoleThread_messaged))),
      CMessageQueue(nullptr),
      CGameAppDraw(programInstance, programCommandLine, show),
      game_state(0),
      console_queue(nullptr),
      object4c(nullptr),
      object50(nullptr),
      main_window(nullptr),
      direct_draw(nullptr),
      mouse(nullptr),
      object60(nullptr),
      draw_thread(nullptr),
      logic_90(nullptr),
      menu_draw_thread(nullptr),
      net_session(nullptr),
      net_thread(nullptr),
      lobby(nullptr),
      lobby_manager(nullptr),
      ready_b0(0),
      exiting_b1(0),
      network_b2(0),
      winsock_b3(0),
      steps_b4(kStateB4),
      step_key_b8(0) {
    S3RE_PART_FUNCTION(ConsoleThread_ConstructPart, 24);
    S3RE_ORIGINAL_VTABLE(this, kCConsoleThread);
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCConsoleThread_thread);
    S3RE_ORIGINAL_VTABLE(static_cast<framework::CWin32Handle*>(this), kCConsoleThread_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCConsoleThread_queue);
    value_bc = kValueBc;
    SetGameFolder();
}

// The constructor under its second name (S3RE_PART_FUNCTION), with the hidden
// last argument.
extern "C" ConsoleThreadFields* __fastcall ConsoleThread_ConstructPart(ConsoleThreadFields* self, S3RE_PART_EDX(void* edx)
                                                                       void* instance, const char* cmdLine,
                                                                       std::uint32_t showCmd,
                                                                       std::uint32_t mostDerived) noexcept(false);

// Purpose: constructor of the application object (CConsoleThread): the
// framework bases, its events, mutex and state, and the game folder.
void* __fastcall CConsoleThread_ConstructBody(ConsoleThreadFields* self, void*, void* instance, const char* cmdLine,
                                              std::uint32_t showCmd, std::uint32_t mostDerived) {
    return ConsoleThread_ConstructPart(self, S3RE_PART_EDX(nullptr) instance, cmdLine, showCmd, mostDerived);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (b3-part4; run and passed 2026-12-09, t6). A static arena holds the object
// (the real vbtables give the part offsets); the base classes', the events'
// and the mutex's constructors and the string functions run, these on the game
// heap; g_app is null before and restored. g_gameFolder is saved, set empty per run and restored. Each run is
// called from the same helper after the stack below it was filled with a
// per-case leftover text (sometimes empty, sometimes over 150 characters).
// Compared: EAX, the arena, whether g_app is the object, the folder's text.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kArenaBytes = 0x200;
alignas(16) std::uint8_t g_arena[kArenaBytes];

struct Outcome {
    std::uint32_t eax = 0;
    bool appIsObject = false;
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
        reinterpret_cast<std::uintptr_t>(fn(reinterpret_cast<ConsoleThreadFields*>(g_arena + 0x40), nullptr, 0x11110000u, 0x22220000u, 5, mostDerived)));
}

Outcome RunOnce(ConsoleThreadConstructFn fn, const std::uint8_t* arena, std::uint32_t mostDerived) {
    Outcome out;
    std::memcpy(g_arena, arena, kArenaBytes);
    String* const folder = &g_gameFolder;
    std::memset(folder, 0, sizeof(String));
    framework::CApplication* const savedApp = g_app.get();
    g_app = nullptr;  // (a second application is an assertion)
    out.eax = RunPrimed(fn, mostDerived) - static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_arena));
    out.appIsObject = g_app.get() == reinterpret_cast<framework::CApplication*>(g_arena + 0x40);
    g_app = savedApp;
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
        // The vbptrs (a constructor without mostDerived leaves them).
        const auto Store = [](std::uint8_t* at, std::uint32_t value) { std::memcpy(at, &value, sizeof(value)); };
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
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT(a.appIsObject && b.appIsObject) ||
            !S3RE_EXPECT_MEM_EQ(a.arena, b.arena, kArenaBytes) || !S3RE_EXPECT(a.folder == b.folder)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            break;
        }
    }
    std::memcpy(folder, &saved, sizeof(String));
}

// Wrong: the folder keeps the whole leftover text (no 150 limit).
void* __fastcall WrongConstruct(ConsoleThreadFields* self, void* edx, std::uint32_t instance, std::uint32_t cmdLine,
                                std::uint32_t showCmd, std::uint32_t mostDerived) {
    void* const result = CConsoleThread_Construct(self, edx, instance, cmdLine, showCmd, mostDerived);
    Call(kStringAssign, &g_gameFolder, reinterpret_cast<std::uintptr_t>(Arg(&g_gameFolder)), 0u, msvc6::detail::Npos());
    self->value_bc += 1;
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
