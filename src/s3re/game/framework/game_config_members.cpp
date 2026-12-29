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

#include "game/framework/exception_strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "game/call.h"
#include "watcom/value_vectors.h"
#include "watcom/vector_lifetime.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
VectorBase* __fastcall VectorConstructor_414510(VectorBase* self, void*, std::uint32_t capacity,
                                                std::uint32_t grow);  // ../watcom/vectors_values.cpp
VectorBase* __fastcall VectorConstructor_414410(VectorBase* self, void*, std::uint32_t capacity,
                                                std::uint32_t grow);              // ../watcom/vectors_values.cpp
std::uint32_t __fastcall VectorDestructor_4145f0(VectorBase* self, void*);        // ../watcom/vectors_values.cpp
std::uint32_t __fastcall StringVectorDestructor_414770(VectorBase* self, void*);  // ../watcom/string_vector.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index,
                                            const void* value);  // ../watcom/vector_insert.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;

// The allocator byte the original takes from an uninitialized byte of its
// frame (the spec ignores these bytes).
constexpr std::uint8_t kFrameAllocator = 0;

// The sorted vector's virtual find (WCSortedVectorBase::base_find_with_index,
// slot 3): (const T* value, occurrence, int* index) -> found.
constexpr std::int32_t kFindAny = 0;
constexpr std::int32_t kFindFirst = 1;
constexpr std::int32_t kFindInsertPosition = 3;

std::uint32_t Find(watcom::VectorBase* vector, const std::int32_t* value, std::int32_t occurrence,
                   std::int32_t* index) {
    return vector->Find(value, occurrence, index);
}

// The flags +0x58..+0x60 (+0x58 and +0x5f off, the others on).
constexpr std::uint8_t kDefaultFlags58[8] = {0, 1, 1, 1, 1, 1, 1, 0};

}  // namespace

// Purpose: Builds the global configuration object with its defaults at
// program start (the registry values are read later).
GameConfig* __fastcall GameConfig_Construct(GameConfig* self, void*) {
    self->serial_unencoded = 0;
    framework::MakeEmpty(&self->serial, kFrameAllocator);
    framework::MakeEmpty(&self->player_name, kFrameAllocator);
    self->clan_flag = 0;
    self->dword28 = 0;
    self->dword2c = 3;
    self->has_direct_draw = 0;
    self->has_direct_sound = 0;
    self->directplay = 0;
    self->has_direct_input = 0;
    watcom::ConstructVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&self->index_servers, kVectorCapacity,
                                                                         kVectorGrow);
    std::memcpy(self->bytes58, kDefaultFlags58, sizeof(kDefaultFlags58));
    self->unk060[0] = 1;
    self->notification_level = 9;
    self->game_zone_selection = 0x1ff;
    self->first_logon = 1;
    self->screen_layout = 0;
    self->fog_speed = 3;
    self->scroll_mode = 0;
    self->scroll_speed = 5;
    self->build_help = 1;
    self->sound_format = 1;
    self->video_format = 0;
    self->window_width = 800;
    self->window_height = 600;
    self->color_bits = 16;
    self->byte98 = 0;
    framework::MakeEmpty(&self->string9c, kFrameAllocator);
    framework::MakeEmpty(&self->stringAC, kFrameAllocator);
    self->byteBC = 0;
    for (msvc6::String& path : self->paths) {
        framework::MakeEmpty(&path, kFrameAllocator);
    }
    self->cd_copies[4] = 16;
    self->cd_copies[0] = 0;
    self->cd_copies[1] = 5;
    self->cd_copies[2] = 0xfffffffeu;
    self->cd_copies[3] = 0x1c;
    framework::MakeEmpty(&self->font_name, kFrameAllocator);
    framework::AssignThroughConstructors(&self->font_name, texts::kMsSansSerif.c_str(), &kFrameAllocator);
    self->font_size = 15;
    self->banner_ids[0] = 0;
    self->banner_ids[1] = 0;
    self->has_mission_cd = 0;
    self->dword154 = 0xffffffffu;
    self->has_amazons = 0;
    self->gfx_group61 = 0;
    self->byte15a = 0;
    framework::MakeEmpty(&self->start_map, kFrameAllocator);
    watcom::ConstructVectorOf<watcom::WCValSortedVector<int>>(&self->campaign_ids, kVectorCapacity, kVectorGrow);
    self->campaign_ids_changed = 0;
    self->unk189 = 0;
    return self;
}

