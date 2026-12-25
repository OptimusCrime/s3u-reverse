// s3re_launcher: starts the original S3.EXE with s3re.dll loaded into it.
//
// Usage: s3re_launcher [--game-dir <path>] [--test [filter]]
//                      [--trace-determinism] [--log-commands] [--seed <n>]
//                      [--record-commands <file>] [--replay-commands <file>]
//                      [--exit-after-ticks <n>] [--timeout <seconds>]
//                      [--dump-tick <n>] [--load-save <file>] [--fast]
//                      [--random-map <size>[,<symmetry>[,<field0c>]]]
//                      [--goods low|medium|high] [--computers <n>]
//                      [--race roman|egyptian|asian|amazon]
//                      [--skip-hooks <name>[,<name>...]]
//                      [--lobby-server <host:port>] [--lobby-logon <name>]
//                      [--lobby-password <text>] [--lobby-chat <text>] [--exit-after-seconds <n>]
//                      [--lan-host <name> | --lan-join <name> [--lan-address <ip>]]
//                      [--stay-active]
//                      [--windowed [--window-pos <x>,<y>] [--window-title <text>]]
//                      [-- <arguments passed to S3.EXE>]
//
// --trace-determinism writes the tick, RNG state and world hashes after each
// simulation step to determinism-<date>-<time>.tsv next to s3re.dll.
//
// --seed <n> replaces every seed of the simulation's random number generator
// with n (0..65535), so that two games can start from the same random state.
//
// --dump-tick <n>[,<n>...] (with --trace-determinism) also writes the hashed
// world memory at those ticks to <trace>-world-<n>.bin, for finding which
// bytes differ. --dump-headers appends the world header at every hashed
// tick to <trace>-headers.bin (about 40 MB per 3,000 ticks).
// --original runs the game with the original code: our reimplementations are
// not installed (tooling hooks are). Replay one recording with and without it
// and compare the traces to check our code on whole games.
//
// --host starts the game in s3re_host.exe (next to the launcher) instead of
// S3.EXE: S3.EXE's image is read as data and none of its code runs
// (docs/standalone_plan.md, stage 1). Not with --original or --test.
//
// --unverified also installs the reimplementations that have no verification
// evidence yet (S3RE_HOOK_UNVERIFIED, inventory status `reimplemented`). By
// default only verified ones are installed. Ignored with --original.
//
// --log-commands logs every command the simulation sends to the network
// layer (and, in network games, every command announced to CNetThread) to
// s3re.log.
//
// --record-commands <file> records every command with the step it belongs
// to; --replay-commands <file> replays such a recording instead of the live
// commands (see src/s3re/tooling/replay/command_log.h). A recording stores the game
// seed and map, and the replay uses them (an explicit --seed or -map must
// agree); version 1 recordings need --seed and -map. A recording (version 3
// and 4) of a --random-map game also stores the random map and the player
// setup (--goods, --computers, --race), and the replay starts that game.
// New recordings are text (version 4, src/common/recording_format.h; by
// convention NAME.s3rec in recordings/); commands are flushed to the file as
// they happen. docs/recording_a_game.md
// describes recording a whole game played by a person.
//
// --exit-after-ticks <n> ends the game once the game tick reaches n, through
// the game's normal shutdown (so `-record` files are completed).
// --give-up-at <tick> makes the local player demolish all of its military
// buildings at that game tick (src/s3re/tooling/give_up.cpp): the player
// loses and a network game ends the normal way. --finish-at <tick> finishes
// the game at that tick as the quit confirmation's "yes" does
// (CLogicThread::FinishGame; the menus then show the statistics).
// --spell-test <tick> gives every player with a castle mana and two priests
// at that game tick and has it cast each spell of its race
// (src/s3re/tooling/spell_test.cpp; tools/check_spells.py).
// --trade-test <tick> makes every player place a marketplace at that tick
// and, once it is built, set its trade route and orders with the commands
// of the trade pages (src/s3re/tooling/trade_test.cpp).
// --desync-test <tick> (needs --ftp-dir) lets two players' checksums disagree:
// the game's DESYNC messages and dumps (src/s3re/tooling/desync_test.cpp).
// --workshop-test <tick> makes every player build a war machine workshop and
// a shipyard and order, stop and finish their products; the ships are shot at
// until they sink (src/s3re/tooling/workshop_test.cpp).
// --tutorial-walk <ticks> ends a tutorial step the player has not reached
// within that many ticks with the game's own AdvanceTutorialStep, so every
// step's goal check runs (src/s3re/tooling/tutorial_walk.cpp).
// --ngo <minutes> starts a -map game with the "new game objectives" on
// (NewGame arguments 12 and 13, as the game setup's checkbox and time),
// --computer-race <race> gives every computer player of a -map or random-map
// game that race (src/s3re/tooling/random_map_start.cpp).
// --save-at <tick> --save-dir <folder> makes the game save itself at that
// tick through its own save code, into <folder> instead of the game's Save
// folder (src/s3re/tooling/save_at.cpp; tools/check_save_during_run.py).
// --timeout <seconds> kills the game if it is still running after that time
// (a safety net for unattended runs; exit code 1).
// --exit-after-seconds <n> ends the game n seconds after it started, exit
// code 0, for runs without game ticks (lobby runs). No clean shutdown: the
// DLL logs the call counts and terminates the process
// (src/s3re/tooling/exit_timer.cpp).
//
// --lobby-server <host:port> makes the game use exactly that lobby index
// server instead of the registry's list (HKLM\...\Siedler3\1.0\Index
// Server) or the default siedler3svr.bluebyte.de:3344; the registry and
// the hosts file are not touched. --lobby-logon <name> clicks through the
// menus to the internet lobby and logs on with that name (and
// --lobby-password <text>, default empty), as a player would
// (src/s3re/tooling/lobby_start.cpp). --lobby-chat <text> then goes on in
// the lobby: the zones page, the first zone, its first chat channel, and
// sends <text> there once. All of them work with --original as well.
// --lobby-script <file> (with --lobby-logon) then runs the file's lobby
// steps in the channel (chat lines and commands, the dialog's chat and
// private chat buttons, message box answers) and dumps the client's lobby
// state to s3re.log before each step (src/s3re/tooling/lobby_script.cpp).
// --lobby-host (with --lobby-logon) goes on to the first channel and
// clicks New Game there; the game setup, its map selection and the waiting
// room are then driven as with --lan-host (S3RE_LAN_ROLE=lobbyhost).
// --lobby-join joins the first game shown in that channel and goes on in
// the waiting room as --lan-join does (S3RE_LAN_ROLE=lobbyjoin).
// --ftp-dir <dir> keeps the lobby's FTP downloads (the lobby banner,
// patches) out of the game folder: <game>\Banner and <game>\Patches become
// <dir>\Banner and <dir>\Patches, and a downloaded patch is never
// registered, so the game never runs it (src/s3re/tooling/ftp_redirect.cpp).
// --lobby-patch (with --lobby-logon and --ftp-dir) answers the logon
// dialog's "download the update?" with yes and confirms the download
// dialog's report (tools/check_lobby.py --patch). Both also with --original.
// --lan-setup-teams (with --lan-host) clicks the game setup's team
// controls with real input before its OK (src/s3re/tooling/lan_start.cpp).
// --fault <kinds> makes system calls of the game fail so that its own error
// paths run (mci-open, dsound-create[:N], mm-timer[:DELAY]; message boxes
// are logged and answered OK; src/s3re/tooling/fault_inject.cpp).
// --focus-loss <tick>[,<ms>] (with --windowed): at that game tick the
// window gets WM_ACTIVATEAPP 0, <ms> (default 1500) later WM_ACTIVATEAPP 1,
// and then every DirectDraw surface and DirectSound buffer reports itself
// lost until the game restores it (src/s3re/tooling/windowed.cpp).
// --lobby-logon-plan <list> (with --lobby-logon) makes the comma-separated
// attempts reject-char, cancel, status-cancel, error, create on the logon
// dialog before the log-on (tools/check_lobby.py --logon-plan,
// src/s3re/tooling/lobby_start.cpp). --registry-guard refuses the game's
// registry writes (RegSetValueExA, RegDeleteKeyA, RegCreateKeyExA of a
// missing key; src/s3re/tooling/registry_guard.cpp). Both also with
// --original.
// --net-fixed-delay <steps> (network games, every instance): commands
// execute at the step they were issued at plus <steps> instead of a step
// that depends on network timing (src/s3re/tooling/net_schedule.cpp).
//
// --lan-host <name> / --lan-join <name> [--lan-address <ip>] (default
// 127.0.0.1) click through the menus into a DirectPlay TCP/IP LAN game:
// main menu -> LAN -> TCP/IP, then New Game and OK (host) or Search for
// games and Join Game (join) (src/s3re/tooling/lan_start.cpp; two
// instances: tools/check_multiplayer.py). Also with --original.
// --lan-computers <n> (host): team 0 of the game setup gets n computer
// players. --lan-humans <n> (host, 2..8): n human players in all (team 1
// gets the ones beyond the first guest), for games with more guests.
// --lan-clan (host): the game setup's clan button before OK: teams by clan.
// --lan-kick (host): kicks the guest from the waiting room and closes it with
// Cancel; no game starts (src/s3re/tooling/lan_start.cpp).
// --lan-warp (host, lobby games): in the waiting room, once, the warp
// button (CGameLaunchDialog::OnWarp: the game goes into its lobby option
// group).
// --lan-cells (host): in the waiting room, once, the Romans' race button and
// the close-slot and remove-player cells of an open slot, each twice (so
// the slot is open again). With --lan-join: the guest clicks its own team
// and chat cells and types a chat line there, with real input (window
// messages to the game window, src/s3re/tooling/input_inject.cpp).
// --lan-team-switch (guest): in the waiting room, before it is ready, the
// guest asks for another team (a click on the team cell of a row of
// another team) and, once the host moved it, for its own team again.
// --lan-open-slot (host): team 0 gets an open slot for that, closed once
// every player is ready.
//
// --stay-active keeps the menus running while the game is in the
// background (inactive): two fullscreen instances on one machine, only the
// one in front is active. The logic and network threads never pause on a
// deactivation; the menus' draw thread does, and this clears its "wait
// while inactive" flag (src/s3re/tooling/lan_start.cpp). Also with
// --original.
//
// --menu-script <name> clicks through the menus by a fixed script (menus,
// campaign, tutorial, load-save, single-player, game-end; --menu-save
// <name> picks the savegame of load-save, --menu-map <name> the map of
// single-player) and logs screen hashes of the menus at defined
// points (src/s3re/tooling/menu_script.cpp, tools/check_menus.py).
// --screen-dump <dir> also writes those screens as BMP files. Also with
// --original.
//
// --input-script <file> delivers scripted mouse and keyboard input as
// window messages to the game's own window procedure at given game ticks
// (sent from the logic thread before its step, so deterministic), and
// from then on drops real mouse and keyboard input to the game window
// (src/s3re/tooling/input_script.cpp, input_inject.cpp). Also with
// --original. Nothing is sent to the desktop.
//
// --windowed runs the game in a window instead of exclusive full screen
// (DirectDraw in normal cooperative mode, the primary surface emulated and
// shown with GDI; src/s3re/tooling/windowed.cpp), so two instances on one
// machine both keep their surfaces and stay active. --window-pos places the
// window's top left corner, --window-title names it. Tooling: also with
// --original, the simulation is not touched.
//
// --trace-skip-local-view leaves the local player's view out of the
// determinism trace's hashes (local player, fog of war, minimap image), so
// the traces of two instances of one multiplayer game can be compared
// (src/s3re/tooling/trace/determinism.cpp).
//
// Everything after `--` is passed to S3.EXE. The game's own options include
// -map <file> (startup map), -demo (skip the menus), -record / -play (record
// or play back the "movie" Siedler3.evt; -play duplicates computer-player
// commands, so use --replay-commands instead) and -help.
//
// --fast lets the simulation tick as fast as the logic thread can instead
// of every 64 ms (src/s3re/tooling/fast.cpp). Every tick runs the original
// code; only the idle steps between ticks are left out, and the draw thread
// draws fewer frames per tick. For unattended checks; not for playing or for
// recording with synthetic input (that input follows the wall clock).
//
// --load-save <file> starts the game directly from a savegame (no menus),
// through the game's own load code (see src/s3re/tooling/savegame_start.cpp).
// <file> is looked up as given, then in <game dir>\Save\. The launcher
// loads a copy (s3re-loaded.sav next to s3re.dll), so the game never opens
// the user's savegame itself. The RNG state comes from the savegame, so
// --seed has no effect; not combinable with -map or the command recorder.
//
// --random-map <size>[,<symmetry>[,<field0c>]] starts a game on a random map
// (the game's random map generator, CGameData 0x5166d0) without menus, the
// way the map dialog sets one up (see src/s3re/tooling/random_map_start.cpp).
// <size> is the map size (the dialog offers 384, 448, ...; 128..768,
// multiples of 64, are accepted), <symmetry> the symmetry bits 0..3 (bit 0
// diagonal mirror, bit 1 point mirror), <field0c> the second dialog value
// (not read by the generator or the simulation). The player setup comes
// from the -map file (default Map\MULTI\384-2-Lakes.map: you and one
// computer player) unless --computers is given. The map seed is --seed
// (which also replaces the generator's RNG seed); without --seed the
// launcher picks a random one and prints it. Not combinable with
// --load-save. With --random-map:
//   --goods low|medium|high   start goods (the free-game dialog's goods
//                             setting; default: the map's own, i.e. medium)
//   --computers <n>           n computer opponents, each in a party of its
//                             own, you alone in the first (1..19, at most
//                             the map's start positions minus one)
//   --race <race>             your race (roman, egyptian, asian, amazon);
//                             default random (drawn by the game)
// The same three options also work on a map file without --random-map
// (`-- -map Map\MULTI\M448-6-Coastal.map --race roman`): the map stays,
// the options are applied as above and stored in a recording (setup flags 2);
// --computers then replaces the file's player setup (at most its start
// positions minus one; the launcher can't check that).
// The game has no difficulty setting for computer players
// (re/game_setup.md).
//
// --skip-hooks <name>[,<name>...] leaves out these replacements (hook names as
// in "hooked <name>" lines of s3re.log), so the original code runs there:
// for finding which replacement makes a game diverge, or for letting the
// original call our replacements of its callees, which then get counted.
//
// --test runs the differential test suite inside S3.EXE instead of the game
// (optionally only tests whose name contains <filter>), prints the results
// and exits with status 0 only if every test passed.
//
// The game directory is taken from, in order: --game-dir, the S3RE_GAME_DIR
// environment variable, or the default baked in at configure time.

