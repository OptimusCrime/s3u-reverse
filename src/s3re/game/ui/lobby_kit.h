#pragma once

// Shared pieces for the lobby manager and lobby dialog members of r20-part2
// (Menus::priv::CLobbyManager, Dirk\LobbyManager.cpp; CLobbyDialog,
// Dirk\LobbyDialogs.cpp): the manager's field offsets (as in
// lobby_manager_members.cpp's header), thiscall helpers, the inlined
// "empty string" constructions and, for the tests (test/scene.h), a
// recorder for the strings and groups the code hands to faked callees.

#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/net/lobby_client_layout.h"
#include "msvc6/string.h"
#include "test/scene.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game::ui::lobby {

using msvc6::String;
using Dword = std::uint32_t;

// The lobby client's records (namespace s3re::game::lobby).
using game::lobby::ChatMessage;
using game::lobby::ChatMessageVector;
using game::lobby::Group;
using game::lobby::GroupRecord;
using game::lobby::GroupVector;
using game::lobby::LobbyClient;
using game::lobby::Player;
using game::lobby::PlayerVector;
using game::lobby::PrivateChat;
using game::lobby::PrivateChatVector;
using game::lobby::StatusMessage;

// Menus::priv::CLobbyManager fields (layout: lobby_manager_members.cpp).
namespace manager {
constexpr std::uint32_t kClient = 0x4;        // LobbyClient::CLobbyClient*
constexpr std::uint32_t kSuspended = 0x8;
constexpr std::uint32_t kState = 0xc;
constexpr std::uint32_t kChatGroup = 0x490;   // CGroup (states 2, 3)
constexpr std::uint32_t kGameGroup = 0x6e8;   // CGroup (state 5)
}  // namespace manager

constexpr std::uint32_t kGroupBytes = 0x11c;  // sizeof(LobbyClient::CGroup)
constexpr std::uint32_t kEntryBytes = 0x48;   // sizeof(Lobby::CGroupEntry)
constexpr std::uint32_t kEntryHost = 0x14;    // CGroupEntry's host string
constexpr std::uint32_t kAllChars = 0xffffffffu;  // the literal -1 of the inlined copies

namespace fn {
S3RE_CODE_CONSTANT std::uint32_t kStringFromChars = S3RE_CODE(0x00401a10, String_FromChars);  // std::string(const char*, n)
S3RE_CODE_CONSTANT std::uint32_t kStringDestroy = S3RE_CODE(0x00401b60, String_Destroy);    // ~string
S3RE_CODE_CONSTANT std::uint32_t kEntryConstruct = S3RE_CODE(0x005e3aa0, Lobby_CGroupEntry_Construct);   // Lobby::CGroupEntry::CGroupEntry
S3RE_CODE_CONSTANT std::uint32_t kGroupFull = S3RE_CODE(0x005da8a0, LobbyClient_CGroup_ConstructFull);        // LobbyClient::CGroup::CGroup_full
S3RE_CODE_CONSTANT std::uint32_t kGroupDefault = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);     // LobbyClient::CGroup::CGroup
S3RE_CODE_CONSTANT std::uint32_t kGroupDestroy = S3RE_CODE(0x005dac50, LobbyClient_CGroup_Destroy);     // LobbyClient::CGroup::~CGroup
S3RE_CODE_CONSTANT std::uint32_t kGroupAssign = S3RE_CODE(0x005db590, LobbyClient_CGroup_Assign);      // LobbyClient::CGroup::operator=
S3RE_CODE_CONSTANT std::uint32_t kGroupClear = S3RE_CODE(0x005dadf0, LobbyClient_CGroup_Clear);       // LobbyClient::CGroup::Clear
S3RE_CODE_CONSTANT std::uint32_t kGroupIsValid = S3RE_CODE(0x005da3a0, Lobby_HasField4_5da3a0);     // Lobby_HasField4 (id != 0)
S3RE_CODE_CONSTANT std::uint32_t kGroupEquals = S3RE_CODE(0x00606ac0, Lobby_EqualField4);      // Lobby::EqualField4 (same id)
S3RE_CODE_CONSTANT std::uint32_t kGetMember4 = S3RE_CODE(0x00618250, Folded_GetMember4);       // Folded_GetMember4
S3RE_CODE_CONSTANT std::uint32_t kGetMember8 = S3RE_CODE(0x00451100, Folded_GetMember8);       // Folded_GetMember8
S3RE_CODE_CONSTANT std::uint32_t kNetPlayer = S3RE_CODE(0x0049fbb0, DirkPlayer_NetPlayer);        // Dirk::CPlayer::NetPlayer (+0)
S3RE_CODE_CONSTANT std::uint32_t kChangeState = S3RE_CODE(0x004520e0, CLobbyManager_ChangeState);      // CLobbyManager::ChangeState
S3RE_CODE_CONSTANT std::uint32_t kLeaveGroup = S3RE_CODE(0x005dd520, LobbyClient_CLobbyClient_LeaveGroup);       // CLobbyClient::LeaveGroup
}  // namespace fn

