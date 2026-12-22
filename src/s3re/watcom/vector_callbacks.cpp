// The comparison callbacks of Watcom value vectors (WCValOrderedVector's
// base_equivalent, WCValSortedVector's base_less_than: static functions
// in the vtables). Each calls the element type's operator through its
// address and returns its AL zero-extended. stdcall (a*, b*) ret 8:
//   0x00437530 WCValOrderedVector<Dirk::CPlayer> slot 2: a->operator==(b)
//              (Dirk::CPlayer::operator== 0x49f100)
//   0x00437550 WCValSortedVector<Dirk::CTeam> slot 4: a->operator<(b)
//              (Dirk::CTeam::operator< 0x4a05a0)
//   0x0044c4a0 a lobby vector's slot 2: Lobby::EqualField4 0x606ac0
// More of the same (wip/watcom-r6), a->member(b) with AL zero-extended:
//   0x0044cb00 WCValOrderedVector<LobbyClient::CPrivateChat> slot 2: 0x5dc780
//   0x0044cbc0 WCValOrderedVector<LobbyClient::CChatMessage> slot 2: 0x5dc460
//   0x00462960 WCValSortedVector<DirectX::CRunningSession> slot 2: 0x5bb340
//   0x00462980 WCValSortedVector<DirectX::CRunningSession> slot 4: 0x5bb3a0
//   0x004682f0 WCValOrderedVector<DirectX::CConnectionShortcut> slot 2: 0x5ba970
//   0x00541650 WCValSortedVector<Lobby::CGamePlayerStatus> slot 2: 0x5ec200
//   0x00541670 WCValSortedVector<Lobby::CGamePlayerStatus> slot 4: 0x5ec250
//   0x005b7aa0 WCValOrderedVector<DirectX::CDirectDrawDevice> slot 2 (IsEqual): 0x5b69c0
//   0x005b7bf0 WCValOrderedVector<DirectX::CDisplayMode> slot 2 (IsEqual): 0x5b6c60
//   0x005bdbb0 WCValSortedVector<DirectX::CGameNetSession::CPlayerIndex> slot 4: 0x5bd260
//   0x005dd740 WCValOrderedVector<Lobby::CImageDescription> slot 2: 0x5ebfd0
//   0x005dd880 WCValOrderedVector<Lobby::CSocketAddress> slot 2: 0x5ed220
//   0x005ddb80 WCValSortedVector<LobbyClient::priv::CLobbyServer> slot 4: 0x5c4830
//   0x00609920 WCValOrderedVector<Lobby::CLMGeneric> slot 2 (Equal): 0x6027d0
// The pointer vectors' callbacks get pointers to the elements (pointers)
// and call the member on what they point to, (*a)->member(*b); EAX as the
// member returns it:
//   0x00472180 WCPtrSortedVector<CExecuteType> slot 2: 0x49d990
//   0x004721a0 WCPtrSortedVector<CExecuteType> slot 4: 0x49d9c0
//   0x00472220 WCPtrOrderedVector<CRequestType> slot 2: 0x49d7f0
//   0x004722a0 WCPtrSortedVector<CAnnounceType> slot 2: 0x49d940
//   0x004722c0 WCPtrSortedVector<CAnnounceType> slot 4: 0x49d900
//   0x00472340 WCPtrOrderedVector<CAcknowledgeType> slot 2: 0x49d9f0
//   0x005b7930 WCPtrSList<DirectX::CGameThread> base_equivalent (Win32::CThread::operator==): 0x60ec00
// the same with AL zero-extended:
//   0x00462ac0 WCPtrSortedVector<DirectX::CPlayer> slot 2: 0x5c0f80
//   0x00462ae0 WCPtrSortedVector<DirectX::CPlayer> slot 4: 0x5c0fa0
//   0x005f3da0 WCPtrSortedVector<Lobby::CSocketAddress> slot 2: 0x5ed220
//   0x005f3dc0 WCPtrSortedVector<Lobby::CSocketAddress> slot 4: 0x5ed3e0
// Callbacks with the element comparison inlined (EAX = 0 or 1):
//   0x00462850 WCValOrderedVector<unsigned short> slot 2: *a == *b (16 bits)
//   0x0044c910 WCValSortedVector<String> slot 4: a < b (the strings' bytes
//              compared unsigned up to the shorter length, then the
//              lengths; b's null buffer reads as the empty string 0x6553a0)
//   0x00499050 WCValOrderedVector<GameChunkDescription> slot 2: equal when
//              +0x14, +0x1c, the names at +0x20 (strncmp 0x6213d0, 256
//              characters), the words +0 and +2 and the dword +4 are (in
//              that order of tests)
// The skip-list dictionaries' key callbacks get a pointer to a node's
// value; its key sits before it:
//   0x00457a70 WCValSkipListDict<unsigned int, String> slot 2: key at a-0x14 < *b (unsigned)
//   0x004a6b20 WCValSkipListDict<unsigned int, ...> base_less_than: key at a-8 < *b (unsigned)
//   0x00428100 WCValSkipListDict<int, ...> base_less_than: key at a-8 < *b (signed)
//   0x004a6b00 WCValSkipListDict<unsigned int, ...> base_equivalent: key at a-8 == *b
//   0x005c33a0 WCValSkipListDict<int, DirectX::CSoundEffectBuffer> base_equivalent: key at a-0x14 == *b
//   0x005c33c0 WCValSkipListDict<int, DirectX::CSoundEffectBuffer> base_less_than: key at a-0x14 < *b (signed)
//   (wip/watcom-r6) 0x006099e0 / 0x00609a00 WCValSkipListDict<unsigned int, Lobby::CLMMessageBlock>
//              base_equivalent / base_less_than: key at a-0x28 == / < *b (unsigned)
//   0x004723c0 / 0x004723e0 WCValSkipListDict<unsigned long, CNetSession::CSyncInfo>: the
//              same with the key at a-0xc
// and the value lists' and the sorted int vector's:
//   0x00427f80 WCStack<bool, ..> base_equivalent: the bytes *a == *b
//   0x00427fa0 WCQueue<MsgConsole, ..> base_equivalent: the 20 bytes at a and b equal
//   0x00414180 WCValSortedVector<int> base_less_than: *a < *b (signed)
//   0x00609ce0 WCValOrderedVector<Lobby::CLMMessageBlock> base_equivalent:
//              key(a) == key(b), key = 0x601500 (thiscall; a forwarder to 0x618250)

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/skip_list_pairs.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace s3re::game::framework {
struct CConnectionShortcut;
struct CRunningSession;
}  // namespace s3re::game::framework

