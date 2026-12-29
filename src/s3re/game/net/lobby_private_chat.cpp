// LobbyClient::CPrivateChat's constructors, destructor and assignment
// (Dirk\lobbyclient.cpp; layout lobby::PrivateChat in
// lobby_client_layout.h): a CGroup at +4, the partner CPlayer at +0x120,
// bytes +0x174 / +0x175 and the dword +0x178. All thiscall; the members'
// own functions are S3.EXE's (called through their addresses).
//
// CPrivateChat() (0x005dc4e0): CGroup() (0x5da750) on +4, CPlayer()
//   (0x5d9e20) on +0x120, +0x174 = +0x175 = 0, +0x178 = 0, vtable 0x65d27c.
//   EAX = this.
// CPrivateChat(group, partner, address, flag175) (0x005dc570) ret 0x10:
//   CGroup(const CGroup&) (0x5daa50) on +4, CPlayer(const CPlayer&)
//   (0x5da0a0) on +0x120, +0x178 = address, +0x174 = 0, +0x175 = the low
//   byte of flag175, vtable. EAX = this.
// CPrivateChat(id) (0x005dc5f0) ret 4: CGroup() on +4, CPlayer(id)
//   (0x5d9ec0) on +0x120, the three fields 0, vtable. EAX = this.
// CPrivateChat(const CPrivateChat&) (0x005dc660) ret 4: the members' copy
//   constructors, the three fields copied, vtable. EAX = this.
// ~CPrivateChat (0x005dc6f0): vtable, ~CPlayer (0x5da200) on +0x120, ~CGroup
//   (0x5dac50) on +4. EAX: ~CGroup's.
// operator= (0x005dc7a0) (other) ret 4: unless other is this: CGroup::
//   operator= (0x5db590), CPlayer::operator= (0x5da500), the three fields
//   copied. EAX = this.
// Unwinding: when the partner's constructor (or ~CPlayer) throws, the
// original's unwind action destroys the group (~CGroup on +4); ours does
// the same in a __finally.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/try_finally.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
}  // namespace s3re::game

namespace s3re::game {

using lobby::PrivateChat;

using PrivateChat0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);
using PrivateChat1Fn = std::uint32_t(__fastcall*)(s3re::game::lobby::PrivateChat* self, void* edx, std::uint32_t a);
using PrivateChat4Fn = std::uint32_t(__fastcall*)(s3re::game::lobby::PrivateChat* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                  std::uint32_t c, std::uint32_t d);

s3re::game::lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_Construct(s3re::game::lobby::PrivateChat* self, void* edx);
s3re::game::lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_ConstructFrom(s3re::game::lobby::PrivateChat* self, void* edx, const s3re::game::lobby::Group* group,
                                                               const s3re::game::lobby::Player* partner, s3re::game::lobby::SocketAddress* address,
                                                               std::uint32_t flag175);
s3re::game::lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_ConstructWithId(s3re::game::lobby::PrivateChat* self, void* edx, std::uint32_t id);
s3re::game::lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_Copy(lobby::PrivateChat* self, void* edx, const s3re::game::lobby::PrivateChat* other);
void __fastcall LobbyClient_CPrivateChat_Destroy(s3re::game::lobby::PrivateChat* self, void* edx);
s3re::game::lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_Assign(lobby::PrivateChat* self, void* edx, const s3re::game::lobby::PrivateChat* other);

namespace {

constexpr std::uintptr_t kGroupConstruct = 0x005da750;  // CGroup::CGroup()
constexpr std::uintptr_t kGroupCopy = 0x005daa50;       // CGroup::CGroup(const CGroup&)
constexpr std::uintptr_t kGroupDestroy = 0x005dac50;    // CGroup::~CGroup
constexpr std::uintptr_t kGroupAssign = 0x005db590;     // CGroup::operator=
constexpr std::uintptr_t kPlayerConstruct = 0x005d9e20;   // CPlayer::CPlayer()
constexpr std::uintptr_t kPlayerWithId = 0x005d9ec0;      // CPlayer::CPlayer(id)
constexpr std::uintptr_t kPlayerCopy = 0x005da0a0;        // CPlayer::CPlayer(const CPlayer&)
constexpr std::uintptr_t kPlayerDestroy = 0x005da200;     // CPlayer::~CPlayer
constexpr std::uintptr_t kPlayerAssign = 0x005da500;      // CPlayer::operator=

// Builds the partner (`build` runs the partner's constructor); a throw
// destroys the group first, as the original's unwind action does.
template <typename Build>
void BuildPartner(PrivateChat* chat, Build build) {
    S3RE_TRY {
        build();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            chat->group->Destroy();
        }
    } S3RE_END;
}

void Finish(PrivateChat* chat, std::uint8_t flag174, std::uint8_t flag175, lobby::SocketAddress* address) {
    chat->flag174 = flag174;
    chat->flag175 = flag175;
    chat->address = address;
}

}  // namespace

S3RE_HOOK(0x005dc4e0, LobbyClient_CPrivateChat_Construct, decltype(&LobbyClient_CPrivateChat_Construct), Original_LobbyClient_CPrivateChat_Construct,
          LobbyClient_CPrivateChat_Construct);

