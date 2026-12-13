#include "yandere_core.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <sstream>
#include <queue>
#include <set>

namespace yd {
namespace {
int dist(Vec a, Vec b) { return std::abs(a.x-b.x)+std::abs(a.y-b.y); }
std::string esc(const std::string& s) {
    std::string out;
    for(char c:s){
        if(c=='"'||c=='\\') out+='\\';
        if((unsigned char)c<0x20){ out+=' '; continue; }
        out+=c;
    }
    return out;
}
struct Color{uint8_t r,g,b;};
struct Canvas{
    int w=960,h=540; std::vector<Color> px;
    Canvas():px(w*h){}
    void set(int x,int y,Color c){ if(x>=0&&y>=0&&x<w&&y<h) px[y*w+x]=c; }
    void rect(int x,int y,int ww,int hh,Color c){ for(int j=y;j<y+hh;j++) for(int i=x;i<x+ww;i++) set(i,j,c); }
    void circle(int cx,int cy,int r,Color c){ for(int y=cy-r;y<=cy+r;y++) for(int x=cx-r;x<=cx+r;x++) if((x-cx)*(x-cx)+(y-cy)*(y-cy)<=r*r) set(x,y,c); }
    void ellipse(int cx,int cy,int rx,int ry,Color c){ for(int y=cy-ry;y<=cy+ry;y++) for(int x=cx-rx;x<=cx+rx;x++){ double dx=double(x-cx)/rx,dy=double(y-cy)/ry; if(dx*dx+dy*dy<=1) set(x,y,c);} }
    void tri(int x1,int y1,int x2,int y2,int x3,int y3,Color c){
        int minx=std::min({x1,x2,x3}),maxx=std::max({x1,x2,x3}),miny=std::min({y1,y2,y3}),maxy=std::max({y1,y2,y3});
        auto sign=[](int ax,int ay,int bx,int by,int cx,int cy){return (ax-cx)*(by-cy)-(bx-cx)*(ay-cy);};
        for(int y=miny;y<=maxy;y++) for(int x=minx;x<=maxx;x++){
            int d1=sign(x,y,x1,y1,x2,y2),d2=sign(x,y,x2,y2,x3,y3),d3=sign(x,y,x3,y3,x1,y1);
            bool neg=(d1<0)||(d2<0)||(d3<0),pos=(d1>0)||(d2>0)||(d3>0);
            if(!(neg&&pos)) set(x,y,c);
        }
    }
    void heart(int cx,int cy,int s,Color c){ circle(cx-s/2,cy-s/4,s/2,c); circle(cx+s/2,cy-s/4,s/2,c); tri(cx-s,cy,cx+s,cy,cx,cy+s+8,c); }
};
void drawGirl(Canvas& c,int x,int y,Color hair,Color dress,bool demon,bool senpai=false){
    if(demon){
        c.tri(x-72,y-18,x-10,y+24,x-78,y+62,{58,20,78});
        c.tri(x+72,y-18,x+10,y+24,x+78,y+62,{58,20,78});
        c.tri(x-30,y-50,x-6,y-50,x-38,y-96,{120,20,55});
        c.tri(x+30,y-50,x+6,y-50,x+38,y-96,{120,20,55});
        for(int i=0;i<8;i++) c.circle(x+34+i*7,y+82-i*5,5,{45,20,60});
        c.tri(x+82,y+28,x+104,y+48,x+78,y+58,{255,35,95});
    }
    c.tri(x-30,y+92,x+30,y+92,x,y+8,dress);
    c.rect(x-18,y+88,13,48,{255,220,205}); c.rect(x+6,y+88,13,48,{255,220,205});
    c.ellipse(x,y-18,34,42,{255,224,208});
    c.ellipse(x,y-42,39,34,hair);
    if(!senpai){ c.rect(x-39,y-42,18,78,hair); c.rect(x+21,y-42,18,78,hair); }
    c.ellipse(x,y-20,29,34,{255,224,208});
    Color eye=demon?Color{220,20,70}:Color{45,45,70};
    c.ellipse(x-12,y-18,5,9,eye); c.ellipse(x+12,y-18,5,9,eye);
    c.circle(x-10,y-22,2,{255,255,255}); c.circle(x+14,y-22,2,{255,255,255});
    c.ellipse(x-20,y-4,7,4,{255,150,175}); c.ellipse(x+20,y-4,7,4,{255,150,175});
    if(demon) c.heart(x,y+42,13,{255,35,95});
    if(senpai) c.rect(x-24,y+20,48,8,{255,215,80});
}
} // namespace

Game::Game() {
    map_ = {
        "############################",
        "#......DD......DD......S...#",
        "#..L...DD..H...DD..........#",
        "#......DD......DD....R.....#",
        "#..........................#",
        "#..####....####....####....#",
        "#..#..#....#..#....#..#..H.#",
        "#..####....####....####....#",
        "#.........H................#",
        "#....L..........DD....L....#",
        "#...............DD.........#",
        "#..H......####......####...#",
        "#.........####......####...#",
        "#..........................#",
        "#....S..........H......S...#",
        "############################",
    };
    heartItems_={{11,2},{25,6},{9,8},{3,11},{17,14}};
    rivals_={
        {"Mika",{20,3},{{20,3},{24,3},{24,8},{20,8}},0,false},
        {"Rina",{7,8},{{7,8},{12,8},{12,13},{7,13}},0,false},
        {"Sora",{15,13},{{15,13},{21,13},{21,9},{15,9}},0,false},
    };
    teacher_={"Professora Kaede",{14,4},{{14,4},{24,4},{24,13},{4,13},{4,4}},0,false};
}
const std::vector<Mission>& Game::missions(){
    static const std::vector<Mission> defs={
        {"dia1_coracoes",1,"Primeiros fragmentos","Colete 2 fragmentos de coracao",2,8,4},
        {"dia1_observar",1,"De olho no Ren","Observe o Ren de perto (2-3 casas) por 3 turnos sem a professora ver",3,10,4},
        {"dia2_rival",2,"Territorio marcado","Espante 1 rival chegando perto e usando E",1,8,6},
        {"dia2_armario",2,"Sombra no armario","Esconda-se num armario (L + E) por 3 turnos",3,12,4},
        {"dia2_coracoes",2,"Quase la","Colete 4 fragmentos de coracao no total",4,8,4},
        {"dia3_presente",3,"Um presente discreto","Entregue um presente ao Ren (E perto dele, com 4+ coracoes)",1,14,8},
        {"dia3_coracao_final",3,"O ultimo fragmento","Colete o 5o fragmento de coracao",5,10,4},
        {"dia3_confessar",3,"Sob a sakura","Confesse-se ao Ren com E",1,0,0},
    };
    return defs;
}
const Mission& Game::currentMission() const { return missions()[missionIndex_]; }
int Game::missionProgress() const {
    switch(missionIndex_){
        case 0: return std::min(hearts_,2);
        case 1: return std::min(observeTurns_,3);
        case 2: {
            int scared=0; for(auto& r:rivals_) if(r.scared) scared++;
            return std::min(scared,1);
        }
        case 3: return std::min(hideTurns_,3);
        case 4: return std::min(hearts_,4);
        case 5: return giftGiven_?1:0;
        case 6: return std::min(hearts_,5);
        default: return status_==Status::Won?1:0;
    }
}
void Game::updateMissions(){
    if(status_!=Status::Playing) return;
    // Contadores das missoes de permanencia (so contam na missao atual).
    if(missionIndex_==1){
        int d=dist(player_,senpai_);
        if(d>=2&&d<=3&&!seenByTeacher_) observeTurns_++;
        else if(seenByTeacher_&&observeTurns_>0) observeTurns_--;
    }
    if(missionIndex_==3&&hidden_) hideTurns_++;
    while(missionIndex_<7&&missionProgress()>=currentMission().target){
        const Mission& done=currentMission();
        sanity_=std::min(100,sanity_+done.rewardSanity);
        obsession_=std::max(0,obsession_-done.rewardObsession);
        missionsCompleted_++;
        missionIndex_++;
        message_+=" Missao cumprida: "+std::string(done.title)+"! Nova missao (Dia "+
                  std::to_string(currentMission().day)+"): "+currentMission().objective+".";
    }
}
char Game::tile(Vec p) const {
    if(p.y<0||p.y>=(int)map_.size()||p.x<0||p.x>=(int)map_[p.y].size()) return '#';
    return map_[p.y][p.x];
}
bool Game::walkable(Vec p) const { char t=tile(p); return t!='#'&&t!='D'; }
bool Game::occupied(Vec p, const Npc* except) const {
    if(p.x==player_.x&&p.y==player_.y) return true;
    if(p.x==senpai_.x&&p.y==senpai_.y) return true;
    if(except!=&teacher_&&p.x==teacher_.pos.x&&p.y==teacher_.pos.y) return true;
    for(auto& r:rivals_) if(!r.scared&&except!=&r&&p.x==r.pos.x&&p.y==r.pos.y) return true;
    return false;
}
void Game::moveNpc(Npc& n){
    if(n.scared || n.route.empty()) return;
    Vec target=n.route[n.waypoint];
    if(n.pos.x==target.x&&n.pos.y==target.y){
        n.waypoint=(n.waypoint+1)%n.route.size();
        target=n.route[n.waypoint];
    }
    // BFS: NPCs contornam paredes/carteiras em vez de travar para sempre
    // (antes a professora ficava presa em (24,10) contra a parede da linha 11).
    std::queue<Vec> q;
    std::set<std::pair<int,int>> seen;
    std::vector<std::pair<Vec,Vec>> parent; // (no, pai)
    q.push(n.pos); seen.insert({n.pos.x,n.pos.y});
    auto findParent=[&](Vec v)->Vec{
        for(auto& pr:parent) if(pr.first.x==v.x&&pr.first.y==v.y) return pr.second;
        return v;
    };
    bool found=false;
    while(!q.empty()&&!found){
        Vec cur=q.front(); q.pop();
        const Vec dirs[4]={{1,0},{-1,0},{0,1},{0,-1}};
        for(Vec d:dirs){
            Vec nxt{cur.x+d.x,cur.y+d.y};
            if(seen.count({nxt.x,nxt.y})||!walkable(nxt)) continue;
            if(occupied(nxt,&n)&&!(nxt.x==target.x&&nxt.y==target.y)) continue;
            seen.insert({nxt.x,nxt.y});
            parent.push_back({nxt,cur});
            if(nxt.x==target.x&&nxt.y==target.y){ found=true; break; }
            q.push(nxt);
        }
    }
    if(!found) return;
    Vec step=target;
    while(!(findParent(step).x==n.pos.x&&findParent(step).y==n.pos.y)){
        Vec par=findParent(step);
        if(par.x==step.x&&par.y==step.y) return;
        step=par;
    }
    if(!occupied(step,&n)) n.pos=step;
}
void Game::collectIfNeeded(){
    auto it=std::find_if(heartItems_.begin(),heartItems_.end(),[&](Vec p){return p.x==player_.x&&p.y==player_.y;});
    if(it!=heartItems_.end()){
        heartItems_.erase(it); hearts_++; obsession_=std::min(100,obsession_+11); sanity_=std::min(100,sanity_+8);
        message_="Fragmento de coracao coletado. O coracao demoniaco de Yuna acelera.";
    }
}
void Game::interact(){
    if(dist(player_,senpai_)<=1){
        if(hearts_>=5&&missionIndex_>=7){
            status_=Status::Won; missionsCompleted_=8;
            message_="Sob a sakura, Yuna confessa. Ren aceita conhecer a verdadeira demonia. Todas as missoes cumpridas!";
        } else if(!giftGiven_&&hearts_>=4){
            giftGiven_=true; sanity_=std::min(100,sanity_+10);
            message_="Yuna entrega um presente discreto. Ren agradece, surpreso e feliz.";
            updateMissions();
        } else if(hearts_>=5){
            message_="Ainda nao. Termine as missoes antes da confissao sob a sakura.";
        } else {
            obsession_=std::min(100,obsession_+8);
            message_="Ren sorri. Yuna precisa cumprir as missoes e juntar os fragmentos antes da confissao.";
        }
        return;
    }
    for(auto& r:rivals_) if(!r.scared&&dist(player_,r.pos)<=1){
        r.scared=true; sanity_=std::max(0,sanity_-14); obsession_=std::min(100,obsession_+7);
        message_=r.name+" viu os olhos vermelhos de Yuna e fugiu do patio. Sem violencia, so terror anime.";
        return;
    }
    if(tile(player_)=='L'){ hidden_=!hidden_; message_=hidden_?"Yuna se escondeu no armario. A professora nao a ve.":"Yuna saiu do armario."; return; }
    message_="Nada para interagir aqui. O rabinho demoniaco balanca impaciente.";
}
void Game::dash(char dir){
    if(dashCooldown_>0){ message_="Asas cansadas. Espere o cooldown do dash demoniaco."; return; }
    Vec d{0,0};
    if(dir=='w')d.y=-1; if(dir=='s')d.y=1; if(dir=='a')d.x=-1; if(dir=='d')d.x=1;
    Vec start=player_;
    for(int i=0;i<3;i++){ Vec n{player_.x+d.x,player_.y+d.y}; if(!walkable(n)||occupied(n))break; player_=n; }
    if(player_.x==start.x&&player_.y==start.y){
        message_="Dash bloqueado! Sem custo de sanidade nem cooldown.";
        return;
    }
    dashCooldown_=5; sanity_=std::max(0,sanity_-5); hidden_=false;
    message_="Dash demoniaco! Petalas negras explodem pelo corredor.";
}
void Game::updateDanger(bool importantMessage){
    bool seenByTeacher=false;
    if(!hidden_&&dist(player_,teacher_.pos)<=2){
        // Sem visao atraves de parede: o tile do meio precisa ser livre.
        Vec mid{(player_.x+teacher_.pos.x)/2,(player_.y+teacher_.pos.y)/2};
        seenByTeacher=walkable(mid);
    }
    seenByTeacher_=seenByTeacher;
    if(seenByTeacher){
        suspicion_=std::min(100,suspicion_+24);
        if(!importantMessage)
            message_="A Professora Kaede percebeu chifres suspeitos. Fuja ou se esconda num armario (L).";
    } else suspicion_=std::max(0,suspicion_-4);
    if(!hidden_) for(auto& r:rivals_) if(!r.scared&&dist(player_,r.pos)<=1){
        sanity_=std::max(0,sanity_-3); obsession_=std::min(100,obsession_+2);
    }
    if(sanity_<=0){
        sanity_=35; obsession_=std::min(100,obsession_+15);
        if(!importantMessage) message_="A sanidade quebrou por um instante. Yuna respira e volta ao controle.";
    }
    if(suspicion_>=100) status_=Status::Caught;
    else if(obsession_>=100&&hearts_<5) status_=Status::ObsessionOverflow;
}
void Game::step(char input){
    if(status_!=Status::Playing) return;
    if(input>='A'&&input<='Z') input=char(input-'A'+'a');
    if(input!='w'&&input!='a'&&input!='s'&&input!='d'&&input!='e'&&input!='q'){
        // Input invalido nao consome turno nem cooldown (bug corrigido).
        message_="Use WASD, E interagir, Q dash demoniaco.";
        return;
    }
    tick_++;
    bool important=false;
    if(input=='e'){
        interact();
        important=true;
        if(status_==Status::Won) return; // vitoria nao pode virar derrota no mesmo turno
    } else if(input=='q'){
        dash(lastDirection_); // dash na ultima direcao, nao sempre para a direita
        important=true;
    } else {
        lastDirection_=input;
        Vec n=player_;
        if(input=='w')n.y--; else if(input=='s')n.y++; else if(input=='a')n.x--; else n.x++;
        if(walkable(n)&&!occupied(n)){
            player_=n;
            if(tile(player_)!='L') hidden_=false;
        } else if(occupied(n)) message_="Alguem esta no caminho! Use E para interagir.";
        else message_="Parede da academia. Nem demonias atravessam concreto... ainda.";
    }
    int heartsBefore=hearts_;
    collectIfNeeded();
    if(hearts_>heartsBefore) important=true;
    if(tick_%2==0){ moveNpc(teacher_); for(auto&r:rivals_)moveNpc(r); }
    if(tick_%3==0){
        // Ren passeia e volta; nada de teleporte para o inicio da rota.
        Vec next=senpai_;
        if(senpaiDirection_>0){ if(senpai_.x<24)next.x++; else if(senpai_.y<8)next.y++; else senpaiDirection_=-1; }
        else { if(senpai_.y>3)next.y--; else if(senpai_.x>23)next.x--; else senpaiDirection_=1; }
        if(walkable(next)&&!occupied(next)) senpai_=next;
    }
    updateDanger(important);
    if(status_==Status::Playing) updateMissions();
    if(dashCooldown_>0)dashCooldown_--;
}
std::string Game::mapText() const {
    auto rows=map_;
    for(auto p:heartItems_) rows[p.y][p.x]='H';
    rows[senpai_.y][senpai_.x]='R';
    for(auto&r:rivals_) if(!r.scared) rows[r.pos.y][r.pos.x]='r';
    rows[teacher_.pos.y][teacher_.pos.x]='T';
    rows[player_.y][player_.x]=hidden_?'y':'Y';
    std::ostringstream out;
    for(auto&r:rows) out<<r<<"\n";
    return out.str();
}
std::string Game::stateJson() const {
    std::string st=status_==Status::Playing?"playing":status_==Status::Won?"won":status_==Status::Caught?"caught":"obsession_overflow";
    std::ostringstream o;
    o<<"{\"status\":\""<<st<<"\",\"tick\":"<<tick_
     <<",\"player\":{\"x\":"<<player_.x<<",\"y\":"<<player_.y<<"}"
     <<",\"hearts\":"<<hearts_<<",\"obsession\":"<<obsession_
     <<",\"suspicion\":"<<suspicion_<<",\"sanity\":"<<sanity_
     <<",\"hidden\":"<<(hidden_?"true":"false")
     <<",\"dash_cooldown\":"<<dashCooldown_
     <<",\"mission\":{\"index\":"<<missionIndex_
     <<",\"id\":\""<<currentMission().id<<"\""
     <<",\"day\":"<<currentMission().day
     <<",\"title\":\""<<esc(currentMission().title)<<"\""
     <<",\"objective\":\""<<esc(currentMission().objective)<<"\""
     <<",\"progress\":"<<missionProgress()
     <<",\"target\":"<<currentMission().target
     <<",\"completed\":"<<missionsCompleted_
     <<",\"total\":8}"
     <<",\"message\":\""<<esc(message_)<<"\"}";
    return o.str();
}
bool Game::renderPpm(const std::string& path) const {
    Canvas c;
    for(int y=0;y<c.h;y++){
        double t=double(y)/c.h;
        Color sky{uint8_t(45+80*t),uint8_t(35+55*t),uint8_t(95+70*(1-t))};
        c.rect(0,y,c.w,1,sky);
    }
    c.circle(830,82,42,{255,225,170}); c.circle(815,72,38,{90,70,135});
    // Academia anime
    c.rect(130,150,700,285,{238,220,205});
    c.tri(100,155,480,55,860,155,{105,35,70});
    c.rect(430,300,100,135,{95,45,60});
    for(int row=0;row<3;row++) for(int col=0;col<7;col++){
        int x=165+col*92,y=185+row*72;
        c.rect(x,y,58,44,{70,95,145}); c.rect(x+5,y+5,48,34,{155,205,235});
        c.rect(x+27,y,4,44,{70,95,145});
    }
    c.rect(0,435,c.w,105,{65,125,78});
    c.rect(0,455,c.w,18,{215,190,160});
    // Sakuras
    for(int tx:{75,885}){
        c.rect(tx-10,300,20,150,{95,55,45});
        for(auto [dx,dy,r]:std::vector<std::array<int,3>>{{-45,-20,48},{35,-35,55},{0,-75,62},{-5,5,45}})
            c.circle(tx+dx,300+dy,r,{255,165,205});
    }
    for(int i=0;i<90;i++){
        int x=(i*83+tick_*7)%960,y=(i*47+tick_*3)%430;
        c.ellipse(x,y,5,3,{255,190,220});
    }
    // Personagens posicionados a partir do mapa
    auto sx=[&](Vec p){return 90+p.x*28;};
    auto sy=[&](Vec p){return 330+std::min(2,p.y/6)*28;};
    drawGirl(c,sx(senpai_),sy(senpai_),{55,45,70},{45,65,120},false,true);
    for(auto&r:rivals_) if(!r.scared) drawGirl(c,sx(r.pos),sy(r.pos),{150,90,45},{80,130,190},false);
    drawGirl(c,sx(teacher_.pos),sy(teacher_.pos),{35,30,35},{55,55,65},false);
    drawGirl(c,sx(player_),sy(player_),{25,15,35},{155,20,70},true);
    for(auto p:heartItems_) c.heart(sx(p),300+(p.y%4)*28,14,{255,45,105});
    // HUD
    c.rect(22,20,300,92,{20,12,35});
    auto bar=[&](int y,int v,Color col){c.rect(38,y,250,14,{70,60,85});c.rect(38,y,250*std::clamp(v,0,100)/100,14,col);};
    bar(36,obsession_,{255,35,95}); bar(58,suspicion_,{255,190,45}); bar(80,sanity_,{90,220,255});
    for(int i=0;i<hearts_;i++) c.heart(55+i*38,132,13,{255,45,105});
    std::ofstream f(path,std::ios::binary);
    if(!f)return false;
    f<<"P6\n"<<c.w<<" "<<c.h<<"\n255\n";
    for(auto p:c.px){char b[3]={(char)p.r,(char)p.g,(char)p.b};f.write(b,3);}
    return true;
}
} // namespace yd

extern "C" {
void* yd_create(){ return new yd::Game(); }
void yd_destroy(void* g){ delete static_cast<yd::Game*>(g); }
void yd_step(void* g,char input){ if(g) static_cast<yd::Game*>(g)->step(input); }
const char* yd_state_json(void* g){
    static thread_local std::string s; s=g?static_cast<yd::Game*>(g)->stateJson():"{}"; return s.c_str();
}
const char* yd_map_text(void* g){
    static thread_local std::string s; s=g?static_cast<yd::Game*>(g)->mapText():""; return s.c_str();
}
int yd_render_ppm(void* g,const char* path){ return (g&&path&&static_cast<yd::Game*>(g)->renderPpm(path))?1:0; }
}
