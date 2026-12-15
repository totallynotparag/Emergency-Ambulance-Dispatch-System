"use strict";

const names = ["Hospital", "Police Station", "Railway Station", "Market",
  "College", "Airport", "Residential Area", "City Hospital"];
const original = [
  [0, 1, 2], [0, 3, 4], [1, 2, 3], [1, 4, 5], [2, 3, 1], [2, 5, 6],
  [3, 5, 4], [4, 6, 3], [5, 6, 5], [7, 3, 3], [7, 5, 2],
];
const priorities = ["", "Critical", "Serious", "Normal"];
const hospitals = [0, 7];
const capacity = 5;
const $ = id => document.getElementById(id);

function fresh() {
  return {
    clock: 0, next: 1,
    roads: original.map(([a, b, w]) => ({ a, b, w, closed: false })),
    fleet: [0, 4, 5].map((loc, i) => ({ id: 101 + i, loc, trip: null })),
    beds: { 0: capacity, 7: capacity },
    queue: [], history: [],
  };
}

// Keep the original v1 format. JSON loses object identity, so reconnect each
// active trip to the history row that advance() will eventually complete.
const storageKey = "dispatch-simulation-v1";
const inRange = (n, min, max) => Number.isSafeInteger(n) && n >= min && n <= max;
const isLocation = n => inRange(n, 0, names.length - 1);
const isMinutes = n => inRange(n, 1, 10000);

function validState(s) {
  if (!s || !inRange(s.clock, 0, Number.MAX_SAFE_INTEGER - 200000) ||
      !inRange(s.next, 1, Number.MAX_SAFE_INTEGER - 1) ||
      !Array.isArray(s.roads) || s.roads.length !== original.length ||
      !Array.isArray(s.fleet) || s.fleet.length !== 3 || !s.beds ||
      !Array.isArray(s.queue) || !Array.isArray(s.history)) return false;

  if (!s.roads.every((r, i) => r.a === original[i][0] && r.b === original[i][1] &&
      isMinutes(r.w) && typeof r.closed === "boolean")) return false;

  const ids = new Set();
  for (const e of [...s.queue, ...s.history]) {
    if (!inRange(e.id, 1, s.next - 1) || ids.has(e.id) || !isLocation(e.loc) ||
        !inRange(e.priority, 1, 3) || !inRange(e.created, 0, s.clock)) return false;
    ids.add(e.id);
  }

  const active = new Map();
  for (const r of s.history) {
    if (!inRange(r.ambulance, 101, 103) || !hospitals.includes(r.hospital) ||
        !inRange(r.wait, 0, s.clock - r.created) || !inRange(r.duration, 0, 140000) ||
        !inRange(r.response, 0, r.duration)) return false;
    if (r.status === "In progress") active.set(r.id, r);
    else if (r.status !== "Completed" || r.created + r.wait + r.duration > s.clock) return false;
  }
  for (const [i, a] of s.fleet.entries()) {
    if (a.id !== 101 + i || !isLocation(a.loc)) return false;
    if (a.trip === null) continue;
    const { record, ends, route } = a.trip;
    const r = active.get(record.id);
    if (!r || r.ambulance !== a.id || ends !== r.created + r.wait + r.duration ||
        ends < s.clock || !Array.isArray(route) || route.length > 2 * names.length - 1 ||
        !route.every(isLocation) || route[0] !== a.loc || !route.includes(r.loc) ||
        route.at(-1) !== r.hospital) return false;
    a.trip.record = r;
    active.delete(r.id);
  }
  return !active.size && hospitals.every(h => inRange(s.beds[h], 0, capacity - reserved(s, h)));
}

function warnStorage(text) {
  $("storage-warning").hidden = !text;
  $("storage-warning").textContent = text;
}

function restore() {
  let raw;
  try {
    document.body.classList.toggle("light", localStorage.getItem("dispatch-theme") === "light");
    raw = localStorage.getItem(storageKey);
  } catch {
    warnStorage("Browser storage is unavailable. Changes will last only in this tab.");
  }
  if (raw) {
    try {
      const saved = JSON.parse(raw);
      if (saved.version === 1 && validState(saved.state)) return saved.state;
    } catch { /* An incomplete snapshot must not prevent the dashboard loading. */ }
    warnStorage("Could not load the saved simulation. Your next change will replace it.");
  }
  return fresh();
}

