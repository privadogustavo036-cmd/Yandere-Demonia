#include "yandere_core.hpp"
#include <cassert>
#include <iostream>
#include <cstdlib>
#include <set>
#include <string>
#include <queue>
#include <map>
#include <utility>
#include <functional>

// BFS walker for dialogue trigger tests: stops adjacent (or on) target.
// (The old greedy walker oscillated against classroom walls.)
static bool walkNear(yd::Game& g, yd::Vec target, bool exact=false, char dialogueChoice='1'){
    for(int i=0;i<600;i++){
        if(g.dialogueActive()){ g.step(dialogueChoice); continue; }
        auto me=g.player();
        int d=std::abs(target.x-me.x)+std::abs(target.y-me.y);
        if(exact ? d==0 : d<=1) return true;
        // Parse the rendered map for walls/desks/NPC blockers.
        std::string text=g.mapText();
        std::vector<std::string> rows; std::string row;
        for(char c:text){ if(c=='\n'){ rows.push_back(row); row.clear(); } else row+=c; }
        if(!row.empty()) rows.push_back(row);
        auto blocked=[&](int x,int y){
            if(y<0||y>=(int)rows.size()||x<0||x>=(int)rows[y].size()) return true;
            char t=rows[y][x];
            if(t=='#'||t=='D') return true;
            if((t=='R'||t=='T'||t=='r')&&!(x==target.x&&y==target.y)) return true;
            return false;
        };
        // BFS from player to any tile adjacent to (or on) the target.
        std::queue<std::pair<int,int>> q;
        std::map<std::pair<int,int>,std::pair<int,int>> parent;
        std::map<std::pair<int,int>,char> stepDir;
        q.push({me.x,me.y}); parent[{me.x,me.y}]={me.x,me.y};
        std::pair<int,int> goal{-1,-1};
        const int dx[4]={0,-1,0,1}, dy[4]={-1,0,1,0};
        const char dc[4]={'w','a','s','d'};
        while(!q.empty()&&goal.first<0){
            auto cur=q.front(); q.pop();
            for(int k=0;k<4;k++){
                int nx=cur.first+dx[k], ny=cur.second+dy[k];
                if(parent.count({nx,ny})||blocked(nx,ny)) continue;
                parent[{nx,ny}]=cur; stepDir[{nx,ny}]=dc[k];
                int nd=std::abs(target.x-nx)+std::abs(target.y-ny);
                if(exact ? nd==0 : nd<=1){ goal={nx,ny}; break; }
                q.push({nx,ny});
            }
        }
        if(goal.first<0) return false;
        auto cur=goal;
        while(parent[cur]!=std::make_pair(me.x,me.y)) cur=parent[cur];
        auto before=g.player(); g.step(stepDir[cur]);
        if(g.player().x==before.x&&g.player().y==before.y){
            // Target/NPC moved into the way; wait a turn by stepping back if possible.
            g.step('a');
            if(g.player().x==before.x&&g.player().y==before.y) g.step('w');
        }
        if(g.status()!=yd::Status::Playing) return false;
    }
    return false;
}

