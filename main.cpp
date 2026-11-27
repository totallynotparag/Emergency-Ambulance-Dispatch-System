#include <iostream>
#include <vector>
#include <queue>
#include <unordered_map>
#include <string>
#include <limits>
#include <algorithm>
#include <set>
#include <tuple>

using namespace std;

// -----------------------------
// Ambulance Structure
// -----------------------------
struct Ambulance {
    int id;
    string location;
    bool available;
    string destination;  // where the ambulance is heading while busy
    string hospitalName; // hospital it will end the trip at
    int busyFor = 0;     // minutes until the ambulance is free again
    int activeEmergencyId = 0; // emergency currently assigned to this ambulance
};

// -----------------------------
// Emergency Structure
// -----------------------------
struct Emergency {
    int id;
    string location;
    int priority;
};

// Completed and active emergency records for the history feature.
struct HistoryRecord {
    int emergencyId;
    string location;
    int priority;
    int ambulanceId;
    string hospital;
    int estimatedMinutes;
    int actualMinutes;
    string status;
    int dispatchedAt;
};

// -----------------------------
// Priority Queue Comparator
// -----------------------------
struct EmergencyCompare {
    bool operator()(const Emergency& a, const Emergency& b) {
        if (a.priority == b.priority)
            return a.id > b.id; // same priority: first come, first served
        return a.priority > b.priority;
    }
};

// -----------------------------
// Graph Class
// -----------------------------
class Graph {
private:
    int vertices;

    // Adjacency List
    vector<vector<pair<int, int>>> adj;
    set<pair<int, int>> blockedRoads; // stores blocked roads as (smaller, larger)

public:

    Graph(int v) {
        vertices = v;
        adj.resize(v);
    }

    // Add road
    void addRoad(int from, int to, int time) {

        adj[from].push_back({to, time});
        adj[to].push_back({from, time});
    }

    // Block or reopen an existing road. Roads are undirected.
    bool toggleRoad(int from, int to) {
        bool exists = false;
        for (const auto &edge : adj[from]) {
            if (edge.first == to) { exists = true; break; }
        }
        if (!exists) return false;

        pair<int, int> road = {min(from, to), max(from, to)};
        if (blockedRoads.count(road)) {
            blockedRoads.erase(road);
            return false; // now open
        }
        blockedRoads.insert(road);
        return true; // now blocked
    }

    bool isRoadBlocked(int from, int to) const {
        return blockedRoads.count({min(from, to), max(from, to)}) > 0;
    }

    // -----------------------------
    // Dijkstra Algorithm
    // -----------------------------
    pair<vector<int>, vector<int>> dijkstra(int source) {

        const int INF = numeric_limits<int>::max();

        vector<int> distance(vertices, INF);
        vector<int> parent(vertices, -1);

        // Min-Heap Priority Queue
        priority_queue<
            pair<int, int>,
            vector<pair<int, int>>,
            greater<pair<int, int>>
        > pq;

        distance[source] = 0;

        pq.push({0, source});

        while (!pq.empty()) {

            int currentDistance = pq.top().first;
            int currentVertex = pq.top().second;

            pq.pop();

            if (currentDistance > distance[currentVertex]) {
                continue;
            }

            for (auto edge : adj[currentVertex]) {

                int nextVertex = edge.first;
                int weight = edge.second;

                // Ignore closed roads while calculating the shortest route.
                if (isRoadBlocked(currentVertex, nextVertex)) continue;

                int newDistance =
                    currentDistance + weight;

                if (newDistance < distance[nextVertex]) {

                    distance[nextVertex] = newDistance;

                    parent[nextVertex] = currentVertex;

                    pq.push({
                        newDistance,
                        nextVertex
                    });
                }
            }
        }

        return {distance, parent};
    }
};

bool readInt(int &x) {
    cin >> x;
    if (cin.fail()) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return false;
    }
    return true;
}

