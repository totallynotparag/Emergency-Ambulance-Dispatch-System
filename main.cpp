#include <iostream>
#include <vector>
#include <queue>
#include <unordered_map>
#include <string>
#include <limits>
#include <algorithm>
#include <set>
#include <tuple>
#include <sstream>
#include <fstream>
#include <random>
#include <functional>
#include <cstdint>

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
    int createdAt = 0;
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
    int waitMinutes = 0;
    int responseMinutes = 0;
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
    enum class RoadChange { Missing, Opened, Blocked };
    RoadChange toggleRoad(int from, int to) {
        bool exists = false;
        for (const auto &edge : adj[from]) {
            if (edge.first == to) { exists = true; break; }
        }
        if (!exists) return RoadChange::Missing;

        pair<int, int> road = {min(from, to), max(from, to)};
        if (blockedRoads.count(road)) {
            blockedRoads.erase(road);
            return RoadChange::Opened;
        }
        blockedRoads.insert(road);
        return RoadChange::Blocked;
    }

    bool setTravelTime(int from, int to, int minutes) {
        if (minutes <= 0 || minutes > 10000 || from < 0 || to < 0 || from >= vertices || to >= vertices) return false;
        bool found = false;
        for (auto &e : adj[from]) if (e.first == to) { e.second = minutes; found = true; }
        for (auto &e : adj[to]) if (e.first == from) e.second = minutes;
        return found;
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

                if (weight < 0 || currentDistance >= INF - weight) continue;
                int newDistance = currentDistance + weight;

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
    string line;
    if (!getline(cin, line)) return false;
    istringstream input(line);
    char extra;
    return (input >> x) && !(input >> extra);
}

using EmergencyQueue = priority_queue<Emergency, vector<Emergency>, EmergencyCompare>;
constexpr int INF = numeric_limits<int>::max();

struct DispatchPlan {
    int ambulanceIndex = -1;
    int hospital = -1;
    int response = 0;
    int transport = 0;
    vector<int> parent;
    bool valid() const { return ambulanceIndex >= 0 && hospital >= 0; }
};

// One Dijkstra run from the patient suffices for this undirected network.
DispatchPlan planDispatch(Graph &city, const Emergency &em,
    const vector<Ambulance> &ambulances, const unordered_map<string,int> &ids,
    const vector<int> &beds) {
    auto result = city.dijkstra(ids.at(em.location));
    DispatchPlan p;
    p.parent = result.second;
    int best = INF;
    for (int h : {ids.at("Hospital"), ids.at("City Hospital")}) {
        if (beds[h] > 0 && result.first[h] < best) {
            best = result.first[h]; p.hospital = h;
        }
    }
    if (p.hospital < 0) return p;
    p.transport = best;
    best = INF;
    for (size_t i = 0; i < ambulances.size(); ++i) {
        int d = result.first[ids.at(ambulances[i].location)];
        if (ambulances[i].available && d < best && d < INF - p.transport) {
            best = d; p.ambulanceIndex = static_cast<int>(i);
        }
    }
    if (p.ambulanceIndex >= 0) p.response = best;
    return p;
}

bool dispatchNext(Graph &city, EmergencyQueue &queue, vector<Ambulance> &ambulances,
    const unordered_map<string,int> &ids, const vector<string> &locations,
    vector<int> &beds, vector<HistoryRecord> &history, int clock) {
    vector<Emergency> deferred;
    bool sent = false;
    while (!queue.empty()) {
        Emergency em = queue.top(); queue.pop();
        auto p = planDispatch(city, em, ambulances, ids, beds);
        if (!p.valid()) { deferred.push_back(em); continue; }
        auto &a = ambulances[p.ambulanceIndex];
        cout << "[Minute " << clock << "] Emergency " << em.id << " -> Ambulance " << a.id << "\n";
        cout << "Route to patient: ";
        for (int c = ids.at(a.location); c != -1; c = p.parent[c])
            cout << locations[c] << (p.parent[c] == -1 ? "\n" : " -> ");
        vector<int> path;
        for (int c = p.hospital; c != -1; c = p.parent[c]) path.push_back(c);
        reverse(path.begin(), path.end());
        cout << "Route to hospital: ";
        for (size_t i = 0; i < path.size(); ++i)
            cout << locations[path[i]] << (i+1 == path.size() ? "\n" : " -> ");
        a.available = false; a.destination = em.location; a.hospitalName = locations[p.hospital];
        a.busyFor = p.response + p.transport; a.activeEmergencyId = em.id;
        --beds[p.hospital]; // reserve a bed until discharged by the operator
        history.push_back({em.id, em.location, em.priority, a.id, a.hospitalName,
            a.busyFor, -1, "IN PROGRESS", clock, clock-em.createdAt, p.response});
        cout << "Time to patient: " << p.response << " min; total trip: " << a.busyFor << " min\n";
        sent = true; break;
    }
    for (auto &em : deferred) queue.push(em);
    return sent;
}

void finishTrip(Ambulance &a, vector<HistoryRecord> &history, int clock) {
    for (auto &r : history) if (r.emergencyId == a.activeEmergencyId && r.status == "IN PROGRESS") {
        r.status = "COMPLETED"; r.actualMinutes = clock - r.dispatchedAt; break;
    }
    a.location = a.hospitalName; a.destination.clear(); a.hospitalName.clear();
    a.activeEmergencyId = 0; a.busyFor = 0; a.available = true;
}

