// LobbyClient::priv::CLobbySession::Logout (0x005c5e80) (Dirk\
// lobbyclient.cpp; layout lobby::LobbySession in lobby_client_layout.h;
// lobbyclient-r17). thiscall, no arguments.
//
// IsConnectionLost (0x5cb7d0, AL): EAX its own, nothing else. Otherwise the
// session's critical section entered (0x60d670 on +0x4c); in a try block
// (catch(...) leaves the section and rethrows):
// - with a server connection id (+0x58): a Lobby::CLMLogout (0x5e22d0) sent
//   (0x606ff0 (+0x58, message, 0)) and destroyed (0x602190; unwinding
//   through the thunk 0x434680), then the protocol's 0x608ea0 (+0x58);
// - +0x118 = 2, +0x115 = 0, +0x58 = 0, +0x1a4 = -1;
// - the string +0x1a8 assigned "" (0x7a7868) through a temporary (its
//   allocator byte an uninitialized frame byte, never copied): _Tidy(false)
//   0x402170, assign(text, strlen) 0x4021c0, the string's assign(temp, 0,
//   npos) 0x401d60 (a throw there destroys the temporary by 0x401d20),
//   _Tidy(true) 0x402170;
// - the String vector +0x1b8: resize(0) 0x40a580, length = 0;
// - +0x7c (connection lost) = 0; the own player (+0x5c) deleted through its
//   slot 0 (1) when there is one, +0x5c = 0;
// - the vectors +0xdc (0x5df470 (0)) and +0xf8 (0x5deca0 (0)): length = 0;
// - the groups (+0x11c, 0x11c-byte elements) and the chat messages (+0x154,
//   0x20 bytes) cleared inline: slot 0 (0) of each of the `filled` (signed,
//   re-read) elements, operator delete of the block (also a null one),
//   filled = (filled < 0 ? filled : 0), block = capacity = length = 0.
// The section left; EAX: Leave's.
//
// GetTextMessage (0x005cb4d0) (id, std::string* text, WCValVector<String>*
// arguments) ret 0xc (lobbyclient-r17): AL. IsConnectionLost: AL = 1 (the
// rest of EAX its own). Otherwise under the section, in a try block
// (catch(...) leaves it and rethrows): when +0x1a4 is not the id, the
// name +0x1a8 = "" (as in Logout, the temporary's allocator byte is the
// id's top byte), the String vector +0x1b8 resized to 0 (length 0), +0x1a4
// = id and a Lobby::CLMGetTextMessage (0x5ea2c0 (id)) sent (+0x58) and
// destroyed. Then, when the name differs from "" (compare(0, length, "",
// 0) 0x40a140 non-zero): *text = the name (0x401d60 (name, 0, npos)); the
// arguments assigned the vector +0x1b8 unless the same object (operator=
// inlined: resize(0) 0x40a580 and, when non-zero with a length, length 0;
// base_copy 0x40a380; grow and, with a block, length copied, else length
// 0); the name reset to "" again, the vector +0x1b8 resized to 0 (length
// 0), +0x1a4 = -1; AL = 1. Otherwise AL = 0. The section left (the rest of
// EAX Leave's). Unwinding (EH map 0x684600): the temporaries (0x401d20,
// the message through 0x434680), then the section.
//
// CLobbySession::vf00_sub48 (0x005cbad0) (message) ret 4, on the
// CLMMessageHandler base (+0x48) (lobbyclient-r17): sends a protocol
// datagram, with a packet-loss simulation that never triggers: when the
// CRT's rand (0x61f802) is below 40000 (always: rand is at most 32767),
// Lobby::CUDPSession::SendTo (0x5ee580 on the session: (the message's +0x14
// 0x49f590, its +4's id 0x601500, its 0x601550)); EAX SendTo's. Otherwise
// DebugLog "Dropped %u bytes to %s" (0x7a1ca8; the message's 0x601550 and
// the text of the string 0x5ecee0 (&local, 1) returns for its address
// object, "" 0x6553a0 without a buffer) and the local string destroyed
// inline (split by _Grow + copy + _Eos, erase setting the length; EAX what
// that leaves). Unwinding (EH map 0x6846d0): the string (0x401b60; 0x401d20
// during the inline destruction).
//
// Lobby_sub_5c5c10, ours Logon (0x005c5c10) (const addresses*, a2..a5) ret
// 0x14 (lobbyclient-r17): IsConnectionLost: EAX 2. Otherwise under the
// section, in a try block (catch(...) leaves it and rethrows): +0x115 = 1;
// when the state (+0x118) is 2: state 3, and unless the logon is already
// running (+0x7d): +0x7d = 1, the server addresses (+0xf8) assigned
// *addresses (operator= inlined: bare resize(0) 0x5deca0, length 0 when it
// returned non-zero with a length; 0x5e09d0), then for each address i (the
// length re-read): a sender added for it (CUDPSession::AddSender 0x5ee8a0
// with the element at CheckIndex(i) 0x5dee90), the protocol's OpenPlayer
// (0x608a80) with the sender; the address's text (0x5ecee0 (&local, 1) on
// the element at the inlined operator[] (i): out of range with elements:
// clamped after the error hook; none: the error hook twice, then unless
// the capacity is 0 and resize(1) 0x5e0a10 fails (index 0 only), slot 1
// (0) and length 1, index 0) logged ("Searching Lobby Server at %s" 0x7a1a68) and the local
// string destroyed (_Split 0x4020a0, erase inline setting the length,
// _Tidy(true) 0x402170); a Lobby::CLMLogon (0x5e1d50 (a2..a5)) sent to the
// sender and destroyed. Then, unless the state is 3, +0x7d = 0. The
// section left; EAX: the state. Unwinding (EH map 0x6837f0): the local
// string (0x401b60; 0x401d20 while it is split or erased), the message
// (0x434680), then the section.
//
// JoinGroup (0x005ca430) (group, a2) ret 8 (lobbyclient-r17):
// IsConnectionLost (EAX its own) or, under the section in a try block
// (catch(...) leaves it and rethrows): the own player's (+0x5c) name into
// a local string (CPlayer::GetName 0x5da3b0), its address (GetAddress
// 0x5da4e0), its id and the group's id (0x618250); a Lobby::
// CLMAddPlayerToGroup (0x5e4e10 (group id, player id, a2, address, name))
// sent (+0x58) and destroyed. The local string destroyed inline as
// erase(0, npos) followed by _Tidy(true): a shared buffer (count byte 1..
// 0xfe) first split (_Tidy(true) 0x402170, _Grow(strlen of the old text,
// 1) 0x401f80, the text copied, _Eos 0x401f60); erase moves the rest down
// (memmove 0x61e860) and _Grow(rest, 0) -> length = rest and its zero;
// the buffer freed (count 0 or 0xff) or its count decremented; the fields
// zeroed. The section left; EAX: Leave's. Unwinding (EH map 0x684268): the
// message (0x434680) and the string (0x401b60; during the inline
// destruction 0x401d20), then the section.
//
// CreateGameGroup (0x005ca7d0) (parent, a2, a3, flags, a5, a6, const
// guid* (16 bytes), a8..a14) ret 0x38 (lobbyclient-r17): IsConnectionLost
// (EAX its own) or, under the section in a try block (catch(...) leaves it
// and rethrows): a local Lobby::CGroupEntry (0x5e3aa0); a local copy of the
// session's own socket address (+4; 0x5ecd50) with port 0 (SetPort
// 0x5ecec0); the entry's address assigned the own player's (GetAddress
// 0x5da4e0, then 0x5ed590 on the entry); the entry's guid = *a7, +0x34 =
// a11, +0x38 = a9, +0x3c = a10, +0x40 = a12, +0x44 = a8; a Lobby::
// CLMAddGroupToGroup2 (0x5e3b40 (id of parent, -1, a2, a3, a5, flags, a6,
// &entry)), with flag 0x40000 also AppendSizedBlock (0x5e3c90 (a13, a14));
// the message (its address, not the constructor's EAX) sent (+0x58) and
// destroyed (0x602190). Then the address copy's host string destroyed
// inline (the split by assign 0x4021c0, erase ending in _Eos), and the
// entry's address host string likewise (the split by assign, erase setting
// the length and zero). The section left; EAX: Leave's. Unwinding (EH map
// 0x684338): the message (0x434680), the copy (0x411980), the entry
// (0x450ae0); during the inline destructions 0x401d20 on the string (and
// the entry after the copy's).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
void __cdecl JmpThunk_434680();                                             // msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
void* __fastcall Lobby_CLMLogout_Construct(void* self, void*);  // game/net/lobby_messages.cpp
void* __fastcall Lobby_CLMAddGroupToGroup2_Construct(void* self, void*, std::uint32_t a, std::uint32_t b,
                                                     const ::s3re::msvc6::String* text1,
                                                     const ::s3re::msvc6::String* text2,
                                                     const ::s3re::msvc6::String* text3, std::uint32_t flags,
                                                     std::uint32_t d,
                                                     const lobby::GroupRecord* group);  // game/net/lobby_messages.cpp
