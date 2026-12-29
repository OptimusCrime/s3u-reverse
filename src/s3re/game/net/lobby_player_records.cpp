// LobbyClient::CPlayer's constructors, destructor, name getter and
// assignment, and LobbyClient::CLobbyClientError (Dirk\lobbyclient.cpp;
// layouts lobby::Player and lobby::SocketAddress in
// lobby_client_layout.h). All thiscall; names are ours. The strings are
// MSVC 6.0 std::strings; "inlined assign" is string::assign(x, 0, npos)
// inlined (msvc6::String_AssignSubstr does the same steps), "inlined
// erase" is erase(0, npos) inlined (_Split, then the remove; msvc6::detail::
// Erase).
//
// CPlayer(id, unk08, const string& name, const string& text, CSocketAddress
//   address (by value), unk50) (0x005d9f40, was CPlayer_5d9f40) ret 0x38:
//   id, unk08; name and text made empty (allocator byte: the low byte of
//   id, from its stack slot) and assigned (0x401d60 (x, 0, npos)); the
//   address copied (CSocketAddress(const&) 0x5ecd50); unk50; the vtable;
//   then the by-value address's host name destroyed (inlined erase,
//   _Tidy(true) 0x402170). Unwinding (states 0..3): the parameter's
//   destructor (0x411980), ~string (0x401b60) on the strings built, or the
//   host name's _Tidy(true) (0x401d20). EAX = this.
// CPlayer(const CPlayer&) (0x005da0a0, was CPlayer_5da0a0) ret 4: id and
//   unk08 copied; the strings made empty (allocator byte: the low byte of
//   `other`) and assigned (name through 0x401d60, text inlined); the
//   address copied (0x5ecd50); unk50; the vtable. Unwinding: ~string on the
//   strings built. EAX = this.
// ~CPlayer (0x005da200): the vtable; the address's host name (+0x40), the
//   text (+0x1c) and the name (+0xc), each by inlined erase (the first two
//   with _Split 0x4020a0 called, the last with it inlined) and _Tidy(true)
//   (0x402170). EAX: the last _Tidy's. Unwinding (states 0..4, kUnwind).
// GetName (0x005da3b0, was Lobby_sub_5da3b0) (string* result) ret 4:
//   result made empty (allocator byte: the low byte of `result`) and
//   assigned the name (inlined assign). EAX = result.
// operator= (0x005da500, was Lobby_sub_5da500) (const CPlayer& other) ret
//   4: unless other is this: id and unk08, the two strings (inlined assign),
//   the address (Lobby record operator= 0x5ed590) and unk50. EAX = this.
//
// CLobbyClientError(text, code, mostDerived) (0x005d9a30) ret 0xc: with
//   mostDerived the vbtable 0x65d224 at +4; Win32::CRunTimeError::
//   CRunTimeError (0x614c60) (text, 0); code at +0x18; the vtable 0x65d21c;
//   then Describe (0x5d9cc0) into a local string that is destroyed at once
//   (inlined erase and release; probably a debug log compiled out).
//   Unwinding: the local's _Tidy(true), ~CRunTimeError (0x5b93c0). EAX =
//   this.
// ~CLobbyClientError (0x005d9bc0): the string at +8 by inlined erase and
//   release, then Win32::CObject::~CObject (0x610330). EAX: its. Unwinding:
//   the string's _Tidy(true), then ~CObject.
// Describe (0x005d9cc0, was vf01) (string* result) ret 4: sprintf (0x61f27e)
//   "Lobby Client error #%i occurred at %s" (0x7a2104) with the code (+0x18)
//   and the string at +8's text (its null buffer: 0x6553a0) into a 1 KB
//   buffer; result _Tidy(false) (0x402170 (0)), then string(buffer) (a
//   local: assign 0x4021c0 (buffer, strlen)), a copy of it (another local:
//   _Tidy(false), 0x401d60) and result assigned from the copy (0x401d60);
//   both locals released inline. EAX = result. Known difference: result's
//   allocator byte is an uninitialized byte of the original's frame (ours
//   0; docs/reimplementation_notes.md); the test leaves it out.

