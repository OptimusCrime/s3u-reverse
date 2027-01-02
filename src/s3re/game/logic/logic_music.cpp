// The CD music of a running game (re/logic_thread.md "Music").

#include "game/framework/win32_cdaudio_layout.h"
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

constexpr int kCyclePlaylists = -1;  // music_fixed_playlist: no fixed list
constexpr int kNoPlaylist = -1;
constexpr int kNoTrack = -1;
constexpr int kPlaylists = 4;

// Values of GameConfig::cd_copies.
constexpr int kMissionCd = 3;
constexpr int kGoldCd1 = 4;
constexpr int kGoldCd2 = 5;

// One CD version's music: its track table, tracks per playlist, row of
// g_musicListLengths and log text.
struct MusicCd {
    const std::int32_t* tracks;
    std::uint32_t stride;
    std::uint32_t lengths_row;
    GameText log_text;
};

MusicCd MusicCdFor(int installed) {
    switch (installed) {
    case kGoldCd2: return {&g_musicTracksGold2.get(), 3, 3, texts::kPlayGold2Track};
    case kGoldCd1: return {&g_musicTracksGold1.get(), 3, 2, texts::kPlayGold1Track};
    case kMissionCd: return {&g_musicTracksAmazons.get(), 4, 1, texts::kPlayAmazonTrack};
    default: return {&g_musicTracksOriginal.get(), 3, 0, texts::kPlayOriginalTrack};
    }
}

bool MusicEnabled() { return (g_config.PlaysCdAudio() & 0xff) != 0; }

void CdPlay(int from, int to) { g_cdAudio.Play(from, to); }

void CdStop() { g_cdAudio.Stop(); }

void CallPlayNextMusicTrack(CLogicThread* thread) { thread->PlayNextMusicTrack(); }

}  // namespace

// Plays the next track of the CD music: the next one of the current race's playlist, or the first of the next playlist
// when it has ended (called when a track has finished); a fixed playlist starts again.
void CLogicThread::PlayNextMusicTrack() {
    const MusicCd cd = MusicCdFor(g_config.cd_copies[2]);
    if (!MusicEnabled() || music_stopped != 0) {
        return;
    }
    if (music_playlist == kNoPlaylist) {
        music_playlist = 0;
    }
    const int track = music_track;
    // (length - 1 in 32-bit arithmetic, compared signed)
    const int last = static_cast<int>(
        static_cast<std::uint32_t>(
            (&g_musicListLengths.get())[static_cast<int>(cd.lengths_row * kPlaylists) + music_playlist]) -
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
    const int number = cd.tracks[static_cast<int>(static_cast<std::uint32_t>(music_playlist) * cd.stride +
                                                  static_cast<std::uint32_t>(music_track))];
    DebugLog(cd.log_text, number);
    CdPlay(number, number);
}

// Starts the CD music when a game begins, with the playlist of the local player's race (or all playlists in turn for
// -1).
void CLogicThread::StartMusic(int playlist) {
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
