// The window procedure of Win32::CCDAudio's hidden callback window
// (Win32\cdaudio.cpp; registered by CreateCallbackWindow 0x6157c0).
//
// Win32::CCDAudio::CallbackWindowProc (0x00615bd0): stdcall (hwnd, message,
//   wParam, lParam) ret 10h. The CCDAudio of a window is kept in the
//   skip-list dictionary 0x7e9180 (WCValSkipListDict<HWND, CCDAudio*>); its
//   operator[] is inlined: the key goes to the global 0x7e91f8, then
//   base_find 0x60bab0, else base_insert 0x60bbe0 (a default entry); the
//   entry's value lies 4 bytes before the pointer they return (a null result
//   of both is dereferenced as it is: an access violation, as in ours).
//   - WM_CREATE: insert(hwnd, CREATESTRUCT::lpCreateParams) (0x6160b0,
//     key and value from the procedure's own argument slots); 0.
//   - WM_DESTROY: the key = hwnd, base_remove 0x60be20; 0.
//   - MM_MCINOTIFY (0x3b9): audio = [hwnd]; audio->+0x14 = wParam; then
//     [hwnd] again and, when its +0x10 (the notify window) is set, a third
//     time and PostMessageA(notify window, MM_MCINOTIFY, lParam, wParam)
//     (wParam and lParam swapped, as in the original); 0.
//   - 0x600 (CCDAudio::Play): DoPlay(lParam & 0xffff, lParam >> 16)
//     (0x615ee0); 0. 0x601 (Stop): DoStop 0x615f90; 0. 0x602:
//     GetTrackCount 0x615fc0, its EAX.
//   - Other messages: DefWindowProcA.
//   No function start in Ghidra's list (re/extra_functions.tsv, manual,
//   console-r12).

#include "game/framework/win32_cdaudio_layout.h"
#include "game/framework/win32_api_idioms.h"
#include "game/globals.h"
#include "hooks.h"
#include "system/windowing.h"
#include "game/call.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall SkipDictInsert_6160b0(s3re::watcom::SkipNonTempBase* self, void*, void* const* key,
                                               void* const* value);  // ../watcom/skiplist_base.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

constexpr std::uintptr_t kDictFind = 0x0060bab0;        // WCSkipNonTempBase::base_find
constexpr std::uintptr_t kDictInsertDefault = 0x0060bbe0;  // WCSkipNonTempBase::base_insert
constexpr std::uintptr_t kDictRemove = 0x0060be20;      // WCSkipNonTempBase::base_remove
constexpr std::uintptr_t kDictInsert = 0x006160b0;      // WCValSkipListDict<HWND, CCDAudio*>::insert (verified)
constexpr std::uintptr_t kDoPlay = 0x00615ee0;          // Win32::CCDAudio::DoPlay (verified)
constexpr std::uintptr_t kDoStop = 0x00615f90;          // Win32::CCDAudio::DoStop (verified)
constexpr std::uintptr_t kGetTrackCount = 0x00615fc0;   // Win32::CCDAudio::GetTrackCount (verified)

constexpr std::uint32_t kMciNotify = 0x3b9;  // MM_MCINOTIFY
constexpr std::uint32_t kPlayMessage = 0x600;
constexpr std::uint32_t kStopMessage = 0x601;
constexpr std::uint32_t kTrackCountMessage = 0x602;

// The player of a window: the dictionary's operator[], inlined (an entry is
// made for an unknown window).
framework::CCDAudio* AudioOf(WindowHandle hwnd) {
    g_cdAudioWindowKey = hwnd;
    return *watcom::ValueOfNode<framework::CCDAudio*>(
        watcom::SkipListOf(&g_cdAudioWindows.get())->FindOrInsert(&g_cdAudioWindowKey));
}

}  // namespace

// Purpose: Handles the messages of the hidden CD-audio window: the play /
// stop requests that CCDAudio::Play and Stop post from other threads, and
// the MCI's "finished" notification, which it passes on to the game window.
std::intptr_t __stdcall Win32_CCDAudio_CallbackWindowProc(WindowHandle hwnd, std::uint32_t message, std::uintptr_t wParam, std::intptr_t lParam) {
    switch (message) {
    case kWindowCreated: {
        void* const key = hwnd;
        void* const audio = *framework::MessagePointer<void* const>(static_cast<std::uintptr_t>(lParam));
        S3RE_CALL(kDictInsert, watcom::SkipDictInsert_6160b0)(watcom::SkipListOf(&g_cdAudioWindows.get()), nullptr, &key, &audio);
        return 0;
    }
    case kWindowDestroyed:
        g_cdAudioWindowKey = hwnd;
        watcom::SkipListOf(&g_cdAudioWindows.get())->BaseRemove(&g_cdAudioWindowKey);
        return 0;
    case kMciNotify:
        AudioOf(hwnd)->notified = static_cast<std::uint32_t>(wParam);  // x64-ok: a number, no address
        if (AudioOf(hwnd)->notifyWindow != nullptr) {
            PostToWindow(static_cast<WindowHandle>(AudioOf(hwnd)->notifyWindow), kMciNotify, lParam, wParam);
        }
        return 0;
    case kPlayMessage: {
        AudioOf(hwnd)->DoPlay(lParam & 0xFFFF, static_cast<std::uint32_t>(lParam) >> 16);  // x64-ok: a number, no address
        return 0;
    }
    case kStopMessage:
        AudioOf(hwnd)->DoStop();
        return 0;
    case kTrackCountMessage:
        return AudioOf(hwnd)->GetTrackCount();
    default:
        return AnswerAsUsual(hwnd, message, wParam, lParam);
    }
}

using WindowProcFn = decltype(&Win32_CCDAudio_CallbackWindowProc);
S3RE_HOOK(0x00615bd0, Win32_CCDAudio_CallbackWindowProc, WindowProcFn, Original_Win32_CCDAudio_CallbackWindowProc,
          Win32_CCDAudio_CallbackWindowProc);

}  // namespace s3re::game
