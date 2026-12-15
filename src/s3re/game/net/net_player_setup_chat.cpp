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

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/tables.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/wstring.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <intrin.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __fastcall WString_Tidy(::s3re::msvc6::WString* self, void*, std::uint32_t built);  // msvc6/wstring.cpp
void __cdecl Std_Xlen();                                                                 // msvc6/std_xthrow.cpp
std::size_t __cdecl Crt_wcslen(const wchar_t* text);                                     // msvc6/crt_misc.cpp
::s3re::msvc6::WString* __fastcall WString_AssignChars(::s3re::msvc6::WString* self, void*, const std::uint16_t* s,
                                                       std::uint32_t n);  // msvc6/wstring_assign_chars.cpp
}  // namespace s3re::msvc6
namespace s3re::watcom {
struct UShortVectorBase;
UShortVectorBase* __fastcall WCBareVectorBase_UShort_Construct(UShortVectorBase* self, void*,
                                                               std::uint32_t n);  // watcom/ushort_vector.cpp
std::uint32_t __fastcall UShortVector_CopyPart(
    ::s3re::watcom::VectorBase* self, void*, const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t __fastcall UShortVectorBareResize(::s3re::watcom::VectorBase* self, void*,
                                                std::uint32_t n);  // watcom/vector_insert.cpp
std::uint32_t __fastcall UShortVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                              std::uint32_t value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall CSoundData_IsEnabled(const void* self, void*);  // game/sound/sound_data.cpp
std::uint32_t __fastcall DirectX_CPlayer_GetDirectPlayVersion(void* self,
                                                              void*);  // game/framework/directx_play.cpp
std::uint32_t __fastcall CLMPlayerdata_Construct(std::uintptr_t self, void*, std::uint32_t flag, std::uint32_t v1,
                                                 std::uint32_t v2, std::uint32_t v3, std::uint32_t v4,
                                                 std::uint32_t v5, std::uint32_t clanPack,
                                                 std::uint32_t text);  // game/net/net_help_types.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_GetSize(void* self, void*);  // game/net/protocol_messages.cpp
::s3re::game::framework::CMemoryBlock* __fastcall Lobby_CLMGeneric_GetData(
    void* self, void*);                                         // game/net/protocol_messages.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);  // game/framework/folded_getters.cpp
std::uint32_t __fastcall DirectX_CPlayer_SetPlayerData(void* self, void*, std::uint32_t data, std::uint32_t size,
                                                       std::uint32_t flags);  // game/framework/directx_play.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);         // game/net/lobby_memory_block.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::WString;
using watcom::VectorBase;

constexpr std::uintptr_t kWStringTidy = 0x004286d0;         // _Tidy(built)
constexpr std::uintptr_t kWStringGrow = 0x004288a0;         // _Grow(n, trim)
constexpr std::uintptr_t kWStringAssign = 0x00428400;       // assign(x, pos, n)
constexpr std::uintptr_t kWStringAssignChars = 0x004a0f50;  // assign(const ushort*, n)
constexpr std::uintptr_t kWcslen = 0x0061fe1b;
constexpr std::uintptr_t kXlen = 0x0061e4fa;                 // std::_Xlen
constexpr std::uintptr_t kPlusChar = 0x004a1240;             // WString_PlusChar (below)
constexpr std::uintptr_t kIsAttached = 0x005ff4d0;           // CSoundData::IsEnabled (folded: the byte +0xc)
constexpr std::uintptr_t kKeysConstruct = 0x00462df0;        // WCBareVectorBase<ushort>(n)
constexpr std::uintptr_t kKeysCopyPart = 0x004a1350;         // the ushort vector's copy part
constexpr std::uintptr_t kKeysBareResize = 0x00463d30;       // WCBareVectorBase<ushort>::resize
constexpr std::uintptr_t kKeysInsertAt = 0x004a1000;         // WCValOrderedVector<ushort>::insertAt
constexpr std::uintptr_t kDirectPlayVersion = 0x005c0f70;    // DirectX::CPlayer::GetDirectPlayVersion
constexpr std::uintptr_t kPlayerdataConstruct = 0x0049ca80;  // Dirk::priv::CLMPlayerdata(8 values)
constexpr std::uintptr_t kGenericGetSize = 0x006021b0;       // Lobby::CLMGeneric::GetSize
constexpr std::uintptr_t kGenericGetData = 0x00602580;       // Lobby::CLMGeneric::GetData
constexpr std::uintptr_t kGetMember4 = 0x00618250;           // Folded_GetMember4
constexpr std::uintptr_t kSetPlayerData = 0x005c0f50;        // DirectX::CPlayer::SetPlayerData
constexpr std::uintptr_t kGenericDestroy = 0x00602190;       // Lobby::CLMGeneric::~CLMGeneric

constexpr std::uint16_t kKeyClear = 0;
constexpr std::uint16_t kKeyBackspace = 8;
constexpr std::uint32_t kMaxChatChars = 100;
constexpr std::uint32_t kCLMGenericBytes = 0x14;

using Fn0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Fn3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

// assign(x, pos, n) on a 16-bit string.
void Assign(WString* self, const WString* x, std::uint32_t pos, std::uint32_t n) {
    S3RE_CALL(kWStringAssign, msvc6::WString_AssignSubstr)(reinterpret_cast<msvc6::WString*>(self), nullptr,
                                                           reinterpret_cast<const msvc6::WString*>(x), pos, n);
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
    S3RE_CALL(kWStringTidy, msvc6::WString_Tidy)(reinterpret_cast<msvc6::WString*>(s), nullptr, 1);
}

DirkPlayer* Setup(std::uintptr_t self) {
    return reinterpret_cast<DirkPlayer*>(self);
}
VectorBase* Keys(DirkPlayer* setup) {
    return reinterpret_cast<VectorBase*>(setup->unk038);
}

// A key vector constructed empty (WCValOrderedVector<ushort>() inlined):
// the bare base with no room, length and grow step 0, the vtable.
void ConstructKeys(VectorBase* v) {
    S3RE_CALL(kKeysConstruct, watcom::WCBareVectorBase_UShort_Construct)(
        reinterpret_cast<watcom::UShortVectorBase*>(v), nullptr, 0);
    v->length = 0;
    v->grow = 0;
    v->vtable = vtables::kWCValOrderedVector_ushort;
}
// The inlined copy: the copy part, then grow step and length (0 without a
// block).
void CopyKeys(VectorBase* to, const VectorBase* from) {
    S3RE_CALL(kKeysCopyPart, watcom::UShortVector_CopyPart)(reinterpret_cast<watcom::VectorBase*>(to), nullptr,
                                                            reinterpret_cast<const watcom::VectorBase*>(from));
    to->grow = from->grow;
    to->length = to->data != 0 ? from->length : 0;
}

}  // namespace

using ChatLineFn = WString*(__fastcall*)(std::uintptr_t self, void* edx, WString* result);
using PlusCharFn = WString*(__cdecl*)(WString* result, const WString* left, std::uint32_t ch);
using TypeKeyFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t ch);
using TakeKeysFn = VectorBase*(__fastcall*)(std::uintptr_t self, void* edx, VectorBase* result);
using SendSetupFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

