// Dirk\nethelp.cpp (wip/net-r14): the event file of the game's `-record` /
// `-play` options (CEventFile, re/commands_lockstep.md) and the network
// members of DirkPlayer (layout in game/ui/game_settings_layout.h).
// thiscall unless noted.
//
// CEventFile (vtable 0x658578; the fields in EventFile below):
// CEventFile::SetHeaderValue (0x0049ded0; was Net_sub_49ded0; folded, also
//   used by CLogicThread::ProcessEvents): (value) ret 4: +0x70 = value. EAX
//   = value.
// CEventFile::Close (0x0049dda0): write mode (+0x68 == 1): seekp(0) on the
//   stream (+0x10), the 8-byte header (+0x6c) written again, the file
//   (+4) closed; EAX: close's. Read mode: the read buffer (+0x74) freed and
//   cleared; EAX: operator delete's.
// CEventFile::WriteEvent (0x0049ddf0): (packet) ret 4: ostream::write(
//   packet, its size byte +2). EAX: write's.
// CEventFile::ReadEvent (0x0049de10): the next packet of the read buffer
//   (+0x74, size +0x78, position +0x7c) as a new block, or 0: none when
//   fewer than 4 bytes are left (signed compare); the first dword gives the
//   size (its byte 2); operator new(size), Win32::ThrowOutOfMemory("lpMsg",
//   nethelp.cpp, 336) on failure; when the rest doesn't fit (unsigned),
//   the position goes to the end, the block is freed and 0 returned;
//   otherwise the rest is copied and the position advanced.
//
// DirkPlayer:
// Dirk::CPlayer::NetPlayer (0x0049fbb0; was Net_sub_49fbb0): -> +0.
// Dirk::CPlayer::Byte60 (0x0049f4c0; was Net_sub_49f4c0): -> the byte
//   +0x60 in AL (both callers test AL; ours zero-extends).
// Dirk::CPlayer::Value58 (0x0049f4e0; was Net_sub_49f4e0): -> +0x58.
// Dirk::CPlayer::RequestedRace (0x0049f540; was Net_sub_49f540): -> +0x6c.
// Dirk::CPlayer::Flag54 (0x0049f600; was Net_sub_49f600): the byte +0x54
//   for the local player (type +0x5c == 1), else 1.
// Dirk::CPlayer::SetFlag54 (0x0049f610; was Net_sub_49f610): (flag) ret 4:
//   +0x54 = flag, then SendSetup (0x49fdf0). EAX: its.
// Dirk::CPlayer::SetValue58 (0x0049f4f0; was Net_sub_49f4f0): (value) ret
//   4: when it differs from +0x58: +0x58 = value, SendSetup. EAX: SendSetup's,
//   or value.
// Dirk::CPlayer::SetRace (0x0049f520; was Net_sub_49f520): (race) ret 4:
//   when it differs from +0x64 and +0x6c isn't -1: +0x64 = race, then
//   RefreshSlots (0x49fea0). EAX: its, or race.
// Dirk::CPlayer::RefreshSlots (0x0049fea0; was Net_sub_49fea0; ECX
//   unused): in a multiplayer game (GameSettings::IsMultiplayer) tail jump to
//   GameSettings::RequestSlotInfos. EAX: its, or IsMultiplayer's.
// Dirk::CPlayer::SetRequestedRace (0x0049f550; was Net_sub_49f550): (race)
//   ret 4: +0x6c = race; on the host (GameSettings::IsHost) SetRace(+0x6c);
//   SendSetup. EAX: its.
// Dirk::CPlayer::RequestParty (0x0049f5a0; was Net_sub_49f5a0): (party)
//   ret 4: the current party (+0x14): no request (+0x70 = -1, +0x74 = 0;
//   EAX: the caller's, which is `this` at the one call 0x48ddd2); otherwise
//   +0x74 = GameSetup_sub_435e90 (a stamp), +0x70 = party, on the host
//   GameSettings::ResolveTeamRequests, then SendSetup. EAX: its.
// Dirk::CPlayer::AddPing (0x0049fae0; was Net_sub_49fae0): (sent) ret 4:
//   the ping time timeGetTime() - sent goes into the ring +0x7c at +0xa4,
//   +0xa4 = (+0xa4 + 1) % 10 (signed), the count +0x78 grows up to 10.
//   EAX = the new count.
// Dirk::CPlayer::PingBars (0x0049fb20; was Net_sub_49fb20): the average
//   of the measured pings (signed) against the limits 1600, 1200, 950,
//   750, 600, 450, 300 ms: 7 minus the number of limits above it (0..7); 0
//   without pings.

