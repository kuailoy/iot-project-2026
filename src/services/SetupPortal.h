#pragma once

#include <memory>

#include <Arduino.h>
#include <DNSServer.h>
#include <WebServer.h>

#include "../app/Settings.h"
#include "ClaudeUsage.h"
#include "NowPlaying.h"

// Web pages of the device.
//
// First setup ("captive portal", only while no home Wi-Fi works):
// 1. The device opens its own Wi-Fi, "Desk-Setup-XXXX", with a password.
//    The screen shows a QR code with both, so a phone camera joins it.
// 2. A DNS server sends every name to the device, so the phone thinks it is
//    a hotel-style login network and opens the setup page by itself.
//    It is also reachable at http://192.168.4.1.
// 3. On the page the user picks the home Wi-Fi and types its password.
//    The device tries the network; if it works it is saved, otherwise the
//    page says so and setup goes on.
//
// Everything runs from loop(), so the screen and the knob keep working. No
// page waits for slow work: Wi-Fi scans run in the background and the city
// search in main.cpp's download task, while the page shows a spinner.
//
// All other settings are on the home Wi-Fi at http://desk.lan (or the
// device's IP), see startLan(): widgets of the second home page, weather
// city, calendar link, and changing the Wi-Fi (falls back to the old one).
//
// There is no login: anyone on the home Wi-Fi can open these pages. Forms
// carry a random token made at each start, so other web sites open in a
// browser on the same network can't send them (cross-site requests), and
// the saved calendar link (a secret address) is never sent back to a page.
// The library's server takes one connection at a time and waits up to 5 s
// for it to send its request. Browsers open a spare connection in advance
// and often send nothing on it, so the real request waited behind it: pages
// took seconds even on the home Wi-Fi. This drops a connection that stays
// silent; the browser simply opens a new one when it needs it.
class PortalServer : public WebServer {
public:
    using WebServer::WebServer;
    void handleClient() override;
};

class SetupPortal {
public:
    enum class State : uint8_t {
        OFF,           // Not running
        WAITING,       // Setup Wi-Fi is on, no phone yet
        PHONE_JOINED,  // A phone joined the setup Wi-Fi
        CONNECTING,    // Trying the home Wi-Fi from the page
        CONNECTED,     // It works, settings saved
        FAILED         // It didn't work, the user can try again
    };

    // Start the setup Wi-Fi and the page. `settings` is updated and saved
    // once the chosen home Wi-Fi works.
    void begin(Settings& settings);

    // Stop the setup Wi-Fi. The home Wi-Fi stays connected if it is.
    void end();

    // Serve the settings pages on the home Wi-Fi (http://desk.lan).
    // Call once connected; does nothing while the setup Wi-Fi is on.
    void startLan(Settings& settings);
    bool lanRunning() const { return lanOn; }
    // True while it moves the device to another Wi-Fi (from the settings page)
    bool switchingWifi() const { return switchState == Switch::PENDING || switchState == Switch::SWITCHING; }

    // City search on the settings page. It takes a few seconds (OpenWeatherMap
    // over HTTPS), so main.cpp runs it in the download task: it takes a new
    // query, runs findCities() and hands the answer back. Meanwhile the page
    // keeps asking (/city answers "202, not yet").
    bool takeCitySearch(String& query);
    void citySearchDone(const String& query, bool ok, const String& json);

    // True once after these were changed on the phone (already saved)
    bool takeWidgetsChanged();
    bool takeCityChanged();
    bool takeCalendarChanged();
    bool takeGithubChanged();
    bool takeWifiChanged();      // The home Wi-Fi was switched on the settings page

    // Claude plan usage sent by the browser extension (POST /claude).
    // True once per new message, with the numbers in `usage`.
    bool takeClaudeUsage(ClaudeUsage& usage);

    // What YouTube Music plays, sent by the browser extension (POST /music).
    // True once per new message.
    bool takeNowPlaying(NowPlaying& song);
    // A new album cover (POST /cover), or nullptr; once per cover
    std::unique_ptr<Cover> takeCover() { return std::move(receivedCover); }

    // Call often from loop()
    void loop();

    bool active() const { return state != State::OFF; }

    // True once after something the screen shows has changed
    bool takeChanged();

    // Connected, and the phone had a few seconds to show it: call end()
    bool finished() const;

    const String& networkName() const { return apName; }

    // One line for the screen, e.g. "Connecting to Home-WiFi..."
    String statusText() const;

private:
    struct Network {
        String ssid;
        int rssi;
        bool open;
        uint8_t channel;    // Of the strongest router with this name
        uint8_t bssid[6];
    };
    static constexpr int MAX_NETWORKS = 20;

    DNSServer dns;
    PortalServer server{80};
    bool routesAdded = false;
    bool lanOn = false;