#define _CRT_RAND_S  // rand_s
#include <stdlib.h>

#include "common/recording_format.h"

#include <windows.h>
#include <bcrypt.h>
#include <detours.h>

#include <cstdio>
#include <cstring>
#include <cwctype>
#include <string>
#include <vector>

#include "launcher/game_build.h"
#include "s3re/host/reserve_range.h"

namespace {

using s3re::kExpectedExeSha256;  // launcher/game_build.h

constexpr const wchar_t* kExeName = L"S3.EXE";
constexpr const wchar_t* kDllName = L"s3re.dll";

std::wstring DirectoryOf(const std::wstring& path) {
    const size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? L"." : path.substr(0, slash);
}

std::wstring ModulePath(HMODULE module) {
    std::wstring buffer(MAX_PATH, L'\0');
    for (;;) {
        const DWORD length = GetModuleFileNameW(module, buffer.data(),
                                                static_cast<DWORD>(buffer.size()));
        if (length == 0) {
            return {};
        }
        if (length < buffer.size()) {
            buffer.resize(length);
            return buffer;
        }
        buffer.resize(buffer.size() * 2);
    }
}

std::wstring FullPath(const std::wstring& path) {
    wchar_t buffer[MAX_PATH];
    const DWORD length = GetFullPathNameW(path.c_str(), MAX_PATH, buffer, nullptr);
    return (length > 0 && length < MAX_PATH) ? std::wstring(buffer) : path;
}

// Resolves junctions and symbolic links (e.g. a git worktree's
// Settlers3Ultimate junction to the main checkout). Windows applies the
// compatibility settings for S3.EXE (needed for its display modes) by the
// executable's path, so the game must be started from its real location.
std::wstring FinalPath(const std::wstring& path) {
    HANDLE handle = CreateFileW(path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        return path;
    }
    wchar_t buffer[MAX_PATH * 2];
    const DWORD length = GetFinalPathNameByHandleW(handle, buffer, MAX_PATH * 2,
                                                   FILE_NAME_NORMALIZED);
    CloseHandle(handle);
    if (length == 0 || length >= MAX_PATH * 2) {
        return path;
    }
    std::wstring result(buffer, length);
    if (result.rfind(L"\\\\?\\UNC\\", 0) == 0) {
        result = L"\\\\" + result.substr(8);
    } else if (result.rfind(L"\\\\?\\", 0) == 0) {
        result = result.substr(4);
    }
    return result;
}

bool FileExists(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

// Returns the lowercase hex SHA-256 of a file, or an empty string on failure.
std::string Sha256File(const std::wstring& path) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                              OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return {};
    }

