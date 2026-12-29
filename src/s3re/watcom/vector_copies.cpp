// Watcom vector copies of the network and menu code (wip/net-r14; layout in
// vector_base.h). thiscall, (from) ret 4 unless noted. The library's empty
// error hook 0x59f200 calls are left out.
//
// The copy part of the copy constructors / operator= (no vtable stored, the
// old block not freed): +4, filled (+0x10) and capacity (+0xc) from
// `from`; capacity > 0 (signed): a new block of capacity * size bytes, the
// `filled` elements copied (filled re-read, each destination
// null-checked); operator new failing: filled = capacity = 0; capacity <=
// 0: data = 0. EAX: the capacity (capacity <= 0), 0 (operator new failed)
// or filled.
//   0x004a1350 WCValOrderedVector<unsigned short> (nethelp.cpp's copy;
//              Dirk::CPlayer::TakeVector38's)
//   0x00473120 WCValOrderedVector<DirectX::CConnectionShortcut> (0x40
//              bytes; elements copied by CConnectionShortcut's copy
//              constructor 0x5ba5f0; Net.cpp)
// The full assignments: the copy part, then +0x18 from `from` and length
// (+0x14) = from's when there is a block, else 0. EAX = length, or 0.
//   0x00463a10 WCValOrderedVector<unsigned short> (MenuNetThread.cpp)
//   0x00463ab0 a vector of dwords (MenuNetThread.cpp; the lobby dialogs)
// WCBareVectorBase<DirectX::CConnectionShortcut>::resize (0x00463c10): (n)
//   ret 4: keep = min(filled, n) (signed); n != 0: a block of n * 0x40
//   bytes (null: EAX 0, nothing changed), the first `keep` elements
//   copy-constructed into it (destination null-checked); then each of the
//   `filled` old elements destroyed through its vtable slot 0 (the
//   deleting destructor with 0), the old block freed, data, filled = keep,
//   capacity = n. EAX = 1. (The original's exception frame only tracks the
//   element under construction; nothing is undone.)
// WCValOrderedVector<Lobby::CLMLobbyServerList::CServerData>::operator=
//   (0x005f40b0, lobby-r16; 0x20-byte elements, two strings) (from) ret 4:
//   the base copy 0x5e1280 (called), then +0x18 from `from` and length =
//   from's when there is a block, else 0. EAX = data (+8).

#include "common/word_size.h"
#include "game/framework/running_session.h"
#include "game/framework/virtuals.h"
#include "game/net/lobby_client_layout.h"
#include "game/call.h"
#include "watcom/vector_base.h"

#include "hooks.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game::framework {
struct CConnectionShortcut;
}  // namespace s3re::game::framework

namespace s3re::watcom {

// Our replacement called here (S3RE_CALL, game/call.h; lobby_pair_vectors.cpp).
std::uint32_t __fastcall LobbyPairVector_CopyPart(VectorBase* self, void* edx, const s3re::watcom::VectorBase* from);

namespace {

constexpr std::uintptr_t kShortcutCopy = 0x005ba5f0;  // DirectX::CConnectionShortcut copy constructor
constexpr std::uint32_t kShortcutSize = sizeof(game::framework::CConnectionShortcut);
constexpr std::uintptr_t kServerDataBaseCopy = 0x005e1280;  // the CServerData vector's base copy (not ours yet)
constexpr std::uint32_t kServerDataSize = sizeof(game::lobby::ServerData);

using CopyFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, const VectorBase* from);

void CopyRaw(void* to, const void* from, std::uint32_t size) {
    std::memcpy(to, from, size);
}

void CopyShortcut(void* to, const void* from, std::uint32_t) {
    static_cast<game::framework::CConnectionShortcut*>(to)->CopyConstruct(
        static_cast<const game::framework::CConnectionShortcut*>(from));
}

template <typename CopyElement>
std::uint32_t CopyPart(VectorBase* self, const VectorBase* from, std::uint32_t size, CopyElement copyElement) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = nullptr;
        return self->capacity;
    }
    self->data = msvc6::GameOperatorNew(self->capacity * size);
    if (self->data == nullptr) {
        self->filled = 0;
        self->capacity = 0;
        return 0;
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        void* const to = self->BytesAt(static_cast<std::uint32_t>(i), size);
        if (to != nullptr) {
            copyElement(to, from->BytesAt(static_cast<std::uint32_t>(i), size), size);
        }
    }
    return static_cast<std::uint32_t>(self->filled);
}

