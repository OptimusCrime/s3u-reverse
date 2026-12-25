// Lobby tooling: --lobby-script FILE (S3RE_LOBBY_SCRIPT), a list of lobby
// actions run in the chat channel after --lobby-chat's steps
// (lobby_start.cpp), and dumps of what the client keeps of the lobby, so
// that tools/check_lobby.py can drive the lobby features the original and
// our build handle, and compare the results.
//
// Tooling, not a reimplementation: it runs in original mode too and only
// calls the game's own code through its addresses (the lobby dialog's
// buttons and handlers, the lobby client's calls), as a player would; it
// reads the lobby session's and the dialog's fields for the dumps.
//
// The script: one step per line; empty lines and lines starting with '#'
// are skipped. A step runs once the lobby dialog is idle (no message box,
// no modal dialog) and at least kStepMillis after the previous one (the
// server's answers arrive within that: the client's helper thread sends
// every 250 ms and receives at once; our server answers at once).
//   say TEXT        TEXT into the chat edit (+0x2a5c), CLobbyDialog::
//                   OnSendChat 0x443de0 (what Enter and the send button do);
//                   "/..." lines go to CLobbySession::RunChatCommand
//   type TEXT       TEXT into the chat edit only
//   append TEXT     the chat edit's text (CEditControl::GetText 0x418a10)
//                   with TEXT appended
//   click NAME      CButton::Click 0x41a9b0 on a lobby dialog button: help
//                   (+0x3340), whisper (+0x33d4), ignore (+0x3468) (their
//                   functor is CLobbyDialog::OnChatCommandButton 0x446270),
//                   send (+0x2aec, OnSendChat), private (+0x31ac,
//                   OnPrivateChatButton 0x444f50), invite (+0x322c,
//                   OnPrivateChatInvite 0x4453d0)
//   cell NAME       the chat player list's cell functor (OnChatPlayerCell
//                   0x4440d0) for the member NAME (its index in +0x5dfc)
//   selected NAME   the list's selected functor (OnChatPlayerSelected
//                   0x4447a0: "/whisper NAME:" into the edit)
//   selection NAME  the list's selection functor (OnChatPlayerSelection
//                   0x4449a0)
//   pick NAME       the dialog's selected player (+0x5e48) = NAME's id.
//                   OnPrivateChatButton reads it, but no code of S3.EXE
//                   writes it (the constructor's -1 and the reset in
//                   OnChatPlayerSelection are the only stores): without it
//                   the private chat button only says "select a player
//                   first". The one field the tooling writes itself.
//   private-open NAME  what OnPrivateChatButton does once its checks pass
//                   (OpenPrivateChat below)
//   private-say K TEXT  TEXT into private chat slot K's edit (+0x4204 +
//                   0x90 K) and Click on its send button (+0x43b4 + 0x80 K;
//                   OnPrivateChatSend 0x445700)
//   private-close K CLobbyDialog::OnClosePrivateChat 0x445bf0 with slot K's
//                   button element as the sender (no button calls it in
//                   S3.EXE: its functor +0x6070 is never attached)
//   modal-group NAME  (waits for a modal dialog) the CCreateGroupDialog's
//                   name, then its OK functor 0x43e510
//   modal-third     (waits for a modal dialog) Click on the
//                   CCreateGroupDialog's third button (+0x46c, text 0x90023;
//                   its functor CCreateGroupDialog::OnThirdButton 0x43e770)
//   char C          the chat edit's CEditControl::OnChar 0x419280 (this =
//                   the edit + 0x70) with the character C (one byte, or
//                   \xNN), as a typed key: an accepted one runs the edit's
//                   change functor (CLobbyDialog::OnEditActivated 0x443d10)
//   option K        Click on the games page's option check box K (0..8,
//                   +0x4d28 + 0x80 K), "option none" (+0x51a8) / "option
//                   all" (+0x5228); their functor CLobbyDialog_OnOptionBox
//                   0x444b40 (the manager's SetOptionMask, the game
//                   configuration's +0x68 in memory)
//   leave           CLobbyDialog_OnLeaveButton 0x4427e0 (the manager one
//                   state back). No button calls it in S3.EXE: its functor
//                   (+0x5ef0) is built by the constructor but never
//                   attached (no SetAction to it, no other reference)
//   gcell N         the group page's (message board) list cell functor
//                   OnGroupListCell 0x445d30 for its entry N
//   box? [N]        the same when a box comes within 4 s (else skipped)
//   box [N]         (waits for a message box) Click on its button N: 1 OK
//                   (+0xc8), 2 the second (+0xcc); without N the first it has
//   banner [LABEL]  logs the lobby banner ("lobby-script: banner ..."): the
//                   shown banner's image description (+0x5e54 id, +0x5e58,
//                   +0x5e5c the URL), the banner download's CFTPThread
//                   (+0x5e6c: its done flag +0x8c, error +0x90, status
//                   +0x94) and a hash of the banner surface (the
//                   CStaticSurface +0x550: CStaticSurface::GetSurface
//                   0x41df30, the CSurface's IDirectDrawSurface +8; what
//                   CLobbyDialog::LoadBanner 0x4489d0 decoded into it),
//                   with S3RE_SCREEN_DUMP also as <dir>\banner-LABEL.bmp
//   wait            nothing (one more kStepMillis)
// After "click exit" (the side menu's fifth button +0x1200:
// CLobbyDialog::OnExitButton 0x4427c0) or "say /s3re vanish" (the server
// closes the lobby socket: a lost connection) the script's end is when the
// menus have left the lobby, without the last dump ("lobby-script: done
// (left the lobby ...)").
//   pause MS        the next step comes MS later, without a dump before it
//                   (for answers whose arrival time varies)
// Before each step and once more kStepMillis after the last, a dump goes
// to s3re.log as "lobby-dump: ..." lines (the session's chat lines since
// the last dump, its groups with their players and visible subgroups, the
// ignore list, the private chats, the text it asked for, the dialog's
// lists and private chat slots); "lobby-script: step N: ..." for each step
// and "lobby-script: done" at the end.

