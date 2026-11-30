#include "MusicPage.h"
#include "../Components.h"
#include "../../app/MusicData.h"

#include <stdio.h>
#include <string.h>

using namespace Components;

// ---------- Layout (Figma coordinates x 0.625, y 0.6) ----------

constexpr int16_t RIGHT = SCREEN_W - MARGIN;
constexpr int16_t ART_Y = 116;       // Square with the cover, or the note
constexpr int16_t ART_SIZE = MUSIC_COVER_SIZE;
constexpr int16_t TEXT_X = 294;
constexpr int16_t TEXT_W = RIGHT - TEXT_X;
constexpr int16_t ROW_LINE_Y = 338;  // Line above "LAST PLAYED" / the source

static void drawDashedSquare(Adafruit_GFX& gfx, int16_t x, int16_t y, int16_t size) {
    for (int16_t d = 0; d < size; d += 14) {
        int16_t len = d + 8 <= size ? 8 : size - d;
        gfx.fillRect(x + d, y, len, 3, COLOR_FG);
        gfx.fillRect(x + d, y + size - 3, len, 3, COLOR_FG);
        gfx.fillRect(x, y + d, 3, len, COLOR_FG);
        gfx.fillRect(x + size - 3, y + d, 3, len, COLOR_FG);
    }
}

// Text that fits the right column, in the font given
static void drawLine(Adafruit_GFX& gfx, int16_t y, const char* text, const GFXfont* font) {
    char line[64];
    strlcpy(line, text, sizeof(line));
    fitText(gfx, line, TEXT_W, font);
    drawText(gfx, TEXT_X, y, line, font);
}

// The song next to the cover, centred on it (there is no progress bar: the
// E-Ink page redraws only once a minute)
static void drawSong(Adafruit_GFX& gfx, const AppData& data) {
    const int16_t top = 168;
    drawText(gfx, TEXT_X, top, data.musicPlaying ? "NOW PLAYING" : "PAUSED", FONT_SMALL);

    // Title as big as it fits
    bool big = measureText(gfx, data.musicTitle, FONT_TEMP) <= TEXT_W;
    drawLine(gfx, top + 44, data.musicTitle, big ? FONT_TEMP : FONT_BODY);
    drawLine(gfx, top + 80, data.musicArtist, FONT_BODY);
    if (data.musicAlbum[0]) {
        drawLine(gfx, top + 108, data.musicAlbum, FONT_SMALL);
    }
}

static void drawNothing(Adafruit_GFX& gfx, const AppData& data) {
    drawText(gfx, TEXT_X, 138, "NOTHING PLAYING", FONT_SMALL);
    drawText(gfx, TEXT_X, 188, "The room is quiet", FONT_TEMP);
    if (data.musicValid) {
        drawText(gfx, TEXT_X, 230, "Play something in YouTube Music or", FONT_SMALL_BOLD);
        drawText(gfx, TEXT_X, 256, "Spotify in Chrome, it shows up here.", FONT_SMALL_BOLD);
    } else {
        drawText(gfx, TEXT_X, 230, "Add the browser extension from", FONT_SMALL_BOLD);
        drawText(gfx, TEXT_X, 256, "tools/desk-extension, then", FONT_SMALL_BOLD);
        drawText(gfx, TEXT_X, 282, "play YouTube Music or Spotify.", FONT_SMALL_BOLD);
    }
}

void MusicPage::draw(Adafruit_GFX& gfx, const AppData& data) {
    drawHeader(gfx, data);
    drawFooter(gfx, "Press: menu      Hold: back");

    bool active = MusicData::active(data);
    bool cover = active && MusicData::hasCover(data);
    if (cover) {
        // The cover is black on white whatever the UI colors are, like a photo
        gfx.fillRect(MARGIN, ART_Y, ART_SIZE, ART_SIZE, EPD_WHITE);
        gfx.drawBitmap(MARGIN, ART_Y, data.musicCover, ART_SIZE, ART_SIZE, EPD_BLACK);
    }
    if (active) {
        for (int16_t i = 0; i < 3; i++) {
            gfx.drawRect(MARGIN + i, ART_Y + i, ART_SIZE - 2 * i, ART_SIZE - 2 * i, COLOR_FG);
        }
        drawSong(gfx, data);
    } else {
        drawDashedSquare(gfx, MARGIN, ART_Y, ART_SIZE);
        drawNothing(gfx, data);
    }
    if (!cover) {
        drawMusicIcon(gfx, MARGIN + 30, ART_Y + 30, ART_SIZE - 60, active);
    }

    // Bottom row: the last song while nothing plays; where it comes from
    gfx.fillRect(MARGIN, ROW_LINE_Y, RIGHT - MARGIN, 2, COLOR_FG);
    if (!active && MusicData::hasLast(data)) {
        char last[96];
        drawText(gfx, MARGIN, 360, "LAST PLAYED", FONT_SMALL);
        snprintf(last, sizeof(last), data.musicArtist[0] ? "%s - %s" : "%s", data.musicTitle, data.musicArtist);
        fitText(gfx, last, 470, FONT_BODY);
        drawText(gfx, MARGIN, 388, last, FONT_BODY);
    }
    const char* status = active                 ? (data.musicPlaying ? "Playing" : "Paused")
                       : !data.musicValid       ? "Waiting for the extension"
                       : !data.musicOpen        ? "Tab closed"
                                                : "Not connected";  // Browser closed or asleep
    // Where it plays; before any song came, both are possible
    const char* source = !data.musicValid                      ? "BROWSER"
                       : data.musicSource == MUSIC_SPOTIFY     ? "SPOTIFY"
                                                               : "YOUTUBE MUSIC";
    drawTextRight(gfx, RIGHT, 360, source, FONT_SMALL_BOLD);
    drawTextRight(gfx, RIGHT, 388, status, FONT_BODY);
}
