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

#include "game/net/lobby_errors_layout.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>
#include <intrin.h>

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacement called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
void __cdecl Crt_sprintf();                                                 // msvc6/crt_format.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
void* __fastcall LobbyRecord_Assign_5ed590(void* self, void* edx, const void* x);  // game/framework/string_members.cpp
void* __fastcall Win32_CRunTimeError_Construct(s3re::game::framework::CException* self, void* edx, const msvc6::String* msg,
                                               std::uint32_t mostDerived);  // game/framework/win32_exceptions.cpp
}  // namespace s3re::game

namespace s3re::game {

using lobby::Player;
using lobby::SocketAddress;
using msvc6::String;

using Record0Fn = std::uint32_t(__fastcall*)(s3re::game::lobby::CLobbyClientError* self, void* edx);
using Record1Fn = std::uint32_t(__fastcall*)(s3re::game::lobby::CLobbyClientError* self, void* edx, std::uint32_t a);
using Record3Fn = std::uint32_t(__fastcall*)(s3re::game::lobby::CLobbyClientError* self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c);
using PlayerFullFn = std::uint32_t(__fastcall*)(s3re::game::lobby::Player* self, void* edx, std::uint32_t id, std::uint32_t unk08,
                                                const String* name, const String* text, SocketAddress address,
                                                std::uint32_t unk50);

std::uint32_t __fastcall LobbyClient_CPlayer_ConstructFull(s3re::game::lobby::Player* self, void* edx, std::uint32_t id,
                                                          std::uint32_t unk08, const String* name,
                                                          const String* text, SocketAddress address,
                                                          std::uint32_t unk50);
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_Copy(lobby::Player* self, void* edx, const s3re::game::lobby::Player* other);
std::uint32_t __fastcall LobbyClient_CPlayer_Destroy(s3re::game::lobby::Player* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void* edx, std::uint32_t result);
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_Assign(lobby::Player* self, void* edx, const s3re::game::lobby::Player* other);
std::uint32_t __fastcall LobbyClient_CLobbyClientError_Construct(s3re::game::lobby::CLobbyClientError* self, void* edx, std::uint32_t text,
                                                                std::uint32_t code, std::uint32_t mostDerived);
std::uint32_t __fastcall LobbyClient_CLobbyClientError_Destroy(s3re::game::lobby::CLobbyClientError* self, void* edx);
std::uint32_t __fastcall LobbyClient_CLobbyClientError_Describe(s3re::game::lobby::CLobbyClientError* self, void* edx, std::uint32_t result);

namespace {

using lobby::CLobbyClientError;
S3RE_CODE_CONSTANT std::uintptr_t kTidy = S3RE_CODE(0x00402170, String_Tidy);           // std::string::_Tidy(built)
S3RE_CODE_CONSTANT std::uintptr_t kTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);       // std::string::_Tidy(true), out of line
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);  // std::string::~string
constexpr std::uintptr_t kAddressCopy = 0x005ecd50;    // Lobby::CSocketAddress(const CSocketAddress&)
S3RE_CODE_CONSTANT std::uintptr_t kAddressDestroy = S3RE_CODE(0x00411980, DestroyStringMember14_411980); // the by-value address's destructor (its +0x14 string)
constexpr std::uintptr_t kAddressAssign = 0x005ed590;  // the address record's operator=
constexpr std::uintptr_t kRunTimeErrorConstruct = 0x00614c60;  // Win32::CRunTimeError(text, mostDerived)
S3RE_CODE_CONSTANT std::uintptr_t kRunTimeErrorDestroy = S3RE_CODE(0x005b93c0, Win32_CRunTimeError_Destroy);    // Win32::CRunTimeError::~CRunTimeError
S3RE_CODE_CONSTANT std::uintptr_t kObjectDestroy = S3RE_CODE(0x00610330, Win32_CObject_Destroy);          // Win32::CObject::~CObject
constexpr std::uintptr_t kDescribe = 0x005d9cc0;               // CLobbyClientError::Describe
constexpr std::uintptr_t kSprintf = 0x0061f27e;                // sprintf (the game's CRT)
constexpr std::uint32_t kDescribeBytes = 0x400;
// The full constructor's by-value address: after the return address, id,
// unk08, name and text.
constexpr std::uintptr_t kAddressArgumentAboveReturn = 4 + 4 * 4;

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
template <typename T>
T* AsPointer(std::uint32_t value) {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(value));
}

void MakeEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

void CallAssignSubstr(String* s, const String* x) {
    s->AssignSubstr(x, 0, msvc6::detail::Npos());
}

std::uint32_t CallTidy(String* s, std::uint32_t built) {
    return reinterpret_cast<Record1Fn>(kTidy)(reinterpret_cast<s3re::game::lobby::CLobbyClientError*>(s), nullptr, built);
}

void Call0(std::uintptr_t fn, void* self) { reinterpret_cast<Record0Fn>(fn)(static_cast<s3re::game::lobby::CLobbyClientError*>(self), nullptr); }

// The inlined erase(0, npos).
void EraseAll(String* s) { msvc6::detail::Erase(s, 0, msvc6::detail::Npos()); }

// The inlined release of a dying string's buffer (no _Tidy call).
void ReleaseInline(String* s) {
    if (s->ptr != nullptr) {
        msvc6::detail::Release(s->ptr);
    }
}

// An unwind table: per state, a destructor on a member and the state
// before it.
struct UnwindAction {
    std::uint32_t offset;
    std::uintptr_t destroy;
    std::int32_t previous;
};

void Unwind(std::uint8_t* object, const UnwindAction* table, std::int32_t state) {
    while (state >= 0) {
        Call0(table[state].destroy, object + table[state].offset);
        state = table[state].previous;
    }
}

// ~CPlayer's unwind states (0x64b5ee).
S3RE_CODE_CONSTANT UnwindAction kPlayerDestroyUnwind[] = {
    {0x0c, kStringDestroy, -1},  // 0
    {0x1c, kStringDestroy, 0},   // 1
    {0x40, kTidyFree, 1},        // 2
    {0x1c, kTidyFree, 0},        // 3
    {0x0c, kTidyFree, -1},       // 4
};

constexpr std::uint32_t kPlayerHost = 0x40;  // the address's host name
constexpr std::uint32_t kPlayerText = 0x1c;
constexpr std::uint32_t kPlayerName = 0x0c;

String* StringAt(void* object, std::uint32_t offset) {
    return reinterpret_cast<String*>(static_cast<std::uint8_t*>(object) + offset);
}

// ~CPlayer's body; EAX of the last _Tidy.
std::uint32_t DestroyPlayerStrings(std::uint8_t* object, volatile std::int32_t* state) {
    *state = 2;
    msvc6::String_Split(StringAt(object, kPlayerHost), nullptr);
    EraseAll(StringAt(object, kPlayerHost));
    *state = 1;
    CallTidy(StringAt(object, kPlayerHost), 1);
    *state = 3;
    msvc6::String_Split(StringAt(object, kPlayerText), nullptr);
    EraseAll(StringAt(object, kPlayerText));
    *state = 0;
    CallTidy(StringAt(object, kPlayerText), 1);
    *state = 4;
    EraseAll(StringAt(object, kPlayerName));
    *state = -1;
    return CallTidy(StringAt(object, kPlayerName), 1);
}

// The full constructor's steps after id and unk08, with its unwind states
// as nested __finally blocks.
void BuildPlayerText(Player* player, const String* text, std::uint8_t allocator, const SocketAddress* address) {
    MakeEmpty(&player->text1c, allocator);
    CallAssignSubstr(&player->text1c, text);
    __try {
        reinterpret_cast<lobby::SocketAddress*>(reinterpret_cast<lobby::SocketAddress*>(player->address))
            ->Copy(address);
    } __finally {
        if (AbnormalTermination()) {
            static_cast<msvc6::String*>(&player->text1c)->Destroy();
        }
    }
}

