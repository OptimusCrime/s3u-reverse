// The CD music of a running game (re/logic_thread.md "Music").

#include "game/framework/win32_cdaudio_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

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

bool MusicEnabled() { return (g_config->PlaysCdAudio() & 0xff) != 0; }

void CdPlay(std::int32_t from, std::int32_t to) { g_cdAudio.Play(from, to); }

void CdStop() { g_cdAudio.Stop(); }

void CallPlayNextMusicTrack(CLogicThread* thread) { thread->PlayNextMusicTrack(); }

}  // namespace

// Plays the next track of the CD music: the next one of the current race's playlist, or the first of the next playlist
// when it has ended (called when a track has finished); a fixed playlist starts again.
void CLogicThread::PlayNextMusicTrack() {
    const MusicCd cd = MusicCdFor(g_installedCd);
    if (!MusicEnabled() || music_stopped != 0) {
        return;
    }
    if (music_playlist == kNoPlaylist) {
        music_playlist = 0;
    }
    const std::int32_t track = music_track;
    // (length - 1 in 32-bit arithmetic, compared signed)
    const std::int32_t last = static_cast<std::int32_t>(
        static_cast<std::uint32_t>(
            (&g_musicListLengths.get())[static_cast<std::int32_t>(cd.lengths_row * kPlaylists) + music_playlist]) -
        1);
    if (track >= 0 && track < last) {
        music_track = track + 1;
    } else {
        music_track = 0;
        if (music_fixed_playlist == kCyclePlaylists) {
            music_playlist = music_playlist + 1;
            if (music_playlist == kPlaylists) {
                music_playlist = 0;
            }
        }
    }
    const std::int32_t number = cd.tracks[static_cast<std::int32_t>(
        static_cast<std::uint32_t>(music_playlist) * cd.stride + static_cast<std::uint32_t>(music_track))];
    DebugLog(GameText(cd.log_text), number);
    CdPlay(number, number);
}

// Starts the CD music when a game begins, with the playlist of the local player's race (or all playlists in turn for
// -1).
void CLogicThread::StartMusic(std::int32_t playlist) {
    if (!MusicEnabled()) {
        return;
    }
    music_fixed_playlist = playlist;
    music_playlist = playlist;
    music_stopped = 0;
    music_track = kNoTrack;
    CallPlayNextMusicTrack(this);
}

// Stops the CD music when the game ends.
void CLogicThread::StopMusic() {
    if (!MusicEnabled()) {
        return;
    }
    music_stopped = 1;
    CdStop();
}

S3RE_METHOD(0x0053f5f0, CLogicThread::PlayNextMusicTrack);
S3RE_METHOD(0x0053f580, CLogicThread::StartMusic);
S3RE_METHOD(0x0053f5c0, CLogicThread::StopMusic);

}  // namespace s3re::game
