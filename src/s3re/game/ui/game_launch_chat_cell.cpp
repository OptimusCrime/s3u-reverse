// Menus::priv::CGameLaunchDialog::OnChatCell (0x0048d620; Dirk\netdialogs.cpp,
// r20-part4): the CListViewFunctor of the player list's chat column
// (+0xc50). thiscall (column, row, cell) ret 0xc; EAX unused
// (CListViewFunctor::Invoke 0x499120 drops it; ours 0).
//
//   two wide strings `typed` and `line` (allocator byte: the third
//     argument's low byte; _Tidy 0x4286d0; EH states 0, 1);
//   unless GameSettings::FirstSetupHasParty 0x431900: both freed (_Tidy
//     (true)), nothing more;
//   the net state (+8 of the shared data +0xc4) read under its lock
//     (CMenuSharedData::GetLock 0x4672d0, CLock 0x60da00 / ~ 0x60da20);
//   only in net states 4 and 5:
//     the cell's edit control (CListView::GetCellEdit 0x424eb0 on +0xd0,
//       (row, cell)); typed = its text (CEditControl::GetTextW 0x418bc0, a
//       temporary, state 2; assign 0x428400; _Tidy(true));
//     line = the local player's chat line (GameSettings::PlayerSetupById
//       0x435390 (LocalPlayerId 0x434cb0), Dirk::CPlayer::ChatLine
//       0x49f620; state 3);
//     when they differ (compare 0x429980 (0, line.len, typed, typed.len)):
//       typed equal to g_setupWideText (wcslen 0x61fe1b; compare): TypeChatKey
//       0x49f750 (0); else typed longer than line: TypeChatKey of each
//       character of typed from line.len on (typed made unshared first: the
//       inlined begin(), _Grow 0x4288a0 (len, false) for a shared buffer,
//       then frozen, count byte 0xff); else TypeChatKey(8) (a backspace);
//       each TypeChatKey on the local player's setup (looked up each time);
//       then the edit control gets the chat line again (SetTextW 0x418d40;
//       a temporary, state 4, released inline);
//   line and typed released inline (line's fields cleared).
// The characters are pushed as the low word of EDX (its high word is left
// over in the original; TypeChatKey reads the word); ours zero-extended.

#include "game/ui/controls_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "hooks.h"
#include "msvc6/wstring.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
// msvc6/crt_misc.cpp
std::size_t __cdecl Crt_wcslen(const char16_t* text);
// msvc6/wstring.cpp
void __fastcall WString_Destroy(WString* self, void* edx);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_locks.cpp
// net/menu_shared_data.cpp
// net/net_player_setup_chat.cpp
// ui/game_settings_access.cpp
// ui/game_settings_players.cpp
// ui/ui_edit_setters.cpp
// ui/ui_list_selection.cpp
// ui/ui_text_getters.cpp

namespace {

using msvc6::WString;
using namespace ui::dialog;

constexpr std::uintptr_t kWDestroy = 0x00409a50;         // std::wstring::~wstring
constexpr std::uintptr_t kWcslen = 0x0061fe1b;           // wcslen (cdecl)

constexpr std::uint32_t kNetStateLaunch = 4;
constexpr std::uint32_t kNetStateLaunchReady = 5;
constexpr std::uint32_t kKeyClear = 0;
constexpr std::uint32_t kKeyBackspace = 8;
constexpr std::uint8_t kFrozen = 0xff;

struct Frame {
    WString typed;  // +0x04
    WString line;   // +0x14
    WString temp;   // +0x24
    framework::CLock lock{};
};

void UnwindFrame(Frame& frame, int state) {
    // Map (funcinfo of 0x48d620): 0 typed, 1 line, 2..4 the temporary, each
    // ~wstring 0x409a50; 2..4 -> 1 -> 0 -> -1.
    if (state >= 2) {
        S3RE_CALL(kWDestroy, msvc6::WString_Destroy)(&frame.temp, nullptr);
        state = 1;
    }
    if (state >= 1) {
        S3RE_CALL(kWDestroy, msvc6::WString_Destroy)(&frame.line, nullptr);
    }
    if (state >= 0) {
        S3RE_CALL(kWDestroy, msvc6::WString_Destroy)(&frame.typed, nullptr);
    }
}

// The inlined release of a wide string's buffer (fields left as they are).
void ReleaseInline(const WString& s) {
    if (s.ptr == nullptr) {
        return;
    }
    std::uint8_t& count = s.ReferenceCount();
    if (count != 0 && count != kFrozen) {
        --count;
    } else {
        msvc6::GameOperatorDelete(s.Block());
    }
}

DirkPlayer* LocalSetup() {
    const std::uint32_t id = g_gameSettings.get().LocalPlayerId();
    return g_gameSettings.get().PlayerSetupById(id);
}

void TypeKey(std::uint32_t key) {
    auto* setup = LocalSetup();
    setup->TypeChatKey(key);
}

const char16_t* TextOrEmpty(const WString& s) {
    return s.ptr != nullptr ? s.ptr : &g_wstringNullBuffer.get()[0];
}

}  // namespace