void __cdecl Lobby_GetMemberOfPartAt4();  // game/framework/forwarding_thunks.cpp (naked)
std::uint32_t __fastcall Lobby_CLobbyProtocol_SendMessage(
    void* self, void*, std::uint32_t key, void* message,
    std::uint32_t direct);                                             // game/net/protocol_send_message.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);  // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_Update_608ea0(void* self, void*,
                                                            std::uint32_t index);  // game/net/protocol_players.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_IsConnectionLost(void* self,
                                                                    void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Enter(void* self, void*);    // game/framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Leave(void* self, void*);    // game/framework/win32_locks.cpp
void* __fastcall Lobby_CLMGetTextMessage_Construct(void* self, void*,
                                                   std::uint32_t id);  // game/net/lobby_messages.cpp
::s3re::msvc6::String* __fastcall Lobby_CSocketAddress_GetText(
    void* self, void*, ::s3re::msvc6::String* result, std::uint32_t withPort);  // game/net/lobby_address_text.cpp
std::uint32_t __fastcall GetMemberDword14(void* self, void*);  // game/framework/folded_getters.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_GetSize(void* self, void* edx);  // game/net/protocol_lifetime.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_GetName(void* self, void*,
                                                     std::uint32_t result);  // game/net/lobby_player_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_GetAddress(void* self, void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);               // game/framework/folded_getters.cpp
void* __fastcall Lobby_CLMAddPlayerToGroup_Construct(
    void* self, void*, std::uint32_t a, std::uint32_t b, const ::s3re::msvc6::String* text1, const void* address,
    const ::s3re::msvc6::String* text2);  // game/net/lobby_messages.cpp
std::uint32_t __fastcall Lobby_AppendSizedBlock(void* self, void*, const void* bytes,
                                                std::uint32_t size);  // game/net/lobby_socket_address.cpp
void __fastcall DestroyStringMember14_411980(void* self, void*);      // game/framework/string_members.cpp
void __fastcall DestroyStringMember14_450ae0(void* self, void*);      // game/framework/string_members.cpp
void* __fastcall Lobby_CGroupEntry_Construct(void* self, void*);      // game/net/lobby_socket_address.cpp
void* __fastcall Lobby_CSocketAddress_Copy(void* self, void*,
                                           const void* other);  // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_CSocketAddress_SetPort(void* self, void*,
                                                      std::uint32_t port);     // game/net/lobby_socket_address.cpp
void* __fastcall LobbyRecord_Assign_5ed590(void* self, void*, const void* x);  // game/framework/string_members.cpp
std::int32_t __fastcall Lobby_CUDPSession_SendTo(void* self, void*, void* to, const void* data,
                                                 std::uint32_t size);  // game/net/lobby_udp_session.cpp
void NoOp();                                                           // game/ai/ai_constant_slots.cpp
void* __fastcall Lobby_CLMLogon_Construct(void* self, void*, const ::s3re::msvc6::String* user,
                                          const ::s3re::msvc6::String* password, std::uint32_t version,
                                          const ::s3re::msvc6::String* serial);  // game/net/lobby_messages.cpp
std::uint32_t __fastcall Lobby_CUDPSession_AddSender(void* self, void*,
                                                     std::uint32_t address);  // game/net/lobby_udp_senders.cpp
std::uint32_t __fastcall Lobby_CLobbyProtocol_OpenPlayer(void* self, void*,
                                                         std::uint32_t key);  // game/net/protocol_index.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall StringVector_Resize(::s3re::watcom::PtrVector* self, void*,
                                             std::uint32_t n);  // watcom/string_vector.cpp
std::uint32_t __fastcall LobbyPairVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                    std::uint32_t n);  // watcom/lobby_pair_vectors.cpp
std::uint32_t __fastcall SocketAddressVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                        std::uint32_t n);  // watcom/lobby_pair_vectors.cpp
void __fastcall StringVector_BaseCopy(::s3re::watcom::VectorBase* self, void*,
                                      const ::s3re::watcom::VectorBase* from);     // watcom/string_vector.cpp
std::uint32_t __fastcall VectorResize_5e0a10(void* self, void*, std::uint32_t n);  // watcom/lobby_containers.cpp
std::uint32_t __fastcall VectorAssign_5e09d0(void* self, void*,
                                             std::uint32_t other);  // watcom/lobby_containers.cpp
std::uint32_t __fastcall SocketAddressVector_CheckIndex(::s3re::watcom::VectorBase* self, void*,
                                                        std::uint32_t index);  // watcom/lobby_vector_members.cpp
}  // namespace s3re::watcom
namespace s3re::msvc6 {
std::int32_t __fastcall String_CompareChars(const ::s3re::msvc6::String* self, void*, std::uint32_t pos,
                                            std::uint32_t n0, const char* s,
                                            std::uint32_t count);      // msvc6/string.cpp
void* __cdecl Crt_memmove(void* to, const void* from, std::size_t n);  // msvc6/crt_strings.cpp
std::uint32_t __cdecl Crt_rand();                                      // msvc6/crt_random.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

using lobby::LobbySession;
using lobby::VectorOf;

using LogoutFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using TextMessageFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t id, std::uint32_t text,
                                                 std::uint32_t arguments);

using JoinGroupFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t group, std::uint32_t a2);

using CreateGameGroupFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t parent, std::uint32_t a2,
                                                     std::uint32_t a3, std::uint32_t flags, std::uint32_t a5,
                                                     std::uint32_t a6, std::uint32_t guid, std::uint32_t a8,
                                                     std::uint32_t a9, std::uint32_t a10, std::uint32_t a11,
                                                     std::uint32_t a12, std::uint32_t a13, std::uint32_t a14);

using SendDatagramFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t message);

using LogonFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t addresses, std::uint32_t a2,
                                           std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);

std::uint32_t __fastcall LobbyClient_CLobbySession_Logout(void* self, void* edx);
std::uint32_t __fastcall LobbyClient_CLobbySession_Logon(void* self, void* edx, std::uint32_t addresses,
                                                        std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                                        std::uint32_t a5);
