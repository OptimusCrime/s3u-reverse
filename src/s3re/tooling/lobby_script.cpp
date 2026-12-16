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
#include "tooling/lobby_script.h"

#include "tooling/screen_hash.h"

#include "game/net/lobby_client_layout.h"
#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "log.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <algorithm>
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

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Thiscall2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Thiscall3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c);

S3RE_CODE_CONSTANT std::uintptr_t kButtonClick = S3RE_CODE(0x0041a9b0, CButton_Click);      // CButton::Click
S3RE_CODE_CONSTANT std::uintptr_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);      // CEditControl::SetText(const string&)
S3RE_CODE_CONSTANT std::uintptr_t kEditGetText = S3RE_CODE(0x00418a10, CEditControl_GetText);      // CEditControl::GetText(result)
S3RE_CODE_CONSTANT std::uintptr_t kOnSendChat = S3RE_CODE(0x00443de0, CLobbyDialog_OnSendChat);       // CLobbyDialog::OnSendChat(unused)
S3RE_CODE_CONSTANT std::uintptr_t kOnChatPlayerCell = S3RE_CODE(0x004440d0, CLobbyDialog_OnChatPlayerCell);       // (a, index)
S3RE_CODE_CONSTANT std::uintptr_t kOnChatPlayerSelected = S3RE_CODE(0x004447a0, CLobbyDialog_OnChatPlayerSelected);   // (a, index)
S3RE_CODE_CONSTANT std::uintptr_t kOnChatPlayerSelection = S3RE_CODE(0x004449a0, CLobbyDialog_OnChatPlayerSelection);  // (a, index)
S3RE_CODE_CONSTANT std::uintptr_t kOnClosePrivateChat = S3RE_CODE(0x00445bf0, CLobbyDialog_OnClosePrivateChat);     // (sender)
S3RE_CODE_CONSTANT std::uintptr_t kGetLock = S3RE_CODE(0x004672d0, CMenuSharedData_GetLock);          // CMenuSharedData::GetLock
S3RE_CODE_CONSTANT std::uintptr_t kLockConstruct = S3RE_CODE(0x0060da00, Win32_CLock_Construct);    // Win32::CLock::CLock(section)
S3RE_CODE_CONSTANT std::uintptr_t kLockDestroy = S3RE_CODE(0x0060da20, Win32_CLock_Destroy);      // Win32::CLock::~CLock
S3RE_CODE_CONSTANT std::uintptr_t kPlayerFromId = S3RE_CODE(0x005d9ec0, LobbyClient_CPlayer_ConstructWithId);     // LobbyClient::CPlayer::CPlayer(id)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerDestroy = S3RE_CODE(0x005da200, LobbyClient_CPlayer_Destroy);    // ~CPlayer
S3RE_CODE_CONSTANT std::uintptr_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);     // ~CGroup
S3RE_CODE_CONSTANT std::uintptr_t kGetStateGroup = S3RE_CODE(0x00452390, CLobbyManager_GetStateGroup);    // CLobbyManager::GetStateGroup(result, index)
S3RE_CODE_CONSTANT std::uintptr_t kClientOpenPrivateChat = S3RE_CODE(0x005dd650, LobbyClient_CLobbyClient_OpenPrivateChat);  // CLobbyClient::OpenPrivateChat(group, player, a3)
S3RE_CODE_CONSTANT std::uintptr_t kOpenPrivateChatSlot = S3RE_CODE(0x0044aba0, CLobbyDialog_OpenPrivateChat);    // CLobbyDialog_OpenPrivateChat(player, waiting)
S3RE_CODE_CONSTANT std::uintptr_t kCreateGroupConfirm = S3RE_CODE(0x0043e510, CCreateGroupDialog_OnConfirm);  // CCreateGroupDialog::OnConfirm
constexpr std::uint32_t kCreateGroupName = 0xc8;           // its name edit
constexpr std::uint32_t kScreenCaptured = 0x38 + 0x30;      // the screen's group (+0x38): captured child (PushModal 0x417920)
S3RE_CODE_CONSTANT std::uintptr_t kSectionEnter = S3RE_CODE(0x0060d670, Win32_CCriticalSection_Enter);     // Win32::CCriticalSection::Enter
S3RE_CODE_CONSTANT std::uintptr_t kSectionLeave = S3RE_CODE(0x0060d680, Win32_CCriticalSection_Leave);     // Win32::CCriticalSection::Leave