#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/host_crt_iostream.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6::old_ios {
::s3re::msvc6::old_ios::Ostream* __fastcall Host_Ostream_SeekpPos(
    ::s3re::msvc6::old_ios::Ostream* self, void*, std::int32_t position);  // msvc6/host_crt_iostream.cpp
::s3re::msvc6::old_ios::Ostream* __fastcall Host_Ostream_Write(::s3re::msvc6::old_ios::Ostream* self, void*,
                                                               const char* data,
                                                               std::int32_t count);  // msvc6/host_crt_iostream.cpp
void __fastcall Host_Fstream_Close(void* self, void*);                               // msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios
namespace s3re::game {
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);                  // game/framework/win32_errors.cpp
std::uint32_t __fastcall DirkPlayer_RefreshSlots(DirkPlayer*, void*);    // game/net/net_player_setup.cpp
void __fastcall GameSettings_RequestSlotInfos(::s3re::game::GameSettings* self,
                                              void*);  // game/ui/game_settings_access.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kStreamSeekp = 0x0061d548;          // ostream::seekp (MSVCIRT, platform)
constexpr std::uintptr_t kStreamWrite = 0x0061d34a;          // ostream::write (MSVCIRT, platform)
constexpr std::uintptr_t kFileClose = 0x0061d2f2;            // filebuf/fstream close (MSVCIRT, platform)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kSendSetup = 0x0049fdf0;            // Dirk::CPlayer::SendSetup (Net_sub_49fdf0)
constexpr std::uintptr_t kRefreshSlots = 0x0049fea0;         // Dirk::CPlayer::RefreshSlots (ours, below)
constexpr std::uintptr_t kSetRace = 0x0049f520;              // Dirk::CPlayer::SetRace (ours, below)
constexpr std::uintptr_t kIsMultiplayer = 0x004318d0;        // GameSettings::IsMultiplayer (ours)
constexpr std::uintptr_t kIsHost = 0x004318a0;               // GameSettings::IsHost (ours)
constexpr std::uintptr_t kRequestSlotInfos = 0x00437060;     // GameSettings::RequestSlotInfos (ours)
constexpr std::uintptr_t kRequestStamp = 0x00435e90;         // GameSetup_sub_435e90
constexpr std::uintptr_t kResolveTeamRequests = 0x004360e0;  // GameSettings::ResolveTeamRequests

constexpr std::uint32_t kWriteMode = 1;          // CEventFile +0x68
constexpr std::uint32_t kHeaderBytes = 8;
constexpr std::uint32_t kReadOutOfMemoryLine = 336;
constexpr std::uint32_t kLocalPlayerType = 1;    // Dirk::CPlayer::type
constexpr std::uint32_t kNoRequest = 0xffffffffu;
constexpr std::int32_t kPingSlots = 10;
constexpr std::int32_t kPingLimits[7] = {1600, 1200, 950, 750, 600, 450, 300};  // ms, worst first

#pragma pack(push, 1)
// CEventFile (Dirk\nethelp.cpp; the fields used here).
struct EventFile {
    std::uint32_t vtable;          // +0x00
    std::uint8_t file[0x10 - 4];   // +0x04 the fstream's filebuf part (closed by 0x61d2f2)
    std::uint8_t stream[0x68 - 0x10];  // +0x10 the ostream part
    std::uint32_t mode;            // +0x68 1: writing (-record), else reading (-play)
    std::uint32_t header[2];       // +0x6c the file header; [1] the last step (SetHeaderValue)
    std::uint32_t buffer;          // +0x74 the whole file when reading
    std::int32_t size;             // +0x78 its size
    std::int32_t position;         // +0x7c the read position
};
static_assert(offsetof(EventFile, mode) == 0x68);
static_assert(offsetof(EventFile, header) == 0x6c);
static_assert(offsetof(EventFile, position) == 0x7c);
#pragma pack(pop)

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);

template <typename T>
T* As(std::uintptr_t self) {
    return reinterpret_cast<T*>(self);
}

std::uint32_t Call0(std::uintptr_t function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uintptr_t Settings() {
    return g_gameSettings.address();
}

DirkPlayer* Setup(std::uintptr_t self) {
    return As<DirkPlayer>(self);
}

}  // namespace

// ---------------------------------------------------------------------------
// CEventFile
// ---------------------------------------------------------------------------

// Purpose: Sets the value the event file's header ends with (the last step).
std::uint32_t __fastcall CEventFile_SetHeaderValue(std::uintptr_t self, void*, std::uint32_t value) {
    As<EventFile>(self)->header[1] = value;
    return value;
}

