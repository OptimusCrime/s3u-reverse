// LobbyClient::CGroup's constructor, destructor and two members, and
// CLobbyClient::GetGroups (Dirk\lobbyclient.cpp; layout lobby::Group in
// lobby_client_layout.h). All thiscall; names are ours.
//
// CGroup() (0x005da750): id (+4) = 0; the name (+8) and text (+0x18) made
//   empty by _Tidy(false) (0x402170 (0)) with their allocator bytes from an
//   uninitialized byte of the original's frame; unk28 = 0, unk2c = 0; the
//   entry record at +0x30 (Lobby::CGroupEntry 0x5e3aa0) and the six dwords
//   at +0x84 (0x5ec1e0); the four Watcom vectors, each its bare base
//   (capacity 10), then length 0, grow 5 and its vtable: +0x9c (0x5de330,
//   WCValSortedVector<CPlayer> 0x657058), +0xb8 (0x4586f0,
//   WCValSortedVector<CGroup> 0x65707c), +0xd4 (0x5de130,
//   WCValSortedVector<unsigned int> 0x6571b8), the memory block at +0xf0
//   (Lobby::CMemoryBlock 0x600e00) between them, +0x100 (0x5de570,
//   WCValOrderedVector<CImageDescription> 0x65d240); the vtable 0x65d238;
//   then 0x5dadf0 on it. EAX = this. Unwinding (0x64b667, states 0..7):
//   the members built, newest first (kUnwind). Known difference: the
//   strings' allocator bytes (ours 0; docs/reimplementation_notes.md (b));
//   the test leaves them out.
// CGroup(id, unk28, const string& name, const string& text, unk2c, const
//   CGroupEntry& entry, data, size) (0x005da8a0, was CGroup_5da8a0) ret
//   0x20: id; the name and text made empty (_Tidy(false); allocator byte:
//   the low byte of unk28, from its stack slot) and assigned (0x401d60 (x,
//   0, npos)); unk28 (a byte), unk2c; the entry copied (its address part
//   by CSocketAddress(const&) 0x5ecd50, then its dwords +0x24..+0x44 one by
//   one); +0x78..+0x80 = 0; the six dwords (0x5ec1e0); the vectors as in
//   CGroup() but the last three by their full constructors (capacity 10,
//   grow 5: 0x458500, 0x44ce10, 0x5ddf10) and no 0x5dadf0; the vtable; then
//   with bit 0x40000 of unk2c the memory block gets (data, size)
//   (CMemoryBlock::AppendBytes 0x6011c0). Unwinding as CGroup() (states
//   0..7, 0x64b6e7). EAX = this.
// CGroup(const CGroup& other) (0x005daa50, was CGroup_5daa50) ret 4: id;
//   the strings made empty (allocator byte: the low byte of `other`) and
//   assigned (0x401d60); unk28, unk2c; the entry copied as above;
//   +0x78..+0x80 and the six dwords at +0x84 copied; each vector built by
//   its WCVectorBase constructor (0, 0) and assigned from the other's
//   (0x5dde80 + 0x44e360, 0x458500 + 0x44e3c0, 0x44ce10 + 0x463ab0,
//   0x5ddf10 + 0x5de930), the memory block copied (0x600e40) between them;
//   the vtable. Unwinding (0x64b779, states 0..10; a vector whose assign
//   throws is destroyed by its bare base's destructor: 0x5de450, 0x458980,
//   0x5de2d0, 0x5de9d0). EAX = this.
// operator= (0x005db590, was Lobby_sub_5db590) (const CGroup& other) ret
//   4: unless other is this: id; name and text assigned (0x401d60 (x, 0,
//   npos)); unk28, unk2c; the vectors assigned inline as
//   WCValSortedVector::operator= (bare_resize(0), length = 0 when it
//   returned non-zero and length > 0; then the base copy; grow, and length
//   when there is a block): +0x9c by 0x44d0d0 + its assign 0x44e360 (no
//   grow/length), +0xb8 by 0x44d4e0 + 0x44e5b0, +0xd4 by 0x429a00 +
//   0x4732f0; the entry (address part by 0x5ed590, then its dwords); the
//   three dwords +0x78; the memory block (CMemoryBlock::Assign 0x600e80);
//   the six dwords +0x84; +0x100 by 0x5de720 + 0x5e07b0. No exception
//   frame. EAX = this.
// Clear (0x005dadf0, was Lobby_sub_5dadf0): id = 0; name and text each
//   assigned from a local string("") (_Tidy(false), assign(text, strlen)
//   0x4021c0, 0x401d60, _Tidy(true); the local's allocator byte is an
//   uninitialized byte of the original's frame, ours 0, it is freed);
//   unk28 = unk2c = 0; the entry assigned from a default one (a local
//   Lobby::CGroupInfo 0x5e2d20, a CGroupEntry copied from it 0x5e3af0,
//   0x5ed590, its dwords; both locals' host names erased and freed
//   inline); +0x78..+0x80 = 0; the +0x9c and +0xb8 vectors emptied
//   (bare_resize(0) 0x44d0d0 / 0x44d4e0, length 0); the memory block freed
//   (0x601250); the six dwords from a local zeroed by 0x5ec1e0; the +0x100
//   vector's elements' strings (+8 of each 0x18-byte element) erased and
//   freed, its block freed (operator delete 0x61e4ef), filled = min(filled,
//   0), data = capacity = length = 0 (the +0xd4 vector is left alone).
//   EAX: operator delete's. Known difference: the entry's sin_zero (+0x3c
//   ..+0x43) and build number (+0x68..+0x6f) come from the local
//   CGroupInfo, whose constructor (0x5e2d20) leaves them uninitialized
//   (original: its frame's leftovers; the address comparisons use family,
//   port and address only; probably nobody compares the build of an
//   emptied group); the tests leave those 16 bytes out. Unwinding (0x64b86a): the locals (_Tidy(true)
//   0x401d20, ~CGroupInfo 0x455170, 0x450ae0) and the element string being
//   erased.
// ~CGroup (0x005dac50): the vtable; the +0xb8 vector emptied (bare_resize(0)
//   0x44d4e0, then length 0); the vectors destroyed from +0x100 down, each
//   after storing its base vtable (+0x100: 0x65d268, ~ 0x5de5e0; the block
//   0x600e70; +0xd4: 0x657170, ~ 0x458590; +0xb8: 0x6571d0, ~ 0x458770;
//   +0x9c: 0x65d254, ~ 0x5de3b0); the entry's host name (+0x44) erased
//   (0x407b10 (0, npos)) and freed (_Tidy(true) 0x402170 (1)); the text:
//   _Split (0x4020a0), inlined erase, _Tidy(true); the name: erase
//   (0x407b10) and the inlined _Tidy(true). EAX: that inlined _Tidy's
//   (msvc6::detail::TidyFreeReturningEax). Unwinding (0x64b80f, states
//   0..10; 8..10 are _Tidy(true) 0x401d20 on the string being destroyed).
// RemovePlayer (0x005db7e0, was Lobby_sub_5db7e0) (const CPlayer& player)
//   ret 4: the inlined WCValSortedVector<CPlayer>::remove on +0x9c: on a
//   non-empty vector its slot 3 (base_find_with_index (player, 1, &index),
//   index 0 before); when found, the following elements moved down one by
//   one (CPlayer::operator= 0x5da500), the last element's virtual
//   destructor (slot 0, flag 0), length and filled decremented. No result
//   (callers ignore EAX).
// AssignTextIds (0x005dbe30, was Lobby_sub_5dbe30) (const vector* other)
//   ret 4: the inlined WCValSortedVector<unsigned int>::operator= on +0xd4:
//   unless other is that vector: its block freed (filled = min(filled, 0);
//   data, capacity = 0; length = 0 when positive), then the fields, a new
//   block and the elements copied as in watcom::CopyVector (the vtable
//   not written; operator new failing: filled = capacity = 0 and the library's
//   empty error hook 0x59f200, left out). No result.
// GetName (0x005db130, was Lobby_sub_5db130) and GetText (0x005db260, was
//   Lobby_sub_5db260) (string* result) ret 4: result made empty (allocator
//   byte: the low byte of `result`) and assigned the name (+8) / text
//   (+0x18) (inlined assign(x, 0, npos)). EAX = result.
// CLobbyClient::GetGroups (0x005dd3d0) (vector* result) ret 4: with a
//   session (+4): its group vector (0x5c6150); result's bare base
//   (0x4586f0 (0)), length = grow = 0, the vtable 0x65707c, base_construct
//   from it (0x44e5b0), grow copied, length copied when result has a block
//   (else 0). Without one: an empty vector built inline (bare vtable
//   0x657094, capacity 10, a block of 0xb18 bytes from operator new
//   0x61efb9 (none: capacity 0), length 0, grow 5, the vtable 0x65707c).
//   EAX = result. Unwinding: state 0 ~WCValSortedVector (0x458980), state 1
//   the bare base's destructor (0x423a10), both on result.

#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"
#include "msvc6/throw.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
namespace s3re::game {
void __fastcall DestroyStringMember14_450ae0(s3re::game::lobby::GroupRecord* self, void*);  // 0x450ae0
void __fastcall DestroyStringMember14_455170(s3re::game::lobby::GroupRecord* self, void*);  // 0x455170
s3re::game::lobby::GroupRecord* __fastcall Lobby_CGroupEntry_Copy(s3re::game::lobby::GroupRecord* self, void*, const s3re::game::lobby::GroupRecord* other);  // 0x5e3af0
void __fastcall Lobby_FreeBlock_601250(s3re::game::framework::CMemoryBlock* block, void*);  // 0x601250
}  // namespace s3re::game
namespace s3re::game::framework {
struct CMemoryBlock;
}  // namespace s3re::game::framework
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall LobbyPlayerVector_BareResize(s3re::watcom::VectorBase* self, void*, std::uint32_t n);  // 0x44d0d0
}  // namespace s3re::watcom