constexpr std::uint32_t kStateLobby = 7;  // menu state of the lobby dialog

// The lobby dialog (constructor 0x43e800, lobby_dialog_construct.cpp).
constexpr std::uint32_t kChatEdit = 0x2a5c;
constexpr std::uint32_t kSharedData = 0xc8;   // CMenuSharedData*
constexpr std::uint32_t kSharedClient = 0x160;  // LobbyClient::CLobbyClient*
constexpr std::uint32_t kSharedManager = 0x164;  // Menus::priv::CLobbyManager*
constexpr std::uint32_t kClientSession = 0x4;   // LobbyClient::priv::CLobbySession* (0: none)
constexpr std::uint32_t kRooms = 0x5d8c;
constexpr std::uint32_t kChannels = 0x5da8;
constexpr std::uint32_t kGames = 0x5dc4;
constexpr std::uint32_t kThemes = 0x5de0;          // the group page's groups (message board themes)
constexpr std::uint32_t kSelectionAllowed = 0x5e34; // the move buttons' allowed mask
S3RE_CODE_CONSTANT std::uintptr_t kOnGroupListCell = S3RE_CODE(0x00445d30, CLobbyDialog_OnGroupListCell);  // CLobbyDialog::OnGroupListCell (a, index)
constexpr std::uint32_t kPlayers = 0x5dfc;    // the channel's members (CPlayer, 0x54 bytes)
constexpr std::uint32_t kDialogChats = 0x5e18;  // its copy of the private chats
constexpr std::uint32_t kGroupName = 0x5e38;  // String
constexpr std::uint32_t kSelectedPlayer = 0x5e48;
constexpr std::uint32_t kChatSlots = 0x5e70;  // three partner ids (-1: free)
constexpr std::uint32_t kChatSlotFlags = 0x5e7c;  // three bytes
constexpr std::uint32_t kRequests = 0x5e80;   // the private chat requests (12-byte records)
constexpr std::uint32_t kPrivateEdit = 0x4204;    // + 0x90 per slot
constexpr std::uint32_t kPrivateEditStep = 0x90;
constexpr std::uint32_t kPrivateSend = 0x43b4;    // + 0x80 per slot
constexpr std::uint32_t kPrivateSendStep = 0x80;
constexpr std::uint32_t kBannerSurface = 0x550;   // CStaticSurface
constexpr std::uint32_t kBannerId = 0x5e54;        // CImageDescription {id, second, String name}
constexpr std::uint32_t kBannerSecond = 0x5e58;
constexpr std::uint32_t kBannerName = 0x5e5c;
constexpr std::uint32_t kBannerDownload = 0x5e6c;  // Menus::priv::CFTPThread* (0: none)
constexpr std::uint32_t kFtpDone = 0x8c;           // byte
constexpr std::uint32_t kFtpError = 0x90;
constexpr std::uint32_t kFtpStatus = 0x94;         // String
constexpr std::uint32_t kSurfaceDirectDraw = 0x8;  // DirectX::CSurface's IDirectDrawSurface*
S3RE_CODE_CONSTANT std::uintptr_t kGetStaticSurface = S3RE_CODE(0x0041df30, CStaticSurface_GetSurface);  // CStaticSurface::GetSurface
constexpr std::uint32_t kButtonVbPtr = 4;         // a button's vbptr: its element is the virtual base
constexpr std::uint32_t kMessageBoxButtons[] = {0xc8, 0xcc};
constexpr std::uint32_t kMessageBoxText = 0xc4;    // CStaticText* (the shown text)
constexpr std::uint32_t kStaticTextString = 0x28;  // its std::string