std::uint32_t __fastcall LobbyClient_CLobbySession_vf00_sub48(void* self, void* edx, std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CLobbySession_CreateGameGroup(void* self, void* edx, std::uint32_t parent,
                                                                  std::uint32_t a2, std::uint32_t a3,
                                                                  std::uint32_t flags, std::uint32_t a5,
                                                                  std::uint32_t a6, std::uint32_t guid,
                                                                  std::uint32_t a8, std::uint32_t a9,
                                                                  std::uint32_t a10, std::uint32_t a11,
                                                                  std::uint32_t a12, std::uint32_t a13,
                                                                  std::uint32_t a14);
std::uint32_t __fastcall LobbyClient_CLobbySession_JoinGroup(void* self, void* edx, std::uint32_t group,
                                                            std::uint32_t a2);
std::uint32_t __fastcall LobbyClient_CLobbySession_GetTextMessage(void* self, void* edx, std::uint32_t id,
                                                                 std::uint32_t text, std::uint32_t arguments);

namespace {

// Lobby::CSocketAddress and Lobby::CGroupEntry (as in lobby_socket_address.cpp).
struct SocketAddressValue {
    std::uint8_t unk00[0x14];
    msvc6::String host;  // +0x14
};
static_assert(sizeof(SocketAddressValue) == 0x24);

struct GroupEntryValue {
    SocketAddressValue address;  // +0x00
    std::uint32_t guid[4];       // +0x24
    std::uint32_t a34;           // +0x34
    std::uint32_t a38;           // +0x38
    std::uint32_t a3c;           // +0x3c
    std::uint32_t a40;           // +0x40
    std::uint32_t a44;           // +0x44
};
static_assert(sizeof(GroupEntryValue) == 0x48);

constexpr std::uintptr_t kIsConnectionLost = 0x005cb7d0;  // CLobbySession::IsConnectionLost (AL)
constexpr std::uintptr_t kSectionEnter = 0x0060d670;      // Win32::CCriticalSection::Enter
constexpr std::uintptr_t kSectionLeave = 0x0060d680;      // Win32::CCriticalSection::Leave
constexpr std::uintptr_t kLogoutConstruct = 0x005e22d0;   // Lobby::CLMLogout::CLMLogout
constexpr std::uintptr_t kConnectionSend = 0x00606ff0;    // the connection's send (to, message, 0)
constexpr std::uintptr_t kGenericDestroy = 0x00602190;    // Lobby::CLMGeneric::~CLMGeneric
constexpr std::uintptr_t kGenericDestroyThunk = 0x00434680;  // jmp 0x602190 (the EH map's unwind action)
constexpr std::uintptr_t kProtocolClose = 0x00608ea0;     // Lobby::CLobbyProtocol::Update_608ea0 (id)
constexpr std::uintptr_t kStringTidy = 0x00402170;        // std::string::_Tidy(bool)
constexpr std::uintptr_t kStringAssignText = 0x004021c0;  // std::string::assign(const char*, n)
constexpr std::uintptr_t kStringAssignSubstr = 0x00401d60;  // std::string::assign(const string&, pos, n)
S3RE_CODE_CONSTANT std::uintptr_t kStringTidyFree = S3RE_CODE(0x00401d20, String_TidyFree);    // std::string::_Tidy(true), out of line
constexpr std::uintptr_t kStringVectorResize = 0x0040a580;  // WCValVector<String>::resize
constexpr std::uintptr_t kVectorDcResize = 0x005df470;    // Lobby_sub_5df470 (the +0xdc vector's resize)
constexpr std::uintptr_t kAddressesResize = 0x005deca0;   // Lobby_sub_5deca0 (bare resize, CSocketAddress)

constexpr std::uintptr_t kStringCompareChars = 0x0040a140;  // std::string::compare(pos, n, text, count)
constexpr std::uintptr_t kStringVectorBaseCopy = 0x0040a380;  // WCBareVectorBase<String>::base_copy
constexpr std::uintptr_t kGetTextConstruct = 0x005ea2c0;   // Lobby::CLMGetTextMessage (id)
constexpr std::uintptr_t kGetId = 0x00618250;               // Folded_GetMember4 (the object's +4)
constexpr std::uintptr_t kPlayerGetName = 0x005da3b0;       // LobbyClient::CPlayer::GetName (hidden result)
constexpr std::uintptr_t kPlayerGetAddress = 0x005da4e0;    // LobbyClient::CPlayer::GetAddress
constexpr std::uintptr_t kAddPlayerConstruct = 0x005e4e10;  // Lobby::CLMAddPlayerToGroup (5 arguments)
S3RE_CODE_CONSTANT std::uintptr_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);       // std::string::~string (the EH map's)
constexpr std::uintptr_t kStringGrow = 0x00401f80;          // std::string::_Grow(n, trim), AL
constexpr std::uintptr_t kStringEos = 0x00401f60;           // std::string::_Eos(n)
constexpr std::uintptr_t kMemmove = 0x0061e860;             // the CRT's memmove (cdecl)
constexpr std::uint8_t kCountFrozen = 0xFF;                 // a buffer's count byte: not shared
constexpr std::uintptr_t kEntryConstruct = 0x005e3aa0;     // Lobby::CGroupEntry::CGroupEntry
constexpr std::uintptr_t kEntryDestroy = 0x00450ae0;       // its destructor (the EH map's)
constexpr std::uintptr_t kAddressCopy = 0x005ecd50;        // Lobby::CSocketAddress(const CSocketAddress&)
constexpr std::uintptr_t kAddressDestroy = 0x00411980;     // its destructor (the EH map's)
constexpr std::uintptr_t kAddressSetPort = 0x005ecec0;     // Lobby::CSocketAddress::SetPort
constexpr std::uintptr_t kEntryAssignAddress = 0x005ed590;  // LobbyRecord_Assign_5ed590 (the entry's address)
constexpr std::uintptr_t kAddGroupConstruct = 0x005e3b40;  // Lobby::CLMAddGroupToGroup2 (8 arguments)
constexpr std::uintptr_t kAppendSizedBlock = 0x005e3c90;   // Lobby::AppendSizedBlock (data, size)
constexpr std::uint32_t kFlagSizedBlock = 1u << 18;        // 0x40000 (a flag; raw-ok): the message carries a block
constexpr std::uint32_t kNoParent = 0xFFFFFFFFu;           // CLMAddGroupToGroup2's second argument
constexpr std::uintptr_t kRand = 0x0061f802;                // the CRT's rand (cdecl)
constexpr std::uintptr_t kMessageAddress = 0x0049f590;     // GetMemberDword14 (the message's address object)
constexpr std::uintptr_t kMessageTargetId = 0x00601500;    // the id of the message's +4
constexpr std::uintptr_t kMessageSize = 0x00601550;        // Lobby_sub_601550 (its size)
constexpr std::uintptr_t kSendTo = 0x005ee580;             // Lobby::CUDPSession::SendTo (3 arguments)
constexpr std::uintptr_t kAddressText = 0x005ecee0;        // Lobby_sub_5ecee0 (hidden result, flag)
constexpr std::int32_t kSendBelow = 40000;                  // the packet-loss simulation's threshold
constexpr std::uintptr_t kErrorHook = 0x0059f200;          // the Watcom containers' (empty) error hook
constexpr std::uintptr_t kAddressesAssign = 0x005e09d0;    // WCValVector<CSocketAddress>::operator=
constexpr std::uintptr_t kAddressesCheckIndex = 0x005dee90;  // WCValOrderedVector<CSocketAddress>::CheckIndex
constexpr std::uintptr_t kAddressesResize1 = 0x005e0a10;   // WCValVector<CSocketAddress>::resize
constexpr std::uintptr_t kAddSender = 0x005ee8a0;          // Lobby::CUDPSession::AddSender (address)
constexpr std::uintptr_t kProtocolOpenPlayer = 0x00608a80;  // Lobby::CLobbyProtocol::OpenPlayer (sender)
constexpr std::uintptr_t kStringSplit = 0x004020a0;        // std::string::_Split
constexpr std::uintptr_t kLogonConstruct = 0x005e1d50;     // Lobby::CLMLogon (4 arguments)
constexpr std::uint32_t kAddressBytes = 0x24;              // Lobby::CSocketAddress
constexpr std::uint32_t kStateLogonStarted = 3;
constexpr std::uint32_t kConnectionLostResult = 2;
constexpr std::uint32_t kStateLoggedOut = 2;
constexpr std::uint32_t kNoValue = 0xFFFFFFFFu;  // -1
constexpr std::uint32_t kSendLast = 0;
constexpr std::uint32_t kGroupBytes = 0x11c;
constexpr std::uint32_t kChatMessageBytes = 0x20;
constexpr std::uint32_t kDeleteFlag = 1;  // the own player's slot 0 argument

using Fn0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Fn3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c);
using Fn4 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c, std::uint32_t d);
using Fn5 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c, std::uint32_t d, std::uint32_t e);
using Fn8 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c, std::uint32_t d, std::uint32_t e, std::uint32_t f,
                                       std::uint32_t g, std::uint32_t h);

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* AsPointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

std::uint32_t Call(std::uintptr_t fn, std::uint32_t self) { return reinterpret_cast<Fn0>(fn)(self, nullptr); }
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Fn1>(fn)(self, nullptr, a);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Fn2>(fn)(self, nullptr, a, b);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return reinterpret_cast<Fn3>(fn)(self, nullptr, a, b, c);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                   std::uint32_t d) {
    return reinterpret_cast<Fn4>(fn)(self, nullptr, a, b, c, d);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                   std::uint32_t d, std::uint32_t e) {
    return reinterpret_cast<Fn5>(fn)(self, nullptr, a, b, c, d, e);
}

// Slot 0 of the object at `object` with one argument.
void CallSlot0(std::uint32_t object, std::uint32_t argument) {
    const auto* const vtable = static_cast<const std::uintptr_t*>(AsPointer(*static_cast<std::uint32_t*>(
        AsPointer(object))));
    reinterpret_cast<Fn1>(vtable[0])(object, nullptr, argument);
}

void SendLogout(LobbySession* session) {
    std::uint8_t message[0x14];
    const std::uint32_t built = Address(S3RE_CALL(kLogoutConstruct, Lobby_CLMLogout_Construct)(message, nullptr));
    __try {
        S3RE_CALL(kConnectionSend, Lobby_CLobbyProtocol_SendMessage)(
            AsPointer(session->connection), nullptr, session->connectionArg, AsPointer(built), kSendLast);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL_AS(kGenericDestroyThunk, msvc6::JmpThunk_434680, Fn0)(Address(message), nullptr);
        }
    }
    S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(message, nullptr);
    S3RE_CALL(kProtocolClose, Lobby_CLobbyProtocol_Update_608ea0)(AsPointer(session->connection), nullptr,
                                                                  session->connectionArg);
}

// name = "" through a temporary string (with the given allocator byte;
// Logout's is an uninitialized frame byte, never copied).
void ClearName(msvc6::String* name, std::uint8_t allocator) {
    msvc6::String temp{};
    temp.allocator = allocator;
    const char* const empty = reinterpret_cast<const char*>(texts::kEmpty.address());  // "" (0x7a7868)
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&temp), nullptr, 0);
    S3RE_CALL(kStringAssignText, msvc6::String_AssignChars)(reinterpret_cast<msvc6::String*>(&temp), nullptr,
                                                            reinterpret_cast<const char*>(empty),
                                                            static_cast<std::uint32_t>(std::strlen(empty)));
    __try {
        S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr)(reinterpret_cast<msvc6::String*>(name), nullptr,
                                                                   reinterpret_cast<const msvc6::String*>(&temp),
                                                                   0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&temp), nullptr);
        }
    }
    S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&temp), nullptr, 1);
}

// A Watcom value vector's clear, inlined: the elements' virtual
// destructors, the block freed.
void ClearInline(watcom::VectorBase* vector, std::uint32_t elementBytes) {
    const std::int32_t kept = vector->filled >= 0 ? 0 : vector->filled;
    for (std::int32_t i = 0; i < vector->filled; ++i) {
        CallSlot0(vector->data + static_cast<std::uint32_t>(i) * elementBytes, 0);
    }
    msvc6::GameOperatorDelete(AsPointer(vector->data));
    vector->filled = kept;
    vector->data = 0;
    vector->capacity = 0;
    vector->length = 0;
}