#include "common/word_size.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "msvc6/throw.h"
#include "msvc6/format.h"
#include "game/raw.h"
#include "msvc6/try_finally.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacement called here (S3RE_CALL, game/call.h).
// The functions called here.
namespace s3re::game {
void __fastcall DestroyStringMember14_411980(s3re::game::lobby::SocketAddress* self, void*);  // 0x411980
}  // namespace s3re::game
namespace s3re::game::framework {
struct CException;
}  // namespace s3re::game::framework

namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {
s3re::game::lobby::SocketAddress* __fastcall LobbyRecord_Assign_5ed590(s3re::game::lobby::SocketAddress* self, void* edx, const s3re::game::lobby::SocketAddress* x);  // game/framework/string_members.cpp
}  // namespace s3re::game

namespace s3re::game {

using lobby::Player;
using lobby::SocketAddress;
using msvc6::String;

using Record0Fn = std::uint32_t(__fastcall*)(s3re::game::lobby::CLobbyClientError* self, void* edx);
using Record1Fn = std::uint32_t(__fastcall*)(s3re::game::lobby::CLobbyClientError* self, void* edx, std::uint32_t a);

s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_ConstructFull(s3re::game::lobby::Player* self, void* edx, std::uint32_t id,
                                                          std::uint32_t unk08, const String* name,
                                                          const String* text, msvc6::ObjectBytes<SocketAddress> address,
                                                          std::uint32_t unk50);
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_Copy(lobby::Player* self, void* edx, const s3re::game::lobby::Player* other);
void __fastcall LobbyClient_CPlayer_Destroy(s3re::game::lobby::Player* self, void* edx);
msvc6::String* __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void* edx, msvc6::String* result);
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_Assign(lobby::Player* self, void* edx, const s3re::game::lobby::Player* other);
s3re::game::lobby::CLobbyClientError* __fastcall LobbyClient_CLobbyClientError_Construct(s3re::game::lobby::CLobbyClientError* self, void* edx, msvc6::String* text,
                                                                std::uint32_t code, std::uint32_t mostDerived);
void __fastcall LobbyClient_CLobbyClientError_Destroy(s3re::game::lobby::CLobbyClientError* self, void* edx);
s3re::msvc6::String* __fastcall LobbyClient_CLobbyClientError_Describe(s3re::game::lobby::CLobbyClientError* self, void* edx, s3re::msvc6::String* result);

namespace {

using lobby::CLobbyClientError;
constexpr std::uintptr_t kAddressCopy = 0x005ecd50;    // Lobby::CSocketAddress(const CSocketAddress&)
S3RE_CODE_CONSTANT std::uintptr_t kAddressDestroy = S3RE_CODE(0x00411980, DestroyStringMember14_411980); // the by-value address's destructor (its +0x14 string)
constexpr std::uintptr_t kAddressAssign = 0x005ed590;  // the address record's operator=
S3RE_CODE_CONSTANT std::uintptr_t kObjectDestroy = S3RE_CODE(0x00610330, Win32_CObject_Destroy);          // Win32::CObject::~CObject
constexpr std::uintptr_t kDescribe = 0x005d9cc0;               // CLobbyClientError::Describe
constexpr std::uint32_t kDescribeBytes = 0x400;

void MakeEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

void CallAssignSubstr(String* s, const String* x) {
    s->AssignSubstr(x, 0, msvc6::detail::Npos());
}

void CallTidy(String* s, std::uint32_t built) { s->Tidy(built); }

// The inlined erase(0, npos).
void EraseAll(String* s) { msvc6::detail::Erase(s, 0, msvc6::detail::Npos()); }

// The inlined release of a dying string's buffer (no _Tidy call).
void ReleaseInline(String* s) {
    if (s->ptr != nullptr) {
        msvc6::detail::Release(s->ptr);
    }
}

// ~CPlayer's unwind states (0x64b5ee): per state, a destructor on a
// string and the state before it.
void Unwind(Player* player, std::int32_t state) {
    while (state >= 0) {
        switch (state) {
            case 0: player->name.Destroy(); state = -1; break;
            case 1: player->text1c.Destroy(); state = 0; break;
            case 2: player->address->host.TidyFree(); state = 1; break;
            case 3: player->text1c.TidyFree(); state = 0; break;
            default: player->name.TidyFree(); state = -1; break;
        }
    }
}

// ~CPlayer's body;
void DestroyPlayerStrings(Player* player, volatile std::int32_t* state) {
    *state = 2;
    msvc6::String_Split(&player->address->host, nullptr);
    EraseAll(&player->address->host);
    *state = 1;
    CallTidy(&player->address->host, 1);
    *state = 3;
    msvc6::String_Split(&player->text1c, nullptr);
    EraseAll(&player->text1c);
    *state = 0;
    CallTidy(&player->text1c, 1);
    *state = 4;
    EraseAll(&player->name);
    *state = -1;
    CallTidy(&player->name, 1);
}

// The full constructor's steps after id and unk08, with its unwind states
// as nested __finally blocks.
void BuildPlayerText(Player* player, const String* text, std::uint8_t allocator, const SocketAddress* address) {
    MakeEmpty(&player->text1c, allocator);
    CallAssignSubstr(&player->text1c, text);
    S3RE_TRY {
        player->address->Copy(address);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            static_cast<msvc6::String*>(&player->text1c)->Destroy();
        }
    } S3RE_END;
}