namespace s3re::watcom {
struct PtrVector;
std::uint32_t __fastcall ElementVectorDestructor_5dd760(VectorBase* self, void* edx);
std::uint32_t __fastcall VectorDestructor_457a10(VectorBase* self, void* edx);
std::uint32_t __fastcall ElementVectorDestructor_44c580(VectorBase* self, void* edx);
std::uint32_t __fastcall ElementVectorDestructor_44c4e0(VectorBase* self, void* edx);
std::uint32_t __fastcall ElementVectorDestructor_5de9d0(VectorBase* self, void* edx);
std::uint32_t __fastcall VectorDestructor_5de2d0(VectorBase* self, void* edx);
std::uint32_t __fastcall ElementVectorDestructor_5de450(VectorBase* self, void* edx);
VectorBase* __fastcall BareVectorConstructor_5de330(VectorBase* self, void* edx, std::uint32_t capacity);
VectorBase* __fastcall BareVectorConstructor_5de130(VectorBase* self, void* edx, std::uint32_t capacity);
VectorBase* __fastcall BareVectorConstructor_5de570(VectorBase* self, void* edx, std::uint32_t capacity);
VectorBase* __fastcall VectorConstructor_5dde80(VectorBase* self, void* edx, std::uint32_t capacity, std::uint32_t grow);
VectorBase* __fastcall VectorConstructor_458500(VectorBase* self, void* edx, std::uint32_t capacity, std::uint32_t grow);
VectorBase* __fastcall VectorConstructor_44ce10(VectorBase* self, void* edx, std::uint32_t capacity, std::uint32_t grow);
VectorBase* __fastcall VectorConstructor_5ddf10(VectorBase* self, void* edx, std::uint32_t capacity, std::uint32_t grow);
std::uint32_t __fastcall DwordVector_Assign(VectorBase* self, void* edx, const VectorBase* from);
void* __fastcall VectorAssign_5de930(VectorBase* self, void* edx, const VectorBase* from);
void* __fastcall LobbyPlayerVector_Assign(VectorBase* self, void* edx, const VectorBase* from);
void* __fastcall LobbyGroupVector_Assign(VectorBase* self, void* edx, const VectorBase* from);
std::uint32_t __fastcall LobbyImageVector_CopyPart(VectorBase* self, void* edx, const VectorBase* from);
void __fastcall VectorBaseCopy_4732f0(VectorBase* self, void* edx, const VectorBase* from);
std::uint32_t __fastcall LobbyImageVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall PtrVector_Resize(PtrVector* self, void* edx, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::game {
s3re::game::lobby::GroupRecord* __fastcall Lobby_CGroupEntry_Construct(s3re::game::lobby::GroupRecord* self, void*);           // game/net/lobby_socket_address.cpp
std::uint32_t __fastcall Lobby_ZeroSixDwords_5ec1e0(void* self, void*);    // game/framework/framework_helpers.cpp
s3re::game::framework::CMemoryBlock* __fastcall Lobby_CMemoryBlock_Construct(s3re::game::framework::CMemoryBlock* self, void*);  // game/framework/framework_helpers.cpp
void __fastcall Lobby_MemoryBlock_Destroy(s3re::game::framework::CMemoryBlock* self, void*);     // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall WCUIntVector_Destroy(void* self, void*);          // game/framework/framework_small.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyGroupVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                     std::uint32_t n);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_5de5e0(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_458770(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_5de3b0(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall LobbyGroupVector_CopyPart(::s3re::watcom::VectorBase* self, void*,
                                                   const s3re::watcom::VectorBase* from);  // watcom/lobby_record_vectors.cpp
::s3re::watcom::VectorBase* __fastcall BareVectorConstructor_4586f0(
    ::s3re::watcom::VectorBase* self, void*, std::uint32_t capacity);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_458980(::s3re::watcom::VectorBase* self,
                                                        void*);         // watcom/element_vectors.cpp
void __fastcall WCSkipNonTempBase_Destroy(std::uint32_t* self, void*);  // watcom/list_iterators.cpp
}  // namespace s3re::watcom

namespace s3re::game {

using lobby::Group;
using lobby::GroupRecord;
using msvc6::String;
using watcom::VectorBase;

using Group0Fn = std::uint32_t(__fastcall*)(s3re::game::lobby::Group* self, void* edx);
using Group1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_Construct(s3re::game::lobby::Group* self, void* edx);
void __fastcall LobbyClient_CGroup_Destroy(s3re::game::lobby::Group* self, void* edx);
void __fastcall LobbyClient_CGroup_RemovePlayer(lobby::Group* self, void* edx, lobby::Player* player);
std::uint32_t __fastcall LobbyClient_CGroup_AssignTextIds(lobby::Group* self, void* edx, const s3re::watcom::VectorBase* other);
s3re::game::lobby::GroupVector* __fastcall LobbyClient_CLobbyClient_GetGroups(lobby::LobbyClient* self, void* edx, lobby::GroupVector* result);
msvc6::String* __fastcall LobbyClient_CGroup_GetName(lobby::Group* self, void* edx, msvc6::String* result);
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_ConstructFull(s3re::game::lobby::Group* self, void* edx, std::uint32_t id, std::uint32_t unk28,
                                                         const s3re::msvc6::String* name, const s3re::msvc6::String* text, std::uint32_t unk2c,
                                                         const s3re::game::lobby::GroupRecord* entry, const void* data, std::uint32_t size);
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_Copy(lobby::Group* self, void* edx, const s3re::game::lobby::Group* other);
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_Assign(lobby::Group* self, void* edx, const s3re::game::lobby::Group* other);
std::uint32_t __fastcall LobbyClient_CGroup_Clear(lobby::Group* self, void* edx);
msvc6::String* __fastcall LobbyClient_CGroup_GetText(lobby::Group* self, void* edx, msvc6::String* result);

namespace {

constexpr std::uintptr_t kEntryConstruct = 0x005e3aa0;  // Lobby::CGroupEntry::CGroupEntry
S3RE_CODE_CONSTANT std::uintptr_t kEntryDestroy = S3RE_CODE(0x00450ae0, DestroyStringMember14_450ae0);    // its host name's destructor (+0x14)
S3RE_CODE_CONSTANT std::uintptr_t kZeroSixDwords = S3RE_CODE(0x005ec1e0, Lobby_ZeroSixDwords_5ec1e0);   // the +0x84 record's constructor
S3RE_CODE_CONSTANT std::uintptr_t kPlayersBare = S3RE_CODE(0x005de330, BareVectorConstructor_5de330);     // WCBareVectorBase<CPlayer>(capacity)
S3RE_CODE_CONSTANT std::uintptr_t kPlayersDestroy = S3RE_CODE(0x0044c4e0, ElementVectorDestructor_44c4e0);  // ~WCValSortedVector<CPlayer>
constexpr std::uintptr_t kPlayersBareDestroy = 0x005de3b0;  // ~WCBareVectorBase<CPlayer>
S3RE_CODE_CONSTANT std::uintptr_t kGroupsBare = S3RE_CODE(0x004586f0, BareVectorConstructor_4586f0);      // WCBareVectorBase<CGroup>(capacity)
S3RE_CODE_CONSTANT std::uintptr_t kGroupsDestroy = S3RE_CODE(0x0044c580, ElementVectorDestructor_44c580);   // ~WCValSortedVector<CGroup>
constexpr std::uintptr_t kGroupsBareDestroy = 0x00458770;  // ~WCBareVectorBase<CGroup>
S3RE_CODE_CONSTANT std::uintptr_t kGroupsBareResize = S3RE_CODE(0x0044d4e0, LobbyGroupVector_BareResize);   // WCValVector<CGroup>::bare_resize
S3RE_CODE_CONSTANT std::uintptr_t kGroupsCopy = S3RE_CODE(0x0044e5b0, LobbyGroupVector_CopyPart);      // WCValVector<CGroup>::base_construct(const&)
S3RE_CODE_CONSTANT std::uintptr_t kGroupsResultDestroy = S3RE_CODE(0x00458980, ElementVectorDestructor_458980);  // GetGroups' unwind, state 0
constexpr std::uintptr_t kGroupsBareResultDestroy = 0x00423a10;  // GetGroups' unwind, state 1
S3RE_CODE_CONSTANT std::uintptr_t kIdsBare = S3RE_CODE(0x005de130, BareVectorConstructor_5de130);         // WCBareVectorBase<unsigned int>(capacity)
S3RE_CODE_CONSTANT std::uintptr_t kIdsDestroy = S3RE_CODE(0x00457a10, VectorDestructor_457a10);      // ~WCValSortedVector<unsigned int>
constexpr std::uintptr_t kIdsBareDestroy = 0x00458590;  // ~WCBareVectorBase<unsigned int>
S3RE_CODE_CONSTANT std::uintptr_t kBlockConstruct = S3RE_CODE(0x00600e00, Lobby_CMemoryBlock_Construct);  // Lobby::CMemoryBlock::CMemoryBlock
S3RE_CODE_CONSTANT std::uintptr_t kBlockDestroy = S3RE_CODE(0x00600e70, Lobby_MemoryBlock_Destroy);    // Lobby::CMemoryBlock::~CMemoryBlock
S3RE_CODE_CONSTANT std::uintptr_t kImagesBare = S3RE_CODE(0x005de570, BareVectorConstructor_5de570);      // WCBareVectorBase<CImageDescription>(capacity)
S3RE_CODE_CONSTANT std::uintptr_t kImagesDestroy = S3RE_CODE(0x005dd760, ElementVectorDestructor_5dd760);   // ~WCValOrderedVector<CImageDescription>
constexpr std::uintptr_t kImagesBareDestroy = 0x005de5e0;  // ~WCBareVectorBase<CImageDescription>
constexpr std::uintptr_t kGroupInit = 0x005dadf0;       // the constructor's last call (Lobby_sub_5dadf0)
constexpr std::uintptr_t kPlayerAssign = 0x005da500;    // LobbyClient::CPlayer::operator=
constexpr std::uintptr_t kSessionGroups = 0x005c6150;   // CLobbySession::GetMember11c (its group vector)
S3RE_CODE_CONSTANT std::uintptr_t kAddressCopy = S3RE_CODE(0x005ecd50, Lobby_CSocketAddress_Copy);     // Lobby::CSocketAddress(const CSocketAddress&)
S3RE_CODE_CONSTANT std::uintptr_t kPlayersVector = S3RE_CODE(0x005dde80, VectorConstructor_5dde80);   // WCVectorBase<CPlayer>(capacity, grow)
S3RE_CODE_CONSTANT std::uintptr_t kPlayersAssign = S3RE_CODE(0x0044e360, LobbyPlayerVector_Assign);   // WCValVector<CPlayer>::assign
S3RE_CODE_CONSTANT std::uintptr_t kPlayersBareDestroyCopy = S3RE_CODE(0x005de450, ElementVectorDestructor_5de450);  // ~WCBareVectorBase<CPlayer> (copy's unwind)
S3RE_CODE_CONSTANT std::uintptr_t kGroupsVector = S3RE_CODE(0x00458500, VectorConstructor_458500);    // WCVectorBase<CGroup>(capacity, grow)
S3RE_CODE_CONSTANT std::uintptr_t kGroupsAssign = S3RE_CODE(0x0044e3c0, LobbyGroupVector_Assign);    // WCValVector<CGroup>::assign
S3RE_CODE_CONSTANT std::uintptr_t kIdsVector = S3RE_CODE(0x0044ce10, VectorConstructor_44ce10);       // WCVectorBase<unsigned int>(capacity, grow)
S3RE_CODE_CONSTANT std::uintptr_t kIdsAssign = S3RE_CODE(0x00463ab0, DwordVector_Assign);       // the dword vector's assign
S3RE_CODE_CONSTANT std::uintptr_t kIdsBareDestroyCopy = S3RE_CODE(0x005de2d0, VectorDestructor_5de2d0);  // ~WCBareVectorBase<unsigned int> (copy's unwind)
S3RE_CODE_CONSTANT std::uintptr_t kBlockCopy = S3RE_CODE(0x00600e40, Lobby_MemoryBlock_Copy);       // Lobby::CMemoryBlock(const CMemoryBlock&)
S3RE_CODE_CONSTANT std::uintptr_t kBlockAppend = S3RE_CODE(0x006011c0, Lobby_MemoryBlock_AppendBytes);     // Lobby::CMemoryBlock::AppendBytes(data, size)
S3RE_CODE_CONSTANT std::uintptr_t kImagesVector = S3RE_CODE(0x005ddf10, VectorConstructor_5ddf10);    // WCVectorBase<CImageDescription>(capacity, grow)
S3RE_CODE_CONSTANT std::uintptr_t kImagesAssign = S3RE_CODE(0x005de930, VectorAssign_5de930);    // WCValVector<CImageDescription>::operator=
S3RE_CODE_CONSTANT std::uintptr_t kImagesBareDestroyCopy = S3RE_CODE(0x005de9d0, ElementVectorDestructor_5de9d0);  // ~WCBareVectorBase<CImageDescription> (copy's unwind)
S3RE_CODE_CONSTANT std::uintptr_t kPlayersBareResize = S3RE_CODE(0x0044d0d0, LobbyPlayerVector_BareResize);  // WCValVector<CPlayer>::bare_resize
S3RE_CODE_CONSTANT std::uintptr_t kIdsBareResize = S3RE_CODE(0x00429a00, PtrVector_Resize);   // the dword vector's resize
S3RE_CODE_CONSTANT std::uintptr_t kIdsBaseCopy = S3RE_CODE(0x004732f0, VectorBaseCopy_4732f0);     // the dword vector's base copy
S3RE_CODE_CONSTANT std::uintptr_t kAddressAssign = S3RE_CODE(0x005ed590, LobbyRecord_Assign_5ed590);   // the address record's operator=
S3RE_CODE_CONSTANT std::uintptr_t kBlockAssign = S3RE_CODE(0x00600e80, Lobby_MemoryBlock_Assign);     // Lobby::CMemoryBlock::Assign
S3RE_CODE_CONSTANT std::uintptr_t kBlockFree = S3RE_CODE(0x00601250, Lobby_FreeBlock_601250);       // Lobby::FreeBlock_601250 (empties the block)
S3RE_CODE_CONSTANT std::uintptr_t kImagesBareResize = S3RE_CODE(0x005de720, LobbyImageVector_BareResize);   // the +0x100 vector's bare_resize (Lobby_sub_5de720)
S3RE_CODE_CONSTANT std::uintptr_t kImagesBaseCopy = S3RE_CODE(0x005e07b0, LobbyImageVector_CopyPart);     // its base copy (Lobby_sub_5e07b0)
S3RE_CODE_CONSTANT std::uintptr_t kGroupInfoDestroy = S3RE_CODE(0x00455170, DestroyStringMember14_455170);    // ~CGroupInfo (Clear's unwind)
S3RE_CODE_CONSTANT std::uintptr_t kEntryCopy = S3RE_CODE(0x005e3af0, Lobby_CGroupEntry_Copy);       // Lobby::CGroupEntry(const CGroupEntry&)
constexpr std::uint32_t kImageBytes = 0x18;             // Lobby::CImageDescription
constexpr std::uint32_t kImageText = 0x08;              // its string
constexpr std::uint32_t kEntrySinZero = 0x3c;           // the entry's sockaddr_in's sin_zero (8 bytes)
constexpr std::uint32_t kFlagAppendBlock = 0x40000;  // unk2c: the full constructor fills the memory block (a flag; raw-ok)

constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;
constexpr std::uint32_t kPlayerBytes = 0x54;
constexpr std::uint32_t kGroupBytes = sizeof(Group);
constexpr std::uint32_t kEntryHost = 0x44;  // the entry record's host name (+0x30 + 0x14)
constexpr std::uint32_t kFindModeIndex = 1;

// The unwinding of the constructor (0x64b667, states 0..7) and of the
// destructor (0x64b80f, all of them): the members built so far destroyed,
// last one first. States 8, 9 and 10: the erased string itself freed.
void Unwind(Group* group, std::int32_t state) {
    switch (state) {
    case 10:
        group->name.TidyFree();
        return;
    case 9:
        group->description.TidyFree();
        group->name.Destroy();
        return;
    case 8:
        group->entry.address.host.TidyFree();
        group->description.Destroy();
        group->name.Destroy();
        return;
    case 7:
        S3RE_CALL(0x005dd760, watcom::ElementVectorDestructor_5dd760)(&group->images, nullptr);
        [[fallthrough]];
    case 6:
        group->user_data->Destroy();
        [[fallthrough]];
    case 5:
        S3RE_CALL(0x00457a10, watcom::VectorDestructor_457a10)(&group->text_ids, nullptr);
        [[fallthrough]];
    case 4:
        S3RE_CALL(0x0044c580, watcom::ElementVectorDestructor_44c580)(&group->groups, nullptr);
        [[fallthrough]];
    case 3:
        S3RE_CALL(0x0044c4e0, watcom::ElementVectorDestructor_44c4e0)(&group->players, nullptr);
        [[fallthrough]];
    case 2:
        S3RE_CALL(0x00450ae0, DestroyStringMember14_450ae0)(&group->entry, nullptr);
        [[fallthrough]];
    case 1:
        group->description.Destroy();
        [[fallthrough]];
    case 0:
        group->name.Destroy();
        break;
    default:
        break;
    }
}

// The copy constructor's unwinding (0x64b779). Every vector has two states:
// its base built, and the whole vector copied.
void UnwindCopy(Group* group, std::int32_t state) {
    if (state == 10) {
        S3RE_CALL(0x005de9d0, watcom::ElementVectorDestructor_5de9d0)(&group->images, nullptr);
    }
    if (state >= 9) {
        group->user_data->Destroy();
    }
    if (state >= 8) {
        S3RE_CALL(0x00457a10, watcom::VectorDestructor_457a10)(&group->text_ids, nullptr);
    } else if (state == 7) {
        S3RE_CALL(0x005de2d0, watcom::VectorDestructor_5de2d0)(&group->text_ids, nullptr);
    }
    if (state >= 6) {
        S3RE_CALL(0x0044c580, watcom::ElementVectorDestructor_44c580)(&group->groups, nullptr);
    } else if (state == 5) {
        S3RE_CALL(0x00458980, watcom::ElementVectorDestructor_458980)(&group->groups, nullptr);
    }
    if (state >= 4) {
        S3RE_CALL(0x0044c4e0, watcom::ElementVectorDestructor_44c4e0)(&group->players, nullptr);
    } else if (state == 3) {
        S3RE_CALL(0x005de450, watcom::ElementVectorDestructor_5de450)(&group->players, nullptr);
    }
    Unwind(group, state < 2 ? state : 2);
}

using BareConstructFn = VectorBase*(__fastcall*)(VectorBase* self, void* edx, std::uint32_t capacity);
using ConstructFn = VectorBase*(__fastcall*)(VectorBase* self, void* edx, std::uint32_t capacity, std::uint32_t grow);

// A vector member's bare base (capacity 10), then length, grow and its
// vtable.
void BuildVector(VectorBase* vector, BareConstructFn construct, std::uint32_t vtable) {
    construct(vector, nullptr, kVectorCapacity);
    vector->length = 0;
    vector->grow = kVectorGrow;
    vector->vtable = vtable;
}

void BuildGroup(Group* group, volatile std::int32_t* state) {
    group->id = 0;
    group->name.allocator = 0;  // an uninitialized byte in the original
    group->name.Tidy(0);
    *state = 0;
    group->description.allocator = 0;
    group->description.Tidy(0);
    *state = 1;
    group->joined = 0;
    group->flags = 0;
    S3RE_CALL(kEntryConstruct, Lobby_CGroupEntry_Construct)(&group->entry, nullptr);
    *state = 2;
    S3RE_CALL(kZeroSixDwords, Lobby_ZeroSixDwords_5ec1e0)(group->server_numbers, nullptr);
    BuildVector(&group->players, S3RE_CALL(0x005de330, watcom::BareVectorConstructor_5de330),
                vtables::kWCValSortedVector_LobbyPlayer);
    *state = 3;
    BuildVector(&group->groups, S3RE_CALL(0x004586f0, watcom::BareVectorConstructor_4586f0),
                vtables::kWCValSortedVector_CGroup);
    *state = 4;
    BuildVector(&group->text_ids, S3RE_CALL(0x005de130, watcom::BareVectorConstructor_5de130),
                vtables::kWCValSortedVector_uint);
    *state = 5;
    S3RE_CALL(kBlockConstruct, Lobby_CMemoryBlock_Construct)(group->user_data.get(), nullptr);
    *state = 6;
    BuildVector(&group->images, S3RE_CALL(0x005de570, watcom::BareVectorConstructor_5de570),
                vtables::kWCValOrderedVector_CImageDescription);
    *state = 7;
}

// ~CGroup's body;
void DestroyGroup(Group* group, volatile std::int32_t* state) {
    *state = 7;
    S3RE_CALL(kGroupsBareResize, watcom::LobbyGroupVector_BareResize)(
        &group->groups, nullptr, 0);
    group->groups.length = 0;
    *state = 6;
    group->images.vtable = vtables::kWCVectorBase_CImageDescription;
    S3RE_CALL(kImagesBareDestroy, watcom::ElementVectorDestructor_5de5e0)(
        &group->images, nullptr);
    *state = 5;
    group->user_data->Destroy();
    *state = 4;
    group->text_ids.vtable = vtables::kWCVectorBase_uint;
    S3RE_CALL(kIdsBareDestroy, WCUIntVector_Destroy)(&group->text_ids, nullptr);
    *state = 3;
    group->groups.vtable = vtables::kWCVectorBase_CGroup;
    S3RE_CALL(kGroupsBareDestroy, watcom::ElementVectorDestructor_458770)(
        &group->groups, nullptr);
    *state = 2;
    group->players.vtable = vtables::kWCVectorBase_LobbyPlayer;
    S3RE_CALL(kPlayersBareDestroy, watcom::ElementVectorDestructor_5de3b0)(
        &group->players, nullptr);
    // The entry record's host name.
    String* const host = &group->entry.address.host;
    *state = 8;
    host->Erase(0, msvc6::detail::Npos());
    *state = 1;
    host->Tidy(1);
    // The text.
    *state = 9;
    msvc6::String_Split(&group->description, nullptr);
    msvc6::detail::Erase(&group->description, 0, msvc6::detail::Npos());
    *state = 0;
    group->description.Tidy(1);
    // The name.
    *state = 10;
    group->name.Erase(0, msvc6::detail::Npos());
    msvc6::detail::TidyFreeReturningEax(&group->name);
}

}  // namespace

S3RE_HOOK(0x005da750, LobbyClient_CGroup_Construct, decltype(&LobbyClient_CGroup_Construct), Original_LobbyClient_CGroup_Construct,
          LobbyClient_CGroup_Construct);
S3RE_HOOK(0x005dac50, LobbyClient_CGroup_Destroy, decltype(&LobbyClient_CGroup_Destroy), Original_LobbyClient_CGroup_Destroy,
          LobbyClient_CGroup_Destroy);
S3RE_HOOK(0x005db7e0, LobbyClient_CGroup_RemovePlayer,decltype(&LobbyClient_CGroup_RemovePlayer), Original_LobbyClient_CGroup_RemovePlayer,
          LobbyClient_CGroup_RemovePlayer);
S3RE_HOOK(0x005dbe30, LobbyClient_CGroup_AssignTextIds, decltype(&LobbyClient_CGroup_AssignTextIds), Original_LobbyClient_CGroup_AssignTextIds,
          LobbyClient_CGroup_AssignTextIds);
S3RE_HOOK(0x005dd3d0, LobbyClient_CLobbyClient_GetGroups, decltype(&LobbyClient_CLobbyClient_GetGroups), Original_LobbyClient_CLobbyClient_GetGroups,
          LobbyClient_CLobbyClient_GetGroups);

// Purpose: builds an empty lobby group record (a chat room or game group
// in the lobby).
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_Construct(Group* self, void* /*edx*/) {
    S3RE_CONSTRUCT_UNTIL_VTABLE_STORED(self, kLobbyClientCGroup, ::new (self) Group());
    return self;
}

lobby::Group::Group() {
    volatile std::int32_t state = -1;
    __try {
        BuildGroup(this, &state);
        S3RE_ORIGINAL_VTABLE(this, kLobbyClientCGroup);
        Clear();
    } __finally {
        if (AbnormalTermination()) {
            Unwind(this, state);
        }
    }
}

// Purpose: destroys a lobby group record.
void __fastcall LobbyClient_CGroup_Destroy(Group* self, void* /*edx*/) {
    self->Group::~Group();
}

lobby::Group::~Group() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kLobbyClientCGroup);
    volatile std::int32_t state = -1;
    __try {
        DestroyGroup(this, &state);
    } __finally {
        if (AbnormalTermination()) {
            Unwind(this, state);
        }
    }
}