let state = restore();

function persist() {
  try {
    localStorage.setItem(storageKey, JSON.stringify({ version: 1, state }));
    warnStorage("");
  } catch {
    warnStorage("Could not save this simulation. Export history before leaving the page.");
  }
}

function reserved(s, h) {
  return s.fleet.filter(a => a.trip?.record.hospital === h).length;
}

// The graph is undirected. One search from the case location supplies both legs.
function dijkstra(source) {
  const distance = names.map(() => Infinity);
  const parent = names.map(() => -1);
  const seen = new Set();
  distance[source] = 0;
  while (true) {
    let u = -1;
    for (let i = 0; i < names.length; i++) {
      if (!seen.has(i) && (u < 0 || distance[i] < distance[u])) u = i;
    }
    if (u < 0 || !Number.isFinite(distance[u])) break;
    seen.add(u);
    for (const { a, b, w, closed } of state.roads) {
      if (closed) continue;
      const v = a === u ? b : b === u ? a : -1;
      if (v >= 0 && distance[u] + w < distance[v]) {
        distance[v] = distance[u] + w;
        parent[v] = u;
      }
    }
  }

  function pathToCase(node) {
    const path = [];
    for (let i = node; i !== -1; i = parent[i]) path.push(i);
    return path;
  }
  return { distance, pathToCase };
}

function add(loc, priority) {
  const id = state.next++;
  state.queue.push({ id, loc, priority, created: state.clock });
  return id;
}

function sorted() {
  return [...state.queue].sort((a, b) => a.priority - b.priority || a.id - b.id);
}

// Preview and dispatch use the same planner. A blocked case keeps its queue position.
function plan(e) {
  const available = state.fleet.filter(a => !a.trip);
  if (!available.length) return { reason: "All units busy. Advance time." };
  if (!hospitals.some(h => state.beds[h])) return { reason: "No free beds. Release an occupied bed." };
  const { distance, pathToCase } = dijkstra(e.loc);
  const reachable = node => Number.isFinite(distance[node]);
  const hospital = hospitals.filter(h => state.beds[h] && reachable(h))
    .sort((a, b) => distance[a] - distance[b])[0];
  if (hospital === undefined) return { reason: "No reachable bed. Check roads and capacity." };
  const unit = available.filter(a => reachable(a.loc))
    .sort((a, b) => distance[a.loc] - distance[b.loc] || a.id - b.id)[0];
  if (!unit) return { reason: "No unit can reach this case. Check roads or active trips." };

  const response = distance[unit.loc];
  return {
    unit, hospital, response, duration: response + distance[hospital],
    route: [...pathToCase(unit.loc), ...pathToCase(hospital).reverse().slice(1)],
  };
}

function dispatch() {
  for (const e of sorted()) {
    const { unit, hospital, response, duration, route } = plan(e);
    if (!unit) continue;
    const record = {
      id: e.id, loc: e.loc, priority: e.priority, created: e.created,
      ambulance: unit.id, hospital, wait: state.clock - e.created,
      response, duration, status: "In progress",
    };
    state.history.push(record);
    unit.trip = { record, ends: state.clock + duration, route };
    state.beds[hospital]--;
    state.queue.splice(state.queue.indexOf(e), 1);
    return record;
  }
}

function advance() {
  const busy = state.fleet.filter(a => a.trip);
  if (!busy.length) return false;
  state.clock = Math.min(...busy.map(a => a.trip.ends));
  for (const a of busy) {
    if (a.trip.ends !== state.clock) continue;
    a.trip.record.status = "Completed";
    a.loc = a.trip.record.hospital;
    a.trip = null;
  }
  return true;
}

function run() {
  const start = state.clock;
  do {
    while (dispatch()) { /* Fill available units at the current minute. */ }
  } while (advance());
  const outcome = state.queue.length ? "Pending cases retained. Check the queue." : "Simulation complete.";
  commit(`${outcome} Elapsed time: ${state.clock - start} min.`);
}

