// The game's global objects: created before WinMain, destroyed at the end of the program (global_objects.h).
//
// The compiler gave each of the original's globals up to four small functions (construct it, register its destructor,
// destroy it, and the table's entry that calls the first two): 3,675 objects, of which 3,493 have no reader. These
// are the others (re/dropped_functions.txt lists the functions).

#include "game/framework/global_objects.h"

#include "game/ai/ai_layout.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "msvc6/game_heap.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/string.h"
#include "watcom/vector_lifetime.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {
std::uint32_t Crt_rand();  // msvc6/crt_random.cpp
}  // namespace s3re::msvc6

namespace s3re::msvc6::old_ios {
void Host_InitCout();  // msvc6/host_crt_iostream.cpp
void Host_InitCoutIostreamInit();
void Host_InitCerr();
void Host_InitCerrIostreamInit();
}  // namespace s3re::msvc6::old_ios

namespace s3re::watcom {
SkipNonTempBase* SkipDictConstructor_616020(SkipNonTempBase* self, std::uint32_t probability,
                                            std::uint32_t levels);  // watcom/skiplist_base.cpp
std::uint32_t SkipListDestructor_616050(SkipNonTempBase* self);     // watcom/skiplist_dicts.cpp
}  // namespace s3re::watcom

namespace s3re::game {

ai::AiAgentData* AI_Census_Construct(ai::AiAgentData* self);     // ai/ai_census.cpp
ai::AiGroupOrders* AI_Army_Army(ai::AiGroupOrders* self);        // ai/ai_army_groups.cpp
ai::AiArmyState* AI_ArmyState_ArmyState(ai::AiArmyState* self);  // ai/ai_army_groups.cpp
namespace credits {
void* Credits_FontCache_Destroy(TextStyle** self);  // ui/credits_layout.cpp
}  // namespace credits

namespace {

using msvc6::String;

constexpr std::size_t kStages = 4;                // the AI's population stages with a slope
constexpr std::int32_t kFirstEnemySearch = 500;  // (AI::RunMilitary sets it again)

// A global text: a registry key or value, a file name, a folder.
struct GlobalText {
    String& variable;
    const char* text;
};

// A registry key below another one.
struct GlobalSubkey {
    String& variable;
    const String& parent;
    const char* name;
};

const GlobalText* GlobalTexts(std::size_t* count) {
    static const GlobalText kTexts[] = {
        {g_patchBaseKey.get(), "Software\\BlueByte\\Siedler3\\1.0"},
        {g_patchFileValueName.get(), "FileName"},
        {g_patchDoneValueName.get(), "Installed"},
        {g_patchInPatchValueName.get(), "InPatch"},
        {g_patchKeyNameValueName.get(), "KeyName"},
        {g_patchValue7a7758Name.get(), "Version"},
        {g_patchConvertValueName.get(), "Convert"},
        {g_updateExeName.get(), "update.exe"},
        {g_s3ExeName.get(), "s3.exe"},
        {g_fileConvertExeName.get(), "fileconvert.exe"},
        {g_convertGfxArgument.get(), "gfx"},
        {g_appMutexName.get(), "MutexSiedler3"},
        {g_settingsBaseKey.get(), "Software\\BlueByte\\Siedler3\\1.0"},
        {g_serialValueName.get(), "SingleNumber"},
        {g_playerNameValueName.get(), "Playername"},
        {g_noFlipValueName.get(), "NoFlip"},
        {g_noAlphaValueName.get(), "NoAlpha"},
        {g_waitVBlankValueName.get(), "WaitVBlank"},
        {g_systemBackBufferValueName.get(), "SystemBackBuffer"},
        {g_gdiMouseValueName.get(), "GDIMouse"},
        {g_resolutionValueName.get(), "Resolution"},
        {g_fogSpeedValueName.get(), "FogSpeed"},
        {g_scrollModeValueName.get(), "ScrollMode"},
        {g_scrollSpeedValueName.get(), "ScrollSpeed"},
        {g_buildHelpValueName.get(), "BuildHelp"},
        {g_soundFormatValueName.get(), "SoundFormat"},
        {g_cdAudioValueName.get(), "CDAudio"},
        {g_videoFormatValueName.get(), "VideoFormat"},
        {g_introValueName.get(), "Intro"},
        {g_messageLevelValueName.get(), "MessageLevel"},
        {g_gameZoneSelectionValueName.get(), "GameZoneSelection"},
        {g_firstLogonValueName.get(), "FirstLogon"},
        {g_fontValueName.get(), "Font"},
        {g_fontSizeValueName.get(), "FontSize"},
        {g_clsidKeyPath.get(), "CLSID\\{0e9f8400-d9a5-11cf-8f4d00804880b189}"},
        {g_seedValueName.get(), "Seed"},
        {g_bannerIdValueName.get(), "BannerId"},
        {g_bannerSubIdValueName.get(), "BannerSubId"},
        {g_missionValueName.get(), "Mission"},
        {g_plusValueName.get(), "Plus"},
        {g_goldValueName.get(), "Gold"},
        {g_languageValueName.get(), "Language"},
        {g_campaignsValueName.get(), "Campaigns"},
        {g_campaignsPlusValueName.get(), "CampaignsPlus"},
        {g_tipsAndTricksValueName.get(), "Tips&Tricks"},
        {g_clanFlagValueName.get(), "ClanFlag"},
        {g_newbieValueName.get(), "Newbie"},
        {g_defaultIndexServer.get(), "siedler3svr.bluebyte.de:3344"},
        {g_randomMapName.get(), "Random"},
        {g_savedGameName.get(), "Saved Game"},
        {g_ftpBaseKey.get(), "Software\\BlueByte\\Siedler3\\1.0"},
        {g_ftpPatchIdValueName.get(), "PatchId"},
        {g_ftpFileNameValueName.get(), "FileName"},
        {g_ftpInstalledValueName.get(), "Installed"},
        {g_ftpVersionValueName.get(), "Version"},
        {g_amazonsCdMarker.get(), "S3Qota1.DAT"},
        {g_randomMapFolder.get(), "Random"},
        {g_mapDirSingle.get(), "Single"},
        {g_mapDirMulti.get(), "Multi"},
        {g_mapDirUser.get(), "User"},
        {g_mapDirSavedMulti.get(), "Save\\Multi"},
        {g_tutorialMapName.get(), "Tutorial\\t1.map"},
    };
    *count = std::size(kTexts);
    return kTexts;
}

const GlobalSubkey* GlobalSubkeys(std::size_t* count) {
    static const GlobalSubkey kSubkeys[] = {
        {g_patchesKeyPath.get(), g_patchBaseKey.get(), "\\Patches"},
        {g_settingsKeyPath.get(), g_settingsBaseKey.get(), "\\General"},
        {g_indexServerKeyPath.get(), g_settingsBaseKey.get(), "\\Index Server"},
        {g_ftpPatchesKeyPath.get(), g_ftpBaseKey.get(), "\\Patches"},
    };
    *count = std::size(kSubkeys);
    return kSubkeys;
}

void CreateTexts() {
    std::size_t count = 0;
    const GlobalText* const texts = GlobalTexts(&count);
    for (std::size_t i = 0; i < count; ++i) {
        texts[i].variable.FromText(texts[i].text);
    }
    const GlobalSubkey* const subkeys = GlobalSubkeys(&count);
    for (std::size_t i = 0; i < count; ++i) {
        msvc6::String_PlusChars(&subkeys[i].variable, &subkeys[i].parent, subkeys[i].name);
    }
    g_gameFolder->Default();
}

void DestroyTexts() {
    g_gameFolder->Destroy();
    std::size_t count = 0;
    const GlobalSubkey* const subkeys = GlobalSubkeys(&count);
    for (std::size_t i = 0; i < count; ++i) {
        subkeys[i].variable.Destroy();
    }
    const GlobalText* const texts = GlobalTexts(&count);
    for (std::size_t i = 0; i < count; ++i) {
        texts[i].variable.Destroy();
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

template <typename Vector>
void EmptyVector(Vector& vector) {
    vector.begin = nullptr;
    vector.end = nullptr;
    vector.capacity_end = nullptr;
}

template <typename Vector>
void FreeVector(Vector& vector) {
    msvc6::GameOperatorDelete(vector.begin);
    EmptyVector(vector);
}

void CreateComputerPlayersObjects() {
    SetComputerPlayersSlopes();
    AI_Census_Construct(&g_aiCensus);
    g_aiCommandSender->InitBattleSpellSlots();
    g_aiEnemySearch = kFirstEnemySearch;
    AI_ArmyState_ArmyState(&g_aiArmyState);
    AI_Army_Army(&g_aiGroupOrders);
    for (ai::AiHunterVector& hunters : g_aiHunterVectors.get()) {
        EmptyVector(hunters);
    }
    for (ai::AiCatapultVector& catapults : g_aiCatapultVectors.get()) {
        EmptyVector(catapults);
    }
}

void DestroyComputerPlayersObjects() {
    for (ai::AiCatapultVector& catapults : g_aiCatapultVectors.get()) {
        FreeVector(catapults);
    }
    for (ai::AiHunterVector& hunters : g_aiHunterVectors.get()) {
        FreeVector(hunters);
    }
}

using FontHandles = watcom::WCValOrderedVector<SystemFont*>;

}  // namespace

// Purpose: Constructs the game's global objects, before WinMain.
void CreateGlobalObjects() {
    msvc6::old_ios::Host_InitCout();
    msvc6::old_ios::Host_InitCoutIostreamInit();
    msvc6::old_ios::Host_InitCerr();
    msvc6::old_ios::Host_InitCerrIostreamInit();
    CreateTexts();
    g_config->Construct();
    g_gameSettings->Construct();
    g_cdAudio->Construct();
    watcom::ConstructVectorOf<FontHandles>(&g_dialogFontHandles, 10u, 5u);  // (first size, growth)
    for (PlayerInfo& player : g_playerInfo.get()) {
        player.name.Default();
    }
    CreateComputerPlayersObjects();
    g_creditsFontCache = nullptr;
    g_skipListRandomBits = msvc6::Crt_rand();
    watcom::SkipDictConstructor_616020(g_cdAudioWindows->get(), 3, 8);
}

// Purpose: Destroys the game's global objects at the end of the program.
void DestroyGlobalObjects() {
    watcom::SkipListDestructor_616050(g_cdAudioWindows->get());
    credits::Credits_FontCache_Destroy(&g_creditsFontCache);
    DestroyComputerPlayersObjects();
    for (PlayerInfo& player : g_playerInfo.get()) {
        player.name.Destroy();
    }
    watcom::DestroyVectorOf<FontHandles>(&g_dialogFontHandles);
    g_cdAudio->Destroy();
    g_gameSettings->Destruct();
    g_config->Destruct();
    DestroyTexts();
    g_cerr->~OstreamWithassign();
    g_cout->~OstreamWithassign();
}

}  // namespace s3re::game