WString* __fastcall DirkPlayer_ChatLine(std::uintptr_t self, void* edx, WString* result);
WString* __cdecl WString_PlusChar(WString* result, const WString* left, std::uint32_t ch);
std::uint32_t __fastcall DirkPlayer_TypeChatKey(std::uintptr_t self, void* edx, std::uint32_t ch);
VectorBase* __fastcall DirkPlayer_TakeTypedKeys(std::uintptr_t self, void* edx, VectorBase* result);
std::uint32_t __fastcall DirkPlayer_SendSetup(std::uintptr_t self, void* edx);

S3RE_HOOK(0x0049f620, DirkPlayer_ChatLine, ChatLineFn, Original_DirkPlayer_ChatLine,
          DirkPlayer_ChatLine);
S3RE_HOOK(0x004a1240, WString_PlusChar, PlusCharFn, Original_WString_PlusChar, WString_PlusChar);
S3RE_HOOK(0x0049f750, DirkPlayer_TypeChatKey, TypeKeyFn, Original_DirkPlayer_TypeChatKey,
          DirkPlayer_TypeChatKey);
S3RE_HOOK(0x0049f9d0, DirkPlayer_TakeTypedKeys, TakeKeysFn, Original_DirkPlayer_TakeTypedKeys,
          DirkPlayer_TakeTypedKeys);