// Purpose: Closes the event file: a recording gets its final header, a
// replay's buffer is freed.
std::uint32_t __fastcall CEventFile_Close(std::uintptr_t self, void*) {
    EventFile* const file = As<EventFile>(self);
    if (file->mode == kWriteMode) {
        const std::uintptr_t stream = reinterpret_cast<std::uintptr_t>(file->stream);
        S3RE_CALL(kStreamSeekp, msvc6::old_ios::Host_Ostream_SeekpPos)(
            reinterpret_cast<msvc6::old_ios::Ostream*>(static_cast<std::uintptr_t>(stream)), nullptr, 0);
        S3RE_CALL(kStreamWrite, msvc6::old_ios::Host_Ostream_Write)(
            reinterpret_cast<msvc6::old_ios::Ostream*>(static_cast<std::uintptr_t>(stream)), nullptr,
            reinterpret_cast<const char*>(file->header), kHeaderBytes);
        return S3RE_CALL_AS(kFileClose, msvc6::old_ios::Host_Fstream_Close, Member0)(
            reinterpret_cast<std::uintptr_t>(file->file), nullptr);
    }
    const std::uint32_t result = msvc6::GameOperatorDelete(reinterpret_cast<void*>(file->buffer));
    file->buffer = 0;
    return result;
}

// Purpose: Appends one packet to the recording.
std::uint32_t __fastcall CEventFile_WriteEvent(std::uintptr_t self, void*, std::uint32_t packet) {
    const std::uint32_t size = As<std::uint8_t>(packet)[2];
    return Address(S3RE_CALL(kStreamWrite, msvc6::old_ios::Host_Ostream_Write)(
        reinterpret_cast<msvc6::old_ios::Ostream*>(
            static_cast<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(As<EventFile>(self)->stream))),
        nullptr, reinterpret_cast<const char*>(static_cast<std::uintptr_t>(packet)), size));
}

// Purpose: Takes the next packet of a replay (a new block the caller
// frees), or 0 at the end.
std::uint32_t __fastcall CEventFile_ReadEvent(std::uintptr_t self, void*) {
    EventFile* const file = As<EventFile>(self);
    const std::int32_t start = file->position;
    if (start + 4 > file->size) {
        return 0;
    }
    const std::uint32_t first = *As<std::uint32_t>(file->buffer + static_cast<std::uint32_t>(start));
    file->position = start + 4;
    const std::uint32_t size = (first >> 16) & 0xff;  // the packet's byte 2
    auto* const packet = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(size));
    if (packet == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
            texts::kLpMsg.c_str(), texts::kNetHelpSourceFile.c_str(), kReadOutOfMemoryLine);
    }
    std::memcpy(packet, &first, 4);
    const std::uint32_t position = static_cast<std::uint32_t>(file->position);
    const std::uint32_t rest = size - 4;
    if (position + rest > static_cast<std::uint32_t>(file->size)) {
        file->position = file->size;
        msvc6::GameOperatorDelete(packet);
        return 0;
    }
    const auto* const source = As<std::uint8_t>(file->buffer + position);
    for (std::uint32_t i = 0; i < rest; ++i) {  // the original's rep movs (forward)
        packet[4 + i] = source[i];
    }
    file->position = static_cast<std::int32_t>(static_cast<std::uint32_t>(file->position) + rest);
    return Address(packet);
}

// ---------------------------------------------------------------------------
// DirkPlayer
// ---------------------------------------------------------------------------

// Purpose: The setup's network player object.
std::uint32_t __fastcall DirkPlayer_NetPlayer(DirkPlayer* self, void*) {
    return Setup(reinterpret_cast<std::uintptr_t>(self))->net_player;
}

// Purpose: A byte of the setup the launch dialog and the draw thread test.
std::uint32_t __fastcall DirkPlayer_Byte60(DirkPlayer* self, void*) {
    return Setup(reinterpret_cast<std::uintptr_t>(self))->byte60;
}

// Purpose: A value of the setup the launch dialog reads (+0x58).
std::uint32_t __fastcall DirkPlayer_Value58(DirkPlayer* self, void*) {
    return Setup(reinterpret_cast<std::uintptr_t>(self))->value58;
}

// Purpose: The race the player asked for (-1: none).
std::uint32_t __fastcall DirkPlayer_RequestedRace(DirkPlayer* self, void*) {
    return Setup(reinterpret_cast<std::uintptr_t>(self))->race6c;
}