// Purpose: removes a player from the group's player list (probably when
// the server reports that the player left the group).
void __fastcall LobbyClient_CGroup_RemovePlayer(lobby::Group* self, void* /*edx*/, lobby::Player* player) {
    lobby::PlayerVector* const players = &self->players;
    std::int32_t index = 0;
    if (players->length == 0) {
        return;
    }
    if (players->Virtual().Find(player, kFindModeIndex, &index) == 0) {
        return;
    }
    lobby::Player* const elements = players->Elements();
    for (std::int32_t i = index; i < static_cast<std::int32_t>(players->length - 1); ++i) {
        elements[i].Assign(&elements[i + 1]);
    }
    lobby::Player* const last = &elements[players->length - 1];
    last->~Player();
    players->length -= 1;
    players->filled -= 1;
}

// Purpose: replaces the group's list of unsigned ints at +0xd4 (probably
// player or game ids) by a copy of another list.
std::uint32_t __fastcall LobbyClient_CGroup_AssignTextIds(lobby::Group* self, void* /*edx*/, const s3re::watcom::VectorBase* other) {
    watcom::IntVector* const ids = &self->text_ids;
    const VectorBase* const from = other;
    if (ids == from) {
        return 0;
    }
    // The old block (the elements need no destructor).
    const std::int32_t kept = ids->filled >= 0 ? 0 : ids->filled;
    msvc6::GameOperatorDelete(ids->data);
    ids->filled = kept;
    ids->data = 0;
    ids->capacity = 0;
    if (ids->length > 0) {
        ids->length = 0;
    }
    // The copy (as watcom::CopyVector, without touching the vtable).
    ids->unk04 = from->unk04;
    ids->filled = from->filled;
    ids->capacity = from->capacity;
    if (static_cast<std::int32_t>(ids->capacity) > 0) {
        ids->data = msvc6::GameOperatorNew(ids->capacity * sizeof(std::uint32_t));
        if (ids->data == 0) {
            ids->filled = 0;
            ids->capacity = 0;  // (then the library's empty error hook 0x59f200)
        } else {
            auto* const to = static_cast<std::uint32_t*>(ids->data);
            const auto* const source = static_cast<const std::uint32_t*>(from->data);
            for (std::int32_t i = 0; i < ids->filled; ++i) {
                if (&to[i] != nullptr) {
                    to[i] = source[i];
                }
            }
        }
    } else {
        ids->data = 0;
    }
    ids->grow = from->grow;
    ids->length = ids->data != 0 ? from->length : 0;
    return 0;
}