std::uint32_t AssignAll(VectorBase* self, const VectorBase* from, std::uint32_t size) {
    CopyPart(self, from, size, CopyRaw);
    self->grow = from->grow;
    self->length = self->data != nullptr ? from->length : 0;
    return self->length;
}

}  // namespace

std::uint32_t AssignPointers(VectorBase* self, const VectorBase* from) {
    return AssignAll(self, from, sizeof(void*));
}
void CopyPointers(VectorBase* self, const VectorBase* from) {
    CopyPart(self, from, sizeof(void*), CopyRaw);
}

// Purpose: Copies a vector of 16-bit values (the player setup's id list).
std::uint32_t __fastcall UShortVector_CopyPart(VectorBase* self, void*, const VectorBase* from) {
    return CopyPart(self, from, 2, CopyRaw);
}

// Purpose: Copies the session's vector of connection shortcuts.
std::uint32_t __fastcall ConnectionShortcutVector_CopyPart(VectorBase* self, void*, const VectorBase* from) {
    return CopyPart(self, from, kShortcutSize, CopyShortcut);
}

// Purpose: Assignment of a vector of 16-bit values (menu network code).
std::uint32_t __fastcall UShortVector_Assign(VectorBase* self, void*, const VectorBase* from) {
    return AssignAll(self, from, 2);
}

// Purpose: Assignment of a vector of dwords (menu and lobby code).
std::uint32_t __fastcall DwordVector_Assign(VectorBase* self, void*, const VectorBase* from) {
    return AssignAll(self, from, 4);
}

// Purpose: Resizes the bare vector of connection shortcuts (the network
// connections the menus offer).
std::uint32_t __fastcall ConnectionShortcutVector_BareResize(VectorBase* self, void*, std::uint32_t n) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    std::uint8_t* block = nullptr;
    if (n != 0) {
        block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(n * kShortcutSize));
        if (block == nullptr) {
            return 0;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            void* const to = block + static_cast<std::uint32_t>(i) * kShortcutSize;
            if (to != nullptr) {
                CopyShortcut(to, self->BytesAt(static_cast<std::uint32_t>(i), kShortcutSize), kShortcutSize);
            }
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        game::framework::DestructorOf(self->BytesAt(static_cast<std::uint32_t>(i), kShortcutSize)).DeletingDestructor(0);
    }
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return 1;
}

// Purpose: Assignment of the lobby server list's vector of server records
// (GetServers 0x5e1710 returns one).
void* __fastcall ServerDataVector_Assign(VectorBase* self, void*, const VectorBase* from) {
    S3RE_CALL(kServerDataBaseCopy, LobbyPairVector_CopyPart)(
        self, nullptr, from);
    self->grow = from->grow;
    self->length = self->data != nullptr ? from->length : 0;
    return self->data;
}

S3RE_HOOK(0x005f40b0, ServerDataVector_Assign, decltype(&ServerDataVector_Assign), Original_ServerDataVector_Assign, ServerDataVector_Assign);
S3RE_HOOK(0x004a1350, UShortVector_CopyPart, decltype(&UShortVector_CopyPart), Original_UShortVector_CopyPart, UShortVector_CopyPart);
S3RE_HOOK(0x00473120, ConnectionShortcutVector_CopyPart, decltype(&ConnectionShortcutVector_CopyPart), Original_ConnectionShortcutVector_CopyPart,
          ConnectionShortcutVector_CopyPart);
S3RE_HOOK(0x00463a10, UShortVector_Assign, decltype(&UShortVector_Assign), Original_UShortVector_Assign, UShortVector_Assign);
S3RE_HOOK(0x00463ab0, DwordVector_Assign, decltype(&DwordVector_Assign), Original_DwordVector_Assign, DwordVector_Assign);
using ResizeFn = decltype(&ConnectionShortcutVector_BareResize);
S3RE_HOOK(0x00463c10, ConnectionShortcutVector_BareResize, ResizeFn, Original_ConnectionShortcutVector_BareResize,
          ConnectionShortcutVector_BareResize);

}  // namespace s3re::watcom
