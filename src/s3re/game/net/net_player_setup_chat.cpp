// Dirk\nethelp.cpp (wip/net-r16): DirkPlayer's chat line and its
// player data message (layout in game/ui/game_settings_layout.h; the 16-bit
// string at +0x28 is the line being typed in the game launch dialog, the
// Watcom vector of 16-bit keys at +0x38 holds the keys typed since they were
// last sent). thiscall unless noted; the 16-bit strings are MSVC 6
// std::basic_string<unsigned short> (msvc6/wstring.h), their members called
// through their S3.EXE addresses.
//
// Dirk::CPlayer::ChatLine (0x0049f620; was Net_sub_49f620): (WString*
//   result) ret 4: result = a copy of +0x28. EAX =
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
//   substring, assigned back, released). EAX: left over,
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

#include "game/net/lobby_message_classes.h"
#include "common/word_size.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/sound/sound_layout.h"
#include "game/tables.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "msvc6/wstring.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here.
namespace s3re::msvc6 {
void Std_Xlen();                                                                 // msvc6/std_xthrow.cpp
std::size_t Crt_wcslen(const char16_t* text);                                     // msvc6/crt_misc.cpp
}  // namespace s3re::msvc6
namespace s3re::watcom {
std::uint32_t UShortVector_CopyPart(
    ::s3re::watcom::VectorBase* self, const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
std::uint32_t UShortVectorBareResize(::s3re::watcom::VectorBase* self,
                                     std::uint32_t n);  // watcom/vector_insert.cpp
std::uint32_t UShortVectorInsertAt(::s3re::watcom::VectorBase* self, std::int32_t index,
                                   const void* value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom
namespace s3re::game {
}  // namespace s3re::game

namespace s3re::game {

namespace {

using msvc6::WString;
using watcom::VectorBase;

constexpr char16_t kKeyClear = 0;
constexpr char16_t kKeyBackspace = 8;
constexpr std::uint32_t kMaxChatChars = 100;

// assign(x, pos, n) on a 16-bit string.
void AssignPart(WString* self, const WString* x, std::uint32_t pos, std::uint32_t n) {
    self->AssignSubstr(x, pos, n);
}
// The inlined assign(const wstring&): assign(x, 0, npos).
void AssignWhole(WString* self, const WString* x) {
    AssignPart(self, x, 0, g_wstringNpos.get());
}
void InitEmpty(WString* s) {
    s->ptr = nullptr;
    s->len = 0;
    s->res = 0;
}

}  // namespace

WString* WString_PlusChar(WString* result, const WString* left, std::uint32_t ch);

S3RE_METHOD(0x0049f620, DirkPlayer::ChatLine);
S3RE_FUNCTION(0x004a1240, WString_PlusChar);
S3RE_METHOD(0x0049f750, DirkPlayer::TypeChatKey);
S3RE_METHOD(0x0049f9d0, DirkPlayer::TakeTypedKeys);
S3RE_METHOD(0x0049fdf0, DirkPlayer::SendSetup);

// Purpose: A copy of the chat line the player is typing (the game launch
// dialog shows it in the player list and the chat cell).
WString* DirkPlayer::ChatLine(WString* result) {
    *result = wtext28;
    return result;
}

// Purpose: Standard 16-bit string: string + one character as a new string
// (a typed key appended to the chat line).
WString* WString_PlusChar(WString* result, const WString* left, std::uint32_t ch) {
    WString local;
    InitEmpty(&local);
    AssignPart(&local, left, 0, g_wstringNpos.get());
    if (0xFFFFFFFFu - local.len <= 1) {
        msvc6::Std_Xlen();
    }
    const std::uint32_t length = local.len + 1;
    if (static_cast<std::uint32_t>((&local)->Grow(length, 0)) & 0xff) {
        local.ptr[local.len] = static_cast<char16_t>(ch);
        local.len = length;
        local.ptr[length] = 0;
    }
    InitEmpty(result);
    AssignWhole(result, &local);
    return result;
}

// Purpose: A key typed into the chat line of the game launch dialog: clear,
// backspace or a character; an attached player also collects the keys to
// send them to the others. The line keeps its last 100 characters.
void DirkPlayer::TypeChatKey(std::uint32_t ch) {
    const auto key = static_cast<char16_t>(ch);
    if (key == kKeyClear) {
        wtext28 = &g_setupWideText.get()[0];
        if (IsLocal() != 0) {
            keys.Clear();
        }
    } else if (key == kKeyBackspace) {
        if (wtext28.len > 0) {
            WString shorter;
            shorter.AssignSubstr(&wtext28, 0, wtext28.len - 1);
            wtext28 = shorter;
        }
    } else {
        WString longer;
        WString_PlusChar(&longer, &wtext28, key);
        wtext28 = longer;
    }
    if (IsLocal() != 0) {
        keys.Append(key);
    }
    if (wtext28.len > kMaxChatChars) {  // only the last characters are kept
        WString tail;
        tail.AssignSubstr(&wtext28, wtext28.len - kMaxChatChars, kMaxChatChars);
        wtext28 = tail;
    }
}

// Purpose: Hands over the keys typed since the last call (to send them to
// the other players) and empties the setup's list.
watcom::WCValOrderedVector<unsigned short> DirkPlayer::TakeTypedKeys() {
    watcom::WCValOrderedVector<unsigned short> taken(keys);
    keys.Clear();
    return taken;
}

// Purpose: Sends the player's setup (race, party, team request, clan and
// name) to the others as the network player's DirectPlay data.
void DirkPlayer::SendSetup() {
    DirkPlayer* const setup = this;
    if (setup->net_player == nullptr) {
        return;
    }
    if (setup->is_local == 0) {
        return;
    }
    const std::uint32_t version = setup->net_player->GetDirectPlayVersion();
    const std::uint32_t flag = (setup->party70 & 0xffffff00u) | setup->flag54;  // (see the header)
    lobby::CLMPlayerdata message(flag, setup->value58, setup->race6c, setup->party70,
        setup->request74, version, setup->clan, &setup->textBC);
    const std::uint32_t size = message.GetSize();
    framework::CMemoryBlock* const block = message.GetData();
    const std::uint8_t* const data = block->GetData();
    setup->net_player->SetPlayerData(data, size, 0);
}

}  // namespace s3re::game
