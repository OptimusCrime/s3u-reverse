// The plain field accessors of the game's configuration and of a few other classes.

#include "containers/vector.h"
#include "game/framework/main_window_layout.h"
#include "game/globals.h"
#include "game/graphics/text_surface.h"
#include "game/net/ftp_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "game/call.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

std::uint32_t GameConfig::Language() const { return language; }

// The setting for scrolling: with the right button (0) or at the screen's edges (1).
std::uint32_t GameConfig::ScrollMode() const { return scroll_mode; }

// The scrolling speed set by the player.
std::uint32_t GameConfig::ScrollSpeed() const { return scroll_speed; }

// Whether the best building sites are marked (setting "BuildHelp").
std::uint32_t GameConfig::BuildHelp() const { return build_help; }

// The bits per pixel of the menus' display mode.
std::uint32_t GameConfig::ColorBits() const { return color_bits; }

// The sound format (1, 2 or 4; CSoundData::Open's format).
std::uint32_t GameConfig::GetSoundFormat() const { return sound_format; }

// The map or savegame the game settings start.
s3re::game::fileformats::CMapFile* GameSettings::GetMapFile() const { return map_file.get(); }

std::uint32_t GameConfig::GetDisplayWidth() const { return window_width; }

std::uint32_t GameConfig::GetDisplayHeight() const { return window_height; }

// The bytes per row of a text surface.
std::uint32_t CTextSurface::GetPitch() const { return pitch; }

// The code of the error an FTP thread caught.
std::uint32_t menus::CFTPThread::GetError() const { return error; }

void GameConfig::SetLanguage(std::uint32_t value) { language = value; }

// Whether the game's files are copied to the swap file: 1 never, 2 always.
void GameConfig::SetDetachFlags(std::uint32_t value) { detach_flags = value; }

bool GameConfig::HasDirectDraw() const { return has_direct_draw != 0; }

// Whether the right mouse button is held with the cursor clipped.
bool CSiedlerMainWindow::IsRightButtonHeld() const { return clip_button_held != 0; }

// The setting "Intro": whether the films at the start are shown.
std::uint32_t GameConfig::ShowsIntro() const { return unk060[0]; }

bool GameConfig::HasDirectInput() const { return has_direct_input != 0; }

// Whether the network works (CheckWinsock).
std::uint32_t GameConfig::NetworkWorks() const { return winsock_works; }

// The setting "ClanFlag".
std::uint32_t GameConfig::ClanFlag() const { return clan_flag; }

// Whether the program was started with -messe.
std::uint32_t GameConfig::IsFairVersion() const { return bytes58[0]; }

// The setting "GDIMouse": the system's own mouse pointer.
std::uint32_t GameConfig::UsesGdiMouse() const { return bytes58[1]; }

std::uint32_t GameConfig::Byte5A() const { return bytes58[2]; }

std::uint32_t GameConfig::Byte5B() const { return bytes58[3]; }

// The setting "WaitVBlank".
std::uint32_t GameConfig::WaitsForVerticalBlank() const { return bytes58[4]; }

std::uint32_t GameConfig::Byte5D() const { return bytes58[5]; }

// The setting "CDAudio": music from the CD.
std::uint32_t GameConfig::PlaysCdAudio() const { return bytes58[6]; }

// The setting "CDAudio" above 1.
std::uint32_t GameConfig::CdAudioAbove1() const { return bytes58[7]; }

// The setting "FirstLogon".
std::uint32_t GameConfig::FirstLogon() const { return first_logon; }

// The setting "Tips&Tricks".
std::uint32_t GameConfig::ShowsTips() const { return tips_and_tricks; }

void GameConfig::SetClanFlag(std::uint32_t value) { clan_flag = static_cast<std::uint8_t>(value); }

void GameConfig::SetNewbie(std::uint32_t value) { newbie = static_cast<std::uint8_t>(value); }

// The addresses of the lobby's index servers.
const containers::Vector<std::string>& GameConfig::IndexServers() const { return index_servers; }

// The player's name.
const std::string* GameConfig::PlayerName() const { return &player_name; }

// The base height of the dialog fonts (15 unless the registry says otherwise, probably).
std::uint32_t GameConfig::FontSize() const { return font_size; }

// Looks for the game CD `which` (or a group of them, -1..-3); the CD found is not told.
bool GameConfig::FindCDByValue(std::int32_t which) { return FindCD(&which); }

S3RE_METHOD(0x004120a0, GameConfig::Language);
S3RE_METHOD(0x00412310, GameConfig::ScrollMode);
S3RE_METHOD(0x00412320, GameConfig::ScrollSpeed);
S3RE_METHOD(0x00412330, GameConfig::BuildHelp);
S3RE_METHOD(0x00412370, GameConfig::ColorBits);
S3RE_METHOD(0x00412350, GameConfig::GetDisplayWidth);
S3RE_METHOD(0x00412360, GameConfig::GetDisplayHeight);
S3RE_METHOD(0x004120b0, GameConfig::SetLanguage);
S3RE_METHOD(0x004120c0, GameConfig::SetDetachFlags);
S3RE_METHOD(0x004120d0, GameConfig::HasDirectDraw);
S3RE_METHOD(0x004120f0, GameConfig::HasDirectInput);
S3RE_METHOD(0x00412100, GameConfig::NetworkWorks);
S3RE_METHOD(0x00412270, GameConfig::ClanFlag);
S3RE_METHOD(0x00412290, GameConfig::IsFairVersion);
S3RE_METHOD(0x004122a0, GameConfig::UsesGdiMouse);
S3RE_METHOD(0x004122b0, GameConfig::Byte5A);
S3RE_METHOD(0x004122c0, GameConfig::Byte5B);
S3RE_METHOD(0x004122e0, GameConfig::WaitsForVerticalBlank);
S3RE_METHOD(0x004122d0, GameConfig::Byte5D);
S3RE_METHOD(0x00412810, GameConfig::PlaysCdAudio);
S3RE_METHOD(0x00412820, GameConfig::CdAudioAbove1);
S3RE_METHOD(0x00412800, GameConfig::FirstLogon);
S3RE_METHOD(0x00414020, GameConfig::ShowsTips);
S3RE_METHOD(0x00412280, GameConfig::SetClanFlag);
S3RE_METHOD(0x00414040, GameConfig::SetNewbie);
S3RE_METHOD(0x00412110, GameConfig::IndexServers);
S3RE_METHOD(0x00412120, GameConfig::PlayerName);
S3RE_METHOD(0x004131a0, GameConfig::FontSize);
S3RE_METHOD(0x004131b0, GameConfig::FindCDByValue);

}  // namespace s3re::game
