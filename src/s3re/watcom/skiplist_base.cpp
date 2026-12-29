// The Watcom skip-list base (WCSkipNonTempBase) constructor, the
// constructors of the dictionaries built on it (template instantiations;
// only the vtable differs) and two dictionaries' insert wrappers.
//
// WCSkipNonTempBase::WCSkipNonTempBase (0x0060b9f0; 17 callers):
//   (probability, levels, allowDuplicates) ret 0xc: +4 = +0x5c = +0x60 = +0x6c
//   = +0x74 = 0, +0x58 = the third argument, vtable 0x65d638, then
//   base_init(probability, levels) (0x60bb80). EAX = this.
// WCSkipListBase<WCSkipListDictKeyVal<K, V>> constructors, (a, b, c) ret
//   0xc: WCSkipNonTempBase(a, b, c), the class's vtable; EAX = this.
//   0x00609f20 <unsigned int, int>                     0x6587cc
//   0x00609ed0 <unsigned int, Lobby::CLMMessageBlock>  0x65d588
//   0x00458030 <unsigned int, String>                  0x657200
// WCValSkipListDict<HWND, Win32::CCDAudio*> (0x00616020): (a, b) ret 8:
//   WCSkipNonTempBase(a, b, 0), vtable 0x65d94c; EAX = this.
// The dictionaries' insert (slot 5), (const KeyVal* value) ret 4:
//   base_insert(the node pointer for the value: value - the pair's size)
//   (0x60bbe0) != 0.
//   0x00609b90 <unsigned int, Lobby::CLMMessageBlock> (pair 0x28)
//   0x00472400 <unsigned long, CNetSession::CSyncInfo> (pair 0xc)
// WCValSkipListDict<unsigned int, V>::insert (drawer-r11), (const K& key,
//   const V& value) ret 8: the pair {key, value} built on the stack,
//   base_insert(&pair) (0x60bbe0; EDX = the value, left over from the
//   copy) != 0. Template instantiations with the same bytes:
//   0x004a6aa0 <unsigned int, int>   (the map file's chunk sizes, CMapFile::AddChunk)
//   0x004a6ba0 <unsigned int, void*> (its chunk buffers)

#include "watcom/skip_list_pairs.h"
#include "game/call.h"
#include "game/vtables.h"
#include "game/raw.h"
#include "hooks.h"
#include "watcom/dictionary_lifetime.h"
#include "msvc6/leftover_register.h"

#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace s3re::watcom {

using SkipBaseConstructFn = SkipNonTempBase*(__fastcall*)(SkipNonTempBase* self, void* edx, std::uint32_t a,
                                                          std::uint32_t b, std::uint32_t c);
using SkipInsertFn = std::uint32_t(__fastcall*)(SkipNonTempBase* self, void* edx, const SkipLinks* node);
using SkipInsertPairFn = std::uint32_t(__fastcall*)(SkipNonTempBase* self, void* edx, const std::uint32_t* key,
                                                    const std::uint32_t* value);

namespace {

constexpr std::uintptr_t kBaseInit = 0x0060bb80;    // WCSkipNonTempBase::base_init
constexpr std::uintptr_t kBaseInsert = 0x0060bbe0;  // WCSkipNonTempBase::base_insert
constexpr std::uintptr_t kBaseConstruct = 0x0060b9f0;

// Inserts a copy of another list's node (base_assign).
template <typename Pair>
std::uint32_t InsertNode(SkipNonTempBase* self, const SkipLinks* node) {
    return self->BaseInsert(&SkipNode<Pair>::Of(node)->pair) != nullptr ? 1 : 0;
}

template <typename Value>
std::uint32_t InsertPair(SkipNonTempBase* self, const std::uint32_t* key, const Value* value) {
    const KeyValue<Value> pair{*key, *value};
    // EDX as the original leaves it (the value; base_new_node passes it on
    // to a dictionary allocator), so not the method, which passes nothing.
    void* edx;
    if constexpr (std::is_pointer_v<Value>) {
        edx = pair.value;
    } else {
        edx = msvc6::LeftoverAs<void>(pair.value);
    }
    return S3RE_CALL(kBaseInsert, WCSkipNonTempBase_BaseInsert)(self, edx, &pair) != nullptr ? 1 : 0;
}

}  // namespace

// Purpose: Constructor of the skip-list base of every Watcom dictionary.
SkipNonTempBase* __fastcall WCSkipNonTempBase_Construct(SkipNonTempBase* self, void*, std::uint32_t probability,
                                                        std::uint32_t levels, std::uint32_t allowDuplicates) {
    self->unk04 = 0;
    self->allocate = 0;
    self->deallocate = 0;
    self->level = 0;
    self->count = 0;
    self->allowDuplicates = allowDuplicates;
    S3RE_ORIGINAL_VTABLE(self, kWCSkipNonTempBase);  // (each caller stores its own class's after)
    self->BaseInit(probability, levels);
    return self;
}

// Purpose: Constructors of the map file's chunk-reference, the lobby's
// message-block and the menus' string dictionaries.
SkipNonTempBase* __fastcall SkipListConstructor_609f20(SkipNonTempBase* self, void*, std::uint32_t a,
                                                       std::uint32_t b, std::uint32_t c) {
    self->Construct(a, b, c);
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_UIntInt);  // (abstract)
    return self;
}
SkipNonTempBase* __fastcall SkipListConstructor_609ed0(SkipNonTempBase* self, void*, std::uint32_t a,
                                                       std::uint32_t b, std::uint32_t c) {
    self->Construct(a, b, c);
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_UIntMessageBlock);  // (abstract)
    return self;
}
SkipNonTempBase* __fastcall SkipListConstructor_458030(SkipNonTempBase* self, void*, std::uint32_t a,
                                                       std::uint32_t b, std::uint32_t c) {
    self->Construct(a, b, c);
    S3RE_ORIGINAL_VTABLE(self, kWCSkipListBase_UIntString);  // (abstract)
    return self;
}