void BuildPlayerStrings(Player* player, const String* name, const String* text, std::uint8_t allocator,
                        const SocketAddress* address) {
    MakeEmpty(&player->name, allocator);
    CallAssignSubstr(&player->name, name);
    S3RE_TRY {
        BuildPlayerText(player, text, allocator, address);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            static_cast<msvc6::String*>(&player->name)->Destroy();
        }
    } S3RE_END;
}

void BuildPlayerFromParameter(Player* player, const String* name, const String* text, std::uint8_t allocator,
                              SocketAddress* address) {
    S3RE_TRY {
        BuildPlayerStrings(player, name, text, allocator, address);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            S3RE_CALL(kAddressDestroy, DestroyStringMember14_411980)(address, nullptr);
        }
    } S3RE_END;
}

// The by-value address's destruction at the end of the full constructor.
void DestroyAddressParameter(SocketAddress* address) {
    S3RE_TRY {
        EraseAll(&address->host);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            address->host.TidyFree();
        }
    } S3RE_END;
    CallTidy(&address->host, 1);
}

void CopyPlayerRest(Player* player, const Player* other) {
    MakeEmpty(&player->text1c, player->name.allocator);
    msvc6::String_AssignSubstr(&player->text1c, nullptr, &other->text1c, 0, msvc6::detail::Npos());
    S3RE_TRY {
        player->address->Copy(other->address.get());
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            static_cast<msvc6::String*>(&player->text1c)->Destroy();
        }
    } S3RE_END;
}

// CLobbyClientError's constructor after the base: the description built
// and dropped.
// The copy constructor's strings and address (the name destroyed when the
// rest throws).
void CopyPlayerStrings(Player* player, const Player* source) {
    MakeEmpty(&player->name, msvc6::AllocatorByteFrom(source));
    CallAssignSubstr(&player->name, &source->name);
    S3RE_TRY {
        CopyPlayerRest(player, source);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            static_cast<msvc6::String*>(&player->name)->Destroy();
        }
    } S3RE_END;
}

// The destructor's body after the vtable, with the original's unwind states.
void DestroyPlayer(Player* player) {
    volatile std::int32_t state = 0;
    S3RE_TRY {
        DestroyPlayerStrings(player, &state);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            Unwind(player, state);
        }
    } S3RE_END;
}

void DescribeAndDrop(lobby::CLobbyClientError* self) {
    String local;  // its fields are written by Describe
    S3RE_CALL(kDescribe, LobbyClient_CLobbyClientError_Describe)(self, nullptr, &local);
    S3RE_TRY {
        EraseAll(&local);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            local.TidyFree();
        }
    } S3RE_END;
    ReleaseInline(&local);
}

