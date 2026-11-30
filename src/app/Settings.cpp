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
    if (prefs.getString("stamp", "") != BUILD_STAMP) {
        const char* const KEEP[] = {"cal", "gh"};
        String kept[2];
        bool had[2];
        for (int i = 0; i < 2; i++) {
            had[i] = prefs.isKey(KEEP[i]);
            kept[i] = prefs.getString(KEEP[i], "");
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

    settings.wifiSsid = prefs.getString("ssid", "");
    settings.wifiPassword = prefs.getString("pass", "");
    settings.calendarUrl = prefs.isKey("cal") ? prefs.getString("cal", "") : String(CALENDAR_ICS_URL);
    settings.githubToken = prefs.isKey("gh") ? prefs.getString("gh", "") : String(GITHUB_TOKEN);
    settings.apPassword = prefs.getString("apPass", "");
    if (prefs.isKey("pages")) {
        settings.widgets = prefs.getString("pages", "");
    } else {
        // Saved before dedicated pages: widget pages ("w2") and whether Home comes first ("home")
        String widgets = prefs.isKey("w2") ? prefs.getString("w2", "") : String(DEFAULT_WIDGETS);
        settings.widgets = prefs.getBool("home", true) ? "@home|" + widgets : widgets;
    }
    settings.cityName = prefs.getString("city", "Kuopio");
    settings.cityLat = prefs.getFloat("lat", 62.89f);
    settings.cityLon = prefs.getFloat("lon", 27.68f);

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
