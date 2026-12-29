// CLobbyDialog::OnRoomListCell (0x00442a30) and OnGroupListCell
// (0x00445d30), Dirk\LobbyDialogs.cpp; starts Ghidra missed (wip/b1-part3:
// re/extra_functions.tsv). thiscall (a, index) ret 8: the functors of the
// lobby's room list and group (game) list; identical code apart from the
// group vector (+0x5d8c rooms, +0x5de0 groups) and JoinStateGroup's first
// argument (1, 2).
//
// index -1: nothing (EAX: the SEH chain head the prologue loaded; the
// functor's callers ignore it). Otherwise, under the shared data's (+0xc8)
// lock (CMenuSharedData::GetLock 0x4672d0, Win32::CLock 0x60da00 built in
// the argument slot of `a`):
// - a string s = string(string(""), 0, -1) built inline: s, the temporary
//   holding the text and its copy start by _Tidy(false) 0x402170 (their
//   allocator bytes: the lock's first byte, i.e. the low byte of the
//   critical section's address); the text 0x7a7868 assigned
//   (assign_cstr_n 0x4021c0, strlen), the copy assign_substr(text, 0, -1)
//   0x401d60, s assign_substr(copy, 0, npos); both temporaries _Tidy(true);
// - the index checked as the Watcom library does it inline (out of range:
//   NoOp 0x59f200 and 0 or length - 1; an empty vector: NoOp twice, a
//   vector without capacity grows to one entry (bare_resize 0x44d4e0; when
//   that fails the index is 0 and nothing else happens), the length clamped
//   to 1, virtual slot 4 (0), length 1, index 0);
// - the manager's (shared +0x164) JoinStateGroup 0x452160 (kind, &group[i]
//   (entries of 0x11c bytes), &s);
// - s destroyed inline (erase(0, npos) with _Split inlined, _Tidy(true));
//   ~CLock 0x60da20; EAX = its.
// Unwinding (funcinfos 0x670bf0 / 0x671370): the lock (state 0), s
// (_Tidy_free 0x401d20 while being built, ~string 0x401b60 once built,
// _Tidy_free while destroyed), the temporaries (_Tidy_free).

#include "game/net/menu_shared_lock.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "watcom/vector_base.h"
#include "game/tables.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "watcom/error_hook.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall LobbyGroupVector_BareResize(VectorBase* self, void*, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/win32_locks.cpp
// net/menu_shared_data.cpp

namespace {

using namespace ui::dialog;
using msvc6::String;

constexpr std::uintptr_t kVectorError = 0x0059f200;    // NoOp (the library's error hook)

constexpr std::uint32_t kKindRoom = 1;   // JoinStateGroup's first argument
constexpr std::uint32_t kKindGroup = 2;
constexpr std::uint32_t kNone = 0xffffffffu;
constexpr std::uint32_t kAllChars = 0xffffffffu;  // the literal -1 of the inlined copy

void TidyFree(String* s) { s->TidyFree(); }

void StartEmpty(String* s, std::uint8_t allocator) {
    s->allocator = allocator;
    msvc6::String_Tidy(s, nullptr, 0);
}

// s = string(string(""), 0, -1) as inlined (0x442a70..0x442b25), with the
// original's states: the text's temporary is freed from its copy's start
// on, the copy from s's assignment on (both temporaries' _Tidy(true) run in
// that last state).
void BuildEmpty(String* s, std::uint8_t allocator) {
    StartEmpty(s, allocator);
    S3RE_TRY {
        const char* text = texts::kEmpty.c_str();
        String held;
        StartEmpty(&held, allocator);
        msvc6::String_AssignChars(&held, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
        S3RE_TRY {
            String copy;
            StartEmpty(&copy, allocator);
            msvc6::String_AssignSubstr(&copy, nullptr, &held, 0, kAllChars);
            S3RE_TRY {
                msvc6::String_AssignSubstr(s, nullptr, &copy, 0, g_stringNpos.get());
                msvc6::String_Tidy(&copy, nullptr, 1);
                msvc6::String_Tidy(&held, nullptr, 1);
            } S3RE_FINALLY {
                if (S3RE_UNWINDING) {
                    TidyFree(&copy);
                }
            } S3RE_END;
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                TidyFree(&held);
            }
        } S3RE_END;
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            TidyFree(s);
        }
    } S3RE_END;
}

