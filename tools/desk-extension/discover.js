// Finds the desk display on the network, so no address has to be typed in.
// The display answers GET /hello with {"device": "desk-display", ...}.
//
// Browser extensions can't use mDNS directly, so the search goes:
//  1. the address found last time (and its network, if the display got a new IP)
//  2. the names desk.local and desk.lan
//  3. the usual home networks: first their router (x.x.x.1 / .254) is tried, and
//     only networks whose router answers are searched address by address
//
// The address found is kept in chrome.storage.local ("found").

const HELLO_TIMEOUT_MS = 1500;
const NAME_TIMEOUT_MS = 6000;     // desk.local can take a few seconds on some systems
const PARALLEL = 32;              // Requests at the same time while searching a network
const SEARCH_AGAIN_MS = 3 * 60 * 1000;  // After a failed search, wait before the next one

const NAMES = ["desk.local", "desk.lan"];

// First three parts of usual home networks; "172.20.10" is the iPhone hotspot
const NETWORKS = [
  "192.168.1", "192.168.0", "192.168.2", "192.168.8", "192.168.10", "192.168.31",
  "192.168.43", "192.168.50", "192.168.68", "192.168.86", "192.168.100", "192.168.178",
  "10.0.0", "10.0.1", "10.1.1", "172.20.10",
];

// The iPhone hotspot only has addresses .1 to .14
function lastHost(network) {
  return network === "172.20.10" ? 14 : 254;
}

// True if the display answers at this address
async function isDisplay(address, timeoutMs = HELLO_TIMEOUT_MS) {
  try {
    const answer = await fetch(`http://${address}/hello`, {
      signal: AbortSignal.timeout(timeoutMs),
      cache: "no-store",
    });
    if (!answer.ok) {
      return false;
    }
    const json = await answer.json();
    return json && json.device === "desk-display";
  } catch (error) {
    return false;
  }
}

// True if something (usually the router) answers at all, even with an error
// page or a refused connection. A network that isn't there gives a timeout.
async function answersAtAll(address) {
  const start = Date.now();
  try {
    await fetch(`http://${address}/hello`, { signal: AbortSignal.timeout(HELLO_TIMEOUT_MS), cache: "no-store" });
    return true;
  } catch (error) {
    return error.name !== "TimeoutError" && Date.now() - start < HELLO_TIMEOUT_MS - 200;
  }
}

// First address in the list where the display answers, PARALLEL at a time
async function firstDisplay(addresses) {
  for (let i = 0; i < addresses.length; i += PARALLEL) {
    const batch = addresses.slice(i, i + PARALLEL);
    const results = await Promise.all(batch.map((address) => isDisplay(address)));
    const index = results.indexOf(true);
    if (index >= 0) {
      return batch[index];
    }
  }
  return null;
}

function networkOf(address) {
  const match = /^(\d+\.\d+\.\d+)\.\d+$/.exec(address || "");
  return match ? match[1] : null;
}

function addressesIn(network) {
  const list = [];
  for (let host = 1; host <= lastHost(network); host++) {
    list.push(`${network}.${host}`);
  }
  return list;
}

async function search() {
  const { found } = await chrome.storage.local.get("found");
  const last = found && found.address;

  // 1. Where it was last time
  if (last && (await isDisplay(last))) {
    return last;
  }

  // 2. Names, and at the same time: which usual networks have a router
  const lastNetwork = networkOf(last);
  const networks = [...new Set([lastNetwork, ...NETWORKS].filter(Boolean))];
  const gateways = networks.flatMap((n) => (lastHost(n) === 254 ? [`${n}.1`, `${n}.254`] : [`${n}.1`]));
  const [names, alive] = await Promise.all([
    Promise.all(NAMES.map((name) => isDisplay(name, NAME_TIMEOUT_MS))),
    Promise.all(gateways.map(answersAtAll)),
  ]);
  const byName = NAMES[names.indexOf(true)];
  if (byName) {
    return byName;
  }

  // 3. Every address of the networks that are there (the last one first)
  const live = networks.filter((n) => n === lastNetwork || gateways.some((g, i) => alive[i] && networkOf(g) === n));
  for (const network of live) {
    const address = await firstDisplay(addressesIn(network));
    if (address) {
      return address;
    }
  }
  return null;
}

let searching = null;  // One search at a time; others wait for its result

// The display's address, or null. A failed search is not repeated for a few
// minutes unless `force` (the "Find" button).
async function findDisplay(force) {
  if (searching) {
    return searching;
  }
  const { lastSearch } = await chrome.storage.local.get("lastSearch");
  if (!force && lastSearch && !lastSearch.ok && Date.now() - lastSearch.at < SEARCH_AGAIN_MS) {
    return null;
  }
  searching = (async () => {
    await chrome.storage.local.set({ searchState: "searching" });
    const address = await search();
    await chrome.storage.local.set({
      lastSearch: { ok: !!address, at: Date.now() },
      searchState: "",
      ...(address ? { found: { address, at: Date.now() } } : {}),
    });
    return address;
  })();
  try {
    return await searching;
  } finally {
    searching = null;
  }
}

// The address to send to: the one typed in the window, else the one found
async function displayAddress() {
  const { device } = await getSettings();
  if (device) {
    return device;
  }
  const { found } = await chrome.storage.local.get("found");
  return (found && found.address) || null;
}

// POST JSON to the display. With no typed address, a display that can't be
// reached is searched for (it may have a new IP) and the request sent again.
// Throws Error("not found") if there is no display to send to.
async function postToDisplay(path, body) {
  const send = (address) =>
    fetch(`http://${address}${path}`, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(body),
      signal: AbortSignal.timeout(8000),
    });

  const { device } = await getSettings();
  const known = await displayAddress();
  if (known) {
    try {
      return { answer: await send(known), address: known };
    } catch (error) {
      if (device) {
        throw new Error(`can't reach ${device}`);
      }
    }
  }
  const address = await findDisplay(false);
  if (!address) {
    throw new Error("display not found on this network");
  }
  try {
    return { answer: await send(address), address };
  } catch (error) {
    throw new Error(`can't reach ${address}`);
  }
}
