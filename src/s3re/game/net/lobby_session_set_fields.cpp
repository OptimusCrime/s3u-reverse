// Lobby_SetSessionFields (0x005dbf80, Dirk\lobbyclient.cpp; was
// Lobby_sub_5dbf80; r18-part7; our name): (flags, const string* a, const
// string* b, unused, d, e, const LobbyRecord* record, const void* bytes,
// count) ret 0x24, called by CLobbySession vf36/vf37's helpers (0x5d8a50,
// 0x5d9090) on a lobby record; sets the fields chosen by the flags:
//   1:    +8 = *a (std::string::assign(a, 0, npos) inlined: self-assignment
//         erases with 0x407b10 (n, npos) then (0, 0); a whole unfrozen
//         buffer is shared; otherwise _Grow(n, true), copy, _Eos);
//   2:    +0x18 = *b (the same);
//   4:    nothing (the fourth argument is unused);
//   8:    +0x2c = d;   0x10: +0x7c = e;
//   0x20: +0x30 = *record (LobbyRecord_Assign 0x5ed590), then the dwords
//         +0x54..+0x60 and +0x64..+0x74 from record+0x24.. and +0x34..;
//   0x40: the memory block at +0xf0 freed (0x601250) and AppendBytes(bytes,
//         count) (0x6011c0).
// EAX: callers ignore it.

#include "game/net/socket_address.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/framework/framework_layout.h"
#include "hooks.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
s3re::game::lobby::SocketAddress* __fastcall LobbyRecord_Assign_5ed590(s3re::game::lobby::SocketAddress* self, void*, const s3re::game::lobby::SocketAddress* x);  // game/framework/string_members.cpp
void __fastcall Lobby_FreeBlock_601250(s3re::game::framework::CMemoryBlock* self, void*);  // game/framework/framework_helpers.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uint32_t kFlagA = 0x01;
constexpr std::uint32_t kFlagB = 0x02;
constexpr std::uint32_t kFlagD = 0x08;
constexpr std::uint32_t kFlagE = 0x10;
constexpr std::uint32_t kFlagRecord = 0x20;
constexpr std::uint32_t kFlagBytes = 0x40;

constexpr std::uintptr_t kRecordAssign = 0x005ed590;  // LobbyRecord_Assign
constexpr std::uintptr_t kFreeBlock = 0x00601250;     // Lobby::FreeBlock_601250
constexpr std::uintptr_t kAppendBytes = 0x006011c0;   // CMemoryBlock::AppendBytes(p, n)

// std::string::assign(x, 0, npos) as inlined here.
void AssignString(String* self, const String* x) {
    const std::uint32_t npos = msvc6::detail::Npos();
    const std::uint32_t n = x->len < npos ? x->len : npos;
    if (self == x) {
        self->Erase(n, npos);
        self->Erase(0, 0);
        return;
    }
    if (n != 0 && n == x->len) {
        char* const text = msvc6::detail::CStr(x);
        if (static_cast<std::uint8_t>(text[-1]) < 0xfe) {  // noqa-style: string count byte markers
            msvc6::String_Tidy(self, nullptr, 1);
            char* const shared = msvc6::detail::CStr(x);
            self->ptr = shared;
            self->len = x->len;
            self->res = x->res;
            ++shared[-1];
            return;
        }
    }
    if (msvc6::String_Grow(self, nullptr, n, 1)) {
        std::memcpy(self->ptr, msvc6::detail::CStr(x), n);
        msvc6::String_Eos(self, nullptr, n);
    }
}

}  // namespace

// Purpose: Updates the chosen fields of a lobby session/game description
// record (names, two values, the embedded record and a data block),
// probably when the lobby server reports a change.
void __fastcall Lobby_SetSessionFields(s3re::game::lobby::Group* self, void* /*edx*/, std::uint32_t flags, const String* a,
                                       const String* b, const s3re::msvc6::String* /*unused*/, std::uint32_t d, std::uint32_t e,
                                       const s3re::game::lobby::GroupRecord* record, const void* bytes, std::uint32_t count) {
    if ((flags & kFlagA) != 0) {
        AssignString(&self->name, a);
    }
    if ((flags & kFlagB) != 0) {
        AssignString(&self->description, b);
    }
    if ((flags & kFlagD) != 0) {
        self->flags = d;
    }
    if ((flags & kFlagE) != 0) {
        self->max_players = e;
    }
    if ((flags & kFlagRecord) != 0) {
        self->entry.address->Assign(record->address.get());
        std::memcpy(self->entry.guid, record->guid, sizeof(self->entry.guid));
        self->entry.version = record->version;
        self->entry.build[0] = record->build[0];
        self->entry.build[1] = record->build[1];
        self->entry.flags = record->flags;
        self->entry.league = record->league;
    }
    if ((flags & kFlagBytes) != 0) {
        S3RE_CALL(kFreeBlock, Lobby_FreeBlock_601250)(self->user_data.get(), nullptr);
        self->user_data->AppendBytes(bytes, count);
    }
}

using SetSessionFieldsFn = decltype(&Lobby_SetSessionFields);
S3RE_HOOK(0x005dbf80, Lobby_SetSessionFields, SetSessionFieldsFn, Original_Lobby_SetSessionFields,
          Lobby_SetSessionFields);

}  // namespace s3re::game
