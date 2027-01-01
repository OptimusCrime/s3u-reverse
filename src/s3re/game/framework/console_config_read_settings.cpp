// The settings the game keeps in the registry, read at the start; GameConfig::WriteSettings (game_config_registry.cpp)
// is the counterpart (the original's Dirk\ConsoleInit.cpp).

#include "game/framework/console_config_read_settings.h"
#include "containers/vector.h"
#include "game/framework/game_config_registry.h"
#include "system/program.h"
#include "system/registry.h"

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "game/framework/exceptions.h"

#include <cstdint>
#include <initializer_list>
#include <string>
#include <memory>

namespace s3re::game::config_registry {

namespace {

constexpr std::uint32_t kKeyAllAccess = 0xF003F;  // KEY_ALL_ACCESS (raw-ok: an access mask)
constexpr std::uint32_t kUserNameBytes = 0x400;

constexpr std::int32_t kMaxResolution = 2;  // screen layouts 0..2
constexpr std::uint32_t kDefaultFogSpeed = 7;
constexpr std::uint32_t kDefaultScrollSpeed = 5;
constexpr std::int32_t kMinScrollSpeed = 1;
constexpr std::int32_t kMaxScrollSpeed = 10;
constexpr std::uint32_t kDefaultSoundFormat = 1;
constexpr std::int32_t kMaxMessageLevel = 9;
constexpr std::uint32_t kGameZoneMask = 0x1ff;
// The sets of graphics files (CGraphicsData::Open) by the add-ons found.
constexpr std::uint32_t kGroupSetMission = 2;
constexpr std::uint32_t kGroupSetPlus = 3;
constexpr std::uint32_t kGroupSetMissionAndPlus = 4;

bool ValueExists(framework::CRegistryKey* key, const std::string& name) { return key->ValueExists(name.c_str()); }

// One number; false if the value does not exist.
bool ReadDword(framework::CRegistryKey* key, const std::string& valueName, std::uint32_t* value) {
    if (!ValueExists(key, valueName)) {
        return false;
    }
    *value = key->QueryDword(&valueName);
    return true;
}

void ReadString(framework::CRegistryKey* key, const std::string& valueName, std::string* target) {
    if (ValueExists(key, valueName)) {
        *target = key->QueryString(&valueName);
    }
}

// A flag: any number but 0 sets it.
void ReadFlag(framework::CRegistryKey* key, const std::string& valueName, std::uint8_t* flag) {
    std::uint32_t value = 0;
    if (ReadDword(key, valueName, &value)) {
        *flag = value != 0 ? 1 : 0;
    }
}

void ReadNumber(framework::CRegistryKey* key, const std::string& valueName, std::uint32_t* number) {
    std::uint32_t value = 0;
    if (ReadDword(key, valueName, &value)) {
        *number = value;
    }
}

bool IsOneOf(std::uint32_t value, std::initializer_list<std::uint32_t> allowed) {
    for (const std::uint32_t a : allowed) {
        if (value == a) {
            return true;
        }
    }
    return false;
}

void ReadUserName(GameConfig* self) {
    char buffer[kUserNameBytes];
    std::uint32_t size = kUserNameBytes;
    if (NameOfUser(buffer, &size) == 0) {
        return;
    }
    self->player_name = buffer;
}

// Everything but the index servers. The first error ends it; what was read until then stays.
void ReadValues(GameConfig* self, framework::CRegistryKey* key) {
    key->Open(LocalMachineKey(), g_settingsKeyPath.c_str(), kKeyAllAccess);
    self->ReadSerial();
    ReadString(key, g_playerNameValueName, &self->player_name);
    ReadFlag(key, g_clanFlagValueName, &self->clan_flag);

    std::uint32_t value = 0;
    if (ReadDword(key, g_noAlphaValueName, &value) && value != 0) {
        self->bytes58[2] = 0;
        self->bytes58[3] = 0;
        self->bytes58[5] = 0;
    }
    if (ReadDword(key, g_noFlipValueName, &value) && value != 0) {
        self->bytes58[2] = 1;
    }
    if (ReadDword(key, g_systemBackBufferValueName, &value) && value != 0) {
        self->bytes58[2] = 1;
        self->bytes58[3] = 1;
    }
    ReadFlag(key, g_waitVBlankValueName, &self->bytes58[4]);
    ReadFlag(key, g_gdiMouseValueName, &self->bytes58[1]);

    ReadNumber(key, g_resolutionValueName, &self->screen_layout);
    if (static_cast<std::int32_t>(self->screen_layout) < 0 ||
        static_cast<std::int32_t>(self->screen_layout) > kMaxResolution) {
        self->screen_layout = 0;
    }
    std::uint32_t& fogSpeed = self->fog_speed;
    ReadNumber(key, g_fogSpeedValueName, &fogSpeed);
    if (!IsOneOf(fogSpeed, {1, 3, 7, 15})) {
        fogSpeed = kDefaultFogSpeed;
    }
    std::uint32_t& scrollMode = self->scroll_mode;
    ReadNumber(key, g_scrollModeValueName, &scrollMode);
    if (!IsOneOf(scrollMode, {0, 1})) {
        scrollMode = 0;
    }
    std::uint32_t& scrollSpeed = self->scroll_speed;
    ReadNumber(key, g_scrollSpeedValueName, &scrollSpeed);
    // A mistake of the original, kept: the check can never be true (below 1 and above 10).
    if (static_cast<std::int32_t>(scrollSpeed) < kMinScrollSpeed &&
        static_cast<std::int32_t>(scrollSpeed) > kMaxScrollSpeed) {
        scrollSpeed = kDefaultScrollSpeed;
    }
    std::uint32_t& buildHelp = self->build_help;
    ReadNumber(key, g_buildHelpValueName, &buildHelp);
    if (!IsOneOf(buildHelp, {0, 1})) {
        buildHelp = 1;
    }
    std::uint32_t& soundFormat = self->sound_format;
    ReadNumber(key, g_soundFormatValueName, &soundFormat);
    if (!IsOneOf(soundFormat, {1, 2, 4})) {
        soundFormat = kDefaultSoundFormat;
    }
    ReadFlag(key, g_cdAudioValueName, &self->bytes58[6]);
    // The same value again: above 1 it sets a second flag.
    if (ReadDword(key, g_cdAudioValueName, &value)) {
        self->bytes58[7] = value > 1 ? 1 : 0;
    }
    ReadFlag(key, g_introValueName, &self->unk060[0]);
    std::uint32_t& videoFormat = self->video_format;
    ReadNumber(key, g_videoFormatValueName, &videoFormat);
    if (!IsOneOf(videoFormat, {0, 1})) {
        videoFormat = 0;
    }
    ReadNumber(key, g_messageLevelValueName, &self->notification_level);
    if (static_cast<std::int32_t>(self->notification_level) < 0 ||
        static_cast<std::int32_t>(self->notification_level) > kMaxMessageLevel) {
        self->notification_level = kMaxMessageLevel;
    }
    ReadNumber(key, g_gameZoneSelectionValueName, &self->game_zone_selection);
    self->game_zone_selection &= kGameZoneMask;
    ReadFlag(key, g_firstLogonValueName, &self->first_logon);
    ReadString(key, g_fontValueName, &self->font_name);
    ReadNumber(key, g_fontSizeValueName, &self->font_size);
    ReadNumber(key, g_bannerIdValueName, &self->banner_ids[0]);
    ReadNumber(key, g_bannerSubIdValueName, &self->banner_ids[1]);

    ReadFlag(key, g_missionValueName, &self->has_mission_cd);
    if (self->has_mission_cd != 0 && g_gfxGroupSet == 0) {
        g_gfxGroupSet = kGroupSetMission;
    }
    ReadFlag(key, g_plusValueName, &self->has_amazons);
    if (self->has_amazons != 0) {
        if (g_gfxGroupSet == 0) {
            g_gfxGroupSet = kGroupSetPlus;
        }
        if (self->has_amazons != 0 && g_gfxGroupSet == kGroupSetMission) {
            g_gfxGroupSet = kGroupSetMissionAndPlus;
        }
    }
    ReadFlag(key, g_goldValueName, &self->gfx_group61);
    ReadFlag(key, g_tipsAndTricksValueName, &self->tips_and_tricks);
    ReadFlag(key, g_newbieValueName, &self->newbie);

    ReadNumber(key, g_languageValueName, &self->registry_language);
    // The system's language number to the game's own.
    switch (self->registry_language) {
    case 7: self->registry_language = 0; break;
    case 9: self->registry_language = 1; break;
    case 12: self->registry_language = 3; break;
    case 15: self->registry_language = 4; break;
    default: self->registry_language = 0xffffffffu; break;
    }
    self->ReadCampaigns();
}

void ReadIndexServerValues(framework::CRegistryKey* key, containers::Vector<std::string>& servers) {
    key->Open(LocalMachineKey(), g_indexServerKeyPath.c_str(), kKeyAllAccess);
    const auto count = static_cast<std::int32_t>(key->GetValueCount());
    for (std::int32_t i = 0; i < count; ++i) {
        servers.Append(key->GetValueInfo(static_cast<std::uint32_t>(i)).name);
    }
}

void ReadIndexServers(GameConfig* self, framework::CRegistryKey* key) {
    self->index_servers.Clear();
    try {
        ReadIndexServerValues(key, self->index_servers);
    } catch (framework::CHResult* caught) {
        self->index_servers.Clear();
        const std::unique_ptr<framework::CHResult> owned(caught);
    }
}

}  // namespace

}  // namespace s3re::game::config_registry

namespace s3re::game {

using namespace config_registry;

// At startup, reads the settings (player name, graphics and sound options, scroll and fog speeds, the installed
// add-ons, the language, the campaign progress and the lobby's index servers) and corrects values out of range. An
// invalid serial is cleared and marked to be stored again.
void GameConfig::ReadSettings() {
    framework::CRegistryKey key;
    ReadUserName(this);
    try {
        ReadValues(this, &key);
    } catch (framework::CHResult* caught) {
        const std::unique_ptr<framework::CHResult> owned(caught);
    }
    key.Close();

    if (!IsValidSerial(&serial)) {
        serial_unencoded = 1;
        serial = texts::kEmpty.c_str();
    }

    ReadIndexServers(this, &key);
    key.Close();
    if (index_servers.empty()) {
        index_servers.Append(g_defaultIndexServer);
    }
}

}  // namespace s3re::game