namespace s3re::game {
struct CTeam;
struct DirkPlayer;
using framework::CConnectionShortcut;
using framework::CRunningSession;

// Our replacements called here (S3RE_CALL, game/call.h). The comparisons
// take their own record types; CompareThrough/ComparePointees call them as
// MemberCompareFn (S3RE_CALL_AS).
std::uint32_t __fastcall CTeam_Less(const CTeam* self, void*, const CTeam* other);                  // ui/game_teams.cpp
std::uint32_t __fastcall DirkPlayer_Equal(const DirkPlayer* self, void*, const DirkPlayer* other);  // ui/game_teams.cpp
bool __fastcall DirectX_CConnectionShortcut_SameConnection(
    game::framework::CConnectionShortcut* self, void*,
    const CConnectionShortcut* other);  // framework/directx_netsession.cpp
std::uint32_t __fastcall DirectX_CDirectDrawDevice_IsEqual(const void* self, void*,
                                                           const void* other);  // framework/directx_drawer_lifetime.cpp
std::uint32_t __fastcall DirectX_CDisplayMode_IsEqual(const void* self, void*,
                                                      const void* other);  // framework/directx_drawer.cpp
bool __fastcall DirectX_CRunningSession_Equals(s3re::game::framework::CRunningSession* self, void*,
                                               const CRunningSession* other);  // framework/directx_netsession.cpp
bool __fastcall DirectX_CRunningSession_Less(s3re::game::framework::CRunningSession* self, void*,
                                             const CRunningSession* other);  // framework/directx_netsession.cpp
std::uint32_t __fastcall LobbyClient_CChatMessage_Equal(game::lobby::ChatMessage* self, void*,
                                                        std::uint32_t other);  // net/lobby_client_objects.cpp
std::uint32_t __fastcall LobbyClient_CLobbyServer_Less(game::framework::CLobbyServer* self, void*, const s3re::game::framework::CLobbyServer* other);  // net/lobby_server.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_Equal(game::lobby::PrivateChat* self, void*,
                                                        std::uint32_t other);  // net/lobby_client_records.cpp
std::uint32_t __fastcall Lobby_CGamePlayerStatus_Equal(const void* self, void*,
                                                       const void* other);  // net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_CGamePlayerStatus_Less(const void* self, void*,
                                                      const void* other);  // net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_CImageDescription_Equal(const void* self, void*,
                                                       const void* other);              // net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Equal(game::framework::CLMGeneric* self, void*, const void* other);  // net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_CSocketAddress_Equal(game::lobby::SocketAddress* self, void*,
                                                    const s3re::game::lobby::SocketAddress* other);  // net/lobby_address_compare.cpp
std::uint32_t __fastcall Lobby_CSocketAddress_Less(game::lobby::SocketAddress* self, void*,
                                                   const s3re::game::lobby::SocketAddress* other);                  // net/lobby_address_compare.cpp
std::uint32_t __fastcall DirectX_CPlayer_Equals(game::framework::CPlayer* self, void*, const s3re::game::framework::CPlayer* other);  // framework/directx_play.cpp
std::uint32_t __fastcall DirectX_CPlayer_Less(game::framework::CPlayer* self, void*, const s3re::game::framework::CPlayer* other);    // framework/directx_play.cpp
std::uint32_t __fastcall Lobby_EqualField4(const void* self, void*, const s3re::game::framework::LobbyIdObject* other);  // framework/misc_helpers.cpp
std::uint32_t __fastcall CAcknowledgeType_Equal(s3re::game::net::CAcknowledgeType* self, void*, s3re::game::net::CAcknowledgeType* other);  // net/net_help_types.cpp
std::uint32_t __fastcall CAnnounceType_Equal(s3re::game::net::CAnnounceType* self, void*, s3re::game::net::CAnnounceType* other);  // net/net_help_types.cpp
std::uint32_t __fastcall CAnnounceType_Less(s3re::game::net::CAnnounceType* self, void*, s3re::game::net::CAnnounceType* other);   // net/net_help_types.cpp
std::uint32_t __fastcall CExecuteType_Equal(s3re::game::net::CExecuteType* self, void*, s3re::game::net::CExecuteType* other);  // net/net_help_types.cpp
std::uint32_t __fastcall CExecuteType_Less(s3re::game::net::CExecuteType* self, void*, s3re::game::net::CExecuteType* other);   // net/net_help_types.cpp
std::uint32_t __fastcall CRequestType_Equal(s3re::game::net::CRequestType* self, void*, s3re::game::net::CRequestType* other);  // net/net_help_types.cpp
std::uint32_t __fastcall Win32_CThread_Equal(game::framework::CThread* self, void*, const void* other);  // framework/win32_app_start.cpp
// (framework/forwarding_thunks.cpp, a naked thunk)
void __cdecl Lobby_GetMemberOfPartAt4();
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h; msvc6/crt_strings.cpp).
int __cdecl Crt_strncmp(const char* a, const char* b, std::size_t n);
}  // namespace s3re::msvc6

namespace s3re::watcom {

namespace {

using MemberCompareFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t other);

std::uint32_t CompareThrough(MemberCompareFn member, std::uint32_t a, std::uint32_t b) {
    return member(a, nullptr, b) & 0xFF;
}

std::uint32_t Pointee(std::uint32_t address) {
    return *reinterpret_cast<const std::uint32_t*>(address);
}

// The pointer vectors' form: the member on the pointed-to elements.
std::uint32_t ComparePointees(MemberCompareFn member, std::uint32_t a, std::uint32_t b) {
    return member(Pointee(a), nullptr, Pointee(b));
}

constexpr std::uintptr_t kPlayerEqual = 0x0049f100;  // Dirk::CPlayer::operator== (ours)
constexpr std::uintptr_t kTeamLess = 0x004a05a0;     // Dirk::CTeam::operator< (ours)
constexpr std::uintptr_t kLobbyEqual = 0x00606ac0;   // Lobby::EqualField4 (ours)

}  // namespace

using VectorCallbackFn = std::uint32_t(__stdcall*)(std::uint32_t a, std::uint32_t b);

