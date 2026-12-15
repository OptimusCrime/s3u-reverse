// Lobby::CSocketAddress(const std::string& text) (0x005eca70, was
// Lobby::CAddress::ctor_or_dtor_5eca70; Dirk\Lobby.cpp; layout in
// lobby_socket_address.cpp): an address from "host:port". thiscall ret 4;
// EAX = this.
//   CAddress vtable 0x65d388, CWinsockLoader(this + 4) (0x5ec550), the host
//   name (+0x14) made empty by _Tidy(false); two locals (host text, port
//   text) the same way; the CSocketAddress vtable 0x65d380. All three get
//   the low byte of `text` (its stack slot) as allocator byte. A local
//   string(1, ':') (0x5f3bf0; its allocator byte from an uninitialized
//   frame byte, never visible: it is freed) is searched for in text
//   (find(s, 0, n) 0x409b40), then erased (0x407b10) and freed (_Tidy(true)
//   0x402170). The host text is assigned from string(text, 0, pos) and the
//   port text from string(text, pos + 1, -1) (0x4078a0, allocator: the
//   text's stack slot; each temporary assigned by 0x401d60 (x, 0, npos),
//   erased and freed). Then family = AF_INET, port = htons(atoi(port
//   text)) (0x61f39d, 0x5ec830), address = inet_addr(host text) (0x5ec850);
//   when that is INADDR_NONE, the host name is assigned from the host text
//   (so it is resolved later, 0x5ed710). The sockaddr padding is not
//   written. The port text is erased (0x407b10) and freed, the host text
//   _Split (0x4020a0), erased inline and freed (_Tidy(true) 0x402170).
//   Unwinding (handler 0x64e14b, EH map 0x689960, 11 states; only out of
//   memory or a bad position, which "find" never gives): the host name
//   (state 0), the two locals (1, 2) and each temporary (~string 0x401b60
//   while complete, _Tidy_free 0x401d20 while erased); the loader has no
//   unwind action. Ours: one framework::UndoOnUnwind per state, nested as
//   the map chains them (c5; states in the comments).

#include "game/framework/exception_strings.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::uint32_t __fastcall String_Find(const String* self, void*, const char* s, std::uint32_t pos,
                                     std::uint32_t n);  // ../msvc6/string_search.cpp
std::int32_t __cdecl Crt_atoi(const char* text);       // ../msvc6/crt_misc.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

void* __fastcall Lobby_CWinsockLoader_Construct(void* self, void* edx);
std::uint32_t __fastcall Lobby_Winsock_htons(std::uint32_t value);
std::uint32_t __fastcall Lobby_Winsock_inet_addr(std::uint32_t text);

using msvc6::String;

using AddressFromTextFn = void*(__fastcall*)(void* self, void* edx, const String* text);
void* __fastcall Lobby_CSocketAddress_ConstructFromText(void* self, void* edx, const String* text);
S3RE_HOOK(0x005eca70, Lobby_CSocketAddress_ConstructFromText, AddressFromTextFn,
          Original_Lobby_CSocketAddress_ConstructFromText, Lobby_CSocketAddress_ConstructFromText);

namespace {

#pragma pack(push, 1)
struct TextAddress {
    std::uint32_t vtable;   // +0x00
    std::uint16_t family;   // +0x04 AF_INET
    std::uint16_t port;     // +0x06 network order
    std::uint32_t address;  // +0x08 network order
    std::uint8_t zero[8];   // +0x0c sockaddr_in's padding
    String host;            // +0x14 the host name until resolved
};
#pragma pack(pop)
static_assert(sizeof(TextAddress) == 0x24);

constexpr std::uint16_t kAfInet = 2;
constexpr std::uint32_t kInaddrNone = 0xFFFFFFFFu;
constexpr std::uint32_t kLiteralNpos = 0xFFFFFFFFu;
constexpr char kSeparator = ':';
constexpr std::uintptr_t kFind = 0x00409b40;  // std::string::find(const char*, pos, n)
constexpr std::uintptr_t kAtoi = 0x0061f39d;  // atoi

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

void MakeEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
}

