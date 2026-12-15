// CNetSession::SendPlayerSetups (0x004718b0; was Net_sub_4718b0; Dirk\Net.cpp,
// netb-r17): thiscall (closed) ret 4. Callers CNetSession::CloseJoining
// 0x471510 (with 1) and CNetSession::ReceiveSetupMessage 0x470e10 (the GameSetup handler).
//
// Builds one message with every player's setup and sends it to all players
// through the local player's record (+0xf8, slot 4: (to 0 = everybody,
// flags 1, packet, size)). A local DirkPlayer (0x49e8f0) receives
// each setup; under the game settings' lock (CLock(ReturnThis(
// &g_gameSettings))):
//   header (4 bytes): type 0x14 when `closed` (its low byte) is set, else
//     0x1a; byte 1 = 0; byte 2 = 0xff; byte 3 never written.
//   per player i < the settings' player count (the folded getter 0x49f540 on
//     the settings), a 24-byte entry: the setup copied (GameSettings::
//     PlayerSetup(i) 0x4351e0, operator= 0x49edf0); +0 the dword getter
//     0x618250 (setup +4); bytes +4 (getter +0x10), +5 = i, +6 (+0x14),
//     +7 (+0x5c), +8 (+0x64), +9 (byte +0x68), +0xa (Colour 0x49fec0); +0xb
//     never written; +0xc, +0x10, +0x14 from SavedValues 0x49fed0 (three
//     out pointers).
//   GameSettings::ClearSlotInfosRequested 0x4373b0; the lock left (before
//   the send; the count is read again after it).
// The size sent is 5 + 24 * count: one byte past the last entry.
// EAX: ~DirkPlayer's 0x49ec80.
//
// Known difference (docs/reimplementation_notes.md "Uninitialized stack
// data in general"; docs/todo/known-differences.md): the header's byte 3,
// each entry's byte +0xb and the byte past the last entry are bytes of the
// original's frame it never writes, sent as they are; ours sends 0. The
// receiver (CNetSession::ReceiveSetupMessage 0x470e10) reads the entries' defined fields only
// (probably; the protocol carries them only as padding).

#include "game/call.h"
#include "game/framework/directx_drawer.h"
#include "game/globals.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall DirkPlayer_RequestedRace(std::uintptr_t self, void*);  // game/net/net_player_setup.cpp
::s3re::game::DirkPlayer* __fastcall DirkPlayer_Assign(
    ::s3re::game::DirkPlayer* self, void*,
    const ::s3re::game::DirkPlayer* from);  // game/ui/game_settings_players.cpp
::s3re::game::DirkPlayer* __fastcall GameSettings_PlayerSetup(
    ::s3re::game::GameSettings* self, void*, std::int32_t index);  // game/ui/game_settings_players.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);     // game/framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword10(void* self, void*);      // game/framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword14(void* self, void*);      // game/framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword5C(void* self, void*);      // game/framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberDword64(void* self, void*);      // game/framework/folded_getters.cpp
std::uint32_t __fastcall GetMemberByte68(void* self, void*);       // game/framework/folded_getters.cpp
std::uint32_t __fastcall DirkPlayer_Colour(const ::s3re::game::DirkPlayer* self,
                                           void*);  // game/ui/game_settings.cpp
std::uint32_t __fastcall DirkPlayer_SavedValues(const void* self, void*, std::uint32_t* a, std::uint32_t* b,
                                                std::uint32_t* c);  // game/framework/folded_getters.cpp
::s3re::game::DirkPlayer* __fastcall DirkPlayer_Construct(::s3re::game::DirkPlayer* self,
                                                          void*);          // game/ui/game_settings_players.cpp
void* __fastcall Win32_CLock_Construct(void* self, void*, void* section);  // game/framework/win32_locks.cpp
std::uint32_t __fastcall GameSettings_ClearSlotInfosRequested(std::uintptr_t self,
                                                              void*);  // game/ui/game_settings_net.cpp
