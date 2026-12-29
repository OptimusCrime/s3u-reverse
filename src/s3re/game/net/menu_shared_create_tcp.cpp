// CMenuSharedData::RequestCreateSessionTCP (0x00467c80, Dirk\MenuShared.cpp;
// was Menu_sub_467c80; r18-part3). thiscall (gameName, playerName) ret 8;
// the other host path of CGameSetupDialog::OnOk 0x488300.
//
//   Lock 0x467290; builds a std::string from "" (texts::kEmpty) the way the
//   inlined string(const char*) does it: the by-value argument string
//   _Tidy(false) 0x402170; a temporary _Tidy(false) and assign(ptr, n)
//   0x4021c0 with strlen; a second temporary _Tidy(false), assign(temp, 0,
//   -1) 0x401d60; the argument assign(second, 0, npos) 0x401d60; the second
//   _Tidy(true); the first destroyed inline (the reference count byte before
//   its characters: 0 or 0xff -> operator delete 0x61e4ef of the block, else
//   decremented; then ptr, len, res 0). All three strings take their
//   allocator byte from the low byte of playerName (the compiler reads an
//   uninitialized allocator from that stack slot).
//   Then a local CTCPConnectionShortcut constructed from that string (ctor
//   0x5bacb0, the string by value, ret 0x10), the shared data's current
//   shortcut +0x7c assigned from the ctor's EAX (operator= 0x5ba9c0), the
//   local destroyed (0x5ba7b0), RequestCreateSession(gameName, playerName)
//   0x467900, Unlock 0x4672b0. EAX: Unlock's.
//
// Known difference (uninitialized stack data, docs/reimplementation_notes.md):
// the by-value string's first dword holds the allocator byte plus three
// uninitialized stack bytes in the original; ours are 0. The constructor
// never reads them (the allocator is empty). The test masks them.

#include "game/framework/running_session.h"
#include "game/call.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
s3re::game::framework::CConnectionShortcut* __fastcall DirectX_CTCPConnectionShortcut_Construct(
    s3re::game::framework::CConnectionShortcut* self, void*, msvc6::String host);  // game/framework/directx_netsession_game.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kLock = 0x00467290;                 // CMenuSharedData::Lock
constexpr std::uintptr_t kUnlock = 0x004672b0;               // CMenuSharedData::Unlock
constexpr std::uintptr_t kRequestCreateSession = 0x00467900;  // CMenuSharedData::RequestCreateSession
constexpr std::uintptr_t kTcpShortcutConstruct = 0x005bacb0;  // DirectX::CTCPConnectionShortcut(string)
constexpr std::uintptr_t kShortcutAssign = 0x005ba9c0;        // DirectX::CConnectionShortcut::operator=
constexpr std::uintptr_t kShortcutDestroy = 0x005ba7b0;       // ~CConnectionShortcut
constexpr std::uintptr_t kStringTidy = 0x00402170;            // std::string::_Tidy(built)

constexpr std::uint32_t kCurrentShortcut = 0x7c;  // CMenuSharedData: the current connection shortcut
constexpr std::uint32_t kShortcutBytes = 0x40;    // a CConnectionShortcut (local)
constexpr std::uint8_t kSharedRefMax = 0xff;      // reference count byte: shared for ever

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);

// An empty string object as the compiler lays it out before _Tidy.
msvc6::String NewString(std::uint8_t allocator) {
    msvc6::String s{};
    s.allocator = allocator;
    return s;
}

// The inlined ~string of the first temporary (0x467d6c..0x467d99).
void DestroyInline(msvc6::String& s) {
    if (s.ptr != nullptr) {
        auto* const count = &s.ReferenceCount();
        if (*count == 0 || *count == kSharedRefMax) {
            msvc6::GameOperatorDelete(count);
        } else {
            --*count;
        }
    }
    s.ptr = nullptr;
    s.len = 0;
    s.res = 0;
}

}  // namespace

using RequestCreateSessionTcpFn = std::uint32_t(__fastcall*)(MenuSharedData* self, void* edx,
                                                             const msvc6::String* gameName,
                                                             const msvc6::String* playerName);

std::uint32_t __fastcall CMenuSharedData_RequestCreateSessionTCP(MenuSharedData* self, void* edx, const s3re::msvc6::String* gameName,
                                                                 const s3re::msvc6::String* playerName);

S3RE_HOOK(0x00467c80, CMenuSharedData_RequestCreateSessionTCP, decltype(&CMenuSharedData_RequestCreateSessionTCP),
          Original_CMenuSharedData_RequestCreateSessionTCP, CMenuSharedData_RequestCreateSessionTCP);

namespace {

std::uint32_t RequestCreateSessionTcp(MenuSharedData* self, const msvc6::String* gameName, const msvc6::String* playerName,
                                      std::uint8_t allocator) {
    (self)->Lock();
    // 0x467ca2: string(""), built into the by-value argument.
    msvc6::String name = NewString(allocator);
    name.Tidy(0);
    msvc6::String chars = NewString(allocator);
    chars.Tidy(0);
    const char* const empty = texts::kEmpty.c_str();
    (&chars)
        ->AssignChars(empty, static_cast<std::uint32_t>(std::strlen(empty)));
    msvc6::String copy = NewString(allocator);
    copy.Tidy(0);
    (&copy)
        ->AssignSubstr(&chars, 0, 0xffffffffu);
    (&name)
        ->AssignSubstr(&copy, 0, g_stringNpos.get());
    copy.Tidy(1);
    DestroyInline(chars);
    // 0x467d9d: the shortcut made current.
    msvc6::ObjectBytes<framework::CConnectionShortcut> shortcut{};
    const framework::CConnectionShortcut* const made =
        S3RE_CALL(kTcpShortcutConstruct, DirectX_CTCPConnectionShortcut_Construct)(
            shortcut.get(), nullptr, name);
    self->shortcut->Assign(made);
    shortcut->Destroy();
    (self)->RequestCreateSession(gameName, playerName);
    return (self)->Unlock();
}

}  // namespace

// Purpose: Hosts a new multiplayer game over TCP/IP: makes a TCP connection
// shortcut (no address: this machine) the current one, then requests the
// session as for the other connection types.
std::uint32_t __fastcall CMenuSharedData_RequestCreateSessionTCP(MenuSharedData* self, void*, const s3re::msvc6::String* gameName,
                                                                 const s3re::msvc6::String* playerName) {
    // The shortcut's string allocator byte: the low byte of playerName's
    // address (a leftover register value in the original).
    return RequestCreateSessionTcp(self, gameName, playerName,
                                   msvc6::AllocatorByteFrom(playerName));
}

}  // namespace s3re::game