// Purpose: Constructor of the CD audio's dictionary of windows.
SkipNonTempBase* __fastcall SkipDictConstructor_616020(SkipNonTempBase* self, void*, std::uint32_t a, std::uint32_t b) {
    ConstructDictionaryOf<SystemWindow*, game::framework::CCDAudio*>(self, a, b);
    return self;
}

// Purpose: Inserts a value into the lobby's message-block and the
// network's sync dictionaries.
std::uint32_t __fastcall SkipInsert_609b90(s3re::watcom::SkipNonTempBase* self, void*, const s3re::watcom::SkipLinks* node) {
    return InsertNode<MessageBlockKeyVal>(self, node);
}
std::uint32_t __fastcall SkipInsert_472400(s3re::watcom::SkipNonTempBase* self, void*, const s3re::watcom::SkipLinks* node) {
    return InsertNode<SyncInfoKeyVal>(self, node);
}
// (0x499270: the game setup dialog's <int, String> dictionary; its slot
// 5, the node behind a 0x14-byte header; wip/netdialogs-r16.)
std::uint32_t __fastcall SkipInsert_499270(s3re::watcom::SkipNonTempBase* self, void*, const s3re::watcom::SkipLinks* node) {
    return InsertNode<StringKeyVal>(self, node);
}

// Purpose: Inserts a key and a value into the map file's dictionaries of
// chunk sizes and chunk buffers.
std::uint32_t __fastcall SkipInsertPair_4a6aa0(s3re::watcom::SkipNonTempBase* self, void*, const std::uint32_t* key,
                                               const std::uint32_t* value) {
    return InsertPair(self, key, value);
}
std::uint32_t __fastcall SkipInsertPair_4a6ba0(s3re::watcom::SkipNonTempBase* self, void*, const std::uint32_t* key,
                                               void* const* value) {
    return InsertPair(self, key, value);
}

S3RE_HOOK(0x0060b9f0, WCSkipNonTempBase_Construct, decltype(&WCSkipNonTempBase_Construct), Original_WCSkipNonTempBase_Construct,
          WCSkipNonTempBase_Construct);
S3RE_HOOK(0x00609f20, SkipListConstructor_609f20, decltype(&SkipListConstructor_609f20), Original_SkipListConstructor_609f20,
          SkipListConstructor_609f20);
S3RE_HOOK(0x00609ed0, SkipListConstructor_609ed0, decltype(&SkipListConstructor_609ed0), Original_SkipListConstructor_609ed0,
          SkipListConstructor_609ed0);
S3RE_HOOK(0x00458030, SkipListConstructor_458030, decltype(&SkipListConstructor_458030), Original_SkipListConstructor_458030,
          SkipListConstructor_458030);
using SkipDictConstructFn = decltype(&SkipDictConstructor_616020);
S3RE_HOOK(0x00616020, SkipDictConstructor_616020, SkipDictConstructFn, Original_SkipDictConstructor_616020,
          SkipDictConstructor_616020);
S3RE_HOOK(0x00609b90, SkipInsert_609b90, decltype(&SkipInsert_609b90), Original_SkipInsert_609b90, SkipInsert_609b90);
S3RE_HOOK(0x00472400, SkipInsert_472400, decltype(&SkipInsert_472400), Original_SkipInsert_472400, SkipInsert_472400);
S3RE_HOOK(0x00499270, SkipInsert_499270, decltype(&SkipInsert_499270), Original_SkipInsert_499270, SkipInsert_499270);
S3RE_HOOK(0x004a6aa0, SkipInsertPair_4a6aa0, decltype(&SkipInsertPair_4a6aa0), Original_SkipInsertPair_4a6aa0,
          SkipInsertPair_4a6aa0);
S3RE_HOOK(0x004a6ba0, SkipInsertPair_4a6ba0, decltype(&SkipInsertPair_4a6ba0), Original_SkipInsertPair_4a6ba0,
          SkipInsertPair_4a6ba0);

// ---------------------------------------------------------------------------
// WCValSkipListDict<K, V>::insert(const K& key, const V& value) ret 8
// (console-r11; template instantiations with the same code, K and V one
// dword each): the pair {key, value} as a stack local, base_insert(&pair)
// (0x60bbe0) != 0. (The original's EH frame has nothing to destroy.)
//   0x006160b0 <HWND, Win32::CCDAudio*>           (the CD audio windows, 0x7e9180)
// (0x004a6aa0 / 0x004a6ba0 have the same code and are SkipInsertPair_* above,
// from drawer-r11.)
// ---------------------------------------------------------------------------

namespace {

std::uint32_t InsertKeyValue(SkipNonTempBase* self, void* const* key, void* const* value) {
    const WCSkipListDictKeyVal<void*, void*> pair{*key, *value};
    return self->BaseInsert(&pair) != nullptr ? 1 : 0;
}

}  // namespace

// Purpose: Inserts a window and its CD audio object into the CD audio's
// dictionary of windows.
std::uint32_t __fastcall SkipDictInsert_6160b0(s3re::watcom::SkipNonTempBase* self, void*, void* const* key,
                                               void* const* value) {
    return InsertKeyValue(self, key, value);
}

using KeyValueInsertFn = decltype(&SkipDictInsert_6160b0);
S3RE_HOOK(0x006160b0, SkipDictInsert_6160b0, KeyValueInsertFn, Original_SkipDictInsert_6160b0, SkipDictInsert_6160b0);

}  // namespace s3re::watcom