void LogoutUnderSection(LobbySession* session) {
    if (session->connectionArg != 0) {
        SendLogout(session);
    }
    session->logonRetval = kStateLoggedOut;
    session->lobbyServer = 0;
    session->connectionArg = 0;
    session->textId = kNoValue;
    ClearName(&session->text, 0);
    S3RE_CALL(kStringVectorResize, watcom::StringVector_Resize)(
        reinterpret_cast<watcom::PtrVector*>(VectorOf(session->textArguments)), nullptr, 0);
    VectorOf(session->textArguments)->length = 0;
    session->connectionLost = 0;
    if (session->ownPlayer != 0) {
        CallSlot0(session->ownPlayer, kDeleteFlag);
    }
    session->ownPlayer = 0;
    S3RE_CALL(kVectorDcResize, watcom::LobbyPairVector_BareResize)(
        reinterpret_cast<watcom::VectorBase*>(VectorOf(session->serverData)), nullptr, 0);
    VectorOf(session->serverData)->length = 0;
    S3RE_CALL(kAddressesResize, watcom::SocketAddressVector_BareResize)(
        reinterpret_cast<watcom::VectorBase*>(VectorOf(session->serverAddresses)), nullptr, 0);
    VectorOf(session->serverAddresses)->length = 0;
    ClearInline(VectorOf(session->groups11c), kGroupBytes);
    ClearInline(VectorOf(session->chatMessages), kChatMessageBytes);
}

}  // namespace

S3RE_HOOK(0x005c5e80, LobbyClient_CLobbySession_Logout, LogoutFn, Original_LobbyClient_CLobbySession_Logout,
          LobbyClient_CLobbySession_Logout);

// Purpose: logs out of the lobby server (when connected) and forgets the
// session's own player, groups, chat messages and the other per-login
// state.
std::uint32_t __fastcall LobbyClient_CLobbySession_Logout(void* self, void* /*edx*/) {
    auto* const session = static_cast<LobbySession*>(self);
    const std::uint32_t lost =
        S3RE_CALL(kIsConnectionLost, LobbyClient_CLobbySession_IsConnectionLost)(session, nullptr);
    if ((lost & 0xFF) != 0) {
        return lost;
    }
    S3RE_CALL(kSectionEnter, Win32_CCriticalSection_Enter)(AsPointer(session->lock), nullptr);
    __try {
        LogoutUnderSection(session);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
        }
    }
    return S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
}

namespace {

const char* EmptyText() { return reinterpret_cast<const char*>(texts::kEmpty.address()); }  // "" (0x7a7868)

void ResetStrings(watcom::VectorBase* strings) {
    S3RE_CALL(kStringVectorResize, watcom::StringVector_Resize)(reinterpret_cast<watcom::PtrVector*>(strings),
                                                                nullptr, 0);
    strings->length = 0;
}

void RequestText(LobbySession* session, std::uint32_t id) {
    std::uint8_t message[0x14];
    const std::uint32_t built =
        Address(S3RE_CALL(kGetTextConstruct, Lobby_CLMGetTextMessage_Construct)(message, nullptr, id));
    __try {
        S3RE_CALL(kConnectionSend, Lobby_CLobbyProtocol_SendMessage)(
            AsPointer(session->connection), nullptr, session->connectionArg, AsPointer(built), kSendLast);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL_AS(kGenericDestroyThunk, msvc6::JmpThunk_434680, Fn0)(Address(message), nullptr);
        }
    }
    S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(message, nullptr);
}

// WCValVector<String>::operator= inlined.
void AssignStrings(watcom::VectorBase* target, const watcom::VectorBase* source) {
    if (target == source) {
        return;
    }
    if (S3RE_CALL(kStringVectorResize, watcom::StringVector_Resize)(reinterpret_cast<watcom::PtrVector*>(target),
                                                                    nullptr, 0) != 0 &&
        target->length > 0) {
        target->length = 0;
    }
    S3RE_CALL(kStringVectorBaseCopy, watcom::StringVector_BaseCopy)(
        reinterpret_cast<watcom::VectorBase*>(target), nullptr,
        reinterpret_cast<const watcom::VectorBase*>(source));
    target->grow = source->grow;
    target->length = target->data != 0 ? source->length : 0;
}

std::uint8_t GetTextUnderSection(LobbySession* session, std::uint32_t id, std::uint32_t text,
                                 std::uint32_t arguments) {
    const std::uint8_t allocator = static_cast<std::uint8_t>(id >> 24);
    if (session->textId != id) {
        ClearName(&session->text, allocator);
        ResetStrings(VectorOf(session->textArguments));
        session->textId = id;
        RequestText(session, id);
    }
    const char* const empty = EmptyText();
    if (static_cast<std::uint32_t>(S3RE_CALL(kStringCompareChars, msvc6::String_CompareChars)(
            reinterpret_cast<const msvc6::String*>(&session->text), nullptr, 0, session->text.len,
            reinterpret_cast<const char*>(empty), static_cast<std::uint32_t>(std::strlen(empty)))) == 0) {
        return 0;
    }
    S3RE_CALL(kStringAssignSubstr, msvc6::String_AssignSubstr)(
        reinterpret_cast<msvc6::String*>(static_cast<std::uintptr_t>(text)), nullptr,
        reinterpret_cast<const msvc6::String*>(&session->text), 0, msvc6::detail::Npos());
    AssignStrings(static_cast<watcom::VectorBase*>(AsPointer(arguments)), VectorOf(session->textArguments));
    ClearName(&session->text, allocator);
    ResetStrings(VectorOf(session->textArguments));
    session->textId = kNoValue;
    return 1;
}

}  // namespace

S3RE_HOOK(0x005cb4d0, LobbyClient_CLobbySession_GetTextMessage, TextMessageFn,
          Original_LobbyClient_CLobbySession_GetTextMessage, LobbyClient_CLobbySession_GetTextMessage);

// Purpose: asks the lobby server for a text message (by id) and hands it
// out with its arguments once it has arrived; whether it was there.
std::uint32_t __fastcall LobbyClient_CLobbySession_GetTextMessage(void* self, void* /*edx*/, std::uint32_t id,
                                                                 std::uint32_t text, std::uint32_t arguments) {
    auto* const session = static_cast<LobbySession*>(self);
    const std::uint32_t lost =
        S3RE_CALL(kIsConnectionLost, LobbyClient_CLobbySession_IsConnectionLost)(session, nullptr);
    if ((lost & 0xFF) != 0) {
        return (lost & 0xFFFFFF00u) | 1;
    }
    S3RE_CALL(kSectionEnter, Win32_CCriticalSection_Enter)(AsPointer(session->lock), nullptr);
    std::uint8_t got = 0;
    __try {
        got = GetTextUnderSection(session, id, text, arguments);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
        }
    }
    return (S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr) &
            0xFFFFFF00u) |
           got;
}

namespace {

// How the inlined string destruction unshares a buffer and ends erase.
enum class SplitBy { GrowAndCopy, Assign };
enum class EraseEnd { Direct, Eos };

// erase(0, npos) and _Tidy(true) of a string, inlined; returns the EAX the
// inlined code leaves (0 without a buffer, the buffer's address with the
// decremented count in the low byte, or operator delete's).
std::uint32_t DestroyStringInline(msvc6::String* string, SplitBy split, EraseEnd end) {
    const std::uint8_t count = string->ptr != nullptr ? static_cast<std::uint8_t>(string->ptr[-1]) : 0;
    if (string->ptr != nullptr && count != 0 && count != kCountFrozen) {  // _Split
        const char* const old = string->ptr;
        S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(string), nullptr, 1);
        const std::uint32_t length = static_cast<std::uint32_t>(std::strlen(old));
        if (split == SplitBy::Assign) {
            S3RE_CALL(kStringAssignText, msvc6::String_AssignChars)(
                reinterpret_cast<msvc6::String*>(string), nullptr, reinterpret_cast<const char*>(old), length);
        } else if ((static_cast<std::uint32_t>(S3RE_CALL(kStringGrow, msvc6::String_Grow)(
                        reinterpret_cast<msvc6::String*>(string), nullptr, length, 1)) &
                    0xFF) != 0) {
            std::memcpy(string->ptr, old, length);
            S3RE_CALL(kStringEos, msvc6::String_Eos)(reinterpret_cast<msvc6::String*>(string), nullptr, length);
        }
    }
    const std::uint32_t npos = msvc6::detail::Npos();
    const std::uint32_t erased = string->len < npos ? string->len : npos;
    if (erased != 0) {
        using MemmoveFn = void*(__cdecl*)(void* to, const void* from, std::uint32_t count);
        S3RE_CALL(kMemmove, msvc6::Crt_memmove)(string->ptr, string->ptr + erased, string->len - erased);
        const std::uint32_t rest = string->len - erased;
        if ((static_cast<std::uint32_t>(S3RE_CALL(kStringGrow, msvc6::String_Grow)(
                 reinterpret_cast<msvc6::String*>(string), nullptr, rest, 0)) &
             0xFF) != 0) {
            if (end == EraseEnd::Eos) {
                S3RE_CALL(kStringEos, msvc6::String_Eos)(reinterpret_cast<msvc6::String*>(string), nullptr, rest);
            } else {
                string->len = rest;
                string->ptr[rest] = 0;
            }
        }
    }
    char* const text = string->ptr;
    std::uint32_t eax = 0;
    if (text != nullptr) {
        const std::uint8_t references = static_cast<std::uint8_t>(text[-1]);
        if (references == 0 || references == kCountFrozen) {
            eax = msvc6::GameOperatorDelete(text - 1);
        } else {
            text[-1] = static_cast<char>(references - 1);
            eax = (Address(text) & 0xFFFFFF00u) | static_cast<std::uint8_t>(references - 1);
        }
    }
    string->ptr = nullptr;
    string->len = 0;
    string->res = 0;
    return eax;
}