#include "game/call.h"
#include "system/environment_variables.h"
#include "tooling/lobby_script.h"
#include "tooling/dialog_class.h"
#include "tooling/menu_controls.h"

#include "tooling/screen_hash.h"

#include "game/framework/critical_section_methods.h"
#include "game/framework/framework_layout.h"
#include "game/net/ftp_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_client_methods.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/menu_shared_methods.h"
#include "game/ui/create_group_dialog_methods.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_dialog_methods.h"
#include "game/ui/lobby_manager_methods.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/static_surface_methods.h"
#include "log.h"
#include "tooling/tool_time.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "watcom/vector_base.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace s3re::tooling {

namespace {

using msvc6::String;
using watcom::VectorBase;

using Thiscall0 = void(__fastcall*)(void* self, void* edx);
using LockConstructFn = void*(__fastcall*)(void* self, void* edx, game::framework::CCriticalSection* section);
using PlayerFromIdFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t id);

S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);    // Win32::CLock::CLock(section)
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);      // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uintptr_t kPlayerFromId = S3RE_CODE(0x005d9ec0, LobbyClient_CPlayer_ConstructWithId);     // LobbyClient::CPlayer::CPlayer(id)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerDestroy = S3RE_CODE(0x005da200, LobbyClient_CPlayer_Destroy);    // ~CPlayer
S3RE_CODE_CONSTANT std::uintptr_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);     // ~CGroup

constexpr std::uint32_t kStateLobby = 7;  // menu state of the lobby dialog

// The lobby dialog (constructor 0x43e800, lobby_dialog_construct.cpp).

struct ButtonName {
    const char* name;
    std::size_t offset;
};
constexpr ButtonName kButtons[] = {
    {"help", offsetof(game::CLobbyDialog, help_button)}, {"whisper", offsetof(game::CLobbyDialog, whisper_button)}, {"ignore", offsetof(game::CLobbyDialog, ignore_button)}, {"send", offsetof(game::CLobbyDialog, chat_send_button)},
    {"private", offsetof(game::CLobbyDialog, private_chat_button)}, {"invite", offsetof(game::CLobbyDialog, private_button)},
    // OnMoveSelectionButton 0x445f90's three senders (masks 1, 2, 4)
    {"move1", offsetof(game::CLobbyDialog, previous_button)}, {"move2", offsetof(game::CLobbyDialog, next_button)}, {"move4", offsetof(game::CLobbyDialog, last_button)},
    // the side menu (CLobbyDialog_OnZoneButton 0x4424a0: the manager's
    // states) and the room page's create button (CLobbyDialog_CreateGroup)
    {"menu1", offsetof(game::CLobbyDialog, zone_buttons[0])}, {"menu2", offsetof(game::CLobbyDialog, zone_buttons[1])}, {"menu3", offsetof(game::CLobbyDialog, zone_buttons[2])}, {"menu4", offsetof(game::CLobbyDialog, zone_buttons[3])}, {"create", offsetof(game::CLobbyDialog, create_group_button)},
    // the side menu's fifth button (OnExitButton: leaves the lobby)
    {"exit", offsetof(game::CLobbyDialog, exit_button)},
};

