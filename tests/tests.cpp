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
    std::cout<<"Todos os testes passaram. Yuna aprovou.\n";
}
