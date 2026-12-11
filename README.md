<div align="center">

# Desk

**A battery-powered 7.5" E-Ink display for your desk.**<br>
Clock, weather, indoor air, calendar, electricity prices, music, Pomodoro and more, built on the ESP32-S3.

![ESP32-S3](https://img.shields.io/badge/ESP32--S3-XIAO-E7352C?style=flat-square&logo=espressif&logoColor=white)
![PlatformIO](https://img.shields.io/badge/PlatformIO-Arduino-F5822A?style=flat-square&logo=platformio&logoColor=white)
![E-Ink](https://img.shields.io/badge/E--Ink-800%C3%97480-26272B?style=flat-square)
![Battery](https://img.shields.io/badge/power-LiPo%20battery-4C9A2A?style=flat-square)

<img src="docs/screens/home.png" width="640" alt="Home page: clock, weather, indoor temperature and the next event">

[Screens](#screens) · [Hardware](#hardware) · [Getting started](#getting-started) · [Controls](#controls) ·
[Pages](#pages) · [Widgets](#widgets) · [Development](#development)

</div>

---

## Screens

Every picture here is drawn by the firmware's own page code, compiled on a computer (see [Checks and preview](#checks-and-preview)).

<table>
  <tr>
    <td width="50%"><img src="docs/screens/home2-all.png" alt="Widget page"><br><b>Widget page</b> · arrange your own 4 × 3 grid</td>
    <td width="50%"><img src="docs/screens/calendar-1-month.png" alt="Calendar, month"><br><b>Calendar</b> · month and the day's events</td>
  </tr>
  <tr>
    <td><img src="docs/screens/calendar-3-week.png" alt="Calendar, week"><br><b>Calendar</b> · week view</td>
    <td><img src="docs/screens/electricity.png" alt="Electricity price"><br><b>Electricity</b> · spot price and the cheapest hours</td>
  </tr>
  <tr>
    <td><img src="docs/screens/music-cover.png" alt="Music"><br><b>Music</b> · now playing, with a dithered album cover</td>
    <td><img src="docs/screens/pomodoro-2-focus.png" alt="Pomodoro"><br><b>Pomodoro</b> · focus and break timer</td>
  </tr>
  <tr>
    <td><img src="docs/screens/home2-claude.png" alt="Claude usage widgets"><br><b>Claude usage</b> · session and weekly limits</td>
    <td><img src="docs/screens/home2-github.png" alt="GitHub widgets"><br><b>GitHub</b> · contribution graph in every size</td>
  </tr>
  <tr>
    <td><img src="docs/screens/menu.png" alt="Menu"><br><b>Menu</b> · every page with a live summary</td>
    <td><img src="docs/screens/setup.png" alt="Wi-Fi setup"><br><b>First setup</b> · scan the QR code to join</td>
  </tr>
  <tr>
    <td><img src="docs/screens/sleep.png" alt="Sleep"><br><b>Sleep</b> · screen saver with a quote</td>
    <td><img src="docs/screens/power-off.png" alt="Turned off"><br><b>Turned off</b> · the page stays without power</td>
  </tr>
</table>

## Hardware

| Part | Role |
| --- | --- |
| [Seeed Studio XIAO ESP32S3 (113991114)](https://www.mouser.fi/en/ProductDetail/Seeed-Studio/113991114) | Microcontroller, Wi-Fi, battery charging |
| [Adafruit eInk Breakout Friend with 32KB SRAM (4224)](https://www.digikey.fi/en/products/detail/adafruit-industries-llc/4224/10107219) | E-Ink controller board |
| [Adafruit 7.5" 800×480 Tri-Color eInk, bare display (6415)](https://www.digikey.fi/en/products/detail/adafruit-industries-llc/6415/27545882) | The screen (UC8179) |
| [Adafruit SCD-41 CO2, temperature and humidity sensor, STEMMA QT (5190)](https://www.digikey.fi/en/products/detail/adafruit-industries-llc/5190/15194670) | Indoor air |
| [Adafruit I2C STEMMA QT rotary encoder (5880)](https://www.digikey.fi/fi/products/detail/adafruit-industries-llc/5880/22596384) | The knob: turn, press, hold |
| [SunFounder TTP223 touch sensor (ST0246)](https://www.digikey.fi/en/products/detail/sunfounder/ST0246/22116807) | Touch button: next page, turn off and on |
| [Jauch LP305166JH LiPo battery](https://www.digikey.fi/en/products/detail/jauch-quartz/LP305166JH-PCM-2-WIRES-70MM/13540143) | Power |

The SCD-41 and the knob are daisy-chained on STEMMA QT (I2C). The touch button is on D0, which also wakes the
ESP32-S3 from deep sleep. The full wiring is in [`include/pins.h`](include/pins.h).

## Getting started

PlatformIO is used for building. If `pio` is not on your PATH, it is at `~/.platformio/penv/bin/pio`.

```sh
cp .env.example .env.local     # API keys, see below
pio run -t upload              # build, run the checks and flash
pio device monitor             # serial log, 115200
```

`.env.local` (git-ignored) holds the defaults that are built in:

| Name | Used for |
| --- | --- |
| `WEATHER_API_KEY` | OpenWeatherMap: weather and the city search |
| `CALENDAR_ICS_URL` | Calendar link, until one is saved on the settings page |
| `GITHUB_TOKEN` | GitHub widget, until one is saved on the settings page |

Without it the build still works, but there is no weather. Wi-Fi is never built in: on the first start the display
shows a QR code for the [Wi-Fi setup](#wi-fi-setup).

## Controls

| | Touch button | Knob |
| --- | --- | --- |
| **Tap / press** | Next page in the list | Menu, or the page's own action |
| **Hold** | 3 s: turn off | Back home, or refresh on Home |
| **Turn** | | Depends on the page |

Each page shows its knob actions at the bottom:

| Page | Turn | Press | Hold |
| --- | --- | --- | --- |
| Home | | menu | refresh |
| Widget page | next / previous widget page | | |
| Calendar | day (week in the week view) | day / week view | back |
| Electricity | today / tomorrow | menu | back |
| Music | | menu | back |
| Pomodoro | mode | pause | |
| Menu | choose | open | back |
| Sleep | | wake | |

## Wi-Fi setup

<img src="docs/screens/setup.png" width="420" align="right" alt="Wi-Fi setup screen">

On the first start (no home Wi-Fi saved) the screen shows a QR code and three steps:

1. Scan the QR code with the phone camera: the phone joins the device's own Wi-Fi, `Desk-Setup-XXXX`
   (its password is on the screen too, made once on the first start).
2. The phone opens the setup page by itself. If it doesn't, open `http://192.168.4.1`.
3. Choose the home Wi-Fi, type its password, then "Connect".
   The device tries the network. If it works, it is saved and the device restarts on it (a few seconds) and opens Home.
   Otherwise the page and the screen say what went wrong.

This page is only for the first setup (or when the saved Wi-Fi is gone: menu → Settings → press the knob).
Everything else is on the [settings page](#settings-page-desklan).

<br clear="right">

**Testing the first setup:** set `-D FIRST_SETUP=1` in `platformio.ini` and upload. The first start after the upload
forgets the saved settings (Wi-Fi, pages, city) and turns the device off, like a new device in its box (no power used
until it is needed). To turn it on, **hold the touch button and press the knob** (in either order); then the welcome
and setup screen comes up. A touch alone (e.g. while it is packed) or plugging it in sends it back to sleep; the screen
says what to do. Without a knob connected, a touch is enough.
The calendar link and the GitHub token are kept. Restarts after that keep the new setup; every new upload starts it again.
Set it back to 0 for normal firmware, which keeps the settings.

Code: `tools/build_stamp.py` (a new stamp for every build), `SettingsStore::load()` in `src/app/Settings.cpp`,
`initWiFi()`, `firstStartCombo()` in `src/main.cpp`.

## Settings page (desk.lan)

With the phone on the same Wi-Fi, open `http://desk.lan` (or the IP / QR code from menu → Settings).
`desk.lan` works when the router puts its devices' names in DNS (the device tells it the name `desk`).
Many routers do (OpenWrt and others that use `.lan`); a phone hotspot doesn't. `http://desk.local` (mDNS) works too, and the IP always works.

On the page:

- **Pages**: the pages the touch button goes through; add, remove and arrange them (see [Pages](#pages))
- **Weather city**: search by name (OpenWeatherMap geocoding, uses `WEATHER_API_KEY`) and pick one of the matches
- **Calendar link**
- **GitHub token**
- **Wi-Fi**: switch to another network. If the new one doesn't work within ~20 s, the display goes back to the old one.

There is no login: anyone on the same Wi-Fi can open the page. Other web sites can't use it through your browser
(the forms need a token from the page itself), and the saved calendar link is never shown again.
All settings are kept in the ESP32's flash (`src/app/Settings.cpp`), not in the code.
Only 2.4 GHz networks work; WPA2-Enterprise networks such as eduroam are not supported.

No page waits for slow work, so the screen and the knob keep working:
- The Wi-Fi scan runs in the background, and the page shows "Looking for networks..." meanwhile.
- The city search runs in the download task, and the page asks again until the answer is there.

Two things keep the pages quick:
- Wi-Fi power saving makes each packet wait for the radio (up to ~300 ms). It is turned off from the first page
  request until the pages rest for 2 minutes. Messages from the browser extension don't count.
- The web server handles one connection at a time. Browsers open spare connections that send nothing,
  so a connection that is silent for 1 s is dropped (`PortalServer`) and doesn't hold up the real request for 5 s.

The style of all pages is one file, `src/web/style.css`. At build time `tools/web_assets.py` gzips it into
the firmware (about 1.6 KB). Browsers keep it, so it is sent only once.

Code: `src/services/SetupPortal.cpp` (setup Wi-Fi, web page), `src/ui/pages/SetupPage.cpp` (screen).

## Pages

The touch button goes through a list of pages in order, then back to the first. The list is set on the settings page
(`http://desk.lan` → Pages). It can hold:
- **Dedicated pages**, each at most once. Their layout is fixed:
  - **Home**: clock, weather, indoor, next event;
  - **Calendar**;
  - **Electricity**;
  - **Music**;
  - **Pomodoro**.
- Up to 5 **widget pages** that you arrange yourself (see [Widgets](#widgets)).

The default list is Home and one widget page.

On the settings page the pages are a numbered list, in the order the touch button shows them:
- Tap a page to open it; the arrows on the open page move it up or down in the list.
- **Add page** offers a widget page and the dedicated pages that aren't in the list yet.
- **Remove page** (red, next to the open page's name) takes it out right away; **Undo** brings it back until the next
  change. One page always stays.
- A dedicated page only shows what it does, its layout is fixed.
- A widget page shows a preview: drag widgets to reorder them, or tap one to resize it, move it, remove it or send it
  to another widget page. **+ Add widget** opens the list of widgets.
- Removing Home is fine: waking up and going back then open the first page of the list.

On the device, each page keeps its own controls. For example, on the Calendar the knob changes the day, and on a
widget page it switches widget pages. Pages that aren't in the list stay in the menu. A tap on a page that isn't in
the list (the menu, for example) opens the first page. Holding the touch button on any page of the list turns the
device off. On widget pages, dots at the bottom show where the page is in the whole list.

The serial monitor shows every tap and the page it opens (`Touch: tap (120 ms)`, `Screen: page 3 of 5, Calendar`).
A tap acts when the finger is lifted, so a hold isn't also a tap.
A touch shorter than 30 ms is a spike, e.g. from the E-Ink's power, not a finger, and it is ignored
(`Touch: ignored a 4 ms spike`). Otherwise such spikes could skip pages.

The list is saved as one text, pages separated by `|`, dedicated pages starting with `@`:
`@home|clock:L,date:S|@calendar|github:W,price:M` (`src/app/WidgetLayout.*`, NVS key `pages`).
A layout saved by an older version is read as before.

The system screens are not in the list: the menu, Settings (address and QR code), the Wi-Fi setup, sleep and
"Turned off".

### Turning off

On a page of the list, hold the touch button for 3 seconds. The screen shows "Turned off" with the time,
and once you lift your finger the device goes into deep sleep (Wi-Fi, CO2 sensor and screen off; E-Ink keeps the page without power).

Touch the button again to turn it on: Home comes back within a few seconds, with the clock right away
(the ESP32 keeps the time while off), and weather, indoor values and events follow as they arrive.
The Wi-Fi connects straight to the router and channel it used last time, without scanning every channel.
Downloads run in a task of their own (`src/services/Downloader.*`), so the controls never wait for the network.

Code: `powerOff()` and the touch handling in `handleInput()` in `src/main.cpp` (tap or hold: `src/app/PressGesture.h`), `src/ui/pages/PowerOffPage.cpp`.

## Widgets

A widget page is a 4 × 3 grid of widgets (no clock header or hint footer), with lines between them like on Home.
Its layout is edited on the settings page (`http://desk.lan` → Pages → a widget page). The editor works like a phone
home screen: drag widgets to reorder them, tap one to change its size, move it or remove it, and add new ones.

| Size | Cells |
| --- | --- |
| Small | 1 × 1 |
| Medium | 2 × 1 |
| Large | 2 × 2 |
| Wide | 4 × 1 |

Widgets: clock, date, weather, indoor (temperature, humidity, CO2), CO2, next event, today's events, Claude usage,
electricity price, GitHub, now playing.
Widgets are placed in order in the first free spot, so the ones that don't fit are shown on the phone as "doesn't fit".

Code: `src/app/WidgetLayout.*` (layout), `src/ui/pages/WidgetPage.cpp` (drawing), `handleWidgets()` in `src/services/SetupPortal.cpp` (editor).

### Weather

<img src="docs/screens/home2-weather.png" width="640" alt="Weather widget in every size">

The large and wide weather widgets also show feels like, wind (m/s and where it comes from), sunrise and sunset,
all from the same OpenWeatherMap request.
The weather icon (Home and the medium, large and wide widgets) comes from the weather code. There are 14 icons:
- clear, few clouds, clouds, overcast;
- drizzle, rain, heavy rain, thunderstorm, snow, sleet;
- mist, wind;
- a moon instead of the sun between sunset and sunrise.

<img src="docs/screens/weather-icons.png" width="640" alt="All 14 weather icons">

Code: `src/ui/WeatherIcons.cpp`; `tools/ui-preview/out/weather-icons.png` shows them all.

### Now playing and the Music page

<img src="docs/screens/home2-music.png" width="640" alt="Now playing widget in every size">

The **Now playing** widget and the **Music** page (menu → Music) show what YouTube Music or Spotify's web player plays
in your browser (title, artist, album, cover), sent by a small Chrome extension (`POST /music`).
Setup: [`tools/desk-extension/README.md`](tools/desk-extension/README.md).
The Music page also shows the album cover, dithered to black and white by the extension (`POST /cover`, 200 × 200);
the Now playing widget shows it smaller in the M, L and W sizes (S has no room).
Song titles are made plain ASCII on the device (`src/app/PlainText.*`): accents dropped, Cyrillic in Latin letters,
emoji left out.

Code: `src/services/NowPlaying.*` (song and cover messages), `src/app/MusicData.h`, `tools/desk-extension/cover.js`, `src/ui/pages/MusicPage.cpp`, `drawMusic()` in `src/ui/pages/WidgetPage.cpp`.

### Claude usage

How much of your Claude plan's 5-hour session and weekly limit is used, with reset times.
Claude has no official API for this, so the same Chrome extension reads it in your logged-in browser and sends
only the numbers to the display (`POST /claude`). Setup: [`tools/desk-extension/README.md`](tools/desk-extension/README.md).

### GitHub

Your contribution graph of the last year, like on your GitHub profile (a column per week, Sunday at the top).
The screen has no greens, so busier days are bigger black squares and days without contributions are small dots.
Next to it: contributions today, in the last year, and the current streak (the large size shows the last two as big numbers).

It needs a GitHub personal access token: github.com → Settings → Developer settings → Personal access tokens.
A fine-grained token without any permissions is enough (public contributions). Paste it on the settings page (`desk.lan`),
or set `GITHUB_TOKEN` in `.env.local`. The GraphQL API is asked every 30 minutes.

Code: `src/services/GitHubService.cpp` (download), `GitHubParser.cpp` (answer), `src/app/GitHubData.h`, `drawGitHub()` in `src/ui/pages/WidgetPage.cpp`.

### Electricity

The spot price now and whether it is cheap; bigger sizes add the day's chart and the cheapest 3 hours.
See [Electricity price](#electricity-price).

## Calendar

The device reads any calendar that has an iCal (`.ics` / `webcal://`) link: Tuudo, Google, Outlook, Apple.

1. Get the link. Tuudo: the calendar sync link. Google: Settings → your calendar → "Secret address in iCal format".
2. Paste it on the settings page (`desk.lan`). Keep it private: anyone with the link can read the calendar.
   After saving, the page only shows the link's site; leave the field empty to keep it.
   `CALENDAR_ICS_URL` in `.env.local` is only used until a link is saved there.
3. The calendar is downloaded every 30 minutes, and when you hold the knob on the Home page.

<table>
  <tr>
    <td width="50%"><img src="docs/screens/calendar-1-month.png" alt="Calendar day view"><br>Day view</td>
    <td width="50%"><img src="docs/screens/calendar-3-week.png" alt="Calendar week view"><br>Week view</td>
  </tr>
</table>

Open it from the menu → Calendar. The day view shows the month with a dot on days that have events, and the events of the chosen day;
the week view shows seven columns. Turn the knob for the next or previous day (week in the week view), press to switch between the two views,
hold to go back to Home.

The parser (`src/services/IcsParser.cpp`, download in `CalendarService.cpp`) keeps events from this week's Monday to 8 weeks ahead (at most 200); the weeks after this one are used for the next event on Home.
It handles recurring events, excluded dates, moved or cancelled occurrences and all-day events.
If a feed has more than that (or more than 48 recurring events), the days that may be missing events show "Too many events" instead of looking free.
Times with a time zone are read as Finnish time, and titles are cut before course codes ("IoT Project 1 IT24SP (IT00BD93-3002)/ ..." becomes "IoT Project 1 IT24SP").

## Electricity price

<img src="docs/screens/electricity.png" width="640" alt="Electricity price page">

Finnish spot prices from the free [spot-hinta.fi](https://spot-hinta.fi) API (no key, no setup).
The prices include VAT (25.5 %) and are shown in c/kWh; the price "now" is the current 15-minute price.

Open it from the menu → Electricity (the menu line shows the price now). The page shows the price now, the day's average,
an hourly chart (▼ = this hour) and the cheapest 3 hours in a row, filled black in the chart (for today, counted from now).
Turn the knob for tomorrow: the prices for tomorrow come out in the afternoon (about 14:00).
Press opens the menu, hold goes back to Home. It can also be added as a widget.

The API allows only one request a minute per IP; too many give HTTP 429 and can block the IP for a while.
So the device asks rarely (`pricesInterval()` in `src/app/FetchSchedule.h`): every 6 hours, every 30 minutes after 14:00 until tomorrow's prices are there,
every 5 minutes while today's prices are missing, and never more often than every 2 minutes (also when you hold to refresh).

Code: `src/services/ElectricityService.*` (download), `src/app/ElectricityData.h` (price now, daily stats, cheapest hours),
`src/ui/pages/ElectricityPage.cpp` (page).

## E-Ink display driver

Panel: ZJY800480-075AABMFGN-R (7.5", 800×480, black/white/red, UC8179 controller).
Driver: `src/display/` — `EinkDisplay` (refresh), `EinkLuts.h` (waveforms), `EinkBenchmark` (timing test).
Register values follow the panel datasheet (C22259-001 v1.3); page numbers are in the code comments.

### Switching modes

Set the flags in `platformio.ini`, then flash as usual:

| Flag | Values |
| --- | --- |
| `EPD_MODE` | `0` stock black/white/red (~29 s) · `1` black/white with the panel's own waveform · `2` black/white with our fast waveforms (default) |
| `EPD_WAVEFORM` | Mode 2: `0` normal waveforms, `1` fast set (~40% quicker, fainter, more ghosting) |
| `EPD_FRAME_RATE` | `50` (default), `70`, `100`, … Every waveform gets shorter at a higher rate, but contrast may drop |
| `EPD_FORCE_TEMP` | Modes 0/1: temperature in °C used to pick the panel's waveform, `-128` = off |
| `EPD_KEEP_POWER_MS` | Keep the booster on for quick follow-up updates, `0` = power off after every refresh |
| `EPD_CLEAN_EVERY` | Mode 2: deep-clean refresh after this many fast updates (default 10) |
| `EPD_BENCHMARK` | `1` = run the benchmark instead of the app and print a timing table on the serial monitor |

In mode 2 the UI uses the `PARTIAL` waveform (only changed pixels are driven), `FULL_CLEAN` at start-up and every `EPD_CLEAN_EVERY` updates.
Code can also call `fullRefresh(EinkLutId::FAST_FULL)`, `updateRegion(x, y, w, h)`, `clean()` and `sleep()`.

### Tuning the waveforms

All waveforms are in `src/display/EinkLuts.h` as data: a level and a frame count for each phase.
Frames are 20 ms at 50 Hz.

- Changed pixels look grey, or ghosts stay: make the phases longer.
- It's too slow: switch to the fast set (`EPD_WAVEFORM=1`), make the phases shorter, or raise `EPD_FRAME_RATE`.
- The build fails if a waveform is not DC-balanced (it would damage the panel over time) or if the six LUTs of one set have different timing.

The `PARTIAL` waveform comes from GxEPD2 (`GxEPD2_750_T7`), which is tuned for a black/white panel.
This panel is tri-colour, so it may need longer phases.

### Measured results

Not measured yet. Run with `EPD_BENCHMARK=1` and paste the table here.
Expected waveform time at 50 Hz: PARTIAL 1.4 s, FAST_FULL 1.2 s, FULL_CLEAN 4 s, plus ~0.2 s for power on/off and data.

### Known trade-offs

- Black/white modes can't show red.
- Fast waveforms leave some ghosting; `FULL_CLEAN` removes it, with a few seconds of flashing.
- If a red tint builds up over time, switch to `EPD_MODE=0` once: the stock waveform resets the red particles.
- VCOM is fixed at −2.0 V (`EPD_VCOM`). This panel's real value is unknown, and the breakout probably can't read it back.
- `updateRegion` saves only data transfer time; the waveform takes as long as a full-screen partial update.
- If region updates appear in the wrong place, the vertical window mapping in `EinkDisplay::runRefresh` is the first suspect.
- The panel is rated for 1,000,000 updates; a clock that refreshes every minute uses about 525,000 a year.

## Development

### Checks and preview

`tools/ui-preview/build.sh` builds the UI on the computer, runs the checks (parsers, layout, prices, dates,
buttons, Pomodoro...) and saves every page as a picture in `tools/ui-preview/out/`.
The checks also run on every firmware build, just before linking (`tools/run_checks.py`):

- If a check fails, the build stops and nothing is uploaded. The output names each failed check.
- They need `sh` and `g++`; on a computer without them (e.g. Windows without Git Bash) they are skipped with a warning.
- `SKIP_CHECKS=1 pio run` builds once without them.

The screenshots in this README are made from those pictures. After changing a page, update them:

```sh
bash tools/ui-preview/build.sh
python3 tools/ui-preview/screenshots.py   # → docs/screens/
```

### Repository structure

```text
.
├── platformio.ini     # PlatformIO board, framework and library configuration
├── include/           # Wiring definitions
├── src/               # Firmware source (app, services, UI, display driver, web style)
├── tools/             # UI preview and checks, font generator, browser extension, build scripts
├── assets/            # UI reference images and project visuals
├── docs/              # Project documentation and README screenshots
└── meetings/          # Meeting notes and decisions
```

### Workflow

Keep the project management simple:

- **If it is a task, create an Issue.** Issues are for tasks, problems, ideas and things that need discussion.
- **If it is code, create a Pull Request.** PRs are for code changes and other changes that need review.
- **If it is a meeting, add a meeting note** in `meetings/YYYY-MM-DD.md`.

```text
Issue → Work → Pull Request → Review → Merge
```

When a task is completed, close the related Issue. Git commands: [git quick reference](docs/git-quick-reference.md).

### Project timeline

| Milestone | Deadline |
| --- | --- |
| Project proposal | Sep 30 |
| Project plan review | Oct 8 |
| Preliminary technical report | Oct 31 |
| Final technical report | Dec 8 |
| Final presentation (Trade Fair) | Dec 10 |