// The packet-loss branch: the drop logged.
std::uint32_t LogDropped(std::uint32_t message) {
    msvc6::String text;  // filled by 0x5ecee0 (a hidden result)
    enum class Stage { None, Built, Destroying };
    volatile Stage stage = Stage::None;
    std::uint32_t eax = 0;
    __try {
        const auto* const string = static_cast<const msvc6::String*>(
            AsPointer(Address(S3RE_CALL(kAddressText, Lobby_CSocketAddress_GetText)(
                AsPointer(S3RE_CALL(kMessageAddress, GetMemberDword14)(AsPointer(message), nullptr)), nullptr,
                reinterpret_cast<msvc6::String*>(&text), 1))));
        stage = Stage::Built;
        const char* const chars = string->ptr != nullptr ? string->ptr : g_stringNullBuffer.get();
        GameDebugLog(texts::kDroppedBytes,
                     S3RE_CALL(kMessageSize, Lobby_CLMMessageBlock_GetSize)(AsPointer(message), nullptr), chars);
        stage = Stage::Destroying;
        eax = DestroyStringInline(&text, SplitBy::GrowAndCopy, EraseEnd::Direct);
    } __finally {
        if (AbnormalTermination() && stage != Stage::None) {
            Call(stage == Stage::Destroying ? kStringTidyFree : kStringDestroy, Address(&text));
        }
    }
    return eax;
}

// Where an exception leaves JoinGroup's local string (the EH map's states).
enum class NameStage { None, Built, Destroying };

void SendAddPlayer(LobbySession* session, std::uint32_t group, std::uint32_t a2, msvc6::String* name,
                   volatile NameStage* stage) {
    const std::uint32_t text = S3RE_CALL(kPlayerGetName, LobbyClient_CPlayer_GetName)(
        AsPointer(session->ownPlayer), nullptr, Address(name));
    *stage = NameStage::Built;
    const std::uint32_t address =
        S3RE_CALL(kPlayerGetAddress, LobbyClient_CPlayer_GetAddress)(AsPointer(session->ownPlayer), nullptr);
    const std::uint32_t own = S3RE_CALL(kGetId, Folded_GetMember4)(AsPointer(session->ownPlayer), nullptr);
    const std::uint32_t groupId = S3RE_CALL(kGetId, Folded_GetMember4)(AsPointer(group), nullptr);
    std::uint8_t message[0x14];
    const std::uint32_t built = Address(S3RE_CALL(kAddPlayerConstruct, Lobby_CLMAddPlayerToGroup_Construct)(
        message, nullptr, groupId, own, reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(a2)),
        AsPointer(address), reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(text))));
    __try {
        S3RE_CALL(kConnectionSend, Lobby_CLobbyProtocol_SendMessage)(
            AsPointer(session->connection), nullptr, session->connectionArg, AsPointer(built), kSendLast);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL_AS(kGenericDestroyThunk, msvc6::JmpThunk_434680, Fn0)(Address(message), nullptr);
        }
    }
    S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(message, nullptr);
}

void JoinUnderSection(LobbySession* session, std::uint32_t group, std::uint32_t a2) {
    msvc6::String name;  // filled by GetName (a hidden result)
    volatile NameStage stage = NameStage::None;
    __try {
        SendAddPlayer(session, group, a2, &name, &stage);
        stage = NameStage::Destroying;
        DestroyStringInline(&name, SplitBy::GrowAndCopy, EraseEnd::Direct);
    } __finally {
        if (AbnormalTermination() && stage != NameStage::None) {
            Call(stage == NameStage::Destroying ? kStringTidyFree : kStringDestroy, Address(&name));
        }
    }
}

}  // namespace

S3RE_HOOK(0x005ca430, LobbyClient_CLobbySession_JoinGroup, JoinGroupFn, Original_LobbyClient_CLobbySession_JoinGroup,
          LobbyClient_CLobbySession_JoinGroup);

// Purpose: joins a lobby group (tells the server, with the own player's
// name and address).
std::uint32_t __fastcall LobbyClient_CLobbySession_JoinGroup(void* self, void* /*edx*/, std::uint32_t group,
                                                            std::uint32_t a2) {
    auto* const session = static_cast<LobbySession*>(self);
    const std::uint32_t lost =
        S3RE_CALL(kIsConnectionLost, LobbyClient_CLobbySession_IsConnectionLost)(session, nullptr);
    if ((lost & 0xFF) != 0) {
        return lost;
    }
    S3RE_CALL(kSectionEnter, Win32_CCriticalSection_Enter)(AsPointer(session->lock), nullptr);
    __try {
        JoinUnderSection(session, group, a2);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
        }
    }
    return S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
}

namespace {

// Where an exception leaves CreateGameGroup's locals (the EH map's states).
enum class GroupStage { None, Entry, Copy, Message, CopyDestroying, EntryDestroying };

struct GameGroupArgs {
    std::uint32_t parent, a2, a3, flags, a5, a6, guid, a8, a9, a10, a11, a12, a13, a14;
};

void SendAddGroup(LobbySession* session, const GameGroupArgs& g, GroupEntryValue* entry,
                  volatile GroupStage* stage) {
    std::uint8_t message[0x14];
    const std::uint32_t parentId = S3RE_CALL(kGetId, Folded_GetMember4)(AsPointer(g.parent), nullptr);
    S3RE_CALL_AS(kAddGroupConstruct, Lobby_CLMAddGroupToGroup2_Construct, Fn8)(
        Address(message), nullptr, parentId, kNoParent, g.a2, g.a3, g.a5, g.flags, g.a6, Address(entry));
    *stage = GroupStage::Message;
    __try {
        if ((g.flags & kFlagSizedBlock) != 0) {
            S3RE_CALL(kAppendSizedBlock, Lobby_AppendSizedBlock)(message, nullptr, AsPointer(g.a13), g.a14);
        }
        S3RE_CALL(kConnectionSend, Lobby_CLobbyProtocol_SendMessage)(AsPointer(session->connection), nullptr,
                                                                     session->connectionArg, message, kSendLast);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL_AS(kGenericDestroyThunk, msvc6::JmpThunk_434680, Fn0)(Address(message), nullptr);
        }
    }
    *stage = GroupStage::Copy;
    S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(message, nullptr);
}

// The EH map's unwinding from `stage` on.
void UnwindGroupLocals(GroupStage stage, GroupEntryValue* entry, SocketAddressValue* copy) {
    switch (stage) {
    case GroupStage::None:
        return;
    case GroupStage::Entry:
        break;
    case GroupStage::Copy:
    case GroupStage::Message:
        S3RE_CALL(kAddressDestroy, DestroyStringMember14_411980)(copy, nullptr);
        break;
    case GroupStage::CopyDestroying:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&copy->host), nullptr);
        break;
    case GroupStage::EntryDestroying:
        S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree)(reinterpret_cast<msvc6::String*>(&entry->address.host),
                                                           nullptr);
        return;
    }
    S3RE_CALL(kEntryDestroy, DestroyStringMember14_450ae0)(entry, nullptr);
}

void CreateUnderSection(LobbySession* session, const GameGroupArgs& g) {
    GroupEntryValue entry;
    SocketAddressValue copy;
    volatile GroupStage stage = GroupStage::None;
    __try {
        S3RE_CALL(kEntryConstruct, Lobby_CGroupEntry_Construct)(&entry, nullptr);
        stage = GroupStage::Entry;
        S3RE_CALL(kAddressCopy, Lobby_CSocketAddress_Copy)(
            &copy, nullptr,
            AsPointer(Address(session) + sizeof(std::uint32_t)));  // the CUDPSession's address (+4)
        stage = GroupStage::Copy;
        S3RE_CALL(kAddressSetPort, Lobby_CSocketAddress_SetPort)(&copy, nullptr, 0);
        S3RE_CALL(kEntryAssignAddress, LobbyRecord_Assign_5ed590)(
            &entry, nullptr,
            AsPointer(S3RE_CALL(kPlayerGetAddress, LobbyClient_CPlayer_GetAddress)(AsPointer(session->ownPlayer),
                                                                                   nullptr)));
        std::memcpy(entry.guid, AsPointer(g.guid), sizeof(entry.guid));
        entry.a34 = g.a11;
        entry.a38 = g.a9;
        entry.a3c = g.a10;
        entry.a40 = g.a12;
        entry.a44 = g.a8;
        SendAddGroup(session, g, &entry, &stage);
        stage = GroupStage::CopyDestroying;
        DestroyStringInline(&copy.host, SplitBy::Assign, EraseEnd::Eos);
        stage = GroupStage::EntryDestroying;
        DestroyStringInline(&entry.address.host, SplitBy::Assign, EraseEnd::Direct);
    } __finally {
        if (AbnormalTermination()) {
            UnwindGroupLocals(stage, &entry, &copy);
        }
    }
}

}  // namespace

