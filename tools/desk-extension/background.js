// Sends two things from this browser to the desk display:
//  - Claude plan usage, read from claude.ai where you are logged in, every few minutes (POST /claude):
//      {"session": 54, "session_resets": "...", "weekly": 29, "weekly_resets": "..."}
//  - what YouTube Music or Spotify's web player plays (content.js tells us), on every change (POST /music):
//      {"title": "...", "artist": "...", "album": "...", "playing": true, "position": 102, "duration": 218}
// Only these values leave the browser, and only to the display. Your claude.ai
// cookies never leave the browser.

importScripts("settings.js", "discover.js", "cover.js");

// ---------- Claude usage ----------
// The claude.ai address is not an official API: if claude.ai changes it,
// only extract() below needs fixing, not the display.

// Session (5-hour) and weekly numbers from the claude.ai answer
function extract(usage) {
  const pick = (windowName, limitKind) => {
    const w = usage[windowName];
    if (w && typeof w.utilization === "number") {
      return { percent: w.utilization, resets: w.resets_at || "" };
    }
    const limit = (usage.limits || []).find((l) => l.kind === limitKind);
    if (limit && typeof limit.percent === "number") {
      return { percent: limit.percent, resets: limit.resets_at || "" };
    }
    return null;
  };
  const session = pick("five_hour", "session");
  const weekly = pick("seven_day", "weekly_all");
  if (!session || !weekly) {
    throw new Error("claude.ai answered in an unknown format");
  }
  return {
    session: session.percent,
    session_resets: session.resets,
    weekly: weekly.percent,
    weekly_resets: weekly.resets,
  };
}

// GET from claude.ai with this browser's login
async function claudeGet(path) {
  const answer = await fetch(`https://claude.ai${path}`, { credentials: "include" });
  if (answer.status === 401 || answer.status === 403) {
    throw new Error("not logged in to claude.ai in this browser");
  }
  if (!answer.ok) {
    throw new Error(`claude.ai answered ${answer.status}`);
  }
  return answer.json();
}

// The organization to read: the ID typed in the window, else the account's
// own claude.ai organization (asked once, kept as "orgFound")
async function organizationId(settings) {
  if (settings.org) {
    return settings.org;
  }
  const { orgFound } = await chrome.storage.local.get("orgFound");
  if (orgFound) {
    return orgFound;
  }
  const orgs = await claudeGet("/api/organizations");
  const list = (Array.isArray(orgs) ? orgs : []).filter((o) => o && o.uuid);
  const can = (o, pattern) => (o.capabilities || []).some((c) => pattern.test(c));
  // The chat organization (Pro/Max first), not an API-only one
  const org = list.find((o) => can(o, /^claude_(pro|max)/)) || list.find((o) => can(o, /^chat$/)) || list[0];
  if (!org) {
    throw new Error("no claude.ai organization found, type its ID");
  }
  await chrome.storage.local.set({ orgFound: org.uuid });
  return org.uuid;
}

async function sendClaude() {
  const settings = await getSettings();
  try {
    const org = await organizationId(settings);
    let usage;
    try {
      usage = await claudeGet(`/api/organizations/${encodeURIComponent(org)}/usage`);
    } catch (error) {
      if (!settings.org) {
        await chrome.storage.local.remove("orgFound");  // Maybe another account now: ask again next time
      }
      throw error;
    }
    const numbers = extract(usage);

    const { answer: sent } = await postToDisplay("/claude", numbers);
    if (!sent.ok) {
      throw new Error(`the display answered ${sent.status}`);
    }
    await setStatus("claude", `Sent: session ${Math.round(numbers.session)}%, week ${Math.round(numbers.weekly)}%`);
  } catch (error) {
    const reason = error instanceof TypeError ? "can't reach claude.ai" : error.message;
    await setStatus("claude", `Not sent: ${reason}`);
  }
}

// Sends now and then every few minutes
async function scheduleClaude() {
  const settings = await getSettings();
  await chrome.alarms.clear("claude");
  const minutes = Math.max(1, Number(settings.minutes) || DEFAULTS.minutes);
  await chrome.alarms.create("claude", { periodInMinutes: minutes });
  await sendClaude();
}

// When the browser starts: check the display is where it was (or find it),
// then start sending
async function start() {
  const { device } = await getSettings();
  if (!device) {
    await findDisplay(false);
  }
  await scheduleClaude();
}

chrome.runtime.onInstalled.addListener(start);
chrome.runtime.onStartup.addListener(start);
chrome.alarms.onAlarm.addListener((alarm) => {
  if (alarm.name === "claude") {
    sendClaude();
  }
});
// Changed in the extension's window (saved while typing): start again once
// the typing stops
let settingsTimer = null;
chrome.storage.onChanged.addListener((changes, area) => {
  if (area === "sync" && ("org" in changes || "minutes" in changes || "device" in changes)) {
    clearTimeout(settingsTimer);
    settingsTimer = setTimeout(scheduleClaude, 1500);
  }
});

// ---------- Now playing ----------
// The display's fonts are plain ASCII, so titles are transliterated here.