namespace {

void CopySessionGroups(VectorBase* result, const VectorBase* groups) {
    result->vtable = vtables::kWCValSortedVector_CGroup;
    S3RE_CALL(kGroupsCopy, watcom::LobbyGroupVector_CopyPart)(result, nullptr, groups);
}

void BuildEmptyGroups(VectorBase* result) {
    result->unk04 = 0;
    result->vtable = vtables::kWCBareVectorBase_CGroup;
    result->capacity = kVectorCapacity;
    result->filled = 0;
    result->data = msvc6::GameOperatorNew(kVectorCapacity * kGroupBytes);
    if (result->data == 0) {
        result->capacity = 0;
    }
}

}  // namespace

// Purpose: returns a copy of the lobby's group list (empty without a
// session), probably for the lobby dialogs.
s3re::game::lobby::GroupVector* __fastcall LobbyClient_CLobbyClient_GetGroups(lobby::LobbyClient* self, void* /*edx*/, lobby::GroupVector* result) {
    VectorBase* const out = result;
    lobby::LobbySession* const session = self->session;
    if (session != 0) {
        const lobby::GroupVector* const groups = session->GetMember11c();
        S3RE_CALL(kGroupsBare, watcom::BareVectorConstructor_4586f0)(out,
                                                                     nullptr, 0);
        out->length = 0;
        out->grow = 0;
        __try {
            CopySessionGroups(out, groups);
        } __finally {
            if (AbnormalTermination()) {
                S3RE_CALL(kGroupsResultDestroy, watcom::ElementVectorDestructor_458980)(
                    out, nullptr);
            }
        }
        out->grow = groups->grow;
        out->length = out->data != 0 ? groups->length : 0;
        return result;
    }
    __try {
        BuildEmptyGroups(out);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kGroupsBareResultDestroy, watcom::WCSkipNonTempBase_Destroy)(
                reinterpret_cast<std::uint32_t*>(out), nullptr);
        }
    }
    out->length = 0;
    out->grow = kVectorGrow;
    out->vtable = vtables::kWCValSortedVector_CGroup;
    return result;
}

S3RE_HOOK(0x005db130, LobbyClient_CGroup_GetName, decltype(&LobbyClient_CGroup_GetName), Original_LobbyClient_CGroup_GetName,
          LobbyClient_CGroup_GetName);
S3RE_HOOK(0x005db260, LobbyClient_CGroup_GetText, decltype(&LobbyClient_CGroup_GetText), Original_LobbyClient_CGroup_GetText,
          LobbyClient_CGroup_GetText);

namespace {

msvc6::String* CopyString(const String* from, msvc6::String* result) {
    String* const out = result;
    out->allocator = msvc6::AllocatorByteFrom(result);
    out->ptr = nullptr;
    out->len = 0;
    out->res = 0;
    msvc6::String_AssignSubstr(out, nullptr, from, 0, msvc6::detail::Npos());
    return result;
}

}  // namespace

// Purpose: a copy of the group's name.
msvc6::String* __fastcall LobbyClient_CGroup_GetName(lobby::Group* self, void* /*edx*/, msvc6::String* result) {
    return CopyString(&self->name, result);
}