void BuildPlayerStrings(Player* player, const String* name, const String* text, std::uint8_t allocator,
                        const SocketAddress* address) {
    MakeEmpty(&player->name, allocator);
    CallAssignSubstr(&player->name, name);
    __try {
        BuildPlayerText(player, text, allocator, address);
    } __finally {
        if (AbnormalTermination()) {
            static_cast<msvc6::String*>(&player->name)->Destroy();
        }
    }
}

void BuildPlayerFromParameter(Player* player, const String* name, const String* text, std::uint8_t allocator,
                              SocketAddress* address) {
    __try {
        BuildPlayerStrings(player, name, text, allocator, address);
    } __finally {
        if (AbnormalTermination()) {
            Call0(kAddressDestroy, address);
        }
    }
}

// The by-value address's destruction at the end of the full constructor.
void DestroyAddressParameter(SocketAddress* address) {
    __try {
        EraseAll(&address->host);
    } __finally {
        if (AbnormalTermination()) {
            address->host.TidyFree();
        }
    }
    CallTidy(&address->host, 1);
}

void CopyPlayerRest(Player* player, const Player* other) {
    MakeEmpty(&player->text1c, player->name.allocator);
    msvc6::String_AssignSubstr(&player->text1c, nullptr, &other->text1c, 0, msvc6::detail::Npos());
    __try {
        reinterpret_cast<lobby::SocketAddress*>(player->address)
            ->Copy(reinterpret_cast<const lobby::SocketAddress*>(other->address));
    } __finally {
        if (AbnormalTermination()) {
            static_cast<msvc6::String*>(&player->text1c)->Destroy();
        }
    }
}

// CLobbyClientError's constructor after the base: the description built
// and dropped.
void DescribeAndDrop(void* self) {
    String local;  // its fields are written by Describe
    S3RE_CALL(kDescribe, LobbyClient_CLobbyClientError_Describe)(static_cast<s3re::game::lobby::CLobbyClientError*>(self), nullptr, Word(&local));
    __try {
        EraseAll(&local);
    } __finally {
        if (AbnormalTermination()) {
            local.TidyFree();
        }
    }
    ReleaseInline(&local);
}

void DescribeAndDropGuarded(void* self) {
    __try {
        DescribeAndDrop(self);
    } __finally {
        if (AbnormalTermination()) {
            Call0(kRunTimeErrorDestroy, self);
        }
    }
}

void DestroyErrorText(CLobbyClientError* error) {
    __try {
        EraseAll(&error->text);
        ReleaseInline(&error->text);
        msvc6::detail::Clear(&error->text);
    } __finally {
        if (AbnormalTermination()) {
            error->text.TidyFree();
            Call0(kObjectDestroy, error);
        }
    }
}

// Describe's two locals: string(buffer) and its copy; result assigned from
// the copy.
void AssignThroughCopies(String* result, const char* buffer) {
    String local{};
    local.AssignChars(buffer, msvc6::detail::Length(buffer));
    __try {
        String copy{};
        CallTidy(&copy, 0);
        CallAssignSubstr(&copy, &local);
        __try {
            CallAssignSubstr(result, &copy);
        } __finally {
            if (AbnormalTermination()) {
                copy.TidyFree();
            }
        }
        ReleaseInline(&copy);
    } __finally {
        if (AbnormalTermination()) {
            local.TidyFree();
        }
    }
    ReleaseInline(&local);
}

}  // namespace

S3RE_HOOK(0x005d9f40, LobbyClient_CPlayer_ConstructFull, PlayerFullFn, Original_LobbyClient_CPlayer_ConstructFull,
          LobbyClient_CPlayer_ConstructFull);

