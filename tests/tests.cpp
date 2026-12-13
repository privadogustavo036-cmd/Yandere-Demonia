#include "yandere_core.hpp"
#include <cassert>
#include <iostream>
#include <cstdlib>
int main(){
    yd::Game g;
    auto start=g.player();
    g.step('d');
    assert(g.player().x==start.x+1);
    assert(g.stateJson().find("\"status\":\"playing\"")!=std::string::npos);
    assert(g.mapText().find('Y')!=std::string::npos);
    assert(g.renderPpm("/tmp/yandere-test.ppm"));
    yd::Game dash;
    dash.step('q');
    assert(dash.player().x>start.x);
    // v0.3.0 regressions
    yd::Game invalid;
    invalid.step('z'); // 'x' is banish now
    assert(invalid.tick()==0); // invalid input does not consume a turn
    yd::Game dashLeft;
    dashLeft.step('d'); dashLeft.step('a'); // last direction = left
    int beforeDash=dashLeft.player().x;
    dashLeft.step('q');
    assert(dashLeft.player().x<beforeDash); // dash does not always go right
    // v0.4.0 missions
    yd::Game mission;
    assert(mission.missionIndex()==0);
    assert(mission.missionProgress()==0);
    assert(mission.currentMission().day==1);
    assert(mission.stateJson().find("\"mission\"")!=std::string::npos);
    assert(mission.stateJson().find("day1_hearts")!=std::string::npos);
    // Path to 2 hearts: (3,11) and (9,8)
    for(char c: std::string("wwd")) mission.step(c);
    assert(mission.hearts()==1);
    assert(mission.missionProgress()==1);
    for(char c: std::string("dwwwddddd")) mission.step(c);
    assert(mission.hearts()==2);
    assert(mission.missionIndex()==1); // advanced to watching Ren
    assert(mission.missionsCompleted()==1);
    assert(mission.stateJson().find("day1_observe")!=std::string::npos);
    // v0.5.0 inventory: locker key at (5,2), from start (2,13)
    yd::Game inv;
    assert(!inv.hasItem("locker_key"));
    assert(inv.stateJson().find("\"inventory\"")!=std::string::npos);
    assert(inv.stateJson().find("\"relationships\"")!=std::string::npos);
    for(char c: std::string("wwwwwwwwwwwddd")) inv.step(c); // up the left hall, then right
    assert(inv.hasItem("locker_key"));
    // v0.5.0 elimination: banish a rival up close (Rina patrols around (7,8))
    yd::Game banish;
    int sanityBefore=banish.sanity();
    bool banished=false;
    for(int i=0;i<200&&!banished;i++){
        // walk toward the nearest rival using the map-agnostic greedy step
        auto me=banish.player();
        yd::Vec target{7,8}; int best=999;
        for(auto& r:banish.rivals()) if(!r.eliminated){
            int d=std::abs(r.pos.x-me.x)+std::abs(r.pos.y-me.y);
            if(d<best){best=d;target=r.pos;}
        }
        if(best<=1){ banish.step('x'); banished=banish.rivalsEliminated()==1; break; }
        char dir = target.x>me.x?'d':target.x<me.x?'a':target.y>me.y?'s':'w';
        auto before=banish.player();
        banish.step(dir);
        if(banish.player().x==before.x&&banish.player().y==before.y){
            // blocked: try the other axis
            char alt = (dir=='d'||dir=='a')?(target.y>me.y?'s':'w'):(target.x>me.x?'d':'a');
            banish.step(alt);
        }
        if(banish.status()!=yd::Status::Playing) break;
    }
    assert(banished);
    assert(banish.sanity()<sanityBefore); // banishment costs sanity
    assert(banish.stateJson().find("banishment")!=std::string::npos);
    // v0.5.0 relationships: talking to Ren raises his relationship
    yd::Game rel;
    int renBefore=rel.renRelationship();
    bool talked=false;
    for(int i=0;i<400&&!talked;i++){
        auto me=rel.player(); auto target=rel.senpai();
        int d=std::abs(target.x-me.x)+std::abs(target.y-me.y);
        if(d<=1){ rel.step('e'); talked=rel.renRelationship()>renBefore; break; }
        // try directions in order of closeness to Ren
        char dirs[4]={'w','a','s','d'};
        for(int a=0;a<4;a++)for(int b=a+1;b<4;b++){
            auto score=[&](char c){int x=me.x,y=me.y;
                if(c=='w')y--; if(c=='s')y++; if(c=='a')x--; if(c=='d')x++;
                return std::abs(target.x-x)+std::abs(target.y-y);};
            if(score(dirs[b])<score(dirs[a])) std::swap(dirs[a],dirs[b]);
        }
        for(char dir:dirs){
            auto before=rel.player();
            rel.step(dir);
            if(rel.player().x!=before.x||rel.player().y!=before.y) break;
        }
        if(rel.status()!=yd::Status::Playing) break;
    }
    assert(talked);
    std::cout<<"All tests passed. Yuna approves.\n";
}
