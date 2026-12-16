[![Live demo](https://img.shields.io/badge/Live-Demo-blue)](https://totallynotparag.github.io/Emergency-Ambulance-Dispatch-System/) [![CI](https://github.com/totallynotparag/Emergency-Ambulance-Dispatch-System/actions/workflows/ci.yml/badge.svg)](https://github.com/totallynotparag/Emergency-Ambulance-Dispatch-System/actions/workflows/ci.yml)

## Experimental backend (development branch)

The Crow API reuses the C++ graph for route queries and stores submitted fictional emergency requests in SQLite. It is not yet connected to the dashboard or the dispatch lifecycle.

```mermaid
flowchart LR
  A[Static dashboard] --> B[Local JS simulation]
  C[API client] --> D[Crow REST API]
  D --> E[C++ Dijkstra]
  D --> F[(SQLite requests)]
```

Build with Docker: `docker build -t dispatch-api .`. Set a randomly generated secret in the environment and run `docker run --rm -p 127.0.0.1:8080:8080 -e DISPATCH_API_TOKEN dispatch-api`. The API requires a bearer token for route and emergency endpoints; it does not implement user accounts or roles. Use only fictional data. Remote hosting requires TLS and further security work. The database is ephemeral unless a persistent volume is configured.

# Smart Emergency Ambulance Dispatch System

An educational C++17 dispatch simulation with a standalone, responsive browser dashboard. **Not a real emergency dispatch or clinical triage system.**

## Quick start

- Open `index.html` locally with `style.css` and `script.js` in the same directory. No installation or login is needed.
- The dashboard saves the simulation and theme in browser storage when available. The C++ console runs independently and starts fresh each time.
- Build the console and run its tests with CMake 3.15+ and a C++17 compiler. On Windows with MinGW, the CMake build embeds an application manifest so the executables can run as a standard user.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
cd build
ctest -C Debug --output-on-failure
```

## Try a dispatch

1. Start a fresh simulation with the default roads. Choose **Market** and **Critical**, then **Add emergency**. The queue previews unit 101 and a four-minute response.
2. Select **Dispatch next**. The route goes from Hospital to Market to City Hospital, reserving one bed. The animation previews the route. Only the controls advance the clock.
3. Select **Advance time**. At minute 7, the trip is complete and the bed is occupied. **Release bed** makes it available again.
4. Select **Generate 5** and **Run simulation** to process all feasible cases. If cases remain, check their queue messages for road closures or bed shortages.

Use the map or road selector to change the network. Keyboard users can focus a road and press Enter or Space to toggle its closure. Times are in simulated minutes. Equal priorities are handled in arrival order, with temporarily unreachable cases keeping their place.

**Export CSV** downloads dispatched cases. The `wait` column measures queue time, `response` covers travel to the patient, and `trip` covers both travel legs. The report-to-patient average includes waiting time and counts completed cases only.

## Browser tests

With Node.js 22 installed, run these commands from the project root.

```sh
npm ci
npx playwright install chromium firefox webkit
npm run test:all
```

Use `npm test` for Chromium alone. Playwright opens the local page in a fresh context for each test. The scenarios include keyboard and phone layouts, route changes, priority and queue order, hospital capacity, simultaneous arrivals, reload recovery, reset, and CSV contents.

## Features

- Priority/FIFO dispatch with temporary deferral of cases for which no reachable ambulance and hospital bed exist.
- Two-leg routing via Dijkstra, road closure and travel-time controls, shared simulation clock.
- Two hospitals with five beds each; beds are reserved at dispatch and may be released after arrival.
- Emergency cancellation, random fictional cases, response analytics, CSV history export.
- Browser dashboard with interactive road graph, active route highlights, status cards, theme toggle, and mobile layout.

## Architecture

```text
main.cpp                 Console menu and initial network
include/dispatch.hpp     Graph, priority queue, planning and simulation engine
tests/dispatch_tests.cpp Regression tests
index.html               Dashboard markup and city map
script.js                Browser planner, saved state, rendering and controls
style.css                Responsive layouts and themes
tests/dashboard.spec.js  Playwright browser scenarios
CMakeLists.txt           Build and test configuration
```

For an undirected graph with V vertices and E edges, one heap-based Dijkstra search per candidate emergency takes O((V+E) log V) time; ambulance selection scans A ambulances, and hospital selection scans two hospitals. Deferring unreachable cases can require scanning the pending queue and reinserting deferred cases. The browser uses a simpler array-based Dijkstra implementation appropriate for the eight-node demonstration.

## Console controls

Options 1–11 retain the original functions. New options: 12 updates road travel time; 13 displays hospital capacity and releases a bed; 14 cancels a pending case; 15 prints statistics and exports CSV; 16 generates fictional cases. Option 7 advances the shared clock until the selected trip finishes; other trips may finish along the way. Option 9 runs until no further progress is possible, retaining pending cases.

## Limitations

Road changes affect future trips only. Active routes keep their original estimates. Browser storage is local to the current browser and page origin. Private browsing or blocked storage can prevent saves. A warning appears if a save cannot be loaded or written. CSV exports cannot restore a simulation. There is no live GPS, authentication, shared database or connection to emergency services. Use fictional data only.

## Original project documentation

The following section describes the original network and project; use the updated controls and build instructions above when they differ.

# 🚑 Emergency Ambulance Dispatch System

A console-based C++ application that simulates an emergency ambulance dispatch center. It prioritizes incoming emergencies, finds the nearest available ambulance using **Dijkstra's algorithm**, routes it to the patient and then to the nearest hospital, and can simulate a full dispatch cycle over time.

Built to demonstrate practical use of core data structures and algorithms: graphs, priority queues, hash maps and shortest-path search.

---

## ✨ Features

- **Priority-based emergency queue**: CRITICAL, SERIOUS and NORMAL emergencies are served in priority order, and first-come-first-served within the same priority.
- **Nearest-ambulance dispatch**: Dijkstra's algorithm runs once from the emergency location to pick the closest available ambulance.
- **Two-leg route planning**: ambulance → patient → nearest hospital (Hospital or City Hospital), with full route paths and travel times.
- **Shortest route finder**: get the fastest route between any two locations in the city.
- **Road blocking / reopening**: simulate road closures; all new route calculations avoid blocked roads.
- **Automatic simulation**: runs a time-based simulation that dispatches ambulances as they become free and reports the total time to clear every emergency.
- **Emergency history**: tracks every dispatch with ambulance, hospital, status (IN PROGRESS / COMPLETED) and trip time.
- **Input validation**: handles invalid and non-numeric input without crashing.

---

## 🧠 Data Structures & Algorithms Used

| Concept | Where it's used |
|---|---|
| Graph (adjacency list) | City road network with travel times as edge weights |
| Dijkstra's algorithm (min-heap) | Shortest path and nearest-ambulance selection |
| Priority queue with custom comparator | Emergency ordering by priority, then arrival order |
| Hash map (`unordered_map`) | Location name → graph node ID lookup |
| Set | Tracking blocked roads |
| Structs / classes | `Ambulance`, `Emergency`, `HistoryRecord`, `Graph` |

---

## 🗺️ City Map

Locations (graph nodes):

`0` Hospital · `1` Police Station · `2` Railway Station · `3` Market · `4` College · `5` Airport · `6` Residential Area · `7` City Hospital

Roads are undirected, with travel time in minutes:

| Road | Minutes |
|---|---|
| Hospital ↔ Police Station | 2 |
| Hospital ↔ Market | 4 |
| Police Station ↔ Railway Station | 3 |
| Police Station ↔ College | 5 |
| Railway Station ↔ Market | 1 |
| Railway Station ↔ Airport | 6 |
| Market ↔ Airport | 4 |
| College ↔ Residential Area | 3 |
| Airport ↔ Residential Area | 5 |
| City Hospital ↔ Market | 3 |
| City Hospital ↔ Airport | 2 |

Ambulances start at: **101** → Hospital, **102** → College, **103** → Airport.

---

## 🚀 Getting Started

### Prerequisites

- A C++ compiler with C++17 support or later (g++, clang++, or MSVC)

### Build & Run

```bash
# Clone the repository
git clone https://github.com/totallynotparag/emergency-ambulance-dispatch-system.git
cd emergency-ambulance-dispatch-system

# Compile
g++ -std=c++17 -o ambulance_dispatch main.cpp

# Run
./ambulance_dispatch          # Linux / macOS
# Windows users can run the CMake build described above.
```

---

## 📋 Menu Options

```
1.  View Locations
2.  View Ambulances
3.  Add Emergency
4.  View Emergency Queue
5.  Dispatch Ambulance
6.  Find Shortest Route
7.  Complete Ambulance Trip
8.  Exit
9.  Run Automatic Simulation
10. Block / Reopen a Road
11. View Emergency History
```

### Example workflow

1. Choose **3** to add an emergency, pick a location and a priority.
2. Choose **5** to dispatch the nearest available ambulance. The system prints the route to the patient, the route to the hospital and the total time.
3. Choose **10** to block a road, then dispatch again to see the route adapt.
4. Choose **9** to run the automatic simulation for all queued emergencies.
5. Choose **11** to review the emergency history.

---

## 🔮 Future Improvements

- Load the city map, ambulances and emergencies from a configuration file
- Add more ambulance types and configurable hospital capacity
- Import and export complete fictional simulation scenarios

---

## 🤝 Contributing

Contributions, issues and feature requests are welcome. Feel free to fork the repo and open a pull request.

## 📄 License

This project is licensed under the MIT License. See the `LICENSE` file for details.

## 👤 Author

**totallynotparag**
GitHub: [@totallynotparag](https://github.com/totallynotparag)
