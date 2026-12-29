// Menus::priv::CConnectionDialog::OnGameSelected (0x0047ecc0;
// Dirk\netdialogs.cpp, r20-part4): the functor of the connection dialog's
// game list. thiscall (unused, index) ret 8; EAX unused (ours 0).
//
// The shared data is +0xc0 here (the draw thread +0xc4, the graphics data
// +0xc8).
//   While the shared data is busy (byte +0x14): message 0x900b3 (the text
//     (TextAddress 0x5faaa0, variant -1) through two temporaries into a
//     string; ShowMessageBox 0x496d50 (.., 1); erase 0x407b10 and the
//     inlined release; EH states 0..4). The three strings' allocator bytes
//     are the low byte of `index` (the compiler reused its slot).
//   Otherwise, under the shared data's lock (GetLock 0x4672d0, CLock
//     0x60da00 / ~ 0x60da20; state 5):
//     index -1: a net state 3 (+0xc) falls back to 2;
//     else the game list's (+0x200) entry (base_index_check 0x499700;
//       0x60-byte records at its +8): its first 0x50 bytes copied to the
//       shared data +0xcc and its string +0x50 assigned to +0x11c
//       (0x401d60); net state 3;
//     PulseEvent on the handle +8 of the shared data's first member; when
//       that fails: the message string "" (through two temporaries; states
//       6..8) and Win32::ThrowWin32Error 0x610de0 ("PulseEvent (hHandle)",
//       "Win32\synchronize.ipp", 289, GetLastError(), &message; state 9),
//       which doesn't return (the string's erase and release after it,
//       state 10, as the original).
// Unwinding (funcinfo 0x677f10): 0 the message, 1 its first temporary,
// 2 the second, 3/4 the message (~string / _Tidy), 5 the lock, 6..8 the
// strings of the error, 9 the error message (when its flag is set), 10 it
// again (_Tidy).

#include "game/net/session_lists.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "system/program.h"
#include "system/threads.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_locks.cpp
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// graphics/graphics_helpers.cpp
// net/menu_shared_data.cpp

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;  // Win32::ThrowWin32Error

constexpr std::uint32_t kNoGame = 0xffffffffu;
constexpr std::uint32_t kTextBusy = 0x900b3;  // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kButtonsOk = 1;
constexpr std::uint32_t kPulseEventLine = 289;
constexpr std::uint32_t kAll = 0xffffffffu;

struct Frame {
    std::uint32_t flag;                // +0x10
    framework::CLock lock{};   // +0x14
    String message;                    // +0x18
    String second;                     // +0x28
    String first;                      // +0x38
    String temp;                       // +0x48
};

void UnwindFrame(Frame& frame, int state) {
    while (state >= 0) {
        switch (state) {
            case 0: msvc6::String_Tidy(&frame.message, nullptr, 1); state = -1; break;
            case 1: msvc6::String_Tidy(&frame.first, nullptr, 1); state = 0; break;
            case 2: msvc6::String_Tidy(&frame.second, nullptr, 1); state = 1; break;
            case 3:
                static_cast<msvc6::String*>(&frame.message)->Destroy();
                state = -1;
                break;
            case 4:
                frame.message.TidyFree();
                state = -1;
                break;
            case 5:
                frame.lock.Unlock();
                state = -1;
                break;
            case 6:
                frame.second.TidyFree();
                state = 5;
                break;
            case 7:
                frame.first.TidyFree();
                state = 6;
                break;
            case 8:
                frame.temp.TidyFree();
                state = 7;
                break;
            case 9:
                if ((frame.flag & 1) != 0) {
                    frame.second.Destroy();
                }
                state = 5;
                break;
            default:
                frame.second.TidyFree();
                state = 5;
                break;
        }
    }
}

// The inlined release of a string's buffer (its fields left as they are).
void ReleaseInline(const String& s) {
    if (s.ptr == nullptr) {
        return;
    }
    std::uint8_t& count = s.ReferenceCount();
    if (count != 0 && count != 0xff) {
        --count;
    } else {
        msvc6::GameOperatorDelete(s.Block());
    }
}

