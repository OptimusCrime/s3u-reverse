// WCSortedVectorBase<T>::base_find_with_index (vtable slot 3) of the sorted
// vectors (template instantiations; only the element size differs).
// thiscall (const T* element, int mode, int* index) ret 0xc. The vector's
// own vtable gives the comparisons, called with ECX = the vector and two
// element pointers: slot 2 (+8) "equivalent", slot 4 (+0x10) "less than".
//   mode 2 ("at index"): *index < length (signed) and equivalent(data[*index],
//     element): 1, else 0 (*index unchanged).
//   other modes: a binary search: lo = 0, hi = length - 1; while lo < hi:
//     mid = lo + (hi - lo) / 2 (signed, toward zero); less(data[mid],
//     element) ? lo = mid + 1 : hi = mid. Then equivalent(element, data[lo])
//     (arguments in this order; data[0] is compared even when the vector is
//     empty, as the original does):
//     equal: mode 3 ("after the last equal one") advances lo while lo <
//       length and equivalent(data[lo], element); *index = lo; 1.
//     not equal: mode 3: lo + 1 if less(data[lo], element); *index = lo;
//       other modes leave *index alone; 0.
//   address    size   class
//   0x00437eb0  0x40  WCValSortedVector<Dirk::CTeam>
//   0x0044d330  0x54  WCSortedVectorBase<LobbyClient::CPlayer>
//   0x0044d730 0x11c  WCSortedVectorBase<LobbyClient::CGroup>
//   0x0044d850  0x10  WCSortedVectorBase<String>
//   0x004585f0  0x04  WCSortedVectorBase<unsigned int> (was Lobby_sub_4585f0)
//   0x00463840  0x60  WCSortedVectorBase<DirectX::CRunningSession>
//   0x00541790  0x18  WCValSortedVector<Lobby::CGamePlayerStatus>
//   0x005bdd60  0x08  WCValSortedVector<DirectX::CGameNetSession::CPlayerIndex>
//   0x005e0280  0x20  WCSortedVectorBase<LobbyClient::priv::CLobbyServer>
// WCOrderedVectorBase<T>::base_find (slot 3) of the ordered vectors, the
// same arguments (the mode is not used): from *index (signed) while below
// the length (re-read), the first element with equivalent(data[i],
// element): *index = i, 1; none: 0.
//   0x005b83e0  0x6c  WCValOrderedVector<DirectX::CDisplayMode>
//   0x005b8290  0x30  WCValOrderedVector<DirectX::CDirectDrawDevice>
//   0x00499b30 0x120  WCValOrderedVector<GameChunkDescription>
//   0x00468550  0x40  WCValOrderedVector<DirectX::CConnectionShortcut>
//   0x0040a220  0x10  WCOrderedVectorBase<String> (libs-r7)
//   0x00437c30  0xcc  WCValOrderedVector<Dirk::CPlayer> (libs-r7)
//   0x0044dc30 0x17c  WCOrderedVectorBase<LobbyClient::CPrivateChat> (libs-r7)
//   0x00462e60   0x2  WCValOrderedVector<unsigned short> (libs-r7)
//   0x005de970  0x18  WCValOrderedVector<Lobby::CImageDescription> (libs-r7)
//   0x00499da0  0x04  WCOrderedVectorBase<4-byte elements> (folded: long, int,
//                     void*, ...; netdialogs-r15)

#include "game/fileformats/savegame_chunks.h"
#include "game/framework/directdraw_device_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/framework/running_session.h"
#include "game/graphics/direct_draw.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "watcom/value_vector.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

using SortedFindFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, const void* element, std::int32_t mode,
                                                std::int32_t* index);

namespace {

// The templates' functions on a vector of T, called directly (the
// original's slot 3); the comparisons go through the vector's vtable.
template <typename T>
std::uint32_t FindInOrdered(VectorBase* self, const void* element, std::int32_t mode, std::int32_t* index) {
    return VectorOf<WCValOrderedVector<T>>(self)->WCOrderedVectorBase<T>::Find(static_cast<const T*>(element),
                                                                             static_cast<FindMode>(mode), index);
}
template <typename T>
std::uint32_t FindInSorted(VectorBase* self, const void* element, std::int32_t mode, std::int32_t* index) {
    return VectorOf<WCValSortedVector<T>>(self)->WCSortedVectorBase<T>::Find(static_cast<const T*>(element),
                                                                           static_cast<FindMode>(mode), index);
}

}  // namespace