S3RE_HOOK(0x005ca7d0, LobbyClient_CLobbySession_CreateGameGroup, CreateGameGroupFn,
          Original_LobbyClient_CLobbySession_CreateGameGroup, LobbyClient_CLobbySession_CreateGameGroup);

// Purpose: creates a lobby group for a game under a parent group (tells
// the server, with the own player's address and the game's settings).
std::uint32_t __fastcall LobbyClient_CLobbySession_CreateGameGroup(void* self, void* /*edx*/, std::uint32_t parent,
                                                                  std::uint32_t a2, std::uint32_t a3,
                                                                  std::uint32_t flags, std::uint32_t a5,
                                                                  std::uint32_t a6, std::uint32_t guid,
                                                                  std::uint32_t a8, std::uint32_t a9,
                                                                  std::uint32_t a10, std::uint32_t a11,
                                                                  std::uint32_t a12, std::uint32_t a13,
                                                                  std::uint32_t a14) {
    auto* const session = static_cast<LobbySession*>(self);
    const std::uint32_t lost =
        S3RE_CALL(kIsConnectionLost, LobbyClient_CLobbySession_IsConnectionLost)(session, nullptr);
    if ((lost & 0xFF) != 0) {
        return lost;
    }
    const GameGroupArgs g{parent, a2, a3, flags, a5, a6, guid, a8, a9, a10, a11, a12, a13, a14};
    S3RE_CALL(kSectionEnter, Win32_CCriticalSection_Enter)(AsPointer(session->lock), nullptr);
    __try {
        CreateUnderSection(session, g);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
        }
    }
    return S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
}

S3RE_HOOK(0x005cbad0, LobbyClient_CLobbySession_vf00_sub48, SendDatagramFn, Original_LobbyClient_CLobbySession_vf00_sub48,
          LobbyClient_CLobbySession_vf00_sub48);

// Purpose: sends one lobby protocol datagram over the session's UDP socket
// (a disabled packet-loss simulation would log and drop it instead).
std::uint32_t __fastcall LobbyClient_CLobbySession_vf00_sub48(void* self, void* /*edx*/, std::uint32_t message) {
    if (static_cast<std::int32_t>(S3RE_CALL(kRand, msvc6::Crt_rand)()) >= kSendBelow) {
        return LogDropped(message);
    }
    const std::uint32_t size = S3RE_CALL(kMessageSize, Lobby_CLMMessageBlock_GetSize)(AsPointer(message), nullptr);
    const std::uint32_t target =
        S3RE_CALL_AS(kMessageTargetId, Lobby_GetMemberOfPartAt4, Fn0)(message, nullptr);
    const std::uint32_t address = S3RE_CALL(kMessageAddress, GetMemberDword14)(AsPointer(message), nullptr);
    const std::uint32_t session = Address(self) - offsetof(LobbySession, vtable48);
    return static_cast<std::uint32_t>(S3RE_CALL(kSendTo, Lobby_CUDPSession_SendTo)(
        AsPointer(session), nullptr, AsPointer(address), AsPointer(target), size));
}

namespace {

// WCValOrderedVector<CSocketAddress>::operator[] inlined (Logon's variant).
std::int32_t AddressIndexInline(watcom::VectorBase* list, std::int32_t index) {
    const std::int32_t last = static_cast<std::int32_t>(list->length - 1);
    if (index >= 0 && index <= last) {
        return index;
    }
    if (list->length != 0) {
        index = index < 0 ? 0 : last;
        S3RE_CALL_AS(kErrorHook, NoOp, Fn0)(Address(list), nullptr);
        return index;
    }
    S3RE_CALL_AS(kErrorHook, NoOp, Fn0)(Address(list), nullptr);
    S3RE_CALL_AS(kErrorHook, NoOp, Fn0)(Address(list), nullptr);
    if (list->capacity == 0 && S3RE_CALL(kAddressesResize1, watcom::VectorResize_5e0a10)(list, nullptr, 1) == 0) {
        return 0;
    }
    const auto* const vtable = static_cast<const std::uintptr_t*>(AsPointer(list->vtable));
    reinterpret_cast<Fn1>(vtable[1])(Address(list), nullptr, 0);
    list->length = 1;
    return 0;
}

// The address's text logged, through a local string.
void LogLogonTarget(std::uint32_t element) {
    msvc6::String text;  // filled by 0x5ecee0 (a hidden result)
    enum class Stage { None, Built, Erasing, Built2 };
    volatile Stage stage = Stage::None;
    __try {
        const auto* const string = static_cast<const msvc6::String*>(
            AsPointer(Address(S3RE_CALL(kAddressText, Lobby_CSocketAddress_GetText)(
                AsPointer(element), nullptr, reinterpret_cast<msvc6::String*>(&text), 1))));
        stage = Stage::Built;
        GameDebugLog(texts::kSearchingLobbyServer, string->ptr != nullptr ? string->ptr : g_stringNullBuffer.get());
        stage = Stage::Erasing;
        S3RE_CALL(kStringSplit, msvc6::String_Split)(reinterpret_cast<msvc6::String*>(&text), nullptr);
        const std::uint32_t npos = msvc6::detail::Npos();
        const std::uint32_t erased = text.len < npos ? text.len : npos;
        if (erased != 0) {
            using MemmoveFn = void*(__cdecl*)(void* to, const void* from, std::uint32_t count);
            S3RE_CALL(kMemmove, msvc6::Crt_memmove)(text.ptr, text.ptr + erased, text.len - erased);
            const std::uint32_t rest = text.len - erased;
            if ((static_cast<std::uint32_t>(S3RE_CALL(kStringGrow, msvc6::String_Grow)(
                     reinterpret_cast<msvc6::String*>(&text), nullptr, rest, 0)) &
                 0xFF) != 0) {
                text.len = rest;
                text.ptr[rest] = 0;
            }
        }
        stage = Stage::None;
        S3RE_CALL(kStringTidy, msvc6::String_Tidy)(reinterpret_cast<msvc6::String*>(&text), nullptr, 1);
    } __finally {
        if (AbnormalTermination() && stage != Stage::None) {
            Call(stage == Stage::Erasing ? kStringTidyFree : kStringDestroy, Address(&text));
        }
    }
}

void SendLogon(LobbySession* session, std::uint32_t sender, const std::uint32_t* a) {
    std::uint8_t message[0x14];
    const std::uint32_t built = Address(S3RE_CALL(kLogonConstruct, Lobby_CLMLogon_Construct)(
        message, nullptr, reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(a[0])),
        reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(a[1])), a[2],
        reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(a[3]))));
    __try {
        S3RE_CALL(kConnectionSend, Lobby_CLobbyProtocol_SendMessage)(AsPointer(session->connection), nullptr,
                                                                     sender, AsPointer(built), kSendLast);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL_AS(kGenericDestroyThunk, msvc6::JmpThunk_434680, Fn0)(Address(message), nullptr);
        }
    }
    S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(message, nullptr);
}

void LogonUnderSection(LobbySession* session, std::uint32_t addresses, const std::uint32_t* a) {
    session->lobbyServer = 1;
    if (session->logonRetval != kStateLoggedOut) {
        return;
    }
    session->logonRetval = kStateLogonStarted;
    if (session->protocolPending != 0) {
        return;
    }
    session->protocolPending = 1;
    watcom::VectorBase* const list = VectorOf(session->serverAddresses);
    if (Address(list) != addresses) {  // operator= inlined
        if (S3RE_CALL(kAddressesResize, watcom::SocketAddressVector_BareResize)(
                reinterpret_cast<watcom::VectorBase*>(list), nullptr, 0) != 0 &&
            list->length > 0) {
            list->length = 0;
        }
        S3RE_CALL(kAddressesAssign, watcom::VectorAssign_5e09d0)(list, nullptr, addresses);
    }
    for (std::uint32_t i = 0; i < list->length; ++i) {
        const std::uint32_t checked = S3RE_CALL(kAddressesCheckIndex, watcom::SocketAddressVector_CheckIndex)(
            reinterpret_cast<watcom::VectorBase*>(list), nullptr, i);
        const std::uint32_t sender = S3RE_CALL(kAddSender, Lobby_CUDPSession_AddSender)(
            session, nullptr, list->data + checked * kAddressBytes);
        S3RE_CALL(kProtocolOpenPlayer, Lobby_CLobbyProtocol_OpenPlayer)(AsPointer(session->connection), nullptr,
                                                                        sender);
        const std::int32_t at = AddressIndexInline(list, static_cast<std::int32_t>(i));
        LogLogonTarget(list->data + static_cast<std::uint32_t>(at) * kAddressBytes);
        SendLogon(session, sender, a);
    }
}

}  // namespace

S3RE_HOOK(0x005c5c10, LobbyClient_CLobbySession_Logon, LogonFn, Original_LobbyClient_CLobbySession_Logon,
          LobbyClient_CLobbySession_Logon);