// Inline SVG keeps the dashboard usable when opened offline.
const icons = {
  ambulance: "M2 17V5h12v12H9M14 9h4l4 5v3h-2m-6 0h1M6 8v5m-2.5-2.5h5M5 17a2.5 2.5 0 1 0 5 0 2.5 2.5 0 1 0-5 0m10 0a2.5 2.5 0 1 0 5 0 2.5 2.5 0 1 0-5 0",
  reset: "M3 4v6h6M3.5 10a9 9 0 1 1 2 8",
  history: "M3 4v6h6M3.5 10a9 9 0 1 1 2 8M12 7v5l3 2",
  sun: "M7 12a5 5 0 1 0 10 0 5 5 0 1 0-10 0M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1.5 1.5M17.5 17.5L19 19M5 19l1.5-1.5M17.5 6.5L19 5",
  moon: "M21 14A9 9 0 0 1 10 3a9.2 9.2 0 1 0 11 11Z",
  map: "M2 6l7-3 6 3 7-3v15l-7 3-6-3-7 3ZM9 3v15m6 3V6",
  plus: "M12 5v14M5 12h14",
  dice: "M6 3h12q3 0 3 3v12q0 3-3 3H6q-3 0-3-3V6q0-3 3-3ZM8 8h.5M16 16h.5M12 12h.5M8 16h.5M16 8h.5",
  sliders: "M3 7h4m4 0h10M3 17h10m4 0h4M7 7a2 2 0 1 0 4 0 2 2 0 0 0-4 0m6 10a2 2 0 1 0 4 0 2 2 0 0 0-4 0",
  play: "M6 4l13 8-13 8Z",
  send: "M3 10l18-7-7 18-3-8ZM11 13L21 3",
  skip: "M4 5l11 7-11 7ZM19 5v14",
  queue: "M8 6h13M8 12h13M8 18h13M3 6h.5M3 12h.5M3 18h.5",
  hospital: "M4 21V4h16v17H4ZM12 7v6M9 10h6M10 21v-4h4v4",
  chart: "M4 20V10m8 10V4m8 16v-7",
  download: "M12 3v12m-5-5 5 5 5-5M4 16v5h16v-5",
  clock: "M3 12a9 9 0 1 0 18 0 9 9 0 1 0-18 0M12 7v5l3 2",
  check: "M3 12a9 9 0 1 0 18 0 9 9 0 1 0-18 0M8 12l3 3 5-6",
  shield: "M12 2l8 3v6q0 7-8 11-8-4-8-11V5Z",
  train: "M5 5q0-3 7-3t7 3v10q0 3-3 3H8q-3 0-3-3ZM5 10h14M8 14h1m6 0h1M6 21l3-3m6 0 3 3",
  market: "M3 10l2-6h14l2 6q-2 5-6 1-3 4-6 0-4 4-6-1ZM5 13v7h14v-7",
  college: "M2 9l10-5 10 5-10 5ZM6 12v5q6 5 12 0v-5M22 9v7",
  plane: "M10 9V5q2-6 4 0v4l8 5v2l-8-2v4l2 2v1l-4-1-4 1v-1l2-2v-4l-8 2v-2Z",
  home: "M3 11l9-8 9 8v10H3ZM10 21v-7h4v7",
};

function icon(name, size = 18) {
  return `<svg aria-hidden="true" width="${size}" height="${size}" viewBox="0 0 24 24"
    fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round"
    stroke-linejoin="round"><path d="${icons[name]}"/></svg>`;
}

const landscape = [[222, 207], [96, 77], [444, 77], [370, 207],
  [96, 333], [685, 165], [620, 333], [502, 280]];
const portrait = [[181, 196], [343, 78], [343, 305], [177, 305],
  [78, 78], [334, 516], [78, 548], [131, 426]];
const narrow = matchMedia("(max-width: 659px)");
const reducedMotion = matchMedia("(prefers-reduced-motion: reduce)");
let xy;

function layoutMap() {
  xy = narrow.matches ? portrait : landscape;
  $("map").setAttribute("viewBox", narrow.matches ? "0 0 440 610" : "0 0 800 400");
  $("backdrop").setAttribute("transform", narrow.matches ? "scale(.55 1.525)" : "scale(1)");
  $("places").innerHTML = xy.map(place).join("");
}

const symbols = ["plus", "shield", "train", "market", "college", "plane", "home", "plus"];
const roadName = r => `${names[r.a]} – ${names[r.b]}`;

function place([x, y], i) {
  const hospital = hospitals.includes(i);
  const labelY = narrow.matches
    ? [-32, -32, -32, 42, -32, 42, 42, 42][i]
    : [1, 2, 5].includes(i) ? -32 : 42;
  return `<g transform="translate(${x} ${y})" class="place ${hospital ? "hospital" : ""}">
    <circle r="25" opacity=".18"/><circle r="18" class="pin"/>
    <g transform="translate(-11 -11)">${icon(symbols[i], 22)}</g>
    <text y="${labelY}">${names[i]}</text>
  </g>`;
}

