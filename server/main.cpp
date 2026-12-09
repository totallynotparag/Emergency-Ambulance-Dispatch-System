#include <crow.h>
#include <sqlite3.h>
#include <mutex>
#include <cstdlib>
#include "../include/dispatch.hpp"
int main() {
    const char* secret=std::getenv("DISPATCH_API_TOKEN");
    if(!secret || std::string(secret).size()<32) { std::cerr<<"Set DISPATCH_API_TOKEN (32+ characters)\n"; return 1; }
    sqlite3* db=nullptr;
    if(sqlite3_open("dispatch.db",&db)!=SQLITE_OK) return 1;
    if(sqlite3_exec(db,"CREATE TABLE IF NOT EXISTS requests(id INTEGER PRIMARY KEY, location INTEGER NOT NULL, priority INTEGER NOT NULL, created_at TEXT DEFAULT CURRENT_TIMESTAMP)",nullptr,nullptr,nullptr)!=SQLITE_OK) return 1;
    std::mutex lock;
    Graph city(8);
    for(auto [a,b,w]:std::vector<std::tuple<int,int,int>>{{0,1,2},{0,3,4},{1,2,3},{1,4,5},{2,3,1},{2,5,6},{3,5,4},{4,6,3},{5,6,5},{7,3,3},{7,5,2}}) city.addRoad(a,b,w);
    crow::SimpleApp app;
    auto authorized=[&](const crow::request& req){return req.get_header_value("Authorization")==std::string("Bearer ")+secret;};
    CROW_ROUTE(app,"/health")([]{return crow::response(200,"ok");});
    CROW_ROUTE(app,"/api/route/<int>/<int>")([&](const crow::request& req,int a,int b){
        if(!authorized(req)) return crow::response(401);
        if(a<0||a>=8||b<0||b>=8) return crow::response(400);
        std::lock_guard<std::mutex> guard(lock);
        auto [d,p]=city.dijkstra(a);
        if(d[b]==INF) return crow::response(404);
        crow::json::wvalue out; out["minutes"]=d[b];
        std::vector<int> route; for(int i=b;i!=-1;i=p[i]) route.push_back(i);
        std::reverse(route.begin(),route.end()); out["route"]=route;
        return crow::response(out);
    });
    CROW_ROUTE(app,"/api/emergencies").methods(crow::HTTPMethod::POST)([&](const crow::request& req){
        if(!authorized(req)) return crow::response(401);
        auto j=crow::json::load(req.body);
        if(!j||!j.has("location")||!j.has("priority")||j["location"].t()!=crow::json::type::Number||j["priority"].t()!=crow::json::type::Number) return crow::response(400);
        auto a=j["location"].i(),b=j["priority"].i();
        if(a<0||a>=8||b<1||b>3) return crow::response(400);
        std::lock_guard<std::mutex> guard(lock);
        sqlite3_stmt* s=nullptr;
        if(sqlite3_prepare_v2(db,"INSERT INTO requests(location,priority) VALUES(?,?)",-1,&s,nullptr)!=SQLITE_OK) return crow::response(500);
        sqlite3_bind_int(s,1,a); sqlite3_bind_int(s,2,b);
        int rc=sqlite3_step(s); sqlite3_finalize(s);
        if(rc!=SQLITE_DONE) return crow::response(500);
        crow::json::wvalue out; out["id"]=sqlite3_last_insert_rowid(db);
        return crow::response(201,out);
    });
    app.port(8080).multithreaded().run(); sqlite3_close(db);
}