S3RE_HOOK(0x0049fdf0, DirkPlayer_SendSetup, SendSetupFn, Original_DirkPlayer_SendSetup,
          DirkPlayer_SendSetup);

// Purpose: A copy of the chat line the player is typing (the game launch
// dialog shows it in the player list and the chat cell).
WString* __fastcall DirkPlayer_ChatLine(std::uintptr_t self, void*, WString* result) {
    const WString& line = Setup(self)->wtext28;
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
    if (static_cast<std::uint32_t>(S3RE_CALL(kWStringGrow, msvc6::WString_Grow)(
            reinterpret_cast<msvc6::WString*>(&local), nullptr, length, 0)) &
        0xff) {
        local.ptr[local.len] = static_cast<std::uint16_t>(ch);
        local.len = length;
        local.ptr[length] = 0;
    }
    InitEmpty(result, local.allocator);
    AssignWhole(result, &local);
    if (local.ptr != nullptr) {
        // (the inlined _Tidy(true) without clearing the dead local)
        std::uint8_t& count = reinterpret_cast<std::uint8_t*>(local.ptr)[-1];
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
std::uint32_t __fastcall DirkPlayer_TypeChatKey(std::uintptr_t self, void*, std::uint32_t ch) {
    DirkPlayer* const setup = Setup(self);
    WString& line = setup->wtext28;
    VectorBase* const keys = Keys(setup);
    const auto key = static_cast<std::uint16_t>(ch);
    const auto localAllocator = static_cast<std::uint8_t>(ch);  // the reused stack slot of the key
    const std::uint32_t keyAddress = Word(&ch);
    if (key == kKeyClear) {
        const std::uint16_t* const text = g_setupWideText.get();
        const std::uint32_t length = static_cast<std::uint32_t>(
            S3RE_CALL(kWcslen, msvc6::Crt_wcslen)(reinterpret_cast<const wchar_t*>(text)));
        S3RE_CALL(kWStringAssignChars, msvc6::WString_AssignChars)(
            reinterpret_cast<msvc6::WString*>(&line), nullptr, reinterpret_cast<const std::uint16_t*>(text),
            length);
        if (S3RE_CALL(kIsAttached, CSoundData_IsEnabled)(setup, nullptr) & 0xff) {
            S3RE_CALL(kKeysBareResize, watcom::UShortVectorBareResize)(reinterpret_cast<watcom::VectorBase*>(keys),
                                                                       nullptr, 0);
            keys->length = 0;
            S3RE_CALL(kKeysInsertAt, watcom::UShortVectorInsertAt)(reinterpret_cast<watcom::VectorBase*>(keys),
                                                                   nullptr, 0, keyAddress);
        }
    } else if (key == kKeyBackspace) {
        const std::uint32_t length = line.len;
        if (length > 0) {
            WString shorter;
            shorter.allocator = localAllocator;
            S3RE_CALL(kWStringTidy, msvc6::WString_Tidy)(reinterpret_cast<msvc6::WString*>(&shorter), nullptr, 0);
            Assign(&shorter, &line, 0, length - 1);
            AssignWhole(&line, &shorter);
            Release(&shorter);
        }
        if (S3RE_CALL(kIsAttached, CSoundData_IsEnabled)(setup, nullptr) & 0xff) {
            S3RE_CALL(kKeysInsertAt, watcom::UShortVectorInsertAt)(reinterpret_cast<watcom::VectorBase*>(keys),
                                                                   nullptr, keys->length, keyAddress);
        }
    } else {
        WString longer;
        S3RE_CALL(kPlusChar, WString_PlusChar)(&longer, &line, ch);
        AssignWhole(&line, &longer);
        Release(&longer);
        if (S3RE_CALL(kIsAttached, CSoundData_IsEnabled)(setup, nullptr) & 0xff) {
            S3RE_CALL(kKeysInsertAt, watcom::UShortVectorInsertAt)(reinterpret_cast<watcom::VectorBase*>(keys),
                                                                   nullptr, keys->length, keyAddress);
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
    return 0;
}

// Purpose: Hands over the keys typed since the last call (to send them to
// the other players) and empties the setup's list.
VectorBase* __fastcall DirkPlayer_TakeTypedKeys(std::uintptr_t self, void*, VectorBase* result) {
    VectorBase* const keys = Keys(Setup(self));
    VectorBase local;
    ConstructKeys(&local);
    CopyKeys(&local, keys);
    S3RE_CALL(kKeysBareResize, watcom::UShortVectorBareResize)(reinterpret_cast<watcom::VectorBase*>(keys),
                                                               nullptr, 0);
    keys->length = 0;
    ConstructKeys(result);
    CopyKeys(result, &local);
    local.vtable = vtables::kWCBareVectorBase_ushort;  // (the destructor; its error hook left out)
    if (local.data != 0) {
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(local.data)));
    }
    return result;
}

// Purpose: Sends the player's setup (race, party, team request, clan and
// name) to the others as the network player's DirectPlay data.
std::uint32_t __fastcall DirkPlayer_SendSetup(std::uintptr_t self, void*) {
    const std::uint32_t entryChain = __readfsdword(0);  // EAX on the early returns (see the header)
    DirkPlayer* const setup = Setup(self);
    if (setup->net_player == 0) {
        return entryChain;
    }
    if (setup->attach_flag == 0) {
        return entryChain & 0xffffff00u;
    }
    const std::uint32_t version = S3RE_CALL(kDirectPlayVersion, DirectX_CPlayer_GetDirectPlayVersion)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(setup->net_player)), nullptr);
    alignas(4) std::uint8_t message[kCLMGenericBytes];
    const std::uint32_t flag = (setup->party70 & 0xffffff00u) | setup->flag54;  // (see the header)
    S3RE_CALL(kPlayerdataConstruct, CLMPlayerdata_Construct)(Word(message), nullptr, flag, setup->value58,
                                                             setup->race6c, setup->party70, setup->request74,
                                                             version, setup->clan, Word(&setup->textBC));
    const std::uint32_t size = S3RE_CALL(kGenericGetSize, Lobby_CLMGeneric_GetSize)(message, nullptr);
    const std::uint32_t block = Word(S3RE_CALL(kGenericGetData, Lobby_CLMGeneric_GetData)(message, nullptr));
    const std::uint32_t data = S3RE_CALL(kGetMember4, Folded_GetMember4)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(block)), nullptr);
    S3RE_CALL(kSetPlayerData, DirectX_CPlayer_SetPlayerData)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(setup->net_player)), nullptr, data, size, 0);
    return S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(message, nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

using test::scene::Put32;
using test::scene::SceneAt;

constexpr std::size_t kSelf = 0x100;         // the DirkPlayer (0xcc bytes)
constexpr std::size_t kResult = 0x300;       // a result string or vector
constexpr std::size_t kOther = 0x340;        // PlusChar's left string
constexpr std::size_t kLineBuffer = 0x800;   // the chat line's block
constexpr std::size_t kOtherBuffer = 0xc00;  // the left string's block
constexpr std::size_t kKeyBlock = 0x1000;    // the key vector's block

// A 16-bit string at `offset` with its block at `block`: none (1 in 6),
// else up to `maxLength` characters, count byte 0 mostly.
void PutWString(test::Rng& rng, std::size_t offset, std::size_t block, std::uint32_t maxLength) {
    std::uint8_t* const scene = test::scene::Current().scene;
    scene[offset] = static_cast<std::uint8_t>(rng.Next32());
    if (rng.Chance(1, 6)) {
        Put32(offset + 4, 0);
        Put32(offset + 8, 0);
        Put32(offset + 12, 0);
        return;
    }
    std::uint32_t length = rng.Below(maxLength + 1);
    if (rng.Chance(1, 4)) {
        length = rng.Chance(1, 2) ? 0 : (rng.Chance(1, 2) ? 99 + rng.Below(4) : 1);
    }
    static constexpr std::uint8_t kCounts[] = {0, 0, 0, 0, 1, 2, 0xfd, 0xfe, 0xff};
    scene[block + 1] = kCounts[rng.Below(sizeof(kCounts))];
    for (std::uint32_t i = 0; i < length; ++i) {
        const auto c = static_cast<std::uint16_t>(rng.Chance(1, 2) ? 'a' + rng.Below(26) : 1 + rng.Below(0xfffe));
        std::memcpy(scene + block + 2 + 2 * i, &c, 2);
    }
    scene[block + 2 + 2 * length] = 0;
    scene[block + 3 + 2 * length] = 0;
    Put32(offset + 4, SceneAt(block + 2));
    Put32(offset + 8, length);
    Put32(offset + 12, length + (rng.Chance(1, 2) ? 0 : rng.Below(8)));
}

// The key vector at kSelf + 0x38: fake vtable, a block of up to 16 keys.
void PutKeys(test::Rng& rng) {
    const std::size_t at = kSelf + 0x38;
    Put32(at, test::scene::ThisVtableAddress());
    const std::uint32_t capacity = rng.Chance(1, 5) ? 0 : 1 + rng.Below(16);
    Put32(at + 8, capacity == 0 ? 0 : SceneAt(kKeyBlock));
    Put32(at + 0xc, capacity);
    const std::uint32_t filled = capacity == 0 ? 0 : rng.Below(capacity + 1);
    Put32(at + 0x10, filled);
    Put32(at + 0x14, rng.Chance(1, 8) ? rng.Below(20) : filled);
    Put32(at + 0x18, rng.Below(8));
}

void Setup(test::Rng& rng) {
    PutWString(rng, kSelf + 0x28, kLineBuffer, 110);
    PutWString(rng, kOther, kOtherBuffer, 40);
    PutKeys(rng);
    std::uint8_t* const scene = test::scene::Current().scene;
    scene[kSelf + 0x0c] = static_cast<std::uint8_t>(rng.Chance(1, 3) ? 0 : rng.Next32());
    Put32(kSelf, rng.Chance(1, 4) ? 0 : SceneAt(0x2000));
    // The string +0xbc (only its address is passed).
}

std::uint32_t RandomKey(test::Rng& rng) {
    const std::uint32_t high = rng.Chance(1, 2) ? 0 : rng.Next32() & 0xffff0000u;
    switch (rng.Below(4)) {
    case 0: return high | kKeyClear;
    case 1: return high | kKeyBackspace;
    default: return high | (rng.Chance(1, 2) ? 'a' + rng.Below(26) : rng.Below(0x10000));
    }
}

struct Functions {
    ChatLineFn chatLine = &DirkPlayer_ChatLine;
    PlusCharFn plusChar = &WString_PlusChar;
    TypeKeyFn typeKey = &DirkPlayer_TypeChatKey;
    TakeKeysFn takeKeys = &DirkPlayer_TakeTypedKeys;
    SendSetupFn sendSetup = &DirkPlayer_SendSetup;
};

enum class Op { ChatLine, PlusChar, TypeKey, TakeKeys, SendSetup };

std::uint32_t RunOp(Op op, const Functions& f, std::uint32_t argument) {
    const std::uintptr_t self = SceneAt(kSelf);
    switch (op) {
    case Op::ChatLine: return Word(f.chatLine(self, nullptr, reinterpret_cast<WString*>(SceneAt(kResult))));
    case Op::PlusChar:
        return Word(f.plusChar(reinterpret_cast<WString*>(SceneAt(kResult)),
                               reinterpret_cast<const WString*>(SceneAt(kOther)), argument));
    case Op::TypeKey: f.typeKey(self, nullptr, argument); return 0;
    case Op::TakeKeys: return Word(f.takeKeys(self, nullptr, reinterpret_cast<VectorBase*>(SceneAt(kResult))));
    case Op::SendSetup: return f.sendSetup(self, nullptr);
    }
    return 0;
}

int Compare(test::Context& ctx, const Functions& ours, int cases) {
    const Functions original{Original_DirkPlayer_ChatLine, Original_WString_PlusChar,
                             Original_DirkPlayer_TypeChatKey, Original_DirkPlayer_TakeTypedKeys,
                             Original_DirkPlayer_SendSetup};
    static constexpr Op kOps[] = {Op::ChatLine, Op::PlusChar, Op::TypeKey, Op::TypeKey, Op::TakeKeys, Op::SendSetup};
    static const char* const kNames[] = {"ChatLine", "PlusChar", "TypeChatKey", "TakeTypedKeys", "SendSetup"};
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(0x04, 1);  // the vectors' "length changed" slot
    state.thisResult = [](int, std::uint32_t, std::uint32_t*) { return test::scene::Current().rng.Next32(); };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        const Op op = kOps[rng.Below(sizeof(kOps) / sizeof(kOps[0]))];
        rng.Fill(state.scene, test::scene::kSceneBytes);
        Setup(rng);
        std::memcpy(initial.data(), state.scene, initial.size());
        const std::uint32_t argument = RandomKey(rng);
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        // A failed allocation in the string code crashes both (a null
        // buffer written); then the original's frame unwinds its locals and
        // ours doesn't, so only the vector code gets failures.
        if (op == Op::TakeKeys && rng.Chance(1, 4)) {
            options.failAllocation = static_cast<int>(rng.Below(3));
        }
        const auto run = [&](const Functions& f) {
            test::CalleeStubs stubs;
            const auto random = [](CGameData*, std::uint32_t, const std::uint32_t*) {
                return test::scene::Current().rng.Next32();
            };
            stubs.Install<0, kIsAttached>(random);
            stubs.Install<0, kDirectPlayVersion>(random);
            stubs.Install<8, kPlayerdataConstruct>(random);
            stubs.Install<0, kGenericGetSize>(random);
            stubs.Install<0, kGenericGetData>([](CGameData*, std::uint32_t, const std::uint32_t*) {
                return SceneAt(0x3000 + 4 * test::scene::Current().rng.Below(16));
            });
            stubs.Install<3, kSetPlayerData>(random);
            stubs.Install<0, kGenericDestroy>(random);
            return test::scene::Run(initial.data(), options, [&] { return RunOp(op, f, argument); }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        const std::uint32_t mask = op == Op::TypeKey ? 0 : 0xffffffffu;
        if (!test::scene::Same(ctx, a, b, mask, kNames[static_cast<int>(op)], i)) {
            ++failures;
        }
    }
    state.thisResult = nullptr;
    return failures;
}

// Wrong: compares the whole dword with the clear and backspace keys.
std::uint32_t __fastcall WrongTypeKey(std::uintptr_t self, void* edx, std::uint32_t ch) {
    if ((ch & 0xffff) <= kKeyBackspace && ch > 0xffff) {
        WString& line = reinterpret_cast<DirkPlayer*>(self)->wtext28;
        WString longer;
        WString_PlusChar(&longer, &line, ch);
        AssignWhole(&line, &longer);
        Release(&longer);
        return 0;
    }
    return DirkPlayer_TypeChatKey(self, edx, ch);
}
// Wrong: the member keeps its length.
VectorBase* __fastcall WrongTakeKeys(std::uintptr_t self, void* edx, VectorBase* result) {
    VectorBase* const keys = reinterpret_cast<VectorBase*>(reinterpret_cast<DirkPlayer*>(self)->unk038);
    const std::uint32_t length = keys->length;
    DirkPlayer_TakeTypedKeys(self, edx, result);
    keys->length = length;
    return result;
}
// Wrong: the appended character loses its high byte.
WString* __cdecl WrongPlusChar(WString* result, const WString* left, std::uint32_t ch) {
    return WString_PlusChar(result, left, ch & 0xff);
}
// Wrong: the flag is sent as a clean byte.
std::uint32_t __fastcall WrongSendSetup(std::uintptr_t self, void* edx) {
    DirkPlayer* const setup = reinterpret_cast<DirkPlayer*>(self);
    const std::uint32_t party = setup->party70;
    setup->party70 &= 0xff;
    const std::uint32_t result = DirkPlayer_SendSetup(self, edx);
    setup->party70 = party;
    return result;
}

}  // namespace

S3RE_TEST(NetPlayerSetupChat_MatchOriginal) {
    S3RE_EXPECT_EQ(Compare(ctx, Functions{}, 6000), 0);
}

S3RE_TEST(NetPlayerSetupChat_ComparisonDetectsWrongImplementation) {
    Functions a;
    a.typeKey = &WrongTypeKey;
    Functions b;
    b.takeKeys = &WrongTakeKeys;
    Functions c;
    c.plusChar = &WrongPlusChar;
    Functions d;
    d.sendSetup = &WrongSendSetup;
    for (const Functions& wrong : {a, b, c, d}) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        S3RE_EXPECT(Compare(probe, wrong, 6000) > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