function roadButton(r, i) {
  const [x, y] = xy[r.a], [u, v] = xy[r.b];
  const active = state.fleet.some(a => a.trip?.route.some((node, j, path) =>
    (node === r.a && path[j - 1] === r.b) || (node === r.b && path[j - 1] === r.a)));
  const width = Math.max(34, 11 * String(r.w).length + 14);
  const line = `x1="${x}" y1="${y}" x2="${u}" y2="${v}"`;
  return `<g data-road="${i}" tabindex="0" role="button" aria-pressed="${r.closed}"
      aria-label="${roadName(r)}, ${r.w} min, road closure" class="${active ? "active" : ""}">
    <title>${roadName(r)} · ${r.w} min · ${r.closed ? "Reopen" : "Close"} road</title>
    <line ${line} class="hit"/><line ${line} class="outline"/><line ${line} class="road"/>
    ${active ? `<line ${line} class="route"/>` : ""}
    <g transform="translate(${(x + u) / 2} ${(y + v) / 2})">
      <rect x="${-width / 2}" y="-14" width="${width}" height="28" rx="8"/>
      <text y="6">${r.w}</text>
    </g>
  </g>`;
}

function unitMarker(ids) {
  const w = 31 + 32 * ids.length;
  return `<g transform="translate(${-w / 2} -14)">
    <rect width="${w}" height="28" rx="8"/>
    <g transform="translate(5 4)">${icon("ambulance", 20)}</g>
    <text x="29" y="19" text-anchor="start">${ids.join(" ")}</text>
  </g>`;
}

function renderMap() {
  $("roads").innerHTML = state.roads.map(roadButton).join("");
  const markers = [];
  const origins = names.map(() => []);
  for (const a of state.fleet) {
    origins[a.loc].push(a.id);
    if (!a.trip || a.trip.route.length === 1 || reducedMotion.matches) continue;
    const path = a.trip.route.map((n, i) => (i ? "L" : "M") + xy[n].join(" ")).join(" ");
    const seconds = Math.max(2, Math.min(10, a.trip.record.duration));
    markers.push(`<g>
      <circle r="13" stroke="#082d2b" stroke-width="2"/>
      <g transform="translate(-9 -9)">${icon("ambulance")}</g>
      <animateMotion path="${path}" dur="${seconds}s" fill="remove"/>
      <set attributeName="visibility" to="hidden" begin="${seconds}s" fill="freeze"/>
    </g>`);
  }
  const positions = narrow.matches
    ? { 0: [267, 211], 4: [128, 120], 5: [397, 516], 7: [192, 414] }
    : { 0: [245, 158], 4: [159, 333], 5: [749, 165], 7: [502, 363] };
  origins.forEach((ids, loc) => {
    if (!ids.length) return;
    let [x, y] = positions[loc] ?? xy[loc];
    if (narrow.matches && loc === 7 && ids.length > 1) [x, y] = [253, 356];
    markers.push(`<g transform="translate(${x} ${y})">${unitMarker(ids)}</g>`);
  });
  $("units").innerHTML = markers.join("");
  $("map").setCurrentTime(0);
  $("preview-note").hidden = !state.fleet.some(a => a.trip);
}

function renderStats(completed) {
  const available = state.fleet.filter(a => !a.trip).length;
  const stats = [
    ["clock", "Simulated time", state.clock, "min"],
    ["queue", "Pending", state.queue.length, ""],
    ["ambulance", "Available units", available, "/ 3"],
    ["hospital", "Free beds", state.beds[0] + state.beds[7], "/ 10"],
    ["check", "Completed", completed.length, ""],
  ];
  $("stats").innerHTML = stats.map(([key, label, value, total]) =>
    `<div class="stat"><span class="symbol">${icon(key, 21)}</span>
      <div><small>${label}</small><strong>${value} <small>${total}</small></strong></div></div>`
  ).join("");
}

function priorityLabel(p) {
  return `<span class="priority p${p}">${priorities[p]}</span>`;
}