const CYRILLIC = {
  а: "a", б: "b", в: "v", г: "h", ґ: "g", д: "d", е: "e", є: "ie", ж: "zh", з: "z", и: "y", і: "i",
  ї: "i", й: "i", к: "k", л: "l", м: "m", н: "n", о: "o", п: "p", р: "r", с: "s", т: "t", у: "u",
  ф: "f", х: "kh", ц: "ts", ч: "ch", ш: "sh", щ: "shch", ь: "", ю: "iu", я: "ia", ы: "y", э: "e",
  ё: "io", ъ: "",
};
const OTHER = {
  "ß": "ss", "æ": "ae", "ø": "o", "œ": "oe", "ł": "l", "đ": "d", "‘": "'", "’": "'",
  "“": '"', "”": '"', "–": "-", "—": "-", "…": "...", "•": "-", " ": " ",
};

// "Beyoncé" -> "Beyonce", "Океан Ельзи" -> "Okean Elzy"; letters with no
// plain form (Chinese, Greek...) become "?", emoji are dropped
function ascii(text) {
  let out = "";
  for (const ch of (text || "").normalize("NFC")) {
    const lower = ch.toLowerCase();
    if (lower in CYRILLIC) {
      const plain = CYRILLIC[lower];
      out += ch !== lower ? plain.charAt(0).toUpperCase() + plain.slice(1) : plain;
    } else if (lower in OTHER) {
      out += OTHER[lower];
    } else {
      const plain = ch.normalize("NFKD").replace(/[̀-ͯ]/g, "");
      if (/^[\x20-\x7e]+$/.test(plain)) {
        out += plain;
      } else if (/[\p{L}\p{N}]/u.test(ch)) {
        out += "?";
      }
    }
  }
  return out.replace(/\s+/g, " ").trim();
}

const COVER_RETRY_MS = 60 * 1000;  // A cover the display didn't get is sent again after this

// Sends the song's cover; returns a few words for the status. Remembered per
// song (storage.session survives the background going to sleep), so each
// cover is sent once, not with every 15 s message.
async function sendCover(song, body, key) {
  await chrome.storage.session.set({ coverSent: { key, at: Date.now() } });
  try {
    const bits = await coverBits(song.art);
    const { answer } = await postToDisplay("/cover", {
      title: body.title,
      artist: body.artist,
      size: COVER_SIZE,
      bits,
    });
    return answer.ok ? "with cover" : `cover not taken (${answer.status})`;
  } catch (error) {
    return `no cover: ${error.message}`;
  }
}

async function sendSong(song) {
  const body = {
    title: ascii(song.title),
    artist: ascii(song.artist),
    album: ascii(song.album),
    playing: !!song.playing,
    position: Math.max(0, Math.round(song.position || 0)),
    duration: Math.max(0, Math.round(song.duration || 0)),
    source: song.source === "spotify" ? "spotify" : "youtube",
  };
  const key = JSON.stringify([body.title, body.artist, song.art || ""]);
  const { coverSent = {} } = await chrome.storage.session.get("coverSent");
  let coverNote = "";
  try {
    // A new song: its cover first, so the display draws the song once, with it
    if (song.art && body.title && coverSent.key !== key) {
      coverNote = await sendCover(song, body, key);
    }
    const { answer } = await postToDisplay("/music", body);
    if (!answer.ok) {
      await setStatus("music", `Not sent: the display answered ${answer.status}`);
      return;
    }
    // The display says it has no cover for this song (e.g. it restarted)
    const reply = await answer.json().catch(() => ({}));
    if (song.art && body.title && reply.cover === false && !coverNote &&
        !(coverSent.key === key && Date.now() - coverSent.at < COVER_RETRY_MS)) {
      coverNote = await sendCover(song, body, key);
    }
    if (body.title) {
      const note = coverNote ? ` (${coverNote})` : "";
      await setStatus("music", `Sent: ${body.playing ? "" : "(paused) "}${body.artist ? body.artist + " - " : ""}${body.title}${note}`);
    } else {
      await setStatus("music", "Sent: nothing playing");
    }
  } catch (error) {
    await setStatus("music", `Not sent: ${error.message}`);
  }
}

// Only one music tab is shown (e.g. YouTube Music and Spotify both open): the
// one that plays. Another tab takes over when it starts playing, or when the
// shown one has nothing any more; a paused tab never pushes out the shown one,
// so two open tabs don't take turns on the display.
async function fromShownTab(tabId, song) {
  const { tabId: shown } = await chrome.storage.session.get("tabId");
  if (shown !== undefined && shown !== tabId && !song.playing) {
    return false;
  }
  if (song.title) {
    await chrome.storage.session.set({ tabId });
  } else {
    await chrome.storage.session.remove("tabId");  // Nothing here any more: free for another tab
  }
  return true;
}

// The shown music tab was closed: tell the display right away
chrome.tabs.onRemoved.addListener(async (tabId) => {
  const { tabId: musicTab } = await chrome.storage.session.get("tabId");
  if (tabId === musicTab) {
    await chrome.storage.session.remove("tabId");
    sendSong({ title: "", playing: false });
  }
});

// ---------- Messages from content.js and the extension's window ----------

chrome.runtime.onMessage.addListener((message, sender) => {
  if (message && message.type === "song") {
    const song = message.song;
    if (!sender.tab) {
      sendSong(song);
    } else {
      fromShownTab(sender.tab.id, song).then((shown) => shown && sendSong(song));
    }
  } else if (message === "claude") {
    sendClaude();
  } else if (message === "find") {
    findDisplay(true);  // The window shows the result (storage "found", "searchState")
  } else if (message === "music-test") {
    // Shows on the display until the next real message (15 s)
    sendSong({ title: "Test from the browser", artist: "Desk display", playing: false });
  }
});
