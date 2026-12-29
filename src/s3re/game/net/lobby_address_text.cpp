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

#include "game/net/socket_address.h"
#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/throw.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
char* __cdecl Crt_ltoa(std::uint32_t value, char* buffer, std::uint32_t radix);         // ../msvc6/crt_convert.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

void __fastcall Lobby_CSocketAddress_Resolve(lobby::SocketAddress* self, void* edx);  // lobby_socket_error.cpp
std::uint32_t __fastcall Lobby_Winsock_ntohs(std::uint32_t value);
char* __stdcall Lobby_Winsock_inet_ntoa(std::uint32_t address);

using msvc6::String;

using AddressTextFn = String*(__fastcall*)(lobby::SocketAddress* self, void* edx, String* result, std::uint32_t withPort);
String* __fastcall Lobby_CSocketAddress_GetText(lobby::SocketAddress* self, void* edx, String* result, std::uint32_t withPort);
S3RE_HOOK(0x005ecee0, Lobby_CSocketAddress_GetText, decltype(&Lobby_CSocketAddress_GetText), Original_Lobby_CSocketAddress_GetText,
          Lobby_CSocketAddress_GetText);

namespace {

using lobby::SocketAddress;

constexpr std::uintptr_t kResolve = 0x005ed710;     // CSocketAddress::Resolve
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
void SetAddressText(SocketAddress* a, String* text, std::uint8_t u1) {
    if (a->host.CompareText(texts::kEmpty.c_str()) != 0) {
        msvc6::String_AssignSubstr(text, nullptr, &a->host, 0, msvc6::detail::Npos());
        return;
    }
    const auto dotted = Lobby_Winsock_inet_ntoa(a->address);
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
void AppendPort(SocketAddress* a, String* text, std::uint8_t u1, std::uint8_t u2) {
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

String* GetText(SocketAddress* a, String* result, std::uint32_t withPort, String* text) {
    const std::uint8_t u1 = 0;  // (uninitialized bytes of the original's frame;
    const std::uint8_t u2 = 0;  //  only the result's is visible, see above)
    MakeEmpty(text, u1);
    framework::UndoOnUnwind(  // state 1
        [&] {
            a->Resolve();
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
String* __fastcall Lobby_CSocketAddress_GetText(lobby::SocketAddress* self, void* /*edx*/, String* result, std::uint32_t withPort) {
    String text;
    return GetText(self, result, withPort, &text);
}

}  // namespace s3re::game