struct ButtonName {
    const char* name;
    std::uint32_t offset;
};
constexpr ButtonName kButtons[] = {
    {"help", 0x3340}, {"whisper", 0x33d4}, {"ignore", 0x3468}, {"send", 0x2aec},
    {"private", 0x31ac}, {"invite", 0x322c},
    // OnMoveSelectionButton 0x445f90's three senders (masks 1, 2, 4)
    {"move1", 0x5c20}, {"move2", 0x5b8c}, {"move4", 0x5cb4},
    // the side menu (CLobbyDialog_OnZoneButton 0x4424a0: the manager's
    // states) and the room page's create button (CLobbyDialog_CreateGroup)
    {"menu1", 0xfb0}, {"menu2", 0x1044}, {"menu3", 0x10d8}, {"menu4", 0x116c}, {"create", 0x1e34},
    // the side menu's fifth button (OnExitButton: leaves the lobby)
    {"exit", 0x1200},
};

S3RE_CODE_CONSTANT std::uintptr_t kEditOnChar = S3RE_CODE(0x00419280, CEditControl_OnChar);      // CEditControl::OnChar (this = the edit + 0x70)
constexpr std::uint32_t kEditCharThis = 0x70;
constexpr std::uint32_t kCharMessageType = 3;           // the screen message type of a character
S3RE_CODE_CONSTANT std::uintptr_t kOnLeaveButton = S3RE_CODE(0x004427e0, CLobbyDialog_OnLeaveButton);   // CLobbyDialog_OnLeaveButton(element)
constexpr std::uint32_t kOptionBoxes = 0x4d28;          // + 0x80 per box (9)
constexpr std::uint32_t kOptionBoxStep = 0x80;
constexpr std::uint32_t kOptionBoxCount = 9;
constexpr std::uint32_t kOptionNone = 0x51a8;
constexpr std::uint32_t kOptionAll = 0x5228;
constexpr std::uint32_t kCreateGroupThird = 0x46c;      // CCreateGroupDialog's third button

// A character message as the screen hands it to OnChar (0x14 bytes, by
// value): the type, the byte +4 (8 = backspace), the character at +6.
#pragma pack(push, 1)
struct CharMessage {
    std::uint32_t type;
    std::uint8_t key;
    std::uint8_t pad05;
    std::uint32_t character;
    std::uint8_t rest[10];
};
#pragma pack(pop)
static_assert(sizeof(CharMessage) == 0x14);
using OnCharFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, CharMessage message);

constexpr DWORD kStepMillis = 1500;
constexpr DWORD kOptionalBoxMillis = 4000;
constexpr int kSettleFrames = 3;  // the lobby's menu frames come about twice a second

// Record sizes.
constexpr std::uint32_t kPlayerBytes = sizeof(game::lobby::Player);
constexpr std::uint32_t kGroupBytes = sizeof(game::lobby::Group);
constexpr std::uint32_t kChatBytes = sizeof(game::lobby::ChatMessage);
constexpr std::uint32_t kPrivateChatBytes = sizeof(game::lobby::PrivateChat);
constexpr std::uint32_t kImageBytes = 0x18;  // Lobby::CImageDescription {dword, dword, string}

std::uint32_t At(std::uintptr_t address) { return *reinterpret_cast<const std::uint32_t*>(address); }
std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
const VectorBase& Vector(std::uintptr_t address) { return *reinterpret_cast<const VectorBase*>(address); }
template <typename T>
const T& Element(const VectorBase& v, std::uint32_t i, std::uint32_t size) {
    return *reinterpret_cast<const T*>(static_cast<std::uintptr_t>(v.data) + i * size);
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

void MakeString(String* s, const char* text) {
    *s = String{};
    msvc6::Original_String_Tidy(s, nullptr, 0);
    msvc6::Original_String_AssignChars(s, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
}

void FreeString(String* s) { msvc6::Original_String_Tidy(s, nullptr, 1); }

void SetEditText(std::uintptr_t edit, const std::string& text) {
    String s;
    MakeString(&s, text.c_str());
    reinterpret_cast<Thiscall1>(kEditSetText)(edit, nullptr, Word(&s));
    FreeString(&s);
}

std::string EditText(std::uintptr_t edit) {
    String s{};
    reinterpret_cast<Thiscall1>(kEditGetText)(edit, nullptr, Word(&s));
    std::string text = s.ptr != nullptr ? std::string(s.ptr, s.len) : std::string();
    FreeString(&s);
    return text;
}

std::string PlayerName(const game::lobby::Player& p) {
    return p.name.ptr != nullptr ? std::string(p.name.ptr, p.name.len) : std::string();
}

// sockaddr_in as ip:port.
std::string AddressText(const std::uint8_t* sockaddr) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%u.%u.%u.%u:%u", sockaddr[4], sockaddr[5], sockaddr[6], sockaddr[7],
                  (sockaddr[2] << 8) | sockaddr[3]);
    return buf;
}

