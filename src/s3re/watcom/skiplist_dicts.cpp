// Destructors of the Watcom skip-list dictionaries (first the sound code's;
// template instantiations; only the vtables differ) and the effects iterator's
// key/value accessor. thiscall; the callers ignore the destructors' EAX
// (ours returns what the original leaves: clear's result).
//
// Without a key/value member to destroy (WCSkipListBase<...> and the
// WCValSkipListDicts whose pair needs no destructor): vtable = V; if the
// count (+0x74) is not 0, the library's empty error hook 0x59f200 ("not
// empty"); clear (0x60bd80); vtable = WCExcept (0x655438).
//   0x005c3450 WCSkipListBase<KeyVal<int, CSoundEffectBuffer>>            0x65cf70
//   0x005ffa60 WCValSkipListDict<unsigned int, CSoundEffect*>             0x65d438 (the base's vtable)
//   0x005ffb60 WCSkipListBase<KeyVal<unsigned int, CSoundEffect*>>        0x65d438
//   0x005ffac0 WCValSkipListDict<unsigned int, unsigned int>              0x65d454 (the base's vtable)
//   0x005ffc00 WCSkipListBase<KeyVal<unsigned int, unsigned int>>         0x65d454
// and (wip/watcom-r6) the other instantiations of the same code (the
// WCValSkipListDicts with the base's vtable):
//   0x00428120 WCValSkipListDict<int, CScreenElement*>                                0x656934
//   0x004283a0 WCSkipListBase<KeyVal<int, CScreenElement*>>                           0x656934
//   0x00457bb0 WCSkipListBase<KeyVal<unsigned int, String>>                           0x657200
//   0x00457cb0 WCSkipListBase<KeyVal<unsigned int, WCValOrderedVector<String>>>       0x65721c
//   0x0045d500 WCValSkipListDict<int, HICON>                                          0x6572d4
//   0x00472120 WCSkipListBase<KeyVal<unsigned long, WCPtrSortedVector<CExecuteType>>> 0x6575f4
//   0x00472580 WCValSkipListDict<unsigned long, CNetSession::CSyncInfo>               0x657750
//   0x00472600 WCSkipListBase<KeyVal<unsigned long, CNetSession::CSyncInfo>>          0x657750
//   0x00499290 WCSkipListBase<KeyVal<int, String>>                                    0x6580d4
//   0x004a6a40 WCValSkipListDict<unsigned int, int>                                   0x6587cc
//   0x004a6b40 WCValSkipListDict<unsigned int, void*>                                 0x6587b0
//   0x004a6c40 WCSkipListBase<KeyVal<unsigned int, int>>                              0x6587cc
//   0x004a6ce0 WCSkipListBase<KeyVal<unsigned int, void*>>                            0x6587b0
//   0x004a8e10 WCValSkipListDict<int, HFONT>                                          0x658814
//   0x004a8eb0 WCSkipListBase<KeyVal<int, HFONT>>                                     0x658814
//   0x00609bb0 WCSkipListBase<KeyVal<unsigned int, Lobby::CLMMessageBlock>>           0x65d588
//   0x00616050 WCValSkipListDict<HWND, Win32::CCDAudio*>                              0x65d968
//   0x00616150 WCSkipListBase<..<HWND, Win32::CCDAudio*>> (the same body, libs-r7)     0x65d968
// WCValSkipListDict<int, DirectX::CSoundEffectBuffer> (0x005c33e0): vtable
//   0x65cf54, ~CDirectSoundBuffer (0x5c1fe0) of the key/value pair's buffer
//   (+0x7c), then as above with 0x65cf70.
// WCValSkipListDict<unsigned int, Lobby::CLMMessageBlock> (0x00609aa0): the
//   same with vtable 0x65d56c, ~CLMMessageBlock (0x6014b0) and 0x65d588.
// The dictionaries whose pair holds a string or a vector, destroyed inline
// (wip/watcom-r6): vtable = the dictionary's; the pair's value at +0x7c
// destroyed; then as above with the base's vtable.
//   0x00457a90 WCValSkipListDict<unsigned int, String>    0x65719c  ~string; base 0x657200
//   0x00499150 WCValSkipListDict<int, String>             0x6580b8  ~string; base 0x6580d4
//   0x00457d90 WCValSkipListDict<unsigned int, WCValOrderedVector<String>> 0x6571e4  the
//              string vector's destructor (as 0x409d50); base 0x65721c
//   0x00472060 WCValSkipListDict<unsigned long, WCPtrSortedVector<CExecuteType>> 0x6575d8
//              the pointer vector's destructor (as 0x472660); base 0x6575f4
//   0x0045d580 WCSkipListBase<KeyVal<int, HICON>>         0x6572d4 (the plain form; a static
//              initializer follows it inside Ghidra's function)
// WCValSkipListDictIter<unsigned int, CSoundEffect*>'s current key/value
//   pair (0x005ffc80): the node (+0xc) - 8, or 0 without a node.

