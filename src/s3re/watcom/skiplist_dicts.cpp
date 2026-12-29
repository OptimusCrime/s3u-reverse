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

// ~WCSkipListBase<K, V> (watcom/value_skip_list.h) with the EAX that the
// original leaves: Clear's.
template <typename K, typename V>
std::uint32_t DestroySkipList(SkipNonTempBase* list) {
    StoreOriginalVtable(static_cast<WCSkipListBase<K, V>*>(DictionaryOf<K, V>(list)));
    if (list->count != 0) {
        watcom::ErrorHook(list);
    }
    const std::uint32_t result = list->Clear();
    return result;
}

}  // namespace

std::uint32_t SkipListDestructor_616050(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<SystemWindow*, game::framework::CCDAudio*>(self);
}

// Purpose: the key/value pair at the sound data's effect iterator.
s3re::watcom::KeyValue<std::uint32_t>* SoundEffectDictIter_KeyValue(const s3re::watcom::SkipListIterBase* self, void*) {
    SkipLinks* const node = self->current;
    return node != nullptr ? &SkipNode<KeyValue<std::uint32_t>>::Of(node)->pair : nullptr;
}

S3RE_HOOK(0x00616050, SkipListDestructor_616050, decltype(&SkipListDestructor_616050), Original_SkipListDestructor_616050,
          SkipListDestructor_616050);
using IterPairFn = decltype(&SoundEffectDictIter_KeyValue);
S3RE_HOOK(0x005ffc80, SoundEffectDictIter_KeyValue, IterPairFn, Original_SoundEffectDictIter_KeyValue,
          SoundEffectDictIter_KeyValue);

}  // namespace s3re::watcom