// Purpose: The flag +0x54 of the local player; other players count as set.
std::uint32_t __fastcall DirkPlayer_Flag54(DirkPlayer* self, void*) {
    const DirkPlayer* const setup = Setup(reinterpret_cast<std::uintptr_t>(self));
    return setup->type == kLocalPlayerType ? setup->flag54 : 1;
}

// Purpose: Sets the flag +0x54 and sends the setup to the others.
std::uint32_t __fastcall DirkPlayer_SetFlag54(DirkPlayer* self, void*, std::uint32_t flag) {
    Setup(reinterpret_cast<std::uintptr_t>(self))->flag54 = static_cast<std::uint8_t>(flag);
    return self->SendSetup();
}

// Purpose: Changes the value +0x58 and sends the setup to the others.
std::uint32_t __fastcall DirkPlayer_SetValue58(DirkPlayer* self, void*, std::uint32_t value) {
    DirkPlayer* const setup = Setup(reinterpret_cast<std::uintptr_t>(self));
    if (setup->value58 == value) {
        return value;
    }
    setup->value58 = value;
    return self->SendSetup();
}

// Purpose: Changes the player's race (unless a race request blocks it) and
// asks for fresh slot infos in a network game.
std::uint32_t __fastcall DirkPlayer_SetRace(DirkPlayer* self, void*, std::uint32_t race) {
    DirkPlayer* const setup = Setup(reinterpret_cast<std::uintptr_t>(self));
    if (setup->race == race || setup->race6c == kNoRequest) {
        return race;
    }
    setup->race = race;
    return self->RefreshSlots();
}

// Purpose: In a network game, asks for fresh slot infos.
std::uint32_t __fastcall DirkPlayer_RefreshSlots(DirkPlayer*, void*) {
    const std::uint32_t multiplayer =
        (reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())))->IsMultiplayer();
    if ((multiplayer & 0xff) == 0) {
        return multiplayer;
    }
    return S3RE_CALL_AS(kRequestSlotInfos, GameSettings_RequestSlotInfos, Member0)(Settings(), nullptr);
}

// Purpose: Records the race the player asks for; the host applies it at
// once. Sends the setup to the others.
std::uint32_t __fastcall DirkPlayer_SetRequestedRace(DirkPlayer* self, void*, std::uint32_t race) {
    DirkPlayer* const setup = Setup(reinterpret_cast<std::uintptr_t>(self));
    setup->race6c = race;
    if (((reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())))->IsHost() & 0xff) != 0) {
        self->SetRace(setup->race6c);
    }
    return self->SendSetup();
}

// Purpose: Records the party (team) the player asks for, or drops the
// request when it is the current one; the host resolves the requests.
std::uint32_t __fastcall DirkPlayer_RequestParty(DirkPlayer* self, void*, std::uint32_t party) {
    DirkPlayer* const setup = Setup(reinterpret_cast<std::uintptr_t>(self));
    if (party == setup->party) {
        setup->party70 = kNoRequest;
        setup->request74 = 0;
        return reinterpret_cast<std::uint32_t>(self);  // the caller's EAX, which is `this` at the one call
    }
    setup->request74 = (reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())))->NextRequestStamp();
    setup->party70 = party;
    if (((reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())))->IsHost() & 0xff) != 0) {
        (reinterpret_cast<GameSettings*>(static_cast<std::uintptr_t>(Settings())))->ResolveTeamRequests();
    }
    return self->SendSetup();
}

// Purpose: Records the round-trip time of a ping (sent at `sent`).
std::uint32_t __fastcall DirkPlayer_AddPing(DirkPlayer* self, void*, std::uint32_t sent) {
    DirkPlayer* const setup = Setup(reinterpret_cast<std::uintptr_t>(self));
    const std::uint32_t now = g_importTimeGetTime.get()();
    setup->ping_times[setup->ping_next] = static_cast<std::int32_t>(now - sent);
    setup->ping_next = (setup->ping_next + 1) % kPingSlots;
    const std::int32_t count = static_cast<std::int32_t>(setup->ping_count) + 1;
    setup->ping_count = static_cast<std::uint32_t>(count < kPingSlots ? count : kPingSlots);
    return setup->ping_count;
}