std::uint32_t __fastcall Win32_CLock_Destroy(void* self, void*);       // game/framework/win32_locks.cpp
void __fastcall DirkPlayer_Destruct(void* self, void*);                // game/framework/framework_helpers.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kSetupConstruct = 0x0049e8f0;    // Dirk::CPlayer::CPlayer (ours)
constexpr std::uintptr_t kSetupDestruct = 0x0049ec80;     // Dirk::CPlayer::~CPlayer (ours)
constexpr std::uintptr_t kSetupAssign = 0x0049edf0;       // Dirk::CPlayer::operator= (ours)
constexpr std::uintptr_t kReturnThis = 0x005b6c20;        // ReturnThis (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060da00;     // Win32::CLock::CLock (ours)
constexpr std::uintptr_t kLockDestruct = 0x0060da20;      // Win32::CLock::~CLock (ours)
constexpr std::uintptr_t kPlayerCount = 0x0049f540;       // folded dword getter (+0x?? of the settings)
constexpr std::uintptr_t kPlayerSetup = 0x004351e0;       // GameSettings::PlayerSetup(index) (ours)
constexpr std::uintptr_t kGetMember4 = 0x00618250;        // Folded_GetMember4 (ours)
constexpr std::uintptr_t kGetMember10 = 0x0049f4d0;       // GetMemberDword10 (ours; AL used)
constexpr std::uintptr_t kGetMember14 = 0x0049f590;       // GetMemberDword14 (ours; AL used)
constexpr std::uintptr_t kGetMember5C = 0x0049f350;       // GetMemberDword5C (ours; AL used)
constexpr std::uintptr_t kGetMember64 = 0x0049f510;       // GetMemberDword64 (ours; AL used)
constexpr std::uintptr_t kGetMember68 = 0x0049f580;       // GetMemberByte68 (ours)
constexpr std::uintptr_t kColour = 0x0049fec0;            // Dirk::CPlayer::Colour (ours; AL used)
constexpr std::uintptr_t kSavedValues = 0x0049fed0;       // Dirk::CPlayer::SavedValues(a*, b*, c*) (ours)
constexpr std::uintptr_t kClearSlotInfos = 0x004373b0;    // GameSettings::ClearSlotInfosRequested (ours)

constexpr std::uint8_t kMessageClosed = 0x14;   // sent by CloseJoining
constexpr std::uint8_t kMessageSetups = 0x1a;
constexpr std::uint8_t kHeaderByte2 = 0xff;
constexpr std::uint32_t kSendSlot = 4;          // DirectX::CLocalPlayer: send(to, flags, packet, size)
constexpr std::uint32_t kSendToAll = 0;
constexpr std::uint32_t kSendGuaranteed = 1;
constexpr std::uint32_t kSetupBytes = 0xcc;     // sizeof(DirkPlayer)
constexpr std::uint32_t kHeaderBytes = 4;
constexpr std::uint32_t kEntryBytes = 24;
constexpr std::uint32_t kSizeExtra = 5;         // the size sent: 5 + 24 * count
constexpr std::uint32_t kPacketBytes = 0x14110; // the original's frame room behind the setup

#pragma pack(push, 1)
struct SetupEntry {
    std::uint32_t member4;  // +0x00
    std::uint8_t member10;  // +0x04
    std::uint8_t index;     // +0x05
    std::uint8_t member14;  // +0x06
    std::uint8_t member5c;  // +0x07
    std::uint8_t member64;  // +0x08
    std::uint8_t member68;  // +0x09
    std::uint8_t colour;    // +0x0a
    std::uint8_t unused0b;  // +0x0b never written
    std::uint32_t saved[3];  // +0x0c SavedValues
};
#pragma pack(pop)
static_assert(sizeof(SetupEntry) == kEntryBytes);

struct SessionView {
    std::uint8_t unk000[0xf8];
    std::uint32_t local_player;  // +0xf8 the local player's record (a DirectX::CLocalPlayer)
};

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member4 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uintptr_t Settings() {
    return g_gameSettings.address();
}
std::int32_t PlayerCount() {
    return static_cast<std::int32_t>(S3RE_CALL(kPlayerCount, DirkPlayer_RequestedRace)(Settings(), nullptr));
}

// The original's frame from the lock on: the lock, the setup, the packet.
struct SendFrame {
    std::uint32_t lock;
    std::uint8_t setup[kSetupBytes];
    std::uint8_t packet[kPacketBytes];
};