#include "game/call.h"
#include "game/net/net_session_layout.h"
#include "game/framework/directx_sound_layout.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol_layout.h"
#include "watcom/skip_list_nodes.h"
#include "watcom/vector_base.h"

#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "watcom/skip_list.h"
#include "watcom/value_skip_list.h"
#include "watcom/dictionary_lifetime.h"
#include "watcom/error_hook.h"
#include "watcom/vector_lifetime.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

namespace s3re::watcom {

namespace vt = game::vtables;

namespace {

constexpr std::uintptr_t kDictClear = 0x0060bd80;      // WCSkipNonTempBase::clear
constexpr std::uintptr_t kNoOp = 0x0059f200;           // the library's empty error hook
constexpr std::uintptr_t kBufferDestroy = 0x005c1fe0;  // DirectX::CDirectSoundBuffer::~CDirectSoundBuffer
constexpr std::uintptr_t kMessageBlockDestroy = 0x006014b0;  // Lobby::CLMMessageBlock::~CLMMessageBlock

// ~WCSkipListBase<K, V> (watcom/value_skip_list.h) with the EAX that the
// original leaves: Clear's.
template <typename K, typename V>
std::uint32_t DestroySkipList(SkipNonTempBase* list) {
    StoreOriginalVtable(static_cast<WCSkipListBase<K, V>*>(DictionaryOf<K, V>(list)));
    if (list->count != 0) {
        watcom::ErrorHook(list);
    }
    const std::uint32_t result = list->Clear();
    S3RE_ORIGINAL_VTABLE(list, kWCExcept);
    return result;
}

}  // namespace

// Purpose: destructors of the sound effects' and the sound data's
// dictionaries (delete every node).
std::uint32_t __fastcall SkipListDestructor_5c3450(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<int, game::framework::CSoundEffectBuffer>(self);
}
std::uint32_t __fastcall SkipListDestructor_5ffa60(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned, game::framework::CSoundEffect*>(self);
}
std::uint32_t __fastcall SkipListDestructor_5ffb60(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned, game::framework::CSoundEffect*>(self);
}
std::uint32_t __fastcall SkipListDestructor_5ffac0(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned, unsigned>(self);
}
std::uint32_t __fastcall SkipListDestructor_5ffc00(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned, unsigned>(self);
}

// Purpose: destructor of an effect's dictionary of duplicate buffers.
std::uint32_t __fastcall SkipListDestructor_5c33e0(s3re::watcom::SkipNonTempBase* self, void*) {
    // The value is a CSoundEffectBuffer (a CDirectSoundBuffer).
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_IntSoundEffectBuffer);
    DictionaryOf<int, game::framework::CSoundEffectBuffer>(self)->last.Value()->Destroy();
    return DestroySkipList<int, game::framework::CSoundEffectBuffer>(self);
}

// Purpose: destructors of the other skip-list dictionaries (the screens'
// element and font tables, the menus' string tables, the network's request
// and sync tables, the CD audio windows, the lobby's message blocks).
std::uint32_t __fastcall SkipListDestructor_428120(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<int, game::ui::CScreenElement*>(self);
}
std::uint32_t __fastcall SkipListDestructor_4283a0(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<int, game::ui::CScreenElement*>(self);
}
std::uint32_t __fastcall SkipListDestructor_457bb0(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned, msvc6::String>(self);
}
std::uint32_t __fastcall SkipListDestructor_457cb0(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned, WCValOrderedVector<msvc6::String>>(self);
}
std::uint32_t __fastcall SkipListDestructor_45d500(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<int, SystemIcon*>(self);
}
std::uint32_t __fastcall SkipListDestructor_472120(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<UnsignedLong, WCPtrSortedVector<game::net::CExecuteType>>(self);
}
std::uint32_t __fastcall SkipListDestructor_472580(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<UnsignedLong, game::net::SyncInfo>(self);
}
std::uint32_t __fastcall SkipListDestructor_472600(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<UnsignedLong, game::net::SyncInfo>(self);
}
std::uint32_t __fastcall SkipListDestructor_499290(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<int, msvc6::String>(self);
}
std::uint32_t __fastcall SkipListDestructor_4a6a40(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned, int>(self);
}
std::uint32_t __fastcall SkipListDestructor_4a6b40(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned, void*>(self);
}
std::uint32_t __fastcall SkipListDestructor_4a6c40(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned, int>(self);
}
std::uint32_t __fastcall SkipListDestructor_4a6ce0(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned, void*>(self);
}
std::uint32_t __fastcall SkipListDestructor_4a8e10(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<int, SystemFont*>(self);
}
std::uint32_t __fastcall SkipListDestructor_4a8eb0(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<int, SystemFont*>(self);
}
std::uint32_t __fastcall SkipListDestructor_609bb0(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned, game::framework::CLMMessageBlock>(self);
}
std::uint32_t __fastcall SkipListDestructor_616050(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<SystemWindow*, game::framework::CCDAudio*>(self);
}
std::uint32_t __fastcall SkipListDestructor_616150(s3re::watcom::SkipNonTempBase* self, void*) {  // (libs-r7) the same body
    return DestroySkipList<SystemWindow*, game::framework::CCDAudio*>(self);
}
std::uint32_t __fastcall SkipListDestructor_609aa0(s3re::game::lobby_protocol::BlockDict* self, void*) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_UIntMessageBlock);
    self->last.value->Destroy();
    return DestroySkipList<unsigned, game::framework::CLMMessageBlock>(self);
}