function renderQueue() {
  $("queue-count").textContent = state.queue.length;
  let next = false;
  $("queue").innerHTML = sorted().map(e => {
    const { unit, reason, hospital, response } = plan(e);
    let note = reason || `Waiting ${state.clock - e.created} min`;
    if (unit && !next) {
      next = true;
      note = `Next · Unit ${unit.id} to patient in ${response} min → ${names[hospital]}`;
    }
    return `<div class="case"><div class="bar">
      <strong>#${e.id} · ${names[e.loc]}</strong>${priorityLabel(e.priority)}
      <button data-cancel="${e.id}" aria-label="Cancel case ${e.id}">Cancel</button></div>
      <small class="${reason ? "blocked" : ""}">${note}</small></div>`;
  }).join("") || '<p class="empty">No pending cases</p>';
  $("dispatch").disabled = !next;
  $("advance").disabled = !state.fleet.some(a => a.trip);
  $("run").disabled = !next && $("advance").disabled;
}

function renderResources() {
  $("fleet").innerHTML = state.fleet.map(({ id, loc, trip }) => {
    const detail = trip
      ? `Case #${trip.record.id} · ${trip.route.map(n => names[n]).join(" → ")}`
      : names[loc];
    return `<div class="unit"><div class="bar">
      <strong>Unit ${id}</strong><span class="badge ${trip ? "busy" : ""}">
      ${trip ? `Busy until min ${trip.ends}` : "Available"}</span></div><small>${detail}</small></div>`;
  }).join("");

  $("hospitals").innerHTML = hospitals.map(h => {
    const free = state.beds[h], held = reserved(state, h), occupied = capacity - free - held;
    const beds = Array.from({ length: capacity }, (_, i) =>
      `<span class="${i < free ? "free" : i < free + held ? "held" : ""}"></span>`);
    return `<div class="hospital-row"><div class="bar"><strong>${names[h]}</strong>
      <strong>${free}/${capacity} free</strong></div><div class="beds">${beds.join("")}</div>
      <div class="bar"><small>${held} reserved · ${occupied} occupied</small>
      <button data-release="${h}" aria-label="Release bed at ${names[h]}" ${occupied ? "" : "disabled"}>
      Release bed</button></div></div>`;
  }).join("");
}

function renderHistory(completed) {
  function average(key) {
    if (!completed.length) return "—";
    const sum = completed.reduce((total, r) => total + key(r), 0);
    return `${(sum / completed.length).toFixed(1)} min`;
  }
  $("analytics").innerHTML = `
    <div class="bar"><small>Avg. report to patient</small><strong>${average(r => r.wait + r.response)}</strong></div>
    <div class="bar"><small>Avg. queue wait</small><strong>${average(r => r.wait)}</strong></div>
    <hr><small>Completed by priority</small>` + [1, 2, 3].map(p => {
      const count = completed.filter(r => r.priority === p).length;
      return `<div class="metric p${p}">${priorities[p]}
        <progress aria-label="${priorities[p]} cases completed" max="${completed.length || 1}" value="${count}"></progress>
        ${count}</div>`;
    }).join("");
  $("empty-history").hidden = !!state.history.length;
  $("export").disabled = !state.history.length;
  $("history").innerHTML = state.history.map(r => `<tr>
    <td>#${r.id}</td><td>${names[r.loc]}</td><td>${priorityLabel(r.priority)}</td>
    <td>${r.ambulance}</td><td>${names[r.hospital]}</td>
    <td><span class="badge ${r.status === "Completed" ? "" : "busy"}">${r.status}</span></td>
    <td>${r.wait}</td><td>${r.response}</td><td>${r.duration}</td></tr>`).join("");
}

function render(message) {
  const completed = state.history.filter(r => r.status === "Completed");
  renderStats(completed);
  renderMap();
  renderQueue();
  renderResources();
  renderHistory(completed);
  $("message").textContent = message;
}

function commit(message) {
  persist();
  render(message);
}

function syncRoad(message = "") {
  const r = state.roads[Number($("road").value)];
  $("minutes").value = r.w;
  $("toggle").textContent = r.closed ? "Reopen road" : "Close road";
  $("road-message").textContent = message;
}

function toggleRoad(i) {
  const road = state.roads[i];
  road.closed = !road.closed;
  $("road").value = i;
  const message = `${roadName(road)} ${road.closed ? "closed" : "reopened"}.`;
  syncRoad(message);
  commit(message);
}