// Purpose: constructor of a lobby player record from its fields (id, name,
// a text, the address and a value).
std::uint32_t __fastcall LobbyClient_CPlayer_ConstructFull(s3re::game::lobby::Player* self, void* /*edx*/, std::uint32_t id,
                                                          std::uint32_t unk08, const String* name,
                                                          const String* text, SocketAddress /*address*/,
                                                          std::uint32_t unk50) {
    // The by-value address is used in its argument slot (the original copies
    // from it and destroys its host name there; an optimized build may work
    // on a copy of a by-value parameter): the fifth stack argument.
    auto* const address = reinterpret_cast<SocketAddress*>(
        reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress()) + kAddressArgumentAboveReturn);
    Player* const player = self;
    player->id = id;
    player->clan = unk08;
    BuildPlayerFromParameter(player, name, text, static_cast<std::uint8_t>(id), address);
    player->unk50 = unk50;
    player->vtable = vtables::kLobbyClientCPlayer;
    DestroyAddressParameter(address);
    return Word(self);
}

S3RE_HOOK(0x005da0a0, LobbyClient_CPlayer_Copy, decltype(&LobbyClient_CPlayer_Copy), Original_LobbyClient_CPlayer_Copy, LobbyClient_CPlayer_Copy);

// Purpose: copy constructor of a lobby player record.
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_Copy(lobby::Player* self, void* /*edx*/, const s3re::game::lobby::Player* other) {
    Player* const player = reinterpret_cast<Player*>(self);
    const Player* const source = other;
    player->id = source->id;
    player->clan = source->clan;
    MakeEmpty(&player->name, reinterpret_cast<std::uintptr_t>(other));
    CallAssignSubstr(&player->name, &source->name);
    __try {
        CopyPlayerRest(player, source);
    } __finally {
        if (AbnormalTermination()) {
            static_cast<msvc6::String*>(&player->name)->Destroy();
        }
    }
    player->unk50 = source->unk50;
    player->vtable = vtables::kLobbyClientCPlayer;
    return self;
}

S3RE_HOOK(0x005da200, LobbyClient_CPlayer_Destroy, decltype(&LobbyClient_CPlayer_Destroy), Original_LobbyClient_CPlayer_Destroy,
          LobbyClient_CPlayer_Destroy);

// Purpose: destructor of a lobby player record.
std::uint32_t __fastcall LobbyClient_CPlayer_Destroy(s3re::game::lobby::Player* self, void* /*edx*/) {
    std::uint8_t* const object = reinterpret_cast<std::uint8_t*>(self);
    self->vtable = vtables::kLobbyClientCPlayer;
    volatile std::int32_t state = 0;
    std::uint32_t eax = 0;
    __try {
        eax = DestroyPlayerStrings(object, &state);
    } __finally {
        if (AbnormalTermination()) {
            Unwind(object, kPlayerDestroyUnwind, state);
        }
    }
    return eax;
}

S3RE_HOOK(0x005da3b0, LobbyClient_CPlayer_GetName, decltype(&LobbyClient_CPlayer_GetName), Original_LobbyClient_CPlayer_GetName,
          LobbyClient_CPlayer_GetName);

// Purpose: a copy of the player's name.
std::uint32_t __fastcall LobbyClient_CPlayer_GetName(lobby::Player* self, void* /*edx*/, std::uint32_t result) {
    String* const out = AsPointer<String>(result);
    MakeEmpty(out, static_cast<std::uint8_t>(result));
    msvc6::String_AssignSubstr(out, nullptr, &reinterpret_cast<Player*>(self)->name, 0, msvc6::detail::Npos());
    return result;
}

S3RE_HOOK(0x005da500, LobbyClient_CPlayer_Assign, decltype(&LobbyClient_CPlayer_Assign), Original_LobbyClient_CPlayer_Assign,
          LobbyClient_CPlayer_Assign);

