// SPDX-License-Identifier: GPL-3.0-or-later
#include "control_text.hpp"
#include "hud_text.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
using namespace spacevoyages;
namespace {
void check(bool value){if(!value)std::abort();}
std::string expand(std::string_view s,const ControlLabels& labels){
    std::string out;control_text(s,labels,[&](unsigned char c){out+=char(c);});return out;
}
}
int main(){
    ControlLabels labels;check(expand("\x12 Entra - Novalis",labels)=="\x12 Entra - Novalis");
    check(expand("SELECT Mappa",labels)=="SELECT Mappa");
    std::strcpy(labels.triangle.data(),"[F]");std::strcpy(labels.cross.data(),"[SPACE]");
    std::strcpy(labels.select.data(),"[TAB]");std::strcpy(labels.start.data(),"[ESC]");
    check(expand("\x12 Entra - Novalis",labels)=="[F] Entra - Novalis");
    check(expand("\x10 Select",labels)=="[SPACE] Select");
    check(expand("SELECT Mappa",labels)=="[TAB] Mappa");
    check(expand("START Resume",labels)=="[ESC] Resume");
    check(expand("STARTUP SELECTOR",labels)=="STARTUP SELECTOR");
    check(expand("Waypoint - SELECT",labels)=="Waypoint - SELECT");
    const auto& target=prototype_catalog()[0];
    check(expand(destination_prompt(target,true,HudLanguage::Italian),labels)=="[F] Entra - Novalis");
    check(expand(destination_prompt(target,true,HudLanguage::English),labels)=="[F] Enter - Novalis");
    check(expand(destination_prompt(target,false,HudLanguage::Italian),labels)=="Coordinate sconosciute");
    std::strcpy(labels.triangle.data(),"Y");check(expand("\x12 Enter",labels)=="Y Enter");
    labels=ControlLabels{};check(expand("\x10\x11\x12\x13",labels)=="\x10\x11\x12\x13");
    std::puts("PASS: PlayStation tokens, keyboard rebinding, lettered pads and shared IT/EN layout expansion");
}
