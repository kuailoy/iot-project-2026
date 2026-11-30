#include "NowPlaying.h"

#include <ArduinoJson.h>
#include <string.h>

#include "../app/PlainText.h"

namespace {

uint16_t seconds(JsonVariantConst value) {
    long s = value | 0L;
    return uint16_t(s < 0 ? 0 : s > 65535 ? 65535 : s);
}

int base64Value(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

// Decodes base64 into exactly `size` bytes; false if it is broken or has
// another length
bool decodeBase64(const char* text, uint8_t* out, size_t size) {
    size_t written = 0;
    uint32_t buffer = 0;
    int bits = 0;
    for (const char* p = text; *p != '\0' && *p != '='; p++) {
        int value = base64Value(*p);
        if (value < 0) {
            return false;
        }
        buffer = (buffer << 6) | uint32_t(value);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            if (written >= size) {
                return false;
            }
            out[written++] = uint8_t(buffer >> bits);
        }
    }
    return written == size;
}

}  // namespace

bool parseNowPlaying(const char* json, NowPlaying& out) {
    JsonDocument doc;
    if (deserializeJson(doc, json) || !doc["title"].is<const char*>() || !doc["playing"].is<bool>()) {
        return false;
    }
    out = NowPlaying();
    toPlainText(doc["title"], out.title, sizeof(out.title));
    toPlainText(doc["artist"] | "", out.artist, sizeof(out.artist));
    toPlainText(doc["album"] | "", out.album, sizeof(out.album));
    out.playing = doc["playing"];
    const char* source = doc["source"] | "youtube";
    out.source = strcmp(source, "spotify") == 0 ? MUSIC_SPOTIFY : MUSIC_YOUTUBE;
    out.position = seconds(doc["position"]);
    out.duration = seconds(doc["duration"]);
    if (out.duration > 0 && out.position > out.duration) {
        out.position = out.duration;
    }
    return true;
}

bool parseCover(const char* json, Cover& out) {
    JsonDocument doc;
    if (deserializeJson(doc, json) || !doc["title"].is<const char*>() || !doc["bits"].is<const char*>() ||
        (doc["size"] | 0) != MUSIC_COVER_SIZE) {
        return false;
    }
    toPlainText(doc["title"], out.title, sizeof(out.title));
    toPlainText(doc["artist"] | "", out.artist, sizeof(out.artist));
    return out.title[0] != '\0' && decodeBase64(doc["bits"], out.bits, sizeof(out.bits));
}