    std::string result;
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM,
                                                   nullptr, 0)) &&
        BCRYPT_SUCCESS(BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0))) {
        std::vector<unsigned char> chunk(1 << 20);
        DWORD read = 0;
        bool ok = true;
        while (ReadFile(file, chunk.data(), static_cast<DWORD>(chunk.size()), &read,
                        nullptr) &&
               read > 0) {
            if (!BCRYPT_SUCCESS(BCryptHashData(hash, chunk.data(), read, 0))) {
                ok = false;
                break;
            }
        }
        unsigned char digest[32];
        if (ok && BCRYPT_SUCCESS(BCryptFinishHash(hash, digest, sizeof(digest), 0))) {
            static const char kHex[] = "0123456789abcdef";
            for (unsigned char byte : digest) {
                result.push_back(kHex[byte >> 4]);
                result.push_back(kHex[byte & 0xF]);
            }
        }
    }
    if (hash != nullptr) {
        BCryptDestroyHash(hash);
    }
    if (algorithm != nullptr) {
        BCryptCloseAlgorithmProvider(algorithm, 0);
    }
    CloseHandle(file);
    return result;
}

std::wstring QuoteArgument(const std::wstring& argument) {
    if (!argument.empty() && argument.find_first_of(L" \t\"") == std::wstring::npos) {
        return argument;
    }
    std::wstring quoted = L"\"";
    size_t backslashes = 0;
    for (wchar_t c : argument) {
        if (c == L'\\') {
            ++backslashes;
            continue;
        }
        if (c == L'"') {
            quoted.append(backslashes * 2 + 1, L'\\');
        } else {
            quoted.append(backslashes, L'\\');
        }
        backslashes = 0;
        quoted.push_back(c);
    }
    quoted.append(backslashes * 2, L'\\');
    quoted.push_back(L'"');
    return quoted;
}

// Prints the test lines the DLL wrote to s3re.log.
void PrintTestResults(const std::wstring& logPath) {
    FILE* file = nullptr;
    if (_wfopen_s(&file, logPath.c_str(), L"rb") != 0 || file == nullptr) {
        fwprintf(stderr, L"s3re_launcher: could not read %s\n", logPath.c_str());
        return;
    }
    char line[2048];
    while (fgets(line, sizeof(line), file) != nullptr) {
        if (const char* tag = strstr(line, "[test]")) {
            fputs(tag, stdout);
        }
    }
    fclose(file);
}

int Fail(const wchar_t* format, const std::wstring& detail = {}) {
    fwprintf(stderr, L"s3re_launcher: ");
    fwprintf(stderr, format, detail.c_str());
    fwprintf(stderr, L"\n");
    return 1;
}

std::wstring Widen(const std::string& text) {
    if (text.empty()) {
        return std::wstring();
    }
    const int length = MultiByteToWideChar(CP_ACP, 0, text.data(), static_cast<int>(text.size()),
                                           nullptr, 0);
    std::wstring wide(length, L'\0');
    MultiByteToWideChar(CP_ACP, 0, text.data(), static_cast<int>(text.size()), &wide[0], length);
    return wide;
}

// Takes the game's seed and map from a recording (--replay-commands), so a
// replay always starts the game the commands were recorded in. An explicit
// --seed or -map must agree with the recording. Returns 0 or an exit code.
int ApplyRecording(const std::wstring& path, std::wstring& seed,
                   std::vector<std::wstring>& gameArgs, s3re::recording::GameSetup& setup) {
    FILE* file = nullptr;
    if (_wfopen_s(&file, path.c_str(), L"rb") != 0 || file == nullptr) {
        return Fail(L"cannot read %s", path);
    }
    s3re::recording::Recording recording;
    std::string error;
    const bool ok = s3re::recording::ReadRecording(file, recording, &error);
    fclose(file);
    if (!ok) {
        return Fail(L"not a valid command recording: %s", path + L" (" + Widen(error) + L")");
    }
    const s3re::recording::Header& header = recording.header;
    setup = header.setup;
    if (setup.IsRandomMap() && setup.mapSeed != header.seed) {
        return Fail(L"%s: the random map seed differs from the game seed; such a game "
                    L"can't be started again", path);
    }
    if (header.version == 1) {
        if (seed.empty()) {
            return Fail(L"%s is a version 1 recording without seed and map: give --seed and "
                        L"-map, or convert it with tools/command_log.py upgrade", path);
        }
        return 0;
    }
    if (header.seed > 0xFFFF) {
        if (seed.empty()) {
            return Fail(L"%s doesn't know its seed: give --seed", path);
        }
    } else if (seed.empty()) {
        seed = std::to_wstring(header.seed);
    } else if (wcstoul(seed.c_str(), nullptr, 0) != header.seed) {
        return Fail(L"--seed differs from the recording's seed %s",
                    std::to_wstring(header.seed));
    }
    const std::wstring map = Widen(header.map);
    for (std::size_t i = 0; i + 1 < gameArgs.size(); ++i) {
        if (_wcsicmp(gameArgs[i].c_str(), L"-map") == 0) {
            if (_wcsicmp(gameArgs[i + 1].c_str(), map.c_str()) != 0) {
                return Fail(L"-map differs from the recording's map %s", map);
            }
            return 0;
        }
    }
    if (!map.empty()) {
        gameArgs.push_back(L"-map");
        gameArgs.push_back(map);
    }
    return 0;
}

constexpr const wchar_t* kGoodsNames[] = {L"map", L"low", L"medium", L"high"};
constexpr const wchar_t* kRaceNames[] = {L"roman", L"egyptian", L"asian", L"amazon"};

const wchar_t* GoodsName(std::uint32_t goods) {
    return goods < 4 ? kGoodsNames[goods] : L"?";
}

const wchar_t* RaceName(std::uint32_t race) {
    return race < 4 ? kRaceNames[race] : L"random";
}

int ParseGameOptions(const std::wstring& goods, const std::wstring& computers,
                     const std::wstring& race, std::uint32_t mapSize,
                     s3re::recording::GameSetup& setup);

// Parses --random-map <size>[,<symmetry>[,<field0c>]] and the options that
// go with it into `setup` (mapSeed is filled in later). Returns 0 or an exit
// code.
int ParseGameSetup(const std::wstring& randomMap, const std::wstring& goods,
                   const std::wstring& computers, const std::wstring& race,
                   s3re::recording::GameSetup& setup) {
    if (randomMap.empty()) {
        // --goods/--race/--computers on the -map file's own map.
        setup.flags = s3re::recording::kSetupMapOptions;
        return ParseGameOptions(goods, computers, race, 0, setup);
    }
    unsigned long values[3] = {0, 0, 0};
    const wchar_t* cursor = randomMap.c_str();
    for (int count = 0;; ++count) {
        wchar_t* end = nullptr;
        values[count] = wcstoul(cursor, &end, 0);
        const bool more = *end == L',';
        if (end == cursor || (!more && *end != L'\0') || (more && count == 2)) {
            return Fail(L"--random-map expects <size>[,<symmetry>[,<field0c>]], got '%s'",
                        randomMap);
        }
        if (!more) {
            break;
        }
        cursor = end + 1;
    }
    if (values[0] < 128 || values[0] > 768 || values[0] % 64 != 0) {
        return Fail(L"--random-map: the size must be a multiple of 64 from 128 to 768, "
                    L"got '%s'", randomMap);
    }
    if (values[1] > 3) {
        return Fail(L"--random-map: the symmetry must be 0..3, got '%s'", randomMap);
    }
    setup.flags = s3re::recording::kSetupRandomMap;
    setup.size = values[0];
    setup.symmetry = values[1];
    setup.field0c = values[2];
    return ParseGameOptions(goods, computers, race, setup.size, setup);
}