    // Wi-Fi power saving makes every packet wait for the radio to wake up
    // (up to ~300 ms), and one page takes many packets. It is turned off while
    // someone uses the pages and back on once they stop (see keepAwake()).
    unsigned long pageUsedAt = 0;   // Last page request, 0 = none yet
    bool awake = false;             // Power saving is off for the pages
    void keepAwake();
    bool widgetsChanged = false;
    bool cityChanged = false;
    bool calendarChanged = false;
    bool githubChanged = false;
    bool wifiChanged = false;
    ClaudeUsage claudeUsage;
    bool claudeReceived = false;
    unsigned long claudeAtMs = 0;   // When the last numbers came, 0 = never
    NowPlaying nowPlaying;
    bool nowPlayingReceived = false;
    std::unique_ptr<Cover> receivedCover;
    String coverTitle;   // Song of the last cover, so /music can say if it is needed
    String coverArtist;

    // City search (see takeCitySearch)
    String cityQuery;              // What the page asks for now
    bool cityQueryNew = false;     // Not taken by main.cpp yet
    String cityResultQuery;        // The last finished search
    String cityResultJson;
    bool cityResultOk = false;

    // Switching the home Wi-Fi from the settings page
    enum class Switch : uint8_t { IDLE, PENDING, SWITCHING, DONE, FAILED };
    Switch switchState = Switch::IDLE;
    String switchSsid;
    String switchPassword;
    String oldSsid;
    String oldPassword;
    unsigned long switchStart = 0;
    bool mdnsRestart = false;
    void loopSwitch();
    void restartMdns();

    // Why the last home Wi-Fi attempt failed (Wi-Fi task writes it), 0 = no answer yet
    static volatile uint8_t lastDisconnectReason;
    static String failText(uint8_t reason, wl_status_t status);
    void restartAccessPoint();
    void startAccessPoint();
    Settings* settings = nullptr;

    State state = State::OFF;
    bool changed = false;
    String apName;

    // Random per start, in every form (see the comment at the top)
    String formToken;
    String tokenField() const;   // Hidden form field with the token
    bool validToken();           // The request carries it
    void sendExpired();          // Answer to a form without it

    Network networks[MAX_NETWORKS];
    int networkCount = 0;
    bool scanning = false;          // A scan runs in the background (startScan)
    unsigned long scanStart = 0;
    unsigned long scannedAt = 0;    // When the list was made, 0 = never

    String pendingSsid;
    String pendingPassword;
    unsigned long connectStart = 0;
    unsigned long connectedAt = 0;
    String failReason;
    // Tries of the first setup (see tryPending): the router from the scan,
    // to try it directly on its channel
    uint8_t pendingChannel = 0;     // 0 = not in the scan list
    uint8_t pendingBssid[6] = {};
    int connectTries = 0;
    int passwordRefusals = 0;       // Refusals that point at the password
    bool retryWanted = false;       // Refused, try again after RETRY_GAP_MS
    unsigned long lastTryAt = 0;
    uint8_t lastReason = 0;         // The last refusal of this attempt
    void tryPending();

    void setState(State next);
    // Look for networks and wait for the list (2-4 s): only when the setup starts
    void scanNow();
    // Look for networks in the background; pollScan() (from loop) takes the
    // list when it is ready, pages show "Looking for networks..." until then.
    // onHomeWifi: the device is serving pages over the home Wi-Fi, so a
    // failed scan must not stop that connection.
    void startScan(bool onHomeWifi);
    void pollScan();
    void readScan(int found);  // The list from a finished scan

    void addRoutes();
    void handleRoot();
    void handleWidgets();
    void handleWidgetsSave();
    void handleSettings();
    void handleSettingsSave();
    void handleCity();
    void handleWifiPage();
    void handleWifiSave();
    void handleWifiStatus();
    void handleClaude();
    void handleExtensionPreflight();  // CORS question before /claude and /music
    void handleMusic();
    void handleCover();
    void handleHello();     // GET /hello: "I am the desk display", for the extension's search
    void allowExtension();  // CORS headers for the Chrome extensions only
    bool requireJson();     // false (and an answer sent) if the body is not JSON
    // Network list and password fields, shared by setup and the Wi-Fi page
    String wifiFields(const String& preselect, const char* refreshLink);
    // ssid / password from a submitted form; false (and a page sent) if invalid
    bool readWifiForm(String& ssid, String& password);
    void handleSave();
    void handleStatus();
    void handleScan();
    void handleStyle();
    void redirectToRoot();
    // refreshSeconds > 0: the page opens refreshUrl after that many seconds
    void sendPage(const String& body, int refreshSeconds = 0, const char* refreshUrl = "/status");
    // icon = nullptr shows a spinner
    void sendStatusPage(const char* icon, const String& title, const String& text, const String& button,
                        int refreshSeconds = 0, const char* refreshUrl = "/status");
    // Spinner page while a scan runs; opens `url` again every second
    void sendScanning(const char* url);
};

// QR code that joins a Wi-Fi network ("WIFI:T:WPA;S:name;P:password;;"),
// understood by the iPhone and Android cameras. `bits` gets one bit per
// module, row by row, MSB first. Returns the modules per side, 0 on failure.
int makeWifiQrCode(const String& ssid, const String& password, uint8_t* bits, size_t bitsSize);

// Same for any text, e.g. a link
int makeQrCode(const String& text, uint8_t* bits, size_t bitsSize);