std::uint32_t __fastcall CGameLaunchDialog_OnChatCell(CGameLaunchDialog* self, void* edx, std::uintptr_t column,
                                                      std::uint32_t row, std::uint32_t cell);
using ChatCellFn = decltype(&CGameLaunchDialog_OnChatCell);

S3RE_HOOK(0x0048d620, CGameLaunchDialog_OnChatCell, ChatCellFn, Original_CGameLaunchDialog_OnChatCell,
          CGameLaunchDialog_OnChatCell);

// Purpose: The player typed into the chat cell of the game launch list:
// sends the new characters (or a backspace, or a clear) as chat keys of
// the local player and puts the resulting chat line back into the cell.
std::uint32_t __fastcall CGameLaunchDialog_OnChatCell(CGameLaunchDialog* self, void*, std::uintptr_t,
                                                      std::uint32_t row, std::uint32_t cell) {
    Frame frame;
    std::memset(static_cast<void*>(&frame), 0, sizeof(frame));
    volatile int state = -1;
    S3RE_TRY {
        const auto allocator = static_cast<std::uint8_t>(cell);
        frame.typed.allocator = allocator;
        frame.typed.Tidy(0);
        frame.line.allocator = allocator;
        state = 0;
        frame.line.Tidy(0);
        state = 1;
        if (static_cast<std::uint8_t>(
                g_gameSettings.get().FirstSetupHasParty()) == 0) {
            state = 0;
            frame.line.Tidy(1);
            state = -1;
            frame.typed.Tidy(1);
            S3RE_LEAVE;
        }
        frame.lock.Lock(self->shared->GetLock());
        const std::uint32_t netState = static_cast<std::uint32_t>(self->shared->net_state);
        frame.lock.Unlock();
        if (netState == kNetStateLaunch || netState == kNetStateLaunchReady) {
            // 0x48d6e4: what the cell holds and the chat line.
            auto* edit = self->player_list.GetCellEdit(row, cell);
            const auto* text = edit->GetTextW(&frame.temp);
            state = 2;
            frame.typed.AssignSubstr(text, 0, g_wstringNpos.get());
            state = 1;
            frame.temp.Tidy(1);
            const auto* line = LocalSetup()->ChatLine(&frame.temp);
            state = 3;
            frame.line.AssignSubstr(line, 0, g_wstringNpos.get());
            state = 1;
            frame.temp.Tidy(1);

            if (static_cast<std::uint32_t>(
                    static_cast<msvc6::WString*>(&frame.line)
                        ->CompareChars(0, frame.line.len, TextOrEmpty(frame.typed), frame.typed.len)) != 0) {
                // 0x48d7a0: the difference as keys.
                const char16_t* clearText = &g_setupWideText.get()[0];
                const auto clearLength = static_cast<std::uint32_t>(S3RE_CALL(kWcslen, msvc6::Crt_wcslen)(clearText));
                if (static_cast<std::uint32_t>(static_cast<msvc6::WString*>(&frame.typed)
                                                   ->CompareChars(0, frame.typed.len, clearText, clearLength)) == 0) {
                    TypeKey(kKeyClear);
                } else if (frame.typed.len > frame.line.len) {
                    for (std::uint32_t i = frame.line.len; i < frame.typed.len; ++i) {
                        const char16_t* at = &g_wstringNullBuffer.get()[0];
                        if (frame.typed.ptr != nullptr) {
                            const std::uint8_t count = frame.typed.ReferenceCount();
                            if (count != 0 && count != kFrozen) {
                                frame.typed.Grow(frame.typed.len, 0);
                            }
                            if (frame.typed.ptr != nullptr) {
                                frame.typed.ReferenceCount() = kFrozen;
                            }
                            at = frame.typed.ptr + i;
                        }
                        TypeKey(*at);
                    }
                } else {
                    TypeKey(kKeyBackspace);
                }
                const auto* shown = LocalSetup()->ChatLine(&frame.temp);
                state = 4;
                edit->SetTextW(shown);
                ReleaseInline(frame.temp);
            }
        }
        // 0x48d8ab
        ReleaseInline(frame.line);
        frame.line.ptr = nullptr;
        frame.line.len = 0;
        frame.line.res = 0;
        ReleaseInline(frame.typed);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            UnwindFrame(frame, state);
        }
    } S3RE_END;
    return 0;
}

}  // namespace s3re::game