constexpr std::uint32_t kOptionBoxCount = 9;

constexpr std::uint32_t kStepMillis = 1500;
constexpr std::uint32_t kOptionalBoxMillis = 4000;
constexpr int kSettleFrames = 3;  // the lobby's menu frames come about twice a second

// Record sizes.
constexpr std::uint32_t kPlayerBytes = sizeof(game::lobby::Player);
constexpr std::uint32_t kGroupBytes = sizeof(game::lobby::Group);
constexpr std::uint32_t kChatBytes = sizeof(game::lobby::ChatMessage);
constexpr std::uint32_t kPrivateChatBytes = sizeof(game::lobby::PrivateChat);

template <typename T>
const T& Element(const VectorBase& v, std::uint32_t i, std::uint32_t size) {
    return *reinterpret_cast<const T*>(reinterpret_cast<std::uintptr_t>(v.data) + i * size);
}

constexpr unsigned char kFirstPrintable = 32;  // ' '
constexpr unsigned char kLastPrintable = 126;  // '~'
constexpr std::uint32_t kMaxDataDump = 4096;
constexpr std::uint32_t kGroupHasRecord = 1u << 10;  // CGroup flags: the message carried a group record   // longer data blocks are not dumped

// A game string for the log: quoted, other than printable ASCII as \xNN.
std::string Quote(const String& s) {
    std::string out = "\"";
    for (std::uint32_t i = 0; s.ptr != nullptr && i < s.len; ++i) {
        const unsigned char c = static_cast<unsigned char>(s.ptr[i]);
        if (c >= kFirstPrintable && c <= kLastPrintable && c != '"' && c != '\\') {
            out += static_cast<char>(c);
        } else {
            char buf[8];
            std::snprintf(buf, sizeof(buf), "\\x%02x", c);
            out += buf;
        }
    }
    return out + "\"";
}

std::string Hex(const std::uint8_t* p, std::uint32_t n) {
    std::string out;
    char buf[4];
    for (std::uint32_t i = 0; i < n; ++i) {
        std::snprintf(buf, sizeof(buf), "%02x", p[i]);
        out += buf;
    }
    return out.empty() ? "-" : out;
}

std::string Dwords(const std::uint32_t* p, std::uint32_t n) {
    std::string out;
    char buf[16];
    for (std::uint32_t i = 0; i < n; ++i) {
        std::snprintf(buf, sizeof(buf), "%s%u", i ? "," : "", p[i]);
        out += buf;
    }
    return out;
}

std::string PlayerName(const game::lobby::Player& p) {
    return p.name.ptr != nullptr ? std::string(p.name.ptr, p.name.len) : std::string();
}

// sockaddr_in as ip:port.
std::string AddressText(const game::lobby::SocketAddress& a) {
    // Both in network order: the bytes as they are in memory.
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%u.%u.%u.%u:%u", a.address & 0xFFu, (a.address >> 8) & 0xFFu,
                  (a.address >> 16) & 0xFFu, a.address >> 24, ((a.port & 0xFFu) << 8) | (a.port >> 8));
    return buf;
}

