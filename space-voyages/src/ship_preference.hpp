// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ship_pause.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace spacevoyages {
// Portable save payload: no native addresses, handles, compiler padding or
// changes to the retail save. The official SDK owns its per-save lifetime.
class ShipPreference final {
public:
    using Bytes=std::array<std::uint8_t,12>;
    void reset()noexcept{*this={};}
    bool read(const void* data,std::size_t size)noexcept {
        reset();if(!size)return true;
        if(!data||size!=Bytes{}.size()){writable_=false;return false;}
        const auto* b=static_cast<const std::uint8_t*>(data);
        if(b[0]!='S'||b[1]!='V'||b[2]!='S'||b[3]!='P'||b[4]!=1||b[5]!=12||b[6]>3||
           !b[7]||(b[7]&~15)||!(b[7]&(1u<<b[6]))||b[8]||b[9]||b[10]||b[11]){
            writable_=false;return false;
        }
        selected_=static_cast<ShipIdentity>(b[6]);seen_=b[7];present_=true;return true;
    }
    ShipIdentity departure(ShipIdentity boarded,ShipMask available)noexcept {
        available=(available|ship_bit(boarded))&15;
        // A newly acquired story ship becomes the new default. Old saves and
        // locked choices cannot grant ships, and a physical boarding actor is
        // never removed from the independent ownership mask.
        if(!present_||(available&~seen_)||!(available&ship_bit(selected_)))selected_=boarded;
        seen_=available;present_=true;return selected_;
    }
    bool select(ShipIdentity selected,ShipMask available)noexcept {
        if(!ship_profile(selected)||!(available&ship_bit(selected)))return false;
        selected_=selected;seen_=available&15;present_=true;return true;
    }
    Bytes bytes()const noexcept {
        return {{'S','V','S','P',1,12,static_cast<std::uint8_t>(selected_),static_cast<std::uint8_t>(seen_),0,0,0,0}};
    }
    bool writable()const noexcept{return writable_&&present_;}
private:
    ShipIdentity selected_=ShipIdentity::Green;
    ShipMask seen_{};
    bool present_{},writable_=true;
};
}