// Purpose: assignment of a lobby player record.
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_Assign(lobby::Player* self, void* /*edx*/, const s3re::game::lobby::Player* other) {
    Player* const player = reinterpret_cast<Player*>(self);
    const Player* const source = other;
    if (player == source) {
        return self;
    }
    player->id = source->id;
    player->clan = source->clan;
    msvc6::String_AssignSubstr(&player->name, nullptr, &source->name, 0, msvc6::detail::Npos());
    msvc6::String_AssignSubstr(&player->text1c, nullptr, &source->text1c, 0, msvc6::detail::Npos());
    S3RE_CALL(kAddressAssign, LobbyRecord_Assign_5ed590)(player->address, nullptr, source->address);
    player->unk50 = source->unk50;
    return self;
}

S3RE_HOOK(0x005d9a30, LobbyClient_CLobbyClientError_Construct, Record3Fn, Original_LobbyClient_CLobbyClientError_Construct,
          LobbyClient_CLobbyClientError_Construct);

// Purpose: constructor of the lobby client's exception (a runtime error
// with a code).
std::uint32_t __fastcall LobbyClient_CLobbyClientError_Construct(s3re::game::lobby::CLobbyClientError* self, void* /*edx*/, std::uint32_t text,
                                                                std::uint32_t code, std::uint32_t mostDerived) {
    CLobbyClientError* const error = self;
    if (mostDerived != 0) {
        error->vbtable = vbtables::kCLobbyClientError;
    }
    S3RE_CALL(kRunTimeErrorConstruct, Win32_CRunTimeError_Construct)(reinterpret_cast<s3re::game::framework::CException*>(self), nullptr, AsPointer<const String>(text), 0);
    error->code = code;
    error->vtable = vtables::kCLobbyClientError;
    DescribeAndDropGuarded(self);
    return Word(self);
}

S3RE_HOOK(0x005d9bc0, LobbyClient_CLobbyClientError_Destroy, Record0Fn, Original_LobbyClient_CLobbyClientError_Destroy,
          LobbyClient_CLobbyClientError_Destroy);

// Purpose: destructor of the lobby client's exception.
std::uint32_t __fastcall LobbyClient_CLobbyClientError_Destroy(s3re::game::lobby::CLobbyClientError* self, void* /*edx*/) {
    DestroyErrorText(self);
    return reinterpret_cast<Record0Fn>(kObjectDestroy)(self, nullptr);
}

S3RE_HOOK(0x005d9cc0, LobbyClient_CLobbyClientError_Describe, Record1Fn,
          Original_LobbyClient_CLobbyClientError_Describe, LobbyClient_CLobbyClientError_Describe);