// The member NAME's index in the dialog's player list (-1: none).
int PlayerIndex(const game::CLobbyDialog* dialog, const std::string& name) {
    const VectorBase& players = *dialog->players.Plain();
    for (std::uint32_t i = 0; i < players.length; ++i) {
        if (PlayerName(Element<game::lobby::Player>(players, i, kPlayerBytes)) == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

struct Script {
    bool loaded = false;
    std::vector<std::string> steps;
    std::size_t next = 0;
    std::uint32_t lastStep = 0;
    int frames = 0;
    std::uint32_t chatDumped = 0;     // chat lines already dumped
    std::uint32_t backlogDumped = 0;  // backlog lines already dumped
    int dumps = 0;
    bool done = false;
    bool leaving = false;  // "click exit" ran: the end is when the lobby is left
};

Script g_script;  // only touched by the menu thread

void DumpPlayer(const char* indent, const game::lobby::Player& p) {
    S3RE_LOG("lobby-dump: %splayer %u %s %s count=%u flags50=%u at %s", indent, p.id, Quote(p.name).c_str(),
             Quote(p.text1c).c_str(), p.clan, p.unk50, AddressText(*p.address).c_str());
}

void DumpGroup(const char* indent, const game::lobby::Group& g, bool deep) {
    const std::uint32_t* const record = &g.entry.version;
    S3RE_LOG("lobby-dump: %sgroup %u %s %s b28=%u flags=0x%x at %s guid=%s record=%s settings=%s numbers=%s", indent,
             g.id, Quote(g.name).c_str(), Quote(g.description).c_str(), g.joined, g.flags,
             AddressText(*g.entry.address).c_str(), Hex(g.entry.guid, 16).c_str(),
             // without a record (flag 0x400) its dwords are what the heap held
             (g.flags & kGroupHasRecord) != 0 ? Dwords(record, 5).c_str() : "-", Dwords(&g.player_count, 3).c_str(),
             Dwords(g.server_numbers, 6).c_str());
    if (g.user_data->data != nullptr && g.user_data->used != 0 && g.user_data->used < kMaxDataDump) {
        S3RE_LOG("lobby-dump: %s  data=%s", indent,
                 Hex(g.user_data->data, g.user_data->used).c_str());
    }
    if (!deep) {
        return;
    }
    const VectorBase& ids = g.text_ids;
    if (ids.length > 0) {
        S3RE_LOG("lobby-dump: %s  ids=%s", indent,
                 Dwords(static_cast<const std::uint32_t*>(ids.data), ids.length).c_str());
    }
    const VectorBase& images = *g.images->Plain();
    for (std::uint32_t i = 0; i < images.length; ++i) {
        const auto& image = Element<game::lobby::ImageDescription>(images, i, sizeof(game::lobby::ImageDescription));
        S3RE_LOG("lobby-dump: %s  image %u %u %s", indent, image.id, image.second, Quote(image.name).c_str());
    }
    const VectorBase& players = g.players;
    for (std::uint32_t i = 0; i < players.length; ++i) {
        DumpPlayer("  ", Element<game::lobby::Player>(players, i, kPlayerBytes));
    }
    const VectorBase& subgroups = g.groups;
    for (std::uint32_t i = 0; i < subgroups.length; ++i) {
        DumpGroup("  sub", Element<game::lobby::Group>(subgroups, i, kGroupBytes), false);
    }
}

void DumpSession(game::lobby::LobbySession* session) {
    const VectorBase& chat = session->chatMessages;
    S3RE_LOG("lobby-dump: chat lines %u", chat.length);
    if (g_script.chatDumped > chat.length) {
        g_script.chatDumped = 0;
    }
    for (std::uint32_t i = g_script.chatDumped; i < chat.length; ++i) {
        const auto& line = Element<game::lobby::ChatMessage>(chat, i, kChatBytes);
        S3RE_LOG("lobby-dump: chat %u group=%u from=%u flags=%u %s", i, line.unk04, line.unk08, line.unk1c,
                 Quote(line.text).c_str());
    }
    g_script.chatDumped = chat.length;
    // The backlog: the formatted lines (CChatMessage) the chat log gets;
    // the new ones since the last dump (it is emptied into the file when
    // the log is switched on).
    const VectorBase& backlog = session->chatBacklog;
    S3RE_LOG("lobby-dump: chat log %s, backlog %u", session->chatLogEnabled ? "on" : "off", backlog.length);
    if (g_script.backlogDumped > backlog.length) {
        g_script.backlogDumped = 0;
    }
    for (std::uint32_t i = g_script.backlogDumped; i < backlog.length; ++i) {
        const auto& line = Element<game::lobby::ChatMessage>(backlog, i, kChatBytes);
        S3RE_LOG("lobby-dump: backlog %u group=%u from=%u flags=%u %s", i, line.unk04, line.unk08, line.unk1c,
                 Quote(line.text).c_str());
    }
    g_script.backlogDumped = backlog.length;
    const VectorBase& groups = session->groups;
    for (std::uint32_t i = 0; i < groups.length; ++i) {
        DumpGroup("", Element<game::lobby::Group>(groups, i, kGroupBytes), true);
    }
    const VectorBase& ignored = session->ignoredPlayers;
    S3RE_LOG("lobby-dump: ignored [%s]",
             Dwords(static_cast<const std::uint32_t*>(ignored.data), ignored.length).c_str());
    const VectorBase& chats = session->privateChats;
    for (std::uint32_t i = 0; i < chats.length; ++i) {
        const auto& c = Element<game::lobby::PrivateChat>(chats, i, kPrivateChatBytes);
        S3RE_LOG("lobby-dump: private chat with %u %s in group %u accepted=%u flag175=%u", c.partner->id,
                 Quote(c.partner->name).c_str(), c.group->id, c.flag174, c.flag175);
    }
    S3RE_LOG("lobby-dump: text %d %s", static_cast<std::int32_t>(session->textId), Quote(session->text).c_str());
}

void DumpDialog(const game::CLobbyDialog* dialog) {
    S3RE_LOG("lobby-dump: dialog %s rooms=%u channels=%u games=%u players=%u chats=%u selected=%d slots=%d,%d,%d "
             "slotflags=%u,%u,%u requests=%u",
             Quote(dialog->group_name).c_str(), dialog->zones.Plain()->length, dialog->channels.Plain()->length,
             dialog->games.Plain()->length, dialog->players.Plain()->length, dialog->private_chats.Plain()->length,
             static_cast<std::int32_t>(dialog->selected), static_cast<std::int32_t>(dialog->slot_ids[0]),
             static_cast<std::int32_t>(dialog->slot_ids[1]), static_cast<std::int32_t>(dialog->slot_ids[2]),
             dialog->slot_flags[0], dialog->slot_flags[1], dialog->slot_flags[2], dialog->messages.Plain()->length);
    const VectorBase& players = *dialog->players.Plain();
    for (std::uint32_t i = 0; i < players.length; ++i) {
        DumpPlayer("list ", Element<game::lobby::Player>(players, i, kPlayerBytes));
    }
    const VectorBase& games = *dialog->games.Plain();
    for (std::uint32_t i = 0; i < games.length; ++i) {
        DumpGroup("list ", Element<game::lobby::Group>(games, i, kGroupBytes), false);
    }
    const VectorBase& themes = *dialog->groups.Plain();
    S3RE_LOG("lobby-dump: group page: %u group(s), move mask %u", themes.length, dialog->selection_position);
    for (std::uint32_t i = 0; i < themes.length; ++i) {
        DumpGroup("page ", Element<game::lobby::Group>(themes, i, kGroupBytes), false);
    }
}

void Dump(const game::CLobbyDialog* dialog, const char* when) {
    S3RE_LOG("lobby-dump: #%d %s", ++g_script.dumps, when);
    DumpDialog(dialog);
    const game::lobby::LobbyClient* const client = dialog->shared->lobby_client;
    game::lobby::LobbySession* const session = client != nullptr ? client->session : nullptr;
    if (session == nullptr) {
        S3RE_LOG("lobby-dump: no session");
        return;
    }
    session->lock->Enter();
    S3RE_TRY {
        DumpSession(session);
    } S3RE_FINALLY {
        session->lock->Leave();
    } S3RE_END;
}

bool LoadScript(Script& s) {
    char path[260] = {};
    const std::uint32_t length = LauncherOption("S3RE_LOBBY_SCRIPT", path, sizeof(path));
    if (length == 0 || length >= sizeof(path)) {
        return false;
    }
    std::ifstream in(path);
    if (!in) {
        S3RE_LOG("lobby-script: cannot read %s", path);
        return false;
    }
    std::string line;
    while (std::getline(in, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) {
            line.pop_back();
        }
        const std::size_t first = line.find_first_not_of(" \t");
        if (first == std::string::npos || line[first] == '#') {
            continue;
        }
        s.steps.push_back(line.substr(first));
    }
    S3RE_LOG("lobby-script: %u steps from %s", static_cast<unsigned>(s.steps.size()), path);
    return true;
}

// Splits "word rest" (rest may be empty).
void SplitStep(const std::string& step, std::string* word, std::string* rest) {
    const std::size_t space = step.find(' ');
    *word = step.substr(0, space);
    *rest = space == std::string::npos ? std::string() : step.substr(space + 1);
}

std::uint32_t SlotArgument(std::string* rest) {
    std::string word;
    std::string text;
    SplitStep(*rest, &word, &text);
    *rest = text;
    const int slot = std::atoi(word.c_str());
    return slot >= 0 && slot < 3 ? static_cast<std::uint32_t>(slot) : 0;
}

// "private-open NAME": what CLobbyDialog::OnPrivateChatButton 0x444f50 does
// for the selected player once its slot checks pass (0x4452df..): under the
// shared data's lock the lobby client's OpenPrivateChat (the manager's
// state group, CPlayer(id), 0), then the dialog's chat slot
// (CLobbyDialog_OpenPrivateChat (id, 0): "waiting"). S3.EXE reaches it only
// when the third slot is in use (sic) and a player is selected (which no
// code does, see "pick").
void OpenPrivateChat(game::CLobbyDialog* dialog, const std::string& name) {
    const int index = PlayerIndex(dialog, name);
    if (index < 0) {
        S3RE_LOG("lobby-script: no member '%s' in the list", name.c_str());
        return;
    }
    const std::uint32_t id =
        Element<game::lobby::Player>(*dialog->players.Plain(), static_cast<std::uint32_t>(index), kPlayerBytes).id;
    game::MenuSharedData* const shared = dialog->shared;
    game::framework::CLock lock{};
    msvc6::ObjectBytes<game::lobby::Player> player{};
    msvc6::ObjectBytes<game::lobby::Group> group{};
    reinterpret_cast<LockConstructFn>(kLockConstruct)(&lock, nullptr, shared->GetLock());
    reinterpret_cast<PlayerFromIdFn>(kPlayerFromId)(player.get(), nullptr, id);
    shared->lobby_manager->GetStateGroup(group.get(), 0);
    shared->lobby_client->OpenPrivateChat(group.get(), player.get(), 0);
    reinterpret_cast<Thiscall0>(kGroupDestroy)(group.get(), nullptr);
    reinterpret_cast<Thiscall0>(kPlayerDestroy)(player.get(), nullptr);
    reinterpret_cast<Thiscall0>(kLockDestroy)(&lock, nullptr);
    dialog->OpenPrivateChat(id, 0);
}

// "banner [LABEL]": the lobby banner's state (header comment).
void LogBanner(game::CLobbyDialog* dialog, const std::string& label) {
    std::string thread = "none";
    if (const game::menus::CFTPThread* const ftp = dialog->download; ftp != nullptr) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "done %u error 0x%x status ", ftp->done, ftp->error);
        thread = buf + Quote(ftp->status);
    }
    const game::framework::CSurface* const surface = dialog->banner.GetSurface();
    void* const direct = surface != nullptr ? surface->surface : nullptr;
    char dir[260] = {};
    char path[260 * 2] = {};
    const char* dump = nullptr;
    const std::uint32_t length = LauncherOption("S3RE_SCREEN_DUMP", dir, sizeof(dir));
    if (length > 0 && length < sizeof(dir)) {
        std::snprintf(path, sizeof(path), "%s\\banner-%s.bmp", dir, label.empty() ? "shown" : label.c_str());
        dump = path;
    }
    ScreenHash hash;
    char surfaceText[96] = "unavailable";
    if (HashDirectDrawSurface(direct, &hash, dump)) {
        std::snprintf(surfaceText, sizeof(surfaceText), "%016llx %lux%lux%lu", static_cast<unsigned long long>(hash.hash),
                      static_cast<unsigned long>(hash.width), static_cast<unsigned long>(hash.height),
                      static_cast<unsigned long>(hash.bits));
    }
    S3RE_LOG("lobby-script: banner %s: image %u %u %s; download %s; surface %s", label.c_str(), dialog->banner_image.id,
             dialog->banner_image.second, Quote(dialog->banner_image.name).c_str(), thread.c_str(), surfaceText);
}

// "char C": C typed into an edit control (its OnChar).
void TypeChar(game::ui::CEditControl* edit, unsigned char c) {
    const bool handled = TypeInto(edit, c);
    S3RE_LOG("lobby-script: char 0x%02x: OnChar returned %u", c, handled ? 1u : 0u);
}

// Runs one step (the dialog is the current screen; a message box only for
// "box").
void RunStep(game::menus::CDrawThread* thread, game::CLobbyDialog* dialog, const std::string& step) {
    std::string word;
    std::string rest;
    SplitStep(step, &word, &rest);
    if (word == "say") {
        SetEditText(&dialog->chat_edit, rest);
        dialog->OnSendChat(nullptr);
    } else if (word == "type") {
        SetEditText(&dialog->chat_edit, rest);
    } else if (word == "append") {
        const std::string text = EditText(&dialog->chat_edit);
        S3RE_LOG("lobby-script: the chat edit holds \"%s\"", text.c_str());
        SetEditText(&dialog->chat_edit, text + rest);
    } else if (word == "click") {
        for (const ButtonName& b : kButtons) {
            if (rest == b.name) {
                Click(ControlAt<game::CButton>(dialog, b.offset));
                return;
            }
        }
        S3RE_LOG("lobby-script: no button '%s'", rest.c_str());
    } else if (word == "cell" || word == "selected" || word == "selection" || word == "pick") {
        const int index = PlayerIndex(dialog, rest);
        if (index < 0) {
            S3RE_LOG("lobby-script: no member '%s' in the list", rest.c_str());
            return;
        }
        if (word == "pick") {
            const auto& player = Element<game::lobby::Player>(*dialog->players.Plain(), static_cast<std::uint32_t>(index),
                                                              kPlayerBytes);
            dialog->selected = player.id;
            return;
        }
        const auto line = static_cast<std::uint32_t>(index);
        if (word == "cell") {
            dialog->OnChatPlayerCell(0, line);
        } else if (word == "selected") {
            dialog->OnChatPlayerSelected(0, line);
        } else {
            dialog->OnChatPlayerSelection(0, line);
        }
    } else if (word == "private-open") {
        OpenPrivateChat(dialog, rest);
    } else if (word == "private-say") {
        const std::uint32_t slot = SlotArgument(&rest);
        SetEditText(&dialog->private_edits[slot], rest);
        Click(&dialog->private_send_buttons[slot]);
    } else if (word == "private-close") {
        const std::uint32_t slot = SlotArgument(&rest);
        dialog->OnClosePrivateChat(dialog->private_send_buttons[slot].Element());
    } else if (word == "gcell") {
        // The group page's list cell functor for entry N (only when shown).
        const std::uint32_t n = static_cast<std::uint32_t>(std::atoi(rest.c_str()));
        if (n >= dialog->groups.Plain()->length) {
            S3RE_LOG("lobby-script: the group page has no entry %u", n);
            return;
        }
        dialog->OnGroupListCell(0, n);
    } else if (word == "modal-group" || word == "modal-third") {
        // (A modal CCreateGroupDialog shown) its name, then its OK functor;
        // or its third button.
        auto* const created = ModalDialog<game::CCreateGroupDialog>(dialog, "CCreateGroupDialog");
        if (created == nullptr) {
            S3RE_LOG("lobby-script: no create-group dialog is shown (captured %p)",
                     static_cast<const void*>(dialog->captured));
            return;
        }
        if (word == "modal-third") {
            Click(&created->third_button);
            return;
        }
        SetEditText(&created->name_edit, rest);
        created->OnConfirm(0);
    } else if (word == "char") {
        unsigned char c = rest.empty() ? ' ' : static_cast<unsigned char>(rest[0]);
        if (rest.size() == 4 && rest[0] == '\\' && rest[1] == 'x') {
            c = static_cast<unsigned char>(std::strtoul(rest.c_str() + 2, nullptr, 16));
        }
        TypeChar(&dialog->chat_edit, c);
    } else if (word == "option") {
        game::CButton* button = nullptr;
        if (rest == "none") {
            button = &dialog->none_button;
        } else if (rest == "all") {
            button = &dialog->all_button;
        } else if (const int k = std::atoi(rest.c_str()); !rest.empty() && k >= 0 && k < static_cast<int>(kOptionBoxCount)) {
            button = &dialog->filter_buttons[k];
        }
        if (button == nullptr) {
            S3RE_LOG("lobby-script: no option box '%s'", rest.c_str());
            return;
        }
        Click(button);
    } else if (word == "leave") {
        dialog->OnLeaveButton(0);
    } else if (word == "box" || word == "box?") {
        // N 1 / 2: that button; none: the first the box has.
        const int n = std::atoi(rest.c_str());
        game::CButton* const first = thread->message_box->ok_button;
        game::CButton* const second = thread->message_box->cancel_button;
        game::CButton* const button = n == 1 ? first : n == 2 ? second : first != nullptr ? first : second;
        if (button == nullptr) {
            S3RE_LOG("lobby-script: the message box has no button %d", n);
            return;
        }
        Click(button);
    } else if (word == "banner") {
        LogBanner(dialog, rest);
    } else if (word != "wait") {
        S3RE_LOG("lobby-script: unknown step '%s'", step.c_str());
    }
}

}  // namespace

