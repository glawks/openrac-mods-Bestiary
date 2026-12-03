// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ship_identity.hpp"
#include <string>

namespace spacevoyages {
using ShipMask = unsigned;

constexpr ShipMask ship_bit(ShipIdentity ship) noexcept {
    return 1u << static_cast<unsigned>(ship);
}

// Same native progress checks used by the garage's campaign ownership reader:
// coordinate block 14 and special-item block 5. The physical ship that
// boarded remains available even on an older or unusual campaign route.
constexpr ShipMask campaign_ship_mask(ShipIdentity boarded, bool kerwan,
    bool batalia, bool red_acquired, bool oltanis, bool purple_acquired) noexcept {
    return ship_bit(boarded) |
        (kerwan ? ship_bit(ShipIdentity::Green) : 0) |
        (batalia && red_acquired ? ship_bit(ShipIdentity::Red) : 0) |
        (oltanis && purple_acquired ? ship_bit(ShipIdentity::Purple) : 0);
}

struct ShipPauseMenu {
    ShipMask available{};
    ShipIdentity cursor{ShipIdentity::Green};
    struct CustomChoice {std::uint32_t token{};ShipIdentity base{};std::string name;};
    std::array<CustomChoice,8> custom{};
    std::size_t custom_count{};
    std::uint32_t custom_cursor{},active_custom{};

    void open(ShipIdentity current,std::uint32_t token=0) noexcept { cursor = current;custom_cursor=token; }

    void move(int direction) noexcept {
        if (!direction) return;
        // Navigation needs only stable handles. Keep labels in their owned
        // rows so moving the cursor cannot allocate (this function is noexcept).
        struct Choice {std::uint32_t token{};ShipIdentity base{};};
        std::array<Choice,12> choices{};std::size_t count=0,current=0;
        for(const auto& profile:ship_profiles)if(available&ship_bit(profile.identity))choices[count++]={0,profile.identity};
        for(std::size_t i=0;i<custom_count&&i<custom.size();++i)choices[count++]={custom[i].token,custom[i].base};
        if(!count)return;
        for(std::size_t i=0;i<count;++i)if(choices[i].token==custom_cursor&&(custom_cursor||choices[i].base==cursor))current=i;
        const auto next=(static_cast<int>(current)+(direction>0?1:-1)+static_cast<int>(count))%static_cast<int>(count);
        cursor=choices[std::size_t(next)].base;custom_cursor=choices[std::size_t(next)].token;
    }
};
}
