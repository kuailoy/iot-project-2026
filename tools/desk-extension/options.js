const $ = (id) => document.getElementById(id);
const STATUS_KINDS = ["claude", "music"];

// An empty address field means: found automatically (discover.js)
async function load() {
  const { device, org, minutes } = await chrome.storage.sync.get(["device", "org", "minutes"]);
  $("device").value = device || "";
  $("org").value = org || "";
  $("minutes").placeholder = DEFAULTS.minutes;
  $("minutes").value = minutes || DEFAULTS.minutes;
  showStatus();
}

async function showStatus() {
  const { found, searchState, lastSearch } = await chrome.storage.local.get(["found", "searchState", "lastSearch"]);
  if (searchState === "searching") {
    $("found-status").textContent = "Searching this network (up to a minute)...";
  } else if (lastSearch && !lastSearch.ok) {
    $("found-status").textContent = "Not found. Is the display on the same Wi-Fi? Or type its IP.";
  } else if (found) {
    $("found-status").textContent = `Found at ${found.address}`;
  } else {
    $("found-status").textContent = "Not searched yet";
  }

  const { orgFound } = await chrome.storage.local.get("orgFound");
  $("org-status").textContent = !$("org").value.trim() && orgFound ? `Found: ${orgFound}` : "";

  const statuses = await chrome.storage.local.get(STATUS_KINDS);
  for (const kind of STATUS_KINDS) {
    const status = statuses[kind];
    $(`${kind}-status`).textContent = status
      ? `${status.text} (${new Date(status.at).toLocaleTimeString()})`
      : "Nothing sent yet";
  }
}

// Saved on every change: the window closes as soon as it loses focus (e.g.
// when copying the ID from DevTools), so there is no Save button to forget
async function save() {
  await chrome.storage.sync.set({
    device: $("device").value.trim(),
    org: $("org").value.trim(),
    minutes: Math.max(1, Number($("minutes").value) || DEFAULTS.minutes),
  });
  $("saved").textContent = "Saved";
}
for (const id of ["device", "org", "minutes"]) {
  $(id).addEventListener("input", save);
}

$("find").onclick = () => {
  $("found-status").textContent = "Searching this network (up to a minute)...";
  chrome.runtime.sendMessage("find");
};

$("claude").onclick = () => {
  $("claude-status").textContent = "Sending...";
  chrome.runtime.sendMessage("claude");
};

$("music").onclick = () => {
  $("music-status").textContent = "Sending...";
  chrome.runtime.sendMessage("music-test");
};

chrome.storage.onChanged.addListener((changes, area) => {
  if (area === "local") {
    showStatus();
  }
});

load();
