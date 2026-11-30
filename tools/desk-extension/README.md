# Desk display extension

One Chrome extension that sends two things from your browser to the desk display:

- **Claude usage** (Pro/Max: 5-hour session and weekly limit), for the **Claude** widget.
- **Now playing**: what YouTube Music or Spotify plays in the browser, for the **Music** page (menu → Music) and the **Now playing** widget.

## Install (Chrome, Edge, Brave)

1. Open `chrome://extensions`, turn on **Developer mode**.
2. **Load unpacked** → choose this folder (`tools/desk-extension`).
3. Click the extension's icon and fill in:
   - **Display address**: leave it empty, the extension finds the display by itself (see below).
     Type the display's IP (Menu → Settings on the display) only if it isn't found.
   - **Organization ID** (for Claude usage): leave it empty, it is taken from your claude.ai login in this browser
     (`/api/organizations`, the Pro/Max chat organization). Only if that fails: open claude.ai/settings/usage,
     DevTools → Network, find the request `/api/organizations/<ID>/usage` and copy the ID.
4. Everything is saved as you type. **Send now** sends the Claude usage, **Send a test** shows a test song on the display.

The computer and the display must be on the same Wi-Fi.

## Finding the display

With no address typed in, the extension looks for the display itself (`discover.js`) and remembers where it was.
The display answers `GET /hello` with `{"device": "desk-display", ...}`; the extension tries:

1. the address found last time,
2. the names `desk.local` and `desk.lan`,
3. the usual home networks (192.168.0.x, 192.168.1.x, 10.0.0.x, the iPhone hotspot 172.20.10.x and others):
   only networks whose router answers are searched, address by address. This takes up to a minute.

It searches when the browser starts and whenever the display stops answering (e.g. it got a new IP);
after a failed search it waits 3 minutes before the next one. **Find the display** in the window searches right away.
A network that isn't in the list (e.g. a school or office network) isn't searched: type the IP there. If you had the two older extensions
(Claude usage, Now playing) loaded, remove them; this one replaces both.

## Claude usage

Claude has no official API for these numbers. The extension reads them the same way the page
[claude.ai/settings/usage](https://claude.ai/settings/usage) does, in your own browser where you are logged in.
Your claude.ai cookies stay in the browser; only four numbers go to the display (`POST /claude`):

```json
{"session": 54, "session_resets": "2026-11-04T17:30:00+00:00", "weekly": 29, "weekly_resets": "2026-11-06T20:00:00+00:00"}
```

It sends when the browser starts, after a change in the window, and then every 5 minutes (the window can change this) while the browser is open.
The display shows "x min ago" on the widget when no numbers came for 30 minutes
(for example, the browser was closed).

## Now playing

The extension reads the song in the music.youtube.com or open.spotify.com tab and sends only these values to the display
(`POST /music`):

```json
{"title": "Fourth of July", "artist": "Sufjan Stevens", "album": "Carrie & Lowell", "playing": true, "position": 102, "duration": 218, "source": "youtube"}
```

It sends when the song or play/pause changes, and every 15 seconds while the tab is open.
The display moves the progress bar on by itself and redraws at most once a minute (E-Ink);
the song, artist and play/pause show right away. Without a message for a minute (browser closed),
the display shows "Nothing playing" with the last song.

**Spotify** works the same way, but only with the web player in the browser (open.spotify.com); the Spotify app
on the computer or phone can't be read by a browser extension. The display shows "Spotify" instead of
"YouTube Music". If both tabs are open, the display shows the one that plays; a paused tab doesn't push out
the shown one.

The display's fonts only have plain letters, so titles are converted first: accents are dropped
("Beyoncé" → "Beyonce"), Cyrillic is written in Latin letters ("Океан Ельзи" → "Okean Elzy"),
other scripts become "?" and emoji are left out.

**Cover:** for each new song the extension also sends its album cover, before the song itself, so the display
redraws once (`POST /cover`). The display shows only black and white, so `cover.js` cuts the picture square,
scales it to 200 × 200 and dithers it (Atkinson). Only these 5000 bytes go to the display:

```json
{"title": "Fourth of July", "artist": "Sufjan Stevens", "size": 200, "bits": "<base64, 1 bit per pixel, 1 = black>"}
```

The display answers `/music` with `{"cover": false}` when it has no cover for the song (e.g. it restarted);
the extension then sends it again (at most once a minute). The cover picture comes from YouTube Music's servers
(`lh3.googleusercontent.com`, `i.ytimg.com`) and Spotify's (`*.scdn.co`, `*.spotifycdn.com`), which is why the extension asks for access to them.

Playback controls from the display (play/pause, next) are not supported yet.

## Files

- `settings.js`: the default settings, shared by the window and the background worker.
- `background.js`: reads claude.ai and sends both kinds of messages to the display.
- `cover.js`: turns the album cover into the display's black and white 200 × 200 picture.
- `discover.js`: finds the display on the network.
- `content.js`: runs inside music.youtube.com and open.spotify.com and reads the song.
- `options.html`, `options.js`: the extension's window.

## When it stops working

The extension's window has a status line for each part: what was sent last, or why it wasn't.

- **Claude usage**: the claude.ai address is unofficial and may change. Fix `extract()` in `background.js`
  so it still sends the same four values; the display doesn't need to change.
- **Now playing**: the song is read from the page's media info (`navigator.mediaSession`), with the player bar
  at the bottom of the page as a fallback (`ytmusic-player-bar .title` and `.byline`). If YouTube Music changes
  its page, fix `read()` in `content.js`.