// Purpose: the error's message, "Lobby Client error #<code> occurred at
// <text>".
std::uint32_t __fastcall LobbyClient_CLobbyClientError_Describe(s3re::game::lobby::CLobbyClientError* self, void* /*edx*/, std::uint32_t result) {
    const CLobbyClientError* const error = self;
    char buffer[kDescribeBytes];
    using SprintfFn = int(__cdecl*)(char*, const char*, ...);
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(buffer, texts::kLobbyClientErrorFormat.c_str(), error->code,
                                                          msvc6::detail::CStr(&error->text));
    String* const out = AsPointer<String>(result);
    out->allocator = 0;  // the original's: an uninitialized byte of its frame (see the header)
    CallTidy(out, 0);
    __try {
        AssignThroughCopies(out, buffer);
    } __finally {
        if (AbnormalTermination()) {
            out->TidyFree();
        }
    }
    return result;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyPlayerRecords: each function on records in a 0x200-byte world
// (random bytes; the record at +0x40, the other one at +0x100, a result
// string at +0x1c0) whose strings are built with random texts and counts
// (no buffer, unshared, shared, frozen), on each side its own copies. The
// non-string callees (address copy / assign, the exception bases,
// Describe for the constructor) are recording stubs; one of their calls
// may throw (the test catches it), so the unwinding runs too (the string
// destructors it calls are real). Compared: EAX (relative), whether it
// threw, the calls, every string by contents (Describe's result without
// its allocator byte), the other bytes.

namespace {

constexpr std::uint32_t kWorldBytes = 0x200;
constexpr std::uint32_t kSelfAt = 0x40;
constexpr std::uint32_t kOtherAt = 0x100;
constexpr std::uint32_t kResultAt = 0x1c0;

enum : int { kFull, kCopy, kDestroy, kGetName, kAssign, kErrorConstruct, kErrorDestroy, kDescribeOp, kOps };

struct StringSpec {
    bool none;
    std::uint32_t length;
    std::uint8_t count;
    char text[8];
};

StringSpec RandomSpec(test::Rng& rng) {
    StringSpec spec{};
    spec.none = rng.Chance(1, 6);
    spec.length = rng.Below(6);
    static constexpr std::uint8_t kCounts[] = {0, 0, 0, 1, 2, 0xfd, 0xfe, 0xff};
    spec.count = kCounts[rng.Below(sizeof(kCounts))];
    for (std::uint32_t k = 0; k < spec.length; ++k) {
        spec.text[k] = "ab%\xe4"[rng.Below(4)];
    }
    return spec;
}

void Build(String* s, const StringSpec& spec) {
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
    if (spec.none) {
        return;
    }
    auto* const block = static_cast<char*>(msvc6::GameOperatorNew(spec.length + 2));
    block[0] = static_cast<char>(spec.count);
    std::memcpy(block + 1, spec.text, spec.length);
    block[1 + spec.length] = 0;
    s->ptr = block + 1;
    s->len = spec.length;
    s->res = spec.length;
}

void Contents(const String& s, std::vector<std::uint32_t>* out, bool withAllocator) {
    out->insert(out->end(), {withAllocator ? s.allocator : 0u, s.ptr != nullptr ? 1u : 0u, s.len, s.res});
    if (s.ptr != nullptr) {
        out->push_back(static_cast<std::uint8_t>(s.ptr[-1]));
        for (std::uint32_t i = 0; i <= s.len && i < 64; ++i) {
            out->push_back(static_cast<std::uint8_t>(s.ptr[i]));
        }
    }
}

struct Case {
    StringSpec specs[8];
    std::uint32_t results[2];
    std::uint32_t throwAt;
    std::uint32_t args[4];
    bool aliased;
};

Case g_case;
std::uint32_t g_callIndex = 0;
std::uint8_t* g_world = nullptr;

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

void Tick() {
    if (++g_callIndex == g_case.throwAt) {
        constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
        static std::uintptr_t vtable[1] = {};
        static std::uintptr_t object[2] = {};
        vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
        object[0] = reinterpret_cast<std::uintptr_t>(vtable);
        void* thrown = object;
        S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(&thrown,
            reinterpret_cast<const void*>(throw_info::kCHResultPointer));
    }
}

struct Run {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> strings;
    std::vector<std::uint8_t> world;
};

// The strings of the world that a case looks at (offsets), built before
// and read after: the two player records' (name, text, host name), or the
// error's text (it overlaps a player's fields); and the result string.
std::vector<std::uint32_t> StringsOf(int op) {
    if (op == kErrorConstruct || op == kErrorDestroy || op == kDescribeOp) {
        return {kSelfAt + 0x08, kResultAt};
    }
    return {kSelfAt + 0x0c, kSelfAt + 0x1c, kSelfAt + 0x40, kOtherAt + 0x0c, kOtherAt + 0x1c, kOtherAt + 0x40,
            kResultAt};
}

bool RunGuarded(void* fn, int op, std::uint8_t* base, std::uint32_t* eax) {
    void* const self = base + kSelfAt;
    const std::uint32_t other = Word(g_case.aliased ? base + kSelfAt : base + kOtherAt);
    __try {
        switch (op) {
        case kFull: {
            // The by-value address: the other record's bytes with a host
            // name of its own (the callee destroys it).
            SocketAddress address;
            std::memcpy(&address, base + kOtherAt + 0x2c, sizeof(address));
            Build(&address.host, g_case.specs[7]);
            *eax = reinterpret_cast<PlayerFullFn>(fn)(static_cast<s3re::game::lobby::Player*>(self), nullptr, g_case.args[0], g_case.args[1],
                                                      StringAt(base, kOtherAt + 0x0c),
                                                      StringAt(base, g_case.aliased ? kSelfAt + 0x0c : kOtherAt + 0x1c),
                                                      address, g_case.args[2]);
            break;
        }
        case kCopy:
        case kAssign:
            *eax = reinterpret_cast<Record1Fn>(fn)(static_cast<s3re::game::lobby::CLobbyClientError*>(self), nullptr, other);
            break;
        case kGetName:
        case kDescribeOp:
            *eax = reinterpret_cast<Record1Fn>(fn)(static_cast<s3re::game::lobby::CLobbyClientError*>(self), nullptr,
                                                   Word(g_case.aliased && op == kGetName ? base + kSelfAt + 0x0c
                                                                                         : base + kResultAt));
            break;
        case kErrorConstruct:
            *eax = reinterpret_cast<Record3Fn>(fn)(static_cast<s3re::game::lobby::CLobbyClientError*>(self), nullptr, g_case.args[0], g_case.args[1], g_case.args[3]);
            break;
        default:
            *eax = reinterpret_cast<Record0Fn>(fn)(static_cast<s3re::game::lobby::CLobbyClientError*>(self), nullptr);
            break;
        }
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

Run RunOne(void* fn, int op, const std::vector<std::uint8_t>& start) {
    Run run;
    static std::vector<std::uint8_t> scratch;
    scratch = start;
    std::uint8_t* const base = scratch.data();
    g_world = base;
    g_callIndex = 0;
    const std::vector<std::uint32_t> strings = StringsOf(op);
    for (std::size_t k = 0; k < strings.size(); ++k) {
        Build(StringAt(base, strings[k]), g_case.specs[k]);
    }
    if (op == kGetName || op == kDescribeOp) {
        MakeEmpty(StringAt(base, kResultAt), 0);  // garbage fields would be freed
        Build(StringAt(base, kResultAt), g_case.specs[7]);
    }
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(base));
        using A = const std::uint32_t*;
        const auto plain = [](CGameData*, std::uint32_t, A) {
            Tick();
            return g_case.results[0] ^ g_callIndex;
        };
        stubs.Install<1, kAddressCopy>(plain);
        stubs.Install<1, kAddressAssign>(plain);
        stubs.Install<2, kRunTimeErrorConstruct>(plain);
        stubs.Install<0, kRunTimeErrorDestroy>(plain);
        stubs.Install<0, kObjectDestroy>(plain);
        if (op == kErrorConstruct) {
            // Describe: a string built into its result (destroyed by the constructor).
            stubs.Install<1, kDescribe>([](CGameData*, std::uint32_t, A a) {
                Tick();
                String* const out = AsPointer<String>(a[0]);
                out->allocator = 0;
                Build(out, g_case.specs[7]);
                return g_case.results[1];
            });
        }
        run.threw = RunGuarded(fn, op, base, &run.eax);
        run.calls = stubs.Take();
    }
    for (auto& call : run.calls) {
        if ((call.callee == kAddressCopy && op == kFull) || call.callee == kDescribe) {
            call.args[0] = 0;  // the by-value parameter / the local result (stack slots)
        }
        for (auto& arg : call.args) {
            arg = arg - Word(base) < kWorldBytes ? arg - Word(base) : arg;
        }
    }
    for (std::size_t k = 0; k < strings.size(); ++k) {
        String* const s = StringAt(base, strings[k]);
        const bool allocator = !(op == kDescribeOp && strings[k] == kResultAt);
        Contents(*s, &run.strings, allocator);
        s->ptr = nullptr;  // leaked: a few bytes per case
        if (!allocator) {
            s->allocator = 0;
        }
    }
    run.eax = run.eax - Word(base) < kWorldBytes ? run.eax - Word(base) : run.eax;
    run.world = scratch;
    return run;
}

struct Op {
    const char* name;
    void* original;
    void* ours;
};

void Compare(test::Context& ctx, const Op* ops, int cases, int onlyOp = -1) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        const int drawn = static_cast<int>(rng.Below(kOps));
        const int op = onlyOp >= 0 ? onlyOp : drawn;
        for (auto& spec : g_case.specs) {
            spec = RandomSpec(rng);
        }
        if (rng.Chance(1, 3)) {
            g_case.specs[3] = g_case.specs[0];
            g_case.specs[4] = g_case.specs[1];
        }
        for (auto& r : g_case.results) {
            r = rng.Next32();
        }
        for (auto& arg : g_case.args) {
            arg = rng.Next32();
        }
        if (rng.Chance(1, 2)) {
            g_case.args[3] = 0;
        }
        g_case.aliased = rng.Chance(1, 6);
        g_case.throwAt = rng.Chance(1, 3) ? 1 + rng.Below(3) : 0;
        const Run a = RunOne(ops[op].original, op, start);
        const Run b = RunOne(ops[op].ours, op, start);
        bool same = S3RE_EXPECT_EQ(a.threw, b.threw);
        if (!a.threw) {
            same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        }
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT(a.strings == b.strings);
        same &= S3RE_EXPECT(a.world == b.world);
        if (!same) {
            for (std::size_t i = 0; i < a.world.size(); ++i) {
                if (a.world[i] != b.world[i]) {
                    ctx.Fail(__FILE__, __LINE__, "    world +%zx %02x %02x", i, a.world[i], b.world[i]);
                    break;
                }
            }
            ctx.Fail(__FILE__, __LINE__, "  %s case %d (throw at %u, aliased %d, %zu / %zu calls)", ops[op].name, n,
                     static_cast<unsigned>(g_case.throwAt), g_case.aliased ? 1 : 0, a.calls.size(), b.calls.size());
            return;
        }
    }
}