// The member NAME's index in the dialog's player list (-1: none).
int PlayerIndex(std::uintptr_t dialog, const std::string& name) {
    const VectorBase& players = Vector(dialog + kPlayers);
    for (std::uint32_t i = 0; i < players.length; ++i) {
        if (PlayerName(Element<game::lobby::Player>(players, i, kPlayerBytes)) == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

std::uintptr_t ButtonElement(std::uintptr_t button) {
    const std::uintptr_t vbptr = button + kButtonVbPtr;
    return vbptr + static_cast<std::int32_t>(At(At(vbptr) + 4));
}

struct Script {
    bool loaded = false;
    std::vector<std::string> steps;
    std::size_t next = 0;
    DWORD lastStep = 0;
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
             Quote(p.text1c).c_str(), p.clan, p.unk50, AddressText(p.address + 4).c_str());
}

void DumpGroup(const char* indent, const game::lobby::Group& g, bool deep) {
    const std::uint32_t* const record = &g.entry.version;
    S3RE_LOG("lobby-dump: %sgroup %u %s %s b28=%u flags=0x%x at %s guid=%s record=%s settings=%s numbers=%s", indent,
             g.id, Quote(g.name).c_str(), Quote(g.description).c_str(), g.joined, g.flags,
             AddressText(reinterpret_cast<const std::uint8_t*>(&g.entry) + 4).c_str(), Hex(g.entry.guid, 16).c_str(),
             // without a record (flag 0x400) its dwords are what the heap held
             (g.flags & kGroupHasRecord) != 0 ? Dwords(record, 5).c_str() : "-", Dwords(&g.player_count, 3).c_str(),
             Dwords(g.server_numbers, 6).c_str());
    const auto* block = reinterpret_cast<const std::uint32_t*>(g.blockF0);  // Lobby::CMemoryBlock {vtable, data, reserved, used}
    if (block[1] != 0 && block[3] != 0 && block[3] < kMaxDataDump) {
        S3RE_LOG("lobby-dump: %s  data=%s", indent,
                 Hex(reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(block[1])), block[3]).c_str());
    }
    if (!deep) {
        return;
    }
    const VectorBase& ids = g.text_ids;
    if (ids.length > 0) {
        S3RE_LOG("lobby-dump: %s  ids=%s", indent,
                 Dwords(reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(ids.data)), ids.length).c_str());
    }
    const VectorBase& images = g.images;
    for (std::uint32_t i = 0; i < images.length; ++i) {
        const std::uintptr_t image = images.data + i * kImageBytes;
        S3RE_LOG("lobby-dump: %s  image %u %u %s", indent, At(image), At(image + 4),
                 Quote(*reinterpret_cast<const String*>(image + 8)).c_str());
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
    const VectorBase& chat = *game::lobby::VectorOf(session->chatMessages);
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
    const VectorBase& backlog = *game::lobby::VectorOf(session->chatBacklog);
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
    const VectorBase& groups = *game::lobby::VectorOf(session->groups11c);
    for (std::uint32_t i = 0; i < groups.length; ++i) {
        DumpGroup("", Element<game::lobby::Group>(groups, i, kGroupBytes), true);
    }
    const VectorBase& ignored = *game::lobby::VectorOf(session->ignoredPlayers);
    S3RE_LOG("lobby-dump: ignored [%s]",
             Dwords(reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(ignored.data)), ignored.length).c_str());
    const VectorBase& chats = *game::lobby::VectorOf(session->privateChats);
    for (std::uint32_t i = 0; i < chats.length; ++i) {
        const auto& c = Element<game::lobby::PrivateChat>(chats, i, kPrivateChatBytes);
        S3RE_LOG("lobby-dump: private chat with %u %s in group %u accepted=%u flag175=%u", c.partner.id,
                 Quote(c.partner.name).c_str(), c.group.id, c.flag174, c.flag175);
    }
    S3RE_LOG("lobby-dump: text %d %s", static_cast<std::int32_t>(session->textId), Quote(session->text).c_str());
}