inline Dword Addr(const void* p) { return static_cast<Dword>(reinterpret_cast<std::uintptr_t>(p)); }

#if S3RE_WITH_TESTS
template <typename T>
T& Field(std::uintptr_t self, std::uint32_t offset) {
    return *reinterpret_cast<T*>(self + offset);  // raw-ok: lobby object fields (offsets above)
}
#endif

// A thiscall callee of S3.EXE (every argument as a dword).
template <typename... Args>
Dword CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = Dword(__fastcall*)(std::uintptr_t, void*, decltype(static_cast<Dword>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<Dword>(args)...);
}

// How an inlined `string s = string(string(""), 0, -1)` starts: _Tidy(false)
// on the uninitialized object, or string(const allocator&) 0x407880. The
// allocator byte is an uninitialized frame byte in the original; ours 0
// (docs/reimplementation_notes.md, "Uninitialized stack data").
enum class EmptyStart { kTidy, kDefault };

// s = string(string(text), 0, -1) as the compiler inlines it: s starts
// empty (`start`); when `text` is not null, a temporary holds the text
// (`kConstruct`: string(const char*) 0x407a50; `kAssign`, `kAssignCopy`:
// _Tidy(false) and assign(text, strlen) 0x4021c0), a second one copies it
// (0x4078a0 (x, 0, -1); `kAssignCopy`: _Tidy(false) and assign(x, 0, -1)
// 0x401d60), s = that copy (assign(x, 0, npos) 0x401d60), both
// temporaries freed (_Tidy(true), the copy first).
enum class TextTemp { kConstruct, kAssign, kAssignCopy };