// Purpose: The connection quality shown for a player: 0..7 bars from the
// average ping.
std::uint32_t __fastcall DirkPlayer_PingBars(DirkPlayer* self, void*) {
    const DirkPlayer* const setup = Setup(reinterpret_cast<std::uintptr_t>(self));
    const std::int32_t count = static_cast<std::int32_t>(setup->ping_count);
    if (count <= 0) {
        return 0;
    }
    std::int32_t sum = 0;
    for (std::int32_t i = 0; i < count; ++i) {  // count <= 10 in the game; the original reads on past the ring
        sum += As<std::int32_t>(reinterpret_cast<std::uintptr_t>(setup->ping_times))[i];
    }
    const std::int32_t average = sum / count;
    std::uint32_t above = 0;
    while (above < 7 && average < kPingLimits[above]) {
        ++above;
    }
    return 7 - above;
}

using ThisFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using This1Fn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
S3RE_HOOK(0x0049ded0, CEventFile_SetHeaderValue, This1Fn, Original_CEventFile_SetHeaderValue,
          CEventFile_SetHeaderValue);
S3RE_HOOK(0x0049dda0, CEventFile_Close, ThisFn, Original_CEventFile_Close, CEventFile_Close);
S3RE_HOOK(0x0049ddf0, CEventFile_WriteEvent, This1Fn, Original_CEventFile_WriteEvent, CEventFile_WriteEvent);
S3RE_HOOK(0x0049de10, CEventFile_ReadEvent, ThisFn, Original_CEventFile_ReadEvent, CEventFile_ReadEvent);
S3RE_HOOK(0x0049fbb0, DirkPlayer_NetPlayer, decltype(&DirkPlayer_NetPlayer), Original_DirkPlayer_NetPlayer, DirkPlayer_NetPlayer);
S3RE_HOOK(0x0049f4c0, DirkPlayer_Byte60, decltype(&DirkPlayer_Byte60), Original_DirkPlayer_Byte60, DirkPlayer_Byte60);
S3RE_HOOK(0x0049f4e0, DirkPlayer_Value58, decltype(&DirkPlayer_Value58), Original_DirkPlayer_Value58, DirkPlayer_Value58);
S3RE_HOOK(0x0049f540, DirkPlayer_RequestedRace, decltype(&DirkPlayer_RequestedRace), Original_DirkPlayer_RequestedRace,
          DirkPlayer_RequestedRace);
S3RE_HOOK(0x0049f600, DirkPlayer_Flag54, decltype(&DirkPlayer_Flag54), Original_DirkPlayer_Flag54, DirkPlayer_Flag54);
S3RE_HOOK(0x0049f610, DirkPlayer_SetFlag54, decltype(&DirkPlayer_SetFlag54), Original_DirkPlayer_SetFlag54,
          DirkPlayer_SetFlag54);
S3RE_HOOK(0x0049f4f0, DirkPlayer_SetValue58, decltype(&DirkPlayer_SetValue58), Original_DirkPlayer_SetValue58,
          DirkPlayer_SetValue58);
S3RE_HOOK(0x0049f520, DirkPlayer_SetRace, decltype(&DirkPlayer_SetRace), Original_DirkPlayer_SetRace, DirkPlayer_SetRace);
S3RE_HOOK(0x0049fea0, DirkPlayer_RefreshSlots, decltype(&DirkPlayer_RefreshSlots), Original_DirkPlayer_RefreshSlots,
          DirkPlayer_RefreshSlots);
S3RE_HOOK(0x0049f550, DirkPlayer_SetRequestedRace, decltype(&DirkPlayer_SetRequestedRace), Original_DirkPlayer_SetRequestedRace,
          DirkPlayer_SetRequestedRace);
S3RE_HOOK(0x0049f5a0, DirkPlayer_RequestParty, decltype(&DirkPlayer_RequestParty), Original_DirkPlayer_RequestParty,
          DirkPlayer_RequestParty);
S3RE_HOOK(0x0049fae0, DirkPlayer_AddPing, decltype(&DirkPlayer_AddPing), Original_DirkPlayer_AddPing, DirkPlayer_AddPing);
S3RE_HOOK(0x0049fb20, DirkPlayer_PingBars, decltype(&DirkPlayer_PingBars), Original_DirkPlayer_PingBars, DirkPlayer_PingBars);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the object at kThis in a random buffer;
// the stream calls, SendSetup and the game-settings members recording stubs
// (their AL random through the effect); operator new / delete the game's
// (ReadEvent's block is compared by contents and freed). Compared: EAX, the
// calls, the whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kBufferArea = 0x2800;  // CEventFile's read buffer (0x400 bytes)

void NoSetup(test::Rng&, std::uint8_t*) {}

std::uint32_t g_fakeNow = 0;
std::uint32_t __stdcall FakeTimeGetTime() {
    return g_fakeNow;
}

