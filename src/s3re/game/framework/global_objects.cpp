// The game's global objects: created before WinMain, destroyed at the end of the program (global_objects.h).
//
// The compiler gave each of the original's globals up to four small functions (construct it, register its destructor,
// destroy it, and the table's entry that calls the first two): 3,675 objects, of which 3,493 have no reader. These
// are the others (re/dropped_functions.txt lists the functions).

#include "containers/vector.h"
#include "game/framework/global_objects.h"

#include "game/ai/ai_layout.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "msvc6/game_heap.h"
#include "msvc6/random.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <string>

namespace s3re::game {

ai::AiAgentData* AI_Census_Construct(ai::AiAgentData* self);     // ai/ai_census.cpp
ai::AiGroupOrders* AI_Army_Army(ai::AiGroupOrders* self);        // ai/ai_army_groups.cpp
ai::AiArmyState* AI_ArmyState_ArmyState(ai::AiArmyState* self);  // ai/ai_army_groups.cpp

// The registry's keys and values, file names, folders: the original constructed them at start-up too.
const std::string g_patchBaseKey = "Software\\BlueByte\\Siedler3\\1.0";
const std::string g_patchFileValueName = "FileName";
const std::string g_patchDoneValueName = "Installed";
const std::string g_patchInPatchValueName = "InPatch";
const std::string g_patchKeyNameValueName = "KeyName";
const std::string g_patchValue7a7758Name = "Version";
const std::string g_patchConvertValueName = "Convert";
const std::string g_updateExeName = "update.exe";
const std::string g_s3ExeName = "s3.exe";
const std::string g_fileConvertExeName = "fileconvert.exe";
const std::string g_convertGfxArgument = "gfx";
const std::string g_appMutexName = "MutexSiedler3";
const std::string g_settingsBaseKey = "Software\\BlueByte\\Siedler3\\1.0";
const std::string g_serialValueName = "SingleNumber";
const std::string g_playerNameValueName = "Playername";
const std::string g_noFlipValueName = "NoFlip";
const std::string g_noAlphaValueName = "NoAlpha";
const std::string g_waitVBlankValueName = "WaitVBlank";
const std::string g_systemBackBufferValueName = "SystemBackBuffer";
const std::string g_gdiMouseValueName = "GDIMouse";
const std::string g_resolutionValueName = "Resolution";
const std::string g_fogSpeedValueName = "FogSpeed";
const std::string g_scrollModeValueName = "ScrollMode";
const std::string g_scrollSpeedValueName = "ScrollSpeed";
const std::string g_buildHelpValueName = "BuildHelp";
const std::string g_soundFormatValueName = "SoundFormat";
const std::string g_cdAudioValueName = "CDAudio";
const std::string g_videoFormatValueName = "VideoFormat";
const std::string g_introValueName = "Intro";
const std::string g_messageLevelValueName = "MessageLevel";
const std::string g_gameZoneSelectionValueName = "GameZoneSelection";
const std::string g_firstLogonValueName = "FirstLogon";
const std::string g_fontValueName = "Font";
const std::string g_fontSizeValueName = "FontSize";
const std::string g_clsidKeyPath = "CLSID\\{0e9f8400-d9a5-11cf-8f4d00804880b189}";
const std::string g_seedValueName = "Seed";
const std::string g_bannerIdValueName = "BannerId";
const std::string g_bannerSubIdValueName = "BannerSubId";
const std::string g_missionValueName = "Mission";
const std::string g_plusValueName = "Plus";
const std::string g_goldValueName = "Gold";
const std::string g_languageValueName = "Language";
const std::string g_campaignsValueName = "Campaigns";
const std::string g_campaignsPlusValueName = "CampaignsPlus";
const std::string g_tipsAndTricksValueName = "Tips&Tricks";
const std::string g_clanFlagValueName = "ClanFlag";
const std::string g_newbieValueName = "Newbie";
const std::string g_defaultIndexServer = "siedler3svr.bluebyte.de:3344";
const std::string g_randomMapName = "Random";
const std::string g_amazonsCdMarker = "S3Qota1.DAT";
const std::string g_randomMapFolder = "Random";
const std::string g_mapDirSingle = "Single";
const std::string g_mapDirMulti = "Multi";
const std::string g_mapDirUser = "User";
const std::string g_mapDirSavedMulti = "Save\\Multi";
const std::string g_tutorialMapName = "Tutorial\\t1.map";
const std::string g_patchesKeyPath = g_patchBaseKey + "\\Patches";
const std::string g_settingsKeyPath = g_settingsBaseKey + "\\General";
const std::string g_indexServerKeyPath = g_settingsBaseKey + "\\Index Server";

PlayerInfo g_playerInfo[20];

namespace {

constexpr std::size_t kStages = 4;               // the AI's population stages with a slope
constexpr std::int32_t kFirstEnemySearch = 500;  // (AI::RunMilitary sets it again)

// The texts the network code uses too, and the game's folder.
std::initializer_list<std::string*> VariableTexts() {
    static const std::initializer_list<std::string*> kTexts = {
        &g_savedGameName,         &g_ftpBaseKey,          &g_ftpPatchIdValueName, &g_ftpFileNameValueName,
        &g_ftpInstalledValueName, &g_ftpVersionValueName, &g_ftpPatchesKeyPath,   &g_gameFolder};
    return kTexts;
}

void CreateTexts() {
    for (std::string* const text : VariableTexts()) {
        ::new (text) std::string;
    }
    g_savedGameName = "Saved Game";
    g_ftpBaseKey = "Software\\BlueByte\\Siedler3\\1.0";
    g_ftpPatchIdValueName = "PatchId";
    g_ftpFileNameValueName = "FileName";
    g_ftpInstalledValueName = "Installed";
    g_ftpVersionValueName = "Version";
    g_ftpPatchesKeyPath = g_ftpBaseKey.get() + "\\Patches";
}

void DestroyTexts() {
    for (std::string* const text : VariableTexts()) {
        std::destroy_at(text);
    }
}

// How many more of something are wanted per additional settler, for each population stage; stored last stage first.
// (Calculated in double and stored as float, as the original's x87 code does.)
template <typename Wanted>
void SetSlopes(float (&slopes)[kStages], const Wanted (&wanted)[kStages + 1]) {
    for (std::size_t stage = 0; stage < kStages; ++stage) {
        const int more = wanted[stage + 1] - wanted[stage];
        const int settlers = g_aiPopulationStages[stage + 1] - g_aiPopulationStages[stage];
        slopes[kStages - 1 - stage] = static_cast<float>(static_cast<double>(more) / static_cast<double>(settlers));
    }
}

void SetComputerPlayersSlopes() {
    constexpr std::size_t kRaces = 4;
    SetSlopes(g_aiResidenceSlopes.get(), g_aiWantedCarriers.get());
    for (std::size_t race = 0; race < kRaces; ++race) {  // (the last race first; the stocks after the workers)
        SetSlopes(g_aiWoodcutterSlopes[2 * kRaces - 1 - race], g_aiWantedWoodStock[race]);
        SetSlopes(g_aiWoodcutterSlopes[kRaces - 1 - race], g_aiWantedWoodcutters[race]);
        SetSlopes(g_aiStonecutterSlopes[2 * kRaces - 1 - race], g_aiWantedStoneStock[race]);
        SetSlopes(g_aiStonecutterSlopes[kRaces - 1 - race], g_aiWantedStonecutters[race]);
    }
}

void CreateComputerPlayersObjects() {
    SetComputerPlayersSlopes();
    AI_Census_Construct(&g_aiCensus);
    g_aiCommandSender->InitBattleSpellSlots();
    g_aiEnemySearch = kFirstEnemySearch;
    AI_ArmyState_ArmyState(&g_aiArmyState);
    AI_Army_Army(&g_aiGroupOrders);
}

}  // namespace

// Purpose: Constructs the game's global objects, before WinMain.
void CreateGlobalObjects() {
    CreateTexts();
    ::new (&g_config.get()) GameConfig();
    ::new (&g_gameSettings.get()) GameSettings();
    CreateComputerPlayersObjects();
    g_skipListRandomBits = msvc6::Rand();
}

// Purpose: Destroys the game's global objects at the end of the program.
void DestroyGlobalObjects() {
    g_cdAudio.CloseDevice();
    g_gameSettings->~GameSettings();
    g_config->~GameConfig();
    DestroyTexts();
}

}  // namespace s3re::game
