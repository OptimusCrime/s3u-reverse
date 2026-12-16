// Small members of the lobby client's records (Dirk\lobbyclient.cpp;
// layouts in lobby_client_layout.h). All thiscall; names are ours, from
// what the code reads and writes.
//
// CPlayer (LobbyClient::CPlayer):
//   GetAddress (0x005da4e0): EAX = this + 0x2c (the address record).
//   GetUnk50 (0x005da4f0): EAX = dword +0x50.
// CGroup (LobbyClient::CGroup):
//   GetBlock54 (0x005db4c0) (result) ret 4: the 4 dwords at +0x54 copied to
//     result; EAX = result.
//   GetCountOr78 (0x005db4f0): EAX = dword +0xb0 (the count of the vector
//     at +0x9c), or dword +0x78 when that is 0.
//   GetBlock84 (0x005db500) (result) ret 4: the 6 dwords at +0x84 copied
//     to result (rep movsd); EAX = result.
//   GetFlag80 (0x005db520): EAX = dword +0x80 & 1.
//   GetVector9c / B8 / D4 / 100 (0x005db530 / 540 / 550 / 560): EAX = the
//     address of the member.
//   Less (0x005db570) (other) ret 4: EAX = (id < other.id), unsigned (the
//     order of the sorted group vectors).
//   SetSettings78 (0x005dbf60) (a, b, c) ret 0xc: +0x78 = a, +0x7c = b,
//     +0x80 = c; EAX = c (the last value loaded; no caller uses it).
//   SetBlock84 (0x005dc1c0) (source) ret 4: 6 dwords copied to +0x84; EAX
//     is not set (the caller's).
// CChatMessage (LobbyClient::CChatMessage):
//   CChatMessage() (0x005dc1e0): +4 = +8 = 0, the text at +0xc empty (its
//     allocator byte is the top byte of ECX, read back from the pushed
//     ECX); vtable 0x657184; +0x1c untouched. EAX = this.
//   GetUnk1c (0x005dc4d0): EAX = dword +0x1c.
// CPrivateChat (LobbyClient::CPrivateChat):
//   IsFlag174 (0x005dc750): AL = byte +0x174 (upper EAX the caller's).
//   GetPartner (0x005dc760): EAX = this + 0x120.
//   GetUnk178Address (0x005dc770): EAX = this + 0x178.
//   SetFlag174 (0x005dc800): byte +0x174 = 1; EAX not set.
//   operator== (0x005dc780) (other) ret 4: Lobby::EqualField4 (0x606ac0)
//     on the partners (this + 0x120, other + 0x120); EAX as returned.
// CStatusMessage (LobbyClient::CStatusMessage, three dwords):
//   CStatusMessage(a, b, c) (0x005dc820) ret 0xc: EAX = this.
//   operator== (0x005dc840) (other) ret 4: all three equal -> EAX 1, else 0.
// CLobbySession (LobbyClient::priv::CLobbySession):
//   GetMember11c (0x005c6150): EAX = this + 0x11c.
//   IsConnectionLost (0x005cb7d0): AL = byte +0x7c (upper EAX the caller's).
// A class with a virtual base (used by CLobbySession's 0x5c8e50):
//   GetVirtualBaseMember4 (0x005c9e10): EAX = the dword at +4 of the first
//     virtual base (vbtable at +0, its entry 1).

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_EqualField4(const void* self, void*,
                                           const void* other);  // game/framework/misc_helpers.cpp
}  // namespace s3re::game

namespace s3re::game {

using lobby::ChatMessage;
using lobby::Group;
using lobby::Player;
using lobby::PrivateChat;
using lobby::StatusMessage;

using Get0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Get1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Get3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);

namespace {

constexpr std::uintptr_t kEqualField4 = 0x00606ac0;  // Lobby::EqualField4 (other) thiscall

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

template <typename T>
T* As(void* self) {
    return static_cast<T*>(self);
}

template <typename T>
T* AsPointer(std::uint32_t value) {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(value));
}

}  // namespace

