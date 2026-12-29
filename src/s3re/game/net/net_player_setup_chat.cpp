// Dirk\nethelp.cpp (wip/net-r16): DirkPlayer's chat line and its
// player data message (layout in game/ui/game_settings_layout.h; the 16-bit
// string at +0x28 is the line being typed in the game launch dialog, the
// Watcom vector of 16-bit keys at +0x38 holds the keys typed since they were
// last sent). thiscall unless noted; the 16-bit strings are MSVC 6
// std::basic_string<unsigned short> (msvc6/wstring.h), their members called
// through their S3.EXE addresses.
//
// Dirk::CPlayer::ChatLine (0x0049f620; was Net_sub_49f620): (WString*
//   result) ret 4: result = a copy of +0x28 (allocator byte, then the
//   inlined assign(+0x28, 0, npos): shares the buffer when it can). EAX =
//   result.
// WString_PlusChar (0x004a1240; was Net_sub_4a1240; operator+(const
//   wstring&, unsigned short)): cdecl (result, left, ch): a local copy of
//   left (allocator byte from left; assign 0x428400), _Xlen when the length
//   is npos - 1 or more, _Grow(len + 1, 0) and on success ch and a zero
//   appended; result = the local (assign; it shares the local's buffer),
//   then the local's buffer released (inlined _Tidy(true)). EAX = result.
// Dirk::CPlayer::TypeChatKey (0x0049f750; was Net_sub_49f750): (ch) ret
//   4: 0 clears the line (assign of the text 0x7a8248) and, when the setup
//   is attached (CSoundData::IsEnabled 0x5ff4d0 on it, the folded getter of
//   the byte +0xc), empties the key vector (bare resize 0x463d30(0), length
//   0) and inserts the key at 0; 8 (backspace) removes the last character
//   when the line isn't empty (through a local: assign(line, 0, len - 1),
//   line = local) and, attached, appends the key to the vector; any other
//   key appends it to the line (WString_PlusChar) and, attached, to the
//   vector. Then the line keeps its last 100 characters at most (a local
//   substring, assigned back, released). The locals' allocator bytes are
//   the key's low byte (a stack slot the compiler reused). EAX: left over,
//   no caller reads it (0x47130d, 0x48d829 jump to code that sets EAX).
// Dirk::CPlayer::TakeTypedKeys (0x0049f9d0; was Dirk::CPlayer::
//   TakeVector38): (hidden result vector*) ret 4: a local copy of the key
//   vector (WCBareVectorBase<ushort>(0) 0x462df0, copy part 0x4a1350, the
//   grow step and the length), the member emptied (bare resize 0x463d30(0),
//   length 0), the result built from the local the same way, the local's
//   block freed. EAX = result.
// Dirk::CPlayer::SendSetup (0x0049fdf0; was Net_sub_49fdf0): with a
//   network player (+0) and attached (+0xc): a local CLMPlayerdata(flag54,
//   value58, race6c, party70, request74, the player's DirectPlay version
//   0x5c0f70, clan +0xb8, &textBC +0xbc) 0x49ca80, then net player->
//   SetPlayerData(GetData()->+4 0x618250, GetSize(), 0) 0x5c0f50 and the
//   local destroyed (~CLMGeneric 0x602190). The flag's dword carries the
//   upper bytes of +0x70 (MSVC loaded the byte into CL after pushing ECX =
//   +0x70); CLMPlayerdata writes only its low byte. EAX: ~CLMGeneric's;
//   without a network player the SEH chain head read at entry, not attached
//   that value with its low byte replaced by the flag byte (0).