// Describe's two locals: string(buffer) and its copy; result assigned from
// the copy.
void AssignThroughCopies(String* result, const char* buffer) {
    String local{};
    local.AssignChars(buffer, msvc6::detail::Length(buffer));
    S3RE_TRY {
        String copy{};
        CallTidy(&copy, 0);
        CallAssignSubstr(&copy, &local);
        S3RE_TRY {
            CallAssignSubstr(result, &copy);
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                copy.TidyFree();
            }
        } S3RE_END;
        ReleaseInline(&copy);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            local.TidyFree();
        }
    } S3RE_END;
    ReleaseInline(&local);
}

}  // namespace

using PlayerFullFn = decltype(&LobbyClient_CPlayer_ConstructFull);
// The constructors under their second names, with the most-derived flag
// (S3RE_PART_FUNCTION).
extern "C" {
S3RE_CONSTRUCT_PART(lobby::CLobbyClientError, LobbyClient_CLobbyClientError_ConstructPart, msvc6::String* text,
                    std::uint32_t code, std::uint32_t mostDerived);
}

S3RE_HOOK(0x005d9f40, LobbyClient_CPlayer_ConstructFull, PlayerFullFn, Original_LobbyClient_CPlayer_ConstructFull,
          LobbyClient_CPlayer_ConstructFull);

// Purpose: constructor of a lobby player record from its fields (id, name,
// a text, the address and a value).
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_ConstructFull(s3re::game::lobby::Player* self, void* /*edx*/, std::uint32_t id,
                                                          std::uint32_t unk08, const String* name,
                                                          const String* text,
                                                          [[maybe_unused]] msvc6::ObjectBytes<SocketAddress> addressArgument,
                                                          std::uint32_t unk50) {
    SocketAddress* const address = addressArgument.get();
    msvc6::ConstructKeepingVtableWordOnThrow(
        self, [&] { ::new (self) Player(id, unk08, name, text, address, unk50); });
    DestroyAddressParameter(address);
    return self;
}

lobby::Player::Player(std::uint32_t id_, std::uint32_t clan_, const msvc6::String* name_, const msvc6::String* text,
                      SocketAddress* address_, std::uint32_t unk50_) {
    S3RE_ORIGINAL_VTABLE(this, kLobbyClientCPlayer);  // the original stores it after unk50
    id = id_;
    clan = clan_;
    BuildPlayerFromParameter(this, name_, text, static_cast<std::uint8_t>(id_), address_);
    unk50 = unk50_;
}

S3RE_HOOK(0x005da0a0, LobbyClient_CPlayer_Copy, decltype(&LobbyClient_CPlayer_Copy), Original_LobbyClient_CPlayer_Copy, LobbyClient_CPlayer_Copy);

// Purpose: copy constructor of a lobby player record.
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_Copy(lobby::Player* self, void* /*edx*/, const s3re::game::lobby::Player* other) {
    msvc6::ConstructKeepingVtableWordOnThrow(self, [self, other] { ::new (self) Player(*other); });
    return self;
}

lobby::Player::Player(const Player& other) {
    S3RE_ORIGINAL_VTABLE(this, kLobbyClientCPlayer);  // the original stores it after unk50
    id = other.id;
    clan = other.clan;
    CopyPlayerStrings(this, &other);
    unk50 = other.unk50;
}

S3RE_HOOK(0x005da200, LobbyClient_CPlayer_Destroy,decltype(&LobbyClient_CPlayer_Destroy), Original_LobbyClient_CPlayer_Destroy,
          LobbyClient_CPlayer_Destroy);

// Purpose: destructor of a lobby player record.
void __fastcall LobbyClient_CPlayer_Destroy(s3re::game::lobby::Player* self, void* /*edx*/) {
    self->Player::~Player();
}

lobby::Player::~Player() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kLobbyClientCPlayer);
    DestroyPlayer(this);
}

S3RE_HOOK(0x005da3b0, LobbyClient_CPlayer_GetName, decltype(&LobbyClient_CPlayer_GetName), Original_LobbyClient_CPlayer_GetName,
          LobbyClient_CPlayer_GetName);