// One player's entry from the setup copied into the frame.
void FillEntry(SendFrame& frame, SetupEntry* entry, std::int32_t index) {
    const std::uintptr_t setup = reinterpret_cast<std::uintptr_t>(frame.setup);
    S3RE_CALL(kSetupAssign, DirkPlayer_Assign)(
        reinterpret_cast<DirkPlayer*>(static_cast<std::uintptr_t>(setup)), nullptr,
        reinterpret_cast<const DirkPlayer*>(
            static_cast<std::uintptr_t>(Address(S3RE_CALL(kPlayerSetup, GameSettings_PlayerSetup)(
                reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())), nullptr,
                static_cast<std::uint32_t>(index))))));
    entry->member4 = S3RE_CALL(kGetMember4, Folded_GetMember4)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(setup)), nullptr);
    entry->member10 = static_cast<std::uint8_t>(S3RE_CALL(kGetMember10, GetMemberDword10)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(setup)), nullptr));
    entry->index = static_cast<std::uint8_t>(index);
    entry->member14 = static_cast<std::uint8_t>(S3RE_CALL(kGetMember14, GetMemberDword14)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(setup)), nullptr));
    entry->member5c = static_cast<std::uint8_t>(S3RE_CALL(kGetMember5C, GetMemberDword5C)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(setup)), nullptr));
    entry->member64 = static_cast<std::uint8_t>(S3RE_CALL(kGetMember64, GetMemberDword64)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(setup)), nullptr));
    entry->member68 = static_cast<std::uint8_t>(S3RE_CALL(kGetMember68, GetMemberByte68)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(setup)), nullptr));
    entry->colour = static_cast<std::uint8_t>(S3RE_CALL(kColour, DirkPlayer_Colour)(
        reinterpret_cast<const DirkPlayer*>(static_cast<std::uintptr_t>(setup)), nullptr));
    S3RE_CALL(kSavedValues, DirkPlayer_SavedValues)(
        reinterpret_cast<const void*>(static_cast<std::uintptr_t>(setup)), nullptr,
        reinterpret_cast<std::uint32_t*>(&entry->saved[0]), reinterpret_cast<std::uint32_t*>(&entry->saved[1]),
        reinterpret_cast<std::uint32_t*>(&entry->saved[2]));
}

}  // namespace

using SendPlayerSetupsFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t closed);
std::uint32_t __fastcall CNetSession_SendPlayerSetups(std::uintptr_t self, void* edx, std::uint32_t closed);

S3RE_HOOK(0x004718b0, CNetSession_SendPlayerSetups, SendPlayerSetupsFn, Original_CNetSession_SendPlayerSetups,
          CNetSession_SendPlayerSetups);

// Purpose: sends every player's setup (race, team, colour, ...) to all
// players in one message, probably so the joined players' game launch
// dialogs show the host's settings; with `closed` as the message that the
// session is closed for joining.
std::uint32_t __fastcall CNetSession_SendPlayerSetups(std::uintptr_t self, void*, std::uint32_t closed) {
    static_assert(sizeof(SendFrame) == 4 + kSetupBytes + kPacketBytes);
    SendFrame frame{};
    const std::uintptr_t setup = reinterpret_cast<std::uintptr_t>(frame.setup);
    S3RE_CALL(kSetupConstruct, DirkPlayer_Construct)(
        reinterpret_cast<DirkPlayer*>(static_cast<std::uintptr_t>(setup)), nullptr);
    S3RE_CALL(kLockConstruct, Win32_CLock_Construct)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(&frame.lock))),
        nullptr,
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(S3RE_CALL(kReturnThis, ReturnThis)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(Settings())), nullptr)))));
    __try {
        frame.packet[0] = (closed & 0xff) != 0 ? kMessageClosed : kMessageSetups;
        frame.packet[1] = 0;
        frame.packet[2] = kHeaderByte2;
        auto* const entries = reinterpret_cast<SetupEntry*>(frame.packet + kHeaderBytes);
        for (std::int32_t i = 0; i < PlayerCount(); ++i) {
            FillEntry(frame, &entries[i], i);
        }
        S3RE_CALL(kClearSlotInfos, GameSettings_ClearSlotInfosRequested)(Settings(), nullptr);
    } __finally {
        if (AbnormalTermination()) {  // ~CLock on the unwind, as the original's EH state 1
            S3RE_CALL(kLockDestruct, Win32_CLock_Destroy)(reinterpret_cast<void*>(static_cast<std::uintptr_t>(
                                                              reinterpret_cast<std::uintptr_t>(&frame.lock))),
                                                          nullptr);
        }
    }
    S3RE_CALL(kLockDestruct, Win32_CLock_Destroy)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(&frame.lock))),
        nullptr);
    const std::uint32_t player = reinterpret_cast<const SessionView*>(self)->local_player;
    const auto* const vtable = *reinterpret_cast<const std::uint32_t* const*>(static_cast<std::uintptr_t>(player));
    const std::uint32_t size = static_cast<std::uint32_t>(PlayerCount()) * kEntryBytes + kSizeExtra;
    reinterpret_cast<Member4>(vtable[kSendSlot])(player, nullptr, kSendToAll, kSendGuaranteed, Address(frame.packet),
                                                 size);
    return S3RE_CALL_AS(kSetupDestruct, DirkPlayer_Destruct, Member0)(setup, nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kPlayer = 0x2000;        // the local player's record
constexpr std::size_t kPlayerVtable = 0x2100;  // its vtable (slot 4: the send stub)
constexpr std::size_t kCountAt = 0x2400;       // the player count the getter returns
constexpr std::size_t kPacketHashAt = 0x2404;  // the sent packet's hash
constexpr std::uint32_t kSendId = 0xc0000000u + 4 * kSendSlot;
constexpr std::int32_t kMaxPlayers = 24;

std::uint32_t PacketHash(const std::uint8_t* packet, std::uint32_t size) {
    std::uint32_t hash = 0x811c9dc5u ^ size;
    for (std::uint32_t i = 0; i < size; ++i) {
        // Masked: the bytes the original never writes (header +3, each
        // entry's +0xb, the byte past the last entry).
        const bool unwritten = i == kHeaderBytes - 1 || i + 1 == size ||
                               (i >= kHeaderBytes && (i - kHeaderBytes) % kEntryBytes == 0x0b);  // noqa-style: offsets
        hash = (hash ^ (unwritten ? 0 : packet[i])) * 16777619u;
    }
    return hash;
}

std::uint32_t Effects(const kit::Call& call, const std::uint32_t* raw) {
    const std::uint32_t h = call.callee * 2654435761u ^ call.args[0] ^ call.self * 40503u;
    switch (call.callee) {
    case kPlayerCount:
        return *reinterpret_cast<const std::uint32_t*>(kit::Current().base + kCountAt);
    case kSavedValues:
        for (int i = 0; i < 3; ++i) {
            *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(raw[i])) = h + 77u * i;
        }
        return h;
    case kSendId: {
        // The packet's hash goes into the buffer (compared with it).
        const std::uint32_t hash =
            PacketHash(reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(raw[2])), raw[3]);
        *reinterpret_cast<std::uint32_t*>(kit::Current().base + kPacketHashAt) = hash;
        return hash;
    }
    default:
        return h;
    }
}