#define S3RE_OP(fn) {#fn, reinterpret_cast<void*>(Original_##fn), reinterpret_cast<void*>(&fn)}

// Wrong: the name assigned without the self check.
std::uint32_t __fastcall WrongAssign(void* self, void* /*edx*/, std::uint32_t other) {
    Player* const player = static_cast<Player*>(self);
    const Player* const source = reinterpret_cast<const s3re::game::lobby::Player*>(other);
    player->id = source->id;
    player->clan = source->clan;
    msvc6::String_AssignSubstr(&player->name, nullptr, &source->name, 0, msvc6::detail::Npos());
    msvc6::String_AssignSubstr(&player->text1c, nullptr, &source->text1c, 0, msvc6::detail::Npos());
    S3RE_CALL(kAddressAssign, LobbyRecord_Assign_5ed590)(player->address, nullptr, source->address);
    player->unk50 = source->unk50;
    return Word(self);
}

}  // namespace

S3RE_TEST(LobbyPlayerRecords_MatchOriginal) {
    const Op ops[kOps] = {S3RE_OP(LobbyClient_CPlayer_ConstructFull),
                          S3RE_OP(LobbyClient_CPlayer_Copy),
                          S3RE_OP(LobbyClient_CPlayer_Destroy),
                          S3RE_OP(LobbyClient_CPlayer_GetName),
                          S3RE_OP(LobbyClient_CPlayer_Assign),
                          S3RE_OP(LobbyClient_CLobbyClientError_Construct),
                          S3RE_OP(LobbyClient_CLobbyClientError_Destroy),
                          S3RE_OP(LobbyClient_CLobbyClientError_Describe)};
    Compare(ctx, ops, 4000);
}

S3RE_TEST(LobbyPlayerRecords_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Op ops[kOps] = {};
    ops[kAssign] = {"WrongAssign", reinterpret_cast<void*>(Original_LobbyClient_CPlayer_Assign),
                    reinterpret_cast<void*>(&WrongAssign)};
    Compare(probe, ops, 600, kAssign);
    S3RE_EXPECT(probe.failures() > 0);
}

#undef S3RE_OP
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