bool LobbyScriptGiven() {
    Script& s = g_script;
    if (!s.loaded) {
        s.loaded = true;
        if (!LoadScript(s)) {
            s.done = true;
        }
    }
    return !s.done;
}

bool DriveLobbyScript(game::menus::CDrawThread* thread) {
    Script& s = g_script;
    if (!LobbyScriptGiven()) {
        return false;
    }
    const bool messageBox = thread->unk134 != 0 && thread->message_box != 0;
    const bool idle = !messageBox && thread->modal_depth == 0 && thread->current_screen != 0;
    const bool lastDone = s.next >= s.steps.size();
    const bool wantsBox = !lastDone && s.steps[s.next].rfind("box", 0) == 0;
    const bool wantsModal = !lastDone && s.steps[s.next].rfind("modal", 0) == 0;
    const bool modal = !messageBox && thread->modal_depth != 0 && thread->current_screen != 0;
    // "box?" and the modal steps wait at most kOptionalBoxMillis for their
    // box or dialog (a box that may not come; a dialog S3.EXE may refuse
    // with a box instead), then are skipped.
    const bool optional = (wantsBox && s.steps[s.next].rfind("box?", 0) == 0) || wantsModal;
    if (optional && !messageBox && (idle || (wantsBox && modal)) && TickClock() - s.lastStep >= kOptionalBoxMillis) {
        S3RE_LOG("lobby-script: step %u: %s: skipped (nothing shown)", static_cast<unsigned>(s.next + 1),
                 s.steps[s.next].c_str());
        ++s.next;
        return true;
    }
    if (lastDone && s.leaving) {
        if (messageBox) {
            // A box on the way out (the lost connection's): logged and
            // confirmed with its first button, as a person would.
            if (++s.frames < kSettleFrames || TickClock() - s.lastStep < kStepMillis) {
                return true;
            }
            s.frames = 0;
            game::CButton* const first = thread->message_box->ok_button;
            game::CButton* const second = thread->message_box->cancel_button;
            const game::ui::CStaticText* const text = thread->message_box->text_control;
            S3RE_LOG("lobby-script: leaving: a message box in menu state %u: %s; clicking its first button",
                     thread->menuState,
                     text != nullptr ? Quote(text->text).c_str() : "(no text)");
            s.lastStep = TickClock();
            Click(first != nullptr ? first : second);
            return true;
        }
        if (thread->menuState == kStateLobby || !idle) {
            s.frames = 0;
            return true;
        }
        // The last step left the lobby (the exit button, a lost connection).
        if (++s.frames < kSettleFrames || TickClock() - s.lastStep < kStepMillis) {
            return true;
        }
        S3RE_LOG("lobby-script: done (left the lobby; menu state %u)", thread->menuState);
        s.done = true;
        return false;
    }
    if (thread->menuState != kStateLobby || (wantsBox ? !messageBox : wantsModal ? !modal : !idle)) {
        s.frames = 0;
        return true;
    }
    // "pause MS": the next step waits MS (at least kStepMillis), without a
    // dump in between (the state while an answer is on its way depends on
    // the timing; the dump before the following step is after it).
    const bool pause = !lastDone && s.steps[s.next].rfind("pause", 0) == 0;
    const std::uint32_t wanted = pause ? std::max<std::uint32_t>(kStepMillis, static_cast<std::uint32_t>(std::atoi(s.steps[s.next].c_str() + 5)))
                               : kStepMillis;
    if (++s.frames < kSettleFrames || TickClock() - s.lastStep < wanted) {
        return true;
    }
    s.frames = 0;
    // The dialog: the current screen, or with a message box the screen
    // under it (the lobby dialog stays the current screen).
    if (const std::string screen = ClassNameOf(thread->current_screen); screen != "CLobbyDialog") {
        S3RE_LOG("lobby-script: the screen is not the lobby dialog (%s); stopped", screen.c_str());
        s.done = true;
        return false;
    }
    auto* const dialog = static_cast<game::CLobbyDialog*>(thread->current_screen);
    if (lastDone) {
        Dump(dialog, "at the end");
        S3RE_LOG("lobby-script: done");
        s.done = true;
        return false;
    }
    const std::size_t index = s.next++;
    const std::string step = s.steps[index];
    if (pause) {
        S3RE_LOG("lobby-script: step %u: %s", static_cast<unsigned>(index + 1), step.c_str());
        s.lastStep = TickClock() - kStepMillis;  // the next step may follow right away
        return true;
    }
    char when[64];
    std::snprintf(when, sizeof(when), "before step %u", static_cast<unsigned>(index + 1));
    Dump(dialog, when);
    S3RE_LOG("lobby-script: step %u: %s", static_cast<unsigned>(index + 1), step.c_str());
    s.lastStep = TickClock();
    s.leaving = s.leaving || step == "click exit" || step == "say /s3re vanish";
    RunStep(thread, dialog, step);  // may run a message box (this function runs again inside)
    S3RE_LOG("lobby-script: step %u returned", static_cast<unsigned>(index + 1));
    s.lastStep = TickClock();
    return true;
}

}  // namespace s3re::tooling