// AL of the game-settings predicates random (bit 0 of the hash), others the hash.
std::uint32_t RandomPredicates(const kit::Call& call, const std::uint32_t*) {
    const std::uint32_t h = (call.callee * 2654435761u) ^ (call.self * 40503u) ^ (call.args[0] * 7u) ^ g_fakeNow;
    return h ^ (h >> 13);
}

struct Functions {
    ThisFn readEvent = &CEventFile_ReadEvent;
    ThisFn close = &CEventFile_Close;
    This1Fn addPing = reinterpret_cast<This1Fn>(&DirkPlayer_AddPing);
    ThisFn pingBars = reinterpret_cast<ThisFn>(&DirkPlayer_PingBars);
    This1Fn setRace = reinterpret_cast<This1Fn>(&DirkPlayer_SetRace);
    This1Fn requestParty = reinterpret_cast<This1Fn>(&DirkPlayer_RequestParty);
};

template <typename Fn, typename Call>
void Pair(test::Context& ctx, const char* name, int cases, void (*setup)(test::Rng&, std::uint8_t*), Fn original,
          Fn ours, Call call, std::uint32_t mask = 0xffffffffu, kit::Effect effect = nullptr) {
    kit::Compare(
        ctx, name, cases, setup, [&](std::uintptr_t base, test::Rng& r) { return call(original, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, mask, effect);
}

// ReadEvent's result: a packet block, compared by contents, then freed.
std::uint32_t g_readPacket[64];
std::uint32_t TakePacket(std::uint32_t packet) {
    std::memset(g_readPacket, 0xcd, sizeof(g_readPacket));
    if (packet == 0) {
        return 0;
    }
    const std::uint32_t size = reinterpret_cast<const std::uint8_t*>(packet)[2];
    std::memcpy(g_readPacket, reinterpret_cast<const void*>(packet), size);
    std::uint32_t hash = 0x12345;
    for (std::uint32_t i = 0; i < size; ++i) {
        hash = hash * 31 + reinterpret_cast<const std::uint8_t*>(packet)[i];
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(packet));
    return hash + size;
}

void ReadSetup(test::Rng& r, std::uint8_t* b) {
    kit::Link(b, kThis + 0x74, kBufferArea);
    const std::int32_t size = r.Range(0, 0x100);
    kit::Put(b, kThis + 0x78, static_cast<std::uint32_t>(size));
    // Positions at packet starts (multiples of 4), sometimes outside the data.
    const std::int32_t position = r.Chance(1, 8) ? r.Range(-2, size / 4 + 2) : r.Range(0, size / 4);
    kit::Put(b, kThis + 0x7c, static_cast<std::uint32_t>(position * 4));
    // Packet sizes 4..60 (below 4 the original copies "negative" bytes).
    for (std::size_t at = kBufferArea - 16 + 2; at < kBufferArea + 0x120; at += 4) {
        b[at] = static_cast<std::uint8_t>(r.Range(4, 60));
    }
}

void PingSetup(test::Rng& r, std::uint8_t* b) {
    kit::Put(b, kThis + 0x78, static_cast<std::uint32_t>(r.Chance(1, 6) ? r.Range(-2, 0) : r.Range(1, 10)));
    kit::Put(b, kThis + 0xa4, static_cast<std::uint32_t>(r.Range(0, 9)));
    for (int i = 0; i < 10; ++i) {
        const std::int32_t ping = r.Chance(1, 2) ? r.Range(200, 1800) : r.Range(-50, 3000);
        kit::Put(b, kThis + 0x7c + 4 * i, static_cast<std::uint32_t>(ping));
    }
}

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    const auto m0 = [](ThisFn fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis, nullptr); };
    const auto m1 = [](This1Fn fn, std::uintptr_t base, test::Rng& r) {
        return fn(base + kThis, nullptr, r.Chance(1, 3) ? r.Below(4) : r.Next32());
    };
    {
        kit::Stubs stubs;
        stubs.This<kStreamSeekp, 1>().This<kStreamWrite, 2>().This<kFileClose, 0>().Cdecl<msvc6::kOperatorDelete, 1>();
        Pair(ctx, "SetHeaderValue", cases, NoSetup, Original_CEventFile_SetHeaderValue,
             This1Fn{&CEventFile_SetHeaderValue}, m1);
        Pair(ctx, "Close", cases,
             [](test::Rng& r, std::uint8_t* b) { kit::Put(b, kThis + 0x68, r.Chance(1, 2) ? 1 : r.Below(3)); },
             Original_CEventFile_Close, f.close, m0);
        Pair(ctx, "WriteEvent", cases, NoSetup, Original_CEventFile_WriteEvent, This1Fn{&CEventFile_WriteEvent},
             [](This1Fn fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis, nullptr, base + 0x2000); });
    }
    {
        kit::Stubs stubs;
        stubs.Fast<kThrowOutOfMemory, 1>();
        std::uint32_t originalPacket[64];
        kit::Compare(
            ctx, "ReadEvent", cases, ReadSetup,
            [&](std::uintptr_t base, test::Rng&) {
                const std::uint32_t result = TakePacket(Original_CEventFile_ReadEvent(base + kThis, nullptr));
                std::memcpy(originalPacket, g_readPacket, sizeof(originalPacket));
                return result;
            },
            [&](std::uintptr_t base, test::Rng&) {
                const std::uint32_t result = TakePacket(f.readEvent(base + kThis, nullptr));
                S3RE_EXPECT_MEM_EQ(originalPacket, g_readPacket, sizeof(g_readPacket));
                return result;
            });
    }
    {
        kit::Stubs stubs;
        stubs.This<kSendSetup, 0>()
            .This<kIsMultiplayer, 0>()
            .This<kIsHost, 0>()
            .This<kRequestSlotInfos, 0>()
            .This<kRequestStamp, 0>()
            .This<kResolveTeamRequests, 0>()
            .This<kRefreshSlots, 0>()
            .This<kSetRace, 1>();
        Pair(ctx, "NetPlayer", cases, NoSetup, reinterpret_cast<ThisFn>(Original_DirkPlayer_NetPlayer), reinterpret_cast<ThisFn>(&DirkPlayer_NetPlayer),
             m0);
        Pair(ctx, "Byte60", cases, NoSetup, reinterpret_cast<ThisFn>(Original_DirkPlayer_Byte60), reinterpret_cast<ThisFn>(&DirkPlayer_Byte60), m0,
             0xff);
        Pair(ctx, "Value58", cases, NoSetup, reinterpret_cast<ThisFn>(Original_DirkPlayer_Value58), reinterpret_cast<ThisFn>(&DirkPlayer_Value58), m0);
        Pair(ctx, "RequestedRace", cases, NoSetup, reinterpret_cast<ThisFn>(Original_DirkPlayer_RequestedRace),
             reinterpret_cast<ThisFn>(&DirkPlayer_RequestedRace), m0);
        const auto typeSetup = [](test::Rng& r, std::uint8_t* b) {
            kit::Put(b, kThis + 0x5c, r.Chance(1, 2) ? 1 : r.Below(4));
            kit::Put(b, kThis + 0x58, r.Below(4));
            kit::Put(b, kThis + 0x64, r.Below(4));
            kit::Put(b, kThis + 0x6c, r.Chance(1, 3) ? 0xffffffffu : r.Below(4));
            kit::Put(b, kThis + 0x14, r.Below(4));
        };
        Pair(ctx, "Flag54", cases, typeSetup, reinterpret_cast<ThisFn>(Original_DirkPlayer_Flag54), reinterpret_cast<ThisFn>(&DirkPlayer_Flag54), m0);
        Pair(ctx, "SetFlag54", cases, typeSetup, reinterpret_cast<This1Fn>(Original_DirkPlayer_SetFlag54),
             reinterpret_cast<This1Fn>(&DirkPlayer_SetFlag54), m1);
        Pair(ctx, "SetValue58", cases, typeSetup, reinterpret_cast<This1Fn>(Original_DirkPlayer_SetValue58),
             reinterpret_cast<This1Fn>(&DirkPlayer_SetValue58), m1);
        Pair(ctx, "SetRace", cases, typeSetup, reinterpret_cast<This1Fn>(Original_DirkPlayer_SetRace), f.setRace, m1);
        Pair(ctx, "SetRequestedRace", cases, typeSetup, reinterpret_cast<This1Fn>(Original_DirkPlayer_SetRequestedRace),
             reinterpret_cast<This1Fn>(&DirkPlayer_SetRequestedRace), m1, 0xffffffffu, &RandomPredicates);
        Pair(ctx, "RefreshSlots", cases, NoSetup, reinterpret_cast<ThisFn>(Original_DirkPlayer_RefreshSlots),
             reinterpret_cast<ThisFn>(&DirkPlayer_RefreshSlots), m0, 0xffffffffu, &RandomPredicates);
        // The party request: EAX compared only when the party differs (else the caller's).
        const auto newParty = [](This1Fn fn, std::uintptr_t base, test::Rng& r) {
            const std::uint32_t party = *reinterpret_cast<const std::uint32_t*>(base + kThis + 0x14) + 1 + r.Below(3);
            return fn(base + kThis, nullptr, party);
        };
        const auto sameParty = [](This1Fn fn, std::uintptr_t base, test::Rng&) {
            return fn(base + kThis, nullptr, *reinterpret_cast<const std::uint32_t*>(base + kThis + 0x14));
        };
        Pair(ctx, "RequestParty", cases, typeSetup, reinterpret_cast<This1Fn>(Original_DirkPlayer_RequestParty), f.requestParty, newParty,
             0xffffffffu, &RandomPredicates);
        Pair(ctx, "RequestParty (same)", cases, typeSetup, reinterpret_cast<This1Fn>(Original_DirkPlayer_RequestParty), f.requestParty,
             sameParty, 0);
    }
    {
        const std::uint32_t fakeClock = reinterpret_cast<std::uint32_t>(&FakeTimeGetTime);
        test::PatchBytes(g_importTimeGetTime.address(), &fakeClock, 4);
        const auto ping = [](This1Fn fn, std::uintptr_t base, test::Rng& r) {
            g_fakeNow = r.Next32();
            return fn(base + kThis, nullptr, g_fakeNow - r.Below(3000));
        };
        Pair(ctx, "AddPing", cases, PingSetup, reinterpret_cast<This1Fn>(Original_DirkPlayer_AddPing), f.addPing, ping);
        test::UnpatchBytes(g_importTimeGetTime.address());
    }
    Pair(ctx, "PingBars", cases, PingSetup, reinterpret_cast<ThisFn>(Original_DirkPlayer_PingBars), f.pingBars, m0);
}