// Purpose: destructors of the menus' string dictionaries and the network's
// request tables, whose values are strings or vectors.
std::uint32_t __fastcall SkipListDestructor_457a90(s3re::watcom::SkipListDict<s3re::msvc6::String>* self, void*) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_UIntString);
    msvc6::String_Destroy(&self->last.value, nullptr);
    return DestroySkipList<unsigned, msvc6::String>(self);
}
std::uint32_t __fastcall SkipListDestructor_499150(s3re::watcom::SkipListDict<s3re::msvc6::String>* self, void*) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_IntString);
    msvc6::String_Destroy(&self->last.value, nullptr);
    return DestroySkipList<int, msvc6::String>(self);
}
std::uint32_t __fastcall SkipListDestructor_457d90(s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* self, void*) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_UIntStringVector);
    DestroyVectorOf<WCValOrderedVector<msvc6::String>>(&self->last.value);
    return DestroySkipList<unsigned, WCValOrderedVector<msvc6::String>>(self);
}
std::uint32_t __fastcall SkipListDestructor_472060(s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* self, void*) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_ULongExecuteTypes);
    DestroyVectorOf<WCPtrSortedVector<game::net::CExecuteType>>(&self->last.value);
    return DestroySkipList<UnsignedLong, WCPtrSortedVector<game::net::CExecuteType>>(self);
}
std::uint32_t __fastcall SkipListDestructor_45d580(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<int, SystemIcon*>(self);
}

// Purpose: the key/value pair at the sound data's effect iterator.
s3re::watcom::KeyValue<std::uint32_t>* __fastcall SoundEffectDictIter_KeyValue(const s3re::watcom::SkipListIterBase* self, void*) {
    SkipLinks* const node = self->current;
    return node != nullptr ? &SkipNode<KeyValue<std::uint32_t>>::Of(node)->pair : nullptr;
}

S3RE_HOOK(0x005c3450, SkipListDestructor_5c3450, decltype(&SkipListDestructor_5c3450), Original_SkipListDestructor_5c3450,
          SkipListDestructor_5c3450);
S3RE_HOOK(0x005ffa60, SkipListDestructor_5ffa60, decltype(&SkipListDestructor_5ffa60), Original_SkipListDestructor_5ffa60,
          SkipListDestructor_5ffa60);
S3RE_HOOK(0x005ffb60, SkipListDestructor_5ffb60, decltype(&SkipListDestructor_5ffb60), Original_SkipListDestructor_5ffb60,
          SkipListDestructor_5ffb60);
S3RE_HOOK(0x005ffac0, SkipListDestructor_5ffac0, decltype(&SkipListDestructor_5ffac0), Original_SkipListDestructor_5ffac0,
          SkipListDestructor_5ffac0);
S3RE_HOOK(0x005ffc00, SkipListDestructor_5ffc00, decltype(&SkipListDestructor_5ffc00), Original_SkipListDestructor_5ffc00,
          SkipListDestructor_5ffc00);
S3RE_HOOK(0x005c33e0, SkipListDestructor_5c33e0, decltype(&SkipListDestructor_5c33e0), Original_SkipListDestructor_5c33e0,
          SkipListDestructor_5c33e0);
S3RE_HOOK(0x00428120, SkipListDestructor_428120, decltype(&SkipListDestructor_428120), Original_SkipListDestructor_428120,
          SkipListDestructor_428120);
S3RE_HOOK(0x004283a0, SkipListDestructor_4283a0, decltype(&SkipListDestructor_4283a0), Original_SkipListDestructor_4283a0,
          SkipListDestructor_4283a0);
S3RE_HOOK(0x00457bb0, SkipListDestructor_457bb0, decltype(&SkipListDestructor_457bb0), Original_SkipListDestructor_457bb0,
          SkipListDestructor_457bb0);
