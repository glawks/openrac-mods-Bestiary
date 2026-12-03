// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>

namespace spacevoyages {
// Scene-local contact times, shared by simulation and presentation. Repeated
// hits extend a continuous flash; expiry is evaluated by the interpolated,
// pausable scene clock, without a per-frame timer or GPU upload.
struct AsteroidHitFlash {
    static constexpr float duration_seconds=.2f;
    double begin_seconds=-1.,end_seconds=-1.;
    void record(double contact_seconds)noexcept {
        if(begin_seconds<0||contact_seconds>end_seconds){
            begin_seconds=contact_seconds;end_seconds=contact_seconds+duration_seconds;
        }else{
            begin_seconds=std::min(begin_seconds,contact_seconds);
            end_seconds=std::max(end_seconds,contact_seconds+duration_seconds);
        }
    }
};
}
