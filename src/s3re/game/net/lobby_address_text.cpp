// Lobby::CSocketAddress::GetText (0x005ecee0, was Lobby_sub_5ecee0;
// Dirk\Lobby.cpp; layout in lobby_socket_address.cpp): the address as text.
// thiscall (std::string* result, bool withPort) ret 8; EAX = result; the
// name is ours.
//   A local text made empty (_Tidy(false); its allocator byte U1, an
//   uninitialized frame byte). Resolve (0x5ed710). When the host name (+0x14)
//   differs from "" (compare 0x40a0e0 against 0x7a7868) the text is assigned
//   from it (0x401d60 (x, 0, npos); Resolve has just emptied a resolvable
//   name, so this is for a failed one only); otherwise from inet_ntoa(the
//   address) (0x5ec890) through a temporary (allocator U1, _Tidy(false),
//   assign(s, strlen) 0x4021c0, assigned, _Tidy(true)), or from "" when
//   that is null. withPort: a temporary ":" (string(":" 0x69748c) 0x407a50
//   with allocator U1, copied by string(x, 0, -1) 0x4078a0 with allocator U2
//   (another uninitialized frame byte) into a second one, assigned (npos) to
//   a third (allocator U1), both freed), then _ltoa(ntohs(port), buffer,
//   10) (0x5ec870, 0x6212f7), ":" + buffer (0x401c70) appended to the text
//   (append(x, 0, npos) 0x42f920); the temporaries erased (0x407b10) and
//   freed (_Tidy(true)). Finally the result (allocator U2, _Tidy(false))
//   assigned from the text (0x401d60 (x, 0, -1)); the text erased and freed.
// Known difference: the result's allocator byte is U2, an uninitialized
// byte of the original's frame (ours 0, docs/reimplementation_notes.md; the
// test leaves it out); every other U1/U2 string is a freed temporary.
// Unwinding (handler 0x64e1ca, EH map 0x6899d8, 11 states): on a throw
// (out of memory, or Resolve's socket error) the temporaries, the text and
// (once assigned) the result are freed; ours: one framework::UndoOnUnwind
// per state, nested as the map chains them (c5; states in the comments).

#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __fastcall String_CompareText(const String* self, void* /*edx*/, const char* s);  // ../msvc6/string.cpp
char* __cdecl Crt_ltoa(std::uint32_t value, char* buffer, std::uint32_t radix);         // ../msvc6/crt_convert.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

void __fastcall Lobby_CSocketAddress_Resolve(void* self, void* edx);  // lobby_socket_error.cpp
std::uint32_t __fastcall Lobby_Winsock_ntohs(std::uint32_t value);
std::uint32_t __stdcall Lobby_Winsock_inet_ntoa(std::uint32_t address);

using msvc6::String;

using AddressTextFn = String*(__fastcall*)(void* self, void* edx, String* result, std::uint32_t withPort);
String* __fastcall Lobby_CSocketAddress_GetText(void* self, void* edx, String* result, std::uint32_t withPort);
S3RE_HOOK(0x005ecee0, Lobby_CSocketAddress_GetText, AddressTextFn, Original_Lobby_CSocketAddress_GetText,
          Lobby_CSocketAddress_GetText);

namespace {

#pragma pack(push, 1)
struct TextSocketAddress {
    std::uint32_t vtable;   // +0x00
    std::uint16_t family;   // +0x04 AF_INET
    std::uint16_t port;     // +0x06 network order
    std::uint32_t address;  // +0x08 network order
    std::uint8_t zero[8];   // +0x0c sockaddr_in's padding
    String host;            // +0x14 the host name until resolved
};
#pragma pack(pop)
static_assert(sizeof(TextSocketAddress) == 0x24);

constexpr std::uintptr_t kResolve = 0x005ed710;     // CSocketAddress::Resolve
constexpr std::uintptr_t kCompareText = 0x0040a0e0;  // std::string::compare(const char*)
constexpr std::uintptr_t kLtoa = 0x006212f7;         // _ltoa
constexpr std::uint32_t kLiteralNpos = 0xFFFFFFFFu;
constexpr std::uint32_t kRadix = 10;


void MakeEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
}

// The unwind actions of the EH map 0x6899d8: ~string (0x401b60) of a
// complete string, _Tidy_free (0x401d20) of one being built or erased.
void DestroyOnUnwind(String* s) {
    msvc6::String_Destroy(s, nullptr);
}
void TidyFreeOnUnwind(String* s) {
    msvc6::String_TidyFree(s, nullptr);
}