void DumpDialog(std::uintptr_t dialog) {
    const auto* name = reinterpret_cast<const String*>(dialog + kGroupName);
    S3RE_LOG("lobby-dump: dialog %s rooms=%u channels=%u games=%u players=%u chats=%u selected=%d slots=%d,%d,%d "
             "slotflags=%u,%u,%u requests=%u",
             Quote(*name).c_str(), Vector(dialog + kRooms).length, Vector(dialog + kChannels).length,
             Vector(dialog + kGames).length, Vector(dialog + kPlayers).length, Vector(dialog + kDialogChats).length,
             static_cast<std::int32_t>(At(dialog + kSelectedPlayer)), static_cast<std::int32_t>(At(dialog + kChatSlots)),
             static_cast<std::int32_t>(At(dialog + kChatSlots + 4)),
             static_cast<std::int32_t>(At(dialog + kChatSlots + 8)), *reinterpret_cast<std::uint8_t*>(dialog + kChatSlotFlags),
             *reinterpret_cast<std::uint8_t*>(dialog + kChatSlotFlags + 1),
             *reinterpret_cast<std::uint8_t*>(dialog + kChatSlotFlags + 2), Vector(dialog + kRequests).length);
    const VectorBase& players = Vector(dialog + kPlayers);
    for (std::uint32_t i = 0; i < players.length; ++i) {
        DumpPlayer("list ", Element<game::lobby::Player>(players, i, kPlayerBytes));
    }
    const VectorBase& games = Vector(dialog + kGames);
    for (std::uint32_t i = 0; i < games.length; ++i) {
        DumpGroup("list ", Element<game::lobby::Group>(games, i, kGroupBytes), false);
    }
    const VectorBase& themes = Vector(dialog + kThemes);
    S3RE_LOG("lobby-dump: group page: %u group(s), move mask %u", themes.length, At(dialog + kSelectionAllowed));
    for (std::uint32_t i = 0; i < themes.length; ++i) {
        DumpGroup("page ", Element<game::lobby::Group>(themes, i, kGroupBytes), false);
    }
}

void Dump(std::uintptr_t dialog, const char* when) {
    S3RE_LOG("lobby-dump: #%d %s", ++g_script.dumps, when);
    DumpDialog(dialog);
    const std::uintptr_t client = At(At(dialog + kSharedData) + kSharedClient);
    const std::uint32_t sessionAddress = client != 0 ? At(client + kClientSession) : 0;
    if (sessionAddress == 0) {
        S3RE_LOG("lobby-dump: no session");
        return;
    }
    auto* session = reinterpret_cast<game::lobby::LobbySession*>(static_cast<std::uintptr_t>(sessionAddress));
    reinterpret_cast<Thiscall0>(kSectionEnter)(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(session->lock)), nullptr);
    __try {
        DumpSession(session);
    } __finally {
        reinterpret_cast<Thiscall0>(kSectionLeave)(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(session->lock)), nullptr);
    }
}