// The replacements are declared here so that the tests below can name them.
std::uint32_t __fastcall LobbyClient_CPlayer_GetAddress(lobby::Player* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPlayer_GetUnk50(lobby::Player* self, void* edx);
std::uint32_t __fastcall LobbyClient_CGroup_GetBlock54(lobby::Group* self, void* edx, std::uint32_t result);
std::uint32_t __fastcall LobbyClient_CGroup_GetCountOr78(lobby::Group* self, void* edx);
std::uint32_t __fastcall LobbyClient_CGroup_GetBlock84(lobby::Group* self, void* edx, std::uint32_t result);
std::uint32_t __fastcall LobbyClient_CGroup_GetFlag80(lobby::Group* self, void* edx);
std::uint32_t __fastcall LobbyClient_CGroup_GetVector9c(lobby::Group* self, void* edx);
std::uint32_t __fastcall LobbyClient_CGroup_GetVectorB8(lobby::Group* self, void* edx);
std::uint32_t __fastcall LobbyClient_CGroup_GetVectorD4(lobby::Group* self, void* edx);
std::uint32_t __fastcall LobbyClient_CGroup_GetVector100(lobby::Group* self, void* edx);
std::uint32_t __fastcall LobbyClient_CGroup_Less(lobby::Group* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall LobbyClient_CGroup_SetSettings78(lobby::Group* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                         std::uint32_t c);
void __fastcall LobbyClient_CGroup_SetBlock84(lobby::Group* self, void* edx, std::uint32_t source);
std::uint32_t __fastcall LobbyClient_CChatMessage_Construct(void* self, void* edx);
std::uint32_t __fastcall LobbyClient_CChatMessage_GetUnk1c(lobby::ChatMessage* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPrivateChat_IsFlag174(lobby::PrivateChat* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPrivateChat_GetPartner(lobby::PrivateChat* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPrivateChat_GetUnk178Address(lobby::PrivateChat* self, void* edx);
void __fastcall LobbyClient_CPrivateChat_SetFlag174(lobby::PrivateChat* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPrivateChat_Equal(lobby::PrivateChat* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall LobbyClient_CStatusMessage_Construct(void* self, void* edx, std::uint32_t a,
                                                             std::uint32_t b, std::uint32_t c);
std::uint32_t __fastcall LobbyClient_CStatusMessage_Equal(void* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall LobbyClient_CLobbySession_GetMember11c(lobby::LobbySession* self, void* edx);
std::uint32_t __fastcall LobbyClient_CLobbySession_IsConnectionLost(lobby::LobbySession* self, void* edx);
std::uint32_t __fastcall Lobby_GetVirtualBaseMember4_5c9e10(void* self, void* edx);

// ---------------------------------------------------------------------------
// CPlayer
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005da4e0, LobbyClient_CPlayer_GetAddress, decltype(&LobbyClient_CPlayer_GetAddress), Original_LobbyClient_CPlayer_GetAddress,
          LobbyClient_CPlayer_GetAddress);

// Purpose: the player's lobby address record.
std::uint32_t __fastcall LobbyClient_CPlayer_GetAddress(lobby::Player* self, void* /*edx*/) {
    return Word(self->address);
}

S3RE_HOOK(0x005da4f0, LobbyClient_CPlayer_GetUnk50, decltype(&LobbyClient_CPlayer_GetUnk50), Original_LobbyClient_CPlayer_GetUnk50,
          LobbyClient_CPlayer_GetUnk50);

// Purpose: a player field of unknown meaning (+0x50).
std::uint32_t __fastcall LobbyClient_CPlayer_GetUnk50(lobby::Player* self, void* /*edx*/) { return self->unk50; }

// ---------------------------------------------------------------------------
// CGroup
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005db4c0, LobbyClient_CGroup_GetBlock54, decltype(&LobbyClient_CGroup_GetBlock54), Original_LobbyClient_CGroup_GetBlock54,
          LobbyClient_CGroup_GetBlock54);

// Purpose: a copy of a 16-byte part of the group's record at +0x30.
std::uint32_t __fastcall LobbyClient_CGroup_GetBlock54(lobby::Group* self, void* /*edx*/, std::uint32_t result) {
    auto* const out = AsPointer<std::uint32_t>(result);
    const Group* const group = self;
    for (int i = 0; i < 4; ++i) {
        out[i] = group->block54[i];
    }
    return result;
}

S3RE_HOOK(0x005db4f0, LobbyClient_CGroup_GetCountOr78, decltype(&LobbyClient_CGroup_GetCountOr78), Original_LobbyClient_CGroup_GetCountOr78,
          LobbyClient_CGroup_GetCountOr78);

// Purpose: probably the group's member count: the entries of the vector at
// +0x9c, or the stored value at +0x78 while that vector is empty.
std::uint32_t __fastcall LobbyClient_CGroup_GetCountOr78(lobby::Group* self, void* /*edx*/) {
    const Group* const group = self;
    return group->vector9cCount != 0 ? group->vector9cCount : group->settings78[0];
}

S3RE_HOOK(0x005db500, LobbyClient_CGroup_GetBlock84, decltype(&LobbyClient_CGroup_GetBlock84), Original_LobbyClient_CGroup_GetBlock84,
          LobbyClient_CGroup_GetBlock84);

// Purpose: a copy of the group's 24-byte record at +0x84.
std::uint32_t __fastcall LobbyClient_CGroup_GetBlock84(lobby::Group* self, void* /*edx*/, std::uint32_t result) {
    auto* const out = AsPointer<std::uint32_t>(result);
    const Group* const group = self;
    for (int i = 0; i < 6; ++i) {
        out[i] = group->block84[i];
    }
    return result;
}

S3RE_HOOK(0x005db520, LobbyClient_CGroup_GetFlag80, decltype(&LobbyClient_CGroup_GetFlag80), Original_LobbyClient_CGroup_GetFlag80,
          LobbyClient_CGroup_GetFlag80);

// Purpose: bit 0 of the group's third setting (+0x80).
std::uint32_t __fastcall LobbyClient_CGroup_GetFlag80(lobby::Group* self, void* /*edx*/) {
    return self->settings78[2] & 1;
}

S3RE_HOOK(0x005db530, LobbyClient_CGroup_GetVector9c, decltype(&LobbyClient_CGroup_GetVector9c), Original_LobbyClient_CGroup_GetVector9c,
          LobbyClient_CGroup_GetVector9c);

// Purpose: the group's vector at +0x9c (probably its players).
std::uint32_t __fastcall LobbyClient_CGroup_GetVector9c(lobby::Group* self, void* /*edx*/) {
    return Word(self->vector9c);
}

S3RE_HOOK(0x005db540, LobbyClient_CGroup_GetVectorB8, decltype(&LobbyClient_CGroup_GetVectorB8), Original_LobbyClient_CGroup_GetVectorB8,
          LobbyClient_CGroup_GetVectorB8);

// Purpose: the group's vector at +0xb8.
std::uint32_t __fastcall LobbyClient_CGroup_GetVectorB8(lobby::Group* self, void* /*edx*/) {
    return Word(self->vectorB8);
}

S3RE_HOOK(0x005db550, LobbyClient_CGroup_GetVectorD4, decltype(&LobbyClient_CGroup_GetVectorD4), Original_LobbyClient_CGroup_GetVectorD4,
          LobbyClient_CGroup_GetVectorD4);

// Purpose: the group's vector at +0xd4.
std::uint32_t __fastcall LobbyClient_CGroup_GetVectorD4(lobby::Group* self, void* /*edx*/) {
    return Word(self->vectorD4);
}

S3RE_HOOK(0x005db560, LobbyClient_CGroup_GetVector100, decltype(&LobbyClient_CGroup_GetVector100), Original_LobbyClient_CGroup_GetVector100,
          LobbyClient_CGroup_GetVector100);

// Purpose: the group's vector at +0x100.
std::uint32_t __fastcall LobbyClient_CGroup_GetVector100(lobby::Group* self, void* /*edx*/) {
    return Word(self->vector100);
}

S3RE_HOOK(0x005db570, LobbyClient_CGroup_Less, decltype(&LobbyClient_CGroup_Less), Original_LobbyClient_CGroup_Less, LobbyClient_CGroup_Less);

// Purpose: the order of the sorted group vectors: by group id.
std::uint32_t __fastcall LobbyClient_CGroup_Less(lobby::Group* self, void* /*edx*/, std::uint32_t other) {
    return self->id < AsPointer<Group>(other)->id ? 1 : 0;
}

S3RE_HOOK(0x005dbf60, LobbyClient_CGroup_SetSettings78, decltype(&LobbyClient_CGroup_SetSettings78), Original_LobbyClient_CGroup_SetSettings78,
          LobbyClient_CGroup_SetSettings78);

// Purpose: sets the group's three settings at +0x78 (meaning unknown).
std::uint32_t __fastcall LobbyClient_CGroup_SetSettings78(lobby::Group* self, void* /*edx*/, std::uint32_t a,
                                                         std::uint32_t b, std::uint32_t c) {
    self->settings78[0] = a;
    self->settings78[1] = b;
    self->settings78[2] = c;
    return c;  // EAX: the last value the original loaded
}

S3RE_HOOK(0x005dc1c0, LobbyClient_CGroup_SetBlock84, decltype(&LobbyClient_CGroup_SetBlock84), Original_LobbyClient_CGroup_SetBlock84,
          LobbyClient_CGroup_SetBlock84);

// Purpose: sets the group's 24-byte record at +0x84.
void __fastcall LobbyClient_CGroup_SetBlock84(lobby::Group* self, void* /*edx*/, std::uint32_t source) {
    const auto* const in = AsPointer<const std::uint32_t>(source);
    for (int i = 0; i < 6; ++i) {
        self->block84[i] = in[i];
    }
}

// ---------------------------------------------------------------------------
// CChatMessage
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005dc1e0, LobbyClient_CChatMessage_Construct, Get0Fn, Original_LobbyClient_CChatMessage_Construct,
          LobbyClient_CChatMessage_Construct);

// Purpose: constructor of an empty chat message.
std::uint32_t __fastcall LobbyClient_CChatMessage_Construct(void* self, void* /*edx*/) {
    ChatMessage* const message = As<ChatMessage>(self);
    message->unk04 = 0;
    message->unk08 = 0;
    // The allocator byte: the top byte of ECX (read back from the pushed ECX).
    message->text.allocator = static_cast<std::uint8_t>(Word(self) >> 24);
    message->text.ptr = nullptr;
    message->text.len = 0;
    message->text.res = 0;
    message->vtable = vtables::kCChatMessage;
    return Word(self);
}

S3RE_HOOK(0x005dc4d0, LobbyClient_CChatMessage_GetUnk1c, decltype(&LobbyClient_CChatMessage_GetUnk1c), Original_LobbyClient_CChatMessage_GetUnk1c,
          LobbyClient_CChatMessage_GetUnk1c);

// Purpose: a chat message field of unknown meaning (+0x1c).
std::uint32_t __fastcall LobbyClient_CChatMessage_GetUnk1c(lobby::ChatMessage* self, void* /*edx*/) {
    return self->unk1c;
}

// ---------------------------------------------------------------------------
// CPrivateChat
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005dc750, LobbyClient_CPrivateChat_IsFlag174, decltype(&LobbyClient_CPrivateChat_IsFlag174), Original_LobbyClient_CPrivateChat_IsFlag174,
          LobbyClient_CPrivateChat_IsFlag174);

// Purpose: the private chat's flag at +0x174 (set by SetFlag174; probably
// "answered" or "closed").
std::uint32_t __fastcall LobbyClient_CPrivateChat_IsFlag174(lobby::PrivateChat* self, void* /*edx*/) {
    return self->flag174;  // AL; callers test AL only
}

S3RE_HOOK(0x005dc760, LobbyClient_CPrivateChat_GetPartner, decltype(&LobbyClient_CPrivateChat_GetPartner), Original_LobbyClient_CPrivateChat_GetPartner,
          LobbyClient_CPrivateChat_GetPartner);

// Purpose: the other player of a private chat.
std::uint32_t __fastcall LobbyClient_CPrivateChat_GetPartner(lobby::PrivateChat* self, void* /*edx*/) {
    return Word(&self->partner);
}

S3RE_HOOK(0x005dc770, LobbyClient_CPrivateChat_GetUnk178Address, decltype(&LobbyClient_CPrivateChat_GetUnk178Address),
          Original_LobbyClient_CPrivateChat_GetUnk178Address, LobbyClient_CPrivateChat_GetUnk178Address);

// Purpose: the address of the private chat's field at +0x178.
std::uint32_t __fastcall LobbyClient_CPrivateChat_GetUnk178Address(lobby::PrivateChat* self, void* /*edx*/) {
    return Word(&self->unk178);
}

S3RE_HOOK(0x005dc800, LobbyClient_CPrivateChat_SetFlag174, decltype(&LobbyClient_CPrivateChat_SetFlag174), Original_LobbyClient_CPrivateChat_SetFlag174,
          LobbyClient_CPrivateChat_SetFlag174);

// Purpose: sets the private chat's flag at +0x174.
void __fastcall LobbyClient_CPrivateChat_SetFlag174(lobby::PrivateChat* self, void* /*edx*/) { self->flag174 = 1; }

S3RE_HOOK(0x005dc780, LobbyClient_CPrivateChat_Equal, decltype(&LobbyClient_CPrivateChat_Equal), Original_LobbyClient_CPrivateChat_Equal,
          LobbyClient_CPrivateChat_Equal);

// Purpose: two private chats are the same when they are with the same
// player.
std::uint32_t __fastcall LobbyClient_CPrivateChat_Equal(lobby::PrivateChat* self, void* /*edx*/, std::uint32_t other) {
    return S3RE_CALL(kEqualField4, Lobby_EqualField4)(&self->partner, nullptr,
                                                      &AsPointer<PrivateChat>(other)->partner);
}

// ---------------------------------------------------------------------------
// CStatusMessage
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005dc820, LobbyClient_CStatusMessage_Construct, Get3Fn, Original_LobbyClient_CStatusMessage_Construct,
          LobbyClient_CStatusMessage_Construct);

// Purpose: constructor of a status message from its three values.
std::uint32_t __fastcall LobbyClient_CStatusMessage_Construct(void* self, void* /*edx*/, std::uint32_t a,
                                                             std::uint32_t b, std::uint32_t c) {
    StatusMessage* const message = As<StatusMessage>(self);
    message->kind = a;
    message->value = b;
    message->id = c;
    return Word(self);
}

S3RE_HOOK(0x005dc840, LobbyClient_CStatusMessage_Equal, Get1Fn, Original_LobbyClient_CStatusMessage_Equal,
          LobbyClient_CStatusMessage_Equal);

// Purpose: two status messages are equal when all three values are.
std::uint32_t __fastcall LobbyClient_CStatusMessage_Equal(void* self, void* /*edx*/, std::uint32_t other) {
    const StatusMessage* const mine = As<StatusMessage>(self);
    const StatusMessage* const theirs = AsPointer<StatusMessage>(other);
    return mine->kind == theirs->kind && mine->value == theirs->value && mine->id == theirs->id ? 1 : 0;
}

// ---------------------------------------------------------------------------
// CLobbySession and the virtual-base getter
// ---------------------------------------------------------------------------

S3RE_HOOK(0x005c6150, LobbyClient_CLobbySession_GetMember11c, decltype(&LobbyClient_CLobbySession_GetMember11c),
          Original_LobbyClient_CLobbySession_GetMember11c, LobbyClient_CLobbySession_GetMember11c);

// Purpose: the session's member at +0x11c (meaning unknown).
std::uint32_t __fastcall LobbyClient_CLobbySession_GetMember11c(lobby::LobbySession* self, void* /*edx*/) {
    return Word(self->groups11c);
}

S3RE_HOOK(0x005cb7d0, LobbyClient_CLobbySession_IsConnectionLost, decltype(&LobbyClient_CLobbySession_IsConnectionLost),
          Original_LobbyClient_CLobbySession_IsConnectionLost, LobbyClient_CLobbySession_IsConnectionLost);

// Purpose: whether the session lost its connection (checked first by most
// session requests).
std::uint32_t __fastcall LobbyClient_CLobbySession_IsConnectionLost(lobby::LobbySession* self, void* /*edx*/) {
    return self->connectionLost;  // AL; callers test AL only
}

S3RE_HOOK(0x005c9e10, Lobby_GetVirtualBaseMember4_5c9e10, Get0Fn, Original_Lobby_GetVirtualBaseMember4_5c9e10,
          Lobby_GetVirtualBaseMember4_5c9e10);

// Purpose: the dword at +4 of the object's first virtual base (an object of
// CLobbySession's 0x5c8e50; the class is not identified).
std::uint32_t __fastcall Lobby_GetVirtualBaseMember4_5c9e10(void* self, void* /*edx*/) {
    auto* const object = static_cast<std::uint8_t*>(self);
    const auto* const vbtable = *reinterpret_cast<const std::int32_t* const*>(object);
    return *reinterpret_cast<const std::uint32_t*>(object + vbtable[1] + 4);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyClientRecords: every function on a 0x200-byte object with random
// bytes (for 0x5c9e10 a vbtable inside it with a random offset), with
// arguments that are random values or pointers to a second random buffer
// (the other record, a source or result). Compared: EAX (masked where the
// original leaves the caller's bits; pointers into the buffers by offset),
// both buffers.

namespace {

enum class Arg : std::uint8_t { None, Value, Other };

struct Case {
    const char* name;
    void* const* original;  // the Original_ pointer (read when the test runs)
    void* ours;
    int args;
    Arg kind;               // of every argument
    std::uint32_t eaxMask;
    bool vbtable;           // 0x5c9e10: a vbtable at +0
};

constexpr std::uint32_t kBytes = 0x200;

struct Buffers {
    std::uint8_t object[kBytes];
    std::uint8_t other[kBytes];
};

// EAX made comparable: a pointer into a buffer becomes its offset (tagged).
std::uint32_t Normalize(std::uint32_t eax, const Buffers& b) {
    const std::uint32_t object = Word(b.object), other = Word(b.other);
    if (eax - object < kBytes) {
        return 0x10000000 + (eax - object);
    }
    if (eax - other < kBytes) {
        return 0x20000000 + (eax - other);
    }
    return eax;
}

std::uint32_t Call(void* fn, int args, void* self, const std::uint32_t* a) {
    switch (args) {
        case 0:
            return reinterpret_cast<Get0Fn>(fn)(self, nullptr);
        case 1:
            return reinterpret_cast<Get1Fn>(fn)(self, nullptr, a[0]);
        default:
            return reinterpret_cast<Get3Fn>(fn)(self, nullptr, a[0], a[1], a[2]);
    }
}

void Prepare(Buffers& b, const Buffers& start, bool vbtable, std::int32_t vbase) {
    std::memcpy(&b, &start, sizeof(b));
    if (vbtable) {
        // vbtable at object + 0x100: entry 1 = vbase; the vbase inside the object.
        const std::uint32_t table = Word(b.object + 0x100);
        std::memcpy(b.object, &table, 4);
        std::memcpy(b.object + 0x104, &vbase, 4);
    }
}

bool CompareCase(test::Context& ctx, const Case& c, void* ours, int cases) {
    static Buffers start, a, b;
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(&start, sizeof(start));
        // Equal ids / triples now and then.
        if (rng.Chance(1, 3)) {
            std::memcpy(start.other, start.object, 16);
            if (rng.Chance(1, 2)) {
                start.other[rng.Below(12)] ^= static_cast<std::uint8_t>(1 + rng.Below(255));
            }
        }
        const auto vbase = static_cast<std::int32_t>(8 + rng.Below(0x40) * 4);
        std::uint32_t argsA[3], argsB[3];
        for (int i = 0; i < 3; ++i) {
            argsA[i] = argsB[i] = rng.Next32();
        }
        Prepare(a, start, c.vbtable, vbase);
        Prepare(b, start, c.vbtable, vbase);
        if (c.kind == Arg::Other) {
            argsA[0] = Word(a.other);
            argsB[0] = Word(b.other);
        }
        const std::uint32_t ra = Call(*c.original, c.args, a.object, argsA);
        const std::uint32_t rb = Call(ours, c.args, b.object, argsB);
        if (c.vbtable) {
            std::memset(a.object, 0, 4);  // the vbtable pointers (absolute)
            std::memset(b.object, 0, 4);
        }
        bool same = S3RE_EXPECT_EQ(Normalize(ra, a) & c.eaxMask, Normalize(rb, b) & c.eaxMask);
        same &= S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  %s case %d", c.name, n);
            return false;
        }
    }
    return true;
}

#define S3RE_RECORD_CASE(fn, args, kind, mask, vb) \
    {#fn, reinterpret_cast<void* const*>(&Original_##fn), reinterpret_cast<void*>(&fn), args, kind, mask, vb}

const Case kCases[] = {
    S3RE_RECORD_CASE(LobbyClient_CPlayer_GetAddress, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CPlayer_GetUnk50, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetBlock54, 1, Arg::Other, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetCountOr78, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetBlock84, 1, Arg::Other, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetFlag80, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetVector9c, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetVectorB8, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetVectorD4, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_GetVector100, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_Less, 1, Arg::Other, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_SetSettings78, 3, Arg::Value, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CGroup_SetBlock84, 1, Arg::Other, 0u, false),
    S3RE_RECORD_CASE(LobbyClient_CChatMessage_Construct, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CChatMessage_GetUnk1c, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CPrivateChat_IsFlag174, 0, Arg::None, 0xffu, false),
    S3RE_RECORD_CASE(LobbyClient_CPrivateChat_GetPartner, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CPrivateChat_GetUnk178Address, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CPrivateChat_SetFlag174, 0, Arg::None, 0u, false),
    S3RE_RECORD_CASE(LobbyClient_CPrivateChat_Equal, 1, Arg::Other, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CStatusMessage_Construct, 3, Arg::Value, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CStatusMessage_Equal, 1, Arg::Other, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CLobbySession_GetMember11c, 0, Arg::None, ~0u, false),
    S3RE_RECORD_CASE(LobbyClient_CLobbySession_IsConnectionLost, 0, Arg::None, 0xffu, false),
    S3RE_RECORD_CASE(Lobby_GetVirtualBaseMember4_5c9e10, 0, Arg::None, ~0u, true),
};

#undef S3RE_RECORD_CASE

// Wrong: compares the ids signed.
std::uint32_t __fastcall WrongLess(lobby::Group* self, void* /*edx*/, std::uint32_t other) {
    return static_cast<std::int32_t>(As<Group>(self)->id) <
                   static_cast<std::int32_t>(AsPointer<Group>(other)->id)
               ? 1
               : 0;
}

// Wrong: ignores the third value.
std::uint32_t __fastcall WrongStatusEqual(lobby::Group* self, void* /*edx*/, std::uint32_t other) {
    const StatusMessage* const mine = As<StatusMessage>(self);
    const StatusMessage* const theirs = AsPointer<StatusMessage>(other);
    return mine->kind == theirs->kind && mine->value == theirs->value ? 1 : 0;
}

}  // namespace

S3RE_TEST(LobbyClientRecords_MatchOriginal) {
    for (const Case& c : kCases) {
        if (!CompareCase(ctx, c, c.ours, 2000)) {
            return;
        }
    }
}

S3RE_TEST(LobbyClientRecords_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareCase(probe, kCases[10], reinterpret_cast<void*>(&WrongLess), 500);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareCase(probe, kCases[21], reinterpret_cast<void*>(&WrongStatusEqual), 500);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
