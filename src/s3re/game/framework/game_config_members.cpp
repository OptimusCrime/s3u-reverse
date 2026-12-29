// More members of the game's configuration object (g_config 0x7a7af0,
// struct GameConfig in game/globals.h; Dirk\ConsoleInit.cpp and
// Dirk\DGlobals.cpp). All thiscall.
//
// GameConfig::GameConfig (0x0040d170): () -> this. Every field's default:
//   the strings empty (_Tidy(false); their allocator bytes are
//   uninitialized bytes of the original's frame), the String vector +0x3c
//   (WCVectorBase<String>(10, 5) 0x414510, vtable WCValOrderedVector
//   <String>), the flags and values below, the font name +0x134 =
//   "MS Sans Serif" (through string(text) 0x407a50 and string(that, 0, -1)
//   0x4078a0 temporaries, then assign 0x401d60), the int vector +0x16c
//   (WCSortedVectorBase<int>(10, 5) 0x414410, vtable WCValSortedVector
//   <int>). Called by the static initializer 0x40cea0. Renamed by
//   libs-r7.
// GameConfig::~GameConfig (0x0040d470): the int vector (vtable
//   WCSortedVectorBase<int>, ~WCBareVectorBase<int> 0x4145f0), the strings
//   +0x15c .. +0x9c (erase(0, npos) 0x407b10, then _Tidy(true)), the String
//   vector (vtable WCVectorBase<String>, 0x414770), the strings +0x14 and +4
//   (the last one's _Tidy(true) inlined). Called by the static destructor
//   0x40cec0.
// GameConfig::FontName (0x00413070): (std::string* out) ret 4 -> out: a copy
//   of the font name +0x134 (the copy constructor inlined like StartMap's:
//   the allocator byte is the low byte of `out`, then assign(x, 0, npos)).
//   Caller: Dialog::Init. Was App_sub_413070.
// GameConfig::HasCampaignId (0x00413ee0): (int id) ret 4 -> AL: whether the
//   sorted int vector +0x16c holds id (its virtual find, slot 3, with
//   occurrence 0; not called when the vector is empty). Caller:
//   CLoadGameDialog::FillCampaignList. Was App_sub_413ee0.
// GameConfig::SetCampaignId (0x00413f20): (int id, bool add) ret 8: add:
//   unless already there, inserted at the position find(id, 3) gives
//   (watcom::PtrVector::insertAt 0x428d10) and +0x188 set; remove: when
//   there, the entry find(id, 1) gives is removed (the elements after it
//   moved down, length and filled - 1) and +0x188 set (also when that
//   second find fails). The index variable is the `add` argument's stack
//   slot in the original. Callers: CCampaignDialog's constructor and
//   App_sub_410370 (the registry). Was App_sub_413f20.

#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/string.h"

#include <cstdint>

// Our replacements called here.
namespace s3re::game {

GameConfig::GameConfig() {
    font_name = texts::kMsSansSerif.c_str();
}

// Purpose: The name of the dialogs' font.
msvc6::String* GameConfig::FontName(msvc6::String* out) const {
    *out = font_name;
    return out;
}

// Purpose: Whether a campaign's mission was won.
std::uint32_t GameConfig::HasCampaignId(std::int32_t id) {
    return campaign_ids.Contains(id) ? 1 : 0;
}

// Purpose: Notes that a campaign's mission was won (or, with `add` 0, takes
// it out again); WriteCampaigns stores the list.
void GameConfig::SetCampaignId(std::int32_t id, std::uint32_t add) {
    const bool wanted = (add & 0xff) != 0;
    if (campaign_ids.Contains(id) == wanted) {
        return;
    }
    if (wanted) {
        campaign_ids.Insert(id);
    } else {
        std::int32_t index = 0;
        campaign_ids.Find(&id, watcom::FindMode::First, &index);
        campaign_ids.RemoveAt(index);
    }
    campaign_ids_changed = 1;
}

S3RE_METHOD(0x0040d170, GameConfig::GameConfig);
S3RE_METHOD(0x0040d470, GameConfig::~GameConfig);
S3RE_METHOD(0x00413070, GameConfig::FontName);
S3RE_METHOD(0x00413ee0, GameConfig::HasCampaignId);
S3RE_METHOD(0x00413f20, GameConfig::SetCampaignId);

}  // namespace s3re::game
