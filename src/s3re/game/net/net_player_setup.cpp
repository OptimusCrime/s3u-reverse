// The event file of the -record / -play options (re/commands_lockstep.md) and the network members of a player's setup
// (Dirk\nethelp.cpp).

#include "game/framework/win32_errors.h"
#include "game/net/event_file_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/clock.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

using net::CEventFile;

constexpr std::uint32_t kWriteMode = 1;  // CEventFile +0x68
constexpr std::uint32_t kHeaderBytes = 8;
constexpr std::uint32_t kReadOutOfMemoryLine = 336;
constexpr std::uint32_t kLocalPlayerType = 1;  // Dirk::CPlayer::type
constexpr std::uint32_t kNoRequest = 0xffffffffu;
constexpr std::int32_t kPingSlots = 10;
constexpr std::int32_t kPingLimits[7] = {1600, 1200, 950, 750, 600, 450, 300};  // ms, worst first

using Member0 = std::uint32_t (*)(std::uintptr_t);

}  // namespace

// --- CEventFile

// Sets the value the event file's header ends with (the last step).
void net::CEventFile::SetHeaderValue(std::uint32_t value) { header[1] = value; }

// Closes the event file: a recording gets its final header, a replay's buffer is freed.
void net::CEventFile::Close() {
    CEventFile* const file = this;
    if (file->mode == kWriteMode) {
        file->stream.MoveTo(0);
        file->stream.Write(file->header, kHeaderBytes);
        file->stream.Close();
        return;
    }
    msvc6::GameOperatorDelete(file->buffer);
    file->buffer = nullptr;
}

// Appends one packet to the recording.
void net::CEventFile::WriteEvent(const std::uint8_t* packet) {
    stream.Write(packet, packet[2]);  // (its third byte is its size)
}

// Takes the next packet of a replay (a new block the caller frees), or null at the end.
std::uint8_t* net::CEventFile::ReadEvent() {
    CEventFile* const file = this;
    const std::int32_t start = file->position;
    if (start + 4 > file->size) {
        return nullptr;
    }
    std::uint32_t first;
    std::memcpy(&first, file->buffer + start, 4);
    file->position = start + 4;
    const std::uint32_t size = (first >> 16) & 0xff;  // the packet's byte 2
    auto* const packet = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(size));
    if (packet == nullptr) {
        Win32_ThrowOutOfMemory(texts::kLpMsg.c_str(), texts::kNetHelpSourceFile.c_str(), kReadOutOfMemoryLine);
    }
    std::memcpy(packet, &first, 4);
    const std::uint32_t position = static_cast<std::uint32_t>(file->position);
    const std::uint32_t rest = size - 4;
    if (position + rest > static_cast<std::uint32_t>(file->size)) {
        file->position = file->size;
        msvc6::GameOperatorDelete(packet);
        return nullptr;
    }
    const std::uint8_t* const source = file->buffer + position;
    for (std::uint32_t i = 0; i < rest; ++i) {
        packet[4 + i] = source[i];
    }
    file->position = static_cast<std::int32_t>(static_cast<std::uint32_t>(file->position) + rest);
    return packet;
}

// --- DirkPlayer

// The setup's network player object.
s3re::game::framework::CPlayer* DirkPlayer::NetPlayer() { return net_player; }

// A byte of the setup the launch dialog and the draw thread test.
std::uint32_t DirkPlayer::Byte60() { return byte60; }

// A value of the setup the launch dialog reads.
std::uint32_t DirkPlayer::Value58() { return value58; }

// The race the player asked for (-1: none).
std::uint32_t DirkPlayer::RequestedRace() { return race6c; }

// A flag of the local player; other players count as set.
std::uint32_t DirkPlayer::Flag54() {
    const DirkPlayer* const setup = this;
    return setup->type == kLocalPlayerType ? setup->flag54 : 1;
}

// Sets the flag and sends the setup to the others.
void DirkPlayer::SetFlag54(std::uint32_t flag) {
    flag54 = static_cast<std::uint8_t>(flag);
    SendSetup();
}

// Changes the value and sends the setup to the others.
void DirkPlayer::SetValue58(std::uint32_t value) {
    DirkPlayer* const setup = this;
    if (setup->value58 == value) {
        return;
    }
    setup->value58 = value;
    SendSetup();
}