S3RE_HOOK(0x00457cb0, SkipListDestructor_457cb0, decltype(&SkipListDestructor_457cb0), Original_SkipListDestructor_457cb0,
          SkipListDestructor_457cb0);
S3RE_HOOK(0x0045d500, SkipListDestructor_45d500, decltype(&SkipListDestructor_45d500), Original_SkipListDestructor_45d500,
          SkipListDestructor_45d500);
S3RE_HOOK(0x00472120, SkipListDestructor_472120, decltype(&SkipListDestructor_472120), Original_SkipListDestructor_472120,
          SkipListDestructor_472120);
S3RE_HOOK(0x00472580, SkipListDestructor_472580, decltype(&SkipListDestructor_472580), Original_SkipListDestructor_472580,
          SkipListDestructor_472580);
S3RE_HOOK(0x00472600, SkipListDestructor_472600, decltype(&SkipListDestructor_472600), Original_SkipListDestructor_472600,
          SkipListDestructor_472600);
S3RE_HOOK(0x00499290, SkipListDestructor_499290, decltype(&SkipListDestructor_499290), Original_SkipListDestructor_499290,
          SkipListDestructor_499290);
S3RE_HOOK(0x004a6a40, SkipListDestructor_4a6a40, decltype(&SkipListDestructor_4a6a40), Original_SkipListDestructor_4a6a40,
          SkipListDestructor_4a6a40);
S3RE_HOOK(0x004a6b40, SkipListDestructor_4a6b40, decltype(&SkipListDestructor_4a6b40), Original_SkipListDestructor_4a6b40,
          SkipListDestructor_4a6b40);
S3RE_HOOK(0x004a6c40, SkipListDestructor_4a6c40, decltype(&SkipListDestructor_4a6c40), Original_SkipListDestructor_4a6c40,
          SkipListDestructor_4a6c40);
S3RE_HOOK(0x004a6ce0, SkipListDestructor_4a6ce0, decltype(&SkipListDestructor_4a6ce0), Original_SkipListDestructor_4a6ce0,
          SkipListDestructor_4a6ce0);
S3RE_HOOK(0x004a8e10, SkipListDestructor_4a8e10, decltype(&SkipListDestructor_4a8e10), Original_SkipListDestructor_4a8e10,
          SkipListDestructor_4a8e10);
S3RE_HOOK(0x004a8eb0, SkipListDestructor_4a8eb0, decltype(&SkipListDestructor_4a8eb0), Original_SkipListDestructor_4a8eb0,
          SkipListDestructor_4a8eb0);
S3RE_HOOK(0x00609bb0, SkipListDestructor_609bb0, decltype(&SkipListDestructor_609bb0), Original_SkipListDestructor_609bb0,
          SkipListDestructor_609bb0);
S3RE_HOOK(0x00616050, SkipListDestructor_616050, decltype(&SkipListDestructor_616050), Original_SkipListDestructor_616050,
          SkipListDestructor_616050);
S3RE_HOOK(0x00616150, SkipListDestructor_616150, decltype(&SkipListDestructor_616150), Original_SkipListDestructor_616150,
          SkipListDestructor_616150);
S3RE_HOOK(0x00609aa0, SkipListDestructor_609aa0, decltype(&SkipListDestructor_609aa0), Original_SkipListDestructor_609aa0,
          SkipListDestructor_609aa0);
S3RE_HOOK(0x00457a90, SkipListDestructor_457a90, decltype(&SkipListDestructor_457a90), Original_SkipListDestructor_457a90,
          SkipListDestructor_457a90);
S3RE_HOOK(0x00499150, SkipListDestructor_499150, decltype(&SkipListDestructor_499150), Original_SkipListDestructor_499150,
          SkipListDestructor_499150);
S3RE_HOOK(0x00457d90, SkipListDestructor_457d90, decltype(&SkipListDestructor_457d90), Original_SkipListDestructor_457d90,
          SkipListDestructor_457d90);
S3RE_HOOK(0x00472060, SkipListDestructor_472060, decltype(&SkipListDestructor_472060), Original_SkipListDestructor_472060,
          SkipListDestructor_472060);
S3RE_HOOK(0x0045d580, SkipListDestructor_45d580, decltype(&SkipListDestructor_45d580), Original_SkipListDestructor_45d580,
          SkipListDestructor_45d580);
using IterPairFn = decltype(&SoundEffectDictIter_KeyValue);
S3RE_HOOK(0x005ffc80, SoundEffectDictIter_KeyValue, IterPairFn, Original_SoundEffectDictIter_KeyValue,
          SoundEffectDictIter_KeyValue);

}  // namespace s3re::watcom
