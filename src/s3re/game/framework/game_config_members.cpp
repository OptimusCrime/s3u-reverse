// More members of the game's configuration (the original's Dirk\ConsoleInit.cpp and Dirk\DGlobals.cpp): the dialogs'
// font and the campaign missions won.

#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game {

GameConfig::GameConfig() { font_name = texts::kMsSansSerif.c_str(); }

// The name of the dialogs' font.
const std::string& GameConfig::FontName() const { return font_name; }

// Whether a campaign's mission was won.
std::uint32_t GameConfig::HasCampaignId(std::int32_t id) { return campaign_ids.Contains(id) ? 1 : 0; }

// Notes that a campaign's mission was won (or, with `add` 0, takes it out again); WriteCampaigns stores the list.
void GameConfig::SetCampaignId(std::int32_t id, std::uint32_t add) {
    const bool wanted = (add & 0xff) != 0;
    if (campaign_ids.Contains(id) == wanted) {
        return;
    }
    if (wanted) {
        campaign_ids.Insert(id);
    } else {
        campaign_ids.RemoveAt(campaign_ids.IndexOf(id));
    }
    campaign_ids_changed = 1;
}

S3RE_METHOD(0x0040d170, GameConfig::GameConfig);
S3RE_METHOD(0x0040d470, GameConfig::~GameConfig);
S3RE_METHOD(0x00413070, GameConfig::FontName);
S3RE_METHOD(0x00413ee0, GameConfig::HasCampaignId);
S3RE_METHOD(0x00413f20, GameConfig::SetCampaignId);

}  // namespace s3re::game
