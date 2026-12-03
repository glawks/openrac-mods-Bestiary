// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "render_math.hpp"
#include "voyage.hpp"

namespace spacevoyages {
inline const Destination* active_waypoint(const VoyageController& voyage, int level) noexcept {
    return level>0 && voyage.destination_unlocked(level) ?
        find_destination(voyage.catalog_data(),voyage.catalog_count(),level) : nullptr;
}

struct WaypointPlacement { float x,y,angle;bool edge; };

inline WaypointPlacement place_waypoint(const render_math::Matrix& vp, Vec3 target, float width) noexcept {
    const auto project=[&](int row) {
        return vp[row]*target.x+vp[row+4]*target.y+vp[row+8]*target.z+vp[row+12];
    };
    const float depth=project(3);
    const float centre_x=width*.5f, centre_y=208.f;
    const float extent_x=std::max(1.f,centre_x-27.f);
    const float extent_y=92.f; // Leave the radar and landing prompt clear.
    float x=project(0)*centre_x, y=-project(1)*centre_y;
    if (depth>.01f && std::abs(x)<=extent_x*depth && std::abs(y)<=extent_y*depth)
        return {centre_x+x/depth,centre_y+y/depth,0,false};
    if (std::abs(x)+std::abs(y)<.01f) y=1.f; // Directly behind the camera.
    const float fit=std::max(std::abs(x)/extent_x,std::abs(y)/extent_y);
    return {centre_x+x/fit,centre_y+y/fit,std::atan2(y,x),true};
}
}