// Purpose: a copy of the group's second text (probably its description or
// password).
msvc6::String* __fastcall LobbyClient_CGroup_GetText(lobby::Group* self, void* /*edx*/, msvc6::String* result) {
    return CopyString(&self->description, result);
}

// Purpose: a copy of a game player's name (the same code as GetText, which
// the linker folded: both strings are at +0x18; DirkPlayer::Name).
msvc6::String* __fastcall DirkPlayer_GetName(const DirkPlayer* self, void* /*edx*/, msvc6::String* result) {
    return CopyString(&self->text18, result);
}
S3RE_FOLDED(0x005db260, LobbyClient_CGroup_GetText, DirkPlayer_GetName);

namespace {

void AssignString(String* s, const String* from) { s->AssignSubstr(from, 0, msvc6::detail::Npos()); }

void MakeEmptyString(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    s->Tidy(0);
}

// The entry record's fields after its address.
void CopyEntryFields(GroupRecord* to, const GroupRecord* from) {
    std::memcpy(to->guid, from->guid, sizeof(to->guid));
    to->version = from->version;
    to->build[0] = from->build[0];
    to->build[1] = from->build[1];
    to->flags = from->flags;
    to->league = from->league;
}

void CopyEntry(Group* group, const GroupRecord* entry) {
    group->entry.address.Copy(&entry->address);
    CopyEntryFields(&group->entry, entry);
}

// A vector member by its full constructor (capacity 10, grow 5) and its
// vtable.
void BuildFullVector(VectorBase* vector, ConstructFn construct, std::uint32_t vtable) {
    construct(vector, nullptr, kVectorCapacity, kVectorGrow);
    vector->vtable = vtable;
}

void BuildFullGroup(Group* group, std::uint32_t id, std::uint32_t unk28, const String* name, const String* text,
                    std::uint32_t unk2c, const GroupRecord* entry, volatile std::int32_t* state) {
    const auto allocator = static_cast<std::uint8_t>(unk28);
    group->id = id;
    MakeEmptyString(&group->name, allocator);
    AssignString(&group->name, name);
    MakeEmptyString(&group->description, allocator);
    *state = 0;
    AssignString(&group->description, text);
    *state = 1;
    group->joined = static_cast<std::uint8_t>(unk28);
    group->flags = unk2c;
    CopyEntry(group, entry);
    *state = 2;
    group->player_count = 0;
    group->max_players = 0;
    group->settings80 = 0;
    S3RE_CALL(kZeroSixDwords, Lobby_ZeroSixDwords_5ec1e0)(group->server_numbers, nullptr);
    BuildVector(&group->players, S3RE_CALL(0x005de330, watcom::BareVectorConstructor_5de330),
                vtables::kWCValSortedVector_LobbyPlayer);
    *state = 3;
    BuildFullVector(&group->groups, S3RE_CALL(0x00458500, watcom::VectorConstructor_458500),
                    vtables::kWCValSortedVector_CGroup);
    *state = 4;
    BuildFullVector(&group->text_ids, S3RE_CALL(0x0044ce10, watcom::VectorConstructor_44ce10),
                    vtables::kWCValSortedVector_uint);
    *state = 5;
    S3RE_CALL(kBlockConstruct, Lobby_CMemoryBlock_Construct)(group->user_data.get(), nullptr);
    *state = 6;
    BuildFullVector(&group->images, S3RE_CALL(0x005ddf10, watcom::VectorConstructor_5ddf10),
                    vtables::kWCValOrderedVector_CImageDescription);
    *state = 7;
}

// A vector member copied: its WCVectorBase (0, 0), the vtable, the assign.
// `assign`: the vector's operator= (its EAX, the element block or a count, is not used).
template <class AssignVector>
void CopyVectorMember(VectorBase* vector, const VectorBase* other, ConstructFn construct, std::uint32_t vtable,
                      AssignVector assign, volatile std::int32_t* state, std::int32_t builtState) {
    construct(vector, nullptr, 0, 0);
    *state = builtState;
    vector->vtable = vtable;
    assign(vector, nullptr, other);
}

void CopyGroup(Group* group, const Group* other, volatile std::int32_t* state) {
    const auto allocator = msvc6::AllocatorByteFrom(other);
    group->id = other->id;
    MakeEmptyString(&group->name, allocator);
    AssignString(&group->name, &other->name);
    MakeEmptyString(&group->description, allocator);
    *state = 0;
    AssignString(&group->description, &other->description);
    group->joined = other->joined;
    *state = 1;
    group->flags = other->flags;
    CopyEntry(group, &other->entry);
    group->player_count = other->player_count;
    group->max_players = other->max_players;
    group->settings80 = other->settings80;
    *state = 2;
    for (int i = 0; i < 6; ++i) {
        group->server_numbers[i] = other->server_numbers[i];
    }
    CopyVectorMember(&group->players, &other->players, S3RE_CALL(0x005dde80, watcom::VectorConstructor_5dde80),
                     vtables::kWCValSortedVector_LobbyPlayer, S3RE_CALL(0x0044e360, watcom::LobbyPlayerVector_Assign),
                     state, 3);
    *state = 4;
    CopyVectorMember(&group->groups, &other->groups, S3RE_CALL(0x00458500, watcom::VectorConstructor_458500),
                     vtables::kWCValSortedVector_CGroup, S3RE_CALL(0x0044e3c0, watcom::LobbyGroupVector_Assign), state,
                     5);
    *state = 6;
    CopyVectorMember(&group->text_ids, &other->text_ids, S3RE_CALL(0x0044ce10, watcom::VectorConstructor_44ce10),
                     vtables::kWCValSortedVector_uint, S3RE_CALL(0x00463ab0, watcom::DwordVector_Assign), state, 7);
    *state = 8;
    group->user_data->Copy(other->user_data.get());
    *state = 9;
    CopyVectorMember(&group->images, &other->images, S3RE_CALL(0x005ddf10, watcom::VectorConstructor_5ddf10),
                     vtables::kWCValOrderedVector_CImageDescription, S3RE_CALL(0x005de930, watcom::VectorAssign_5de930),
                     state, 10);
}

}  // namespace

using GroupFullFn = decltype(&LobbyClient_CGroup_ConstructFull);
S3RE_HOOK(0x005da8a0, LobbyClient_CGroup_ConstructFull, GroupFullFn, Original_LobbyClient_CGroup_ConstructFull,
          LobbyClient_CGroup_ConstructFull);
S3RE_HOOK(0x005daa50, LobbyClient_CGroup_Copy, decltype(&LobbyClient_CGroup_Copy), Original_LobbyClient_CGroup_Copy, LobbyClient_CGroup_Copy);

// Purpose: builds a lobby group record from the server's data (id, name,
// text, flags, its entry and an optional data block).
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_ConstructFull(Group* group, void* /*edx*/, std::uint32_t id,
                                                         std::uint32_t unk28, const s3re::msvc6::String* name, const s3re::msvc6::String* text,
                                                         std::uint32_t unk2c, const s3re::game::lobby::GroupRecord* entry, const void* data,
                                                         std::uint32_t size) {
    S3RE_CONSTRUCT_UNTIL_VTABLE_STORED(group, kLobbyClientCGroup, ::new (group) Group(id, unk28, name, text, unk2c, entry, data, size));
    return group;
}

lobby::Group::Group(std::uint32_t id_, std::uint32_t unk28, const msvc6::String* name_, const msvc6::String* text,
                    std::uint32_t unk2c, const GroupRecord* entry_, const void* data, std::uint32_t size) {
    volatile std::int32_t state = -1;
    __try {
        BuildFullGroup(this, id_, unk28, name_, text, unk2c, entry_, &state);
        S3RE_ORIGINAL_VTABLE(this, kLobbyClientCGroup);
        if ((flags & kFlagAppendBlock) != 0) {
            user_data->AppendBytes(data, size);
        }
    } __finally {
        if (AbnormalTermination()) {
            Unwind(this, state);
        }
    }
}

// Purpose: copies a lobby group record.
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_Copy(lobby::Group* self, void* /*edx*/, const s3re::game::lobby::Group* other) {
    S3RE_CONSTRUCT_UNTIL_VTABLE_STORED(self, kLobbyClientCGroup, ::new (self) Group(*other));
    return self;
}

lobby::Group::Group(const Group& other) {
    volatile std::int32_t state = -1;
    __try {
        CopyGroup(this, &other, &state);
        S3RE_ORIGINAL_VTABLE(this, kLobbyClientCGroup);
    } __finally {
        if (AbnormalTermination()) {
            UnwindCopy(this, state);
        }
    }
}