void ShowBusyMessage(CConnectionDialog* self, Frame& frame, volatile int& state, std::uint8_t allocator) {
    const char* const text =
        self->graphics->TextAddress(kTextBusy, kAnyVariant);
    frame.message.allocator = allocator;
    msvc6::String_Tidy(&frame.message, nullptr, 0);
    state = 0;
    if (text != nullptr) {
        frame.first.allocator = allocator;
        msvc6::String_Tidy(&frame.first, nullptr, 0);
        msvc6::String_AssignChars(&frame.first, nullptr, text, msvc6::detail::Length(text));
        state = 1;
        frame.second.allocator = allocator;
        msvc6::String_Tidy(&frame.second, nullptr, 0);
        msvc6::String_AssignSubstr(&frame.second, nullptr, &frame.first, 0, kAll);
        state = 2;
        msvc6::String_AssignSubstr(&frame.message, nullptr, &frame.second, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&frame.second, nullptr, 1);
        msvc6::String_Tidy(&frame.first, nullptr, 1);
    }
    state = 3;
    self->draw_thread->ShowMessageBox(&frame.message, kButtonsOk);
    state = 4;
    frame.message.Erase(0, msvc6::detail::Npos());
    ReleaseInline(frame.message);
}

// The shared data's event pulsed; when that fails the Win32 error thrown.
void PulseOrThrow(const MenuSharedData& shared, Frame& frame, volatile int& state, std::uint32_t index) {
    void* const handle = shared.net_to_event->handle;
    if (PulseSignal(handle) != 0) {
        return;
    }
    const auto allocator = static_cast<std::uint8_t>(index);
    frame.second.allocator = allocator;
    msvc6::String_Tidy(&frame.second, nullptr, 0);
    state = 6;
    const char* empty = texts::kEmpty.c_str();
    frame.first.allocator = allocator;
    msvc6::String_Tidy(&frame.first, nullptr, 0);
    msvc6::String_AssignChars(&frame.first, nullptr, empty, msvc6::detail::Length(empty));
    state = 7;
    msvc6::String_FromSubstr(&frame.temp, nullptr, &frame.first, 0, kAll, &allocator);
    state = 8;
    msvc6::String_AssignSubstr(&frame.second, nullptr, &frame.temp, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&frame.temp, nullptr, 1);
    msvc6::String_Tidy(&frame.first, nullptr, 1);
    frame.flag = 1;
    state = 9;
    const std::uint32_t code = LastSystemError();
    S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(texts::kVerifyPulseEvent.c_str(), texts::kSynchronizeIpp.c_str(),
                                                       kPulseEventLine, code, &frame.second);
    // 0x47ef79: only reached if the thrower returned.
    state = 5;
    state = 10;
    frame.second.Erase(0, msvc6::detail::Npos());
    msvc6::String_Tidy(&frame.second, nullptr, 1);
}

}  // namespace

std::uint32_t __fastcall CConnectionDialog_OnGameSelected(CConnectionDialog* self, void* edx, std::uintptr_t unused,
                                                          std::uint32_t index);
using GameSelectedFn = decltype(&CConnectionDialog_OnGameSelected);

S3RE_HOOK(0x0047ecc0, CConnectionDialog_OnGameSelected, GameSelectedFn, Original_CConnectionDialog_OnGameSelected,
          CConnectionDialog_OnGameSelected);

// Purpose: A game was clicked in the connection dialog's list of network
// games: remembers it as the game to join (or none) in the shared menu
// data and wakes the network thread; while the network side is busy only
// a message is shown.
std::uint32_t __fastcall CConnectionDialog_OnGameSelected(CConnectionDialog* self, void*, std::uintptr_t,
                                                          std::uint32_t index) {
    Frame frame;
    std::memset(static_cast<void*>(&frame), 0, sizeof(frame));
    volatile int state = -1;
    S3RE_TRY {
        if (self->shared->busy != 0) {
            ShowBusyMessage(self, frame, state, static_cast<std::uint8_t>(index));
        } else {
            frame.lock.Lock(self->shared->GetLock());
            state = 5;
            if (index != kNoGame) {
                const framework::CRunningSession& chosen = SessionAt(*self->sessions.Plain(), index);
                self->shared->session.desc = chosen.desc;
                msvc6::String_AssignSubstr(&self->shared->session.name, nullptr, &chosen.name, 0,
                                           msvc6::detail::Npos());
                self->shared->requested_state = static_cast<std::int32_t>(MenuNetState::kSessionSelected);
            } else if (self->shared->requested_state == static_cast<std::int32_t>(MenuNetState::kSessionSelected)) {
                self->shared->requested_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
            }
            PulseOrThrow(*self->shared, frame, state, index);
            state = -1;
            frame.lock.Unlock();
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            UnwindFrame(frame, state);
        }
    } S3RE_END;
    return 0;
}

}  // namespace s3re::game