bool LoadScript(Script& s) {
    char path[MAX_PATH] = {};
    const DWORD length = GetEnvironmentVariableA("S3RE_LOBBY_SCRIPT", path, sizeof(path));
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
void OpenPrivateChat(std::uintptr_t dialog, const std::string& name) {
    const int index = PlayerIndex(dialog, name);
    if (index < 0) {
        S3RE_LOG("lobby-script: no member '%s' in the list", name.c_str());
        return;
    }
    const std::uint32_t id =
        Element<game::lobby::Player>(Vector(dialog + kPlayers), static_cast<std::uint32_t>(index), kPlayerBytes).id;
    const std::uintptr_t shared = At(dialog + kSharedData);
    alignas(8) std::uint8_t lock[16] = {};
    alignas(8) std::uint8_t player[kPlayerBytes] = {};
    alignas(8) std::uint8_t group[kGroupBytes] = {};
    const std::uint32_t section = reinterpret_cast<Thiscall0>(kGetLock)(shared, nullptr);
    reinterpret_cast<Thiscall1>(kLockConstruct)(reinterpret_cast<std::uintptr_t>(lock), nullptr, section);
    reinterpret_cast<Thiscall1>(kPlayerFromId)(reinterpret_cast<std::uintptr_t>(player), nullptr, id);
    reinterpret_cast<Thiscall2>(kGetStateGroup)(At(shared + kSharedManager), nullptr, Word(group), 0);
    reinterpret_cast<Thiscall3>(kClientOpenPrivateChat)(At(shared + kSharedClient), nullptr, Word(group), Word(player), 0);
    reinterpret_cast<Thiscall0>(kGroupDestroy)(reinterpret_cast<std::uintptr_t>(group), nullptr);
    reinterpret_cast<Thiscall0>(kPlayerDestroy)(reinterpret_cast<std::uintptr_t>(player), nullptr);
    reinterpret_cast<Thiscall0>(kLockDestroy)(reinterpret_cast<std::uintptr_t>(lock), nullptr);
    reinterpret_cast<Thiscall2>(kOpenPrivateChatSlot)(dialog, nullptr, id, 0);
}

// "banner [LABEL]": the lobby banner's state (header comment).
void LogBanner(std::uintptr_t dialog, const std::string& label) {
    const auto& name = *reinterpret_cast<const String*>(dialog + kBannerName);
    std::string thread = "none";
    if (const std::uintptr_t ftp = At(dialog + kBannerDownload); ftp != 0) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "done %u error 0x%x status ", *reinterpret_cast<const std::uint8_t*>(ftp + kFtpDone),
                      At(ftp + kFtpError));
        thread = buf + Quote(*reinterpret_cast<const String*>(ftp + kFtpStatus));
    }
    const std::uintptr_t surface = reinterpret_cast<Thiscall0>(kGetStaticSurface)(dialog + kBannerSurface, nullptr);
    void* direct = surface != 0 ? reinterpret_cast<void*>(static_cast<std::uintptr_t>(At(surface + kSurfaceDirectDraw)))
                                : nullptr;
    char dir[MAX_PATH] = {};
    char path[MAX_PATH * 2] = {};
    const char* dump = nullptr;
    const DWORD length = GetEnvironmentVariableA("S3RE_SCREEN_DUMP", dir, sizeof(dir));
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
    S3RE_LOG("lobby-script: banner %s: image %u %u %s; download %s; surface %s", label.c_str(), At(dialog + kBannerId),
             At(dialog + kBannerSecond), Quote(name).c_str(), thread.c_str(), surfaceText);
}

// "char C": C typed into an edit control (its OnChar).
void TypeChar(std::uintptr_t edit, unsigned char c) {
    CharMessage message{};
    message.type = kCharMessageType;
    message.key = c;
    message.character = c;
    const std::uint32_t handled = reinterpret_cast<OnCharFn>(kEditOnChar)(edit + kEditCharThis, nullptr, message);
    S3RE_LOG("lobby-script: char 0x%02x: OnChar returned %u", c, handled & 0xff);
}

// The created-group dialog shown modally over the lobby dialog (0: none).
std::uintptr_t ModalCreateGroupDialog(std::uintptr_t dialog) {
    const std::uintptr_t element = At(dialog + kScreenCaptured);
    if (element == 0) {
        return 0;
    }
    const std::uintptr_t created = element - 4 - At(game::vbtables::kCCreateGroupDialog + 4);
    return At(created + 4) == game::vbtables::kCCreateGroupDialog ? created : 0;
}