// Purpose: a copy of the player's name.
msvc6::String* __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void* /*edx*/, msvc6::String* result) {
    String* const out = result;
    MakeEmpty(out, msvc6::AllocatorByteFrom(result));
    msvc6::String_AssignSubstr(out, nullptr, &self->name, 0, msvc6::detail::Npos());
    return result;
}

S3RE_HOOK(0x005da500, LobbyClient_CPlayer_Assign, decltype(&LobbyClient_CPlayer_Assign), Original_LobbyClient_CPlayer_Assign,
          LobbyClient_CPlayer_Assign);

// Purpose: assignment of a lobby player record.
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_Assign(lobby::Player* self, void* /*edx*/, const s3re::game::lobby::Player* other) {
    Player* const player = self;
    const Player* const source = other;
    if (player == source) {
        return self;
    }
    player->id = source->id;
    player->clan = source->clan;
    msvc6::String_AssignSubstr(&player->name, nullptr, &source->name, 0, msvc6::detail::Npos());
    msvc6::String_AssignSubstr(&player->text1c, nullptr, &source->text1c, 0, msvc6::detail::Npos());
    player->address->Assign(source->address.get());
    player->unk50 = source->unk50;
    return self;
}

using Record3Fn = decltype(&LobbyClient_CLobbyClientError_Construct);
S3RE_HOOK(0x005d9a30, LobbyClient_CLobbyClientError_Construct, Record3Fn, Original_LobbyClient_CLobbyClientError_Construct,
          LobbyClient_CLobbyClientError_Construct);

// Purpose: constructor of the lobby client's exception (a runtime error
// with a code).
lobby::CLobbyClientError* __fastcall LobbyClient_CLobbyClientError_Construct(lobby::CLobbyClientError* self, void* edx, msvc6::String* text, std::uint32_t code, std::uint32_t mostDerived) {
    return LobbyClient_CLobbyClientError_ConstructPart(self, S3RE_PART_EDX(edx) text, code, mostDerived);
}

lobby::CLobbyClientError::CLobbyClientError(const String* text, std::uint32_t code_)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCLobbyClientError)), CRunTimeError(text), code(code_) {
    S3RE_PART_FUNCTION(LobbyClient_CLobbyClientError_ConstructPart, 20);
    S3RE_ORIGINAL_VTABLE(this, kCLobbyClientError);
    DescribeAndDrop(this);
}

S3RE_HOOK(0x005d9bc0, LobbyClient_CLobbyClientError_Destroy, decltype(&LobbyClient_CLobbyClientError_Destroy), Original_LobbyClient_CLobbyClientError_Destroy,
          LobbyClient_CLobbyClientError_Destroy);

// Purpose: destructor of the lobby client's exception.
void __fastcall LobbyClient_CLobbyClientError_Destroy(s3re::game::lobby::CLobbyClientError* self, void* /*edx*/) {
    self->CLobbyClientError::~CLobbyClientError();
}

S3RE_HOOK(0x005d9cc0, LobbyClient_CLobbyClientError_Describe, decltype(&LobbyClient_CLobbyClientError_Describe),
          Original_LobbyClient_CLobbyClientError_Describe, LobbyClient_CLobbyClientError_Describe);

// Purpose: the error's message, "Lobby Client error #<code> occurred at
// <text>".
String* __fastcall LobbyClient_CLobbyClientError_Describe(lobby::CLobbyClientError* self, void* /*edx*/, String* result) {
    return self->CLobbyClientError::Describe(result);
}

String* lobby::CLobbyClientError::Describe(String* result) {
    char buffer[kDescribeBytes];
    msvc6::Sprintf(buffer, texts::kLobbyClientErrorFormat.c_str(), code,
                                                          msvc6::detail::CStr(&message));
    String* const out = result;
    out->allocator = 0;  // the original's: an uninitialized byte of its frame (see the header)
    CallTidy(out, 0);
    S3RE_TRY {
        AssignThroughCopies(out, buffer);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            out->TidyFree();
        }
    } S3RE_END;
    return result;
}

}  // namespace s3re::game
