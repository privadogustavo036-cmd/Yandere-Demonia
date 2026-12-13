#include "yandere_core.hpp"
#include <cassert>
#include <iostream>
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
    // Regressoes v0.3.0
    yd::Game invalid;
    invalid.step('x');
    assert(invalid.tick()==0); // input invalido nao consome turno
    yd::Game dashLeft;
    dashLeft.step('d'); dashLeft.step('a'); // ultima direcao = esquerda
    int beforeDash=dashLeft.player().x;
    dashLeft.step('q');
    assert(dashLeft.player().x<beforeDash); // dash nao vai sempre para a direita
    // Missoes v0.4.0
    yd::Game mission;
    assert(mission.missionIndex()==0);
    assert(mission.missionProgress()==0);
    assert(mission.currentMission().day==1);
    assert(mission.stateJson().find("\"mission\"")!=std::string::npos);
    assert(mission.stateJson().find("dia1_coracoes")!=std::string::npos);
    // Caminho ate 2 coracoes: (3,11) e (9,8)
    for(char c: std::string("wwd")) mission.step(c);
    assert(mission.hearts()==1);
    assert(mission.missionProgress()==1);
    for(char c: std::string("dwwwddddd")) mission.step(c);
    assert(mission.hearts()==2);
    assert(mission.missionIndex()==1); // avancou para observar o Ren
    assert(mission.missionsCompleted()==1);
    assert(mission.stateJson().find("dia1_observar")!=std::string::npos);
    std::cout<<"Todos os testes passaram. Yuna aprovou.\n";
}