// Runs one step (the dialog is the current screen; a message box only for
// "box").
void RunStep(game::menus::CDrawThread* thread, std::uintptr_t dialog, const std::string& step) {
    std::string word;
    std::string rest;
    SplitStep(step, &word, &rest);
    if (word == "say") {
        SetEditText(dialog + kChatEdit, rest);
        reinterpret_cast<Thiscall1>(kOnSendChat)(dialog, nullptr, 0);
    } else if (word == "type") {
        SetEditText(dialog + kChatEdit, rest);
    } else if (word == "append") {
        const std::string text = EditText(dialog + kChatEdit);
        S3RE_LOG("lobby-script: the chat edit holds \"%s\"", text.c_str());
        SetEditText(dialog + kChatEdit, text + rest);
    } else if (word == "click") {
        for (const ButtonName& b : kButtons) {
            if (rest == b.name) {
                reinterpret_cast<Thiscall0>(kButtonClick)(dialog + b.offset, nullptr);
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
            const auto& player = Element<game::lobby::Player>(Vector(dialog + kPlayers), static_cast<std::uint32_t>(index),
                                                              kPlayerBytes);
            *reinterpret_cast<std::uint32_t*>(dialog + kSelectedPlayer) = player.id;
            return;
        }
        const std::uintptr_t handler = word == "cell" ? kOnChatPlayerCell
                                       : word == "selected" ? kOnChatPlayerSelected
                                                            : kOnChatPlayerSelection;
        reinterpret_cast<Thiscall2>(handler)(dialog, nullptr, 0, static_cast<std::uint32_t>(index));
    } else if (word == "private-open") {
        OpenPrivateChat(dialog, rest);
    } else if (word == "private-say") {
        const std::uint32_t slot = SlotArgument(&rest);
        SetEditText(dialog + kPrivateEdit + slot * kPrivateEditStep, rest);
        reinterpret_cast<Thiscall0>(kButtonClick)(dialog + kPrivateSend + slot * kPrivateSendStep, nullptr);
    } else if (word == "private-close") {
        const std::uint32_t slot = SlotArgument(&rest);
        const std::uintptr_t element = ButtonElement(dialog + kPrivateSend + slot * kPrivateSendStep);
        reinterpret_cast<Thiscall1>(kOnClosePrivateChat)(dialog, nullptr, static_cast<std::uint32_t>(element));
    } else if (word == "gcell") {
        // The group page's list cell functor for entry N (only when shown).
        const std::uint32_t n = static_cast<std::uint32_t>(std::atoi(rest.c_str()));
        if (n >= Vector(dialog + kThemes).length) {
            S3RE_LOG("lobby-script: the group page has no entry %u", n);
            return;
        }
        reinterpret_cast<Thiscall2>(kOnGroupListCell)(dialog, nullptr, 0, n);
    } else if (word == "modal-group" || word == "modal-third") {
        // (A modal CCreateGroupDialog shown) its name, then its OK functor;
        // or its third button.
        const std::uintptr_t created = ModalCreateGroupDialog(dialog);
        if (created == 0) {
            S3RE_LOG("lobby-script: no create-group dialog is shown (captured 0x%x)",
                     static_cast<unsigned>(At(dialog + kScreenCaptured)));
            return;
        }
        if (word == "modal-third") {
            reinterpret_cast<Thiscall0>(kButtonClick)(created + kCreateGroupThird, nullptr);
            return;
        }
        SetEditText(created + kCreateGroupName, rest);
        reinterpret_cast<Thiscall1>(kCreateGroupConfirm)(created, nullptr, 0);
    } else if (word == "char") {
        unsigned char c = rest.empty() ? ' ' : static_cast<unsigned char>(rest[0]);
        if (rest.size() == 4 && rest[0] == '\\' && rest[1] == 'x') {
            c = static_cast<unsigned char>(std::strtoul(rest.c_str() + 2, nullptr, 16));
        }
        TypeChar(dialog + kChatEdit, c);
    } else if (word == "option") {
        std::uint32_t button = 0;
        if (rest == "none") {
            button = kOptionNone;
        } else if (rest == "all") {
            button = kOptionAll;
        } else if (const int k = std::atoi(rest.c_str()); !rest.empty() && k >= 0 && k < static_cast<int>(kOptionBoxCount)) {
            button = kOptionBoxes + static_cast<std::uint32_t>(k) * kOptionBoxStep;
        }
        if (button == 0) {
            S3RE_LOG("lobby-script: no option box '%s'", rest.c_str());
            return;
        }
        reinterpret_cast<Thiscall0>(kButtonClick)(dialog + button, nullptr);
    } else if (word == "leave") {
        reinterpret_cast<Thiscall1>(kOnLeaveButton)(dialog, nullptr, 0);
    } else if (word == "box" || word == "box?") {
        // N 1 / 2: that button; none: the first the box has.
        const int n = std::atoi(rest.c_str());
        const std::uint32_t first = At(reinterpret_cast<std::uintptr_t>(thread->message_box) + kMessageBoxButtons[0]);
        const std::uint32_t second = At(reinterpret_cast<std::uintptr_t>(thread->message_box) + kMessageBoxButtons[1]);
        const std::uint32_t button = n == 1 ? first : n == 2 ? second : first != 0 ? first : second;
        if (button == 0) {
            S3RE_LOG("lobby-script: the message box has no button %d", n);
            return;
        }
        reinterpret_cast<Thiscall0>(kButtonClick)(button, nullptr);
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
    if (optional && !messageBox && (idle || (wantsBox && modal)) && GetTickCount() - s.lastStep >= kOptionalBoxMillis) {
        S3RE_LOG("lobby-script: step %u: %s: skipped (nothing shown)", static_cast<unsigned>(s.next + 1),
                 s.steps[s.next].c_str());
        ++s.next;
        return true;
    }
    if (lastDone && s.leaving) {
        if (messageBox) {
            // A box on the way out (the lost connection's): logged and
            // confirmed with its first button, as a person would.
            if (++s.frames < kSettleFrames || GetTickCount() - s.lastStep < kStepMillis) {
                return true;
            }
            s.frames = 0;
            const std::uint32_t first = At(reinterpret_cast<std::uintptr_t>(thread->message_box) + kMessageBoxButtons[0]);
            const std::uint32_t second = At(reinterpret_cast<std::uintptr_t>(thread->message_box) + kMessageBoxButtons[1]);
            const std::uint32_t text = At(reinterpret_cast<std::uintptr_t>(thread->message_box) + kMessageBoxText);
            S3RE_LOG("lobby-script: leaving: a message box in menu state %u: %s; clicking its first button",
                     thread->menuState,
                     text != 0 ? Quote(*reinterpret_cast<const String*>(static_cast<std::uintptr_t>(text) + kStaticTextString)).c_str()
                               : "(no text)");
            s.lastStep = GetTickCount();
            reinterpret_cast<Thiscall0>(kButtonClick)(first != 0 ? first : second, nullptr);
            return true;
        }
        if (thread->menuState == kStateLobby || !idle) {
            s.frames = 0;
            return true;
        }
        // The last step left the lobby (the exit button, a lost connection).
        if (++s.frames < kSettleFrames || GetTickCount() - s.lastStep < kStepMillis) {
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
    const DWORD wanted = pause ? std::max<DWORD>(kStepMillis, static_cast<DWORD>(std::atoi(s.steps[s.next].c_str() + 5)))
                               : kStepMillis;
    if (++s.frames < kSettleFrames || GetTickCount() - s.lastStep < wanted) {
        return true;
    }
    s.frames = 0;
    // The dialog: the current screen, or with a message box the screen
    // under it (the lobby dialog stays the current screen).
    const std::uintptr_t dialog = reinterpret_cast<std::uintptr_t>(thread->current_screen);
    if (At(dialog) != game::vtables::kCLobbyDialog) {
        S3RE_LOG("lobby-script: the screen is not the lobby dialog (vtable 0x%x); stopped", At(dialog));
        s.done = true;
        return false;
    }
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
        s.lastStep = GetTickCount() - kStepMillis;  // the next step may follow right away
        return true;
    }
    char when[64];
    std::snprintf(when, sizeof(when), "before step %u", static_cast<unsigned>(index + 1));
    Dump(dialog, when);
    S3RE_LOG("lobby-script: step %u: %s", static_cast<unsigned>(index + 1), step.c_str());
    s.lastStep = GetTickCount();
    s.leaving = s.leaving || step == "click exit" || step == "say /s3re vanish";
    RunStep(thread, dialog, step);  // may run a message box (this function runs again inside)
    S3RE_LOG("lobby-script: step %u returned", static_cast<unsigned>(index + 1));
    s.lastStep = GetTickCount();
    return true;
}

}  // namespace s3re::tooling