// Purpose: Equality callback of the vector of player setups.
std::uint32_t __stdcall PlayerVectorEquivalent(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(kPlayerEqual, game::DirkPlayer_Equal, MemberCompareFn), a, b);
}

// Purpose: Ordering callback of the sorted vector of teams.
std::uint32_t __stdcall TeamVectorLessThan(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(kTeamLess, game::CTeam_Less, MemberCompareFn), a, b);
}

// Purpose: Equality callback of a lobby vector.
std::uint32_t __stdcall LobbyVectorEquivalent(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(kLobbyEqual, game::Lobby_EqualField4, MemberCompareFn), a, b);
}

// Purpose: Equality and ordering callbacks of the network's, the lobby's
// and the display code's value vectors.
std::uint32_t __stdcall VectorCallback_44cb00(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(0x005dc780, game::LobbyClient_CPrivateChat_Equal, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_44cbc0(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(0x005dc460, game::LobbyClient_CChatMessage_Equal, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_462960(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(0x005bb340, game::DirectX_CRunningSession_Equals, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_462980(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(0x005bb3a0, game::DirectX_CRunningSession_Less, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_4682f0(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(0x005ba970, game::DirectX_CConnectionShortcut_SameConnection, MemberCompareFn),
                          a, b);
}
std::uint32_t __stdcall VectorCallback_541650(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(0x005ec200, game::Lobby_CGamePlayerStatus_Equal, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_541670(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(0x005ec250, game::Lobby_CGamePlayerStatus_Less, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_5b7aa0(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(0x005b69c0, game::DirectX_CDirectDrawDevice_IsEqual, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_5b7bf0(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(0x005b6c60, game::DirectX_CDisplayMode_IsEqual, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_5bdbb0(std::uint32_t a, std::uint32_t b) {
    // DirectX_CPlayerIndex_Less (not S3RE_CALL: its PlayerIndex type is file-local).
    return CompareThrough(reinterpret_cast<MemberCompareFn>(S3RE_CODE(0x005bd260, DirectX_CPlayerIndex_Less)), a, b);
}
std::uint32_t __stdcall VectorCallback_5dd740(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(0x005ebfd0, game::Lobby_CImageDescription_Equal, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_5dd880(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(0x005ed220, game::Lobby_CSocketAddress_Equal, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_5ddb80(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(0x005c4830, game::LobbyClient_CLobbyServer_Less, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_609920(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(S3RE_CALL_AS(0x006027d0, game::Lobby_CLMGeneric_Equal, MemberCompareFn), a, b);
}

// Purpose: Equality and ordering callbacks of the network's and the
// lobby's pointer vectors and the game-thread list.
std::uint32_t __stdcall VectorCallback_472180(std::uint32_t a, std::uint32_t b) {
    return ComparePointees(S3RE_CALL_AS(0x0049d990, game::CExecuteType_Equal, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_4721a0(std::uint32_t a, std::uint32_t b) {
    return ComparePointees(S3RE_CALL_AS(0x0049d9c0, game::CExecuteType_Less, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_472220(std::uint32_t a, std::uint32_t b) {
    return ComparePointees(S3RE_CALL_AS(0x0049d7f0, game::CRequestType_Equal, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_4722a0(std::uint32_t a, std::uint32_t b) {
    return ComparePointees(S3RE_CALL_AS(0x0049d940, game::CAnnounceType_Equal, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_4722c0(std::uint32_t a, std::uint32_t b) {
    return ComparePointees(S3RE_CALL_AS(0x0049d900, game::CAnnounceType_Less, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_472340(std::uint32_t a, std::uint32_t b) {
    return ComparePointees(S3RE_CALL_AS(0x0049d9f0, game::CAcknowledgeType_Equal, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_5b7930(std::uint32_t a, std::uint32_t b) {
    return ComparePointees(S3RE_CALL_AS(0x0060ec00, game::Win32_CThread_Equal, MemberCompareFn), a, b);
}
std::uint32_t __stdcall VectorCallback_462ac0(std::uint32_t a, std::uint32_t b) {
    return ComparePointees(S3RE_CALL_AS(0x005c0f80, game::DirectX_CPlayer_Equals, MemberCompareFn), a, b) & 0xFF;
}
std::uint32_t __stdcall VectorCallback_462ae0(std::uint32_t a, std::uint32_t b) {
    return ComparePointees(S3RE_CALL_AS(0x005c0fa0, game::DirectX_CPlayer_Less, MemberCompareFn), a, b) & 0xFF;
}
std::uint32_t __stdcall VectorCallback_5f3da0(std::uint32_t a, std::uint32_t b) {
    return ComparePointees(S3RE_CALL_AS(0x005ed220, game::Lobby_CSocketAddress_Equal, MemberCompareFn), a, b) & 0xFF;
}
std::uint32_t __stdcall VectorCallback_5f3dc0(std::uint32_t a, std::uint32_t b) {
    return ComparePointees(S3RE_CALL_AS(0x005ed3e0, game::Lobby_CSocketAddress_Less, MemberCompareFn), a, b) & 0xFF;
}

namespace {

template <typename T>
T ReadAt(std::uint32_t address) {
    T value;
    std::memcpy(&value, reinterpret_cast<const void*>(address), sizeof(value));
    return value;
}

using StrncmpFn = int(__cdecl*)(const char* a, const char* b, std::uint32_t count);
constexpr std::uintptr_t kStrncmp = 0x006213d0;  // the CRT's strncmp

#pragma pack(push, 1)
struct GameChunkDescription {  // 0x120 bytes (only the compared fields named)
    std::uint16_t word00;
    std::uint16_t word02;
    std::uint32_t dword04;
    std::uint8_t unk08[0x14 - 0x08];
    std::uint32_t dword14;
    std::uint8_t unk18[4];
    std::uint32_t dword1c;
    char name[0x100];  // +0x20
};
#pragma pack(pop)
static_assert(sizeof(GameChunkDescription) == 0x120);

}  // namespace

// Purpose: Equality callback of a vector of 16-bit values.
std::uint32_t __stdcall UShortVectorEquivalent(std::uint32_t a, std::uint32_t b) {
    return ReadAt<std::uint16_t>(a) == ReadAt<std::uint16_t>(b) ? 1 : 0;
}

// Purpose: Ordering callback of a sorted vector of strings (byte-wise, the
// shorter first on a tie).
std::uint32_t __stdcall StringVectorLessThan(std::uint32_t a, std::uint32_t b) {
    const auto* left = reinterpret_cast<const msvc6::String*>(a);
    const auto* right = reinterpret_cast<const msvc6::String*>(b);
    const char* rightText = msvc6::detail::CStr(right);
    const std::uint32_t common = left->len < right->len ? left->len : right->len;
    for (std::uint32_t i = 0; i < common; ++i) {
        const auto l = static_cast<std::uint8_t>(left->ptr[i]);
        const auto r = static_cast<std::uint8_t>(rightText[i]);
        if (l != r) {
            return l < r ? 1 : 0;
        }
    }
    return left->len < right->len ? 1 : 0;
}

// Purpose: Equality callback of the map file's vector of chunk descriptions.
std::uint32_t __stdcall ChunkDescriptionEquivalent(std::uint32_t a, std::uint32_t b) {
    const auto* left = reinterpret_cast<const GameChunkDescription*>(a);
    const auto* right = reinterpret_cast<const GameChunkDescription*>(b);
    const bool same = left->dword14 == right->dword14 && left->dword1c == right->dword1c &&
                      S3RE_CALL(kStrncmp, msvc6::Crt_strncmp)(left->name, right->name, sizeof(left->name)) == 0 &&
                      left->word00 == right->word00 && left->word02 == right->word02 && left->dword04 == right->dword04;
    return same ? 1 : 0;
}

namespace {

// The key of a dictionary's node.
template <typename Pair>
std::uint32_t KeyOf(const SkipLinks* node) {
    return SkipNode<Pair>::Of(node)->pair.key;
}

}  // namespace

// Purpose: Key comparisons of the skip-list dictionaries (the menus'
// string tables, the map file's chunk cache): the node's key against a key.
std::uint32_t __stdcall SkipDictKeyLess_457a70(const s3re::watcom::SkipLinks* node, const std::uint32_t* key) {
    return KeyOf<StringKeyVal>(node) < *key ? 1 : 0;
}
std::uint32_t __stdcall SkipDictKeyLess_4a6b20(const s3re::watcom::SkipLinks* node, const std::uint32_t* key) {
    return KeyOf<DwordKeyVal>(node) < *key ? 1 : 0;
}
std::uint32_t __stdcall SkipDictKeyLess_428100(const s3re::watcom::SkipLinks* node, const std::int32_t* key) {
    return static_cast<std::int32_t>(KeyOf<DwordKeyVal>(node)) < *key ? 1 : 0;
}
std::uint32_t __stdcall SkipDictKeyEqual_4a6b00(const s3re::watcom::SkipLinks* node, const std::uint32_t* key) {
    return KeyOf<DwordKeyVal>(node) == *key ? 1 : 0;
}
// The sound effects' dictionaries of duplicate buffers.
std::uint32_t __stdcall SkipDictKeyEqual_5c33a0(const s3re::watcom::SkipLinks* node, const std::int32_t* key) {
    return static_cast<std::int32_t>(KeyOf<SoundBufferKeyVal>(node)) == *key ? 1 : 0;
}
std::uint32_t __stdcall SkipDictKeyLess_5c33c0(const s3re::watcom::SkipLinks* node, const std::int32_t* key) {
    return static_cast<std::int32_t>(KeyOf<SoundBufferKeyVal>(node)) < *key ? 1 : 0;
}
// The lobby's message blocks and the network's sync records.
std::uint32_t __stdcall SkipDictKeyEqual_6099e0(const s3re::watcom::SkipLinks* node, const std::uint32_t* key) {
    return KeyOf<MessageBlockKeyVal>(node) == *key ? 1 : 0;
}
std::uint32_t __stdcall SkipDictKeyLess_609a00(const s3re::watcom::SkipLinks* node, const std::uint32_t* key) {
    return KeyOf<MessageBlockKeyVal>(node) < *key ? 1 : 0;
}
std::uint32_t __stdcall SkipDictKeyEqual_4723c0(const s3re::watcom::SkipLinks* node, const std::uint32_t* key) {
    return KeyOf<SyncInfoKeyVal>(node) == *key ? 1 : 0;
}
std::uint32_t __stdcall SkipDictKeyLess_4723e0(const s3re::watcom::SkipLinks* node, const std::uint32_t* key) {
    return KeyOf<SyncInfoKeyVal>(node) < *key ? 1 : 0;
}

// Purpose: Equality callbacks of the screens' bool stack and message
// queue, and the ordering callback of the sorted int vector.
std::uint32_t __stdcall BoolListEquivalent(std::uint32_t a, std::uint32_t b) {
    return ReadAt<std::uint8_t>(a) == ReadAt<std::uint8_t>(b) ? 1 : 0;
}
std::uint32_t __stdcall MessageListEquivalent(std::uint32_t a, std::uint32_t b) {
    constexpr std::size_t kMessageBytes = 20;  // MsgConsole
    return std::memcmp(reinterpret_cast<const void*>(a), reinterpret_cast<const void*>(b), kMessageBytes) == 0 ? 1 : 0;
}
std::uint32_t __stdcall IntVectorLessThan(std::uint32_t a, std::uint32_t b) {
    return ReadAt<std::int32_t>(a) < ReadAt<std::int32_t>(b) ? 1 : 0;
}

namespace {
constexpr std::uintptr_t kMessageBlockKey = 0x00601500;  // a message block's key (forwards to 0x618250)
using KeyFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
}  // namespace

// Purpose: Equality callback of the lobby's vector of message blocks.
std::uint32_t __stdcall MessageBlockVectorEquivalent(std::uint32_t a, std::uint32_t b) {
    const std::uint32_t keyA = S3RE_CALL_AS(kMessageBlockKey, game::Lobby_GetMemberOfPartAt4, KeyFn)(a, nullptr);
    return keyA == S3RE_CALL_AS(kMessageBlockKey, game::Lobby_GetMemberOfPartAt4, KeyFn)(b, nullptr) ? 1 : 0;
}

S3RE_HOOK(0x00462850, UShortVectorEquivalent, decltype(&UShortVectorEquivalent), Original_UShortVectorEquivalent,
          UShortVectorEquivalent);
S3RE_HOOK(0x0044c910, StringVectorLessThan, decltype(&StringVectorLessThan), Original_StringVectorLessThan, StringVectorLessThan);
S3RE_HOOK(0x00499050, ChunkDescriptionEquivalent, decltype(&ChunkDescriptionEquivalent), Original_ChunkDescriptionEquivalent,
          ChunkDescriptionEquivalent);
S3RE_HOOK(0x00457a70, SkipDictKeyLess_457a70, decltype(&SkipDictKeyLess_457a70), Original_SkipDictKeyLess_457a70,
          SkipDictKeyLess_457a70);
S3RE_HOOK(0x004a6b20, SkipDictKeyLess_4a6b20, decltype(&SkipDictKeyLess_4a6b20), Original_SkipDictKeyLess_4a6b20,
          SkipDictKeyLess_4a6b20);
S3RE_HOOK(0x00428100, SkipDictKeyLess_428100, decltype(&SkipDictKeyLess_428100), Original_SkipDictKeyLess_428100,
          SkipDictKeyLess_428100);
S3RE_HOOK(0x004a6b00, SkipDictKeyEqual_4a6b00, decltype(&SkipDictKeyEqual_4a6b00), Original_SkipDictKeyEqual_4a6b00,
          SkipDictKeyEqual_4a6b00);
S3RE_HOOK(0x005c33a0, SkipDictKeyEqual_5c33a0, decltype(&SkipDictKeyEqual_5c33a0), Original_SkipDictKeyEqual_5c33a0,
          SkipDictKeyEqual_5c33a0);
S3RE_HOOK(0x005c33c0, SkipDictKeyLess_5c33c0, decltype(&SkipDictKeyLess_5c33c0), Original_SkipDictKeyLess_5c33c0,
          SkipDictKeyLess_5c33c0);
S3RE_HOOK(0x00437530, PlayerVectorEquivalent, decltype(&PlayerVectorEquivalent), Original_PlayerVectorEquivalent,
          PlayerVectorEquivalent);
S3RE_HOOK(0x00437550, TeamVectorLessThan, decltype(&TeamVectorLessThan), Original_TeamVectorLessThan, TeamVectorLessThan);
S3RE_HOOK(0x0044c4a0, LobbyVectorEquivalent, decltype(&LobbyVectorEquivalent), Original_LobbyVectorEquivalent,
          LobbyVectorEquivalent);
S3RE_HOOK(0x0044cb00, VectorCallback_44cb00, decltype(&VectorCallback_44cb00), Original_VectorCallback_44cb00,
          VectorCallback_44cb00);
S3RE_HOOK(0x0044cbc0, VectorCallback_44cbc0, decltype(&VectorCallback_44cbc0), Original_VectorCallback_44cbc0,
          VectorCallback_44cbc0);
S3RE_HOOK(0x00462960, VectorCallback_462960, decltype(&VectorCallback_462960), Original_VectorCallback_462960,
          VectorCallback_462960);
S3RE_HOOK(0x00462980, VectorCallback_462980, decltype(&VectorCallback_462980), Original_VectorCallback_462980,
          VectorCallback_462980);
S3RE_HOOK(0x004682f0, VectorCallback_4682f0, decltype(&VectorCallback_4682f0), Original_VectorCallback_4682f0,
          VectorCallback_4682f0);
S3RE_HOOK(0x00541650, VectorCallback_541650, decltype(&VectorCallback_541650), Original_VectorCallback_541650,
          VectorCallback_541650);
S3RE_HOOK(0x00541670, VectorCallback_541670, decltype(&VectorCallback_541670), Original_VectorCallback_541670,
          VectorCallback_541670);
S3RE_HOOK(0x005b7aa0, VectorCallback_5b7aa0, decltype(&VectorCallback_5b7aa0), Original_VectorCallback_5b7aa0,
          VectorCallback_5b7aa0);
S3RE_HOOK(0x005b7bf0, VectorCallback_5b7bf0, decltype(&VectorCallback_5b7bf0), Original_VectorCallback_5b7bf0,
          VectorCallback_5b7bf0);
S3RE_HOOK(0x005bdbb0, VectorCallback_5bdbb0, decltype(&VectorCallback_5bdbb0), Original_VectorCallback_5bdbb0,
          VectorCallback_5bdbb0);
S3RE_HOOK(0x005dd740, VectorCallback_5dd740, decltype(&VectorCallback_5dd740), Original_VectorCallback_5dd740,
          VectorCallback_5dd740);
S3RE_HOOK(0x005dd880, VectorCallback_5dd880, decltype(&VectorCallback_5dd880), Original_VectorCallback_5dd880,
          VectorCallback_5dd880);
S3RE_HOOK(0x005ddb80, VectorCallback_5ddb80, decltype(&VectorCallback_5ddb80), Original_VectorCallback_5ddb80,
          VectorCallback_5ddb80);
S3RE_HOOK(0x00609920, VectorCallback_609920, decltype(&VectorCallback_609920), Original_VectorCallback_609920,
          VectorCallback_609920);
S3RE_HOOK(0x00472180, VectorCallback_472180, decltype(&VectorCallback_472180), Original_VectorCallback_472180,
          VectorCallback_472180);
S3RE_HOOK(0x004721a0, VectorCallback_4721a0, decltype(&VectorCallback_4721a0), Original_VectorCallback_4721a0,
          VectorCallback_4721a0);
S3RE_HOOK(0x00472220, VectorCallback_472220, decltype(&VectorCallback_472220), Original_VectorCallback_472220,
          VectorCallback_472220);
S3RE_HOOK(0x004722a0, VectorCallback_4722a0, decltype(&VectorCallback_4722a0), Original_VectorCallback_4722a0,
          VectorCallback_4722a0);
S3RE_HOOK(0x004722c0, VectorCallback_4722c0, decltype(&VectorCallback_4722c0), Original_VectorCallback_4722c0,
          VectorCallback_4722c0);
S3RE_HOOK(0x00472340, VectorCallback_472340, decltype(&VectorCallback_472340), Original_VectorCallback_472340,
          VectorCallback_472340);
S3RE_HOOK(0x005b7930, VectorCallback_5b7930, decltype(&VectorCallback_5b7930), Original_VectorCallback_5b7930,
          VectorCallback_5b7930);
S3RE_HOOK(0x00462ac0, VectorCallback_462ac0, decltype(&VectorCallback_462ac0), Original_VectorCallback_462ac0,
          VectorCallback_462ac0);
S3RE_HOOK(0x00462ae0, VectorCallback_462ae0, decltype(&VectorCallback_462ae0), Original_VectorCallback_462ae0,
          VectorCallback_462ae0);
S3RE_HOOK(0x005f3da0, VectorCallback_5f3da0, decltype(&VectorCallback_5f3da0), Original_VectorCallback_5f3da0,
          VectorCallback_5f3da0);
S3RE_HOOK(0x005f3dc0, VectorCallback_5f3dc0, decltype(&VectorCallback_5f3dc0), Original_VectorCallback_5f3dc0,
          VectorCallback_5f3dc0);
S3RE_HOOK(0x006099e0, SkipDictKeyEqual_6099e0, decltype(&SkipDictKeyEqual_6099e0), Original_SkipDictKeyEqual_6099e0, SkipDictKeyEqual_6099e0);
S3RE_HOOK(0x00609a00, SkipDictKeyLess_609a00, decltype(&SkipDictKeyLess_609a00), Original_SkipDictKeyLess_609a00, SkipDictKeyLess_609a00);
S3RE_HOOK(0x004723c0, SkipDictKeyEqual_4723c0, decltype(&SkipDictKeyEqual_4723c0), Original_SkipDictKeyEqual_4723c0, SkipDictKeyEqual_4723c0);
S3RE_HOOK(0x004723e0, SkipDictKeyLess_4723e0, decltype(&SkipDictKeyLess_4723e0), Original_SkipDictKeyLess_4723e0, SkipDictKeyLess_4723e0);
S3RE_HOOK(0x00427f80, BoolListEquivalent, decltype(&BoolListEquivalent), Original_BoolListEquivalent, BoolListEquivalent);
S3RE_HOOK(0x00427fa0, MessageListEquivalent, decltype(&MessageListEquivalent), Original_MessageListEquivalent, MessageListEquivalent);
S3RE_HOOK(0x00414180, IntVectorLessThan, decltype(&IntVectorLessThan), Original_IntVectorLessThan, IntVectorLessThan);
S3RE_HOOK(0x00609ce0, MessageBlockVectorEquivalent, decltype(&MessageBlockVectorEquivalent), Original_MessageBlockVectorEquivalent, MessageBlockVectorEquivalent);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the operator replaced by a recording stub that returns a random
// 32-bit value (fixed per case); compared: the calls and EAX.
// ---------------------------------------------------------------------------

namespace {

std::uint32_t g_stubResult = 0;

template <std::uintptr_t Member>
bool CompareCallback(test::Context& ctx, VectorCallbackFn original, VectorCallbackFn candidate, int cases) {
    for (int i = 0; i < cases; ++i) {
        const std::uint32_t a = ctx.rng().Next32();
        const std::uint32_t b = ctx.rng().Next32();
        g_stubResult = ctx.rng().Next32();
        std::uint32_t ra = 0, rb = 0;
        std::vector<test::StubCall> callsA, callsB;
        {
            test::CalleeStubs stubs;
            stubs.Install<1, Member>([](game::CGameData*, std::uint32_t, const std::uint32_t*) { return g_stubResult; });
            ra = original(a, b);
            callsA = stubs.Take();
            rb = candidate(a, b);
            callsB = stubs.Take();
        }
        if (!S3RE_EXPECT_EQ(ra, rb) || !S3RE_EXPECT(callsA == callsB)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return false;
        }
    }
    return true;
}

// Wrong: the operands swapped.
std::uint32_t __stdcall WrongTeamLessThan(std::uint32_t a, std::uint32_t b) {
    return CompareThrough(reinterpret_cast<MemberCompareFn>(kTeamLess), b, a);
}

// The inline callbacks on two random 0x140-byte buffers (often alike):
// keys/values, strings (a length up to 12, buffers sometimes null or
// sharing a prefix), chunk descriptions with names alike or not.
struct InlineCase {
    VectorCallbackFn original;
    VectorCallbackFn ours;
};

// A function-local table (built on the first call, when the test runs): at
// namespace scope it would copy the Original_ pointers at DLL start-up,
// before the hooks are installed, i.e. the hooked addresses (ours).
const std::vector<InlineCase>& InlineCases() {
    static const std::vector<InlineCase> table = {
        {Original_UShortVectorEquivalent, &UShortVectorEquivalent},
        {Original_StringVectorLessThan, &StringVectorLessThan},
        {Original_ChunkDescriptionEquivalent, &ChunkDescriptionEquivalent},
        {static_cast<VectorCallbackFn>(test::AnyFunction(Original_SkipDictKeyLess_457a70)),
         static_cast<VectorCallbackFn>(test::AnyFunction(&SkipDictKeyLess_457a70))},
        {static_cast<VectorCallbackFn>(test::AnyFunction(Original_SkipDictKeyLess_4a6b20)),
         static_cast<VectorCallbackFn>(test::AnyFunction(&SkipDictKeyLess_4a6b20))},
        {static_cast<VectorCallbackFn>(test::AnyFunction(Original_SkipDictKeyLess_428100)),
         static_cast<VectorCallbackFn>(test::AnyFunction(&SkipDictKeyLess_428100))},
        {static_cast<VectorCallbackFn>(test::AnyFunction(Original_SkipDictKeyEqual_4a6b00)),
         static_cast<VectorCallbackFn>(test::AnyFunction(&SkipDictKeyEqual_4a6b00))},
        {static_cast<VectorCallbackFn>(test::AnyFunction(Original_SkipDictKeyEqual_5c33a0)),
         static_cast<VectorCallbackFn>(test::AnyFunction(&SkipDictKeyEqual_5c33a0))},
        {static_cast<VectorCallbackFn>(test::AnyFunction(Original_SkipDictKeyLess_5c33c0)),
         static_cast<VectorCallbackFn>(test::AnyFunction(&SkipDictKeyLess_5c33c0))},
        {static_cast<VectorCallbackFn>(test::AnyFunction(Original_SkipDictKeyEqual_6099e0)),
         static_cast<VectorCallbackFn>(test::AnyFunction(&SkipDictKeyEqual_6099e0))},
        {static_cast<VectorCallbackFn>(test::AnyFunction(Original_SkipDictKeyLess_609a00)),
         static_cast<VectorCallbackFn>(test::AnyFunction(&SkipDictKeyLess_609a00))},
        {static_cast<VectorCallbackFn>(test::AnyFunction(Original_SkipDictKeyEqual_4723c0)),
         static_cast<VectorCallbackFn>(test::AnyFunction(&SkipDictKeyEqual_4723c0))},
        {static_cast<VectorCallbackFn>(test::AnyFunction(Original_SkipDictKeyLess_4723e0)),
         static_cast<VectorCallbackFn>(test::AnyFunction(&SkipDictKeyLess_4723e0))},
        {Original_BoolListEquivalent, &BoolListEquivalent},
        {Original_MessageListEquivalent, &MessageListEquivalent},
        {Original_IntVectorLessThan, &IntVectorLessThan},
    };
    return table;
}

constexpr std::size_t kBuffer = 0x160;
constexpr std::size_t kKeyOffset = 0x30;  // a and b point this far into their buffers (keys up to 0x28 before)

void PutString(test::Rng& rng, std::uint8_t* buffer, char* text, const char* other) {
    const std::uint32_t len = rng.Below(13);
    static constexpr char kLetters[] = {'a', 'b', static_cast<char>(0x80), static_cast<char>(0xff)};
    for (std::uint32_t k = 0; k < len; ++k) {
        text[k] = other != nullptr && rng.Chance(3, 4) ? other[k] : kLetters[rng.Below(4)];
    }
    text[len] = 0;
    const bool none = len == 0 && rng.Chance(1, 2);
    const std::uint32_t ptr = none ? 0 : reinterpret_cast<std::uint32_t>(text);
    std::memcpy(buffer + kKeyOffset + 4, &ptr, 4);
    std::memcpy(buffer + kKeyOffset + 8, &len, 4);
}

bool CompareInline(test::Context& ctx, const InlineCase& c, int cases) {
    std::uint8_t a[kBuffer], b[kBuffer];
    char textA[16], textB[16];
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(a, sizeof(a));
        // b: a copy with a few bytes changed (or all random).
        std::memcpy(b, a, sizeof(b));
        if (rng.Chance(1, 4)) {
            rng.Fill(b, sizeof(b));
        } else {
            for (std::uint32_t k = rng.Below(3); k > 0; --k) {
                b[rng.Below(sizeof(b))] = static_cast<std::uint8_t>(rng.Next32());
            }
            if (rng.Chance(1, 3)) {
                b[kKeyOffset - 0x28 + rng.Below(0x2c)] ^= 1;  // near the keys
            }
        }
        // Strings (allocator, ptr, len, res) at the key offset (12 random
        // letters each; b often repeats a's).
        if (c.ours == &StringVectorLessThan) {
            std::memset(textA, 0, sizeof(textA));
            PutString(rng, a, textA, nullptr);
            PutString(rng, b, textB, textA);
        }
        const auto pa = reinterpret_cast<std::uint32_t>(a + kKeyOffset);
        const auto pb = reinterpret_cast<std::uint32_t>(b + kKeyOffset);
        if (!S3RE_EXPECT_EQ(c.original(pa, pb), c.ours(pa, pb))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return false;
        }
    }
    return true;
}

// Wrong: signed instead of unsigned.
std::uint32_t __stdcall WrongKeyLess(std::uint32_t node, std::uint32_t key) {
    return ReadAt<std::int32_t>(node - 8) < ReadAt<std::int32_t>(key) ? 1 : 0;
}


// The other member callbacks: a and b point at two random words (the
// pointer vectors' elements); the member replaced by a recording stub that
// returns a random value. Compared: the calls (ECX and the argument) and EAX.
template <std::uintptr_t Member>
bool CompareMember(test::Context& ctx, VectorCallbackFn original, VectorCallbackFn candidate, int cases) {
    for (int i = 0; i < cases; ++i) {
        std::uint32_t words[2];
        ctx.rng().Fill(words, sizeof(words));
        const auto a = reinterpret_cast<std::uint32_t>(&words[0]);
        const auto b = reinterpret_cast<std::uint32_t>(&words[1]);
        g_stubResult = ctx.rng().Next32();
        std::uint32_t ra = 0, rb = 0;
        std::vector<test::StubCall> callsA, callsB;
        {
            test::CalleeStubs stubs;
            stubs.Install<1, Member>([](game::CGameData*, std::uint32_t, const std::uint32_t*) { return g_stubResult; });
            ra = original(a, b);
            callsA = stubs.Take();
            rb = candidate(a, b);
            callsB = stubs.Take();
        }
        if (!S3RE_EXPECT_EQ(ra, rb) || !S3RE_EXPECT(callsA == callsB)) {
            ctx.Fail(__FILE__, __LINE__, "  member 0x%x case %d", static_cast<unsigned>(Member), i);
            return false;
        }
    }
    return true;
}

struct MemberCase {
    VectorCallbackFn original;
    VectorCallbackFn ours;
    bool (*compare)(test::Context&, VectorCallbackFn, VectorCallbackFn, int);
};

// A function-local table (built on the first call, when the test runs): at
// namespace scope it would copy the Original_ pointers at DLL start-up,
// before the hooks are installed, i.e. the hooked addresses (ours).
const std::vector<MemberCase>& MemberCases() {
    static const std::vector<MemberCase> table = {
        {Original_VectorCallback_44cb00, &VectorCallback_44cb00, &CompareMember<0x005dc780>},
        {Original_VectorCallback_44cbc0, &VectorCallback_44cbc0, &CompareMember<0x005dc460>},
        {Original_VectorCallback_462960, &VectorCallback_462960, &CompareMember<0x005bb340>},
        {Original_VectorCallback_462980, &VectorCallback_462980, &CompareMember<0x005bb3a0>},
        {Original_VectorCallback_4682f0, &VectorCallback_4682f0, &CompareMember<0x005ba970>},
        {Original_VectorCallback_541650, &VectorCallback_541650, &CompareMember<0x005ec200>},
        {Original_VectorCallback_541670, &VectorCallback_541670, &CompareMember<0x005ec250>},
        {Original_VectorCallback_5b7aa0, &VectorCallback_5b7aa0, &CompareMember<0x005b69c0>},
        {Original_VectorCallback_5b7bf0, &VectorCallback_5b7bf0, &CompareMember<0x005b6c60>},
        {Original_VectorCallback_5bdbb0, &VectorCallback_5bdbb0, &CompareMember<0x005bd260>},
        {Original_VectorCallback_5dd740, &VectorCallback_5dd740, &CompareMember<0x005ebfd0>},
        {Original_VectorCallback_5dd880, &VectorCallback_5dd880, &CompareMember<0x005ed220>},
        {Original_VectorCallback_5ddb80, &VectorCallback_5ddb80, &CompareMember<0x005c4830>},
        {Original_VectorCallback_609920, &VectorCallback_609920, &CompareMember<0x006027d0>},
        {Original_VectorCallback_472180, &VectorCallback_472180, &CompareMember<0x0049d990>},
        {Original_VectorCallback_4721a0, &VectorCallback_4721a0, &CompareMember<0x0049d9c0>},
        {Original_VectorCallback_472220, &VectorCallback_472220, &CompareMember<0x0049d7f0>},
        {Original_VectorCallback_4722a0, &VectorCallback_4722a0, &CompareMember<0x0049d940>},
        {Original_VectorCallback_4722c0, &VectorCallback_4722c0, &CompareMember<0x0049d900>},
        {Original_VectorCallback_472340, &VectorCallback_472340, &CompareMember<0x0049d9f0>},
        {Original_VectorCallback_5b7930, &VectorCallback_5b7930, &CompareMember<0x0060ec00>},
        {Original_VectorCallback_462ac0, &VectorCallback_462ac0, &CompareMember<0x005c0f80>},
        {Original_VectorCallback_462ae0, &VectorCallback_462ae0, &CompareMember<0x005c0fa0>},
        {Original_VectorCallback_5f3da0, &VectorCallback_5f3da0, &CompareMember<0x005ed220>},
        {Original_VectorCallback_5f3dc0, &VectorCallback_5f3dc0, &CompareMember<0x005ed3e0>},
    };
    return table;
}

// Wrong: the pointer form without dereferencing / AL not zero-extended.
std::uint32_t __stdcall WrongPointerCallback(std::uint32_t a, std::uint32_t b) {
    return S3RE_CALL(0x0049d990, game::CExecuteType_Equal)(reinterpret_cast<s3re::game::net::CExecuteType*>(a), nullptr, reinterpret_cast<s3re::game::net::CExecuteType*>(b));
}
std::uint32_t __stdcall WrongByteCallback(std::uint32_t a, std::uint32_t b) {
    return ComparePointees(reinterpret_cast<MemberCompareFn>(0x005c0f80), a, b);
}

}  // namespace

// The message-block callback: the key function stubbed (keys 0..3 for a
// and b, so often equal).
std::uint32_t g_keys[2] = {};
int g_nextKey = 0;

bool CompareKeyCallback(test::Context& ctx, VectorCallbackFn candidate, int cases) {
    for (int i = 0; i < cases; ++i) {
        g_keys[0] = ctx.rng().Below(4);
        g_keys[1] = ctx.rng().Below(4);
        std::uint32_t words[2];
        ctx.rng().Fill(words, sizeof(words));
        const auto a = reinterpret_cast<std::uint32_t>(&words[0]);
        const auto b = reinterpret_cast<std::uint32_t>(&words[1]);
        std::uint32_t ra = 0, rb = 0;
        std::vector<test::StubCall> callsA, callsB;
        {
            test::CalleeStubs stubs;
            stubs.Install<0, kMessageBlockKey>([](game::CGameData*, std::uint32_t, const std::uint32_t*) {
                const std::uint32_t key = g_keys[g_nextKey];
                g_nextKey = 1 - g_nextKey;
                return key;
            });
            g_nextKey = 0;
            ra = Original_MessageBlockVectorEquivalent(a, b);
            callsA = stubs.Take();
            g_nextKey = 0;
            rb = candidate(a, b);
            callsB = stubs.Take();
        }
        if (!S3RE_EXPECT_EQ(ra, rb) || !S3RE_EXPECT(callsA == callsB)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return false;
        }
    }
    return true;
}

// Wrong: the keys read in the other order.
std::uint32_t __stdcall WrongKeyCallback(std::uint32_t a, std::uint32_t b) {
    const std::uint32_t keyB = S3RE_CALL_AS(kMessageBlockKey, game::Lobby_GetMemberOfPartAt4, KeyFn)(b, nullptr);
    return keyB == S3RE_CALL_AS(kMessageBlockKey, game::Lobby_GetMemberOfPartAt4, KeyFn)(a, nullptr) ? 1 : 0;
}

S3RE_TEST(WatcomMemberCallbacks_MatchOriginal) {
    for (const MemberCase& c : MemberCases()) {
        if (!c.compare(ctx, c.original, c.ours, 200)) {
            return;
        }
    }
    CompareKeyCallback(ctx, &MessageBlockVectorEquivalent, 200);
}

S3RE_TEST(WatcomMemberCallbacks_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareMember<0x0049d990>(probe, Original_VectorCallback_472180, &WrongPointerCallback, 20);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareMember<0x005c0f80>(probe, Original_VectorCallback_462ac0, &WrongByteCallback, 20);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareKeyCallback(probe, &WrongKeyCallback, 20);
        S3RE_EXPECT(probe.failures() > 0);
    }
}

S3RE_TEST(WatcomInlineCallbacks_MatchOriginal) {
    for (const InlineCase& c : InlineCases()) {
        if (!CompareInline(ctx, c, 3000)) {
            return;
        }
    }
}

S3RE_TEST(WatcomInlineCallbacks_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareInline(probe, {static_cast<VectorCallbackFn>(test::AnyFunction(Original_SkipDictKeyLess_4a6b20)), &WrongKeyLess}, 200);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(WatcomVectorCallbacks_MatchOriginal) {
    CompareCallback<kPlayerEqual>(ctx, Original_PlayerVectorEquivalent, &PlayerVectorEquivalent, 300) &&
        CompareCallback<kTeamLess>(ctx, Original_TeamVectorLessThan, &TeamVectorLessThan, 300) &&
        CompareCallback<kLobbyEqual>(ctx, Original_LobbyVectorEquivalent, &LobbyVectorEquivalent, 300);
}

S3RE_TEST(WatcomVectorCallbacks_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareCallback<kTeamLess>(probe, Original_TeamVectorLessThan, &WrongTeamLessThan, 20);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