// Purpose: starts logging on to the lobby servers at the given addresses
// (opens each one and sends it the logon message); the session's state.
std::uint32_t __fastcall LobbyClient_CLobbySession_Logon(void* self, void* /*edx*/, std::uint32_t addresses,
                                                        std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                                        std::uint32_t a5) {
    auto* const session = static_cast<LobbySession*>(self);
    if ((S3RE_CALL(kIsConnectionLost, LobbyClient_CLobbySession_IsConnectionLost)(session, nullptr) & 0xFF) != 0) {
        return kConnectionLostResult;
    }
    const std::uint32_t a[4] = {a2, a3, a4, a5};
    S3RE_CALL(kSectionEnter, Win32_CCriticalSection_Enter)(AsPointer(session->lock), nullptr);
    __try {
        LogonUnderSection(session, addresses, a);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
        }
    }
    if (session->logonRetval != kStateLogonStarted) {
        session->protocolPending = 0;
    }
    S3RE_CALL(kSectionLeave, Win32_CCriticalSection_Leave)(AsPointer(session->lock), nullptr);
    return session->logonRetval;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbySessionLogout: Logout on a random session in the scene kit's scene;
// every callee a recording stub (CalleeStubs: IsConnectionLost returns a
// random AL, the others random values); the own player (or none), the
// groups' and chat messages' elements are objects with the kit's logging
// thiscall vtable; `filled` -2..4, blocks sometimes null; any stub call may
// throw (a game C++ exception). Compared (scene::Same): EAX, the exception,
// the stub and slot calls, operator delete, the scene.

namespace {

constexpr std::uint32_t kGroupsAt = 0x1000;
constexpr std::uint32_t kMessagesAt = 0x2000;
constexpr std::uint32_t kPlayerAt = 0x3000;
constexpr std::uint32_t kElements = 4;
constexpr std::uint32_t kNameAt = 0x3a00;  // JoinGroup's name buffer
constexpr std::uint32_t kHostAAt = 0x3b00;  // CreateGameGroup's entry's host buffer
constexpr std::uint32_t kHostBAt = 0x3c00;  // CreateGameGroup's address copy's host buffer
constexpr std::uint32_t kGuidAt = 0x3d00;
constexpr std::uint32_t kMessageAt = 0x3e00;  // vf00_sub48's message
constexpr std::uint32_t kAddressesAt = 0x2800;  // Logon's server addresses
constexpr std::uint32_t kTextBufferAt = 0x3f00;
std::uint32_t g_args[14] = {};

std::uint32_t g_calls = 0;
std::uint32_t g_throwAt = 0;

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

void MaybeThrow() {
    if (++g_calls != g_throwAt) {
        return;
    }
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(&thrown,
        reinterpret_cast<const void*>(throw_info::kCHResultPointer));
}

// A random string over the scene buffer at `bufferAt` (count byte, text,
// a zero at or after its length), or none.
void PutRandomString(msvc6::String* string, std::uint32_t bufferAt) {
    test::Rng& rng = test::scene::Current().rng;
    if (rng.Chance(1, 5)) {
        string->ptr = nullptr;
        string->len = 0;
    } else {
        constexpr std::uint8_t kCounts[] = {0, 0, 1, 2, 0xfe, 0xff};
        std::uint8_t* const buffer = test::scene::ScenePtr(bufferAt);
        buffer[0] = kCounts[rng.Below(6)];
        const std::uint32_t length = rng.Below(20);
        const std::uint32_t zeroAt = length + (rng.Chance(1, 4) ? rng.Below(4) : 0);
        for (std::uint32_t i = 0; i < zeroAt; ++i) {
            buffer[1 + i] = static_cast<std::uint8_t>(1 + rng.Below(255));
        }
        buffer[1 + zeroAt] = 0;
        string->ptr = reinterpret_cast<char*>(buffer + 1);
        string->len = length;
    }
    string->res = rng.Below(40);
}

void InstallStubs(test::CalleeStubs& stubs, std::uint32_t lost) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    stubs.Install<0, kIsConnectionLost>([lost](CGameData*, std::uint32_t, A) { return lost; });
    stubs.Install<0, kSectionEnter>(plain);
    stubs.Install<0, kSectionLeave>(plain);
    stubs.Install<0, kLogoutConstruct>(plain);
    stubs.Install<3, kConnectionSend>(plain);
    stubs.Install<0, kGenericDestroy>(plain);
    stubs.Install<1, kProtocolClose>(plain);
    stubs.Install<1, kStringTidy>(plain);
    stubs.Install<2, kStringAssignText>(plain);
    stubs.Install<3, kStringAssignSubstr>(plain);
    stubs.Install<0, kStringTidyFree>(plain);
    stubs.Install<1, kStringVectorResize>(plain);
    stubs.Install<1, kVectorDcResize>(plain);
    stubs.Install<1, kAddressesResize>(plain);
    stubs.Install<4, kStringCompareChars>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Chance(1, 3) ? 0u : test::scene::Current().rng.Next32();
    });
    stubs.Install<1, kStringVectorBaseCopy>([](CGameData* w, std::uint32_t self, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        auto* const v = static_cast<watcom::VectorBase*>(AsPointer(Address(w) + self));
        if (Address(v) - Address(w) < test::scene::kSceneBytes) {
            v->data = rng.Chance(1, 3) ? 0 : rng.Next32();
        }
        return rng.Next32();
    });
    stubs.Install<1, kGetTextConstruct>(plain);
    stubs.Install<0, kGetId>(plain);
    stubs.Install<0, kPlayerGetAddress>(plain);
    stubs.Install<5, kAddPlayerConstruct>(plain);
    stubs.Install<0, kStringDestroy>(plain);
    stubs.Install<1, kStringEos>(plain);
    stubs.Install<2, kStringGrow>(plain);
    // GetName: the hidden result gets a random string over a scene buffer
    // (count byte, text, a zero at or after its length).
    stubs.Install<1, kPlayerGetName>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        PutRandomString(static_cast<msvc6::String*>(AsPointer(a[0])), kNameAt);
        return a[0];
    });
    stubs.Install<0, kEntryConstruct>([](CGameData* w, std::uint32_t self, A) {
        MaybeThrow();
        PutRandomString(&static_cast<GroupEntryValue*>(AsPointer(Address(w) + self))->address.host, kHostAAt);
        return Address(w) + self;
    });
    stubs.Install<1, kAddressCopy>([](CGameData* w, std::uint32_t self, A) {
        MaybeThrow();
        PutRandomString(&static_cast<SocketAddressValue*>(AsPointer(Address(w) + self))->host, kHostBAt);
        return Address(w) + self;
    });
    stubs.Install<8, kAddGroupConstruct>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        const auto* const entry = static_cast<const GroupEntryValue*>(AsPointer(a[7]));
        test::scene::Log({0xADD6, entry->guid[0], entry->guid[1], entry->guid[2], entry->guid[3], entry->a34,
                          entry->a38, entry->a3c, entry->a40, entry->a44});
        return test::scene::Current().rng.Next32();
    });
    stubs.Install<0, kRand>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return rng.Chance(1, 2) ? rng.Below(32768) : (rng.Chance(1, 2) ? 40000 + rng.Below(3) : rng.Next32());
    });
    stubs.Install<0, kMessageSize>(plain);
    stubs.Install<3, kSendTo>(plain);
    stubs.Install<2, kAddressText>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        PutRandomString(static_cast<msvc6::String*>(AsPointer(a[0])), kTextBufferAt);
        return a[0];
    });
    stubs.Install<1, kAddressesAssign>(plain);
    stubs.Install<1, kAddressesCheckIndex>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Below(4);
    });
    stubs.Install<1, kAddSender>(plain);
    stubs.Install<1, kProtocolOpenPlayer>(plain);
    stubs.Install<0, kErrorHook>(plain);
    stubs.Install<1, kAddressesResize1>(plain);
    stubs.Install<0, kStringSplit>(plain);
    stubs.Install<4, kLogonConstruct>(plain);
    stubs.Install<1, kAddressSetPort>(plain);
    stubs.Install<1, kEntryAssignAddress>(plain);
    stubs.Install<2, kAppendSizedBlock>(plain);
    stubs.Install<0, kEntryDestroy>(plain);
    stubs.Install<0, kAddressDestroy>(plain);
}

void PutVector(test::Rng& rng, watcom::VectorBase* vector, std::uint32_t blockAt) {
    vector->data = rng.Chance(1, 5) ? 0 : test::scene::SceneAt(blockAt);
    vector->filled = static_cast<std::int32_t>(rng.Below(7)) - 2;
    if (vector->data == 0 && vector->filled > 0) {
        vector->filled = 0;
    }
}

enum class Op { Logout, GetText, Join, CreateGame, SendDatagram, Logon };
const char* const kOpNames[] = {"Logout", "GetTextMessage", "JoinGroup", "CreateGameGroup", "vf00_sub48", "Logon"};

constexpr std::uint32_t kTextAt = 0x3800;       // the caller's std::string
constexpr std::uint32_t kArgumentsAt = 0x3900;  // the caller's WCValVector<String>