#include "common/word_size.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/sound/sound_layout.h"
#include "game/tables.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "msvc6/wstring.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __cdecl Std_Xlen();                                                                 // msvc6/std_xthrow.cpp
std::size_t __cdecl Crt_wcslen(const char16_t* text);                                     // msvc6/crt_misc.cpp
}  // namespace s3re::msvc6
namespace s3re::watcom {
std::uint32_t __fastcall UShortVector_CopyPart(
    ::s3re::watcom::VectorBase* self, void*, const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t __fastcall UShortVectorBareResize(::s3re::watcom::VectorBase* self, void*,
                                                std::uint32_t n);  // watcom/vector_insert.cpp
std::uint32_t __fastcall UShortVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                              const void* value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom
namespace s3re::game {
framework::CLMGeneric* __fastcall CLMPlayerdata_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t flag, std::uint32_t v1,
                                                 std::uint32_t v2, std::uint32_t v3, std::uint32_t v4,
                                                 std::uint32_t v5, std::uint32_t clanPack,
                                                 const msvc6::String* text);  // game/net/net_help_types.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::WString;
using watcom::VectorBase;

constexpr std::uintptr_t kWcslen = 0x0061fe1b;
constexpr std::uintptr_t kXlen = 0x0061e4fa;                 // std::_Xlen
constexpr std::uintptr_t kPlusChar = 0x004a1240;             // WString_PlusChar (below)
constexpr std::uintptr_t kIsAttached = 0x005ff4d0;           // CSoundData::IsEnabled (folded: the byte +0xc)
constexpr std::uintptr_t kKeysCopyPart = 0x004a1350;         // the ushort vector's copy part
constexpr std::uintptr_t kKeysBareResize = 0x00463d30;       // WCBareVectorBase<ushort>::resize
constexpr std::uintptr_t kKeysInsertAt = 0x004a1000;         // WCValOrderedVector<ushort>::insertAt
constexpr std::uintptr_t kDirectPlayVersion = 0x005c0f70;    // DirectX::CPlayer::GetDirectPlayVersion
constexpr std::uintptr_t kPlayerdataConstruct = 0x0049ca80;  // Dirk::priv::CLMPlayerdata(8 values)
constexpr std::uintptr_t kGenericGetSize = 0x006021b0;       // Lobby::CLMGeneric::GetSize
constexpr std::uintptr_t kGenericGetData = 0x00602580;       // Lobby::CLMGeneric::GetData
constexpr std::uintptr_t kSetPlayerData = 0x005c0f50;        // DirectX::CPlayer::SetPlayerData
constexpr std::uintptr_t kGenericDestroy = 0x00602190;       // Lobby::CLMGeneric::~CLMGeneric

constexpr char16_t kKeyClear = 0;
constexpr char16_t kKeyBackspace = 8;
constexpr std::uint32_t kMaxChatChars = 100;

// assign(x, pos, n) on a 16-bit string.
void Assign(WString* self, const WString* x, std::uint32_t pos, std::uint32_t n) {
    self->AssignSubstr(x, pos, n);
}
// The inlined assign(const wstring&): assign(x, 0, npos).
void AssignWhole(WString* self, const WString* x) {
    Assign(self, x, 0, g_wstringNpos.get());
}
// An empty string with the given allocator byte (the inlined constructor).
void InitEmpty(WString* s, std::uint8_t allocator) {
    s->allocator = allocator;
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}
// The inlined destructor: _Tidy(true) (one reference less, or freed).
void Release(WString* s) {
    s->Tidy(1);
}

DirkPlayer* Setup(DirkPlayer* self) {
    return self;
}
VectorBase* Keys(DirkPlayer* setup) {
    return &setup->keys;
}

using KeyVector = watcom::WCValOrderedVector<unsigned short>;

// The inlined copy: the copy part, then grow step and length (0 without a
// block).
void CopyKeys(VectorBase* to, const VectorBase* from) {
    S3RE_CALL(kKeysCopyPart, watcom::UShortVector_CopyPart)(to, nullptr,
                                                            from);
    to->grow = from->grow;
    to->length = to->data != 0 ? from->length : 0;
}

}  // namespace

using ChatLineFn = WString*(__fastcall*)(DirkPlayer* self, void* edx, WString* result);
using TypeKeyFn = std::uint32_t(__fastcall*)(DirkPlayer* self, void* edx, std::uint32_t ch);
using TakeKeysFn = VectorBase*(__fastcall*)(DirkPlayer* self, void* edx, VectorBase* result);
using SendSetupFn = std::uint32_t(__fastcall*)(DirkPlayer* self, void* edx);

WString* __fastcall DirkPlayer_ChatLine(DirkPlayer* self, void* edx, WString* result);
WString* __cdecl WString_PlusChar(WString* result, const WString* left, std::uint32_t ch);
void __fastcall DirkPlayer_TypeChatKey(DirkPlayer* self, void* edx, std::uint32_t ch);
VectorBase* __fastcall DirkPlayer_TakeTypedKeys(DirkPlayer* self, void* edx, VectorBase* result);
void __fastcall DirkPlayer_SendSetup(DirkPlayer* self, void* edx);

S3RE_HOOK(0x0049f620, DirkPlayer_ChatLine, decltype(&DirkPlayer_ChatLine), Original_DirkPlayer_ChatLine,
          DirkPlayer_ChatLine);
using PlusCharFn = decltype(&WString_PlusChar);
S3RE_HOOK(0x004a1240, WString_PlusChar, PlusCharFn, Original_WString_PlusChar, WString_PlusChar);
S3RE_HOOK(0x0049f750, DirkPlayer_TypeChatKey,decltype(&DirkPlayer_TypeChatKey), Original_DirkPlayer_TypeChatKey,
          DirkPlayer_TypeChatKey);
S3RE_HOOK(0x0049f9d0, DirkPlayer_TakeTypedKeys, decltype(&DirkPlayer_TakeTypedKeys), Original_DirkPlayer_TakeTypedKeys,
          DirkPlayer_TakeTypedKeys);
S3RE_HOOK(0x0049fdf0, DirkPlayer_SendSetup,decltype(&DirkPlayer_SendSetup), Original_DirkPlayer_SendSetup,
          DirkPlayer_SendSetup);

// Purpose: A copy of the chat line the player is typing (the game launch
// dialog shows it in the player list and the chat cell).
WString* __fastcall DirkPlayer_ChatLine(DirkPlayer* self, void*, WString* result) {
    const WString& line = self->wtext28;
    InitEmpty(result, line.allocator);
    AssignWhole(result, &line);
    return result;
}

// Purpose: Standard 16-bit string: string + one character as a new string
// (a typed key appended to the chat line).
WString* __cdecl WString_PlusChar(WString* result, const WString* left, std::uint32_t ch) {
    WString local;
    InitEmpty(&local, left->allocator);
    Assign(&local, left, 0, g_wstringNpos.get());
    if (0xFFFFFFFFu - local.len <= 1) {
        S3RE_CALL(kXlen, msvc6::Std_Xlen)();
    }
    const std::uint32_t length = local.len + 1;
    if (static_cast<std::uint32_t>((&local)->Grow(length, 0)) & 0xff) {
        local.ptr[local.len] = static_cast<char16_t>(ch);
        local.len = length;
        local.ptr[length] = 0;
    }
    InitEmpty(result, local.allocator);
    AssignWhole(result, &local);
    if (local.ptr != nullptr) {
        // (the inlined _Tidy(true) without clearing the dead local)
        std::uint8_t& count = local.ReferenceCount();
        if (count != 0 && count != 0xff) {
            --count;
        } else {
            msvc6::GameOperatorDelete(local.ptr - 1);
        }
    }
    return result;
}

// Purpose: A key typed into the chat line of the game launch dialog: clear,
// backspace or a character; an attached player also collects the keys to
// send them to the others. The line keeps its last 100 characters.
void __fastcall DirkPlayer_TypeChatKey(DirkPlayer* self, void*, std::uint32_t ch) {
    DirkPlayer* const setup = self;
    WString& line = setup->wtext28;
    VectorBase* const keys = Keys(setup);
    const auto key = static_cast<char16_t>(ch);
    const auto localAllocator = static_cast<std::uint8_t>(ch);  // the reused stack slot of the key
    if (key == kKeyClear) {
        const char16_t* const text = g_setupWideText.get();
        const std::uint32_t length = static_cast<std::uint32_t>(
            S3RE_CALL(kWcslen, msvc6::Crt_wcslen)(text));
        (&line)->AssignChars(text, length);
        if (setup->IsLocal() != 0) {
            S3RE_CALL(kKeysBareResize, watcom::UShortVectorBareResize)(keys,
                                                                       nullptr, 0);
            keys->length = 0;
            S3RE_CALL(kKeysInsertAt, watcom::UShortVectorInsertAt)(keys,
                                                                   nullptr, 0, &ch);
        }
    } else if (key == kKeyBackspace) {
        const std::uint32_t length = line.len;
        if (length > 0) {
            WString shorter;
            shorter.allocator = localAllocator;
            (&shorter)->Tidy(0);
            Assign(&shorter, &line, 0, length - 1);
            AssignWhole(&line, &shorter);
            Release(&shorter);
        }
        if (setup->IsLocal() != 0) {
            S3RE_CALL(kKeysInsertAt, watcom::UShortVectorInsertAt)(keys,
                                                                   nullptr, keys->length, &ch);
        }
    } else {
        WString longer;
        S3RE_CALL(kPlusChar, WString_PlusChar)(&longer, &line, ch);
        AssignWhole(&line, &longer);
        Release(&longer);
        if (setup->IsLocal() != 0) {
            S3RE_CALL(kKeysInsertAt, watcom::UShortVectorInsertAt)(keys,
                                                                   nullptr, keys->length, &ch);
        }
    }
    // 0x49f88c: the last 100 characters at most.
    const std::uint32_t length = line.len;
    const std::uint32_t count = length < kMaxChatChars ? length : kMaxChatChars;
    const std::uint32_t start = static_cast<std::int32_t>(length - kMaxChatChars) >= 0 ? length - kMaxChatChars : 0;
    WString tail;
    InitEmpty(&tail, localAllocator);
    Assign(&tail, &line, start, count);
    AssignWhole(&line, &tail);
    Release(&tail);
}

// Purpose: Hands over the keys typed since the last call (to send them to
// the other players) and empties the setup's list.
VectorBase* __fastcall DirkPlayer_TakeTypedKeys(DirkPlayer* self, void*, VectorBase* result) {
    VectorBase* const keys = Keys(self);
    KeyVector local(0, 0);
    CopyKeys(local.Plain(), keys);
    S3RE_CALL(kKeysBareResize, watcom::UShortVectorBareResize)(keys,
                                                               nullptr, 0);
    keys->length = 0;
    ::new (static_cast<void*>(result)) KeyVector(0, 0);
    CopyKeys(result, local.Plain());
    return result;
}

// Purpose: Sends the player's setup (race, party, team request, clan and
// name) to the others as the network player's DirectPlay data.
void __fastcall DirkPlayer_SendSetup(DirkPlayer* self, void*) {
    DirkPlayer* const setup = self;
    if (setup->net_player == nullptr) {
        return;
    }
    if (setup->is_local == 0) {
        return;
    }
    const std::uint32_t version = setup->net_player->GetDirectPlayVersion();
    msvc6::ObjectBytes<framework::CLMGeneric> message;
    const std::uint32_t flag = (setup->party70 & 0xffffff00u) | setup->flag54;  // (see the header)
    S3RE_CALL(kPlayerdataConstruct, CLMPlayerdata_Construct)(
        message.get(), nullptr, flag, setup->value58, setup->race6c, setup->party70,
        setup->request74, version, setup->clan, &setup->textBC);
    const std::uint32_t size = message->GetSize();
    framework::CMemoryBlock* const block = message->GetData();
    const std::uint8_t* const data = block->GetData();
    setup->net_player->SetPlayerData(data, size, 0);
    message->Destroy();
}

}  // namespace s3re::game
