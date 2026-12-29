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
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "game/net/socket_address.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __cdecl Crt_atoi(const char* text);       // ../msvc6/crt_misc.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

lobby::CWinsockLoader* __fastcall Lobby_CWinsockLoader_Construct(lobby::CWinsockLoader* self, void* edx);
std::uint32_t __fastcall Lobby_Winsock_htons(std::uint32_t value);
std::uint32_t __fastcall Lobby_Winsock_inet_addr(const char* text);

using msvc6::String;

lobby::SocketAddress* __fastcall Lobby_CSocketAddress_ConstructFromText(s3re::game::lobby::SocketAddress* self, void* edx, const String* text);
using AddressFromTextFn = decltype(&Lobby_CSocketAddress_ConstructFromText);
S3RE_HOOK(0x005eca70, Lobby_CSocketAddress_ConstructFromText, AddressFromTextFn,
          Original_Lobby_CSocketAddress_ConstructFromText, Lobby_CSocketAddress_ConstructFromText);

namespace {

constexpr std::uint16_t kAfInet = 2;
constexpr std::uint32_t kInaddrNone = 0xFFFFFFFFu;
constexpr std::uint32_t kLiteralNpos = 0xFFFFFFFFu;
constexpr char kSeparator = ':';
constexpr std::uintptr_t kAtoi = 0x0061f39d;  // atoi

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

lobby::SocketAddress::SocketAddress(const String* text) {
    S3RE_ORIGINAL_VTABLE(this, kCSocketAddress);
    const auto textByte = msvc6::AllocatorByteFrom(text);  // (the argument's stack slot)
    Lobby_CWinsockLoader_Construct(this, nullptr);
    MakeEmpty(&host, textByte);
    String hostText;
    WithStringLive(&host, [&] {  // state 0
        MakeEmpty(&hostText, textByte);
        WithStringLive(&hostText, [&] {  // state 1
            String portText;
            MakeEmpty(&portText, textByte);
            WithStringLive(&portText, [&] {  // state 2
                String separator;
                const std::uint8_t uninitialized = 0;  // (an uninitialized byte of the original's frame; the string is freed)
                msvc6::String_FromRepeat(&separator, nullptr, 1, static_cast<std::uint8_t>(kSeparator), &uninitialized);
                std::uint32_t pos = 0;
                WithStringLive(&separator, [&] {  // state 3
                    pos = text->Find(msvc6::detail::CStr(&separator), 0, separator.len);
                });
                EraseAndFree(&separator);  // state 4

                AssignPart(&hostText, text, 0, pos, &textByte);
                AssignPart(&portText, text, pos + 1, kLiteralNpos, &textByte);

                family = kAfInet;
                const std::int32_t number = S3RE_CALL(kAtoi, msvc6::Crt_atoi)(msvc6::detail::CStr(&portText));
                port = static_cast<std::uint16_t>(Lobby_Winsock_htons(static_cast<std::uint32_t>(number)));
                const std::uint32_t resolved = Lobby_Winsock_inet_addr(msvc6::detail::CStr(&hostText));
                if (resolved == kInaddrNone) {
                    msvc6::String_AssignSubstr(&host, nullptr, &hostText, 0, msvc6::detail::Npos());
                }
                address = resolved;
            });
            EraseAndFree(&portText);  // state 9
        });
        // State 10: the inline erase, _Tidy_free if it throws.
        framework::UndoOnUnwind([&] { msvc6::detail::Erase(&hostText, 0, msvc6::detail::Npos()); },
                                [&] { msvc6::String_TidyFree(&hostText, nullptr); });
        msvc6::String_Tidy(&hostText, nullptr, 1);
    });
}

// Purpose: makes a lobby socket address from "host:port" text (the host
// either a dotted IPv4 address or a name resolved later).
lobby::SocketAddress* __fastcall Lobby_CSocketAddress_ConstructFromText(s3re::game::lobby::SocketAddress* self, void* /*edx*/, const String* text) {
    return ::new (self) lobby::SocketAddress(text);
}

}  // namespace s3re::game
