// The CD music of a running game (Volker\LogicInit.cpp; fields in
// logic_thread_layout.h, re/logic_thread.md "Music").
//
// CLogicThread::StartMusic (0x0053f580): (playlist) thiscall, ret 4; from
//   OnStart with the local player's race (or -1). If music is enabled
//   (GameConfig::Byte5E 0x412810 on g_config): +0x65c = +0x660 = playlist,
//   +0x654 = 0, +0x658 = -1, then PlayNextMusicTrack. EAX not used.
// CLogicThread::StopMusic (0x0053f5c0): () thiscall, from OnExit: if music
//   is enabled, +0x654 = 1 and Win32::CCDAudio::Stop on g_cdAudio. EAX not
//   used.
// CLogicThread::PlayNextMusicTrack (0x0053f5f0): () thiscall, from
//   StartMusic and ProcessEvents (a track has ended). The same code four
//   times, once per CD version (g_installedCd: 5, 4, 3, other) with its own
//   track table, playlist stride (4 for the Amazons' CD, else 3), list
//   lengths and DebugLog text. With music enabled and not stopped: a
//   playlist of -1 becomes 0; the track index (signed) moves on while it is
//   >= 0 and below the list's length - 1; otherwise it restarts at 0 and,
//   when the playlist isn't fixed (+0x65c == -1), the next playlist (3 wraps
//   to 0) plays. Then DebugLog(text, track) and CCDAudio::Play(track,
//   track). The playlist is not range-checked: a fixed playlist above 3
//   reads past the tables, as in the original. EAX not used.

#include "game/framework/win32_cdaudio_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Types of the declarations below.
struct GameConfig;
}  // namespace s3re::game

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall CLogicThread_PlayNextMusicTrack(CLogicThread* self, void*);  // below

namespace {

constexpr std::uintptr_t kCdPlay = 0x00615ea0;        // Win32::CCDAudio::Play(from, to)
constexpr std::uintptr_t kCdStop = 0x00615f70;        // Win32::CCDAudio::Stop()

constexpr std::int32_t kCyclePlaylists = -1;  // music_fixed_playlist: no fixed list
constexpr std::int32_t kNoPlaylist = -1;
constexpr std::int32_t kNoTrack = -1;
constexpr std::int32_t kPlaylists = 4;

// g_installedCd values.
constexpr std::int32_t kMissionCd = 3;
constexpr std::int32_t kGoldCd1 = 4;
constexpr std::int32_t kGoldCd2 = 5;

// One CD version's music: its track table, tracks per playlist, row of
// g_musicListLengths and log text.
struct MusicCd {
    const std::int32_t* tracks;
    std::uint32_t stride;
    std::uint32_t lengths_row;
    std::uintptr_t log_text;
};

MusicCd MusicCdFor(std::int32_t installed) {
    switch (installed) {
        case kGoldCd2: return {&g_musicTracksGold2.get(), 3, 3, texts::kPlayGold2Track.address()};
        case kGoldCd1: return {&g_musicTracksGold1.get(), 3, 2, texts::kPlayGold1Track.address()};
        case kMissionCd: return {&g_musicTracksAmazons.get(), 4, 1, texts::kPlayAmazonTrack.address()};
        default: return {&g_musicTracksOriginal.get(), 3, 0, texts::kPlayOriginalTrack.address()};
    }
}

bool MusicEnabled() {
    return (g_config->Byte5E() & 0xff) != 0;
}

void CdPlay(std::int32_t from, std::int32_t to) {
    g_cdAudio.get().Play(from, to);
}

void CdStop() {
    g_cdAudio.get().Stop();
}

void CallPlayNextMusicTrack(CLogicThread* thread) {
    thread->PlayNextMusicTrack();
}

}  // namespace

using MusicFn = void(__fastcall*)(CLogicThread* self, void* edx);

// Purpose: Plays the next track of the CD music: the next one of the
// current race's playlist, or the first of the next playlist when it has
// ended (called when a track has finished).
void __fastcall CLogicThread_PlayNextMusicTrack(CLogicThread* self, void*) {
    const MusicCd cd = MusicCdFor(g_installedCd);
    if (!MusicEnabled() || self->music_stopped != 0) {
        return;
    }
    if (self->music_playlist == kNoPlaylist) {
        self->music_playlist = 0;
    }
    const std::int32_t track = self->music_track;
    // (length - 1 in 32-bit arithmetic, compared signed)
    const std::int32_t last = static_cast<std::int32_t>(
        static_cast<std::uint32_t>((&g_musicListLengths.get())[static_cast<std::int32_t>(cd.lengths_row * kPlaylists) +
                                                               self->music_playlist]) - 1);
    if (track >= 0 && track < last) {
        self->music_track = track + 1;
    } else {
        self->music_track = 0;
        if (self->music_fixed_playlist == kCyclePlaylists) {
            self->music_playlist = self->music_playlist + 1;
            if (self->music_playlist == kPlaylists) {
                self->music_playlist = 0;
            }
        }
    }
    const std::int32_t number = cd.tracks[static_cast<std::int32_t>(
        static_cast<std::uint32_t>(self->music_playlist) * cd.stride + static_cast<std::uint32_t>(self->music_track))];
    GameDebugLog(GameText(cd.log_text), number);
    CdPlay(number, number);
}

// Purpose: Starts the CD music when a game begins, with the playlist of the
// local player's race (or all playlists in turn for -1).
void __fastcall CLogicThread_StartMusic(CLogicThread* self, void*, std::int32_t playlist) {
    if (!MusicEnabled()) {
        return;
    }
    self->music_fixed_playlist = playlist;
    self->music_playlist = playlist;
    self->music_stopped = 0;
    self->music_track = kNoTrack;
    CallPlayNextMusicTrack(self);
}

// Purpose: Stops the CD music when the game ends.
void __fastcall CLogicThread_StopMusic(CLogicThread* self, void*) {
    if (!MusicEnabled()) {
        return;
    }
    self->music_stopped = 1;
    CdStop();
}

S3RE_HOOK(0x0053f5f0, CLogicThread_PlayNextMusicTrack, decltype(&CLogicThread_PlayNextMusicTrack), Original_CLogicThread_PlayNextMusicTrack,
          CLogicThread_PlayNextMusicTrack);
using StartMusicFn = decltype(&CLogicThread_StartMusic);
S3RE_HOOK(0x0053f580, CLogicThread_StartMusic, StartMusicFn, Original_CLogicThread_StartMusic,
          CLogicThread_StartMusic);
S3RE_HOOK(0x0053f5c0, CLogicThread_StopMusic, decltype(&CLogicThread_StopMusic), Original_CLogicThread_StopMusic, CLogicThread_StopMusic);

}  // namespace s3re::game
