// --desync-test <tick> (S3RE_DESYNC_TEST): what the game does when the
// players' worlds disagree. At the first step that ends with
// g_gameTick >= tick two SyncCheck commands (0xf4) with the same stamp and
// different checksums go to the logic thread's queue: ExecuteCommands logs
// and shows "DESYNC ..." for each part of the world, writes the part as
// text to d:\*.dmp (CGameData::DumpTableToFile 0x4ff6d0) and pauses the
// simulation. Nothing is written to drive D: --ftp-dir redirects those
// files into its folder (ftp_redirect.cpp), and without it this test does
// nothing. Once the simulation is paused each file's size and hash are
// logged ("desync-test:" lines, equal for the original and ours when the
// files are) and the simulation goes on.

#include "tooling/desync_test.h"

#include "game/enums/commands.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "log.h"
#include "system/environment_variables.h"
#include "tooling/ftp_redirect.h"
#include "tooling/spell_test.h"
#include "tooling/test_commands.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace s3re::tooling {

namespace {

constexpr std::size_t kSyncCheckBytes = 40;  // the payload's 34 bytes after 4, rounded up to dwords
constexpr std::uint32_t kStamp = 0x7fffff00;  // newer than any of the game's own
constexpr std::uint32_t kParts = 7;

std::uint32_t DesyncTestTick() {
    static const std::uint32_t value = [] {
        char text[32] = {};
        const std::uint32_t length = LauncherOption("S3RE_DESYNC_TEST", text, sizeof(text));
        return length > 0 && length < sizeof(text) ? static_cast<std::uint32_t>(std::strtoul(text, nullptr, 10)) : 0u;
    }();
    return value;
}

void PutBigEndian(std::uint8_t* at, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        at[i] = static_cast<std::uint8_t>(value >> (24 - 8 * i));
    }
}

void PushSyncCheck(game::CLogicThread* self, std::uint32_t firstChecksum) {
    alignas(4) std::uint8_t message[kSyncCheckBytes] = {};
    message[0] = game::Value(game::NetMessage::CommandRequest);
    message[1] = game::Value(game::CommandId::SyncCheck);
    message[2] = kSyncCheckBytes;
    std::uint8_t* const payload = message + 4;  // player 0, its number for the log 0
    for (std::uint32_t part = 0; part < kParts; ++part) {
        PutBigEndian(payload + 2 + 4 * part, firstChecksum + part);
    }
    PutBigEndian(payload + 30, kStamp);
    PushCommand(self, message, kSyncCheckBytes);
}

void LogDump(const char* name) {
    std::FILE* const file = std::fopen(RedirectedDump(name).c_str(), "rb");
    if (file == nullptr) {
        S3RE_LOG("desync-test: %s: not written", name);
        return;
    }
    std::uint64_t hash = 0xcbf29ce484222325ull;  // FNV-1a
    std::uint32_t size = 0;
    char block[4096];
    for (std::size_t n; (n = std::fread(block, 1, sizeof(block), file)) != 0;) {
        for (std::size_t i = 0; i < n; ++i) {
            hash = (hash ^ static_cast<std::uint8_t>(block[i])) * 0x100000001b3ull;
        }
        size += static_cast<std::uint32_t>(n);
    }
    std::fclose(file);
    S3RE_LOG("desync-test: %s: %u bytes, hash %016llx", name, size, static_cast<unsigned long long>(hash));
}

enum class State { Waiting, Sent, Done };
State g_state = State::Waiting;  // only touched by the logic thread

}  // namespace

void DesyncTestIfDue(game::CLogicThread* self) {
    if (g_state == State::Done || DesyncTestTick() == 0 || self->world == nullptr) {
        return;
    }
    if (g_state == State::Waiting) {
        if (game::g_gameTick < DesyncTestTick()) {
            return;
        }
        if (!RedirectsDumps()) {
            S3RE_LOG("desync-test: the dumps are not redirected (needs --ftp-dir and S3.EXE's own C runtime); nothing done");
            g_state = State::Done;
            return;
        }
        S3RE_LOG("desync-test: tick %u: two different checks", game::g_gameTick.get());
        PushSyncCheck(self, 1000);
        PushSyncCheck(self, 2000);
        g_state = State::Sent;
        return;
    }
    if (game::g_simulationPaused == 0) {
        return;
    }
    S3RE_LOG("desync-test: tick %u: paused", game::g_gameTick.get());
    for (const char* name : {"Worldump.dmp", "EconDump.dmp", "TradDump.dmp", "PlayDump.dmp", "PileDump.dmp",
                             "SettDump.dmp", "BuilDump.dmp"}) {
        LogDump(name);
    }
    game::g_simulationPaused = 0;
    g_state = State::Done;
}

}  // namespace s3re::tooling
