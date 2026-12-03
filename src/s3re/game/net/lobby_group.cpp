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
// AssignVectorD4 (0x005dbe30, was Lobby_sub_5dbe30) (const vector* other)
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

#include "game/net/lobby_client_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using lobby::Group;
using msvc6::String;
using watcom::VectorBase;

using Group0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Group1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

std::uint32_t __fastcall LobbyClient_CGroup_Construct(void* self, void* edx);
std::uint32_t __fastcall LobbyClient_CGroup_Destroy(void* self, void* edx);
std::uint32_t __fastcall LobbyClient_CGroup_RemovePlayer(void* self, void* edx, std::uint32_t player);
std::uint32_t __fastcall LobbyClient_CGroup_AssignVectorD4(void* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall LobbyClient_CLobbyClient_GetGroups(void* self, void* edx, std::uint32_t result);
std::uint32_t __fastcall LobbyClient_CGroup_GetName(void* self, void* edx, std::uint32_t result);
std::uint32_t __fastcall LobbyClient_CGroup_ConstructFull(void* self, void* edx, std::uint32_t id, std::uint32_t unk28,
                                                         std::uint32_t name, std::uint32_t text, std::uint32_t unk2c,
                                                         std::uint32_t entry, std::uint32_t data, std::uint32_t size);
std::uint32_t __fastcall LobbyClient_CGroup_Copy(void* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall LobbyClient_CGroup_GetText(void* self, void* edx, std::uint32_t result);

namespace {

constexpr std::uintptr_t kTidy = 0x00402170;            // std::string::_Tidy(built)
constexpr std::uintptr_t kTidyFree = 0x00401d20;        // std::string::_Tidy(true), out of line
constexpr std::uintptr_t kStringDestroy = 0x00401b60;   // std::string::~string
constexpr std::uintptr_t kStringErase = 0x00407b10;     // std::string::erase(pos, n)
constexpr std::uintptr_t kEntryConstruct = 0x005e3aa0;  // Lobby::CGroupEntry::CGroupEntry
constexpr std::uintptr_t kEntryDestroy = 0x00450ae0;    // its host name's destructor (+0x14)
constexpr std::uintptr_t kZeroSixDwords = 0x005ec1e0;   // the +0x84 record's constructor
constexpr std::uintptr_t kPlayersBare = 0x005de330;     // WCBareVectorBase<CPlayer>(capacity)
constexpr std::uintptr_t kPlayersDestroy = 0x0044c4e0;  // ~WCValSortedVector<CPlayer>
constexpr std::uintptr_t kPlayersBareDestroy = 0x005de3b0;  // ~WCBareVectorBase<CPlayer>
constexpr std::uintptr_t kGroupsBare = 0x004586f0;      // WCBareVectorBase<CGroup>(capacity)
constexpr std::uintptr_t kGroupsDestroy = 0x0044c580;   // ~WCValSortedVector<CGroup>
constexpr std::uintptr_t kGroupsBareDestroy = 0x00458770;  // ~WCBareVectorBase<CGroup>
constexpr std::uintptr_t kGroupsBareResize = 0x0044d4e0;   // WCValVector<CGroup>::bare_resize
constexpr std::uintptr_t kGroupsCopy = 0x0044e5b0;      // WCValVector<CGroup>::base_construct(const&)
constexpr std::uintptr_t kGroupsResultDestroy = 0x00458980;  // GetGroups' unwind, state 0
constexpr std::uintptr_t kGroupsBareResultDestroy = 0x00423a10;  // GetGroups' unwind, state 1
constexpr std::uintptr_t kIdsBare = 0x005de130;         // WCBareVectorBase<unsigned int>(capacity)
constexpr std::uintptr_t kIdsDestroy = 0x00457a10;      // ~WCValSortedVector<unsigned int>
constexpr std::uintptr_t kIdsBareDestroy = 0x00458590;  // ~WCBareVectorBase<unsigned int>
constexpr std::uintptr_t kBlockConstruct = 0x00600e00;  // Lobby::CMemoryBlock::CMemoryBlock
constexpr std::uintptr_t kBlockDestroy = 0x00600e70;    // Lobby::CMemoryBlock::~CMemoryBlock
constexpr std::uintptr_t kImagesBare = 0x005de570;      // WCBareVectorBase<CImageDescription>(capacity)
constexpr std::uintptr_t kImagesDestroy = 0x005dd760;   // ~WCValOrderedVector<CImageDescription>
constexpr std::uintptr_t kImagesBareDestroy = 0x005de5e0;  // ~WCBareVectorBase<CImageDescription>
constexpr std::uintptr_t kGroupInit = 0x005dadf0;       // the constructor's last call (Lobby_sub_5dadf0)
constexpr std::uintptr_t kPlayerAssign = 0x005da500;    // LobbyClient::CPlayer::operator=
constexpr std::uintptr_t kSessionGroups = 0x005c6150;   // CLobbySession::GetMember11c (its group vector)
constexpr std::uintptr_t kAssignSubstr = 0x00401d60;    // std::string::assign(x, pos, n)
constexpr std::uintptr_t kAddressCopy = 0x005ecd50;     // Lobby::CSocketAddress(const CSocketAddress&)
constexpr std::uintptr_t kPlayersVector = 0x005dde80;   // WCVectorBase<CPlayer>(capacity, grow)
constexpr std::uintptr_t kPlayersAssign = 0x0044e360;   // WCValVector<CPlayer>::assign
constexpr std::uintptr_t kPlayersBareDestroyCopy = 0x005de450;  // ~WCBareVectorBase<CPlayer> (copy's unwind)
constexpr std::uintptr_t kGroupsVector = 0x00458500;    // WCVectorBase<CGroup>(capacity, grow)
constexpr std::uintptr_t kGroupsAssign = 0x0044e3c0;    // WCValVector<CGroup>::assign
constexpr std::uintptr_t kIdsVector = 0x0044ce10;       // WCVectorBase<unsigned int>(capacity, grow)
constexpr std::uintptr_t kIdsAssign = 0x00463ab0;       // the dword vector's assign
constexpr std::uintptr_t kIdsBareDestroyCopy = 0x005de2d0;  // ~WCBareVectorBase<unsigned int> (copy's unwind)
constexpr std::uintptr_t kBlockCopy = 0x00600e40;       // Lobby::CMemoryBlock(const CMemoryBlock&)
constexpr std::uintptr_t kBlockAppend = 0x006011c0;     // Lobby::CMemoryBlock::AppendBytes(data, size)
constexpr std::uintptr_t kImagesVector = 0x005ddf10;    // WCVectorBase<CImageDescription>(capacity, grow)
constexpr std::uintptr_t kImagesAssign = 0x005de930;    // WCValVector<CImageDescription>::operator=
constexpr std::uintptr_t kImagesBareDestroyCopy = 0x005de9d0;  // ~WCBareVectorBase<CImageDescription> (copy's unwind)
constexpr std::uint32_t kEntryDwordsFrom = 0x24;  // the entry's dwords copied one by one (+0x24..+0x44)
constexpr std::uint32_t kEntryDwords = 9;
constexpr std::uint32_t kEntryAt = 0x30;
constexpr std::uint32_t kFlagAppendBlock = 0x40000;  // unk2c: the full constructor fills the memory block (a flag; raw-ok)

constexpr std::uint32_t kVectorCapacity = 10;
constexpr std::uint32_t kVectorGrow = 5;
constexpr std::uint32_t kPlayerBytes = 0x54;
constexpr std::uint32_t kGroupBytes = sizeof(Group);
constexpr std::uint32_t kEntryHost = 0x44;  // the entry record's host name (+0x30 + 0x14)
constexpr int kSlotFindWithIndex = 3;       // base_find_with_index(elem, mode, int* index)
constexpr std::uint32_t kFindModeIndex = 1;

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
template <typename T>
T* AsPointer(std::uint32_t value) {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(value));
}

std::uint32_t Call0(std::uintptr_t fn, void* self) { return reinterpret_cast<Group0Fn>(fn)(self, nullptr); }
std::uint32_t Call1(std::uintptr_t fn, void* self, std::uint32_t a) {
    return reinterpret_cast<Group1Fn>(fn)(self, nullptr, a);
}
std::uint32_t Call2(std::uintptr_t fn, void* self, std::uint32_t a, std::uint32_t b) {
    using Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
    return reinterpret_cast<Fn>(fn)(self, nullptr, a, b);
}

VectorBase* VectorAt(void* object, std::uint32_t offset) {
    return reinterpret_cast<VectorBase*>(static_cast<std::uint8_t*>(object) + offset);
}
String* StringAt(void* object, std::uint32_t offset) {
    return reinterpret_cast<String*>(static_cast<std::uint8_t*>(object) + offset);
}

// An unwind table: per state, a destructor on a member and the state
// before it.
struct UnwindAction {
    std::uint32_t offset;
    std::uintptr_t destroy;
    std::int32_t previous;
};

void Unwind(void* object, const UnwindAction* table, std::int32_t state) {
    while (state >= 0) {
        Call0(table[state].destroy, static_cast<std::uint8_t*>(object) + table[state].offset);
        state = table[state].previous;
    }
}

// CGroup's unwind states (the constructor's 0x64b667 is 0..7, the
// destructor's 0x64b80f all of them).
constexpr UnwindAction kUnwind[] = {
    {offsetof(Group, name), kStringDestroy, -1},   // 0
    {offsetof(Group, text18), kStringDestroy, 0},  // 1
    {offsetof(Group, record30), kEntryDestroy, 1}, // 2
    {offsetof(Group, vector9c), kPlayersDestroy, 2},  // 3
    {offsetof(Group, vectorB8), kGroupsDestroy, 3},   // 4
    {offsetof(Group, vectorD4), kIdsDestroy, 4},      // 5
    {offsetof(Group, blockF0), kBlockDestroy, 5},     // 6
    {offsetof(Group, vector100), kImagesDestroy, 6},  // 7
    {kEntryHost, kTidyFree, 1},                       // 8
    {offsetof(Group, text18), kTidyFree, 0},          // 9
    {offsetof(Group, name), kTidyFree, -1},           // 10
};

// The copy constructor's unwind states (0x64b779).
constexpr UnwindAction kCopyUnwind[] = {
    {offsetof(Group, name), kStringDestroy, -1},                 // 0
    {offsetof(Group, text18), kStringDestroy, 0},                // 1
    {offsetof(Group, record30), kEntryDestroy, 1},               // 2
    {offsetof(Group, vector9c), kPlayersBareDestroyCopy, 2},     // 3
    {offsetof(Group, vector9c), kPlayersDestroy, 2},             // 4
    {offsetof(Group, vectorB8), kGroupsResultDestroy, 4},   // 5
    {offsetof(Group, vectorB8), kGroupsDestroy, 4},              // 6
    {offsetof(Group, vectorD4), kIdsBareDestroyCopy, 6},         // 7
    {offsetof(Group, vectorD4), kIdsDestroy, 6},                 // 8
    {offsetof(Group, blockF0), kBlockDestroy, 8},                // 9
    {offsetof(Group, vector100), kImagesBareDestroyCopy, 9},     // 10
};

// A vector member's bare base (capacity 10), then length, grow and its
// vtable.
void BuildVector(Group* group, std::uint32_t offset, std::uintptr_t bareConstruct, std::uint32_t vtable) {
    VectorBase* const vector = VectorAt(group, offset);
    Call1(bareConstruct, vector, kVectorCapacity);
    vector->length = 0;
    vector->grow = kVectorGrow;
    vector->vtable = vtable;
}

void BuildGroup(Group* group, volatile std::int32_t* state) {
    group->id = 0;
    group->name.allocator = 0;  // an uninitialized byte in the original
    Call1(kTidy, &group->name, 0);
    *state = 0;
    group->text18.allocator = 0;
    Call1(kTidy, &group->text18, 0);
    *state = 1;
    group->unk28 = 0;
    group->unk2c = 0;
    Call0(kEntryConstruct, group->record30);
    *state = 2;
    Call0(kZeroSixDwords, group->block84);
    BuildVector(group, offsetof(Group, vector9c), kPlayersBare, vtables::kWCValSortedVector_LobbyPlayer);
    *state = 3;
    BuildVector(group, offsetof(Group, vectorB8), kGroupsBare, vtables::kWCValSortedVector_CGroup);
    *state = 4;
    BuildVector(group, offsetof(Group, vectorD4), kIdsBare, vtables::kWCValSortedVector_uint);
    *state = 5;
    Call0(kBlockConstruct, group->blockF0);
    *state = 6;
    BuildVector(group, offsetof(Group, vector100), kImagesBare, vtables::kWCValOrderedVector_CImageDescription);
    *state = 7;
    group->vtable = vtables::kLobbyClientCGroup;
    Call0(kGroupInit, group);
}

// ~CGroup's body; EAX of the name's inlined _Tidy(true).
std::uint32_t DestroyGroup(Group* group, volatile std::int32_t* state) {
    group->vtable = vtables::kLobbyClientCGroup;
    *state = 7;
    Call1(kGroupsBareResize, group->vectorB8, 0);
    VectorAt(group, offsetof(Group, vectorB8))->length = 0;
    *state = 6;
    VectorAt(group, offsetof(Group, vector100))->vtable = vtables::kWCVectorBase_CImageDescription;
    Call0(kImagesBareDestroy, group->vector100);
    *state = 5;
    Call0(kBlockDestroy, group->blockF0);
    *state = 4;
    VectorAt(group, offsetof(Group, vectorD4))->vtable = vtables::kWCVectorBase_uint;
    Call0(kIdsBareDestroy, group->vectorD4);
    *state = 3;
    VectorAt(group, offsetof(Group, vectorB8))->vtable = vtables::kWCVectorBase_CGroup;
    Call0(kGroupsBareDestroy, group->vectorB8);
    *state = 2;
    reinterpret_cast<VectorBase*>(group->vector9c)->vtable = vtables::kWCVectorBase_LobbyPlayer;
    Call0(kPlayersBareDestroy, group->vector9c);
    // The entry record's host name.
    String* const host = StringAt(group, kEntryHost);
    *state = 8;
    Call2(kStringErase, host, 0, msvc6::detail::Npos());
    *state = 1;
    Call1(kTidy, host, 1);
    // The text.
    *state = 9;
    msvc6::String_Split(&group->text18, nullptr);
    msvc6::detail::Erase(&group->text18, 0, msvc6::detail::Npos());
    *state = 0;
    Call1(kTidy, &group->text18, 1);
    // The name.
    *state = 10;
    Call2(kStringErase, &group->name, 0, msvc6::detail::Npos());
    return msvc6::detail::TidyFreeReturningEax(&group->name);
}

}  // namespace

S3RE_HOOK(0x005da750, LobbyClient_CGroup_Construct, Group0Fn, Original_LobbyClient_CGroup_Construct,
          LobbyClient_CGroup_Construct);
S3RE_HOOK(0x005dac50, LobbyClient_CGroup_Destroy, Group0Fn, Original_LobbyClient_CGroup_Destroy,
          LobbyClient_CGroup_Destroy);
S3RE_HOOK(0x005db7e0, LobbyClient_CGroup_RemovePlayer, Group1Fn, Original_LobbyClient_CGroup_RemovePlayer,
          LobbyClient_CGroup_RemovePlayer);
S3RE_HOOK(0x005dbe30, LobbyClient_CGroup_AssignVectorD4, Group1Fn, Original_LobbyClient_CGroup_AssignVectorD4,
          LobbyClient_CGroup_AssignVectorD4);
S3RE_HOOK(0x005dd3d0, LobbyClient_CLobbyClient_GetGroups, Group1Fn, Original_LobbyClient_CLobbyClient_GetGroups,
          LobbyClient_CLobbyClient_GetGroups);

// Purpose: builds an empty lobby group record (a chat room or game group
// in the lobby).
std::uint32_t __fastcall LobbyClient_CGroup_Construct(void* self, void* /*edx*/) {
    volatile std::int32_t state = -1;
    __try {
        BuildGroup(static_cast<Group*>(self), &state);
    } __finally {
        if (AbnormalTermination()) {
            Unwind(self, kUnwind, state);
        }
    }
    return Word(self);
}

// Purpose: destroys a lobby group record.
std::uint32_t __fastcall LobbyClient_CGroup_Destroy(void* self, void* /*edx*/) {
    volatile std::int32_t state = -1;
    std::uint32_t eax = 0;
    __try {
        eax = DestroyGroup(static_cast<Group*>(self), &state);
    } __finally {
        if (AbnormalTermination()) {
            Unwind(self, kUnwind, state);
        }
    }
    return eax;
}

// Purpose: removes a player from the group's player list (probably when
// the server reports that the player left the group).
std::uint32_t __fastcall LobbyClient_CGroup_RemovePlayer(void* self, void* /*edx*/, std::uint32_t player) {
    auto* const players = reinterpret_cast<VectorBase*>(static_cast<Group*>(self)->vector9c);
    std::int32_t index = 0;
    if (players->length == 0) {
        return 0;
    }
    using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t elem, std::uint32_t mode,
                                              std::int32_t* index);
    const auto* const vtable = AsPointer<const std::uintptr_t>(players->vtable);
    if (reinterpret_cast<FindFn>(vtable[kSlotFindWithIndex])(players, nullptr, player, kFindModeIndex, &index) == 0) {
        return 0;
    }
    for (std::int32_t i = index; i < static_cast<std::int32_t>(players->length - 1); ++i) {
        const std::uint32_t to = players->data + static_cast<std::uint32_t>(i) * kPlayerBytes;
        Call1(kPlayerAssign, AsPointer<void>(to), to + kPlayerBytes);
    }
    void* const last = AsPointer<void>(players->data + players->length * kPlayerBytes - kPlayerBytes);
    const auto* const lastVtable = *static_cast<const std::uintptr_t* const*>(last);
    Call1(lastVtable[0], last, 0);
    players->length -= 1;
    players->filled -= 1;
    return 0;
}