// --goods, --race and --computers into `setup`. `mapSize` is the random map's
// size (its start positions limit --computers), or 0 for a -map file, whose
// own start positions the launcher doesn't read: at most 19 computers (the
// game's 20 players), and too many for the map is the user's mistake (the map
// file's player setup is then replaced by more parties than it has starts).
// Returns 0 or an exit code.
int ParseGameOptions(const std::wstring& goods, const std::wstring& computers,
                     const std::wstring& race, std::uint32_t mapSize,
                     s3re::recording::GameSetup& setup) {
    if (!goods.empty()) {
        setup.goods = 0;
        for (std::uint32_t i = 1; i < 4; ++i) {
            if (_wcsicmp(goods.c_str(), kGoodsNames[i]) == 0) {
                setup.goods = i;
            }
        }
        if (setup.goods == 0) {
            return Fail(L"--goods expects low, medium or high, got '%s'", goods);
        }
    }
    if (!race.empty()) {
        setup.race = s3re::recording::kRandomRace;
        for (std::uint32_t i = 0; i < 4; ++i) {
            if (_wcsicmp(race.c_str(), kRaceNames[i]) == 0) {
                setup.race = i;
            }
        }
        if (setup.race == s3re::recording::kRandomRace) {
            return Fail(L"--race expects roman, egyptian, asian or amazon, got '%s'", race);
        }
    }
    if (!computers.empty()) {
        // The map dialog's number of start positions (random_map_start.cpp).
        std::uint32_t positions = 20;
        if (mapSize != 0) {
            const std::uint32_t distance = mapSize - 32;
            positions = ((distance * distance) >> 14) + 1;
            positions = positions < 20 ? positions : 20;
        }
        wchar_t* end = nullptr;
        const unsigned long count = wcstoul(computers.c_str(), &end, 10);
        if (end == computers.c_str() || *end != L'\0' || count < 1 || count + 1 > positions) {
            return Fail(L"--computers expects 1 to %s computer players for this map size",
                        std::to_wstring(positions - 1));
        }
        setup.computers = count;
    }
    return 0;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    std::wstring gameDir;
    std::vector<std::wstring> gameArgs;
    bool testMode = false;
    bool traceDeterminism = false;
    bool logCommands = false;
    bool dumpHeaders = false;
    bool originalMode = false;
    bool hostMode = false;
    bool unverifiedMode = false;
    bool fastMode = false;
    bool stayActive = false;
    bool windowed = false;
    bool traceSkipLocalView = false;
    std::wstring windowPos;
    std::wstring windowTitle;
    std::wstring recordCommands;
    std::wstring replayCommands;
    std::wstring testFilter;
    std::wstring seed;
    std::wstring exitAfterTicks;
    std::wstring giveUpAt;
    std::wstring spellTest;
    std::wstring tutorialWalk;  // --tutorial-walk
    std::wstring tradeTest;     // --trade-test
    std::wstring desyncTest;    // --desync-test
    std::wstring workshopTest;  // --workshop-test
    std::wstring ngo;           // --ngo
    std::wstring computerRace;  // --computer-race
    std::wstring menuMission;   // --menu-mission
    std::wstring saveAt;
    std::wstring saveDir;
    std::wstring dumpTick;
    std::wstring loadSave;
    std::wstring randomMap;
    std::wstring skipHooks;
    std::wstring goods;
    std::wstring computers;
    std::wstring race;
    std::wstring lobbyServer;
    std::wstring lobbyLogon;
    std::wstring lobbyPassword;
    std::wstring lobbyChat;
    std::wstring lobbyScript;
    std::wstring inputScript;  // --input-script
    std::wstring menuScript;  // --menu-script
    std::wstring finishAt;    // --finish-at
    std::wstring menuSave;    // --menu-save
    std::wstring menuMap;     // --menu-map
    bool lanCells = false;    // --lan-cells
    bool lanTeamSwitch = false;  // --lan-team-switch (guest)
    bool lanOpenSlot = false;    // --lan-open-slot (host)
    bool lanWarp = false;     // --lan-warp
    bool lanKick = false;     // --lan-kick
    bool lanClan = false;     // --lan-clan
    bool registryGuard = false;  // --registry-guard
    std::wstring lobbyLogonPlan;  // --lobby-logon-plan
    std::wstring screenDump;  // --screen-dump
    bool lobbyHost = false;
    bool lobbyJoin = false;
    bool lobbyPatch = false;  // --lobby-patch
    std::wstring ftpDir;      // --ftp-dir
    std::wstring fault;       // --fault
    bool lanSetupTeams = false;  // --lan-setup-teams
    std::wstring focusLoss;   // --focus-loss
    std::wstring netFixedDelay;
    std::wstring lanRole;
    std::wstring lanName;
    std::wstring lanAddress;
    std::wstring lanComputers;
    std::wstring lanHumans;
    std::wstring exitAfterSeconds;
    DWORD timeoutMs = INFINITE;

    for (int i = 1; i < argc; ++i) {
        const std::wstring arg = argv[i];
        if (arg == L"--game-dir" && i + 1 < argc) {
            gameDir = argv[++i];
        } else if (arg == L"--test") {
            testMode = true;
            if (i + 1 < argc && argv[i + 1][0] != L'-') {
                testFilter = argv[++i];
            }
        } else if (arg == L"--trace-determinism") {
            traceDeterminism = true;
        } else if (arg == L"--record-commands" && i + 1 < argc) {
            recordCommands = FullPath(argv[++i]);
        } else if (arg == L"--replay-commands" && i + 1 < argc) {
            replayCommands = FullPath(argv[++i]);
            if (!FileExists(replayCommands)) {
                return Fail(L"command recording not found: %s", replayCommands);
            }
        } else if (arg == L"--original") {
            originalMode = true;
        } else if (arg == L"--host") {
            hostMode = true;
        } else if (arg == L"--fast") {
            fastMode = true;
        } else if (arg == L"--stay-active") {
            stayActive = true;
        } else if (arg == L"--windowed") {
            windowed = true;
        } else if (arg == L"--trace-skip-local-view") {
            traceSkipLocalView = true;
        } else if (arg == L"--window-pos" && i + 1 < argc) {
            windowPos = argv[++i];
        } else if (arg == L"--window-title" && i + 1 < argc) {
            windowTitle = argv[++i];
        } else if (arg == L"--unverified") {
            unverifiedMode = true;
        } else if (arg == L"--dump-headers") {
            dumpHeaders = true;
        } else if (arg == L"--log-commands") {
            logCommands = true;
        } else if (arg == L"--give-up-at" && i + 1 < argc) {
            giveUpAt = argv[++i];
            if (wcstoul(giveUpAt.c_str(), nullptr, 10) == 0) {
                return Fail(L"--give-up-at expects a positive tick, got '%s'", giveUpAt);
            }
        } else if (arg == L"--finish-at" && i + 1 < argc) {
            finishAt = argv[++i];
            if (wcstoul(finishAt.c_str(), nullptr, 10) == 0) {
                return Fail(L"--finish-at expects a positive tick, got '%s'", finishAt);
            }
        } else if (arg == L"--spell-test" && i + 1 < argc) {
            spellTest = argv[++i];
            if (wcstoul(spellTest.c_str(), nullptr, 10) == 0) {
                return Fail(L"--spell-test expects a positive tick, got '%s'", spellTest);
            }
        } else if (arg == L"--save-at" && i + 1 < argc) {
            saveAt = argv[++i];
            if (wcstoul(saveAt.c_str(), nullptr, 10) == 0) {
                return Fail(L"--save-at expects a positive tick, got '%s'", saveAt);
            }
        } else if (arg == L"--save-dir" && i + 1 < argc) {
            saveDir = argv[++i];
        } else if (arg == L"--exit-after-ticks" && i + 1 < argc) {
            exitAfterTicks = argv[++i];
            if (wcstoul(exitAfterTicks.c_str(), nullptr, 10) == 0) {
                return Fail(L"--exit-after-ticks expects a positive number, got '%s'",
                            exitAfterTicks);
            }
        } else if (arg == L"--exit-after-seconds" && i + 1 < argc) {
            exitAfterSeconds = argv[++i];
            const unsigned long seconds = wcstoul(exitAfterSeconds.c_str(), nullptr, 10);
            if (seconds == 0 || seconds > 24 * 3600) {
                return Fail(L"--exit-after-seconds expects a number of seconds, got '%s'",
                            exitAfterSeconds);
            }
        } else if (arg == L"--lobby-server" && i + 1 < argc) {
            lobbyServer = argv[++i];
            const std::size_t colon = lobbyServer.rfind(L':');
            const unsigned long port =
                colon == std::wstring::npos ? 0 : wcstoul(lobbyServer.c_str() + colon + 1, nullptr, 10);
            if (colon == 0 || colon == std::wstring::npos || port == 0 || port > 65535 ||
                lobbyServer.size() > 200) {
                return Fail(L"--lobby-server expects <host>:<port>, got '%s'", lobbyServer);
            }
        } else if (arg == L"--lobby-logon" && i + 1 < argc) {
            lobbyLogon = argv[++i];
            if (lobbyLogon.size() > 32) {  // the logon dialog's edits take 32 characters
                return Fail(L"--lobby-logon: at most 32 characters, got '%s'", lobbyLogon);
            }
        } else if (arg == L"--lobby-password" && i + 1 < argc) {
            lobbyPassword = argv[++i];
            if (lobbyPassword.size() > 32) {
                return Fail(L"--lobby-password: at most 32 characters");
            }
        } else if (arg == L"--lobby-chat" && i + 1 < argc) {
            lobbyChat = argv[++i];
            if (lobbyChat.empty() || lobbyChat.size() > 100) {
                return Fail(L"--lobby-chat: 1 to 100 characters, got '%s'", lobbyChat);
            }
        } else if (arg == L"--input-script" && i + 1 < argc) {
            inputScript = FullPath(argv[++i]);
            if (GetFileAttributesW(inputScript.c_str()) == INVALID_FILE_ATTRIBUTES) {
                return Fail(L"--input-script: no file '%s'", inputScript);
            }
        } else if (arg == L"--lobby-script" && i + 1 < argc) {
            lobbyScript = FullPath(argv[++i]);
            if (GetFileAttributesW(lobbyScript.c_str()) == INVALID_FILE_ATTRIBUTES) {
                return Fail(L"--lobby-script: no file '%s'", lobbyScript);
            }
        } else if (arg == L"--menu-script" && i + 1 < argc) {
            menuScript = argv[++i];
        } else if (arg == L"--menu-mission" && i + 1 < argc) {
            menuMission = argv[++i];
            const unsigned long mission = wcstoul(menuMission.c_str(), nullptr, 10);
            if (mission < 1 || mission > 72) {
                return Fail(L"--menu-mission expects a campaign mission 1..72, got '%s'", menuMission);
            }
        } else if (arg == L"--trade-test" && i + 1 < argc) {
            tradeTest = argv[++i];
            if (wcstoul(tradeTest.c_str(), nullptr, 10) == 0) {
                return Fail(L"--trade-test expects a positive tick, got '%s'", tradeTest);
            }
        } else if (arg == L"--desync-test" && i + 1 < argc) {
            desyncTest = argv[++i];
            if (wcstoul(desyncTest.c_str(), nullptr, 10) == 0) {
                return Fail(L"--desync-test expects a positive tick, got '%s'", desyncTest);
            }
        } else if (arg == L"--workshop-test" && i + 1 < argc) {
            workshopTest = argv[++i];
            if (wcstoul(workshopTest.c_str(), nullptr, 10) == 0) {
                return Fail(L"--workshop-test expects a positive tick, got '%s'", workshopTest);
            }
        } else if (arg == L"--tutorial-walk" && i + 1 < argc) {
            tutorialWalk = argv[++i];
            if (wcstoul(tutorialWalk.c_str(), nullptr, 10) == 0) {
                return Fail(L"--tutorial-walk expects a positive number of ticks, got '%s'", tutorialWalk);
            }
        } else if (arg == L"--ngo" && i + 1 < argc) {
            ngo = argv[++i];
            const unsigned long minutes = wcstoul(ngo.c_str(), nullptr, 10);
            if (minutes == 0 || minutes > 1000) {
                return Fail(L"--ngo expects minutes 1..1000, got '%s'", ngo);
            }
        } else if (arg == L"--computer-race" && i + 1 < argc) {
            computerRace = argv[++i];
            bool known = false;
            for (std::uint32_t r = 0; r < 4; ++r) {
                if (_wcsicmp(computerRace.c_str(), kRaceNames[r]) == 0) {
                    computerRace = std::to_wstring(r);
                    known = true;
                }
            }
            if (!known) {
                return Fail(L"--computer-race expects roman, egyptian, asian or amazon, got '%s'", computerRace);
            }
        } else if (arg == L"--menu-map" && i + 1 < argc) {
            menuMap = argv[++i];
        } else if (arg == L"--menu-save" && i + 1 < argc) {
            menuSave = argv[++i];
        } else if (arg == L"--screen-dump" && i + 1 < argc) {
            screenDump = FullPath(argv[++i]);
        } else if (arg == L"--lobby-host") {
            lobbyHost = true;
        } else if (arg == L"--lobby-join") {
            lobbyJoin = true;
        } else if (arg == L"--lobby-patch") {
            lobbyPatch = true;
        } else if (arg == L"--lobby-logon-plan" && i + 1 < argc) {
            lobbyLogonPlan = argv[++i];
        } else if (arg == L"--registry-guard") {
            registryGuard = true;
        } else if (arg == L"--lan-clan") {
            lanClan = true;
        } else if (arg == L"--lan-kick") {
            lanKick = true;
        } else if (arg == L"--lan-warp") {
            lanWarp = true;
        } else if (arg == L"--ftp-dir" && i + 1 < argc) {
            ftpDir = FullPath(argv[++i]);
            if (GetFileAttributesW(ftpDir.c_str()) == INVALID_FILE_ATTRIBUTES) {
                return Fail(L"--ftp-dir: no folder '%s'", ftpDir);
            }
        } else if (arg == L"--lan-setup-teams") {
            lanSetupTeams = true;
        } else if (arg == L"--fault" && i + 1 < argc) {
            fault = argv[++i];
        } else if (arg == L"--focus-loss" && i + 1 < argc) {
            focusLoss = argv[++i];
        } else if (arg == L"--net-fixed-delay" && i + 1 < argc) {
            netFixedDelay = argv[++i];
            const int value = _wtoi(netFixedDelay.c_str());
            if (value < 1 || value > 1000) {
                return Fail(L"--net-fixed-delay: 1 to 1000 steps, got '%s'", netFixedDelay);
            }
        } else if ((arg == L"--lan-host" || arg == L"--lan-join") && i + 1 < argc) {
            lanRole = arg == L"--lan-host" ? L"host" : L"join";
            lanName = argv[++i];
            if (lanName.empty() || lanName.size() > 32) {  // the name edit takes 32 characters
                return Fail(L"--lan-host / --lan-join: 1 to 32 characters, got '%s'", lanName);
            }
        } else if (arg == L"--lan-cells") {
            lanCells = true;
        } else if (arg == L"--lan-team-switch") {
            lanTeamSwitch = true;
        } else if (arg == L"--lan-open-slot") {
            lanOpenSlot = true;
        } else if (arg == L"--lan-address" && i + 1 < argc) {
            lanAddress = argv[++i];
            if (lanAddress.empty() || lanAddress.size() > 100) {
                return Fail(L"--lan-address: 1 to 100 characters, got '%s'", lanAddress);
            }
        } else if (arg == L"--lan-computers" && i + 1 < argc) {
            lanComputers = argv[++i];
            if (lanComputers.size() != 1 || lanComputers[0] < L'1' || lanComputers[0] > L'9') {
                return Fail(L"--lan-computers: 1 to 9, got '%s'", lanComputers);
            }
        } else if (arg == L"--lan-humans" && i + 1 < argc) {
            lanHumans = argv[++i];
            if (lanHumans.size() != 1 || lanHumans[0] < L'2' || lanHumans[0] > L'8') {
                return Fail(L"--lan-humans: 2 to 8, got '%s'", lanHumans);
            }
        } else if (arg == L"--load-save" && i + 1 < argc) {
            loadSave = argv[++i];
        } else if (arg == L"--skip-hooks" && i + 1 < argc) {
            skipHooks = argv[++i];
        } else if (arg == L"--random-map" && i + 1 < argc) {
            randomMap = argv[++i];
        } else if (arg == L"--goods" && i + 1 < argc) {
            goods = argv[++i];
        } else if ((arg == L"--computers" || arg == L"--ai") && i + 1 < argc) {
            computers = argv[++i];
        } else if (arg == L"--race" && i + 1 < argc) {
            race = argv[++i];
        } else if (arg == L"--dump-tick" && i + 1 < argc) {
            dumpTick = argv[++i];
        } else if (arg == L"--timeout" && i + 1 < argc) {
            const unsigned long seconds = wcstoul(argv[++i], nullptr, 10);
            if (seconds == 0 || seconds > 24 * 3600) {
                return Fail(L"--timeout expects a number of seconds, got '%s'", argv[i]);
            }
            timeoutMs = seconds * 1000;
        } else if (arg == L"--seed" && i + 1 < argc) {
            seed = argv[++i];
            wchar_t* end = nullptr;
            const unsigned long value = wcstoul(seed.c_str(), &end, 0);
            if (end == seed.c_str() || *end != L'\0' || value > 0xFFFF) {
                return Fail(L"--seed expects a number from 0 to 65535, got '%s'", seed);
            }
        } else if (arg == L"--") {
            for (++i; i < argc; ++i) {
                gameArgs.emplace_back(argv[i]);
            }
        } else if (arg == L"--help" || arg == L"-h") {
            wprintf(L"Usage: s3re_launcher [--game-dir <path>] [--test [filter]] "
                    L"[--trace-determinism] [--log-commands] [--record-commands <file>] "
                    L"[--replay-commands <file>] [--seed <n>] [--exit-after-ticks <n>] [--give-up-at <tick>] [--finish-at <tick>] [--spell-test <tick>] [--trade-test <tick>] [--workshop-test <tick>] [--desync-test <tick>] [--tutorial-walk <ticks>] [--ngo <minutes>] [--computer-race <race>] [--save-at <tick> --save-dir <folder>] "
                    L"[--timeout <seconds>] [--dump-tick <n>] [--dump-headers] [--load-save <file>] [--random-map <size>[,<symmetry>[,<field0c>]]] [--goods low|medium|high] [--computers <n>] [--race roman|egyptian|asian|amazon] [--skip-hooks <names>] [--lobby-server <host:port>] [--lobby-logon <name>] [--lobby-password <text>] [--lobby-chat <text>] [--lobby-script <file>] [--lobby-host | --lobby-join] [--lobby-patch] [--lobby-logon-plan <list>] [--registry-guard] [--ftp-dir <dir>] [--fault <kinds>] [--focus-loss <tick>[,<ms>]] [--net-fixed-delay <steps>] [--lan-host <name> [--lan-computers <n>] [--lan-humans <n>] [--lan-cells] [--lan-setup-teams] [--lan-warp] [--lan-kick] [--lan-clan] [--lan-open-slot] | --lan-join <name> [--lan-address <ip>] [--lan-cells] [--lan-team-switch]] [--stay-active] [--windowed [--window-pos <x>,<y>] [--window-title <text>]] [--trace-skip-local-view] [--exit-after-seconds <n>] [--menu-script menus|campaign|mission|tutorial|load-save|single-player|input-single-player|leftovers|game-end [--menu-save <name>] [--menu-map <name>] [--menu-mission <n>]] [--screen-dump <dir>] [--input-script <file>] [--fast] [--original] [--host] [--unverified] [-- <S3.EXE arguments>]\n");
            return 0;
        } else {
            return Fail(L"unknown argument '%s' (try --help)", arg);
        }
    }

    // The game setup of a --random-map game (recording version 3).
    s3re::recording::GameSetup setup;
    if (!replayCommands.empty()) {
        if (!randomMap.empty() || !goods.empty() || !computers.empty() || !race.empty()) {
            return Fail(L"--random-map, --goods, --computers and --race come from the "
                        L"recording when replaying%s");
        }
        if (const int error = ApplyRecording(replayCommands, seed, gameArgs, setup)) {
            return error;
        }
    } else if (!randomMap.empty() || !goods.empty() || !computers.empty() || !race.empty()) {
        if (randomMap.empty()) {
            bool hasMap = false;
            for (const std::wstring& arg : gameArgs) {
                hasMap = hasMap || _wcsicmp(arg.c_str(), L"-map") == 0;
            }
            if (!hasMap) {
                return Fail(L"--goods, --computers and --race need --random-map or "
                            L"-- -map <file>%s");
            }
        }
        if (const int error = ParseGameSetup(randomMap, goods, computers, race, setup)) {
            return error;
        }
    }
    if (setup.IsRandomMap() && seed.empty()) {
        // The random map is generated from the seed, and a recording can only
        // restart the game if map seed and game seed agree: pick one.
        unsigned int random = 0;
        rand_s(&random);
        seed = std::to_wstring(random % 0xFFFF + 1);
        wprintf(L"No --seed given: using seed %s\n", seed.c_str());
    }

    if (gameDir.empty()) {
        wchar_t fromEnv[MAX_PATH];
        const DWORD length = GetEnvironmentVariableW(L"S3RE_GAME_DIR", fromEnv, MAX_PATH);
        gameDir = (length > 0 && length < MAX_PATH) ? fromEnv : S3RE_DEFAULT_GAME_DIR;
    }
    gameDir = FinalPath(gameDir);

    const std::wstring exePath = gameDir + L"\\" + kExeName;
    const std::wstring dllPath = DirectoryOf(ModulePath(nullptr)) + L"\\" + kDllName;

    std::wstring loadSaveCopy;
    if (!loadSave.empty()) {
        if (!recordCommands.empty() || !replayCommands.empty()) {
            return Fail(L"--load-save can't be combined with --record-commands or "
                        L"--replay-commands%s");
        }
        for (const std::wstring& arg : gameArgs) {
            if (_wcsicmp(arg.c_str(), L"-map") == 0) {
                return Fail(L"--load-save can't be combined with -map%s");
            }
        }
        std::wstring source = FullPath(loadSave);
        if (!FileExists(source)) {
            source = FullPath(gameDir + L"\\Save\\" + loadSave);
        }
        if (!FileExists(source)) {
            return Fail(L"savegame not found: %s", loadSave);
        }
        // Load a copy: the game keeps the file open while it runs and could
        // write to its own savegames; the user's files stay untouched.
        loadSaveCopy = DirectoryOf(dllPath) + L"\\s3re-loaded.sav";
        if (!CopyFileW(source.c_str(), loadSaveCopy.c_str(), FALSE)) {
            return Fail(L"could not copy the savegame to %s", loadSaveCopy);
        }
        SetFileAttributesW(loadSaveCopy.c_str(), FILE_ATTRIBUTE_NORMAL);
        wprintf(L"Loading savegame %s (copy: %s)\n", source.c_str(), loadSaveCopy.c_str());
        // -map makes the menu thread start a game at once; the DLL loads the
        // savegame at that point instead of the map.
        gameArgs.push_back(L"-map");
        gameArgs.push_back(loadSaveCopy);
    }

    std::wstring randomMapParams;
    if (setup.IsMapOptions()) {
        if (!loadSave.empty()) {
            return Fail(L"--goods, --computers and --race can't be combined with --load-save%s");
        }
        // "size,symmetry,field0c,seed,goods,race,computers,flags" (random_map_start.cpp).
        randomMapParams = L"0,0,0,0," + std::to_wstring(setup.goods) + L"," +
                          std::to_wstring(setup.race) + L"," +
                          std::to_wstring(setup.computers) + L"," +
                          std::to_wstring(setup.flags);
        wprintf(L"Map file options: start goods %s, your race %s, %s\n",
                GoodsName(setup.goods), RaceName(setup.race),
                setup.computers == 0
                    ? L"players from the -map file"
                    : (std::to_wstring(setup.computers) + L" computer opponent(s)").c_str());
    }
    if (setup.IsRandomMap()) {
        if (!loadSave.empty()) {
            return Fail(L"--random-map can't be combined with --load-save%s");
        }
        setup.mapSeed = wcstoul(seed.c_str(), nullptr, 0);
        randomMapParams = std::to_wstring(setup.size) + L"," + std::to_wstring(setup.symmetry) +
                          L"," + std::to_wstring(setup.field0c) + L"," +
                          std::to_wstring(setup.mapSeed) + L"," + std::to_wstring(setup.goods) +
                          L"," + std::to_wstring(setup.race) + L"," +
                          std::to_wstring(setup.computers) + L"," +
                          std::to_wstring(setup.flags);
        bool hasMap = false;
        for (const std::wstring& arg : gameArgs) {
            hasMap = hasMap || _wcsicmp(arg.c_str(), L"-map") == 0;
        }
        if (!hasMap) {
            // The player setup comes from this file; the landscape doesn't.
            gameArgs.push_back(L"-map");
            gameArgs.push_back(L"Map\\MULTI\\384-2-Lakes.map");
        }
        wprintf(L"Random map: size %u, symmetry %u, field0c %u, seed %u; start goods %s, "
                L"your race %s, %s\n",
                setup.size, setup.symmetry, setup.field0c, setup.mapSeed,
                GoodsName(setup.goods), RaceName(setup.race),
                setup.computers == 0
                    ? L"players from the -map file"
                    : (std::to_wstring(setup.computers) + L" computer opponent(s)").c_str());
    }

    if (!FileExists(exePath)) {
        return Fail(L"game executable not found: %s", exePath);
    }
    if (!FileExists(dllPath) && !(hostMode && FileExists(DirectoryOf(dllPath) + L"\\s3re.exe"))) {
        return Fail(L"hook DLL not found next to the launcher: %s", dllPath);
    }

    const std::string actualHash = Sha256File(exePath);
    if (actualHash != kExpectedExeSha256) {
        fwprintf(stderr, L"s3re_launcher: %s is not the expected build.\n", exePath.c_str());
        fwprintf(stderr, L"  expected SHA-256: %hs\n", kExpectedExeSha256);
        fwprintf(stderr, L"  actual SHA-256:   %hs\n",
                 actualHash.empty() ? "(could not read file)" : actualHash.c_str());
        return 1;
    }

    // Detours takes the DLL path as an ANSI string.
    char dllPathAnsi[MAX_PATH * 2];
    if (WideCharToMultiByte(CP_ACP, 0, dllPath.c_str(), -1, dllPathAnsi,
                            sizeof(dllPathAnsi), nullptr, nullptr) == 0) {
        return Fail(L"DLL path cannot be represented in the ANSI code page: %s", dllPath);
    }

    std::wstring commandLine = QuoteArgument(exePath);
    for (const std::wstring& arg : gameArgs) {
        commandLine += L" " + QuoteArgument(arg);
    }

    // The game process inherits these; the DLL reads them.
    SetEnvironmentVariableW(L"S3RE_MODE", testMode ? L"test" : nullptr);
    SetEnvironmentVariableW(L"S3RE_TEST_FILTER", testFilter.empty() ? nullptr
                                                                    : testFilter.c_str());
    SetEnvironmentVariableW(L"S3RE_TRACE", traceDeterminism ? L"determinism" : nullptr);
    SetEnvironmentVariableW(L"S3RE_LOG_COMMANDS", logCommands ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_DUMP_HEADERS", dumpHeaders ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_ORIGINAL", originalMode ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_UNVERIFIED", unverifiedMode ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_FAST", fastMode ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_STAY_ACTIVE", stayActive ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_WINDOWED", windowed ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_TRACE_LOCAL_VIEW", traceSkipLocalView ? L"skip" : nullptr);
    SetEnvironmentVariableW(L"S3RE_WINDOW_POS", windowPos.empty() ? nullptr : windowPos.c_str());
    SetEnvironmentVariableW(L"S3RE_WINDOW_TITLE", windowTitle.empty() ? nullptr : windowTitle.c_str());
    SetEnvironmentVariableW(L"S3RE_RECORD_COMMANDS",
                            recordCommands.empty() ? nullptr : recordCommands.c_str());
    SetEnvironmentVariableW(L"S3RE_REPLAY_COMMANDS",
                            replayCommands.empty() ? nullptr : replayCommands.c_str());
    SetEnvironmentVariableW(L"S3RE_SEED", seed.empty() ? nullptr : seed.c_str());
    SetEnvironmentVariableW(L"S3RE_LOAD_SAVE",
                            loadSaveCopy.empty() ? nullptr : loadSaveCopy.c_str());
    SetEnvironmentVariableW(L"S3RE_SKIP_HOOKS", skipHooks.empty() ? nullptr : skipHooks.c_str());
    SetEnvironmentVariableW(L"S3RE_RANDOM_MAP",
                            randomMapParams.empty() ? nullptr : randomMapParams.c_str());
    SetEnvironmentVariableW(L"S3RE_DUMP_TICK", dumpTick.empty() ? nullptr : dumpTick.c_str());
    SetEnvironmentVariableW(L"S3RE_GIVE_UP_AT", giveUpAt.empty() ? nullptr : giveUpAt.c_str());
    SetEnvironmentVariableW(L"S3RE_FINISH_AT", finishAt.empty() ? nullptr : finishAt.c_str());
    if (!saveAt.empty() && saveDir.empty()) {
        return Fail(L"--save-at needs --save-dir <folder> (the game's Save folder is never written)");
    }
    if (!saveDir.empty()) {
        wchar_t full[MAX_PATH] = {};
        if (GetFullPathNameW(saveDir.c_str(), MAX_PATH, full, nullptr) == 0) {
            return Fail(L"--save-dir: bad folder '%s'", saveDir);
        }
        saveDir = full;
        std::wstring lower = saveDir;
        for (wchar_t& c : lower) {
            c = static_cast<wchar_t>(towlower(c));
        }
        if (lower.find(L"settlers3ultimate") != std::wstring::npos) {
            return Fail(L"--save-dir must lie outside the game folder, got '%s'", saveDir);
        }
    }
    SetEnvironmentVariableW(L"S3RE_SPELL_TEST", spellTest.empty() ? nullptr : spellTest.c_str());
    SetEnvironmentVariableW(L"S3RE_TRADE_TEST", tradeTest.empty() ? nullptr : tradeTest.c_str());
    SetEnvironmentVariableW(L"S3RE_DESYNC_TEST", desyncTest.empty() ? nullptr : desyncTest.c_str());
    SetEnvironmentVariableW(L"S3RE_WORKSHOP_TEST", workshopTest.empty() ? nullptr : workshopTest.c_str());
    SetEnvironmentVariableW(L"S3RE_TUTORIAL_WALK", tutorialWalk.empty() ? nullptr : tutorialWalk.c_str());
    SetEnvironmentVariableW(L"S3RE_NGO", ngo.empty() ? nullptr : ngo.c_str());
    SetEnvironmentVariableW(L"S3RE_COMPUTER_RACE", computerRace.empty() ? nullptr : computerRace.c_str());
    SetEnvironmentVariableW(L"S3RE_MENU_MISSION", menuMission.empty() ? nullptr : menuMission.c_str());
    SetEnvironmentVariableW(L"S3RE_SAVE_AT", saveAt.empty() ? nullptr : saveAt.c_str());
    SetEnvironmentVariableW(L"S3RE_SAVE_DIR", saveDir.empty() ? nullptr : saveDir.c_str());
    SetEnvironmentVariableW(L"S3RE_EXIT_AFTER_TICKS",
                            exitAfterTicks.empty() ? nullptr : exitAfterTicks.c_str());
    SetEnvironmentVariableW(L"S3RE_EXIT_AFTER_SECONDS",
                            exitAfterSeconds.empty() ? nullptr : exitAfterSeconds.c_str());
    SetEnvironmentVariableW(L"S3RE_LOBBY_SERVER", lobbyServer.empty() ? nullptr : lobbyServer.c_str());
    SetEnvironmentVariableW(L"S3RE_LOBBY_LOGON", lobbyLogon.empty() ? nullptr : lobbyLogon.c_str());
    SetEnvironmentVariableW(L"S3RE_LOBBY_PASSWORD",
                            lobbyPassword.empty() ? nullptr : lobbyPassword.c_str());
    SetEnvironmentVariableW(L"S3RE_LOBBY_CHAT", lobbyChat.empty() ? nullptr : lobbyChat.c_str());
    SetEnvironmentVariableW(L"S3RE_LOBBY_SCRIPT", lobbyScript.empty() ? nullptr : lobbyScript.c_str());
    SetEnvironmentVariableW(L"S3RE_INPUT_SCRIPT", inputScript.empty() ? nullptr : inputScript.c_str());
    SetEnvironmentVariableW(L"S3RE_LOBBY_HOST", lobbyHost ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_LOBBY_JOIN", lobbyJoin ? L"1" : nullptr);
    if (lobbyPatch && (ftpDir.empty() || lobbyLogon.empty())) {
        // Without the redirect a patch would land in the game folder and be
        // registered to run at the next start.
        return Fail(L"--lobby-patch needs --lobby-logon and --ftp-dir");
    }
    if (!ftpDir.empty()) {
        const std::wstring finalFtp = FinalPath(ftpDir);
        if (_wcsnicmp(finalFtp.c_str(), gameDir.c_str(), gameDir.size()) == 0) {
            return Fail(L"--ftp-dir must not be in the game folder: '%s'", ftpDir);
        }
    }
    SetEnvironmentVariableW(L"S3RE_LOBBY_PATCH", lobbyPatch ? L"1" : nullptr);
    if (!lobbyLogonPlan.empty() && lobbyLogon.empty()) {
        return Fail(L"--lobby-logon-plan needs --lobby-logon");
    }
    SetEnvironmentVariableW(L"S3RE_LOBBY_LOGON_PLAN", lobbyLogonPlan.empty() ? nullptr : lobbyLogonPlan.c_str());
    SetEnvironmentVariableW(L"S3RE_REGISTRY_GUARD", registryGuard ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_FTP_DIR", ftpDir.empty() ? nullptr : ftpDir.c_str());
    SetEnvironmentVariableW(L"S3RE_FAULT", fault.empty() ? nullptr : fault.c_str());
    SetEnvironmentVariableW(L"S3RE_LAN_SETUP_TEAMS", lanSetupTeams ? L"1" : nullptr);
    if (!focusLoss.empty() && !windowed) {
        return Fail(L"--focus-loss needs --windowed");
    }
    SetEnvironmentVariableW(L"S3RE_FOCUS_LOSS", focusLoss.empty() ? nullptr : focusLoss.c_str());
    SetEnvironmentVariableW(L"S3RE_MENU_SCRIPT", menuScript.empty() ? nullptr : menuScript.c_str());
    SetEnvironmentVariableW(L"S3RE_MENU_MAP", menuMap.empty() ? nullptr : menuMap.c_str());
    SetEnvironmentVariableW(L"S3RE_MENU_SAVE", menuSave.empty() ? nullptr : menuSave.c_str());
    SetEnvironmentVariableW(L"S3RE_SCREEN_DUMP", screenDump.empty() ? nullptr : screenDump.c_str());
    SetEnvironmentVariableW(L"S3RE_NET_FIXED_DELAY", netFixedDelay.empty() ? nullptr : netFixedDelay.c_str());
    if (lobbyHost || lobbyJoin) {
        if (!lanRole.empty() || lobbyLogon.empty() || (lobbyHost && lobbyJoin)) {
            return Fail(L"--lobby-host / --lobby-join: one of them, with --lobby-logon, without --lan-host/--lan-join");
        }
        // The game setup and the waiting room as for a LAN host or joiner (lan_start.cpp).
        lanRole = lobbyHost ? L"lobbyhost" : L"lobbyjoin";
    }
    SetEnvironmentVariableW(L"S3RE_LAN_ROLE", lanRole.empty() ? nullptr : lanRole.c_str());
    SetEnvironmentVariableW(L"S3RE_LAN_NAME", lanName.empty() ? nullptr : lanName.c_str());
    SetEnvironmentVariableW(L"S3RE_LAN_ADDRESS", lanAddress.empty() ? nullptr : lanAddress.c_str());
    SetEnvironmentVariableW(L"S3RE_LAN_COMPUTERS", lanComputers.empty() ? nullptr : lanComputers.c_str());
    SetEnvironmentVariableW(L"S3RE_LAN_CELLS", lanCells ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_LAN_TEAM_SWITCH", lanTeamSwitch ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_LAN_OPEN_SLOT", lanOpenSlot ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_LAN_WARP", lanWarp ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_LAN_KICK", lanKick ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_LAN_CLAN", lanClan ? L"1" : nullptr);
    SetEnvironmentVariableW(L"S3RE_LAN_HUMANS", lanHumans.empty() ? nullptr : lanHumans.c_str());

    STARTUPINFOW startup = {};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process = {};

    if (hostMode) {
        if (originalMode || testMode) {
            return Fail(L"--host runs our code only: not with --original or --test%s");
        }
        // The direct build is one program, s3re.exe; otherwise s3re_host.exe
        // loads s3re.dll.
        const std::wstring programPath = DirectoryOf(dllPath) + L"\\s3re.exe";
        const bool direct = FileExists(programPath);
        const std::wstring hostPath = direct ? programPath : DirectoryOf(dllPath) + L"\\s3re_host.exe";
        if (!FileExists(hostPath)) {
            return Fail(L"s3re_host.exe not found next to the launcher: %s", hostPath);
        }
        SetEnvironmentVariableW(L"S3RE_HOST_IMAGE", exePath.c_str());
        // The compatibility layer Windows applies to S3.EXE by its path (set
        // at install); without it DirectDraw fails (docs/tools/game_lock.md).
        SetEnvironmentVariableW(L"__COMPAT_LAYER", L"DWM8And16BitMitigation");
        SetEnvironmentVariableW(L"S3RE_HOST_SHA256", std::wstring(kExpectedExeSha256,
                                kExpectedExeSha256 + std::strlen(kExpectedExeSha256)).c_str());
        std::wstring hostLine = QuoteArgument(hostPath);
        for (const std::wstring& arg : gameArgs) {
            hostLine += L" " + QuoteArgument(arg);
        }
        wprintf(L"Launching %s (host)\n", hostLine.c_str());
        if (!CreateProcessW(hostPath.c_str(), hostLine.data(), nullptr, nullptr, FALSE,
                            CREATE_DEFAULT_ERROR_MODE | CREATE_SUSPENDED, nullptr, gameDir.c_str(), &startup,
                            &process)) {
            fwprintf(stderr, L"s3re_launcher: failed to start %s (error %lu)\n", hostPath.c_str(), GetLastError());
            return 1;
        }
        if (direct) {
            s3re::host::ReserveGuardRange(process.hProcess);  // s3re_host.log says whether it worked
        }
        ResumeThread(process.hThread);
    } else {
        wprintf(L"Launching %s%s\n  with %s\n", commandLine.c_str(),
                testMode ? L" (test mode)" : L"", dllPath.c_str());

        if (!DetourCreateProcessWithDllExW(exePath.c_str(), commandLine.data(), nullptr, nullptr,
                                           FALSE, CREATE_DEFAULT_ERROR_MODE, nullptr,
                                           gameDir.c_str(), &startup, &process, dllPathAnsi,
                                           nullptr)) {
            const DWORD error = GetLastError();
            if (error == ERROR_ELEVATION_REQUIRED) {
                return Fail(L"S3.EXE requires administrator rights; run the launcher from an "
                            L"elevated terminal.%s");
            }
            fwprintf(stderr, L"s3re_launcher: failed to start the game (error %lu)\n", error);
            return 1;
        }
    }

    if (WaitForSingleObject(process.hProcess, timeoutMs) == WAIT_TIMEOUT) {
        fwprintf(stderr, L"s3re_launcher: timeout reached, killing S3.EXE\n");
        TerminateProcess(process.hProcess, 1);
        WaitForSingleObject(process.hProcess, INFINITE);
    }
    DWORD exitCode = 0;
    GetExitCodeProcess(process.hProcess, &exitCode);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);

    if (testMode) {
        PrintTestResults(DirectoryOf(dllPath) + L"\\s3re.log");
        if (exitCode != 0) {
            fwprintf(stderr, L"s3re_launcher: S3.EXE exited with code 0x%08lx\n", exitCode);
        }
        return exitCode == 0 ? 0 : 1;
    }

    wprintf(L"S3.EXE exited with code %lu\n", exitCode);
    return static_cast<int>(exitCode);
}