// Purpose: Finds the next equal element in the display code's device and
// mode lists, the map file's chunk list and the network's shortcuts.
std::uint32_t __fastcall OrderedFind_5b83e0(VectorBase* self, void*, const void* element, std::int32_t mode,
                                            std::int32_t* index) {
    return FindInOrdered<game::ddraw::SurfaceDesc>(self, element, mode, index);
}
std::uint32_t __fastcall OrderedFind_5b8290(VectorBase* self, void*, const void* element, std::int32_t mode,
                                            std::int32_t* index) {
    return FindInOrdered<game::framework::DirectDrawDevice>(self, element, mode, index);
}
std::uint32_t __fastcall OrderedFind_499b30(VectorBase* self, void*, const void* element, std::int32_t mode,
                                            std::int32_t* index) {
    return FindInOrdered<game::fileformats::SaveHeaderChunk>(self, element, mode, index);
}
std::uint32_t __fastcall OrderedFind_468550(VectorBase* self, void*, const void* element, std::int32_t mode,
                                            std::int32_t* index) {
    return FindInOrdered<game::framework::CConnectionShortcut>(self, element, mode, index);
}
std::uint32_t __fastcall OrderedFind_40a220(VectorBase* self, void*, const void* element, std::int32_t mode,
                                            std::int32_t* index) {
    return FindInOrdered<msvc6::String>(self, element, mode, index);
}
std::uint32_t __fastcall OrderedFind_437c30(VectorBase* self, void*, const void* element, std::int32_t mode,
                                            std::int32_t* index) {
    return FindInOrdered<game::DirkPlayer>(self, element, mode, index);
}
std::uint32_t __fastcall OrderedFind_44dc30(VectorBase* self, void*, const void* element, std::int32_t mode,
                                            std::int32_t* index) {
    return FindInOrdered<game::lobby::PrivateChat>(self, element, mode, index);
}
std::uint32_t __fastcall OrderedFind_462e60(VectorBase* self, void*, const void* element, std::int32_t mode,
                                            std::int32_t* index) {
    return FindInOrdered<unsigned short>(self, element, mode, index);
}
std::uint32_t __fastcall OrderedFind_5de970(VectorBase* self, void*, const void* element, std::int32_t mode,
                                            std::int32_t* index) {
    return FindInOrdered<game::lobby::ImageDescription>(self, element, mode, index);
}
std::uint32_t __fastcall OrderedFind_499da0(VectorBase* self, void*, const void* element, std::int32_t mode,
                                            std::int32_t* index) {
    return FindInOrdered<int>(self, element, mode, index);
}

// Purpose: Finds an element (or where it belongs) in the game settings'
// sorted teams and the lobby's and network's sorted vectors.
std::uint32_t __fastcall SortedFind_437eb0(VectorBase* self, void*, const void* element, std::int32_t mode,
                                           std::int32_t* index) {
    return FindInSorted<game::CTeam>(self, element, mode, index);
}
std::uint32_t __fastcall SortedFind_44d330(VectorBase* self, void*, const void* element, std::int32_t mode,
                                           std::int32_t* index) {
    return FindInSorted<game::lobby::Player>(self, element, mode, index);
}
std::uint32_t __fastcall SortedFind_44d730(VectorBase* self, void*, const void* element, std::int32_t mode,
                                           std::int32_t* index) {
    return FindInSorted<game::lobby::Group>(self, element, mode, index);
}
std::uint32_t __fastcall SortedFind_44d850(VectorBase* self, void*, const void* element, std::int32_t mode,
                                           std::int32_t* index) {
    return FindInSorted<msvc6::String>(self, element, mode, index);
}
std::uint32_t __fastcall SortedFind_4585f0(VectorBase* self, void*, const void* element, std::int32_t mode,
                                           std::int32_t* index) {
    return FindInSorted<unsigned>(self, element, mode, index);
}
std::uint32_t __fastcall SortedFind_463840(VectorBase* self, void*, const void* element, std::int32_t mode,
                                           std::int32_t* index) {
    return FindInSorted<game::framework::CRunningSession>(self, element, mode, index);
}
std::uint32_t __fastcall SortedFind_541790(VectorBase* self, void*, const void* element, std::int32_t mode,
                                           std::int32_t* index) {
    return FindInSorted<game::lobby::GamePlayerStatus>(self, element, mode, index);
}
std::uint32_t __fastcall SortedFind_5bdd60(VectorBase* self, void*, const void* element, std::int32_t mode,
                                           std::int32_t* index) {
    return FindInSorted<game::framework::SessionPlayerIndex>(self, element, mode, index);
}
std::uint32_t __fastcall SortedFind_5e0280(VectorBase* self, void*, const void* element, std::int32_t mode,
                                           std::int32_t* index) {
    return FindInSorted<game::framework::CLobbyServer>(self, element, mode, index);
}