inline void BuildText(String* s, const char* text, EmptyStart start, TextTemp temp) {
    const std::uint8_t allocator = 0;
    if (start == EmptyStart::kTidy) {
        s->allocator = allocator;
        msvc6::String_Tidy(s, nullptr, 0);
    } else {
        msvc6::String_Default(s, nullptr, &allocator);
    }
    if (text == nullptr) {
        return;
    }
    String held;
    if (temp == TextTemp::kConstruct) {
        msvc6::String_FromText(&held, nullptr, text, &allocator);
    } else {
        held.allocator = allocator;
        msvc6::String_Tidy(&held, nullptr, 0);
        msvc6::String_AssignChars(&held, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
    }
    String copy;
    if (temp == TextTemp::kAssignCopy) {
        copy.allocator = allocator;
        msvc6::String_Tidy(&copy, nullptr, 0);
        msvc6::String_AssignSubstr(&copy, nullptr, &held, 0, kAllChars);
    } else {
        msvc6::String_FromSubstr(&copy, nullptr, &held, 0, kAllChars, &allocator);
    }
    msvc6::String_AssignSubstr(s, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&held, nullptr, 1);
}

// An empty string; its allocator byte is an uninitialized frame byte in the
// original.
inline void StartEmpty(String* s) {
    s->allocator = 0;
    s->Tidy(0);
}

// s = string(string(""), 0, -1) (the `if ("")` of the inlined null check
// is always taken).
inline void BuildEmpty(String* s, EmptyStart start) {
    BuildText(s, texts::kEmpty.c_str(), start, TextTemp::kConstruct);
}

// The inlined destructor: erase(0, npos) 0x407b10, _Tidy(true).
inline void EraseAndTidy(String* s) {
    msvc6::String_Erase(s, nullptr, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// string(""): the out-of-line constructor 0x401a10 with n = -1.
inline void FromEmptyText(String* s) {
    CallThis(fn::kStringFromChars, reinterpret_cast<std::uintptr_t>(s), texts::kEmpty.address(), kAllChars);
}

inline void Destroy(String* s) { CallThis(fn::kStringDestroy, reinterpret_cast<std::uintptr_t>(s)); }

// How the compiler made and destroyed an empty string at one place.
enum class Make { kTidy, kDefault, kFromChars };
enum class End { kErase, kDestructor };

inline void MakeEmpty(String* s, Make make) {
    if (make == Make::kFromChars) {
        FromEmptyText(s);
    } else {
        BuildEmpty(s, make == Make::kTidy ? EmptyStart::kTidy : EmptyStart::kDefault);
    }
}

inline void EndString(String* s, End end) {
    if (end == End::kErase) {
        EraseAndTidy(s);
    } else {
        Destroy(s);
    }
}

// CGroup(id, false, name, text, 0, CGroupEntry(), 0, 0) with the entry in
// the caller's frame. What the constructors leave unset is 0 in ours and a
// frame leftover in the original.
inline const Group* BuildGroup(Group* group, GroupRecord* entry, Dword id, const String* name, const String* text) {
    std::memset(entry, 0, sizeof(*entry));
    const GroupRecord* const built = entry->ConstructEntry();
    return group->ConstructFull(id, 0, name, text, 0, built, 0, 0);
}

// ---------------------------------------------------------------------------
// Test helpers
// ---------------------------------------------------------------------------

namespace testing {

inline std::vector<Dword>& Recorded() {
    static std::vector<Dword> log;
    return log;
}

inline Dword N(Dword v) { return test::scene::Norm(v); }

inline void Record(std::initializer_list<Dword> words) {
    Recorded().insert(Recorded().end(), words);
}

#if S3RE_WITH_TESTS
// A string by contents (length, has a buffer, the characters).
inline void RecordString(Dword address) {
    const auto* s = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(address));
    Recorded().push_back(s->len);
    Recorded().push_back(s->ptr == nullptr ? 0 : 1);
    if (s->ptr != nullptr) {
        for (std::uint32_t i = 0; i < s->len; ++i) {
            Recorded().push_back(static_cast<std::uint8_t>(s->ptr[i]));
        }
    }
}
#endif  // S3RE_WITH_TESTS

#if S3RE_WITH_TESTS
// A group's dwords, without the words that hold frame leftovers in a group
// built on the stack (as in lobby_manager_create_game.cpp): the strings'
// allocator words (+0x08, +0x18, the entry's host string +0x44), the
// padding after the byte +0x28 and the entry fields CGroupEntry 0x5e3aa0
// never sets (+0x3c, +0x40, +0x68, +0x6c), and the three dwords +0x78..+0x80
// that CGroup() 0x5da750 leaves unset.
inline void RecordGroup(Dword address) {
    const auto* words = reinterpret_cast<const Dword*>(static_cast<std::uintptr_t>(address));
    for (std::uint32_t i = 0; i < kGroupBytes / 4; ++i) {
        const std::uint32_t offset = i * 4;
        if (offset == 0x08 || offset == 0x18 || offset == 0x3c || offset == 0x40 || offset == 0x44 || offset == 0x68 ||  // noqa-style: offsets
            offset == 0x6c || offset == 0x78 || offset == 0x7c || offset == 0x80) {  // noqa-style: offsets
            Recorded().push_back(0);
        } else if (offset == 0x28) {  // noqa-style: offsets
            Recorded().push_back(words[i] & 0xff);
        } else {
            Recorded().push_back(N(words[i]));
        }
    }
}
#endif  // S3RE_WITH_TESTS

// Reports the first differing word of two recordings.
inline bool SameRecorded(test::Context& ctx, const std::vector<Dword>& a, const std::vector<Dword>& b) {
    if (a == b) {
        return true;
    }
    int shown = 0;
    for (std::size_t k = 0; k < a.size() && k < b.size() && shown < 8; ++k) {
        if (a[k] != b[k]) {
            ctx.Fail(__FILE__, __LINE__, "  recorded word %u: %08x / %08x", static_cast<unsigned>(k), a[k], b[k]);
            ++shown;
        }
    }
    ctx.Fail(__FILE__, __LINE__, "  recorded sizes %u / %u", static_cast<unsigned>(a.size()),
             static_cast<unsigned>(b.size()));
    return false;
}

}  // namespace testing

}  // namespace s3re::game::ui::lobby