namespace {

// WCValSortedVector::operator= as inlined: emptied, the base copy, then
// grow and length.
template <typename BareResize, typename BaseCopy>
void AssignVectorInline(VectorBase* to, const VectorBase* from, BareResize bareResize, BaseCopy baseCopy) {
    if (bareResize(to) != 0 && to->length > 0) {
        to->length = 0;
    }
    baseCopy(to, from);
    to->grow = from->grow;
    to->length = to->data != 0 ? from->length : 0;
}

void AssignGroup(Group* group, const Group* other) {
    group->id = other->id;
    AssignString(&group->name, &other->name);
    AssignString(&group->description, &other->description);
    group->joined = other->joined;
    group->flags = other->flags;
    VectorBase* const players = &group->players;
    if (players != &other->players) {
        if (S3RE_CALL(kPlayersBareResize, watcom::LobbyPlayerVector_BareResize)(players, nullptr, 0) != 0 && players->length > 0) {
            players->length = 0;
        }
        S3RE_CALL(0x0044e360, watcom::LobbyPlayerVector_Assign)(players, nullptr, &other->players);
    }
    if (&group->groups != &other->groups) {
        AssignVectorInline(
            &group->groups, &other->groups,
            [](VectorBase* v) { return S3RE_CALL(kGroupsBareResize, watcom::LobbyGroupVector_BareResize)(v, nullptr, 0); },
            [](VectorBase* to, const VectorBase* from) {
                S3RE_CALL(kGroupsCopy, watcom::LobbyGroupVector_CopyPart)(to, nullptr, from);
            });
    }
    if (&group->text_ids != &other->text_ids) {
        AssignVectorInline(
            &group->text_ids, &other->text_ids,
            [](VectorBase* v) {
                return S3RE_CALL(0x00429a00, watcom::PtrVector_Resize)(v, nullptr, 0);
            },
            [](VectorBase* to, const VectorBase* from) {
                S3RE_CALL(0x004732f0, watcom::VectorBaseCopy_4732f0)(to, nullptr, from);
            });
    }
    group->entry.address.Assign(&other->entry.address);
    CopyEntryFields(&group->entry, &other->entry);
    group->player_count = other->player_count;
    group->max_players = other->max_players;
    group->settings80 = other->settings80;
    group->user_data->Assign(other->user_data.get());
    for (int i = 0; i < 6; ++i) {
        group->server_numbers[i] = other->server_numbers[i];
    }
    if (&group->images != &other->images) {
        AssignVectorInline(
            &group->images, &other->images,
            [](VectorBase* v) { return S3RE_CALL(kImagesBareResize, watcom::LobbyImageVector_BareResize)(v, nullptr, 0); },
            [](VectorBase* to, const VectorBase* from) {
                S3RE_CALL(kImagesBaseCopy, watcom::LobbyImageVector_CopyPart)(to, nullptr, from);
            });
    }
}

// A string assigned from a local string(""): the local built, assigned
// from and freed (_Tidy(true) 0x401d20 if the assign throws).
void AssignFromEmptyLocal(String* target) {
    String local{};  // allocator: an uninitialized byte in the original (the local is freed)
    local.Tidy(0);
    const char* const empty = texts::kEmpty.c_str();
    local.AssignChars(empty, msvc6::detail::Length(empty));
    __try {
        target->AssignSubstr(&local, 0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            local.TidyFree();
        }
    }
    local.Tidy(1);
}

// A record's host name erased (0x407b10 (0, npos); _Tidy(true) 0x401d20 if
// that throws) and freed.
void DestroyHost(String* host) {
    __try {
        host->Erase(0, msvc6::detail::Npos());
    } __finally {
        if (AbnormalTermination()) {
            host->TidyFree();
        }
    }
    host->Tidy(1);
}

// The entry assigned from a default CGroupEntry (copied from a local
// CGroupInfo); the local entry destroyed inline.
void AssignDefaultEntry(Group* group, const GroupRecord* info) {
    GroupRecord entry;
    S3RE_CALL(kEntryCopy, Lobby_CGroupEntry_Copy)(&entry, nullptr, info);
    __try {
        group->entry.address.Assign(&entry.address);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kEntryDestroy, DestroyStringMember14_450ae0)(&entry, nullptr);
        }
    }
    CopyEntryFields(&group->entry, &entry);
    DestroyHost(&entry.address.host);
}

// The local CGroupInfo's +0x38..+0x47 are never written by its constructor
// (0x5e2d20 stops at +0x37): the original copies its own uninitialized frame
// bytes into the entry; ours zeroes them (docs/reimplementation_notes.md,
// "Uninitialized stack data in general").
void ResetEntry(Group* group) {
    GroupRecord info{};
    const GroupRecord* const built = info.ConstructInfo();
    __try {
        AssignDefaultEntry(group, built);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL(kGroupInfoDestroy, DestroyStringMember14_455170)(&info, nullptr);
        }
    }
    DestroyHost(&info.address.host);
}

// The +0x100 vector emptied inline; EAX of operator delete.
std::uint32_t FreeImages(watcom::ValueVector<lobby::ImageDescription>* images) {
    const std::int32_t kept = images->filled >= 0 ? 0 : images->filled;
    if (images->filled > 0) {
        for (std::int32_t i = 0; i < images->filled; ++i) {
            DestroyHost(&images->Elements()[i].name);
        }
    }
    const std::uint32_t eax = msvc6::GameOperatorDelete(images->Elements());
    images->filled = kept;
    images->data = 0;
    images->capacity = 0;
    images->length = 0;
    return eax;
}

}  // namespace

S3RE_HOOK(0x005db590, LobbyClient_CGroup_Assign, decltype(&LobbyClient_CGroup_Assign), Original_LobbyClient_CGroup_Assign,
          LobbyClient_CGroup_Assign);
S3RE_HOOK(0x005dadf0, LobbyClient_CGroup_Clear, decltype(&LobbyClient_CGroup_Clear), Original_LobbyClient_CGroup_Clear, LobbyClient_CGroup_Clear);

// Purpose: assignment of a lobby group record.
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_Assign(lobby::Group* self, void* /*edx*/, const s3re::game::lobby::Group* other) {
    if (self != other) {
        AssignGroup(self, other);
    }
    return self;
}