bool advanceTime(vector<Ambulance> &ambulances, vector<HistoryRecord> &history, int &clock) {
    int step = INF;
    for (const auto &a : ambulances) if (!a.available) step = min(step, a.busyFor);
    if (step == INF || clock > INF - step) return false;
    clock += step;
    for (auto &a : ambulances) if (!a.available) {
        a.busyFor -= step;
        if (!a.busyFor) {
            finishTrip(a, history, clock);
            cout << "[Minute " << clock << "] Ambulance " << a.id << " available at " << a.location << "\n";
        }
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
    int clock = 0;
    vector<int> beds(locations.size(), 0);
    beds[0] = beds[7] = 5; // configurable educational capacity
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
        cout << "12. Update Road Travel Time\n13. Hospital Capacity / Release Bed\n14. Cancel Pending Emergency\n15. Statistics / CSV Export\n16. Generate Sample Emergencies\n";
        cout << "Simulated minute: " << clock << "\n";

        cout << "\nEnter your choice: ";
        if (!readInt(choice)) {
            if (cin.eof()) break;
            cout << "Please enter a whole number.\n";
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
            e.createdAt = clock;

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
            if (!dispatchNext(city, emergencyQueue, ambulances, locationID, locations, beds, emergencyHistory, clock))
                cout << "No dispatch possible: queue empty, ambulances busy/unreachable, or no reachable hospital bed. Pending cases retained.\n";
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
                // Advance the shared clock, finishing any earlier trips too.
                while (!ambulances[index].available && advanceTime(ambulances, emergencyHistory, clock)) {}
            }
        }

        else if (choice == 9) {
            cout << "\n=== AUTOMATIC SIMULATION ===\n";
            int start = clock;
            while (true) {
                while (dispatchNext(city, emergencyQueue, ambulances, locationID, locations, beds, emergencyHistory, clock)) {}
                if (!advanceTime(ambulances, emergencyHistory, clock)) break;
            }
            cout << "Elapsed: " << clock-start << " minutes; pending: " << emergencyQueue.size() << "\n";
            if (!emergencyQueue.empty()) cout << "Pending cases retained: resolve road access or hospital capacity before retrying.\n";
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

            auto change = city.toggleRoad(from, to);
            if (change == Graph::RoadChange::Missing) cout << "No direct road.\n";
            else cout << "Road " << (change == Graph::RoadChange::Blocked ? "BLOCKED" : "REOPENED") << ". New trips use updated roads.\n";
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

        else if (choice == 12) {
            int a,b,t;
            cout << "From ID, to ID, new minutes (one per line):\n";
            if (readInt(a) && readInt(b) && readInt(t) && city.setTravelTime(a,b,t)) cout << "Updated for future routes.\n";
            else cout << "Invalid road or time.\n";
        }
        else if (choice == 13) {
            cout << "Free beds: Hospital " << beds[0] << "/5, City Hospital " << beds[7] << "/5\n";
            cout << "Release occupied bed at hospital ID (0 or 7), or -1 to return: ";
            int h;
            if (readInt(h) && (h==0 || h==7)) {
                int reserved = 0;
                for (const auto &a : ambulances) if (!a.available && a.hospitalName == locations[h]) ++reserved;
                if (beds[h] + reserved < 5) ++beds[h];
                else cout << "No occupied bed to release (in-transit reservations cannot be released).\n";
            }
        }
        else if (choice == 14) {
            cout << "Pending emergency ID: ";
            int id;
            if (!readInt(id)) continue;
            EmergencyQueue keep;
            bool found = false;
            while (!emergencyQueue.empty()) {
                auto e = emergencyQueue.top(); emergencyQueue.pop();
                if (e.id == id) found = true; else keep.push(e);
            }
            emergencyQueue.swap(keep);
            cout << (found ? "Cancelled pending case.\n" : "No matching pending case.\n");
        }
        else if (choice == 15) {
            long long response = 0, wait = 0;
            int completed = 0;
            for (auto &r : emergencyHistory) if (r.status == "COMPLETED") {
                ++completed; response += static_cast<long long>(r.responseMinutes) + r.waitMinutes; wait += r.waitMinutes;
            }
            cout << "Completed: " << completed << ", pending: " << emergencyQueue.size() << "\n";
            if (completed) cout << "Mean time from report to patient: " << double(response)/completed
                << " min; mean queue wait: " << double(wait)/completed << " min\n";
            ofstream out("dispatch_history.csv");
            if (!out) { cout << "Cannot write CSV.\n"; continue; }
            out << "id,location,priority,ambulance,hospital,status,wait_minutes,response_minutes,estimated_trip,actual_trip\n";
            for (auto &r : emergencyHistory)
                out << r.emergencyId << ',' << r.location << ',' << r.priority << ',' << r.ambulanceId << ',' << r.hospital
                    << ',' << r.status << ',' << r.waitMinutes << ',' << r.responseMinutes << ',' << r.estimatedMinutes << ',' << r.actualMinutes << '\n';
            out.close();
            cout << (out ? "Saved dispatch_history.csv\n" : "CSV write failed.\n");
        }
        else if (choice == 16) {
            cout << "Number of sample cases (1-100): ";
            int count;
            if (!readInt(count) || count < 1 || count > 100) { cout << "Invalid count.\n"; continue; }
            mt19937 rng(random_device{}());
            uniform_int_distribution<int> loc(0, static_cast<int>(locations.size())-1), pri(1,3);
            for (int i=0;i<count;++i) emergencyQueue.push({emergencyCounter++,locations[loc(rng)],pri(rng),clock});
            cout << "Generated " << count << " fictional emergencies.\n";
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
