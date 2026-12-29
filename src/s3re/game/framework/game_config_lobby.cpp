// Members of the game's configuration object (g_config 0x7a7af0, struct
// GameConfig in game/globals.h; Dirk\ConsoleInit.cpp, wip/console-r13) that
// store the serial number and the lobby login. All thiscall; each
// "assign" is std::string::assign(x, 0, npos) inlined (as 0x401d60 does
// it: shares x's buffer when it can, else copies).
//
// GameConfig::SetSerial (0x00411bc0): (const std::string& serial) ret 4:
//   serial (+4) = serial, serial_unencoded (+0) = 1, then WriteSettings
//   0x40f4a0 (which stores it encoded). Callers: the main menu's serial
//   check (CMainMenu::CheckSerialNumber) and two lobby functions. Was
//   App_sub_411bc0.
// GameConfig::SetLobbyLogin (0x00412380): (bool flag, const std::string& a,
//   const std::string& b, bool c) ret 0x10: +0x98 = flag, +0x9c = a, +0xac
//   = b, +0xbc = c; with the flag, first_logon (+0x6c) = 0. Callers: lobby
//   and menu code (the logon and game-launch dialogs, Menus::CDrawThread::
//   OnGameEnded). Was App_sub_412380.
// GameConfig::GetLobbyLogin (0x004125c0): (std::string* a, std::string* b,
//   bool* c) ret 0xc -> AL = +0x98: *a = +0x9c, *b = +0xac, *c = +0xbc. The
//   rest of EAX is the caller's in the original (ours: zero-extended).
//   Caller: CConsoleThread::vf04. Was App_sub_4125c0.

#include "game/globals.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "game/framework/game_config_registry.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uintptr_t kWriteSettings = 0x0040f4a0;  // GameConfig::WriteSettings (ours)

void AssignWhole(msvc6::String* target, const msvc6::String* source) {
    msvc6::String_AssignSubstr(target, nullptr, source, 0, msvc6::detail::Npos());
}

}  // namespace

// Purpose: Takes a newly entered serial number and stores the settings
// (with the serial, encoded) in the registry.
void __fastcall GameConfig_SetSerial(GameConfig* self, void*, const msvc6::String* serial) {
    AssignWhole(&self->serial, serial);
    self->serial_unencoded = 1;
    self->WriteSettings();
}

// Purpose: Remembers the online lobby's login (probably the account name and
// password and two flags) for the next time.
void __fastcall GameConfig_SetLobbyLogin(GameConfig* self, void*, std::uint32_t flag, const msvc6::String* a,
                                         const msvc6::String* b, std::uint32_t c) {
    self->byte98 = static_cast<std::uint8_t>(flag);
    AssignWhole(&self->string9c, a);
    AssignWhole(&self->stringAC, b);
    self->byteBC = static_cast<std::uint8_t>(c);
    if (static_cast<std::uint8_t>(flag) != 0) {
        self->first_logon = 0;
    }
}

// Purpose: Gives the online lobby's stored login to the startup code.
std::uint32_t __fastcall GameConfig_GetLobbyLogin(const GameConfig* self, void*, msvc6::String* a,
                                                  msvc6::String* b, std::uint8_t* c) {
    AssignWhole(a, &self->string9c);
    AssignWhole(b, &self->stringAC);
    *c = self->byteBC;
    return self->byte98;
}

using SetSerialFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx, const msvc6::String* serial);
S3RE_HOOK(0x00411bc0, GameConfig_SetSerial, decltype(&GameConfig_SetSerial), Original_GameConfig_SetSerial, GameConfig_SetSerial);
using SetLoginFn = decltype(&GameConfig_SetLobbyLogin);
S3RE_HOOK(0x00412380, GameConfig_SetLobbyLogin, SetLoginFn, Original_GameConfig_SetLobbyLogin,
          GameConfig_SetLobbyLogin);
using GetLoginFn = decltype(&GameConfig_GetLobbyLogin);
S3RE_HOOK(0x004125c0, GameConfig_GetLobbyLogin, GetLoginFn, Original_GameConfig_GetLobbyLogin,
          GameConfig_GetLobbyLogin);

}  // namespace s3re::game