// Purpose: resets a lobby group record to an empty group (used by the
// constructor and when the lobby leaves or releases a group).
std::uint32_t __fastcall LobbyClient_CGroup_Clear(lobby::Group* self, void* /*edx*/) {
    auto* const group = self;
    group->id = 0;
    AssignFromEmptyLocal(&group->name);
    AssignFromEmptyLocal(&group->description);
    group->joined = 0;
    group->flags = 0;
    ResetEntry(group);
    group->player_count = 0;
    group->max_players = 0;
    group->settings80 = 0;
    S3RE_CALL(kPlayersBareResize, watcom::LobbyPlayerVector_BareResize)(&group->players, nullptr, 0);
    group->players.length = 0;
    S3RE_CALL(kGroupsBareResize, watcom::LobbyGroupVector_BareResize)(&group->groups, nullptr, 0);
    group->groups.length = 0;
    S3RE_CALL(kBlockFree, Lobby_FreeBlock_601250)(group->user_data.get(), nullptr);
    std::uint32_t six[6];
    S3RE_CALL(kZeroSixDwords, Lobby_ZeroSixDwords_5ec1e0)(six, nullptr);
    for (int i = 0; i < 6; ++i) {
        group->server_numbers[i] = six[i];
    }
    return FreeImages(&group->images);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyGroup: each function on a 0x400-byte world (random bytes): the
// group at +0x40; for ~CGroup its three strings built with random texts
// and counts (no buffer, unshared, shared, frozen); for RemovePlayer the
// +0x9c vector with the fake vtable (slot 3 logs, writes a random index,
// returns a random result) and 1..4 elements at +0x200 whose own fake
// vtable's slot 0 logs; for AssignVectorD4 both vectors with game-heap
// blocks (or none), the source at +0x300 or the member itself; for
// GetGroups the client at +0x180 with or without a session, the session's
// vector at +0x300; for GetName / GetText the strings as for ~CGroup and
// the result at +0x300 (or the group's own name / text); for the full and
// copy constructors the source group (or its strings and entry) at +0x200,
// the name sometimes the group's own; operator= likewise (or the group
// itself); Clear with the entry's host name built and the +0x100 vector's
// block on the game heap (elements' strings built). Every non-string callee is a logged stub (one call may
// throw, so the unwinding runs too); the string calls and operator
// new/delete are real. Compared: EAX (relative; not for the two without
// a result), whether it threw, the
// calls, the strings by contents, the copied blocks, the other bytes
// (heap pointers replaced by markers; the constructor's two allocator
// bytes left out).

namespace {

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
template <typename T>
T* AsPointer(std::uint32_t value) {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(value));
}
std::uint32_t Call1(std::uintptr_t fn, void* self, std::uint32_t a) {
    return reinterpret_cast<Group1Fn>(fn)(self, nullptr, a);
}
VectorBase* VectorAt(void* object, std::uint32_t offset) {
    return reinterpret_cast<VectorBase*>(static_cast<std::uint8_t*>(object) + offset);
}
String* StringAt(void* object, std::uint32_t offset) {
    return reinterpret_cast<String*>(static_cast<std::uint8_t*>(object) + offset);
}

constexpr std::uint32_t kWorldBytes = 0x400;
constexpr std::uint32_t kGroupAt = 0x40;
constexpr std::uint32_t kClientAt = 0x180;
constexpr std::uint32_t kElementsAt = 0x200;
constexpr std::uint32_t kSourceAt = 0x300;
constexpr std::uint32_t kStringOffsets[] = {offsetof(Group, name), offsetof(Group, description), kEntryHost};

enum : int {
    kConstructOp, kDestroyOp, kRemoveOp, kAssignOp, kGetGroupsOp, kGetNameOp, kGetTextOp, kFullOp, kCopyOp, kAssignGroupOp, kClearOp,
    kOps
};

struct StringSpec {
    bool none;
    std::uint32_t length;
    std::uint8_t count;
    char text[8];
};

StringSpec RandomSpec(test::Rng& rng) {
    StringSpec spec{};
    spec.none = rng.Chance(1, 6);
    spec.length = rng.Below(6);
    static constexpr std::uint8_t kCounts[] = {0, 0, 0, 1, 2, 0xfd, 0xfe, 0xff};
    spec.count = kCounts[rng.Below(sizeof(kCounts))];
    for (std::uint32_t k = 0; k < spec.length; ++k) {
        spec.text[k] = "ab%\xe4"[rng.Below(4)];
    }
    return spec;
}

void Build(String* s, const StringSpec& spec) {
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
    if (spec.none) {
        return;
    }
    auto* const block = static_cast<char*>(msvc6::GameOperatorNew(spec.length + 2));
    block[0] = static_cast<char>(spec.count);
    std::memcpy(block + 1, spec.text, spec.length);
    block[1 + spec.length] = 0;
    s->ptr = block + 1;
    s->len = spec.length;
    s->res = spec.length;
}

void Contents(const String& s, std::vector<std::uint32_t>* out) {
    out->insert(out->end(), {s.ptr != nullptr ? 1u : 0u, s.len, s.res});
    if (s.ptr != nullptr) {
        out->push_back(static_cast<std::uint8_t>(s.ptr[-1]));
        for (std::uint32_t i = 0; i <= s.len && i < 64; ++i) {
            out->push_back(static_cast<std::uint8_t>(s.ptr[i]));
        }
    }
}

struct Case {
    StringSpec specs[3];
    std::uint32_t throwAt;
    std::uint32_t index;
    std::uint32_t found;
    std::uint32_t arg;
    std::uint32_t ids[2][6];
    std::uint32_t idCapacity[2];
    bool selfAssign;
    bool session;
};

Case g_case;
std::uint32_t g_callIndex = 0;
std::uint8_t* g_world = nullptr;
std::vector<test::StubCall>* g_log = nullptr;

std::uint32_t Place(std::uint32_t address) {
    return address - Word(g_world) < kWorldBytes ? address - Word(g_world) : 0xF0000000u;
}

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

void Tick() {
    if (++g_callIndex == g_case.throwAt) {
        static std::uintptr_t vtable[1] = {};
        static std::uintptr_t object[2] = {};
        vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
        object[0] = reinterpret_cast<std::uintptr_t>(vtable);
        void* thrown = object;
        msvc6::ThrowObject(&thrown, throw_info::kCHResultPointer);
    }
}

std::uint32_t __fastcall FakeFind(void* self, void*, std::uint32_t elem, std::uint32_t mode, std::int32_t* index) {
    g_log->push_back({0xF3, Place(Word(self)), {Place(elem), mode, Place(Word(index)), static_cast<std::uint32_t>(*index)}});
    Tick();
    *index = static_cast<std::int32_t>(g_case.index);
    return g_case.found;
}

std::uint32_t __fastcall FakeElementDestroy(void* self, void*, std::uint32_t flag) {
    g_log->push_back({0xF0, Place(Word(self)), {flag}});
    Tick();
    return 0;
}

std::uintptr_t g_vectorVtable[4] = {};
std::uintptr_t g_elementVtable[1] = {};

struct Run {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> contents;
    std::vector<std::uint8_t> world;
};

void* g_fn = nullptr;

bool CallGuarded(int op, std::uint8_t* base, std::uint32_t* eax) {
    __try {
        switch (op) {
        case kGetNameOp:
        case kGetTextOp:
        case kRemoveOp:
        case kAssignOp:
            *eax = reinterpret_cast<Group1Fn>(g_fn)(base + kGroupAt, nullptr, g_case.arg);
            break;
        case kGetGroupsOp:
            *eax = reinterpret_cast<Group1Fn>(g_fn)(base + kClientAt, nullptr, Word(base + kGroupAt));
            break;
        case kFullOp:
            *eax = Word(reinterpret_cast<GroupFullFn>(g_fn)(reinterpret_cast<s3re::game::lobby::Group*>(base + kGroupAt), nullptr, g_case.ids[0][0], g_case.ids[0][1],
                                                       reinterpret_cast<String*>(
                                                           g_case.selfAssign ? base + kGroupAt + 8 : base + kElementsAt + 8),
                                                       reinterpret_cast<String*>(base + kElementsAt + 0x18), g_case.ids[0][2],
                                                       reinterpret_cast<lobby::GroupRecord*>(base + kElementsAt + 0x30), test::AnyPointer(g_case.ids[0][3]),
                                                       g_case.ids[0][4]));
            break;
        case kCopyOp:
            *eax = reinterpret_cast<Group1Fn>(g_fn)(base + kGroupAt, nullptr, Word(base + kElementsAt));
            break;
        case kAssignGroupOp:
            *eax = reinterpret_cast<Group1Fn>(g_fn)(base + kGroupAt, nullptr,
                                                    Word(g_case.selfAssign ? base + kGroupAt : base + kElementsAt));
            break;
        default:
            *eax = reinterpret_cast<Group0Fn>(g_fn)(reinterpret_cast<s3re::game::lobby::Group*>(base + kGroupAt), nullptr);
            break;
        }
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

VectorBase* HeapVector(std::uint8_t* base, std::uint32_t at, int which) {
    auto* const vector = reinterpret_cast<VectorBase*>(base + at);
    vector->data = 0;
    if (g_case.idCapacity[which] != 0) {
        auto* const block = static_cast<std::uint32_t*>(msvc6::GameOperatorNew(4 * g_case.idCapacity[which]));
        std::memcpy(block, g_case.ids[which], 4 * g_case.idCapacity[which]);
        vector->data = block;
    }
    return vector;
}

// The heap block of a vector (heap: its data came from operator new): its
// contents, then a marker in place of the pointer (freed).
void TakeBlock(VectorBase* vector, bool heap, std::int32_t elements, std::vector<std::uint32_t>* out) {
    if (!heap || vector->data == 0) {
        out->push_back(Place(reinterpret_cast<std::uintptr_t>(vector->data)));
        return;
    }
    out->push_back(0xB10C);
    const auto* const block = static_cast<const std::uint32_t*>(vector->data);
    for (std::int32_t i = 0; i < elements; ++i) {
        out->push_back(block[i]);
    }
    msvc6::GameOperatorDelete(vector->data);
    vector->data = reinterpret_cast<void*>(0xB10C);
}

Run RunOne(void* fn, int op, const std::vector<std::uint8_t>& start) {
    Run run;
    static std::vector<std::uint8_t> scratch;
    scratch = start;
    std::uint8_t* const base = scratch.data();
    g_world = base;
    g_log = &run.calls;
    g_callIndex = 0;
    g_fn = fn;
    g_vectorVtable[3] = reinterpret_cast<std::uintptr_t>(&FakeFind);
    g_elementVtable[0] = reinterpret_cast<std::uintptr_t>(&FakeElementDestroy);
    auto* const group = reinterpret_cast<Group*>(base + kGroupAt);
    if (op == kDestroyOp || op == kGetNameOp || op == kGetTextOp) {
        for (int k = 0; k < 3; ++k) {
            Build(StringAt(group, kStringOffsets[k]), g_case.specs[k]);
        }
        // The result: a fresh string, or the group's own name or text.
        String* const result = reinterpret_cast<String*>(base + kSourceAt);
        Build(result, g_case.specs[0]);
        result->ptr = nullptr;
        g_case.arg = g_case.selfAssign ? Word(StringAt(group, g_case.session ? kStringOffsets[0] : kStringOffsets[1]))
                                       : Word(result);
    } else if (op == kAssignGroupOp || op == kClearOp) {
        for (int k = 0; k < 3; ++k) {
            Build(StringAt(group, kStringOffsets[k]), g_case.specs[k]);
        }
        Build(StringAt(base + kElementsAt, kStringOffsets[0]), g_case.specs[2]);
        Build(StringAt(base + kElementsAt, kStringOffsets[1]), g_case.specs[1]);
        // Clear: the +0x100 vector's block with elements whose strings are built.
        VectorBase* const images = VectorAt(group, offsetof(Group, images));
        images->data = 0;
        if (op == kClearOp && g_case.idCapacity[0] != 0) {
            auto* const block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(kImageBytes * 6));
            std::memset(block, 0x5a, kImageBytes * 6);
            for (std::int32_t i = 0; i < images->filled && i < 6; ++i) {
                Build(reinterpret_cast<String*>(block + i * kImageBytes + kImageText), g_case.specs[i % 3]);
            }
            images->data = block;
        }
    } else if (op == kFullOp || op == kCopyOp) {
        Build(StringAt(group, kStringOffsets[0]), g_case.specs[0]);  // read only when aliased
        Build(StringAt(base + kElementsAt, kStringOffsets[0]), g_case.specs[1]);
        Build(StringAt(base + kElementsAt, kStringOffsets[1]), g_case.specs[2]);
    } else if (op == kRemoveOp) {
        auto* const players = &group->players;
        players->vtable = Word(g_vectorVtable);
        players->data = base + kElementsAt;
        for (std::uint32_t i = 0; i < 4; ++i) {
            *reinterpret_cast<std::uint32_t*>(base + kElementsAt + i * kPlayerBytes) = Word(g_elementVtable);
        }
        g_case.arg = Word(base + kSourceAt);
    } else if (op == kAssignOp) {
        HeapVector(base, kGroupAt + offsetof(Group, text_ids), 0);
        HeapVector(base, kSourceAt, 1);
        g_case.arg = Word(g_case.selfAssign ? base + kGroupAt + offsetof(Group, text_ids) : base + kSourceAt);
    } else if (op == kGetGroupsOp) {
        reinterpret_cast<lobby::LobbyClient*>(base + kClientAt)->session =
            reinterpret_cast<lobby::LobbySession*>(g_case.session ? Word(base + 0x3f0) : 0);
    }
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(base));
        using A = const std::uint32_t*;
        const auto plain = [](CGameData*, std::uint32_t, A) {
            Tick();
            return (g_callIndex & 1) != 0 ? 0x5000u + g_callIndex : 0u;
        };
        stubs.Install<0, kEntryConstruct>(plain);
        stubs.Install<0, kEntryDestroy>(plain);
        if (op != kClearOp) {
            stubs.Install<0, kZeroSixDwords>(plain);  // Clear reads the record it zeroes
            stubs.Install<1, kAddressAssign>(plain);  // Clear passes a local
        }
        stubs.Install<1, kPlayersBareResize>(plain);
        stubs.Install<1, kIdsBareResize>(plain);
        stubs.Install<1, kIdsBaseCopy>(plain);
        stubs.Install<1, kBlockAssign>(plain);
        stubs.Install<0, kBlockFree>(plain);
        stubs.Install<1, kImagesBareResize>(plain);
        stubs.Install<1, kImagesBaseCopy>(plain);
        stubs.Install<1, kPlayersBare>(plain);
        stubs.Install<0, kPlayersDestroy>(plain);
        stubs.Install<0, kPlayersBareDestroy>(plain);
        stubs.Install<1, kGroupsBare>(plain);
        stubs.Install<0, kGroupsDestroy>(plain);
        stubs.Install<0, kGroupsBareDestroy>(plain);
        stubs.Install<1, kGroupsBareResize>(plain);
        stubs.Install<1, kGroupsCopy>(plain);
        stubs.Install<0, kGroupsResultDestroy>(plain);
        stubs.Install<0, kGroupsBareResultDestroy>(plain);
        stubs.Install<1, kIdsBare>(plain);
        stubs.Install<0, kIdsDestroy>(plain);
        stubs.Install<0, kIdsBareDestroy>(plain);
        stubs.Install<0, kBlockConstruct>(plain);
        stubs.Install<0, kBlockDestroy>(plain);
        stubs.Install<1, kImagesBare>(plain);
        stubs.Install<0, kImagesDestroy>(plain);
        stubs.Install<0, kImagesBareDestroy>(plain);
        stubs.Install<0, kGroupInit>(plain);
        stubs.Install<1, kPlayerAssign>(plain);
        stubs.Install<1, kAddressCopy>(plain);
        stubs.Install<2, kPlayersVector>(plain);
        stubs.Install<1, kPlayersAssign>(plain);
        stubs.Install<0, kPlayersBareDestroyCopy>(plain);
        stubs.Install<2, kGroupsVector>(plain);
        stubs.Install<1, kGroupsAssign>(plain);
        stubs.Install<2, kIdsVector>(plain);
        stubs.Install<1, kIdsAssign>(plain);
        stubs.Install<0, kIdsBareDestroyCopy>(plain);
        stubs.Install<1, kBlockCopy>(plain);
        stubs.Install<2, kBlockAppend>(plain);
        stubs.Install<2, kImagesVector>(plain);
        stubs.Install<1, kImagesAssign>(plain);
        stubs.Install<0, kImagesBareDestroyCopy>(plain);
        stubs.Install<0, kSessionGroups>([](CGameData*, std::uint32_t, A) {
            Tick();
            return Word(g_world + kSourceAt);
        });
        run.threw = CallGuarded(op, base, &run.eax);
        std::vector<test::StubCall> stubbed = stubs.Take();
        run.calls.insert(run.calls.end(), stubbed.begin(), stubbed.end());
    }
    for (auto& call : run.calls) {
        for (auto& arg : call.args) {
            arg = Place(arg) == 0xF0000000u ? arg : Place(arg);
        }
    }
    if (op == kFullOp || op == kCopyOp || op == kAssignGroupOp || op == kClearOp) {
        for (std::uint32_t at : {kGroupAt + 8, kGroupAt + 0x18, kGroupAt + kEntryHost, kElementsAt + 8,
                                 kElementsAt + 0x18}) {
            if (at == kGroupAt + kEntryHost && (op == kFullOp || op == kCopyOp)) {
                continue;  // not built (the address copy is a stub)
            }
            String* const s = reinterpret_cast<String*>(base + at);
            Contents(*s, &run.contents);
            run.contents.push_back(s->allocator);
            s->ptr = nullptr;  // leaked: a few bytes per case
        }
    } else if (op == kDestroyOp || op == kGetNameOp || op == kGetTextOp) {
        for (std::uint32_t offset : kStringOffsets) {
            String* const s = StringAt(group, offset);
            Contents(*s, &run.contents);
            s->ptr = nullptr;  // leaked: a few bytes per case
        }
        if (op == kGetNameOp || op == kGetTextOp) {
            String* const result = reinterpret_cast<String*>(base + kSourceAt);
            Contents(*result, &run.contents);
            run.contents.push_back(result->allocator);
            result->ptr = nullptr;
        }
    } else if (op == kConstructOp) {
        group->name.allocator = 0;  // an uninitialized byte in the original
        group->description.allocator = 0;
    } else if (op == kAssignOp) {
        auto* const ids = VectorAt(group, offsetof(Group, text_ids));
        TakeBlock(ids, true, ids->filled, &run.contents);
        TakeBlock(reinterpret_cast<VectorBase*>(base + kSourceAt), true, 0, &run.contents);
    } else if (op == kGetGroupsOp) {
        TakeBlock(reinterpret_cast<VectorBase*>(base + kGroupAt), !g_case.session, 0, &run.contents);
    }
    if (op == kClearOp) {
        std::memset(base + kGroupAt + kEntrySinZero, 0, 8);  // uninitialized in the original (see Clear)
        std::memset(&group->entry.build, 0, sizeof(group->entry.build));  // the same
        TakeBlock(VectorAt(group, offsetof(Group, images)), true, 0, &run.contents);  // left after a throw
    }
    run.eax = Place(run.eax) == 0xF0000000u ? run.eax : Place(run.eax);
    if (op == kDestroyOp || op == kClearOp) {
        run.eax = (run.eax & 0xff) | (run.eax != 0 ? 0x100 : 0);  // a heap pointer's low byte, or delete's
    }
    run.world = scratch;
    return run;
}