function updateTime() {
  const n = $("minutes").valueAsNumber;
  if (!isMinutes(n)) {
    $("road-message").textContent = "Enter a whole number from 1 to 10000.";
    $("minutes").focus();
    return;
  }
  const road = state.roads[Number($("road").value)];
  road.w = n;
  const message = `${roadName(road)} updated to ${n} min.`;
  syncRoad(message);
  commit(message);
}

function exportHistory() {
  const rows = state.history.map(r => [
    r.id, names[r.loc], priorities[r.priority], r.ambulance, names[r.hospital],
    r.status, r.wait, r.response, r.duration,
  ].join(","));
  const csv = ["id,location,priority,ambulance,hospital,status,wait,response,trip", ...rows].join("\n");
  const link = document.createElement("a");
  link.href = URL.createObjectURL(new Blob([csv], { type: "text/csv" }));
  link.download = "dispatch_history.csv";
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href), 1000);
}

function showThemeButton() {
  const light = document.body.classList.contains("light");
  $("theme").innerHTML = icon(light ? "moon" : "sun");
  $("theme").setAttribute("aria-label", light ? "Switch to dark theme" : "Switch to light theme");
}

document.querySelectorAll("[data-icon]").forEach(el => {
  el.insertAdjacentHTML("afterbegin", icon(el.dataset.icon));
});
showThemeButton();
$("loc").innerHTML = names.map((n, i) => `<option value="${i}">${n}</option>`).join("");
$("loc").value = "3";
$("road").innerHTML = state.roads.map((r, i) => `<option value="${i}">${roadName(r)}</option>`).join("");
layoutMap();
narrow.addEventListener("change", () => {
  layoutMap();
  renderMap();
});
reducedMotion.addEventListener("change", renderMap);
syncRoad();

$("add").onclick = () => {
  const id = add(Number($("loc").value), Number($("pri").value));
  commit(`Case #${id} added at ${names[Number($("loc").value)]}.`);
};
$("sample").onclick = () => {
  for (let i = 0; i < 5; i++) add(Math.floor(Math.random() * names.length), 1 + Math.floor(Math.random() * 3));
  commit("Five fictional cases added.");
};
$("dispatch").onclick = () => {
  const r = dispatch();
  if (r) commit(`Unit ${r.ambulance} → ${names[r.loc]} → ${names[r.hospital]} · ${r.duration} min trip.`);
};
$("advance").onclick = () => {
  if (advance()) commit(`Arrivals processed at minute ${state.clock}.`);
};
$("run").onclick = run;
$("traffic").onclick = updateTime;
$("minutes").onkeydown = event => { if (event.key === "Enter") updateTime(); };
$("road").onchange = () => syncRoad();
$("toggle").onclick = () => toggleRoad(Number($("road").value));
$("map").onclick = event => {
  const road = event.target.closest("[data-road]");
  if (road) toggleRoad(Number(road.dataset.road));
};
$("map").onkeydown = event => {
  const road = event.target.closest("[data-road]");
  if (!road || !["Enter", " "].includes(event.key)) return;
  event.preventDefault();
  if (event.repeat) return;
  const i = Number(road.dataset.road);
  toggleRoad(i);
  $("map").querySelector(`[data-road="${i}"]`).focus();
};
$("hospitals").onclick = event => {
  const h = Number(event.target.dataset.release);
  if (!hospitals.includes(h) || state.beds[h] + reserved(state, h) >= capacity) return;
  state.beds[h]++;
  commit(`Bed released at ${names[h]}.`);
};
$("queue").onclick = event => {
  const id = Number(event.target.dataset.cancel);
  if (!id) return;
  state.queue = state.queue.filter(e => e.id !== id);
  commit(`Pending case #${id} cancelled.`);
};
$("theme").onclick = () => {
  const light = document.body.classList.toggle("light");
  showThemeButton();
  try {
    localStorage.setItem("dispatch-theme", light ? "light" : "dark");
  } catch { /* Theme still works for this session. */ }
};
$("reset").onclick = () => {
  if (!confirm("Reset all cases, history, roads and hospital capacity?")) return;
  state = fresh();
  $("road").value = "0";
  syncRoad();
  commit("Simulation reset.");
};
$("export").onclick = exportHistory;
render(state.queue.length || state.history.length
  ? "Saved simulation restored."
  : "Add a case or generate five to start.");