// Purpose: constructor of an empty private chat.
s3re::game::lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_Construct(s3re::game::lobby::PrivateChat* self, void* /*edx*/) {
    msvc6::ConstructKeepingVtableWordOnThrow(self, [&] { ::new (self) PrivateChat(); });
    return self;
}

lobby::PrivateChat::PrivateChat() {
    S3RE_ORIGINAL_VTABLE(this, kCPrivateChat);
    group->Construct();
    BuildPartner(this, [this] { partner->Construct(); });
    Finish(this, 0, 0, 0);
}

S3RE_HOOK(0x005dc570, LobbyClient_CPrivateChat_ConstructFrom, decltype(&LobbyClient_CPrivateChat_ConstructFrom),
          Original_LobbyClient_CPrivateChat_ConstructFrom, LobbyClient_CPrivateChat_ConstructFrom);

// Purpose: constructor of a private chat from its group, the partner and
// two values.
s3re::game::lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_ConstructFrom(s3re::game::lobby::PrivateChat* self, void* /*edx*/, const s3re::game::lobby::Group* group,
                                                               const s3re::game::lobby::Player* partner, s3re::game::lobby::SocketAddress* address,
                                                               std::uint32_t flag175) {
    msvc6::ConstructKeepingVtableWordOnThrow(self, [&] { ::new (self) PrivateChat(group, partner, address, static_cast<std::uint8_t>(flag175)); });
    return self;
}

lobby::PrivateChat::PrivateChat(const Group* group_, const Player* partner_, SocketAddress* address_, std::uint8_t flag175_) {
    S3RE_ORIGINAL_VTABLE(this, kCPrivateChat);
    group->Copy(group_);
    BuildPartner(this, [this, partner_] {
        partner->Copy(partner_);
    });
    Finish(this, 0, flag175_, address_);
}

S3RE_HOOK(0x005dc5f0, LobbyClient_CPrivateChat_ConstructWithId, decltype(&LobbyClient_CPrivateChat_ConstructWithId),
          Original_LobbyClient_CPrivateChat_ConstructWithId, LobbyClient_CPrivateChat_ConstructWithId);

// Purpose: constructor of a private chat with the partner's id only.
s3re::game::lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_ConstructWithId(s3re::game::lobby::PrivateChat* self, void* /*edx*/, std::uint32_t id) {
    msvc6::ConstructKeepingVtableWordOnThrow(self, [&] { ::new (self) PrivateChat(id); });
    return self;
}

lobby::PrivateChat::PrivateChat(std::uint32_t id) {
    S3RE_ORIGINAL_VTABLE(this, kCPrivateChat);
    group->Construct();
    BuildPartner(this, [this, id] {
        partner->ConstructWithId(id);
    });
    Finish(this, 0, 0, 0);
}

S3RE_HOOK(0x005dc660, LobbyClient_CPrivateChat_Copy, decltype(&LobbyClient_CPrivateChat_Copy), Original_LobbyClient_CPrivateChat_Copy,
          LobbyClient_CPrivateChat_Copy);

// Purpose: copy constructor.
s3re::game::lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_Copy(lobby::PrivateChat* self, void* /*edx*/, const s3re::game::lobby::PrivateChat* other) {
    msvc6::ConstructKeepingVtableWordOnThrow(self, [&] { ::new (self) PrivateChat(*other); });
    return self;
}

lobby::PrivateChat::PrivateChat(const PrivateChat& other) {
    S3RE_ORIGINAL_VTABLE(this, kCPrivateChat);
    group->Copy(other.group.get());
    BuildPartner(this, [this, &other] {
        partner->Copy(other.partner.get());
    });
    Finish(this, other.flag174, other.flag175, other.address);
}

S3RE_HOOK(0x005dc6f0, LobbyClient_CPrivateChat_Destroy,decltype(&LobbyClient_CPrivateChat_Destroy), Original_LobbyClient_CPrivateChat_Destroy,
          LobbyClient_CPrivateChat_Destroy);

// Purpose: destructor.
void __fastcall LobbyClient_CPrivateChat_Destroy(s3re::game::lobby::PrivateChat* self, void* /*edx*/) {
    self->PrivateChat::~PrivateChat();
}

lobby::PrivateChat::~PrivateChat() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCPrivateChat);
    BuildPartner(this, [this] { partner->Destroy(); });
    group->Destroy();
}

S3RE_HOOK(0x005dc7a0, LobbyClient_CPrivateChat_Assign, decltype(&LobbyClient_CPrivateChat_Assign), Original_LobbyClient_CPrivateChat_Assign,
          LobbyClient_CPrivateChat_Assign);

// Purpose: assignment operator.
s3re::game::lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_Assign(lobby::PrivateChat* self, void* /*edx*/, const s3re::game::lobby::PrivateChat* other) {
    PrivateChat* const chat = self;
    const PrivateChat* const source = other;
    if (chat != source) {
        chat->group->Assign(source->group.get());
        chat->partner->Assign(source->partner.get());
        chat->flag174 = source->flag174;
        chat->flag175 = source->flag175;
        chat->address = source->address;
    }
    return self;
}

}  // namespace s3re::game