// Purpose: Destroys the global configuration object at program exit.
void __fastcall GameConfig_Destruct(GameConfig* self, void*) {
    watcom::DestroyVectorOf<watcom::WCValSortedVector<int>>(&self->campaign_ids);
    framework::CallEraseAndFree(&self->start_map);
    framework::CallEraseAndFree(&self->font_name);
    for (int i = 5; i >= 0; --i) {
        framework::CallEraseAndFree(&self->paths[i]);
    }
    framework::CallEraseAndFree(&self->stringAC);
    framework::CallEraseAndFree(&self->string9c);
    watcom::DestroyVectorOf<watcom::WCValOrderedVector<msvc6::String>>(&self->index_servers);
    framework::CallEraseAndFree(&self->player_name);
    framework::CallEraseAndFree(&self->serial);
}

// Purpose: Gives the dialogs the name of the font to draw texts with.
msvc6::String* __fastcall GameConfig_FontName(const GameConfig* self, void*, msvc6::String* out) {
    out->allocator = msvc6::AllocatorByteFrom(out);
    msvc6::detail::Clear(out);
    msvc6::String_AssignSubstr(out, nullptr, &self->font_name, 0, msvc6::detail::Npos());
    return out;
}

// Purpose: Whether an id is in the configuration's sorted id list
// (probably a campaign mission that was won; the load dialog asks).
std::uint32_t __fastcall GameConfig_HasCampaignId(GameConfig* self, void*, std::int32_t id) {
    watcom::VectorBase* ids = &self->campaign_ids;
    std::int32_t index = 0;
    if (ids->length != 0 && Find(ids, &id, kFindAny, &index) != 0) {
        return 1;
    }
    return 0;
}

// Purpose: Adds an id to the configuration's sorted id list or removes it
// (probably marks a campaign mission as won), noting that it changed.
void __fastcall GameConfig_SetCampaignId(GameConfig* self, void*, std::int32_t id, std::uint32_t add) {
    watcom::VectorBase* ids = &self->campaign_ids;
    std::int32_t index = 0;
    if ((add & 0xff) != 0) {
        if (ids->length != 0 && Find(ids, &id, kFindAny, &index) != 0) {
            return;
        }
        index = 0;
        if (ids->length != 0) {
            Find(ids, &id, kFindInsertPosition, &index);
        }
        watcom::IntVectorOf(ids)->InsertAt(index, &id);
        self->campaign_ids_changed = 1;
        return;
    }
    if (ids->length == 0 || Find(ids, &id, kFindAny, &index) == 0) {
        return;
    }
    index = 0;
    if (ids->length != 0 && Find(ids, &id, kFindFirst, &index) != 0) {
        // 0x413fd9: the elements after it move down one place.
        auto* data = static_cast<std::int32_t*>(ids->data);
        for (std::int32_t i = index; i < static_cast<std::int32_t>(ids->length) - 1; ++i) {
            data[i] = data[i + 1];
        }
        ids->length -= 1;
        ids->filled -= 1;
    }
    self->campaign_ids_changed = 1;
}

using ConstructFn = GameConfig*(__fastcall*)(GameConfig* self, void* edx);
using DestructFn = void(__fastcall*)(GameConfig* self, void* edx);
using FontNameFn = msvc6::String*(__fastcall*)(const GameConfig* self, void* edx, msvc6::String* out);
using HasIdFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx, std::int32_t id);
using SetIdFn = void(__fastcall*)(GameConfig* self, void* edx, std::int32_t id, std::uint32_t add);
S3RE_HOOK(0x0040d170, GameConfig_Construct, ConstructFn, Original_GameConfig_Construct, GameConfig_Construct);
S3RE_HOOK(0x0040d470, GameConfig_Destruct, DestructFn, Original_GameConfig_Destruct, GameConfig_Destruct);
S3RE_HOOK(0x00413070, GameConfig_FontName, FontNameFn, Original_GameConfig_FontName, GameConfig_FontName);
S3RE_HOOK(0x00413ee0, GameConfig_HasCampaignId, HasIdFn, Original_GameConfig_HasCampaignId,
          GameConfig_HasCampaignId);
S3RE_HOOK(0x00413f20, GameConfig_SetCampaignId, SetIdFn, Original_GameConfig_SetCampaignId,
          GameConfig_SetCampaignId);

namespace {

using ConstructFn = GameConfig*(__fastcall*)(GameConfig* self, void* edx);
using DestructFn = void(__fastcall*)(GameConfig* self, void* edx);
using FontNameFn = msvc6::String*(__fastcall*)(const GameConfig* self, void* edx, msvc6::String* out);
using HasIdFn = std::uint32_t(__fastcall*)(GameConfig* self, void* edx, std::int32_t id);
using SetIdFn = void(__fastcall*)(GameConfig* self, void* edx, std::int32_t id, std::uint32_t add);

}  // namespace

}  // namespace s3re::game
