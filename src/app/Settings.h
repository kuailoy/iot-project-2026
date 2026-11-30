#pragma once

#include <Arduino.h>

// Settings kept in flash (NVS), so they survive restarts and re-flashing.
// Changed on the setup web page (SetupPortal).
struct Settings {
    String wifiSsid;       // Home Wi-Fi, "" = not set up yet: show the setup page
    String wifiPassword;
    String calendarUrl;    // iCal / webcal link, "" = no calendar
    String githubToken;    // Personal access token for the GitHub widget, "" = none
    String apPassword;     // Password of the setup Wi-Fi, made once on first start
    String widgets;        // Pages in order, e.g. "@home|clock:W,weather:M|@calendar" (WidgetLayout.h)
    String cityName;       // Weather location, shown on the screen
    float cityLat = 0;
    float cityLon = 0;

    bool hasWifi() const { return wifiSsid.length() > 0; }
};

namespace SettingsStore {

// Load everything. The calendar link and the GitHub token default to
// CALENDAR_ICS_URL and GITHUB_TOKEN from .env.local until one is saved on
// the settings page; the city to Kuopio.
// Returns true on the first start of a FIRST_SETUP=1 upload, when the saved
// settings were just cleared (main.cpp then turns the device off).
bool load(Settings& settings);

void save(const Settings& settings);

// FIRST_SETUP=1: after the upload the device stays off until it is turned on
// with the touch button held and the knob pressed. Kept in flash, so it also
// survives unplugging. Cleared once it was turned on that way.
bool waitingForFirstStart();
void firstStartDone();

}
