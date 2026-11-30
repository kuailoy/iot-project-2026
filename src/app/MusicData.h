#pragma once

#include <stdio.h>
#include <string.h>

#include "AppData.h"

// Read-only helpers for "now playing" in AppData (Music page and widget).
// The extension sends every 15 s while the tab is open; without a message
// for MUSIC_STALE_S the browser was closed, and nothing counts as playing.
constexpr long MUSIC_STALE_S = 60;

namespace MusicData {

// A song is open in YouTube Music (playing or paused) and the extension still sends
inline bool active(const AppData& data) {
    return data.musicValid && data.musicOpen && data.musicTitle[0] != '\0' &&
           data.epoch - data.musicUpdated <= MUSIC_STALE_S;
}

// "YouTube Music" / "Spotify": where the (last) song plays
inline const char* sourceName(const AppData& data) {
    return data.musicSource == MUSIC_SPOTIFY ? "Spotify" : "YouTube Music";
}

// The cover that came belongs to the current song
inline bool hasCover(const AppData& data) {
    return data.musicCoverValid && strcmp(data.musicCoverTitle, data.musicTitle) == 0 &&
           strcmp(data.musicCoverArtist, data.musicArtist) == 0;
}

// A song was seen before: shown as "last played" while nothing is active
inline bool hasLast(const AppData& data) {
    return data.musicValid && data.musicTitle[0] != '\0';
}

// Seconds into the song now: counted on from the last message while playing
inline int position(const AppData& data) {
    long seconds = data.musicPosition;
    if (data.musicPlaying && data.epoch > data.musicUpdated) {
        seconds += long(data.epoch - data.musicUpdated);
    }
    if (data.musicDuration > 0 && seconds > data.musicDuration) {
        seconds = data.musicDuration;
    }
    return int(seconds);
}

}