// Erase and free, the string freed with _Tidy_free if the erase throws
// (states 8, 9, 10).
void EraseAndFree(String* s) {
    framework::UndoOnUnwind([&] { msvc6::String_Erase(s, nullptr, 0, msvc6::detail::Npos()); },
                            [&] { TidyFreeOnUnwind(s); });
    msvc6::String_Tidy(s, nullptr, 1);
}

// The address part of the text (inside state 1).
void SetAddressText(TextSocketAddress* a, String* text, std::uint8_t u1) {
    if (S3RE_CALL(kCompareText, msvc6::String_CompareText)(&a->host, nullptr, texts::kEmpty.c_str()) != 0) {
        msvc6::String_AssignSubstr(text, nullptr, &a->host, 0, msvc6::detail::Npos());
        return;
    }
    const auto dotted = reinterpret_cast<const char*>(
        static_cast<std::uintptr_t>(Lobby_Winsock_inet_ntoa(a->address)));
    if (dotted == nullptr) {
        msvc6::String_AssignChars(text, nullptr, texts::kEmpty.c_str(), msvc6::detail::Length(texts::kEmpty.c_str()));
        return;
    }
    String dottedText;
    MakeEmpty(&dottedText, u1);
    msvc6::String_AssignChars(&dottedText, nullptr, dotted, msvc6::detail::Length(dotted));  // (still state 1)
    framework::UndoOnUnwind(  // state 2
        [&] { msvc6::String_AssignSubstr(text, nullptr, &dottedText, 0, msvc6::detail::Npos()); },
        [&] { TidyFreeOnUnwind(&dottedText); });
    msvc6::String_Tidy(&dottedText, nullptr, 1);
}

// ":" and the port appended to the text (inside state 1).
void AppendPort(TextSocketAddress* a, String* text, std::uint8_t u1, std::uint8_t u2) {
    String colon;
    MakeEmpty(&colon, u1);
    framework::UndoOnUnwind(  // state 3
        [&] {
            String literal;
            msvc6::String_FromText(&literal, nullptr, texts::kColon.c_str(), &u1);
            framework::UndoOnUnwind(  // state 4
                [&] {
                    String copy;
                    msvc6::String_FromSubstr(&copy, nullptr, &literal, 0, kLiteralNpos, &u2);
                    framework::UndoOnUnwind(  // state 5
                        [&] { msvc6::String_AssignSubstr(&colon, nullptr, &copy, 0, msvc6::detail::Npos()); },
                        [&] { TidyFreeOnUnwind(&copy); });
                    msvc6::String_Tidy(&copy, nullptr, 1);
                },
                [&] { TidyFreeOnUnwind(&literal); });
            msvc6::String_Tidy(&literal, nullptr, 1);
        },
        [&] { TidyFreeOnUnwind(&colon); });

    framework::UndoOnUnwind(  // state 6
        [&] {
            char digits[20];
            const char* const port =
                S3RE_CALL(kLtoa, msvc6::Crt_ltoa)(Lobby_Winsock_ntohs(a->port) & 0xFFFFu, digits, kRadix);
            String joined;
            msvc6::String_ConcatChars(&joined, &colon, port);
            framework::UndoOnUnwind(  // state 7
                [&] { msvc6::String_AppendSubstr(text, nullptr, &joined, 0, msvc6::detail::Npos()); },
                [&] { DestroyOnUnwind(&joined); });
            EraseAndFree(&joined);  // state 8
        },
        [&] { DestroyOnUnwind(&colon); });
    EraseAndFree(&colon);  // state 9
}

String* GetText(TextSocketAddress* a, String* result, std::uint32_t withPort, String* text) {
    const std::uint8_t u1 = 0;  // (uninitialized bytes of the original's frame;
    const std::uint8_t u2 = 0;  //  only the result's is visible, see above)
    MakeEmpty(text, u1);
    framework::UndoOnUnwind(  // state 1
        [&] {
            S3RE_CALL(kResolve, Lobby_CSocketAddress_Resolve)(a, nullptr);
            SetAddressText(a, text, u1);
            if (static_cast<std::uint8_t>(withPort) != 0) {
                AppendPort(a, text, u1, u2);
            }
            result->allocator = u2;
            msvc6::String_Tidy(result, nullptr, 0);
            msvc6::String_AssignSubstr(result, nullptr, text, 0, kLiteralNpos);
        },
        [&] { DestroyOnUnwind(text); });
    // State 0 (the result, now built, destroyed) around state 10.
    framework::UndoOnUnwind([&] { EraseAndFree(text); }, [&] { DestroyOnUnwind(result); });
    return result;
}

}  // namespace