int Compare(test::Context& ctx, SendPlayerSetupsFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.This<kSetupConstruct, 0>()
        .This<kSetupDestruct, 0>()
        .This<kSetupAssign, 1>()
        .This<kReturnThis, 0>()
        .This<kLockConstruct, 1>()
        .This<kLockDestruct, 0>()
        .This<kPlayerCount, 0>()
        .This<kPlayerSetup, 1>()
        .This<kGetMember4, 0>()
        .This<kGetMember10, 0>()
        .This<kGetMember14, 0>()
        .This<kGetMember5C, 0>()
        .This<kGetMember64, 0>()
        .This<kGetMember68, 0>()
        .This<kColour, 0>()
        .ThisOut<kSavedValues, 3>()
        .This<kClearSlotInfos, 0>();
    const auto setup = [](test::Rng& r, std::uint8_t* b) {
        kit::Link(b, kThis + 0xf8, kPlayer);
        kit::Link(b, kPlayer, kPlayerVtable);
        kit::Put(b, kPlayerVtable + 4 * kSendSlot,
                 static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&kit::ThisStub<kSendId, 0, 1, 2, 3>)));
        kit::Put(b, kCountAt, r.Chance(1, 8) ? 0 : static_cast<std::uint32_t>(r.Range(1, kMaxPlayers)));
    };
    const auto call = [](SendPlayerSetupsFn fn, std::uintptr_t base, test::Rng& r) {
        constexpr std::uint32_t kChoices[] = {0, 1, 0x100, 0xff00};
        const std::uint32_t closed = r.Chance(1, 4) ? r.Next32() : kChoices[r.Range(0, 3)];
        return fn(base + kThis, nullptr, closed);
    };
    kit::Compare(
        ctx, "SendPlayerSetups", cases, setup,
        [&](std::uintptr_t base, test::Rng& r) { return call(Original_CNetSession_SendPlayerSetups, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, 0xffffffffu, &Effects);
    return ctx.failures() - before;
}

// Wrong: the header's type from the whole dword instead of its low byte
// (differs for 0x100 / 0xff00).
std::uint32_t __fastcall WrongSendPlayerSetups(std::uintptr_t self, void* edx, std::uint32_t closed) {
    return CNetSession_SendPlayerSetups(self, edx, closed != 0 ? 1 : 0);
}

}  // namespace

S3RE_TEST(NetSessionSetups_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, &CNetSession_SendPlayerSetups, 600), 0);
}

S3RE_TEST(NetSessionSetups_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, &WrongSendPlayerSetups, 600) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