// Walk to a moving NPC and press E, retrying if they stepped away.
static bool interactNear(yd::Game& g, const std::function<yd::Vec()>& targetOf){
    for(int i=0;i<80;i++){
        if(g.dialogueActive()) return true;
        yd::Vec t=targetOf(); auto me=g.player();
        if(std::abs(t.x-me.x)+std::abs(t.y-me.y)>1){
            if(!walkNear(g,t)) return false;
            continue;
        }
        g.step('e');
        if(g.dialogueActive()) return true;
    }
    return g.dialogueActive();
}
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
    assert(banish.brutality()>20); // elimination raises brutality
    assert(banish.stateJson().find("\"brutality\"")!=std::string::npos);
    assert(banish.sanity()<sanityBefore); // banishment costs sanity
    assert(banish.stateJson().find("banishment")!=std::string::npos);
    // v0.5.0 relationships: talking to Ren raises his relationship
    yd::Game rel;
    int renBefore=rel.renRelationship();
    bool talked=false;
    for(int i=0;i<400&&!talked;i++){
        auto me=rel.player(); auto target=rel.senpai();
        int d=std::abs(target.x-me.x)+std::abs(target.y-me.y);
        if(d<=1){
            rel.step('e'); // opens the chemistry dialogue
            assert(rel.dialogueActive());
            assert(rel.stateJson().find("ren_chemistry")!=std::string::npos);
            assert(rel.stateJson().find("chemistry class")!=std::string::npos);
            int brutBefore=rel.brutality();
            rel.step('1'); // sweet answer
            assert(!rel.dialogueActive());
            assert(rel.brutality()<brutBefore); // kindness lowers brutality
            talked=rel.renRelationship()>renBefore;
            break;
        }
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
    // RPG brutality bands
    assert(yd::Game::brutalityBandFor(0)=="Sweet");
    assert(yd::Game::brutalityBandFor(25)=="Jealous");
    assert(yd::Game::brutalityBandFor(50)=="Obsessive");
    assert(yd::Game::brutalityBandFor(70)=="Paranoid");
    assert(yd::Game::brutalityBandFor(90)=="Psychopath");
    // Banishing every rival pushes Yuna into the Psychopath band
    yd::Game psycho;
    for(int i=0;i<60&&psycho.rivalsEliminated()<3;i++){
        yd::Vec target{7,8}; int best=999;
        auto me=psycho.player();
        for(auto& r:psycho.rivals()) if(!r.eliminated&&!r.scared){
            int d=std::abs(r.pos.x-me.x)+std::abs(r.pos.y-me.y);
            if(d<best){best=d;target=r.pos;}
        }
        if(best>1&&!walkNear(psycho,target,false,'4')) break;
        if(psycho.dialogueActive()){ psycho.step('4'); continue; }
        // The rival may have stepped away during the approach; only banish
        // when truly adjacent, otherwise keep chasing (parity matters).
        int nowBest=999; auto nowMe=psycho.player();
        for(auto& r:psycho.rivals()) if(!r.eliminated&&!r.scared)
            nowBest=std::min(nowBest,std::abs(r.pos.x-nowMe.x)+std::abs(r.pos.y-nowMe.y));
        if(nowBest>1) continue;
        psycho.step('x');
        if(psycho.status()!=yd::Status::Playing) break;
    }
    assert(psycho.rivalsEliminated()==3);
    assert(psycho.brutality()>=80);
    assert(psycho.brutalityBand()=="Psychopath");
    assert(psycho.tone()=="psychopath");
    assert(psycho.stateJson().find("Psychopath")!=std::string::npos);

    // v0.5.0 dialogue expansion: 19 scenes, unique ids, 2-4 choices each
    {
        auto& scenes=yd::Game::dialogues();
        assert(scenes.size()>=14);
        std::set<std::string> ids;
        for(auto& sc:scenes){
            assert(ids.insert(sc.id).second);
            assert(sc.choices.size()>=2&&sc.choices.size()<=4);
        }
        for(const char* id:{"ren_library","ren_rooftop_lunch","ren_rain","ren_festival",
                "ren_notices","rival_corridor","rival_help","rival_rumor","teacher_office",
                "teacher_praise","teacher_warning","yuna_mirror","yuna_dream"})
            assert(ids.count(id));
    }
    // Ren queue: chemistry first, library second
    {
        yd::Game g;
        assert(interactNear(g,[&]{return g.senpai();}));
        assert(g.stateJson().find("ren_chemistry")!=std::string::npos);
        g.step('1');
        int renBefore=g.renRelationship();
        assert(interactNear(g,[&]{return g.senpai();}));
        assert(g.dialogueActive());
        assert(g.stateJson().find("ren_library")!=std::string::npos);
        g.step('1'); // sweet: relationship up, brutality down
        assert(g.renRelationship()>renBefore);
    }
    // First rival talk is a scene, not an instant scare
    {
        yd::Game g;
        assert(interactNear(g,[&]{return g.rivals()[1].pos;}));
        assert(g.dialogueActive());
        assert(g.stateJson().find("rival_")!=std::string::npos);
        g.step('1');
        assert(!g.rivals()[1].scared);
    }
    // Teacher Kaede office scene
    {
        yd::Game g;
        assert(interactNear(g,[&]{return g.teacherPos();}));
        assert(g.dialogueActive());
        assert(g.stateJson().find("teacher_office")!=std::string::npos);
        int relBefore=g.teacherRelationship();
        g.step('1');
        assert(g.teacherRelationship()>relBefore);
    }
    // Mirror scene: hide in a locker
    {
        yd::Game g;
        assert(walkNear(g,{5,9},true));
        g.step('e'); // hide -> inner-voice mirror scene
        assert(g.dialogueActive());
        assert(g.stateJson().find("yuna_mirror")!=std::string::npos);
        int brutBefore=g.brutality();
        g.step('1'); // calm answer lowers brutality
        assert(g.brutality()<brutBefore);
    }
    std::cout<<"All tests passed. Yuna approves.\n";
}
