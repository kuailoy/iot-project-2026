// Settings shared by background.js and the extension's window (options.html).
// An empty display address means: find the display on the network (discover.js).

const DEFAULTS = { device: "", org: "", minutes: 5 };

async function getSettings() {
  return chrome.storage.sync.get(DEFAULTS);
}

// What was sent last, or why it wasn't, per feature ("claude", "music")
async function setStatus(kind, text) {
  await chrome.storage.local.set({ [kind]: { text, at: Date.now() } });
}