// Purpose: the lobby address as text ("a.b.c.d", or the unresolved host
// name), optionally with ":port".
String* __fastcall Lobby_CSocketAddress_GetText(void* self, void* /*edx*/, String* result, std::uint32_t withPort) {
    String text;
    return GetText(static_cast<TextSocketAddress*>(self), result, withPort, &text);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Test: a 0x24-byte address of random bytes with an empty host name (null
// buffer, or "" with a count byte: no lookup), and the result a string slot
// at a random place of a buffer; withPort random (only its low byte
// counts). WinSock (inet_ntoa), _ltoa and the string calls are real.
// Compared: EAX (relative), the result (contents; its allocator byte left
// out), both buffers' other bytes.
// ---------------------------------------------------------------------------

namespace {

struct Run {
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> out;
};

Run RunOne(AddressTextFn fn, const std::uint8_t (&start)[sizeof(TextSocketAddress)], bool emptyBuffer,
           std::uint32_t resultAt, std::uint32_t withPort) {
    static std::uint8_t object[sizeof(TextSocketAddress)];
    static std::uint8_t holder[0x40];
    std::memcpy(object, start, sizeof(object));
    std::memset(holder, 0xcd, sizeof(holder));
    auto* const a = reinterpret_cast<TextSocketAddress*>(object);
    a->host.ptr = nullptr;
    a->host.len = 0;
    a->host.res = 0;
    if (emptyBuffer) {
        auto* const block = static_cast<char*>(msvc6::GameOperatorNew(2));
        block[0] = 0;
        block[1] = 0;
        a->host.ptr = block + 1;
    }
    auto* const result = reinterpret_cast<String*>(holder + resultAt);
    Run run;
    run.eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(fn(object, nullptr, result, withPort)) -
                                         reinterpret_cast<std::uintptr_t>(result));
    run.out.insert(run.out.end(), {result->len, result->res, result->ptr != nullptr ? 1u : 0u});
    if (result->ptr != nullptr) {
        run.out.push_back(static_cast<std::uint8_t>(result->ptr[-1]));
        for (std::uint32_t i = 0; i <= result->len && i < 64; ++i) {
            run.out.push_back(static_cast<std::uint8_t>(result->ptr[i]));
        }
    }
    std::memset(result, 0, sizeof(String));
    String host = a->host;
    std::memset(&a->host, 0, sizeof(String));
    run.out.insert(run.out.end(), object, object + sizeof(object));
    run.out.insert(run.out.end(), holder, holder + sizeof(holder));
    run.out.insert(run.out.end(), {host.len, host.ptr != nullptr ? 1u : 0u});
    return run;  // (leaks a few bytes per case)
}

bool Compare(test::Context& ctx, AddressTextFn fn, int cases) {
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        std::uint8_t start[sizeof(TextSocketAddress)];
        rng.Fill(start, sizeof(start));
        const bool emptyBuffer = rng.Chance(1, 3);
        const std::uint32_t resultAt = rng.Below(0x30);
        const std::uint32_t withPort = rng.Chance(1, 2) ? rng.Below(2) : rng.Next32();
        const Run a = RunOne(Original_Lobby_CSocketAddress_GetText, start, emptyBuffer, resultAt, withPort);
        const Run b = RunOne(fn, start, emptyBuffer, resultAt, withPort);
        bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT(a.out == b.out);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (withPort %08x)", n, withPort);
            return false;
        }
    }
    return true;
}