// The inlined index check (0x442b2a); the entry's index.
std::uint32_t CheckedIndex(lobby::GroupVector* v, std::uint32_t index) {
    const std::int32_t i = static_cast<std::int32_t>(index);
    const std::int32_t last = static_cast<std::int32_t>(v->length) - 1;
    if (i >= 0 && i <= last) {
        return index;
    }
    if (v->length != 0) {
        watcom::ErrorHook(v);
        return i < 0 ? 0 : static_cast<std::uint32_t>(last);
    }
    watcom::ErrorHook(v);
    watcom::ErrorHook(v);
    if (v->capacity == 0) {
        if (v->BareResize(1) == 0) {
            return 0;
        }
        if (v->length > 1) {
            v->length = 1;
        }
    }
    v->Virtual().LengthChanged(0);
    v->length = 1;
    return 0;
}

// The inlined destructor of s (0x442bcc): erase(0, npos), _Tidy(true);
// _Tidy_free when it throws.
void DestroyInline(String* s) {
    S3RE_TRY {
        msvc6::String_Erase(s, nullptr, 0, g_stringNpos.get());
        msvc6::String_Tidy(s, nullptr, 1);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            TidyFree(s);
        }
    } S3RE_END;
}

void JoinUnderLock(CLobbyDialog* self, lobby::GroupVector* groups, std::uint32_t kind, std::uint32_t index,
                   std::uint8_t allocator) {
    String s;
    BuildEmpty(&s, allocator);
    S3RE_TRY {
        const std::uint32_t at = CheckedIndex(groups, index);
        self->shared->lobby_manager->JoinStateGroup(kind, groups->Elements() + at, &s);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            s.Destroy();
        }
    } S3RE_END;
    DestroyInline(&s);
}

void OnListCell(CLobbyDialog* self, lobby::GroupVector* groups, std::uint32_t kind, std::uint32_t index) {
    if (index == kNone) {
        return;
    }
    WithSharedLock(self->shared, [&](const framework::CLock& lock) {
        // (the string's allocator byte: the low byte of the lock's section)
        JoinUnderLock(self, groups, kind, index,
                      msvc6::AllocatorByteFrom(lock.section));
    });
}

}  // namespace

void __fastcall CLobbyDialog_OnRoomListCell(CLobbyDialog* self, void* edx, std::uintptr_t a,
                                                     std::uint32_t index);
void __fastcall CLobbyDialog_OnGroupListCell(CLobbyDialog* self, void* edx, std::uintptr_t a,
                                                      std::uint32_t index);
using OnListCellFn = decltype(&CLobbyDialog_OnRoomListCell);

S3RE_HOOK(0x00442a30, CLobbyDialog_OnRoomListCell, decltype(&CLobbyDialog_OnRoomListCell), Original_CLobbyDialog_OnRoomListCell,
          CLobbyDialog_OnRoomListCell);
S3RE_HOOK(0x00445d30, CLobbyDialog_OnGroupListCell,decltype(&CLobbyDialog_OnGroupListCell), Original_CLobbyDialog_OnGroupListCell,
          CLobbyDialog_OnGroupListCell);

// Purpose: A click on a room in the lobby's room list: joins that chat room.
void __fastcall CLobbyDialog_OnRoomListCell(CLobbyDialog* self, void*, std::uintptr_t, std::uint32_t index) {
    OnListCell(self, &ListOf(self->zones), kKindRoom, index);
}

// Purpose: A click on a game in the lobby's game list: joins that game's
// group.
void __fastcall CLobbyDialog_OnGroupListCell(CLobbyDialog* self, void*, std::uintptr_t, std::uint32_t index) {
    OnListCell(self, &ListOf(self->groups), kKindGroup, index);
}

}  // namespace s3re::game
