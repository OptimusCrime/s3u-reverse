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
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/skip_list.h"
#include "watcom/value_skip_list.h"
#include "watcom/error_hook.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall DirectX_CDirectSoundBuffer_Destroy(s3re::game::framework::CDirectSoundBuffer* self, void* edx);  // framework/directx_sound.cpp
void __fastcall Lobby_CLMMessageBlock_Destroy(s3re::game::framework::CLMMessageBlock* self, void* edx);       // net/protocol_messages.cpp
void NoOp();                                                                         // ai/ai_constant_slots.cpp (naked)
}  // namespace s3re::game

namespace s3re::watcom {

// Our replacement called here (S3RE_CALL, game/call.h; skiplist_ops.cpp).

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
    StoreOriginalVtable(reinterpret_cast<WCSkipListBase<K, V>*>(list));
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
std::uint32_t __fastcall SkipListDestructor_5c33e0(s3re::game::framework::EffectBufferDict* self, void*) {
    // The value is a CSoundEffectBuffer (a CDirectSoundBuffer).
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_IntSoundEffectBuffer);
    self->valueSlot.Destroy();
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
    return DestroySkipList<int, HICON__*>(self);
}
std::uint32_t __fastcall SkipListDestructor_472120(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned long, WCPtrSortedVector<game::net::CExecuteType>>(self);
}
std::uint32_t __fastcall SkipListDestructor_472580(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned long, game::net::SyncInfo>(self);
}
std::uint32_t __fastcall SkipListDestructor_472600(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned long, game::net::SyncInfo>(self);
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
    return DestroySkipList<int, HFONT__*>(self);
}
std::uint32_t __fastcall SkipListDestructor_4a8eb0(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<int, HFONT__*>(self);
}
std::uint32_t __fastcall SkipListDestructor_609bb0(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<unsigned, game::framework::CLMMessageBlock>(self);
}
std::uint32_t __fastcall SkipListDestructor_616050(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<HWND__*, game::framework::CCDAudio*>(self);
}
std::uint32_t __fastcall SkipListDestructor_616150(s3re::watcom::SkipNonTempBase* self, void*) {  // (libs-r7) the same body
    return DestroySkipList<HWND__*, game::framework::CCDAudio*>(self);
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
    DestroyVector(&self->last.value, vt::kWCBareVectorBase_String, vt::kWCExcept,
                  sizeof(msvc6::String), [](void* string) {
                      msvc6::String_Destroy(static_cast<msvc6::String*>(string), nullptr);
                  });
    return DestroySkipList<unsigned, WCValOrderedVector<msvc6::String>>(self);
}
std::uint32_t __fastcall SkipListDestructor_472060(s3re::watcom::SkipListDict<s3re::watcom::VectorBase>* self, void*) {
    S3RE_ORIGINAL_VTABLE(self, kWCValSkipListDict_ULongExecuteTypes);
    DestroyVector(&self->last.value, vt::kWCBareVectorBase_voidp, vt::kWCExcept, 0,
                  [](void*) {});
    return DestroySkipList<unsigned long, WCPtrSortedVector<game::net::CExecuteType>>(self);
}
std::uint32_t __fastcall SkipListDestructor_45d580(s3re::watcom::SkipNonTempBase* self, void*) {
    return DestroySkipList<int, HICON__*>(self);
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: each destructor on a random 0x90-byte object with clear, the error
// hook and ~CDirectSoundBuffer replaced by recording stubs (clear returns a
// value fixed per case); compared: the calls, EAX and the object bytes.
// The key/value accessor on iterators with random or null nodes.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kCount = 0x74;                 // the dictionary's node count
constexpr std::uint32_t kPairBuffer = 0x7c;            // the key/value pair's value (CSoundEffectBuffer, CLMMessageBlock)


// The original and ours on a test object's bytes.
struct DestructorCase {
    std::function<std::uint32_t(std::uint8_t*)> original;
    std::function<std::uint32_t(std::uint8_t*)> ours;
};

template <typename Self>
DestructorCase Case(std::uint32_t(__fastcall* original)(Self*, void*), std::uint32_t(__fastcall* ours)(Self*, void*)) {
    return {[original](std::uint8_t* object) { return original(reinterpret_cast<Self*>(object), nullptr); },
            [ours](std::uint8_t* object) { return ours(reinterpret_cast<Self*>(object), nullptr); }};
}

// A function-local table (built on the first call, when the test runs): at
// namespace scope it would copy the Original_ pointers at DLL start-up,
// before the hooks are installed, i.e. the hooked addresses (ours).
const std::vector<DestructorCase>& DestructorCases() {
    static const std::vector<DestructorCase> table = {
        Case(Original_SkipListDestructor_5c3450, &SkipListDestructor_5c3450),
        Case(Original_SkipListDestructor_5ffa60, &SkipListDestructor_5ffa60),
        Case(Original_SkipListDestructor_5ffb60, &SkipListDestructor_5ffb60),
        Case(Original_SkipListDestructor_5ffac0, &SkipListDestructor_5ffac0),
        Case(Original_SkipListDestructor_5ffc00, &SkipListDestructor_5ffc00),
        Case(Original_SkipListDestructor_5c33e0, &SkipListDestructor_5c33e0),
        Case(Original_SkipListDestructor_428120, &SkipListDestructor_428120),
        Case(Original_SkipListDestructor_4283a0, &SkipListDestructor_4283a0),
        Case(Original_SkipListDestructor_457bb0, &SkipListDestructor_457bb0),
        Case(Original_SkipListDestructor_457cb0, &SkipListDestructor_457cb0),
        Case(Original_SkipListDestructor_45d500, &SkipListDestructor_45d500),
        Case(Original_SkipListDestructor_472120, &SkipListDestructor_472120),
        Case(Original_SkipListDestructor_472580, &SkipListDestructor_472580),
        Case(Original_SkipListDestructor_472600, &SkipListDestructor_472600),
        Case(Original_SkipListDestructor_499290, &SkipListDestructor_499290),
        Case(Original_SkipListDestructor_4a6a40, &SkipListDestructor_4a6a40),
        Case(Original_SkipListDestructor_4a6b40, &SkipListDestructor_4a6b40),
        Case(Original_SkipListDestructor_4a6c40, &SkipListDestructor_4a6c40),
        Case(Original_SkipListDestructor_4a6ce0, &SkipListDestructor_4a6ce0),
        Case(Original_SkipListDestructor_4a8e10, &SkipListDestructor_4a8e10),
        Case(Original_SkipListDestructor_4a8eb0, &SkipListDestructor_4a8eb0),
        Case(Original_SkipListDestructor_609bb0, &SkipListDestructor_609bb0),
        Case(Original_SkipListDestructor_616050, &SkipListDestructor_616050),
        Case(Original_SkipListDestructor_616150, &SkipListDestructor_616150),
        Case(Original_SkipListDestructor_609aa0, &SkipListDestructor_609aa0),
        Case(Original_SkipListDestructor_457a90, &SkipListDestructor_457a90),
        Case(Original_SkipListDestructor_499150, &SkipListDestructor_499150),
        Case(Original_SkipListDestructor_457d90, &SkipListDestructor_457d90),
        Case(Original_SkipListDestructor_472060, &SkipListDestructor_472060),
        Case(Original_SkipListDestructor_45d580, &SkipListDestructor_45d580),
    };
    return table;
}

std::uint32_t g_clearResult = 0;

bool CompareDestructor(test::Context& ctx, const DestructorCase& c, int cases) {
    constexpr std::size_t kBytes = 0x90;
    for (int i = 0; i < cases; ++i) {
        std::uint8_t initial[kBytes];
        ctx.rng().Fill(initial, sizeof(initial));
        if (ctx.rng().Chance(1, 2)) {
            std::memset(initial + kCount, 0, 4);
        }
        // The pair's value: a string without a buffer (+0x80) or a vector
        // without a block (+0x84); the emulator specs try full ones.
        std::memset(initial + kPairBuffer + 4, 0, 8);
        g_clearResult = ctx.rng().Next32();
        std::uint8_t a[kBytes], b[kBytes];
        std::memcpy(a, initial, kBytes);
        std::memcpy(b, initial, kBytes);
        std::uint32_t ra = 0, rb = 0;
        std::vector<test::StubCall> callsA, callsB;
        {
            test::CalleeStubs stubs;
            stubs.Install<0, kDictClear>([](game::CGameData*, std::uint32_t, const std::uint32_t*) {
                return g_clearResult;
            });
            stubs.Install<0, kNoOp>();
            stubs.Install<0, kBufferDestroy>();
            stubs.Install<0, kMessageBlockDestroy>();
            stubs.SetWorld(reinterpret_cast<game::CGameData*>(a));
            ra = c.original(a);
            callsA = stubs.Take();
            stubs.SetWorld(reinterpret_cast<game::CGameData*>(b));
            rb = c.ours(b);
            callsB = stubs.Take();
        }
        if (!S3RE_EXPECT_EQ(ra, rb) || !S3RE_EXPECT(callsA == callsB) || !S3RE_EXPECT_MEM_EQ(a, b, kBytes)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return false;
        }
    }
    return true;
}

bool CompareKeyValue(test::Context& ctx, IterPairFn candidate, int cases) {
    for (int i = 0; i < cases; ++i) {
        SkipListIterBase iter;
        ctx.rng().Fill(&iter, sizeof(iter));
        if (ctx.rng().Chance(1, 3)) {
            iter.current = nullptr;
        }
        const SkipListIterBase* const self = &iter;
        if (!S3RE_EXPECT_EQ(Original_SoundEffectDictIter_KeyValue(self, nullptr), candidate(self, nullptr))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            return false;
        }
    }
    return true;
}

// Wrong: the count not checked / the pair 4 bytes off.
std::uint32_t __fastcall WrongDestructor(SkipNonTempBase* self, void*) {
    self->vtable = vt::kWCSkipListBase_UIntUInt;
    const std::uint32_t result = self->Clear();
    self->vtable = vt::kWCExcept;
    return result;
}
KeyValue<std::uint32_t>* __fastcall WrongKeyValue(const SkipListIterBase* self, void*) {
    SkipLinks* const node = self->current;
    return node != nullptr ? reinterpret_cast<KeyValue<std::uint32_t>*>(node - 1) : nullptr;
}

}  // namespace

S3RE_TEST(SoundSkipLists_MatchOriginal) {
    for (const DestructorCase& c : DestructorCases()) {
        if (!CompareDestructor(ctx, c, 200)) {
            return;
        }
    }
    CompareKeyValue(ctx, &SoundEffectDictIter_KeyValue, 1000);
}

S3RE_TEST(SoundSkipLists_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareDestructor(probe, Case(Original_SkipListDestructor_5ffac0, &WrongDestructor), 100);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 2, /*quiet=*/true);
        CompareKeyValue(probe, &WrongKeyValue, 100);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