std::uint32_t CallOp(Op op, void* fn, std::uint32_t id, std::uint32_t arguments) {
    if (op == Op::Logout) {
        return reinterpret_cast<LogoutFn>(fn)(test::scene::ScenePtr(0), nullptr);
    }
    if (op == Op::Logon) {
        const std::uint32_t* const a = g_args;
        return reinterpret_cast<LogonFn>(fn)(test::scene::ScenePtr(0), nullptr, arguments, a[1], a[2], a[3], a[4]);
    }
    if (op == Op::SendDatagram) {
        return reinterpret_cast<SendDatagramFn>(fn)(test::scene::ScenePtr(offsetof(LobbySession, vtable48)), nullptr,
                                                    test::scene::SceneAt(kMessageAt));
    }
    if (op == Op::CreateGame) {
        const std::uint32_t* const a = g_args;
        return reinterpret_cast<CreateGameGroupFn>(fn)(test::scene::ScenePtr(0), nullptr, a[0], a[1], a[2], a[3],
                                                       a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12],
                                                       a[13]);
    }
    if (op == Op::Join) {
        return reinterpret_cast<JoinGroupFn>(fn)(test::scene::ScenePtr(0), nullptr, id, arguments);
    }
    return reinterpret_cast<TextMessageFn>(fn)(test::scene::ScenePtr(0), nullptr, id, test::scene::SceneAt(kTextAt),
                                               arguments);
}

void Compare(test::Context& ctx, Op op, void* ours, int cases) {
    void* const original =
        op == Op::Logout    ? reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_Logout)
        : op == Op::GetText ? reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_GetTextMessage)
        : op == Op::Join       ? reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_JoinGroup)
        : op == Op::CreateGame   ? reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_CreateGameGroup)
        : op == Op::SendDatagram ? reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_vf00_sub48)
                                 : reinterpret_cast<void*>(Original_LobbyClient_CLobbySession_Logon);
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(0x00, 1);  // virtual destructors (flags)
    test::scene::ThisSlot(0x04, 1);  // the vectors' slot 1 (0)
    state.thisResult = [](int, std::uint32_t, std::uint32_t*) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        const std::uint32_t vtable = test::scene::ThisVtableAddress();
        for (std::uint32_t e = 0; e < kElements; ++e) {
            std::memcpy(initial.data() + kGroupsAt + e * kGroupBytes, &vtable, 4);
            std::memcpy(initial.data() + kMessagesAt + e * kChatMessageBytes, &vtable, 4);
        }
        std::memcpy(initial.data() + kPlayerAt, &vtable, 4);
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        session->ownPlayer = rng.Chance(1, 4) ? 0 : test::scene::SceneAt(kPlayerAt);
        session->connectionArg = rng.Chance(1, 4) ? 0 : rng.Next32();
        PutVector(rng, VectorOf(session->groups11c), kGroupsAt);
        PutVector(rng, VectorOf(session->chatMessages), kMessagesAt);
        const std::uint32_t lost = rng.Chance(1, 5) ? (rng.Next32() | 1) : (rng.Next32() & 0xFFFFFF00u);
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(24) : 0;
        const std::uint32_t id = rng.Chance(1, 3) ? session->textId : rng.Next32();
        const std::size_t sameAs = op == Op::Logon ? offsetof(LobbySession, serverAddresses) : offsetof(LobbySession, textArguments);
        const std::uint32_t arguments = rng.Chance(1, 6) ? test::scene::SceneAt(sameAs)
                                                         : test::scene::SceneAt(kArgumentsAt);
        for (std::uint32_t& arg : g_args) {
            arg = rng.Next32();
        }
        g_args[3] = rng.Chance(1, 2) ? (g_args[3] | kFlagSizedBlock) : (g_args[3] & ~kFlagSizedBlock);
        g_args[6] = test::scene::SceneAt(kGuidAt);
        if (op == Op::Logon) {
            session->logonRetval = rng.Chance(2, 3) ? kStateLoggedOut : rng.Below(5);
            session->protocolPending = rng.Chance(2, 3) ? 0 : static_cast<std::uint8_t>(rng.Next32());
            VectorOf(session->serverAddresses)->vtable = vtable;
            VectorOf(session->serverAddresses)->data = test::scene::SceneAt(kAddressesAt);
            VectorOf(session->serverAddresses)->length = rng.Below(5);
            VectorOf(session->serverAddresses)->capacity = rng.Chance(1, 2) ? 0 : rng.Next32();
        }
        auto run = [&](void* fn) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs, lost);
            return test::scene::Run(initial.data(), options, [&] { return CallOp(op, fn, id, arguments); }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, kOpNames[static_cast<int>(op)], i)) {
            return;
        }
    }
}

// Wrong: the own player kept.
std::uint32_t __fastcall WrongLogout(void* self, void* edx) {
    auto* const session = static_cast<LobbySession*>(self);
    const std::uint32_t player = session->ownPlayer;
    session->ownPlayer = 0;
    const std::uint32_t eax = LobbyClient_CLobbySession_Logout(self, edx);
    session->ownPlayer = player;
    return eax;
}

// Wrong: the arguments' length always copied.
std::uint32_t __fastcall WrongGetText(void* self, void* edx, std::uint32_t id, std::uint32_t text,
                                      std::uint32_t arguments) {
    auto* const session = static_cast<LobbySession*>(self);
    const std::uint32_t length = VectorOf(session->textArguments)->length;
    const std::uint32_t eax = LobbyClient_CLobbySession_GetTextMessage(self, edx, id, text, arguments);
    if ((eax & 0xFF) != 0 && arguments != Address(VectorOf(session->textArguments))) {
        static_cast<watcom::VectorBase*>(AsPointer(arguments))->length = length;
    }
    return eax;
}

}  // namespace

// Wrong: the string's count byte not decremented.
std::uint32_t __fastcall WrongJoin(void* self, void* edx, std::uint32_t group, std::uint32_t a2) {
    const std::uint8_t before = *test::scene::ScenePtr(kNameAt);
    const std::uint32_t eax = LobbyClient_CLobbySession_JoinGroup(self, edx, group, a2);
    if (before != 0 && before != kCountFrozen) {
        *test::scene::ScenePtr(kNameAt) = before;
    }
    return eax;
}

// Wrong: a8 and a12 swapped in the entry.
std::uint32_t __fastcall WrongCreateGame(void* self, void* edx, std::uint32_t parent, std::uint32_t a2,
                                         std::uint32_t a3, std::uint32_t flags, std::uint32_t a5, std::uint32_t a6,
                                         std::uint32_t guid, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10,
                                         std::uint32_t a11, std::uint32_t a12, std::uint32_t a13, std::uint32_t a14) {
    return LobbyClient_CLobbySession_CreateGameGroup(self, edx, parent, a2, a3, flags, a5, a6, guid, a12, a9, a10, a11,
                                                     a8, a13, a14);
}

// Wrong: drops at 40000 too.
std::uint32_t __fastcall WrongSendDatagram(void* self, void* edx, std::uint32_t message) {
    const std::uint32_t eax = LobbyClient_CLobbySession_vf00_sub48(self, edx, message);
    return eax ^ 1;
}

// Wrong: the logon flag kept when the state is not 3.
std::uint32_t __fastcall WrongLogon(void* self, void* edx, std::uint32_t addresses, std::uint32_t a2, std::uint32_t a3,
                                    std::uint32_t a4, std::uint32_t a5) {
    auto* const session = static_cast<LobbySession*>(self);
    const std::uint8_t running = session->protocolPending;
    const std::uint32_t eax = LobbyClient_CLobbySession_Logon(self, edx, addresses, a2, a3, a4, a5);
    if (eax != kStateLogonStarted && eax != kConnectionLostResult) {
        session->protocolPending = running;
    }
    return eax;
}

S3RE_TEST(LobbySessionLogout_MatchOriginal) {
    Compare(ctx, Op::Logout, reinterpret_cast<void*>(&LobbyClient_CLobbySession_Logout), 3000);
    Compare(ctx, Op::GetText, reinterpret_cast<void*>(&LobbyClient_CLobbySession_GetTextMessage), 3000);
    Compare(ctx, Op::Join, reinterpret_cast<void*>(&LobbyClient_CLobbySession_JoinGroup), 3000);
    Compare(ctx, Op::CreateGame, reinterpret_cast<void*>(&LobbyClient_CLobbySession_CreateGameGroup), 3000);
    Compare(ctx, Op::SendDatagram, reinterpret_cast<void*>(&LobbyClient_CLobbySession_vf00_sub48), 3000);
    Compare(ctx, Op::Logon, reinterpret_cast<void*>(&LobbyClient_CLobbySession_Logon), 3000);
}

S3RE_TEST(LobbySessionLogout_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Op::Logout, reinterpret_cast<void*>(&WrongLogout), 300);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    Compare(probe2, Op::GetText, reinterpret_cast<void*>(&WrongGetText), 300);
    S3RE_EXPECT(probe2.failures() > 0);
    test::Context probe3(ctx.name(), 1, /*quiet=*/true);
    Compare(probe3, Op::Join, reinterpret_cast<void*>(&WrongJoin), 300);
    S3RE_EXPECT(probe3.failures() > 0);
    test::Context probe4(ctx.name(), 1, /*quiet=*/true);
    Compare(probe4, Op::CreateGame, reinterpret_cast<void*>(&WrongCreateGame), 300);
    S3RE_EXPECT(probe4.failures() > 0);
    test::Context probe5(ctx.name(), 1, /*quiet=*/true);
    Compare(probe5, Op::SendDatagram, reinterpret_cast<void*>(&WrongSendDatagram), 300);
    S3RE_EXPECT(probe5.failures() > 0);
    test::Context probe6(ctx.name(), 1, /*quiet=*/true);
    Compare(probe6, Op::Logon, reinterpret_cast<void*>(&WrongLogon), 300);
    S3RE_EXPECT(probe6.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