// Unwinding (c5): _ltoa throws a game exception while the text and ":"
// are live (state 6); operator delete records each block it frees (the
// blocks are leaked), so the unwinding's frees and their order are
// compared.
// (t6) operator new is replaced for the run by a bump allocator over an
// arena filled with a fixed byte, and a freed block is recorded by its
// offset there and its first bytes. Before, the blocks came from the real
// heap and the recorded bytes 1..3 went past the string's terminator into
// bytes neither function writes (a ":" erased by ~string is 0, 0, then
// unused capacity: MSVC 6 allocates at least 33 bytes), which differed
// between the two runs now and then. Now those bytes are the arena's fill
// in both runs, and the offset tells which block was freed.
constexpr std::size_t kArenaBytes = 0x4000;
alignas(16) std::uint8_t g_arena[kArenaBytes];
std::size_t g_arenaUsed = 0;
void* __cdecl ArenaNew(std::uint32_t size) {
    const std::size_t at = (g_arenaUsed + 15) & ~static_cast<std::size_t>(15);
    if (at + size > kArenaBytes) {
        return nullptr;
    }
    g_arenaUsed = at + size;
    return g_arena + at;
}
std::vector<std::uint32_t>* g_frees = nullptr;
void __cdecl RecordDelete(void* block) {
    if (g_frees != nullptr && block != nullptr) {
        const auto* bytes = static_cast<const std::uint8_t*>(block);
        const auto offset = static_cast<std::uint32_t>(bytes - g_arena);
        g_frees->insert(g_frees->end(), {0xde1u, offset, bytes[1], bytes[2], bytes[3]});
    }
}
// inet_ntoa through the WinSock entry point (g_winsockEntryPoints[7], null
// in test mode, when the wrapper returns null and the text stays without a
// buffer): a fixed dotted text, so the text owns a block whose free while
// unwinding is compared too.
constexpr std::size_t kInetNtoaEntry = 7;
const char* __stdcall FakeInetNtoa(std::uint32_t) {
    return "10.1.2.3";
}
char* __cdecl ThrowingLtoa(std::int32_t, char*, std::int32_t) {
    static std::uint32_t value = 0x7e57;
    S3RE_CALL(0x0061f027, msvc6::Crt_CxxThrowException)(&value, reinterpret_cast<const void*>(throw_info::kInt));
    return nullptr;
}
bool CallGuarded(AddressTextFn fn, void* object, String* result) {
    __try {
        fn(object, nullptr, result, 1);
        return false;
    } __except (GetExceptionCode() == 0xE06D7363u ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return true;
    }
}
std::vector<std::uint32_t> RunThrowing(AddressTextFn fn, const std::uint8_t (&start)[sizeof(TextSocketAddress)]) {
    static std::uint8_t object[sizeof(TextSocketAddress)];
    std::memcpy(object, start, sizeof(object));
    auto* const a = reinterpret_cast<TextSocketAddress*>(object);
    std::memset(&a->host, 0, sizeof(String));
    String result{};
    std::vector<std::uint32_t> frees;
    g_frees = &frees;
    std::memset(g_arena, 0xa5, sizeof(g_arena));
    g_arenaUsed = 0;
    void* const savedNtoa = g_winsockEntryPoints.get()[kInetNtoaEntry];
    g_winsockEntryPoints.get()[kInetNtoaEntry] = reinterpret_cast<void*>(&FakeInetNtoa);
    bool thrown = false;
    {
        test::ScopedJump ltoa{kLtoa, reinterpret_cast<const void*>(&ThrowingLtoa)};
        test::ScopedJump release{0x0061e4ef, reinterpret_cast<const void*>(&RecordDelete)};
        test::ScopedJump allocate{0x0061efb9, reinterpret_cast<const void*>(&ArenaNew)};
        thrown = CallGuarded(fn, object, &result);
    }
    g_winsockEntryPoints.get()[kInetNtoaEntry] = savedNtoa;
    g_frees = nullptr;
    frees.push_back(thrown ? 1u : 0u);
    return frees;
}

bool CompareThrowing(test::Context& ctx, AddressTextFn fn, int cases) {
    for (int n = 0; n < cases; ++n) {
        std::uint8_t start[sizeof(TextSocketAddress)];
        ctx.rng().Fill(start, sizeof(start));
        if (!S3RE_EXPECT(RunThrowing(Original_Lobby_CSocketAddress_GetText, start) == RunThrowing(fn, start))) {
            ctx.Fail(__FILE__, __LINE__, "  throwing case %d", n);
            return false;
        }
    }
    return true;
}

// Wrong unwinding: the text left alone while ":" is freed.
String* __fastcall WrongUnwindGetText(void* self, void*, String* result, std::uint32_t withPort) {
    String text;
    MakeEmpty(&text, 0);
    S3RE_CALL(kResolve, Lobby_CSocketAddress_Resolve)(self, nullptr);
    SetAddressText(static_cast<TextSocketAddress*>(self), &text, 0);
    if (static_cast<std::uint8_t>(withPort) != 0) {
        AppendPort(static_cast<TextSocketAddress*>(self), &text, 0, 0);
    }
    result->allocator = 0;
    msvc6::String_Tidy(result, nullptr, 0);
    msvc6::String_AssignSubstr(result, nullptr, &text, 0, kLiteralNpos);
    EraseAndFree(&text);
    return result;
}

// Wrong: the port appended for any non-zero withPort, not just its low byte.
String* __fastcall WrongGetText(void* self, void* edx, String* result, std::uint32_t withPort) {
    return Lobby_CSocketAddress_GetText(self, edx, result, withPort != 0 ? 1 : 0);
}

}  // namespace

S3RE_TEST(LobbyAddressText_MatchOriginal) {
    Compare(ctx, &Lobby_CSocketAddress_GetText, 2000);
}

S3RE_TEST(LobbyAddressText_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongGetText, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(LobbyAddressText_UnwindMatchesOriginal) {
    CompareThrowing(ctx, &Lobby_CSocketAddress_GetText, 200);
}

S3RE_TEST(LobbyAddressText_UnwindComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareThrowing(probe, &WrongUnwindGetText, 50);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