struct Op {
    const char* name;
    void* original;
    void* ours;
};

void Compare(test::Context& ctx, const Op* ops, int cases, int onlyOp = -1) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        const int drawn = static_cast<int>(rng.Below(kOps));
        const int op = onlyOp >= 0 ? onlyOp : drawn;
        for (auto& spec : g_case.specs) {
            spec = RandomSpec(rng);
        }
        g_case.throwAt = rng.Chance(1, 3) ? 1 + rng.Below(12) : 0;
        g_case.index = rng.Below(4);
        g_case.found = rng.Chance(1, 4) ? 0 : rng.Next32() | 1;
        for (int k = 0; k < 2; ++k) {
            g_case.idCapacity[k] = rng.Chance(1, 4) ? 0 : 1 + rng.Below(6);
            for (auto& id : g_case.ids[k]) {
                id = rng.Next32();
            }
        }
        g_case.selfAssign = rng.Chance(1, 8);
        if (rng.Chance(1, 2)) {
            g_case.ids[0][2] ^= kFlagAppendBlock;
        }
        g_case.session = rng.Chance(1, 2);
        auto* const group = reinterpret_cast<Group*>(start.data() + kGroupAt);
        if (op == kClearOp) {
            group->images.filled =
                rng.Chance(1, 5) ? -static_cast<std::int32_t>(rng.Below(3)) : static_cast<std::int32_t>(rng.Below(4));
        }
        if (op == kRemoveOp) {
            group->players.length = rng.Chance(1, 5) ? 0 : 1 + rng.Below(4);
        } else if (op == kAssignOp) {
            for (int k = 0; k < 2; ++k) {
                auto* const v = k == 0 ? VectorAt(group, offsetof(Group, text_ids))
                                       : reinterpret_cast<VectorBase*>(start.data() + kSourceAt);
                v->capacity = g_case.idCapacity[k];
                v->filled = static_cast<std::int32_t>(rng.Chance(1, 6) ? -static_cast<std::int32_t>(rng.Below(3))
                                                                       : rng.Below(g_case.idCapacity[k] + 1));
                v->length = rng.Chance(1, 6) ? 0 : rng.Below(7);
            }
        }
        const Run a = RunOne(ops[op].original, op, start);
        const Run b = RunOne(ops[op].ours, op, start);
        bool same = S3RE_EXPECT_EQ(a.threw, b.threw);
        if (!a.threw && op != kRemoveOp && op != kAssignOp) {  // those two leave no result
            same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        }
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT(a.contents == b.contents);
        same &= S3RE_EXPECT(a.world == b.world);
        if (!same) {
            for (std::size_t i = 0; i < a.world.size(); ++i) {
                if (a.world[i] != b.world[i]) {
                    ctx.Fail(__FILE__, __LINE__, "    world +%zx %02x %02x", i, a.world[i], b.world[i]);
                    break;
                }
            }
            ctx.Fail(__FILE__, __LINE__, "  %s case %d (throw at %u, %zu / %zu calls)", ops[op].name, n,
                     static_cast<unsigned>(g_case.throwAt), a.calls.size(), b.calls.size());
            return;
        }
    }
}

#define S3RE_OP(fn) {#fn, reinterpret_cast<void*>(Original_##fn), reinterpret_cast<void*>(&fn)}

// Wrong: the elements moved up to the last one (one assignment too many).
std::uint32_t __fastcall WrongRemove(lobby::Group* self, void* /*edx*/, std::uint32_t player) {
    auto* const players = &self->players;
    std::int32_t index = 0;
    if (players->length == 0) {
        return 0;
    }
    if (players->Find(reinterpret_cast<const void*>(player), kFindModeIndex, &index) == 0) {
        return 0;
    }
    for (std::int32_t i = index; i < static_cast<std::int32_t>(players->length); ++i) {
        lobby::Player* const to = players->Elements() + i;
        to->Assign(to + 1);
    }
    framework::DestructorOf(players->Elements() + (players->length - 1)).DeletingDestructor(0);
    players->length -= 1;
    players->filled -= 1;
    return 0;
}

}  // namespace

S3RE_TEST(LobbyGroup_MatchOriginal) {
    const Op ops[kOps] = {S3RE_OP(LobbyClient_CGroup_Construct), S3RE_OP(LobbyClient_CGroup_Destroy),
                          S3RE_OP(LobbyClient_CGroup_RemovePlayer), S3RE_OP(LobbyClient_CGroup_AssignTextIds),
                          S3RE_OP(LobbyClient_CLobbyClient_GetGroups), S3RE_OP(LobbyClient_CGroup_GetName),
                          S3RE_OP(LobbyClient_CGroup_GetText), S3RE_OP(LobbyClient_CGroup_ConstructFull),
                          S3RE_OP(LobbyClient_CGroup_Copy), S3RE_OP(LobbyClient_CGroup_Assign),
                          S3RE_OP(LobbyClient_CGroup_Clear)};
    Compare(ctx, ops, 5000);
}

S3RE_TEST(LobbyGroup_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Op ops[kOps] = {};
    ops[kRemoveOp] = {"WrongRemove", reinterpret_cast<void*>(Original_LobbyClient_CGroup_RemovePlayer),
                      reinterpret_cast<void*>(&WrongRemove)};
    Compare(probe, ops, 400, kRemoveOp);
    S3RE_EXPECT(probe.failures() > 0);
}

#undef S3RE_OP
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

namespace s3re::game {

// For the emulator's self-test (tools/emutest/specs/self_test.py): the
// constructor with a wrong name length (+0x10, near the ignored allocator
// byte +0x08).
lobby::Group* __fastcall WrongGroupConstruct(lobby::Group* self, void* edx) {
    lobby::Group* const eax = LobbyClient_CGroup_Construct(self, edx);
    self->name.len = 1;
    return eax;
}

// The reset with a wrong address byte (+0x38, near the ignored sin_zero
// +0x3c..+0x43).
std::uint32_t __fastcall WrongGroupClear(lobby::Group* self, void* edx) {
    const std::uint32_t eax = LobbyClient_CGroup_Clear(self, edx);
    reinterpret_cast<std::uint8_t*>(self)[0x38] ^= 1;
    return eax;
}

}  // namespace s3re::game
