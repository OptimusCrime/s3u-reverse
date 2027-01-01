// The window procedure of Win32::CCDAudio's hidden callback window (Win32\cdaudio.cpp; registered by
// CreateCallbackWindow 0x6157c0).

#include "game/framework/win32_cdaudio_proc.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/framework/win32_api_idioms.h"
#include "game/globals.h"
#include "registration.h"
#include "system/windowing.h"
#include "game/call.h"

#include <cstddef>
#include <cstdint>
#include <map>

namespace s3re::game {

namespace {

constexpr std::uint32_t kMciNotify = 0x3b9;  // MM_MCINOTIFY
constexpr std::uint32_t kPlayMessage = 0x600;
constexpr std::uint32_t kStopMessage = 0x601;
constexpr std::uint32_t kTrackCountMessage = 0x602;

// The player of each window. (Its messages come one after the other, on the window's thread.)
std::map<WindowHandle, framework::CCDAudio*> g_players;

}  // namespace

// Purpose: Handles the messages of the hidden CD-audio window: the play /
// stop requests that CCDAudio::Play and Stop post from other threads, and
// the MCI's "finished" notification, which it passes on to the game window.
std::intptr_t Win32_CCDAudio_CallbackWindowProc(WindowHandle hwnd, std::uint32_t message, std::uintptr_t wParam,
                                                std::intptr_t lParam) {
    switch (message) {
    case kWindowCreated:
        g_players.emplace(hwnd,
                          *framework::MessagePointer<framework::CCDAudio* const>(static_cast<std::uintptr_t>(lParam)));
        return 0;
    case kWindowDestroyed: g_players.erase(hwnd); return 0;
    case kMciNotify: {
        framework::CCDAudio* const audio = g_players[hwnd];
        audio->notified = static_cast<std::uint32_t>(wParam);  // x64-ok: a number, no address
        if (audio->notifyWindow != nullptr) {
            PostToWindow(static_cast<WindowHandle>(audio->notifyWindow), kMciNotify, lParam, wParam);
        }
        return 0;
    }
    case kPlayMessage: {
        // x64-ok: a number, no address
        g_players[hwnd]->DoPlay(lParam & 0xFFFF, static_cast<std::uint32_t>(lParam) >> 16);
        return 0;
    }
    case kStopMessage: g_players[hwnd]->DoStop(); return 0;
    case kTrackCountMessage: return g_players[hwnd]->GetTrackCount();
    default: return AnswerAsUsual(hwnd, message, wParam, lParam);
    }
}

S3RE_FUNCTION(0x00615bd0, Win32_CCDAudio_CallbackWindowProc);

}  // namespace s3re::game
