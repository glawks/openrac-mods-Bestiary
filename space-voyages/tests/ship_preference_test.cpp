// SPDX-License-Identifier: GPL-3.0-or-later
#include "ship_preference.hpp"
#include "voyage.hpp"
#include <cstdio>
#include <cstdlib>
using namespace spacevoyages;
namespace {void check(bool value){if(!value)std::abort();}}
int main(){
    constexpr auto green=ship_bit(ShipIdentity::Green),red=ship_bit(ShipIdentity::Red),purple=ship_bit(ShipIdentity::Purple);
    ShipPreference p;check(p.read(nullptr,0));
    check(p.departure(ShipIdentity::Red,green|red)==ShipIdentity::Red);
    check(!p.select(ShipIdentity::Purple,green|red));
    check(p.select(ShipIdentity::Green,green|red));const auto saved=p.bytes();
    ShipPreference restored;check(restored.read(saved.data(),saved.size()));
    check(restored.departure(ShipIdentity::Red,green|red)==ShipIdentity::Green);
    check(restored.departure(ShipIdentity::Purple,green|red|purple)==ShipIdentity::Purple);
    check(restored.select(ShipIdentity::Green,green|red|purple));
    check(restored.departure(ShipIdentity::Purple,green|red|purple)==ShipIdentity::Green);
    check(restored.departure(ShipIdentity::Red,red)==ShipIdentity::Red); // Older campaign save.
    for(std::size_t i=0;i<saved.size();++i){
        auto bad=saved;bad[i]=255;ShipPreference rejected;
        check(!rejected.read(bad.data(),bad.size()));
        rejected.departure(ShipIdentity::Green,green);check(!rejected.writable());
        check(rejected.read(nullptr,0));rejected.departure(ShipIdentity::Green,green);check(rejected.writable());
    }
    ShipPreference truncated;check(!truncated.read(saved.data(),saved.size()-1));
    check(!truncated.read(nullptr,saved.size()));
    VoyageController voyage;std::array<bool,19> coordinates{};coordinates[1]=coordinates[3]=true;
    check(!voyage.restore_departure_ship(ShipIdentity::Green));
    check(voyage.begin(1,coordinates,ShipIdentity::Purple));
    const auto position=voyage.flight().position;const auto clock=voyage.flight().ticks;
    check(voyage.restore_departure_ship(ShipIdentity::Green));
    check(voyage.boarded_ship()==ShipIdentity::Purple&&voyage.ship_identity()==ShipIdentity::Green&&
        voyage.flight().ticks==clock&&length(voyage.flight().position-position)==0&&!voyage.combat().state().armed);
    check(voyage.departure_complete());check(!voyage.restore_departure_ship(ShipIdentity::Purple));
    check(voyage.select_ship(ShipIdentity::Purple)&&voyage.boarded_ship()==ShipIdentity::Purple);
    std::puts("PASS: per-save choice, new unlock defaults, locked/older saves, future/corrupt records, physical boarding ownership and unchanged flight pose");
}