// Purpose: replaces the group's list of unsigned ints at +0xd4 (probably
// player or game ids) by a copy of another list.
std::uint32_t __fastcall LobbyClient_CGroup_AssignVectorD4(void* self, void* /*edx*/, std::uint32_t other) {
    VectorBase* const ids = VectorAt(self, offsetof(Group, vectorD4));
    const VectorBase* const from = AsPointer<const VectorBase>(other);
    if (ids == from) {
        return 0;
    }
    // The old block (the elements need no destructor).
    const std::int32_t kept = ids->filled >= 0 ? 0 : ids->filled;
    msvc6::GameOperatorDelete(AsPointer<void>(ids->data));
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
        ids->data = Word(msvc6::GameOperatorNew(ids->capacity * sizeof(std::uint32_t)));
        if (ids->data == 0) {
            ids->filled = 0;
            ids->capacity = 0;  // (then the library's empty error hook 0x59f200)
        } else {
            for (std::int32_t i = 0; i < ids->filled; ++i) {
                const std::uint32_t offset = static_cast<std::uint32_t>(i) * sizeof(std::uint32_t);
                if (ids->data + offset != 0) {
                    *AsPointer<std::uint32_t>(ids->data + offset) = *AsPointer<const std::uint32_t>(from->data + offset);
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
    Call1(kGroupsCopy, result, Word(groups));
}

void BuildEmptyGroups(VectorBase* result) {
    result->unk04 = 0;
    result->vtable = vtables::kWCBareVectorBase_CGroup;
    result->capacity = kVectorCapacity;
    result->filled = 0;
    result->data = Word(msvc6::GameOperatorNew(kVectorCapacity * kGroupBytes));
    if (result->data == 0) {
        result->capacity = 0;
    }
}

}  // namespace

// Purpose: returns a copy of the lobby's group list (empty without a
// session), probably for the lobby dialogs.
std::uint32_t __fastcall LobbyClient_CLobbyClient_GetGroups(void* self, void* /*edx*/, std::uint32_t result) {
    auto* const out = AsPointer<VectorBase>(result);
    const std::uint32_t session = static_cast<const lobby::LobbyClient*>(self)->session;
    if (session != 0) {
        const auto* const groups = AsPointer<const VectorBase>(Call0(kSessionGroups, AsPointer<void>(session)));
        Call1(kGroupsBare, out, 0);
        out->length = 0;
        out->grow = 0;
        __try {
            CopySessionGroups(out, groups);
        } __finally {
            if (AbnormalTermination()) {
                Call0(kGroupsResultDestroy, out);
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
            Call0(kGroupsBareResultDestroy, out);
        }
    }
    out->length = 0;
    out->grow = kVectorGrow;
    out->vtable = vtables::kWCValSortedVector_CGroup;
    return result;
}

S3RE_HOOK(0x005db130, LobbyClient_CGroup_GetName, Group1Fn, Original_LobbyClient_CGroup_GetName,
          LobbyClient_CGroup_GetName);
S3RE_HOOK(0x005db260, LobbyClient_CGroup_GetText, Group1Fn, Original_LobbyClient_CGroup_GetText,
          LobbyClient_CGroup_GetText);

namespace {

std::uint32_t CopyString(const String* from, std::uint32_t result) {
    String* const out = AsPointer<String>(result);
    out->allocator = static_cast<std::uint8_t>(result);
    out->ptr = nullptr;
    out->len = 0;
    out->res = 0;
    msvc6::String_AssignSubstr(out, nullptr, from, 0, msvc6::detail::Npos());
    return result;
}

}  // namespace

// Purpose: a copy of the group's name.
std::uint32_t __fastcall LobbyClient_CGroup_GetName(void* self, void* /*edx*/, std::uint32_t result) {
    return CopyString(&static_cast<Group*>(self)->name, result);
}

// Purpose: a copy of the group's second text (probably its description or
// password).
std::uint32_t __fastcall LobbyClient_CGroup_GetText(void* self, void* /*edx*/, std::uint32_t result) {
    return CopyString(&static_cast<Group*>(self)->text18, result);
}

namespace {

using Group2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using Group3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                            std::uint32_t c);
using GroupFullFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t id, std::uint32_t unk28,
                                               std::uint32_t name, std::uint32_t text, std::uint32_t unk2c,
                                               std::uint32_t entry, std::uint32_t data, std::uint32_t size);

void AssignString(String* s, std::uint32_t from) {
    reinterpret_cast<Group3Fn>(kAssignSubstr)(s, nullptr, from, 0, msvc6::detail::Npos());
}

void MakeEmptyString(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    Call1(kTidy, s, 0);
}

// The entry record: its address part copied, then its dwords
// +0x24..+0x44.
void CopyEntry(Group* group, std::uint32_t entry) {
    Call1(kAddressCopy, group->record30, entry);
    auto* const to = reinterpret_cast<std::uint32_t*>(reinterpret_cast<std::uint8_t*>(group) + kEntryAt +
                                                      kEntryDwordsFrom);
    const auto* const from = AsPointer<const std::uint32_t>(entry + kEntryDwordsFrom);
    for (std::uint32_t i = 0; i < kEntryDwords; ++i) {
        to[i] = from[i];
    }
}

// A vector member by its full constructor (capacity 10, grow 5) and its
// vtable.
void BuildFullVector(Group* group, std::uint32_t offset, std::uintptr_t construct, std::uint32_t vtable) {
    VectorBase* const vector = VectorAt(group, offset);
    Call2(construct, vector, kVectorCapacity, kVectorGrow);
    vector->vtable = vtable;
}

void BuildFullGroup(Group* group, std::uint32_t id, std::uint32_t unk28, std::uint32_t name, std::uint32_t text,
                    std::uint32_t unk2c, std::uint32_t entry, volatile std::int32_t* state) {
    const auto allocator = static_cast<std::uint8_t>(unk28);
    group->id = id;
    MakeEmptyString(&group->name, allocator);
    AssignString(&group->name, name);
    MakeEmptyString(&group->text18, allocator);
    *state = 0;
    AssignString(&group->text18, text);
    *state = 1;
    group->unk28 = static_cast<std::uint8_t>(unk28);
    group->unk2c = unk2c;
    CopyEntry(group, entry);
    *state = 2;
    group->settings78[0] = 0;
    group->settings78[1] = 0;
    group->settings78[2] = 0;
    Call0(kZeroSixDwords, group->block84);
    BuildVector(group, offsetof(Group, vector9c), kPlayersBare, vtables::kWCValSortedVector_LobbyPlayer);
    *state = 3;
    BuildFullVector(group, offsetof(Group, vectorB8), kGroupsVector, vtables::kWCValSortedVector_CGroup);
    *state = 4;
    BuildFullVector(group, offsetof(Group, vectorD4), kIdsVector, vtables::kWCValSortedVector_uint);
    *state = 5;
    Call0(kBlockConstruct, group->blockF0);
    *state = 6;
    BuildFullVector(group, offsetof(Group, vector100), kImagesVector, vtables::kWCValOrderedVector_CImageDescription);
    *state = 7;
    group->vtable = vtables::kLobbyClientCGroup;
}

// A vector member copied: its WCVectorBase (0, 0), the vtable, the assign.
void CopyVectorMember(Group* group, const Group* other, std::uint32_t offset, std::uintptr_t construct,
                      std::uint32_t vtable, std::uintptr_t assign, volatile std::int32_t* state,
                      std::int32_t builtState) {
    VectorBase* const vector = VectorAt(group, offset);
    Call2(construct, vector, 0, 0);
    *state = builtState;
    vector->vtable = vtable;
    Call1(assign, vector, Word(other) + offset);
}

void CopyGroup(Group* group, const Group* other, volatile std::int32_t* state) {
    const auto allocator = static_cast<std::uint8_t>(Word(other));
    group->id = other->id;
    MakeEmptyString(&group->name, allocator);
    AssignString(&group->name, Word(&other->name));
    MakeEmptyString(&group->text18, allocator);
    *state = 0;
    AssignString(&group->text18, Word(&other->text18));
    group->unk28 = other->unk28;
    *state = 1;
    group->unk2c = other->unk2c;
    CopyEntry(group, Word(other->record30));
    group->settings78[0] = other->settings78[0];
    group->settings78[1] = other->settings78[1];
    group->settings78[2] = other->settings78[2];
    *state = 2;
    for (int i = 0; i < 6; ++i) {
        group->block84[i] = other->block84[i];
    }
    CopyVectorMember(group, other, offsetof(Group, vector9c), kPlayersVector, vtables::kWCValSortedVector_LobbyPlayer,
                     kPlayersAssign, state, 3);
    *state = 4;
    CopyVectorMember(group, other, offsetof(Group, vectorB8), kGroupsVector, vtables::kWCValSortedVector_CGroup,
                     kGroupsAssign, state, 5);
    *state = 6;
    CopyVectorMember(group, other, offsetof(Group, vectorD4), kIdsVector, vtables::kWCValSortedVector_uint,
                     kIdsAssign, state, 7);
    *state = 8;
    Call1(kBlockCopy, group->blockF0, Word(other->blockF0));
    *state = 9;
    CopyVectorMember(group, other, offsetof(Group, vector100), kImagesVector,
                     vtables::kWCValOrderedVector_CImageDescription, kImagesAssign, state, 10);
    group->vtable = vtables::kLobbyClientCGroup;
}

}  // namespace

S3RE_HOOK(0x005da8a0, LobbyClient_CGroup_ConstructFull, GroupFullFn, Original_LobbyClient_CGroup_ConstructFull,
          LobbyClient_CGroup_ConstructFull);
S3RE_HOOK(0x005daa50, LobbyClient_CGroup_Copy, Group1Fn, Original_LobbyClient_CGroup_Copy, LobbyClient_CGroup_Copy);

// Purpose: builds a lobby group record from the server's data (id, name,
// text, flags, its entry and an optional data block).
std::uint32_t __fastcall LobbyClient_CGroup_ConstructFull(void* self, void* /*edx*/, std::uint32_t id,
                                                         std::uint32_t unk28, std::uint32_t name, std::uint32_t text,
                                                         std::uint32_t unk2c, std::uint32_t entry, std::uint32_t data,
                                                         std::uint32_t size) {
    auto* const group = static_cast<Group*>(self);
    volatile std::int32_t state = -1;
    __try {
        BuildFullGroup(group, id, unk28, name, text, unk2c, entry, &state);
        if ((group->unk2c & kFlagAppendBlock) != 0) {
            Call2(kBlockAppend, group->blockF0, data, size);
        }
    } __finally {
        if (AbnormalTermination()) {
            Unwind(self, kUnwind, state);
        }
    }
    return Word(self);
}

// Purpose: copies a lobby group record.
std::uint32_t __fastcall LobbyClient_CGroup_Copy(void* self, void* /*edx*/, std::uint32_t other) {
    volatile std::int32_t state = -1;
    __try {
        CopyGroup(static_cast<Group*>(self), AsPointer<const Group>(other), &state);
    } __finally {
        if (AbnormalTermination()) {
            Unwind(self, kCopyUnwind, state);
        }
    }
    return Word(self);
}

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
// the name sometimes the group's own. Every non-string callee is a logged stub (one call may
// throw, so the unwinding runs too); the string calls and operator
// new/delete are real. Compared: EAX (relative; not for the two without
// a result), whether it threw, the
// calls, the strings by contents, the copied blocks, the other bytes
// (heap pointers replaced by markers; the constructor's two allocator
// bytes left out).

namespace {

constexpr std::uint32_t kWorldBytes = 0x400;
constexpr std::uint32_t kGroupAt = 0x40;
constexpr std::uint32_t kClientAt = 0x180;
constexpr std::uint32_t kElementsAt = 0x200;
constexpr std::uint32_t kSourceAt = 0x300;
constexpr std::uint32_t kStringOffsets[] = {offsetof(Group, name), offsetof(Group, text18), kEntryHost};

enum : int {
    kConstructOp, kDestroyOp, kRemoveOp, kAssignOp, kGetGroupsOp, kGetNameOp, kGetTextOp, kFullOp, kCopyOp, kOps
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
        using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
        constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
        static std::uintptr_t vtable[1] = {};
        static std::uintptr_t object[2] = {};
        vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
        object[0] = reinterpret_cast<std::uintptr_t>(vtable);
        void* thrown = object;
        reinterpret_cast<ThrowFn>(kCxxThrowException)(&thrown,
                                                      reinterpret_cast<const void*>(throw_info::kCHResultPointer));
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
            *eax = reinterpret_cast<GroupFullFn>(g_fn)(base + kGroupAt, nullptr, g_case.ids[0][0], g_case.ids[0][1],
                                                       g_case.selfAssign ? Word(base + kGroupAt + 8)
                                                                         : Word(base + kElementsAt + 8),
                                                       Word(base + kElementsAt + 0x18), g_case.ids[0][2],
                                                       Word(base + kElementsAt + 0x30), g_case.ids[0][3],
                                                       g_case.ids[0][4]);
            break;
        case kCopyOp:
            *eax = reinterpret_cast<Group1Fn>(g_fn)(base + kGroupAt, nullptr, Word(base + kElementsAt));
            break;
        default:
            *eax = reinterpret_cast<Group0Fn>(g_fn)(base + kGroupAt, nullptr);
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
        vector->data = Word(block);
    }
    return vector;
}

// The heap block of a vector (heap: its data came from operator new): its
// contents, then a marker in place of the pointer (freed).
void TakeBlock(VectorBase* vector, bool heap, std::int32_t elements, std::vector<std::uint32_t>* out) {
    if (!heap || vector->data == 0) {
        out->push_back(Place(vector->data));
        return;
    }
    out->push_back(0xB10C);
    const auto* const block = AsPointer<const std::uint32_t>(vector->data);
    for (std::int32_t i = 0; i < elements; ++i) {
        out->push_back(block[i]);
    }
    msvc6::GameOperatorDelete(AsPointer<void>(vector->data));
    vector->data = 0xB10C;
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
    } else if (op == kFullOp || op == kCopyOp) {
        Build(StringAt(group, kStringOffsets[0]), g_case.specs[0]);  // read only when aliased
        Build(StringAt(base + kElementsAt, kStringOffsets[0]), g_case.specs[1]);
        Build(StringAt(base + kElementsAt, kStringOffsets[1]), g_case.specs[2]);
    } else if (op == kRemoveOp) {
        auto* const players = reinterpret_cast<VectorBase*>(group->vector9c);
        players->vtable = Word(g_vectorVtable);
        players->data = Word(base + kElementsAt);
        for (std::uint32_t i = 0; i < 4; ++i) {
            *reinterpret_cast<std::uint32_t*>(base + kElementsAt + i * kPlayerBytes) = Word(g_elementVtable);
        }
        g_case.arg = Word(base + kSourceAt);
    } else if (op == kAssignOp) {
        HeapVector(base, kGroupAt + offsetof(Group, vectorD4), 0);
        HeapVector(base, kSourceAt, 1);
        g_case.arg = Word(g_case.selfAssign ? base + kGroupAt + offsetof(Group, vectorD4) : base + kSourceAt);
    } else if (op == kGetGroupsOp) {
        reinterpret_cast<lobby::LobbyClient*>(base + kClientAt)->session = g_case.session ? Word(base + 0x3f0) : 0;
    }
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(base));
        using A = const std::uint32_t*;
        const auto plain = [](CGameData*, std::uint32_t, A) {
            Tick();
            return 0x5000u + g_callIndex;
        };
        stubs.Install<0, kEntryConstruct>(plain);
        stubs.Install<0, kEntryDestroy>(plain);
        stubs.Install<0, kZeroSixDwords>(plain);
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
    if (op == kFullOp || op == kCopyOp) {
        for (std::uint32_t at : {kGroupAt + 8, kGroupAt + 0x18, kElementsAt + 8, kElementsAt + 0x18}) {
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
        group->text18.allocator = 0;
    } else if (op == kAssignOp) {
        auto* const ids = VectorAt(group, offsetof(Group, vectorD4));
        TakeBlock(ids, true, ids->filled, &run.contents);
        TakeBlock(reinterpret_cast<VectorBase*>(base + kSourceAt), true, 0, &run.contents);
    } else if (op == kGetGroupsOp) {
        TakeBlock(reinterpret_cast<VectorBase*>(base + kGroupAt), !g_case.session, 0, &run.contents);
    }
    run.eax = Place(run.eax) == 0xF0000000u ? run.eax : Place(run.eax);
    if (op == kDestroyOp) {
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
        if (op == kRemoveOp) {
            reinterpret_cast<VectorBase*>(group->vector9c)->length = rng.Chance(1, 5) ? 0 : 1 + rng.Below(4);
        } else if (op == kAssignOp) {
            for (int k = 0; k < 2; ++k) {
                auto* const v = k == 0 ? VectorAt(group, offsetof(Group, vectorD4))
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
std::uint32_t __fastcall WrongRemove(void* self, void* /*edx*/, std::uint32_t player) {
    auto* const players = reinterpret_cast<VectorBase*>(static_cast<Group*>(self)->vector9c);
    std::int32_t index = 0;
    if (players->length == 0) {
        return 0;
    }
    using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t elem, std::uint32_t mode,
                                              std::int32_t* index);
    const auto* const vtable = AsPointer<const std::uintptr_t>(players->vtable);
    if (reinterpret_cast<FindFn>(vtable[kSlotFindWithIndex])(players, nullptr, player, kFindModeIndex, &index) == 0) {
        return 0;
    }
    for (std::int32_t i = index; i < static_cast<std::int32_t>(players->length); ++i) {
        const std::uint32_t to = players->data + static_cast<std::uint32_t>(i) * kPlayerBytes;
        Call1(kPlayerAssign, AsPointer<void>(to), to + kPlayerBytes);
    }
    void* const last = AsPointer<void>(players->data + players->length * kPlayerBytes - kPlayerBytes);
    Call1((*static_cast<const std::uintptr_t* const*>(last))[0], last, 0);
    players->length -= 1;
    players->filled -= 1;
    return 0;
}

}  // namespace

S3RE_TEST(LobbyGroup_MatchOriginal) {
    const Op ops[kOps] = {S3RE_OP(LobbyClient_CGroup_Construct), S3RE_OP(LobbyClient_CGroup_Destroy),
                          S3RE_OP(LobbyClient_CGroup_RemovePlayer), S3RE_OP(LobbyClient_CGroup_AssignVectorD4),
                          S3RE_OP(LobbyClient_CLobbyClient_GetGroups), S3RE_OP(LobbyClient_CGroup_GetName),
                          S3RE_OP(LobbyClient_CGroup_GetText), S3RE_OP(LobbyClient_CGroup_ConstructFull),
                          S3RE_OP(LobbyClient_CGroup_Copy)};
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

}  // namespace s3re::game

namespace s3re::game {

// For the emulator's self-test (tools/emutest/specs/self_test.py): the
// constructor with a wrong name length (+0x10, near the ignored allocator
// byte +0x08).
std::uint32_t __fastcall WrongGroupConstruct(void* self, void* edx) {
    const std::uint32_t eax = LobbyClient_CGroup_Construct(self, edx);
    static_cast<lobby::Group*>(self)->name.len = 1;
    return eax;
}

}  // namespace s3re::game
