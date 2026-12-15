#pragma once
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
        if (from < 0 || from >= vertices || to < 0 || to >= vertices) return RoadChange::Missing;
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