S3RE_HOOK(0x00437eb0, SortedFind_437eb0, decltype(&SortedFind_437eb0), Original_SortedFind_437eb0, SortedFind_437eb0);
S3RE_HOOK(0x0044d330, SortedFind_44d330, decltype(&SortedFind_44d330), Original_SortedFind_44d330, SortedFind_44d330);
S3RE_HOOK(0x0044d730, SortedFind_44d730, decltype(&SortedFind_44d730), Original_SortedFind_44d730, SortedFind_44d730);
S3RE_HOOK(0x0044d850, SortedFind_44d850, decltype(&SortedFind_44d850), Original_SortedFind_44d850, SortedFind_44d850);
S3RE_HOOK(0x004585f0, SortedFind_4585f0, decltype(&SortedFind_4585f0), Original_SortedFind_4585f0, SortedFind_4585f0);
S3RE_HOOK(0x00463840, SortedFind_463840, decltype(&SortedFind_463840), Original_SortedFind_463840, SortedFind_463840);
S3RE_HOOK(0x00541790, SortedFind_541790, decltype(&SortedFind_541790), Original_SortedFind_541790, SortedFind_541790);
S3RE_HOOK(0x005bdd60, SortedFind_5bdd60, decltype(&SortedFind_5bdd60), Original_SortedFind_5bdd60, SortedFind_5bdd60);
S3RE_HOOK(0x005e0280, SortedFind_5e0280, decltype(&SortedFind_5e0280), Original_SortedFind_5e0280, SortedFind_5e0280);
S3RE_HOOK(0x005b83e0, OrderedFind_5b83e0, decltype(&OrderedFind_5b83e0), Original_OrderedFind_5b83e0, OrderedFind_5b83e0);
S3RE_HOOK(0x005b8290, OrderedFind_5b8290, decltype(&OrderedFind_5b8290), Original_OrderedFind_5b8290, OrderedFind_5b8290);
S3RE_HOOK(0x00499b30, OrderedFind_499b30, decltype(&OrderedFind_499b30), Original_OrderedFind_499b30, OrderedFind_499b30);
S3RE_HOOK(0x00468550, OrderedFind_468550, decltype(&OrderedFind_468550), Original_OrderedFind_468550, OrderedFind_468550);
S3RE_HOOK(0x0040a220, OrderedFind_40a220, decltype(&OrderedFind_40a220), Original_OrderedFind_40a220, OrderedFind_40a220);
S3RE_HOOK(0x00437c30, OrderedFind_437c30, decltype(&OrderedFind_437c30), Original_OrderedFind_437c30, OrderedFind_437c30);
S3RE_HOOK(0x0044dc30, OrderedFind_44dc30, decltype(&OrderedFind_44dc30), Original_OrderedFind_44dc30, OrderedFind_44dc30);
S3RE_HOOK(0x00462e60, OrderedFind_462e60, decltype(&OrderedFind_462e60), Original_OrderedFind_462e60, OrderedFind_462e60);
S3RE_HOOK(0x005de970, OrderedFind_5de970, decltype(&OrderedFind_5de970), Original_OrderedFind_5de970, OrderedFind_5de970);
S3RE_HOOK(0x00499da0, OrderedFind_499da0, decltype(&OrderedFind_499da0), Original_OrderedFind_499da0, OrderedFind_499da0);

}  // namespace s3re::watcom