// -----------------------------
// Main Program
// -----------------------------
int main() {

    // -----------------------------
    // Location Names
    // -----------------------------
    vector<string> locations = {
        "Hospital",
        "Police Station",
        "Railway Station",
        "Market",
        "College",
        "Airport",
        "Residential Area",
        "City Hospital"
    };

    // -----------------------------
    // Hash Map
    // -----------------------------
    unordered_map<string, int> locationID;

    for (int i = 0; i < locations.size(); i++) {

        locationID[locations[i]] = i;
    }

    // -----------------------------
    // Create Graph
    // -----------------------------
    Graph city(8);

    // -----------------------------
    // Roads and Travel Time
    // -----------------------------
    city.addRoad(0, 1, 2);
    city.addRoad(0, 3, 4);
    city.addRoad(1, 2, 3);
    city.addRoad(1, 4, 5);
    city.addRoad(2, 3, 1);
    city.addRoad(2, 5, 6);
    city.addRoad(3, 5, 4);
    city.addRoad(4, 6, 3);
    city.addRoad(5, 6, 5);
    city.addRoad(7, 3, 3); // City Hospital - Market
    city.addRoad(7, 5, 2); // City Hospital - Airport

    // -----------------------------
    // Ambulances
    // -----------------------------
    vector<Ambulance> ambulances = {

        {101, "Hospital", true},
        {102, "College", true},
        {103, "Airport", true}
    };

    // -----------------------------
    // Emergency Priority Queue
    // -----------------------------
    priority_queue<
        Emergency,
        vector<Emergency>,
        EmergencyCompare
    > emergencyQueue;

    int emergencyCounter = 1;
    vector<HistoryRecord> emergencyHistory;

    int choice;

    // -----------------------------
    // Main Menu
    // -----------------------------
    while (true) {

        cout << "\n";
        cout << "============================================\n";
        cout << "   EMERGENCY AMBULANCE DISPATCH SYSTEM\n";
        cout << "============================================\n";

        cout << "1. View Locations\n";
        cout << "2. View Ambulances\n";
        cout << "3. Add Emergency\n";
        cout << "4. View Emergency Queue\n";
        cout << "5. Dispatch Ambulance\n";
        cout << "6. Find Shortest Route\n";
        cout << "7. Complete Ambulance Trip\n";
        cout << "8. Exit\n";
        cout << "9. Run Automatic Simulation\n";
        cout << "10. Block / Reopen a Road\n";
        cout << "11. View Emergency History\n";

        cout << "\nEnter your choice: ";
        cin >> choice;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "\nPlease enter a number.\n";
            continue;
        }

        // ===================================
        // 1. View Locations
        // ===================================
        if (choice == 1) {

            cout << "\nAvailable Locations:\n";

            for (int i = 0;
                 i < locations.size();
                 i++) {

                cout << i << ". "
                     << locations[i]
                     << "\n";
            }
        }

        // ===================================
        // 2. View Ambulances
        // ===================================
        else if (choice == 2) {

            cout << "\nAmbulances:\n";

            for (auto &a : ambulances) {

                cout << "Ambulance "
                     << a.id;

                cout << " | Location: "
                     << a.location;

                cout << " | Status: ";

                if (a.available)
                    cout << "AVAILABLE";
                else
                    cout << "BUSY (free in " << a.busyFor << " min)";

                cout << "\n";
            }
        }

        // ===================================
        // 3. Add Emergency
        // ===================================
        else if (choice == 3) {

            cout << "\nEnter emergency location number:\n";

            for (int i = 0;
                 i < locations.size();
                 i++) {

                cout << i << ". "
                     << locations[i]
                     << "\n";
            }

            int locationChoice;

            if (!readInt(locationChoice)) { cout << "\nPlease enter a number.\n"; continue; }

            if (locationChoice < 0 ||
                locationChoice >= locations.size()) {

                cout << "Invalid location!\n";
                continue;
            }

            cout << "\nEmergency Priority:\n";

            cout << "1. CRITICAL\n";
            cout << "2. SERIOUS\n";
            cout << "3. NORMAL\n";

            int priority;

            if (!readInt(priority)) { cout << "\nPlease enter a number.\n"; continue; }

            if (priority < 1 ||
                priority > 3) {

                cout << "Invalid priority!\n";
                continue;
            }

            Emergency e;

            e.id = emergencyCounter++;

            e.location =
                locations[locationChoice];

            e.priority = priority;

            emergencyQueue.push(e);

            cout << "\nEmergency added successfully!\n";

            cout << "Emergency ID: "
                 << e.id
                 << "\n";
        }

        // ===================================
        // 4. View Emergency Queue
        // ===================================
        else if (choice == 4) {

            if (emergencyQueue.empty()) {

                cout << "\nNo emergencies waiting.\n";

            }
            else {

                auto tempQueue =
                    emergencyQueue;

                cout << "\nEmergency Queue:\n";

                while (!tempQueue.empty()) {

                    Emergency e =
                        tempQueue.top();

                    tempQueue.pop();

                    cout << "Emergency ID: "
                         << e.id;

                    cout << " | Location: "
                         << e.location;

                    cout << " | Priority: ";

                    if (e.priority == 1)
                        cout << "CRITICAL";

                    else if (e.priority == 2)
                        cout << "SERIOUS";

                    else
                        cout << "NORMAL";

                    cout << "\n";
                }
            }
        }

        // ===================================
        // 5. Dispatch Ambulance
        // ===================================
        else if (choice == 5) {

            if (emergencyQueue.empty()) {

                cout << "\nNo emergency waiting.\n";
                continue;
            }

            // Highest priority emergency
            Emergency emergency =
                emergencyQueue.top();

            // Emergency destination
            int destination =
                locationID[emergency.location];

            // -----------------------------
            // Find nearest available ambulance
            // -----------------------------
            // Run Dijkstra ONCE, starting from the emergency
            auto fromEmergency = city.dijkstra(destination);

            int ambulanceIndex = -1;

            int shortestDistance =
                numeric_limits<int>::max();

            for (int i = 0;
                 i < ambulances.size();
                 i++) {

                // Ignore busy ambulance
                if (!ambulances[i].available) {
                    continue;
                }

                int src = locationID[ambulances[i].location];

                if (fromEmergency.first[src] < shortestDistance) {
                    shortestDistance = fromEmergency.first[src];
                    ambulanceIndex = i;
                }
            }

            // -----------------------------
            // No ambulance available
            // -----------------------------
            if (ambulanceIndex == -1) {

                cout << "\nNo ambulance is currently available.\n";

                // Which ambulance will be free first?
                int soon = 0;
                for (int k = 1; k < ambulances.size(); k++)
                    if (ambulances[k].busyFor < ambulances[soon].busyFor)
                        soon = k;
                cout << "Ambulance " << ambulances[soon].id
                     << " will be free first, in "
                     << ambulances[soon].busyFor << " minutes.\n";
                continue;
            }

            // Remove emergency from queue
            emergencyQueue.pop();

            // Select nearest ambulance
            Ambulance &ambulance =
                ambulances[ambulanceIndex];

            // -----------------------------
            // Run Dijkstra for selected ambulance
            // -----------------------------
            vector<int> distance = fromEmergency.first;
            vector<int> parent = fromEmergency.second;
            int source = locationID[ambulance.location];

            // -----------------------------
            // Display Dispatch
            // -----------------------------
            cout << "\n============================================\n";
            cout << "             AMBULANCE DISPATCH\n";
            cout << "============================================\n";

            cout << "Emergency ID: "
                 << emergency.id
                 << "\n";

            cout << "Emergency Location: "
                 << emergency.location
                 << "\n";

            cout << "Ambulance: "
                 << ambulance.id
                 << "\n";

            cout << "Starting Location: "
                 << ambulance.location
                 << "\n";

            cout << "Priority: ";

            if (emergency.priority == 1)
                cout << "CRITICAL\n";

            else if (emergency.priority == 2)
                cout << "SERIOUS\n";

            else
                cout << "NORMAL\n";

            // -----------------------------
            // Check Route
            // -----------------------------
            if (distance[source] == numeric_limits<int>::max()) {
                cout << "No route available!\n";
            }
            else {
                // Leg 1: ambulance -> patient
                cout << "\nRoute to patient:\n";
                int current = source;
                while (current != -1) {
                    cout << locations[current];
                    current = parent[current];
                    if (current != -1) cout << " -> ";
                }
                cout << "\nTime to patient: " << distance[source] << " minutes\n";

                // Leg 2: patient -> hospital
                // Pick the NEAREST hospital
                int hospital = locationID["Hospital"];
                if (distance[locationID["City Hospital"]] < distance[hospital])
                    hospital = locationID["City Hospital"];
                ambulance.hospitalName = locations[hospital];
                ambulance.busyFor = distance[source] + distance[hospital];
                vector<int> toHospital;
                for (int c = hospital; c != -1; c = parent[c])
                    toHospital.push_back(c);
                reverse(toHospital.begin(), toHospital.end());

                cout << "\nRoute to hospital:\n";
                for (size_t i = 0; i < toHospital.size(); i++) {
                    cout << locations[toHospital[i]];
                    if (i + 1 != toHospital.size()) cout << " -> ";
                }
                cout << "\nTime to hospital: " << distance[hospital] << " minutes\n";
                cout << "\nTotal time: " << distance[source] + distance[hospital] << " minutes\n";

                cout << "Ambulance " << ambulance.id << " will be busy for "
                     << distance[source] + distance[hospital] << " minutes.\n";

                cout << "\nAMBULANCE DISPATCHED SUCCESSFULLY!\n";

                ambulance.available = false;
                ambulance.destination = emergency.location;
                ambulance.activeEmergencyId = emergency.id;
                emergencyHistory.push_back({
                    emergency.id, emergency.location, emergency.priority,
                    ambulance.id, ambulance.hospitalName, ambulance.busyFor,
                    -1, "IN PROGRESS", 0
                });
            }
        }

        // ===================================
        // 6. Find Shortest Route
        // ===================================
        else if (choice == 6) {

            cout << "\nLocations:\n";

            for (int i = 0;
                 i < locations.size();
                 i++) {

                cout << i << ". "
                     << locations[i]
                     << "\n";
            }

            int sourceChoice;
            int destinationChoice;

            cout << "\nEnter starting location number: ";

            if (!readInt(sourceChoice)) { cout << "\nPlease enter a number.\n"; continue; }

            cout << "Enter destination location number: ";

            if (!readInt(destinationChoice)) { cout << "\nPlease enter a number.\n"; continue; }

            if (sourceChoice < 0 ||
                sourceChoice >= locations.size() ||
                destinationChoice < 0 ||
                destinationChoice >= locations.size()) {

                cout << "Invalid location!\n";
                continue;
            }

            // Run Dijkstra
            auto result =
                city.dijkstra(sourceChoice);

            vector<int> distance =
                result.first;

            vector<int> parent =
                result.second;

            if (distance[destinationChoice] ==
                numeric_limits<int>::max()) {

                cout << "\nNo route available.\n";
            }

            else {

                vector<int> path;

                int current =
                    destinationChoice;

                while (current != -1) {

                    path.push_back(current);

                    current =
                        parent[current];
                }

                reverse(
                    path.begin(),
                    path.end()
                );

                cout << "\nShortest Route:\n";

                for (int i = 0;
                     i < path.size();
                     i++) {

                    cout << locations[path[i]];

                    if (i != path.size() - 1)
                        cout << " -> ";
                }

                cout << "\n";

                cout << "Travel Time: "
                     << distance[destinationChoice]
                     << " minutes\n";
            }
        }

        // ===================================
        // 7. Complete Ambulance Trip
        // ===================================
        else if (choice == 7) {

            cout << "\nAmbulances:\n";

            for (int i = 0;
                 i < ambulances.size();
                 i++) {

                cout << i + 1
                     << ". Ambulance "
                     << ambulances[i].id;

                cout << " | Location: "
                     << ambulances[i].location;

                cout << " | Status: ";

                if (ambulances[i].available)
                    cout << "AVAILABLE\n";
                else
                    cout << "BUSY\n";
            }

            int ambulanceChoice;

            cout << "\nEnter ambulance number to complete trip: ";

            if (!readInt(ambulanceChoice)) { cout << "\nPlease enter a number.\n"; continue; }

            if (ambulanceChoice < 1 ||
                ambulanceChoice > ambulances.size()) {

                cout << "Invalid ambulance!\n";
                continue;
            }

            int index =
                ambulanceChoice - 1;

            if (ambulances[index].available) {

                cout << "\nThis ambulance is already available.\n";
            }

            else {

                ambulances[index].available = true;

                // Mark this emergency as completed in the history.
                for (auto &record : emergencyHistory) {
                    if (record.emergencyId == ambulances[index].activeEmergencyId &&
                        record.status == "IN PROGRESS") {
                        record.status = "COMPLETED";
                        record.actualMinutes = record.estimatedMinutes;
                        break;
                    }
                }
                ambulances[index].activeEmergencyId = 0;

                // Ambulance is now at the emergency location
                if (!ambulances[index].destination.empty()) {
                    ambulances[index].location = ambulances[index].hospitalName; // trip ends at the hospital
                    ambulances[index].destination = "";
                }

                cout << "\nAmbulance "
                     << ambulances[index].id
                     << " is now AVAILABLE again!\n";
            }
        }

        // ===================================
        // 9. Run Automatic Simulation
        // ===================================
        else if (choice == 9) {

            if (emergencyQueue.empty()) {
                cout << "\nNo emergencies waiting.\n";
                continue;
            }

            int clock = 0; // simulated time in minutes

            // Move time forward to the moment the first busy ambulance is free
            auto advance = [&]() {
                int step = numeric_limits<int>::max();
                bool anyBusy = false;

                for (auto &a : ambulances) {
                    if (!a.available) {
                        anyBusy = true;
                        step = min(step, a.busyFor);
                    }
                }

                if (!anyBusy) return false;

                clock += step;

                for (auto &a : ambulances) {
                    if (!a.available) {
                        a.busyFor -= step;
                        if (a.busyFor == 0) {
                            for (auto &record : emergencyHistory) {
                                if (record.emergencyId == a.activeEmergencyId &&
                                    record.status == "IN PROGRESS") {
                                    record.status = "COMPLETED";
                                    record.actualMinutes = clock - record.dispatchedAt;
                                    break;
                                }
                            }
                            a.activeEmergencyId = 0;
                            a.available = true;
                            a.location = a.hospitalName;
                            a.destination = "";
                            cout << "[Minute " << clock << "] Ambulance "
                                 << a.id << " is free again at "
                                 << a.location << "\n";
                        }
                    }
                }
                return true;
            };

            cout << "\n=== AUTOMATIC SIMULATION ===\n";

            while (!emergencyQueue.empty()) {

                // 1. Send ambulances while emergencies wait and ambulances are free
                while (!emergencyQueue.empty()) {

                    Emergency em = emergencyQueue.top();
                    int dest = locationID[em.location];
                    auto fromEm = city.dijkstra(dest);

                    int best = -1;
                    int bestDist = numeric_limits<int>::max();

                    for (int i = 0; i < ambulances.size(); i++) {
                        if (!ambulances[i].available) continue;
                        int d = fromEm.first[locationID[ambulances[i].location]];
                        if (d < bestDist) {
                            bestDist = d;
                            best = i;
                        }
                    }

                    if (best == -1) break; // everyone is busy

                    // Nearest hospital
                    int hospital = locationID["Hospital"];
                    if (fromEm.first[locationID["City Hospital"]] < fromEm.first[hospital])
                        hospital = locationID["City Hospital"];

                    Ambulance &amb = ambulances[best];
                    amb.available = false;
                    amb.destination = em.location;
                    amb.hospitalName = locations[hospital];
                    amb.busyFor = bestDist + fromEm.first[hospital];
                    amb.activeEmergencyId = em.id;
                    emergencyHistory.push_back({
                        em.id, em.location, em.priority, amb.id,
                        amb.hospitalName, amb.busyFor, -1, "IN PROGRESS", clock
                    });

                    emergencyQueue.pop();

                    cout << "[Minute " << clock << "] Emergency " << em.id
                         << " at " << em.location << " -> Ambulance " << amb.id
                         << " (busy for " << amb.busyFor << " min, hospital: "
                         << amb.hospitalName << ")\n";
                }

                // 2. If emergencies still wait, jump to the next free ambulance
                if (!emergencyQueue.empty() && !advance()) {
                    cout << "Cannot reach the remaining emergencies!\n";
                    break;
                }
            }

            // 3. Let the remaining trips finish
            while (advance()) {}

            cout << "\nAll emergencies handled. Total time: "
                 << clock << " minutes.\n";
        }

        // ===================================
        // 10. Block / Reopen a Road
        // ===================================
        else if (choice == 10) {

            cout << "\nAvailable locations:\n";
            for (int i = 0; i < locations.size(); i++)
                cout << i << ". " << locations[i] << "\n";

            int from, to;
            cout << "\nEnter first location number: ";
            if (!readInt(from)) { cout << "Please enter a number.\n"; continue; }
            cout << "Enter second location number: ";
            if (!readInt(to)) { cout << "Please enter a number.\n"; continue; }

            if (from < 0 || from >= locations.size() ||
                to < 0 || to >= locations.size() || from == to) {
                cout << "Invalid locations. Choose two different valid locations.\n";
                continue;
            }

            bool isBlocked = city.toggleRoad(from, to);
            // toggleRoad returns false both when a road is reopened and when no road exists.
            bool connected = false;
            // Check connectivity using the original road list below.
            const vector<tuple<int, int, int>> originalRoads = {
                {0,1,2},{0,3,4},{1,2,3},{1,4,5},{2,3,1},
                {2,5,6},{3,5,4},{4,6,3},{5,6,5},{7,3,3},{7,5,2}
            };
            for (const auto &road : originalRoads) {
                int a = get<0>(road), b = get<1>(road);
                if ((a == from && b == to) || (a == to && b == from)) { connected = true; break; }
            }
            if (!connected) {
                cout << "There is no direct road between those locations. Nothing changed.\n";
            } else if (isBlocked) {
                cout << "Road BLOCKED: " << locations[from] << " <-> " << locations[to] << "\n";
                cout << "New route calculations will avoid this road.\n";
            } else {
                cout << "Road REOPENED: " << locations[from] << " <-> " << locations[to] << "\n";
            }
        }

        // ===================================
        // 8. Exit
        // ===================================
        else if (choice == 8) {

            cout << "\nThank you for using the system!\n";

            break;
        }

        // ===================================
        // 11. View Emergency History
        // ===================================
        else if (choice == 11) {
            if (emergencyHistory.empty()) {
                cout << "\nNo emergency history available yet.\n";
            } else {
                cout << "\n================ EMERGENCY HISTORY ================\n";
                for (const auto &record : emergencyHistory) {
                    cout << "Emergency ID: " << record.emergencyId << "\n";
                    cout << "Location: " << record.location << "\n";
                    cout << "Priority: ";
                    if (record.priority == 1) cout << "CRITICAL\n";
                    else if (record.priority == 2) cout << "SERIOUS\n";
                    else cout << "NORMAL\n";
                    cout << "Ambulance: " << record.ambulanceId << "\n";
                    cout << "Hospital: " << record.hospital << "\n";
                    cout << "Status: " << record.status << "\n";
                    cout << "Estimated trip time: " << record.estimatedMinutes << " minutes\n";
                    if (record.status == "COMPLETED")
                        cout << "Recorded trip time: " << record.actualMinutes << " minutes\n";
                    cout << "----------------------------------------------------\n";
                }
            }
        }

        // ===================================
        // Invalid Choice
        // ===================================
        else {

            cout << "\nInvalid choice. Please try again.\n";
        }
    }

    return 0;
}