// `body`, with the complete string `s` destroyed (~string) while an
// exception from it unwinds.
template <typename Body>
void WithStringLive(String* s, Body body) {
    framework::UndoOnUnwind(body, [&] { msvc6::String_Destroy(s, nullptr); });
}

// A string erased (0x407b10) and freed (_Tidy(true)); while an exception
// from the erase unwinds, it is freed with _Tidy_free (states 4, 6, 8, 9).
void EraseAndFree(String* s) {
    framework::UndoOnUnwind([&] { msvc6::String_Erase(s, nullptr, 0, msvc6::detail::Npos()); },
                            [&] { msvc6::String_TidyFree(s, nullptr); });
    msvc6::String_Tidy(s, nullptr, 1);
}

// `to` assigned from string(text, pos, n), the temporary then destroyed
// (states 5 and 6, or 7 and 8).
void AssignPart(String* to, const String* text, std::uint32_t pos, std::uint32_t n, const std::uint8_t* allocator) {
    String part;
    msvc6::String_FromSubstr(&part, nullptr, text, pos, n, allocator);
    WithStringLive(&part, [&] { msvc6::String_AssignSubstr(to, nullptr, &part, 0, msvc6::detail::Npos()); });
    EraseAndFree(&part);
}

}  // namespace

// Purpose: makes a lobby socket address from "host:port" text (the host
// either a dotted IPv4 address or a name resolved later).
void* __fastcall Lobby_CSocketAddress_ConstructFromText(void* self, void* /*edx*/, const String* text) {
    auto* const a = static_cast<TextAddress*>(self);
    const auto textByte = static_cast<std::uint8_t>(Word(text));  // (the argument's stack slot)
    a->vtable = vtables::kCAddress;
    Lobby_CWinsockLoader_Construct(&a->family, nullptr);
    MakeEmpty(&a->host, textByte);
    String hostText;
    WithStringLive(&a->host, [&] {  // state 0
        MakeEmpty(&hostText, textByte);
        a->vtable = vtables::kCSocketAddress;
        WithStringLive(&hostText, [&] {  // state 1
            String portText;
            MakeEmpty(&portText, textByte);
            WithStringLive(&portText, [&] {  // state 2
                String separator;
                const std::uint8_t uninitialized = 0;  // (an uninitialized byte of the original's frame; the string is freed)
                msvc6::String_FromRepeat(&separator, nullptr, 1, static_cast<std::uint8_t>(kSeparator), &uninitialized);
                std::uint32_t pos = 0;
                WithStringLive(&separator, [&] {  // state 3
                    pos = S3RE_CALL(kFind, msvc6::String_Find)(text, nullptr, msvc6::detail::CStr(&separator), 0,
                                                               separator.len);
                });
                EraseAndFree(&separator);  // state 4

                AssignPart(&hostText, text, 0, pos, &textByte);
                AssignPart(&portText, text, pos + 1, kLiteralNpos, &textByte);

                a->family = kAfInet;
                const std::int32_t port = S3RE_CALL(kAtoi, msvc6::Crt_atoi)(msvc6::detail::CStr(&portText));
                a->port = static_cast<std::uint16_t>(Lobby_Winsock_htons(static_cast<std::uint32_t>(port)));
                const std::uint32_t address = Lobby_Winsock_inet_addr(Word(msvc6::detail::CStr(&hostText)));
                if (address == kInaddrNone) {
                    msvc6::String_AssignSubstr(&a->host, nullptr, &hostText, 0, msvc6::detail::Npos());
                }
                a->address = address;
            });
            EraseAndFree(&portText);  // state 9
        });
        // State 10: the inline erase, _Tidy_free if it throws.
        framework::UndoOnUnwind([&] { msvc6::detail::Erase(&hostText, 0, msvc6::detail::Npos()); },
                                [&] { msvc6::String_TidyFree(&hostText, nullptr); });
        msvc6::String_Tidy(&hostText, nullptr, 1);
    });
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Test: a 0x24-byte object of random bytes and a text from a list of
// "host:port" shapes (dotted addresses, names, no colon, empty parts,
// several colons, no buffer), its buffer unshared, shared or frozen, at a
// fixed address. The loader, WinSock wrappers and string calls are real.
// Compared: EAX, the object (the host name by contents), the text (count
// and contents).
// ---------------------------------------------------------------------------

namespace {

const char* const kTexts[] = {"1.2.3.4:80",  "10.0.0.1:2300", "myhost:12",  "abc",       ":5",  "1.2.3.4",
                              "",            "host:",         "a:b:c",      "127.0.0.1:x", "1.2.3:65535",
                              "lobby.example:70000", "255.255.255.255:1", " 1.2.3.4: 9"};

void Contents(const String& s, std::vector<std::uint32_t>* out) {
    out->insert(out->end(), {s.allocator, s.ptr != nullptr ? 1u : 0u, s.len, s.res});
    if (s.ptr != nullptr) {
        out->push_back(static_cast<std::uint8_t>(s.ptr[-1]));
        for (std::uint32_t i = 0; i <= s.len && i < 64; ++i) {
            out->push_back(static_cast<std::uint8_t>(s.ptr[i]));
        }
    }
}

struct Run {
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> out;
};

Run RunOne(AddressFromTextFn fn, const std::uint8_t (&start)[sizeof(TextAddress)], const char* sample, bool none,
           std::uint8_t count, std::uint32_t textAt) {
    static std::uint8_t object[sizeof(TextAddress)];
    static std::uint8_t holder[0x40];
    std::memcpy(object, start, sizeof(object));
    std::memset(holder, 0, sizeof(holder));
    auto* const text = reinterpret_cast<String*>(holder + textAt);
    text->allocator = 0x5a;
    if (!none) {
        const auto length = static_cast<std::uint32_t>(std::strlen(sample));
        auto* const block = static_cast<char*>(msvc6::GameOperatorNew(length + 2));
        block[0] = static_cast<char>(count);
        std::memcpy(block + 1, sample, length + 1);
        text->ptr = block + 1;
        text->len = length;
        text->res = length;
    }
    Run run;
    run.eax = Word(fn(object, nullptr, text)) - Word(object);
    auto* const a = reinterpret_cast<TextAddress*>(object);
    String host = a->host;
    std::memset(&a->host, 0, sizeof(String));
    run.out.assign(object, object + sizeof(object));
    Contents(host, &run.out);
    Contents(*text, &run.out);
    return run;  // (the strings are leaked: a few bytes per case)
}

bool Compare(test::Context& ctx, AddressFromTextFn fn, int cases) {
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        std::uint8_t start[sizeof(TextAddress)];
        rng.Fill(start, sizeof(start));
        const char* const sample = kTexts[rng.Below(sizeof(kTexts) / sizeof(kTexts[0]))];
        const bool none = rng.Chance(1, 10);
        static constexpr std::uint8_t kCounts[] = {0, 0, 0, 1, 2, 0xfd, 0xfe, 0xff};
        const std::uint8_t count = kCounts[rng.Below(sizeof(kCounts))];
        const std::uint32_t textAt = rng.Below(0x30);
        const Run a = RunOne(Original_Lobby_CSocketAddress_ConstructFromText, start, sample, none, count, textAt);
        const Run b = RunOne(fn, start, sample, none, count, textAt);
        bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT(a.out == b.out);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (\"%s\", none %d, count %u)", n, sample, none ? 1 : 0, count);
            return false;
        }
    }
    return true;
}

// Wrong: the port not converted to network order.
void* __fastcall WrongFromText(void* self, void* edx, const String* text) {
    void* const eax = Lobby_CSocketAddress_ConstructFromText(self, edx, text);
    auto* const a = static_cast<TextAddress*>(self);
    a->port = static_cast<std::uint16_t>((a->port >> 8) | (a->port << 8));
    return eax;
}

}  // namespace

S3RE_TEST(LobbyAddressFromText_MatchOriginal) {
    Compare(ctx, &Lobby_CSocketAddress_ConstructFromText, 2000);
}

S3RE_TEST(LobbyAddressFromText_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongFromText, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