// Changes the player's race (unless a race request blocks it) and asks for fresh slot infos in a network game.
void DirkPlayer::SetRace(std::uint32_t race) {
    DirkPlayer* const setup = this;
    if (setup->race == race || setup->race6c == kNoRequest) {
        return;
    }
    setup->race = race;
    RefreshSlots();
}

// In a network game, asks for fresh slot infos.
void DirkPlayer::RefreshSlots() {
    const std::uint32_t multiplayer = g_gameSettings->IsMultiplayer();
    if ((multiplayer & 0xff) == 0) {
        return;
    }
    g_gameSettings->RequestSlotInfos();
}

// Records the race the player asks for; the host applies it at once. Sends the setup to the others.
void DirkPlayer::SetRequestedRace(std::uint32_t race) {
    DirkPlayer* const setup = this;
    setup->race6c = race;
    if ((g_gameSettings->IsHost() & 0xff) != 0) {
        SetRace(setup->race6c);
    }
    SendSetup();
}

// Records the party (team) the player asks for, or drops the request when it is the current one; the host resolves the
// requests.
void DirkPlayer::RequestParty(std::uint32_t party) {
    DirkPlayer* const setup = this;
    if (party == setup->party) {
        setup->party70 = kNoRequest;
        setup->request74 = 0;
        return;
    }
    setup->request74 = g_gameSettings->NextRequestStamp();
    setup->party70 = party;
    if ((g_gameSettings->IsHost() & 0xff) != 0) {
        g_gameSettings->ResolveTeamRequests();
    }
    SendSetup();
}

// Records the round-trip time of a ping (sent at `sent`).
void DirkPlayer::AddPing(std::uint32_t sent) {
    DirkPlayer* const setup = this;
    const std::uint32_t now = Milliseconds();
    setup->ping_times[setup->ping_next] = static_cast<std::int32_t>(now - sent);
    setup->ping_next = (setup->ping_next + 1) % kPingSlots;
    const std::int32_t count = static_cast<std::int32_t>(setup->ping_count) + 1;
    setup->ping_count = static_cast<std::uint32_t>(count < kPingSlots ? count : kPingSlots);
}

// The connection quality shown for a player: 0..7 bars from the average ping.
std::uint32_t DirkPlayer::PingBars() {
    const DirkPlayer* const setup = this;
    const std::int32_t count = static_cast<std::int32_t>(setup->ping_count);
    if (count <= 0) {
        return 0;
    }
    const std::int32_t* const times = setup->ping_times;
    std::int32_t sum = 0;
    for (std::int32_t i = 0; i < count; ++i) {
        sum += times[i];
    }
    const std::int32_t average = sum / count;
    std::uint32_t above = 0;
    while (above < 7 && average < kPingLimits[above]) {
        ++above;
    }
    return 7 - above;
}

S3RE_METHOD(0x0049ded0, net::CEventFile::SetHeaderValue);
S3RE_METHOD(0x0049dda0, net::CEventFile::Close);
S3RE_METHOD(0x0049ddf0, net::CEventFile::WriteEvent);
S3RE_METHOD(0x0049de10, net::CEventFile::ReadEvent);
S3RE_METHOD(0x0049fbb0, DirkPlayer::NetPlayer);
S3RE_METHOD(0x0049f4c0, DirkPlayer::Byte60);

// Whether the setup is this computer's player.
std::uint8_t DirkPlayer::IsLocal() const { return is_local; }

// The stamp of the setup's pending request (0: none).
std::uint32_t DirkPlayer::GetRequestStamp() const { return request74; }
S3RE_METHOD(0x0049f4e0, DirkPlayer::Value58);
S3RE_METHOD(0x0049f540, DirkPlayer::RequestedRace);
S3RE_METHOD(0x0049f600, DirkPlayer::Flag54);
S3RE_METHOD(0x0049f610, DirkPlayer::SetFlag54);
S3RE_METHOD(0x0049f4f0, DirkPlayer::SetValue58);
S3RE_METHOD(0x0049f520, DirkPlayer::SetRace);
S3RE_METHOD(0x0049fea0, DirkPlayer::RefreshSlots);
S3RE_METHOD(0x0049f550, DirkPlayer::SetRequestedRace);
S3RE_METHOD(0x0049f5a0, DirkPlayer::RequestParty);
S3RE_METHOD(0x0049fae0, DirkPlayer::AddPing);
S3RE_METHOD(0x0049fb20, DirkPlayer::PingBars);

}  // namespace s3re::game
