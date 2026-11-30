#include "Settings.h"

#include <Preferences.h>
#include <esp_random.h>

#include "WidgetLayout.h"

// Calendar link from .env.local (tools/load_env.py), used until one is saved
#ifndef CALENDAR_ICS_URL
#define CALENDAR_ICS_URL ""
#endif
#ifndef GITHUB_TOKEN
#define GITHUB_TOKEN ""
#endif

// Test firmware that starts like a new device (platformio.ini)
#ifndef FIRST_SETUP
#define FIRST_SETUP 0
#endif
#if FIRST_SETUP
#include "BuildStamp.h"  // tools/build_stamp.py: a new stamp for every build
#endif

namespace {

constexpr const char* NAMESPACE = "settings";

// Reading a key that was never saved works (gives the default), but the
// library logs it as an error ("NOT_FOUND") on every start: check first
String readString(Preferences& prefs, const char* key, const String& fallback) {
    return prefs.isKey(key) ? prefs.getString(key, fallback) : fallback;
}

float readFloat(Preferences& prefs, const char* key, float fallback) {
    return prefs.isKey(key) ? prefs.getFloat(key, fallback) : fallback;
}

// 8 characters without look-alikes (no 0/o, 1/l/i), easy to type from the screen
String makePassword() {
    static const char CHARS[] = "abcdefghjkmnpqrstuvwxyz23456789";
    String password;
    for (int i = 0; i < 8; i++) {
        password += CHARS[esp_random() % (sizeof(CHARS) - 1)];
    }
    return password;
}

}  // namespace

namespace SettingsStore {

bool load(Settings& settings) {
    Preferences prefs;
    prefs.begin(NAMESPACE, false);
    bool cleared = false;

#if FIRST_SETUP
    // First start of this upload: forget the settings, so the welcome and Wi-Fi
    // setup come up like on a new device. The calendar link and the GitHub
    // token stay (they are long to type again). The stamp is kept, so the
    // next restarts keep what was set up.
    if (readString(prefs, "stamp", "") != BUILD_STAMP) {
        const char* const KEEP[] = {"cal", "gh"};
        String kept[2];
        bool had[2];
        for (int i = 0; i < 2; i++) {
            had[i] = prefs.isKey(KEEP[i]);
            kept[i] = readString(prefs, KEEP[i], "");
        }
        prefs.clear();
        for (int i = 0; i < 2; i++) {
            if (had[i]) {
                prefs.putString(KEEP[i], kept[i]);
            }
        }
        prefs.putString("stamp", BUILD_STAMP);
        prefs.putBool("waitOn", true);  // Off until touch + knob (main.cpp)
        cleared = true;
        Serial.println("FIRST_SETUP: settings cleared (calendar link and GitHub token kept)");
    }
#endif

    settings.wifiSsid = readString(prefs, "ssid", "");
    settings.wifiPassword = readString(prefs, "pass", "");
    settings.calendarUrl = readString(prefs, "cal", CALENDAR_ICS_URL);
    settings.githubToken = readString(prefs, "gh", GITHUB_TOKEN);
    settings.apPassword = readString(prefs, "apPass", "");
    if (prefs.isKey("pages")) {
        settings.widgets = readString(prefs, "pages", "");
    } else {
        // Saved before dedicated pages: widget pages ("w2") and whether Home comes first ("home")
        String widgets = readString(prefs, "w2", DEFAULT_WIDGETS);
        bool home = prefs.isKey("home") ? prefs.getBool("home", true) : true;
        settings.widgets = home ? "@home|" + widgets : widgets;
    }
    settings.cityName = readString(prefs, "city", "Kuopio");
    settings.cityLat = readFloat(prefs, "lat", 62.89f);
    settings.cityLon = readFloat(prefs, "lon", 27.68f);

    // First start: make the setup Wi-Fi password once and keep it
    if (settings.apPassword.length() < 8) {
        settings.apPassword = makePassword();
        prefs.putString("apPass", settings.apPassword);
    }
    prefs.end();
    return cleared;
}

void save(const Settings& settings) {
    Preferences prefs;
    prefs.begin(NAMESPACE, false);
    prefs.putString("ssid", settings.wifiSsid);
    prefs.putString("pass", settings.wifiPassword);
    prefs.putString("cal", settings.calendarUrl);
    prefs.putString("gh", settings.githubToken);
    prefs.putString("apPass", settings.apPassword);
    prefs.putString("pages", settings.widgets);
    prefs.putString("city", settings.cityName);
    prefs.putFloat("lat", settings.cityLat);
    prefs.putFloat("lon", settings.cityLon);
    prefs.end();
}


bool waitingForFirstStart() {
    Preferences prefs;
    prefs.begin(NAMESPACE, true);
    bool waiting = prefs.getBool("waitOn", false);
    prefs.end();
    return waiting;
}

void firstStartDone() {
    Preferences prefs;
    prefs.begin(NAMESPACE, false);
    prefs.remove("waitOn");
    prefs.end();
}

}
