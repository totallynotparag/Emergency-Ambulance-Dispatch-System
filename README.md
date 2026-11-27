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

- A C++ compiler with C++11 support or later (g++, clang++, or MSVC)

### Build & Run

```bash
# Clone the repository
git clone https://github.com/totallynotparag/emergency-ambulance-dispatch-system.git
cd emergency-ambulance-dispatch-system

# Compile
g++ -std=c++17 -o ambulance_dispatch main.cpp

# Run
./ambulance_dispatch          # Linux / macOS
ambulance_dispatch.exe        # Windows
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
- Add more ambulance types and hospital capacity limits
- Persist emergency history to a file or database
- Add a graphical or web-based map interface
- Real-time traffic weights on roads
- Unit tests for the routing and queue logic

---

## 🤝 Contributing

Contributions, issues and feature requests are welcome. Feel free to fork the repo and open a pull request.

## 📄 License

This project is licensed under the MIT License. See the `LICENSE` file for details.

## 👤 Author

**totallynotparag**
GitHub: [@totallynotparag](https://github.com/totallynotparag)
