#include "../include/dispatch.hpp"
#include <cassert>
int main() {
    Graph graph(4);
    graph.addRoad(0,1,2); graph.addRoad(1,2,3); graph.addRoad(2,3,1);
    vector<string> names={"Hospital","Patient","Depot","City Hospital"};
    unordered_map<string,int> ids={{"Hospital",0},{"Patient",1},{"Depot",2},{"City Hospital",3}};
    vector<int> beds={1,0,0,1};
    vector<Ambulance> ambulances={{101,"Depot",true}};
    Emergency em={1,"Patient",1,0};
    auto p=planDispatch(graph,em,ambulances,ids,beds);
    assert(p.valid() && p.response==3 && p.hospital==0 && p.transport==2);
    assert(graph.toggleRoad(0,1)==Graph::RoadChange::Blocked);
    p=planDispatch(graph,em,ambulances,ids,beds);
    assert(p.valid() && p.hospital==3 && p.transport==4);
    beds[3]=0;
    assert(!planDispatch(graph,em,ambulances,ids,beds).valid());
    assert(graph.toggleRoad(0,1)==Graph::RoadChange::Opened);
    assert(graph.setTravelTime(1,2,5));
    assert(graph.dijkstra(1).first[2]==5);
    EmergencyQueue q; q.push({2,"Patient",3,0}); q.push(em);
    vector<HistoryRecord> history; int clock=0;
    assert(dispatchNext(graph,q,ambulances,ids,names,beds,history,clock));
    assert(q.top().id==2 && beds[0]==0);
    assert(advanceTime(ambulances,history,clock));
    assert(clock==7 && ambulances[0].available && ambulances[0].busyFor==0);
    assert(history[0].actualMinutes==7);
    assert(!dispatchNext(graph,q,ambulances,ids,names,beds,history,clock));
    assert(q.size()==1);
}