// Wrong: a packet that doesn't fit keeps the position.
std::uint32_t __fastcall WrongReadEvent(std::uintptr_t self, void* edx) {
    const std::int32_t position = As<EventFile>(self)->position;
    const std::uint32_t packet = CEventFile_ReadEvent(self, edx);
    if (packet == 0 && As<EventFile>(self)->position == As<EventFile>(self)->size) {
        As<EventFile>(self)->position = position + 4;
    }
    return packet;
}
// Wrong: the ring index wraps at 9.
std::uint32_t __fastcall WrongAddPing(std::uintptr_t self, void* edx, std::uint32_t sent) {
    const std::uint32_t result = DirkPlayer_AddPing(reinterpret_cast<DirkPlayer*>(self), edx, sent);
    if (Setup(self)->ping_next == 9) {
        Setup(self)->ping_next = 0;
    }
    return result;
}
// Wrong: one bar more for averages below 300 ms.
std::uint32_t __fastcall WrongPingBars(std::uintptr_t self, void* edx) {
    const std::uint32_t bars = DirkPlayer_PingBars(reinterpret_cast<DirkPlayer*>(self), edx);
    return bars == 0 && Setup(self)->ping_count != 0 ? 1 : bars;
}
// Wrong: the race request's -1 not checked.
std::uint32_t __fastcall WrongSetRace(std::uintptr_t self, void*, std::uint32_t race) {
    if (Setup(self)->race == race) {
        return race;
    }
    Setup(self)->race = race;
    return Call0(kRefreshSlots, self);
}
// Wrong: the stamp not cleared without a request.
std::uint32_t __fastcall WrongRequestParty(std::uintptr_t self, void* edx, std::uint32_t party) {
    const std::uint32_t stamp = Setup(self)->request74;
    const std::uint32_t result = DirkPlayer_RequestParty(reinterpret_cast<DirkPlayer*>(self), edx, party);
    if (Setup(self)->party70 == kNoRequest) {
        Setup(self)->request74 = stamp;
    }
    return result;
}
// Wrong: the read buffer not cleared.
std::uint32_t __fastcall WrongClose(std::uintptr_t self, void* edx) {
    const std::uint32_t buffer = As<EventFile>(self)->buffer;
    const std::uint32_t result = CEventFile_Close(self, edx);
    As<EventFile>(self)->buffer = buffer;
    return result;
}

}  // namespace

S3RE_TEST(NetPlayerSetup_MatchOriginal) {
    CompareAll(ctx, Functions{}, 300);
}

S3RE_TEST(NetPlayerSetup_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 6; ++k) {
        Functions wrong;
        switch (k) {
        case 0: wrong.readEvent = &WrongReadEvent; break;
        case 1: wrong.addPing = &WrongAddPing; break;
        case 2: wrong.pingBars = &WrongPingBars; break;
        case 3: wrong.setRace = &WrongSetRace; break;
        case 4: wrong.requestParty = &WrongRequestParty; break;
        default: wrong.close = &WrongClose; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 150);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
