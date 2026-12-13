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
    std::cout<<"Todos os testes passaram. Yuna aprovou.\n";
}
