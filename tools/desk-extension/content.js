// Runs inside music.youtube.com and open.spotify.com: reads the song and tells background.js,
// which sends it to the display. Sends on every change (song, play/pause)
// and every 15 s, so the display knows the tab is still open.

const HEARTBEAT_MS = 15000;
let lastKey = "";
let lastSent = 0;

function text(selector) {
  const element = document.querySelector(selector);
  return element ? element.textContent.trim() : "";
}

const SOURCE = location.hostname === "open.spotify.com" ? "spotify" : "youtube";

// The cover picture: the smallest one that is still at least 200 px
// (both sites list several sizes), else the biggest
function artwork(meta) {
  let best = null;
  for (const picture of (meta && meta.artwork) || []) {
    const size = parseInt(String(picture.sizes || "").split("x")[0], 10) || 0;
    const better = !best ||
      (size >= 200 ? best.size < 200 || size < best.size : best.size < 200 && size > best.size);
    if (better) {
      best = { src: picture.src, size };
    }
  }
  return best ? best.src : "";
}

// "1:42" or "1:02:03" in the page -> seconds, 0 if there is none
function seconds(selector) {
  const parts = text(selector).split(":").map(Number);
  if (parts.length < 2 || parts.some((n) => !isFinite(n))) {
    return 0;
  }
  return parts.reduce((total, n) => total * 60 + n, 0);
}

// Spotify's web player: everything from the page's "now playing" info (the
// same the browser's media controls show), times from the player bar
function readSpotify() {
  const meta = navigator.mediaSession && navigator.mediaSession.metadata;
  if (!meta || !meta.title) {
    return { title: "", playing: false, source: SOURCE };
  }
  // Not from a <video>: Spotify also loops short muted videos ("Canvas") next
  // to songs, which play while the music is paused
  let playing = false;
  const state = navigator.mediaSession.playbackState;
  if (state === "playing" || state === "paused") {
    playing = state === "playing";
  } else {
    // The play/pause button is labelled with what it would do ("Pause" while playing)
    const button = document.querySelector('[data-testid="control-button-playpause"]');
    playing = !!button && /pause/i.test(button.getAttribute("aria-label") || "");
  }
  return {
    title: meta.title,
    artist: meta.artist || "",
    album: meta.album || "",
    playing,
    position: seconds('[data-testid="playback-position"]'),
    duration: seconds('[data-testid="playback-duration"]'),
    art: artwork(meta),
    source: SOURCE,
  };
}

function read() {
  if (SOURCE === "spotify") {
    return readSpotify();
  }
  const video = document.querySelector("video");
  const meta = navigator.mediaSession && navigator.mediaSession.metadata;
  // The page's own "now playing" info, or else the player bar at the bottom
  const title = (meta && meta.title) || text("ytmusic-player-bar .title");
  if (!video || !title) {
    return { title: "", playing: false, source: SOURCE };  // Nothing loaded
  }
  const byline = text("ytmusic-player-bar .byline").split(" • ");  // "Artist • Album • 2015"
  return {
    title,
    artist: (meta && meta.artist) || byline[0] || "",
    album: (meta && meta.album) || "",
    playing: !video.paused && !video.ended,
    position: Math.floor(video.currentTime || 0),
    duration: isFinite(video.duration) ? Math.floor(video.duration) : 0,
    art: artwork(meta),  // Only used by background.js to make the cover
    source: SOURCE,
  };
}

function send(song) {
  try {
    chrome.runtime.sendMessage({ type: "song", song });
  } catch (error) {
    // The extension was reloaded: this old copy of the script can't send any more
  }
}

function check() {
  const song = read();
  const key = JSON.stringify([song.title, song.artist, song.album, song.playing]);
  if (key !== lastKey || Date.now() - lastSent >= HEARTBEAT_MS) {
    lastKey = key;
    lastSent = Date.now();
    send(song);
  }
}

setInterval(check, 2000);
// Media events don't bubble, but they can be caught on the way down
for (const name of ["play", "pause", "seeked", "ended"]) {
  document.addEventListener(name, check, true);
}
window.addEventListener("pagehide", () => send({ title: "", playing: false, source: SOURCE }));
