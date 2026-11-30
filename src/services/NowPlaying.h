#pragma once

#include <stdint.h>

#include "../app/AppData.h"

// What YouTube Music plays in the user's browser, as sent to
// http://desk.lan/music by the extension in tools/desk-extension:
//   {"title": "Fourth of July", "artist": "Sufjan Stevens", "album": "Carrie & Lowell",
//    "playing": true, "position": 102, "duration": 218, "source": "youtube"}
// "source" is "youtube" (YouTube Music) or "spotify" (Spotify's web player).
// Every change is sent, and every 15 s while the tab is open (see MusicData.h).
// A message with an empty title means the tab was closed.
// The extension already turns titles into plain ASCII (the display fonts have
// nothing else); what is left is converted here too (PlainText.h).
struct NowPlaying {
    char title[64] = "";       // "" = the YouTube Music tab was closed
    char artist[48] = "";
    char album[48] = "";
    bool playing = false;      // false = paused
    uint8_t source = MUSIC_YOUTUBE;  // "source": "spotify" or "youtube" (default, older extensions)
    uint16_t position = 0;     // Seconds into the track
    uint16_t duration = 0;     // Seconds, 0 = unknown (e.g. a live stream)
};

// false if the text is not in the format above
bool parseNowPlaying(const char* json, NowPlaying& out);

// The album cover of a song, sent by the extension before the song itself
// (POST /cover), so the Music page is drawn once, with the cover:
//   {"title": "...", "artist": "...", "size": 200, "bits": "<base64>"}
// The extension already cut it square, scaled it to MUSIC_COVER_SIZE and
// dithered it to black and white: `bits` are the rows top to bottom,
// 8 pixels per byte, highest bit first, 1 = black. Title and artist say which
// song it belongs to (converted like in NowPlaying, so they compare equal).
struct Cover {
    char title[64] = "";
    char artist[48] = "";
    uint8_t bits[MUSIC_COVER_BYTES] = {};
};

// false if the text is not in that format (wrong size, broken base64...).
// The Cover is 5 KB: keep it on the heap, not on the loop's stack.
bool parseCover(const char* json, Cover& out);
